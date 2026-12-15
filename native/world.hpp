#pragma once
#include "tracking.hpp"
#include "facsimile.hpp"
#include "boss.hpp"
struct World {
    Observer observer;
    std::vector<Pending> incoming;
    std::vector<Task> tasks;
    std::vector<Handle> controllers;
    std::optional<Boss> boss;
    std::optional<Pause> pause;
    std::optional<Facsimile> pistol;
    std::set<std::wstring> reported;
    size_t cursor{};
    double lastLight=-10,desired=.05,previousFPS{},stableSince{};
    bool projectileFailed{};
    void receive(Assets& assets,double now,double fps){
        incoming.clear();
        {std::lock_guard lock(observer.guard);incoming.swap(observer.pending);}
        for(auto& event:incoming){
            auto& l=event.link;
            if(l.index<=0 || l.index>=FUObjectArray::GetNumElements()) continue;
            auto* item=FUObjectArray::IndexToObject(l.index);
            if(!item || item->GetUObject()!=l.object || !item->IsValid(false)) continue;
            if(!l.serial) l.serial=item->GetSerialNumber();
            auto o=live(l);
            if(!o) continue;
            auto path=o->GetPathName();
            if(event.kind==Kind::Asset){assets.created(path);continue;}
            if(event.kind==Kind::Input || event.kind==Kind::Service){
                if(path.find(L"BehaviorTreeManager_")==Path::npos) continue;
                std::erase_if(tasks,[&](auto& t){return t.path==path;});
                bool input=event.kind==Kind::Input;
                if(tasks.size()<512) tasks.push_back(Task{{l,path,now+(input?.35:.5)},input});
                continue;
            }
            if(path.find(L"PersistentLevel.")==Path::npos) continue;
            if(event.kind==Kind::Missile){missile(o,fps);continue;}
            if(!bullets::isAI(o)) continue;
            std::erase_if(controllers,[&](auto& h){return h.path==path;});
            if(controllers.size()<128) controllers.push_back({l,path,now+.1});
            auto cls=typePath(o);
            bool butcher=cls==L"/Game/Product/Character/Enemy/BO/BO008/AI/AIC_BO008_01.AIC_BO008_01_C";
            if(butcher || cls==L"/Game/Product/Character/Enemy/BO/BO008/AI/AIC_BO008_00.AIC_BO008_00_C")
                boss=Boss{{l,path,now+.25},butcher};
        }
    }
    const Task* syncTasks(double now,double fps){
        double value=now-lastLight<=2 ? press(fps):.05;
        if(fps!=previousFPS){previousFPS=fps;stableSince=now;}
        if(now-stableSince>=.55 || value==.05 || value==.025 || value==.0125 || std::abs(value-desired)>desired*.03)
            desired=value;
        std::erase_if(tasks,[&](Task& task){return !task.update(now,desired,fps>31);});
        const Task* selected{};
        for(auto& task:tasks) if(task.input && task.applied){
            if(!closeTo(task.applied,desired)) return nullptr;
            if(live(task.root) && task.get()){
                if(selected) return nullptr;
                selected=&task;
            }
        }
        return selected;
    }
    void inspect(Assets& assets,double now,double fps){
        Obj c{},pawn{};
        std::wstring cls;
        if(!controllers.empty()){
            if(!cursor || cursor>controllers.size()) cursor=controllers.size();
            auto& h=controllers[--cursor];
            if(now>=h.due){
                h.due=now+.4;
                c=h.get();
                if(!c) controllers.erase(controllers.begin()+cursor);
                else {
                    pawn=ref(c,L"Pawn");
                    if(pawn && !player(pawn) && (cls=typePath(pawn)).starts_with(L"/Game/Product/Character/")){
                        assets.family(cls,now);
                        if(!pistol && cls==lightType && enemy(pawn)){
                            auto target=targetOf(c);
                            if(target && player(target)){
                                pistol=Facsimile{h,addr(pawn),addr(target),now};
                                logFix(L"S-Type Light tracking active");
                            }
                        }
                    } else pawn=nullptr;
                }
            }
        }
        if(!projectileFailed){
            int result=bullets::sync(c,pawn,std::round(fps)>35);
            if(result<0){projectileFailed=true;logFix(L"AI projectile pacing unavailable");}
            if(result>0 && reported.insert(cls).second) logFix(L"AI projectile timing enabled for "+cls);
        }
    }
    void resume(double now){
        if(!pause || (boss && pause->controller==addr(boss->controller.link.object) && now<pause->brain.due)) return;
        try {pause->release();pause.reset();}
        catch(...){if(++pause->retries>=5) pause.reset();}
    }
    void update(Assets& assets,double now,double fps){
        resume(now);
        receive(assets,now,fps);
        auto task=syncTasks(now,fps);
        inspect(assets,now,fps);
        if(pistol){
            bool keep=false;
            try {keep=pistol->update(now,fps,task);}
            catch(...){logFix(L"Facsimile sample unavailable");}
            if(keep && pistol->last==now) lastLight=now;
            if(!keep){
                try {pistol->restore();}catch(...){}
                pistol.reset();light=0;fireBridge.arm(0,0,0,0);
            }
        }
        if(boss){
            bool keep=false;
            try {keep=boss->update(now,fps,pause);}
            catch(...){logFix(L"Boss reflection mismatch");}
            if(!keep){boss.reset();watched=0;bridge.arm(0);}
        }
        resume(now);
    }
};
