// Exercise production asset code with an in-memory object store.
#include <cassert>
#include <cstdint>
#include <string>
#include <map>
#include <variant>
#include <iostream>
#include "timing.hpp"
#include "scope.hpp"
#include "spread.hpp"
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
    {
        const spread::Row row{10,5,3,{2,.1f,15},{1,.125f,12}};
        for(int hz:{30,60,120,240}) for(int pose:{0,3}) for(int trigger:{1,2,3,4}){
            float v=10;
            for(int i=0;i<hz/3;++i)
                v=spread::aiRecoil(v,v*.9f,row,1.f/hz,pose,trigger,hz>30);
            assert(std::abs(v-10*std::pow(.9,10))<.0001);
        }
        assert(spread::aiRecoil(8,7,row,.004f,0,1,true)>7);
        assert(spread::aiRecoil(8,7,row,.004f,4,1,true)==7);
        assert(spread::aiRecoil(8,7,row,.004f,0,0,true)==7);
        assert(spread::aiRecoil(8,7,row,.004f,0,1,false)==7);
        assert(spread::aiRecoil(8,3,row,.004f,0,1,true)==3);
        assert(spread::aiRecoil(8,0,row,.004f,0,1,true)==0);
        std::cout<<"AI recoil reference, trigger and posture exclusions passed\n";
    }
    static_assert(spread::supported(L"/Game/Product/Weapon/WAS/WAS02_02/WPA_WAS02_0206.WPA_WAS02_0206_C"));
    static_assert(spread::supported(L"/Game/Product/Weapon/WHF/WHF04_00/WPA_WHF04_0001.WPA_WHF04_0001_C"));
    static_assert(spread::supported(L"/Game/Product/Weapon/WHF/WHF51_03/WPA_WHF51_0310.WPA_WHF51_0310_C"));
    static_assert(spread::supported(L"/Game/Product/Weapon/WHG/WHG02_03/WPA_WHG02_0310.WPA_WHG02_0310_C"));
    static_assert(spread::supported(L"/Game/Product/Weapon/WSR/WSR51_03/WPA_WSR51_0310.WPA_WSR51_0310_C"));
    static_assert(spread::supported(L"/Game/Product/Weapon/WSG/WSG01_03/WPA_WSG01_0310.WPA_WSG01_0310_C"));
    static_assert(spread::supported(L"/Game/Product/Weapon/WSM/WSM01_08/WPA_WSM01_0810.WPA_WSM01_0810_C"));
    static_assert(spread::supported(L"/Game/Product/Weapon/WLC/WLC53_02/WPA_WLC53_0210.WPA_WLC53_0210_C"));
    static_assert(!spread::supported(L"/Game/Product/Weapon/WHG/WHG91_00/WPA_WHG91_0000.WPA_WHG91_0000_C"));
    static_assert(!spread::supported(L"/Game/Product/Weapon/WAS/WSM01_08/WPA_WSM01_0810.WPA_WSM01_0810_C"));
    static_assert(!spread::supported(L"/Game/Product/Weapon/WSM/WSM01_08/WPA_WSM01_0810.WPA_WSM01_0811_C"));
    for(int pose:{0,3,4}) for(int trigger:{1,2,3,4}) assert(spread::active(pose,trigger));
    assert(!spread::active(0,0) && !spread::active(3,5) && !spread::active(5,1));
    for(auto p:{spread::Profile{2,.0252f,35},spread::Profile{3,.1f,15}}){
        for(int hz:{30,60,120,240}){
            const float dt=1.f/hz, keep=1-p.loss;
            float v=0, aim=11.7f;
            spread::Row row{11.7f,7.8f,3.9f,p,p};
            for(int i=0;i<hz/3;i++){
                const float shot=i==0?p.kick:v;
                v=spread::recoil(v,shot*keep,p,dt);
                aim=spread::focus(aim,aim+(row.end-aim)*.2f,row,dt);
            }
            assert(std::abs(v-p.kick*std::pow(keep,10))<.0001);
            assert(std::abs(aim-(row.end+3.9*std::pow(.8,10)))<.0001);
            assert(spread::recoil(5,0,p,dt)==0);
            assert(spread::recoil(5,4.123f,p,dt)==4.123f);
            assert(spread::recoil(p.limit,p.limit,p,dt)==p.limit);
            assert(spread::focus(row.start,row.automatic,row,dt)==row.automatic);
            assert(std::abs(spread::recoil(5,5*keep+p.kick,p,dt)-(5*std::pow(keep,30*dt)+p.kick))<.0001);
        }
    }
    std::cout<<"Recoil decay, shot ordering, caps and ADS convergence passed\n";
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
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG05_02/WPA_WHG05_0207.WPA_WHG05_0207_C")==360);
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG05_02/WPA_WHG05_0208.WPA_WHG05_0208_C")==360);
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG05_02/WPA_WHG05_0209.WPA_WHG05_0209_C")==360);
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG05_03/WPA_WHG05_0310.WPA_WHG05_0310_C")==360);
    constexpr auto prochnostTiming=[](std::wstring_view path){
        const int rpm=handgun::rate(path);
        return rpm==360 && handgun::dualPistol(rpm) && !handgun::miasmaEdge(path);
    };
    static_assert(prochnostTiming(L"/Game/Product/Weapon/WHG/WHG05_00/WPA_WHG05_0001.WPA_WHG05_0001_C"));
    static_assert(prochnostTiming(L"/Game/Product/Weapon/WHG/WHG05_00/WPA_WHG05_0002.WPA_WHG05_0002_C"));
    static_assert(prochnostTiming(L"/Game/Product/Weapon/WHG/WHG05_00/WPA_WHG05_0003.WPA_WHG05_0003_C"));
    static_assert(prochnostTiming(L"/Game/Product/Weapon/WHG/WHG05_01/WPA_WHG05_0104.WPA_WHG05_0104_C"));
    static_assert(prochnostTiming(L"/Game/Product/Weapon/WHG/WHG05_01/WPA_WHG05_0105.WPA_WHG05_0105_C"));
    static_assert(prochnostTiming(L"/Game/Product/Weapon/WHG/WHG05_01/WPA_WHG05_0106.WPA_WHG05_0106_C"));
    static_assert(!handgun::rate(L"/Game/Product/Weapon/WHG/WHG05_00/WPA_WHG05_0000.WPA_WHG05_0000_C"));
    static_assert(!handgun::rate(L"/Game/Product/Weapon/WHG/WHG05_01/WPA_WHG05_0103.WPA_WHG05_0103_C"));
    static_assert(!handgun::rate(L"/Game/Product/Weapon/WHG/WHG05_02/WPA_WHG05_0206.WPA_WHG05_0206_C"));
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG05_03/WPA_WHG05_0207.WPA_WHG05_0207_C")==0);
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG52_00/WPA_WHG52_0000.WPA_WHG52_0000_C")==270);
    static_assert(!handgun::rate(L"/Game/Product/Weapon/WHG/WHG52_00/WPA_WHG52_0000.WPA_WHG52_0001_C"));
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG01_01/WPA_WHG01_0103.WPA_WHG01_0103_C")==341);
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG04_03/WPA_WHG04_0310.WPA_WHG04_0310_C")==240);
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG04_05/WPA_WHG04_0510.WPA_WHG04_0510_C")==240);
    static_assert(!handgun::rate(L"/Game/Product/Weapon/WHG/WHG01_00/WPA_WHG01_0003.WPA_WHG01_0003_C"));
    static_assert(!handgun::rate(L"/Game/Product/Weapon/WHG/WHG04_01/WPA_WHG04_0103.WPA_WHG04_0103_C"));
    static_assert(!handgun::rate(L"/Game/Product/Weapon/WHG/WHG04_03/WPA_WHG04_0510.WPA_WHG04_0510_C"));
    constexpr auto edge=L"/Game/Product/Weapon/WHG/WHG06_02/WPA_WHG06_0208.WPA_WHG06_0208_C";
    static_assert(handgun::miasmaEdge(edge));
    static_assert(!handgun::miasmaEdge(L"/Game/Product/Weapon/WHG/WHG06_01/WPA_WHG06_0105.WPA_WHG06_0105_C"));
    static_assert(!handgun::miasmaEdge(L"/Game/Product/Weapon/WHG/WHG05_02/WPA_WHG05_0207.WPA_WHG05_0207_C"));
    static_assert(handgun::miasma(edge) && handgun::rate(edge)==360);
    static_assert(!handgun::miasma(L"/Game/Product/Weapon/WHG/WHG05_02/WPA_WHG05_0207.WPA_WHG05_0207_C"));
    static_assert(!handgun::rate(L"/Game/Product/Weapon/WHG/WHG06_02/WPA_WHG06_0207.WPA_WHG06_0207_C"));
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG07_00/WPA_WHG07_0000.WPA_WHG07_0000_C")==112);
    static_assert(!handgun::rate(L"/Game/Product/Weapon/WHG/WHG07_00/WPA_WHG07_0006.WPA_WHG07_0006_C"));
    for(int rpm:{360,112}) for(int hz:{30,60,120,200,213,240}){
        handgun::RepeatWindow t;
        const double dt=1./hz;
        const bool m=rpm==360;
        t.phase=0;
        int held=0;
        while(t.step(3,rpm,2,0,hz,dt,held*dt,true,0,0,true,false,false)){
            ++held; assert(held<32);
        }
        if(hz==30) assert(!held);
        else if(!m) assert(std::abs((held+std::ceil(60.*hz/112)+3)*dt-20./30)<.51*dt);
        else if(hz==240){
            // Prior Miasma Edge capture: 803 frames for 12 intervals with
            // 24 held frames each. Preserve the observed one-frame variance.
            assert(held==21);
            assert(803+12*(held-24)==12*64-1);
        }else if(hz==60 || hz==120){
            assert(held+(hz/6+3)==8*(hz/30));
        }else assert(std::abs((held+std::ceil(hz/6.)+3)*dt-8./30)<.51*dt);
        for(int i=0;i<4;i++){
            t.phase=0;
            assert(!t.step(3,rpm,i==0?1:2,i==1?3:0,hz,dt,0,true,1,i==2?.1f:0.f,i!=3,false,false));
        }
    }
    for(int pose:{3,4}) for(bool edgeProfile:{false,true}){
        handgun::RepeatWindow window;
        auto shot=[&](double now,int hz){
            double dt=1./hz;
            window.step(0,360,2,pose,hz,dt,now-dt,false,0,0,false,false,true,edgeProfile);
            int held=0;
            while(window.step(3,360,2,pose,hz,dt,now+held*dt,true,0,0,true,false,true,edgeProfile)){
                ++held; assert(held<=24);
            }
            return held;
        };
        int total=0;
        double now=0;
        for(int count:{25,24,25}){
            int extra=0;
            for(int i=0;i<count;++i){
                int held=shot(now,60);
                assert(held==3 || (edgeProfile && held==4));
                extra+=held-3;
                now+=.2;
            }
            assert(extra==(edgeProfile ? (count==25 ? 8 : 7) : 0));
            total+=extra;
            now+=.5;
        }
        // Three recorded runs took 292, 280 and 293 frames.
        if(edgeProfile) assert(292+280+293+total==74*12);
        assert(shot(now,60)==3);
        assert(shot(now+.2,120)==10);
        assert(shot(now+.4,60)==3);
        assert(shot(now+.6,240)==24);
        assert(shot(now+.8,30)==0);
    }
    std::cout<<"Dual Miasma Edge 60 Hz compensation and rate changes passed\n";
    std::cout<<"Miasma and Kuroneko single timing and exclusions passed\n";
    for(int rpm:{360,270,240,341}) for(int fps:{60,120,240}){
        double dt=1./fps;
        handgun::RepeatWindow timer;
        assert(!timer.step(3,rpm,2,0,fps,dt,0,true,false,0,true));
        for(int repeat=0;repeat<3;++repeat){
            timer.step(0,rpm,2,0,fps,dt,0,false,false,0,false);
            int ticks=0;
            while(timer.step(3,rpm,2,0,fps,dt,ticks*dt,true,repeat>0 && ticks<fps/12,0,true))
                { ++ticks; assert(ticks<100); }
            if(rpm==240) assert(ticks==(fps==60?3:fps==120?10:24));
            else assert(ticks>0 && ticks+std::ceil(60.*fps/rpm)+3==(rpm==360?8:rpm==341?9:10)*fps/30);
        }
        if(fps==240){
            timer.step(0,rpm,2,0,fps,dt,0,false,false,0,false);
            assert(timer.step(3,rpm,2,0,fps,dt,dt,true,1,0,true));
            assert(timer.step(3,rpm,2,0,fps,.009,dt+.009,true,1,0,true));
            assert(!timer.step(3,rpm,2,0,fps,dt,.12,true,1,0,true));
        }
        for(int i=0;i<9;++i){
            timer.step(0,rpm,2,0,fps,dt,0,false,false,0,false);
            assert(!timer.step(3,rpm,i==0?1:i==1?3:2,i==2?4:0,i==3?30:fps,
                               i==4?.1:dt,dt,i!=5,i==6?2:0,i==7?.1f:0,i!=8));
            assert(timer.deadline<0);
        }
        timer.step(0,rpm,2,0,fps,dt,0,false,false,0,false);
        assert(timer.step(3,rpm,2,0,fps,dt,dt,true,false,0,true));
        assert(!timer.step(3,rpm,2,0,fps,dt,2*dt,true,false,0,false));
        assert(!timer.step(3,rpm,2,0,fps,dt,3*dt,true,false,0,true));
    }
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG02_00/WPA_WHG02_0000.WPA_WHG02_0000_C")==225);
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG02_03/WPA_WHG02_0310.WPA_WHG02_0310_C")==225);
    static_assert(handgun::rate(L"/Game/Product/Weapon/WHG/WHG02_01/WPA_WHG02_0103.WPA_WHG02_0103_C")==225);
    for(int fps:{30,60,120,240}){
        handgun::RepeatWindow timer;
        double dt=1./fps;
        for(int repeat=0;repeat<7;++repeat){
            assert(!timer.step(0,225,4,0,fps,dt,0,false,0,0,false));
            for(int i=0;i<=fps/5;++i)
                assert(!timer.step(2,225,4,0,fps,dt,i*dt,true,1,0,true));
            int held=0;
            while(timer.step(3,225,4,0,fps,dt,.2+(held+1)*dt,true,1,0,true)){
                ++held; assert(held<40);
            }
            assert(held==4*(fps/30-1));
        }
    }
    for(int i=0;i<7;++i){
        handgun::RepeatWindow timer;
        timer.step(i==0?0:2,225,4,0,240,.004,0,false,0,0,false);
        assert(!timer.step(3,i==1?270:225,i==2?2:4,i==3?3:0,240,.004,.004,i!=4,1,i==5?.1f:0,i!=6));
    }
    for(int fps:{60,120,240}){
        handgun::RepeatWindow timer;
        const double dt=1./fps;
        for(int repeat=0;repeat<7;++repeat){
            timer.step(0,225,4,0,fps,dt,0,false,0,0,false);
            int ticks=0;
            for(int gap=1;gap<=2;++gap){
                float left=timer.bullet(2,225,4,0,fps,dt,ticks*dt,.1f,true);
                assert(left>.1f && left<=.13f);
                timer.step(2,225,4,0,fps,dt,ticks*dt,false,0,0,true);
                assert(!timer.bullet(2,225,4,0,fps,dt,ticks*dt,.1f,true));
                while((left-=float(dt))>0){
                    ++ticks;
                    assert(!timer.bullet(2,225,4,0,fps,dt,ticks*dt,left,true));
                }
                ++ticks;
                assert(std::abs(ticks*dt-gap*.1227)<=dt*.51);
            }
            assert(!timer.bullet(2,225,4,0,fps,dt,ticks*dt,.1f,true));
            int held=0;
            while(timer.step(3,225,4,0,fps,dt,(ticks+held)*dt,true,1,0,true)){
                ++held; assert(held<40);
            }
            assert(std::abs((ticks+held+std::ceil(fps*60./225)+3)*dt-.61375)<dt*.51);
        }
    }
    for(int i=0;i<8;++i){
        handgun::RepeatWindow timer;
        timer.phase=0;
        assert(!timer.bullet(i==0?3:2,i==1?240:225,i==2?2:4,i==3?3:0,i==4?30:240,
                             i==5?.05:.004,0,i==6?.09f:.1f,i!=7));
    }
    constexpr auto dualBurst=[](std::wstring_view path){
        return handgun::supportsDualBurst(false,handgun::rate(path));
    };
    static_assert(handgun::dualFirePath(false,90).empty());
    static_assert(handgun::dualFirePath(true,90)==L"/Game/Product/Character/Human/Common/Action/WLC_R/ACT_AF1_WLC_WG5_R_Fire.ACT_AF1_WLC_WG5_R_Fire");
    static_assert(handgun::dualFirePath(true,250)==L"/Game/Product/Character/Human/Common/Action/WHG/ACT_AF1_WHG_WG5_Fire.ACT_AF1_WHG_WG5_Fire");
    static_assert(handgun::dualFirePath(true,225)==handgun::dualFirePath(true,250));
    static_assert(!handgun::supportsDualBurst(true,225));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_00/WPA_WHG02_0000.WPA_WHG02_0000_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_00/WPA_WHG02_0001.WPA_WHG02_0001_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_00/WPA_WHG02_0002.WPA_WHG02_0002_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_03/WPA_WHG02_0309.WPA_WHG02_0309_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_03/WPA_WHG02_0310.WPA_WHG02_0310_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_01/WPA_WHG02_0103.WPA_WHG02_0103_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_01/WPA_WHG02_0104.WPA_WHG02_0104_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_01/WPA_WHG02_0105.WPA_WHG02_0105_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_02/WPA_WHG02_0206.WPA_WHG02_0206_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_02/WPA_WHG02_0207.WPA_WHG02_0207_C"));
    static_assert(dualBurst(L"/Game/Product/Weapon/WHG/WHG02_02/WPA_WHG02_0208.WPA_WHG02_0208_C"));
    static_assert(!dualBurst(L"/Game/Product/Weapon/WHG/WHG91_00/WPA_WHG91_0000.WPA_WHG91_0000_C"));
    static_assert(!dualBurst(L"/Game/Product/Weapon/WHG/WHG02_00/WPA_WHG02_0003.WPA_WHG02_0003_C"));
    static_assert(!dualBurst(L"/Game/Product/Weapon/WHG/WHG01_00/WPA_WHG01_0000.WPA_WHG01_0000_C"));
    for(int fps:{30,60,120,240}) for(int pose:{3,4}){
        handgun::RepeatWindow timer;
        const double dt=1./fps;
        timer.phase=0;
        assert(!timer.bullet(2,225,4,0,fps,dt,0,.1f,true,false,true));
        assert(!timer.bullet(2,225,4,pose,fps,dt,0,.1f,false,false,true));
        assert(!timer.bullet(2,160,3,pose,fps,dt,0,.1f,true,true,true));
        timer.phase=2;
        assert(!timer.step(3,225,4,pose,fps,dt,.2,true,1,0,true,false,true));
        timer.step(0,225,4,pose,fps,dt,0,false,0,0,false,false,true);
        int ticks=0;
        for(int gap=1;gap<=2;++gap){
            float left=timer.bullet(2,225,4,pose,fps,dt,ticks*dt,.1f,true,false,true);
            if(fps==30){assert(!left);break;}
            assert(left>.1f && left<=.13f);
            assert(!timer.step(2,225,4,pose,fps,dt,ticks*dt,true,0,0,true,false,true));
            while((left-=float(dt))>0){
                ++ticks;
                assert(!timer.bullet(2,225,4,pose,fps,dt,ticks*dt,left,true,false,true));
            }
            ++ticks;
            assert(std::abs(ticks*dt-gap*.1204)<dt*.51);
        }
        ++ticks; // Native burst completion update
        int held=0;
        while(timer.step(3,225,4,pose,fps,dt,(ticks+held)*dt,true,1,0,true,false,true)){
            ++held; assert(held<33);
        }
        if(fps==30) assert(!held);
        else assert(std::abs((ticks+held+std::ceil(fps*30./225)+3)*dt-.4821)<dt*.51);
    }
    std::cout<<"Burst timer resets, cycle compensation and exclusions passed\n";
    static_assert(handgun::mebr(L"/Game/Product/Weapon/WSR/WSR03_00/WPA_WSR03_0000.WPA_WSR03_0000_C"));
    static_assert(handgun::mebr(L"/Game/Product/Weapon/WSR/WSR03_03/WPA_WSR03_0310.WPA_WSR03_0310_C"));
    static_assert(!handgun::mebr(L"/Game/Product/Weapon/WSR/WSR03_03/WPA_WSR03_0310.WPA_WSR03_0309_C"));
    static_assert(!handgun::mebr(L"/Game/Product/Weapon/WHG/WHG02_03/WPA_WHG02_0310.WPA_WHG02_0310_C"));
    for(int fps:{30,60,120,240}){
        handgun::RepeatWindow timer;
        double dt=1./fps;
        for(int repeat=0;repeat<20;++repeat){
            timer.step(0,225,2,0,fps,dt,0,false,0,0,false,true);
            int held=0;
            while(timer.step(3,225,2,0,fps,dt,held*dt,true,repeat>0,0,true,true)){
                ++held; assert(held<30);
            }
            assert(held==3*(fps/30-1));
        }
    }
    for(int i=0;i<7;++i){
        handgun::RepeatWindow timer;
        timer.step(i==0?2:0,225,2,0,240,.004,0,false,0,0,false,true);
        assert(!timer.step(3,i==1?270:225,i==2?4:i==3?1:2,i==4?3:0,240,.004,.004,
                           true,1,0,i!=5,i!=6));
    }
    std::cout<<"MEBR repeat timing, action and trigger exclusions passed\n";
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_00/WPA_WSR02_0000.WPA_WSR02_0000_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_00/WPA_WSR02_0001.WPA_WSR02_0001_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_00/WPA_WSR02_0002.WPA_WSR02_0002_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_00/WPA_WSR02_0003.WPA_WSR02_0003_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_01/WPA_WSR02_0104.WPA_WSR02_0104_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_01/WPA_WSR02_0105.WPA_WSR02_0105_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_01/WPA_WSR02_0106.WPA_WSR02_0106_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_02/WPA_WSR02_0207.WPA_WSR02_0207_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_02/WPA_WSR02_0208.WPA_WSR02_0208_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_02/WPA_WSR02_0209.WPA_WSR02_0209_C")==195);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_03/WPA_WSR02_0310.WPA_WSR02_0310_C")==195);
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_01/WPA_WSR02_0103.WPA_WSR02_0103_C"));
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR02_02/WPA_WSR02_0207.WPA_WSR02_0208_C"));
    for(int fps:{30,60,120,240}){
        handgun::RepeatWindow timer;
        double dt=1./fps;
        for(int repeat=0;repeat<10;++repeat){
            timer.step(0,195,2,0,fps,dt,0,false,0,0,false,true);
            int held=0;
            float left=0.f;
            while(timer.step(3,195,2,0,fps,dt,held*dt,true,repeat>0,left,true,true)){
                left=std::max(0.f,left-float(dt));
                assert(timer.sameCooldown(left));
                ++held; assert(held<30);
            }
            assert(held+fps*3/10+3==fps*4/10);
        }
    }
    // Dragon Killer at the 240 FPS cap: previous cooldown still visible
    // on 0 -> 3. Replay each observed residual with a decreasing timer.
    for(float overlap:{.0181f,.0112f,.0157f,.0110f,.0142f,.0141f,.0215f}){
        for(int hz:{237,238,239,240}){
            const double dt=1./hz;
            handgun::RepeatWindow timer;
            timer.step(0,195,2,0,hz,dt,0,false,1,overlap,false,true);
            float left=overlap;
            int held=0;
            while(timer.step(3,195,2,0,hz,dt,held*dt,true,1,left,true,true)){
                left=std::max(0.f,left-float(dt));
                assert(timer.sameCooldown(left));
                ++held; assert(held<30);
            }
            const double modeledCycle=held*dt+60./195+dt-overlap;
            assert(std::abs(modeledCycle-.4)<=dt*.51);
        }
    }
    {
        handgun::RepeatWindow timer;
        timer.step(0,195,2,0,240,.004,0,false,1,0,false,true);
        assert(timer.step(3,195,2,0,240,.004,.004,true,1,.032f,true,true));
        assert(timer.deadline-timer.start<=.110);
        assert(!timer.step(3,195,2,0,240,.004,.008,true,1,.033f,true,true));
        assert(!timer.step(3,195,2,0,240,.004,.012,true,1,0,true,true));
    }
    for(int i=0;i<7;++i){
        handgun::RepeatWindow timer;
        timer.step(0,195,2,0,240,.004,0,false,0,0,false,true);
        assert(!timer.step(3,195,i==0?1:i==1?4:2,i==2?3:0,240,.004,.004,true,i!=3,
                           i==4?.1f:.008f,i!=5,i!=6));
    }
    std::cout<<"WSR02 family cadence, overlapping timer and exclusions passed\n";
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_00/WPA_WSR51_0000.WPA_WSR51_0000_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_00/WPA_WSR51_0001.WPA_WSR51_0001_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_00/WPA_WSR51_0002.WPA_WSR51_0002_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_01/WPA_WSR51_0103.WPA_WSR51_0103_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_01/WPA_WSR51_0104.WPA_WSR51_0104_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_01/WPA_WSR51_0105.WPA_WSR51_0105_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_02/WPA_WSR51_0206.WPA_WSR51_0206_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_02/WPA_WSR51_0207.WPA_WSR51_0207_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_02/WPA_WSR51_0208.WPA_WSR51_0208_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_03/WPA_WSR51_0309.WPA_WSR51_0309_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_03/WPA_WSR51_0310.WPA_WSR51_0310_C")==160);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_02/WPA_WSR51_0209.WPA_WSR51_0209_C")==0);
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_01/WPA_WSR51_0208.WPA_WSR51_0208_C"));
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WSR/WSR51_02/WPA_WSR51_0208.WPA_WSR51_0207_C"));
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_00/WPA_WSG00_0000.WPA_WSG00_0000_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_00/WPA_WSG00_0001.WPA_WSG00_0001_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_00/WPA_WSG00_0002.WPA_WSG00_0002_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_00/WPA_WSG00_0003.WPA_WSG00_0003_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_01/WPA_WSG00_0104.WPA_WSG00_0104_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_01/WPA_WSG00_0105.WPA_WSG00_0105_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_01/WPA_WSG00_0106.WPA_WSG00_0106_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_02/WPA_WSG00_0207.WPA_WSG00_0207_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_02/WPA_WSG00_0208.WPA_WSG00_0208_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_02/WPA_WSG00_0209.WPA_WSG00_0209_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_03/WPA_WSG00_0310.WPA_WSG00_0310_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_05/WPA_WSG00_0510.WPA_WSG00_0510_C")==158);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_03/WPA_WSG00_0309.WPA_WSG00_0309_C")==0);
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_03/WPA_WSG00_0510.WPA_WSG00_0510_C"));
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG00_03/WPA_WSG00_0310.WPA_WSG00_0510_C"));
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG01_03/WPA_WSG01_0310.WPA_WSG01_0310_C"));
    for(int hz:{30,60,120,240}){
        handgun::RepeatWindow timer;
        double dt=1./hz;
        timer.step(0,158,2,0,hz,dt,0,false,0,0,false,true);
        int held=0;
        while(timer.step(3,158,2,0,hz,dt,held*dt,true,0,0,true,true)){
            ++held; assert(held<30);
        }
        assert(held+hz*11/30+3==hz*14/30);
        // Follow-ups with a partially elapsed previous timer. Model a
        // decreasing countdown and a new transition for every shot.
        for(float overlap:{.038f,.024f,.014f,.004f,.019f}){
            timer.step(0,158,2,0,hz,dt,0,false,1,overlap,false,true);
            float left=overlap;
            held=0;
            while(timer.step(3,158,2,0,hz,dt,held*dt,true,1,left,true,true)){
                left=std::max(0.f,left-float(dt));
                assert(timer.sameCooldown(left));
                ++held; assert(held<=30);
            }
            if(hz==30) assert(held==0);
            else {
                const double modeled=std::min(11./30+3*dt,60./158-overlap+dt);
                assert(std::abs(held*dt+modeled-14./30)<=dt*.51);
            }
        }
    }
    {
        handgun::RepeatWindow timer;
        auto begin=[&](int recovering,float left){
            timer.step(0,158,2,0,240,.004,0,false,0,0,false,true);
            return timer.step(3,158,2,0,240,.004,.004,true,recovering,left,true,true);
        };
        assert(!begin(0,.01f));
        assert(!begin(1,.041f));
        assert(begin(1,.020f));
        assert(!timer.sameCooldown(.021f));
        assert(!timer.step(3,158,2,0,240,.004,.008,true,1,.021f,true,true));
        assert(!timer.step(3,158,2,0,240,.004,.012,true,1,0,true,true));
    }
    for(int i=0;i<5;++i){
        handgun::RepeatWindow timer;
        timer.step(0,158,2,0,240,.004,0,false,0,0,false,true);
        assert(!timer.step(3,158,i==0?1:i==1?3:2,i==2?3:0,240,.004,.004,true,0,0,i!=3,i!=4));
    }
    std::cout<<"Valkyrie family paths, modeled cadence and exclusions passed\n";
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG52_02/WPA_WSG52_0210.WPA_WSG52_0210_C")==110);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC52_00/WPA_WLC52_0001.WPA_WLC52_0001_C")==158);
    static_assert(handgun::glNinja(L"/Game/Product/Weapon/WLC/WLC52_02/WPA_WLC52_0210.WPA_WLC52_0210_C"));
    static_assert(!handgun::glNinja(L"/Game/Product/Weapon/WSG/WSG00_00/WPA_WSG00_0001.WPA_WSG00_0001_C"));
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG52_01/WPA_WSG52_0105.WPA_WSG52_0105_C"));
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC52_01/WPA_WLC52_0108.WPA_WLC52_0108_C"));
    for(int hz:{30,60,120,240}) for(int rate:{110,158}){
        handgun::RepeatWindow timer;
        double dt=1./hz;
        timer.step(0,rate,2,0,hz,dt,0,false,0,0,false,true);
        int held=0;
        while(timer.step(3,rate,2,0,hz,dt,held*dt,true,0,0,true,true,false,false,rate==158)){
            ++held;
            assert(held<32);
        }
        const int nativeFrames=rate==158 ? (hz==240?95:hz==120?49:hz==60?26:15)
                                         : (hz==240?134:hz==120?69:hz==60?36:20);
        assert(nativeFrames+held==(rate==158?15:20)*hz/30);
    }
    std::cout<<"Holy Arrow and GL Ninja modeled cadence passed\n";
    static_assert(handgun::dualWG1(true,158));
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG51_03/WPA_WSG51_0310.WPA_WSG51_0310_C")==150);
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WSG/WSG51_03/WPA_WSG51_0311.WPA_WSG51_0311_C"));
    for(int hz:{30,60,120,240}) for(int rate:{150,158}) for(int posture:{3,4}){
        handgun::RepeatWindow timer;
        const double dt=1./hz;
        timer.step(0,rate,2,posture,hz,dt,0,false,0,0,false,true,true);
        int held=0;
        while(timer.step(3,rate,2,posture,hz,dt,held*dt,true,0,0,true,true,true)){
            ++held;
            assert(held<32);
        }
        if(rate==158) assert(held==(hz==240?23:hz==120?10:hz==60?3:0));
        else assert(held==(hz==240?24:hz==120?10:hz==60?3:0));
    }
    for(int i=0;i<4;i++){
        handgun::RepeatWindow timer;
        timer.step(0,150,2,3,240,.004,0,false,0,0,false,true,true);
        assert(!timer.step(3,150,i==0?1:2,i==1?0:3,240,.004,.004,true,0,0,i!=2,true,i!=1 && i!=3));
    }
    std::cout<<"Dual Valkyrie and Peacock timing passed\n";
    static_assert(handgun::dualWG1(true,60));
    for(int hz:{30,60,120,240}) for(int rate:{110,158}) for(int posture:{3,4}){
        handgun::RepeatWindow timer;
        double dt=1./hz;
        timer.step(0,rate,2,posture,hz,dt,0,false,0,0,false,true,true,false,rate==158);
        int held=0;
        while(timer.step(3,rate,2,posture,hz,dt,held*dt,true,0,0,true,true,true,false,rate==158)){
            ++held;
            assert(held<32);
        }
        const int nativeFrames=rate==158 ? (hz==240?49:hz==120?26:hz==60?15:9)
                                         : (hz==240?69:hz==120?36:hz==60?20:12);
        assert(nativeFrames+held==(rate==158?9:12)*hz/30);
    }
    std::cout<<"Dual Holy Arrow and GL Ninja modeled cadence passed\n";


    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_00/WPA_WLC02_0000.WPA_WLC02_0000_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_00/WPA_WLC02_0001.WPA_WLC02_0001_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_00/WPA_WLC02_0002.WPA_WLC02_0002_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_00/WPA_WLC02_0003.WPA_WLC02_0003_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_00/WPA_WLC02_0004.WPA_WLC02_0004_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_01/WPA_WLC02_0105.WPA_WLC02_0105_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_01/WPA_WLC02_0106.WPA_WLC02_0106_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_01/WPA_WLC02_0107.WPA_WLC02_0107_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_02/WPA_WLC02_0208.WPA_WLC02_0208_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_02/WPA_WLC02_0209.WPA_WLC02_0209_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_02/WPA_WLC02_0210.WPA_WLC02_0210_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_05/WPA_WLC02_0510.WPA_WLC02_0510_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_00/WPA_WLC03_0000.WPA_WLC03_0000_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_00/WPA_WLC03_0001.WPA_WLC03_0001_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_00/WPA_WLC03_0002.WPA_WLC03_0002_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_00/WPA_WLC03_0003.WPA_WLC03_0003_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_01/WPA_WLC03_0104.WPA_WLC03_0104_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_01/WPA_WLC03_0105.WPA_WLC03_0105_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_01/WPA_WLC03_0106.WPA_WLC03_0106_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_02/WPA_WLC03_0207.WPA_WLC03_0207_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_02/WPA_WLC03_0208.WPA_WLC03_0208_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_02/WPA_WLC03_0209.WPA_WLC03_0209_C")==60);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_03/WPA_WLC03_0310.WPA_WLC03_0310_C")==60);
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_03/WPA_WLC02_0310.WPA_WLC02_0310_C"));
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC03_05/WPA_WLC03_0510.WPA_WLC03_0510_C"));
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC01_02/WPA_WLC01_0208.WPA_WLC01_0208_C"));
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC02_02/WPA_WLC02_0208.WPA_WLC02_0209_C"));
    for(int hz:{30,60,120,240}){
        handgun::RepeatWindow timer;
        double dt=1./hz;
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG01_00/WPA_WSG01_0002.WPA_WSG01_0002_C")==66);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG02_00/WPA_WSG02_0003.WPA_WSG02_0003_C")==78);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG01_01/WPA_WSG01_0103.WPA_WSG01_0103_C")==66);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG01_02/WPA_WSG01_0206.WPA_WSG01_0206_C")==66);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG01_03/WPA_WSG01_0309.WPA_WSG01_0309_C")==66);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG01_03/WPA_WSG01_0310.WPA_WSG01_0310_C")==66);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG02_01/WPA_WSG02_0104.WPA_WSG02_0104_C")==78);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG02_02/WPA_WSG02_0207.WPA_WSG02_0207_C")==78);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG02_02/WPA_WSG02_0208.WPA_WSG02_0208_C")==78);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG02_02/WPA_WSG02_0209.WPA_WSG02_0209_C")==78);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG02_03/WPA_WSG02_0310.WPA_WSG02_0310_C")==78);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG01_00/WPA_WSG01_0003.WPA_WSG01_0003_C")==0);
        static_assert(handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG02_01/WPA_WSG02_0103.WPA_WSG02_0103_C")==0);
        static_assert(!handgun::dualPumpRate(L"/Game/Product/Weapon/WSG/WSG00_00/WPA_WSG00_0003.WPA_WSG00_0003_C"));
        // Rate, measured 240 Hz gap, 30 Hz target, 60 and 120 Hz holds.
        struct DualCase {int rate,gap,target,hold60,hold120;};
        constexpr auto kuroneko=L"/Game/Product/Weapon/WHG/WHG07_00/WPA_WHG07_0000.WPA_WHG07_0000_C";
        constexpr DualCase pistols[]={{handgun::rate(edge),24,6,3,10},
                                      {handgun::rate(kuroneko),68,12,4,12},
                                      {240,34,7,3,9},
                                      {341,25,6,3,10},{270,30,7,4,11}};
        for(auto [rpm,gap,target,hold60,hold120]:pistols) for(int pose:{3,4}){
            handgun::RepeatWindow pistol;
            pistol.step(0,rpm,2,pose,hz,dt,0,false,0,0,false,false,true);
            int held=0;
            while(pistol.step(3,rpm,2,pose,hz,dt,held*dt,true,0,0,true,false,true)){
                ++held; assert(held<=28);
            }
            if(hz==30) assert(!held);
            if(hz==60) assert(held==hold60);
            if(hz==120) assert(held==hold120);
            if(hz==240){
                assert(held+gap==target*8);
                // Replay the full Miasma magazine, including early shots.
                if(rpm==360) assert(std::abs((588+25*held)*dt/25-.200)<.5*dt);
                if(rpm==112) assert(612+9*held==9*96);
            }
            for(int i=0;i<7;++i){
                pistol.step(0,rpm,2,pose,hz,dt,1,false,0,0,false,false,true);
                assert(!pistol.step(3,i==0?225:rpm,i==1?1:2,i==2?0:pose,hz,dt,1,
                                    true,1,i==3?.1f:0.f,i!=4,i==5,i!=6));
            }
        }
        for(int rpm:{66,78}) for(int pose:{0,3,4}){
            handgun::RepeatWindow pump;
            pump.step(0,rpm,2,pose,hz,dt,0,false,0,0,false,false,true);
            int held=0;
            while(pump.step(3,rpm,2,pose,hz,dt,held*dt,true,0,0,true,false,true)){
                ++held; assert(held<25);
            }
            if(hz==30 || !pose) assert(!held);
            else if(rpm==66) assert(held==(hz==60 ? 3 : hz==120 ? 9 : 21));
            else if(hz==240) assert(held==17);
            else {
                // Remove the previous hold from the most frequent logged gap.
                const int nativeFrames=hz==60 ? 29-2 : 57-7;
                assert(nativeFrames+held==hz/2);
            }
            for(int mode:{0,1,2,3}){
                pump.step(0,rpm,2,pose,hz,dt,1,false,0,0,false,false,true);
                assert(!pump.step(3,rpm,mode==0?1:2,pose,hz,dt,1,true,1,mode==1?.2f:0.f,mode!=2,false,mode!=3));
            }
        }
        for(float tail:{0.f,.092f,.105f,.088f,.090f}){
            timer.step(0,60,2,0,hz,dt,0,false,0,0,false,true);
            int held=0;
            float left=tail;
            while(timer.step(3,60,2,0,hz,dt,held*dt,true,tail>0,left,true,true)){
                left=std::max(0.f,left-float(dt));
                assert(timer.sameCooldown(left));
                ++held; assert(held<25);
            }
            assert(held+hz*9/10+3==hz);
            if(hz==240){
                int total=0;
                for(int gap:{215,219,219,218,219,219,219,219,219,219}) total+=gap+held;
                assert(total==2395);
            }
        }
    }
    for(int i=0;i<7;++i){
        handgun::RepeatWindow timer;
        timer.step(0,60,2,0,240,.004,0,false,0,0,false,true);
        assert(!timer.step(3,60,i==0?1:i==1?3:2,i==2?3:0,240,.004,.004,true,
                           i!=3,i==4?.12f:.09f,i!=5,i!=6));
    }
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC05_00/WPA_WLC05_0000.WPA_WLC05_0000_C")==120);
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC05_00/WPA_WLC05_0001.WPA_WLC05_0001_C")==105);
    static_assert(!handgun::wg1Rate(L"/Game/Product/Weapon/WLC/WLC05_01/WPA_WLC05_0105.WPA_WLC05_0105_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_00/WPA_WLC00_0000.WPA_WLC00_0000_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_00/WPA_WLC00_0001.WPA_WLC00_0001_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_00/WPA_WLC00_0002.WPA_WLC00_0002_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_01/WPA_WLC00_0103.WPA_WLC00_0103_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_01/WPA_WLC00_0104.WPA_WLC00_0104_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_01/WPA_WLC00_0105.WPA_WLC00_0105_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_02/WPA_WLC00_0206.WPA_WLC00_0206_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_02/WPA_WLC00_0207.WPA_WLC00_0207_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_02/WPA_WLC00_0208.WPA_WLC00_0208_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_03/WPA_WLC00_0309.WPA_WLC00_0309_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_03/WPA_WLC00_0310.WPA_WLC00_0310_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC04_00/WPA_WLC04_0001.WPA_WLC04_0001_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC04_00/WPA_WLC04_0002.WPA_WLC04_0002_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC04_00/WPA_WLC04_0003.WPA_WLC04_0003_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC04_02/WPA_WLC04_0207.WPA_WLC04_0207_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC04_02/WPA_WLC04_0208.WPA_WLC04_0208_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC04_02/WPA_WLC04_0209.WPA_WLC04_0209_C"));
    static_assert(!handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC04_00/WPA_WLC04_0000.WPA_WLC04_0000_C"));
    static_assert(!handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC00_03/WPA_WLC00_0309.WPA_WLC00_0310_C"));
    static_assert(handgun::dualOnlyLauncher(L"/Game/Product/Weapon/WLC/WLC01_00/WPA_WLC01_0001.WPA_WLC01_0001_C"));
    static_assert(handgun::dualOnlyLauncher(L"/Game/Product/Weapon/WLC/WLC01_02/WPA_WLC01_0207.WPA_WLC01_0207_C"));
    static_assert(handgun::dualOnlyLauncher(L"/Game/Product/Weapon/WLC/WLC01_03/WPA_WLC01_0310.WPA_WLC01_0310_C"));
    static_assert(!handgun::dualOnlyLauncher(L"/Game/Product/Weapon/WLC/WLC01_01/WPA_WLC01_0103.WPA_WLC01_0103_C"));
    static_assert(!handgun::dualOnlyLauncher(L"/Game/Product/Weapon/WLC/WLC02_02/WPA_WLC02_0208.WPA_WLC02_0208_C"));
    static_assert(handgun::dualFirePath(true,60)==handgun::dualFirePath(true,105));
    for(int hz:{30,60,120,240}) for(int pose:{3,4}){
        handgun::RepeatWindow timer;
        double dt=1./hz;
        timer.step(0,60,2,pose,hz,dt,0,false,0,0,false,true,true);
        int held=0;
        while(timer.step(3,60,2,pose,hz,dt,held*dt,true,0,0,true,true,true)){
            ++held; assert(held<32);
        }
        assert(held==(hz==240 ? 25 : hz==120 ? 11 : hz==60 ? 3 : 0));
    }
    static_assert(!handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC01_00/WPA_WLC01_0001.WPA_WLC01_0001_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC51_00/WPA_WLC51_0001.WPA_WLC51_0001_C"));
    static_assert(handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC51_05/WPA_WLC51_0510.WPA_WLC51_0510_C"));
    static_assert(!handgun::isWG3Semi(L"/Game/Product/Weapon/WLC/WLC53_00/WPA_WLC53_0001.WPA_WLC53_0001_C"));
    static_assert(handgun::dualWG1(true,105) && handgun::dualWG1(true,120));
    static_assert(handgun::dualFirePath(true,105)==handgun::dualFirePath(true,158));
    for(int hz:{30,60,120,240}) for(int rate:{90,105,120}){
        const bool wg3Semi=rate==90;
        auto holds=[&](int trigger,int pose,bool matched,float tail,bool dual=false,bool blastSpear=false){
            handgun::RepeatWindow timer;
            double dt=1./hz;
            timer.step(0,rate,trigger,pose,hz,dt,0,false,0,0,false,!wg3Semi,dual,false,false,wg3Semi,blastSpear);
            int held=0;
            while(timer.step(3,rate,trigger,pose,hz,dt,held*dt,true,1,tail,matched,!wg3Semi,dual,false,false,wg3Semi,blastSpear)){
                ++held;assert(held<32);
            }
            return held;
        };
        assert(!holds(3,0,true,0) && !holds(2,3,true,0) && !holds(2,0,false,0));
        assert(!holds(2,0,true,.08f));
        int expected=wg3Semi ? hz/10-3 : hz==240 ? 25 : hz==120 ? 11 : hz==60 ? 3 : 0;
        assert(holds(2,0,true,0)==expected);
        if(rate==105) assert(holds(2,0,true,.06f)==expected);
        const int dualExpected=hz==240 ? 24 : hz==120 ? 10 : hz==60 ? 3 : 0;
        for(int pose:{3,4}){
            assert(holds(2,pose,true,0,true)==dualExpected);
            if(wg3Semi){
                assert(holds(2,pose,true,0,true,true)==(hz==60 ? 4 : dualExpected));
                assert(!holds(3,pose,true,0,true,true));
                assert(!holds(2,pose,false,0,true,true));
            }
            assert(!holds(3,pose,true,0,true));
            assert(!holds(2,pose,false,0,true));
            assert(!holds(2,pose,true,.08f,true));
            if(rate==105) assert(holds(2,pose,true,.03f,true)==dualExpected);
        }
        assert(!holds(2,0,true,0,true));
    }
    // Three and four holds measured 439.75 and 466.75 ms. Average the
    // first-shot holds across reloads, even if the empty shot skips recovery.
    for(int pose:{3,4}) for(bool emptyRecovery:{false,true}){
        handgun::RepeatWindow timer;
        auto shot=[&](double now,bool matched){
            auto tick=[&](int state,double t){
                return timer.step(state,90,2,pose,60,1./60,t,state==3,0,0,matched,
                                  false,true,false,false,true,true);
            };
            tick(0,now-1./60);
            int held=0;
            while(tick(3,now+held/60.)){++held;assert(held<=4);}
            return held;
        };
        int total=0;
        for(int i=0;i<16;++i){
            double t=2.1*i;
            assert(!shot(t-.2,false));
            int first=shot(t,true);
            assert(first==(i%2 ? 3 : 4));
            total+=first;
            assert(shot(t+.45,emptyRecovery)==(emptyRecovery ? first : 0));
        }
        assert(total==56);
    }
    std::cout<<"Dual Blast Spear fractional holds across reloads passed\n";
    std::cout<<"Abaddon and WG3 semi-auto launcher timing and exclusions passed\n";
    std::cout<<"GL6 family paths, timing, cooldown overlap and exclusions passed\n";
    for(int fps:{30,60,120,240}){
        handgun::RepeatWindow timer;
        double dt=1./fps;
        for(int repeat=0;repeat<10;++repeat){
            timer.step(0,160,3,0,fps,dt,0,false,0,0,false,true);
            float left=timer.bullet(2,160,3,0,fps,dt,0,.1f,true,true);
            timer.step(2,160,3,0,fps,dt,0,false,0,0,true,true);
            if(fps==30){
                assert(!left && !timer.step(3,160,3,0,fps,dt,.13,true,1,0,true,true));
                continue;
            }
            assert(left>.095f && left<.107f);
            int ticks=0;
            do{
                left-=float(dt); ++ticks;
                assert(!timer.bullet(2,160,3,0,fps,dt,ticks*dt,left,true,true));
            }while(left>0);
            assert(!timer.bullet(2,160,3,0,fps,dt,ticks*dt,.1f,true,true));
            int held=0;
            while(timer.step(3,160,3,0,fps,dt,(ticks+held)*dt,true,1,0,true,true)){
                ++held; assert(held<40);
            }
            assert(ticks==(fps==60?6:fps==120?13:26));
            assert(std::abs(ticks*dt-32./300.)<=.5*dt);
            // Preserve the original recovery hold at each cap.
            assert(held==(fps==60?3:fps==120?9:22));
        }
    }
    for(int i=0;i<6;++i){
        handgun::RepeatWindow timer;
        timer.phase=0;
        assert(!timer.bullet(2,i==0?225:160,i==1?4:3,i==2?3:0,240,.004,0,i==3?.09f:.1f,i!=4,i!=5));
        timer.phase=2;
        assert(!timer.step(3,160,3,0,240,.004,.12,true,1,0,true,true));
    }
    std::cout<<"Al-Nassr pair spacing, recovery and exclusions passed\n";
    static_assert(handgun::wg1Rate(L"/Game/Product/Weapon/WAS/WAS51_00/WPA_WAS51_0000.WPA_WAS51_0000_C")==250);
    static_assert(handgun::crimsonRoar(L"/Game/Product/Weapon/WLC/WLC53_00/WPA_WLC53_0001.WPA_WLC53_0001_C"));
    static_assert(!handgun::crimsonRoar(L"/Game/Product/Weapon/WLC/WLC53_01/WPA_WLC53_0105.WPA_WLC53_0105_C"));
    for(int fps:{30,60,120,240}) for(bool lupus:{false,true}) for(int pose:{0,3,4}){
        const bool dual=pose!=0;
        handgun::RepeatWindow timer;
        const int rpm=lupus?250:90,trigger=lupus?4:3;
        const double dt=1./fps;
        timer.step(0,rpm,trigger,pose,fps,dt,0,false,0,0,false,lupus,dual);
        assert(!timer.bullet(2,rpm,trigger,pose,fps,dt,0,.1f,false,lupus,dual));
        assert(!timer.bullet(2,rpm,trigger,1,fps,dt,0,.1f,true,lupus,dual));
        int ticks=0,held=0;
        for(int i=0;i<trigger-2;++i){
            float left=timer.bullet(2,rpm,trigger,pose,fps,dt,ticks*dt,.1f,true,lupus,dual);
            timer.step(2,rpm,trigger,pose,fps,dt,ticks*dt,false,0,0,true,lupus,dual);
            if(fps==30){assert(!left);break;}
            assert(left>.1f && left<.13f);
            while(left>0){
                left-=float(dt);
                ++ticks;
                assert(!timer.bullet(2,rpm,trigger,pose,fps,dt,ticks*dt,left,true,lupus,dual));
            }
        }
        while(timer.step(3,rpm,trigger,pose,fps,dt,(ticks+held)*dt,true,1,0,true,lupus,dual)){
            ++held;assert(held<33);
        }
        if(fps==30){assert(!held);continue;}
        const int nativeRecovery=dual ? (lupus ? int(std::ceil(.12*fps))+3 : fps/3+4)
                                      : (lupus?fps/6:2*fps/3)+3;
        const double target=dual ? (lupus?12.367/26:5.266/9) : (lupus?6.634/13:53./60);
        if(dual && fps==240) assert(ticks==(lupus?58:29));
        assert(std::abs((ticks+held+nativeRecovery)*dt-target)<=dt);
    }
    std::cout<<"Lupus and Crimson Roar burst spacing and recovery passed\n";

    // Replay the observed Long Stroke overlap, including post-tick restores.
    for(float left:{.0253f,.0206f,.022f,.0152f,.0188f,.0166f}){
        handgun::RepeatWindow timer;
        timer.step(0,240,2,0,240,1./240,0,false,1,left,false);
        for(int i=0;i<24;++i){
            assert(timer.step(3,240,2,0,240,1./240,i/240.,true,1,left,true));
            left=std::max(0.f,left-1.f/240);
            assert(timer.sameCooldown(left) && !timer.sameCooldown(.25f));
        }
        assert(!timer.step(3,240,2,0,240,1./240,.1,true,1,left,true));
    }
    for(int rpm:{240,270,341,360}){
        handgun::RepeatWindow timer;
        timer.step(0,rpm,2,0,240,.004,0,false,1,0,false);
        assert(timer.step(3,rpm,2,0,240,.004,.004,true,1,.02f,true)==(rpm==240));
        assert(!timer.step(3,rpm,2,0,240,.004,.008,true,1,.021f,true));
        assert(!timer.step(3,rpm,2,0,240,.004,.012,true,1,0,true));
    }
    std::cout<<"Handgun cadence, 30 FPS bypass, dual and automatic exclusions passed\n";
    assert(useCoopTiming(true,240) && !useCoopTiming(false,240) && !useCoopTiming(true,120));
    for(bool coop:{false,true}) for(bool air:{false,true}){
        const bool eligible=coop || !air;
        assert(lightStart(-1,1,240,.004,coop,air,false,true,true)==(eligible?1.:-1.));
        assert(lightStart(1,1.18,240,.004,coop,air,false,false,false)==(eligible?1.:-1.));
        assert(lightStart(1,1.18,240,.004,coop,air,true,false,false)<0);
        assert(lightStart(1,1.18,240,.004,coop,air,false,true,false)<0);
        assert(lightStart(1,1.18,30,.033,coop,air,false,true,true)<0);
        assert(lightStart(1,1.36,240,.004,coop,air,false,false,false)<0);
    }
    assert(lightStart(1,1.1,120,.008,true,true,false,false,false)<0);
    assert(lightStart(1,1.1,240,.03,true,false,false,false,false)<0);
    assert(press(30)==.05 && press(60)==.05 && press(120)==.025 && press(240)==.0125);
    std::cout<<"Swap, 4 firing branches, 57 aiming profiles, initialization, conflicts and press timing passed\n";
}
