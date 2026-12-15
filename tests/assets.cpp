// Exercise production asset code with an in-memory object store.
#include <cassert>
#include <cstdint>
#include <string>
#include <map>
#include <variant>
#include <iostream>
#include "timing.hpp"
#include "scope.hpp"
#include <array>
using namespace timing;
using Path=std::wstring_view;
using Byte=unsigned char;
struct Object;
using Obj=Object*;
struct Array {void* data; int size,capacity;
    bool ok(int max) const {return data && size>0 && size<=capacity && size<=max;}
};
struct Object {
    Path type;
    std::map<Path,std::variant<int,Byte,float,Obj,Array>> fields;
};
std::map<Path,Obj> store;
Obj findObject(Path p){return store[p];}
Obj valid(Obj p){return p;}
uintptr_t addr(Obj o){return reinterpret_cast<uintptr_t>(o);}
Path typePath(Obj o){return o?o->type:L"";}
template<typename T>T* field(Obj obj,Path name){return obj?std::get_if<T>(&obj->fields[name]):nullptr;}
template<typename T>T read(Obj obj,Path name,T fallback={}){
    auto p=field<T>(obj,name);return p?*p:fallback;
}
int number(Obj o,Path name){return read<int>(o,name,-1);}
Obj ref(Obj o,Path name){return read<Obj>(o,name);}
void logFix(Path){}
#define STR(x) x
enum class LogLevel{Normal};
struct Output {template<LogLevel>static void send(auto...){}};
#include "assets.hpp"

int main(){
    for(float stock:{.025f,.03f}){
        scope::Sway sway;
        float value=stock;
        for(int fps:{30,60,120,240,240,120,60,30,10,240}){
            for(int i=0;i<12;i++) assert(sway.apply(value,fps));
            assert(closeTo(value*fps,stock*std::min(fps,30)));
            if(fps<=30) assert(value==stock);
        }
        value=stock;
        assert(sway.apply(value,240) && value==stock/8);
        value=.04f;
        assert(!sway.apply(value,240) && value==.04f);
        assert(!sway.apply(value,0) && value==.04f);
    }
    std::cout<<"Passive scope sway, frame rate changes, reload and custom values passed\n";
    Object tap,hold;
    store[L"/Game/Product/Character/Human/Common/Command/CMD_Human_WeaponChange.CMD_Human_WeaponChange"]=&tap;
    store[L"/Game/Product/Character/Human/Common/Command/CMD_Human_WeaponDisarm.CMD_Human_WeaponDisarm"]=&hold;
    auto& a=tap.fields[L"m_button_keep_frame"];auto& b=hold.fields[L"m_button_keep_frame"];
    a=9;b=12;
    Assets assets;
    Samples s;
    double now=0;
    for(int fps:{30,60,90,120,144,165,177,180,183,200,210,213,240,300,480,60,240,30}){
        for(int i=0;i<fps*2;i++){
            assets.swap(now,s.hold(now));s.sample(now);now+=1./fps;
        }
        int expected=std::min(60,int(std::round(fps/3.)));
        assert(std::get<int>(b)==expected && std::get<int>(a)==expected-1);
        assert(closeTo(s.fps,fps));
    }
    now+=2;assert(s.hold(now)==0);
    a=37;b=10;Assets conflict;conflict.swap(now,60);
    assert(conflict.stopped && std::get<int>(a)==37);
    for(auto& branch:assets.playerActions){
        Object asset,event,state;
        store[branch.path]=&asset;
        Obj items[]={&event};
        asset.fields={{L"action_id",301},{L"layer_index",2},{L"action_events",Array{items,1,1}}};
        event.fields={{L"is_invalidate",Byte(0)},{L"start_frame",branch.frame},{L"num_frames",branch.span},
          {L"notify_state",&state},{L"start_time",branch.frame/30.f},{L"end_time",(branch.frame+branch.span)/30.f}};
        state.fields={{L"action_id",branch.dest},{L"early_frame",6},{L"early_time",.2f}};
        for(int fps:{30,60,120,240,30}){
            branch.apply(shift(fps));
            assert(branch.active && closeTo(read<float>(&event,L"start_time"),branch.frame/30.+shift(fps)));
            assert(closeTo(read<float>(&event,L"end_time"),(branch.frame+branch.span)/30.+(branch.dest==43?0:shift(fps))));
        }
        event.fields[L"start_time"]=.876f;branch.apply(.1);
        assert(branch.stopped && read<float>(&event,L"start_time")==.876f);
        store.erase(branch.path);
    }
    assert(assets.aim.size()==57);
    auto runBatch=[&](double t,double fps){
        assets.schedule(t,fps);
        while(!assets.jobs.empty()) assets.step(t);
    };
    Assets burst;
    burst.schedule(now,240);
    assert(burst.jobs.size()==61);
    burst.step(now);
    assert(burst.jobs.size()==60);
    burst.schedule(now,240);
    assert(burst.jobs.size()==60);
    while(!burst.jobs.empty()) burst.step(now);
    burst.schedule(now+1,240);
    assert(burst.jobs.empty());
    auto& unloaded=burst.aim.front();
    burst.created(unloaded.path);burst.schedule(now+2,240);
    assert(burst.jobs.size()==1);
    burst.step(now+2);burst.schedule(now+3,240);
    assert(burst.jobs.empty());
    std::cout<<"Bounded 240 FPS queue, coalescing, unloaded assets and late wake passed\n";
    for(auto& p:assets.aim){
        Object asset;
        std::vector<Object> states(p.windows.size()),events(p.windows.size());
        std::vector<Obj> items;
        for(size_t i=0;i<states.size();i++){
            auto& w=p.windows[i];
            states[i].type=L"/Script/VOS_Product.VGANSAimHoming";
            states[i].fields={{L"start_rate",float(w.first)},{L"end_rate",float(w.last)}};
            events[i].fields={{L"is_invalidate",Byte(0)},{L"start_frame",w.frame},{L"num_frames",w.span},
               {L"is_loop_event",Byte(w.loop)},{L"notify_state",&states[i]}};
            items.push_back(&events[i]);
        }
        store[p.path]=&asset;assets.created(p.path);
        runBatch(now+=.5,240);assert(p.pending && p.attempts);
        asset.fields={{L"action_id",p.id},{L"layer_index",p.layer},{L"action_events",Array{items.data(),int(items.size()),int(items.size())}}};
        for(int fps:{240,120,60,30,240}){
            runBatch(now+=.5,fps);
            assert(p.active);
            for(size_t i=0;i<states.size();i++){
                auto rate=read<float>(&states[i],L"start_rate");
                assert(closeTo(std::pow(1-rate,fps/30.),1-p.windows[i].first));
            }
        }
        for(size_t i=0;i<states.size();i++){
            states[i].fields[L"start_rate"]=float(p.windows[i].first);
            states[i].fields[L"end_rate"]=float(p.windows[i].last);
        }
        assets.family(p.path,now+=11);runBatch(now,240);
        assert(closeTo(read<float>(&states[0],L"start_rate"),scale(p.windows[0].first,.125)));
        float previous=read<float>(&states[0],L"end_rate");
        states.back().fields[L"start_rate"]=.4567f;
        for(int i=0;i<14;i++) runBatch(now+=.5,60);
        assert(!p.pending && !p.active && read<float>(&states[0],L"end_rate")==previous);
        store.erase(p.path);
    }
    assert(press(30)==.05 && press(60)==.05 && press(120)==.025 && press(240)==.0125);
    std::cout<<"Swap, 4 firing branches, 57 aiming profiles, initialization, conflicts and press timing passed\n";
}
