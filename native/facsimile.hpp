#pragma once
#include "light_types.hpp"
struct Facsimile {
    Handle controller;
    uintptr_t pawnId{},targetId{};
    double last{},start=-1;
    int wasFire=-1;
    uint64_t serial{};
    unsigned held{};
    bool knownAim{},coop{};
    struct Snapshot {Point aim;double time,start;bool entered{},done{};std::optional<Point> undo;};
    std::optional<Snapshot> saved;
    static Point aim(Obj pawn){return call<Point>(pawn,L"GetAimInterest",Byte{},true);}
    static int replaceAim(Obj pawn,Point current,Point value){
        return replaceLight(addr(pawn),current,call<Point>(pawn,L"GetAimPosition",Byte{},true),value);
    }
    void restore(){
        auto previous=saved;saved.reset();
        if(!previous || !previous->undo) return;
        auto pawn=ref(controller.get(),L"Pawn");
        if(!pawn || addr(pawn)!=pawnId) return;
        auto current=aim(pawn);
        if(!memcmp(&current,&previous->aim,sizeof(Point))) replaceAim(pawn,current,*previous->undo);
    }
    void sample(Obj pawn,Obj target,double now,double dt,bool onset,bool paired,bool delayed,
                const pacing::FireReading& r){
        if(!paired || dt>=.025 || start<0 || (saved && saved->done)){restore();return;}
        if(!saved){
            const double elapsed=now-start;
            if(onset || !delayed || elapsed<.29-2./30-dt*.5 || elapsed>.245) return;
        }
        auto v=aim(pawn);
        if(!aim_storage::usable(v) || distance2(v,location(target))>62500){restore();return;}
        if(!saved){saved=Snapshot{v,now,start};return;}
        auto& f=*saved;
        if(now-f.time>.095 || (!onset && start!=f.start)){restore();return;}
        if(onset){f.done=true;return;}
        if(r.phase==2 && r.active==1) f.entered=true;
        if(!delayed && !f.entered){restore();return;}
        if(!memcmp(&v,&f.aim,sizeof(Point))) return;
        if(replaceAim(pawn,v,f.aim)!=1){restore();return;}
        f.undo=v;
        auto check=aim(pawn);
        if(memcmp(&check,&f.aim,sizeof(Point))){restore();return;}
    }
    bool update(double now,double fps,const Task* task,int slot){
        auto c=controller.get(),pawn=ref(c,L"Pawn");
        double dt=now-last;
        if(!pawn || addr(pawn)!=pawnId || player(pawn) || dt<0 || dt>.15) return false;
        auto target=targetOf(c),comp=ref(pawn,L"m_action_component");
        if(!target || !comp || addr(target)!=targetId || !player(target)) return false;
        if(!dt) return true;
        auto state=[&](Byte id){return call<Byte>(comp,L"HasActionState",id)!=0;};
        bool fire=state(13),onset=fire && wasFire==0;
        wasFire=fire;last=now;
        // No recovery to defer or aim to restore while idle.
        if(!onset && start<0 && !saved) return true;
        auto brain=addr(ref(c,L"BrainComponent"));
        const bool matched=onset && action(comp).pistol;
        const bool air=state(6) || state(7) || state(8);
        const bool interrupted=dt>=.05 || !enemy(pawn) || state(14) || state(17) ||
            state(18) || state(5) || !brain || brain==watched;
        // Remember verified quest shots during task discovery, but never
        // touch the behavior tree until its actual task and root are ready.
        start=lightStart(start,now,fps,dt,coop,air,interrupted || (!task && !coop),onset,matched);
        if(!task || interrupted || (air && !useCoopTiming(coop,fps)) || !ready(brain)){
            if(task) start=-1;
            serial=0;restore();return true;
        }
        pacing::FireExchange exchange{};
        auto stats=shots.bridges[slot].arm(brain,addr(task->root.object),addr(task->link.object),
            start<0?0:us(.29-(now-start)),{addr(c),pawnId,targetId},GetCurrentThreadId(),&exchange);
        shots.tickets[slot]=brain;
        auto& r=exchange.previous;
        bool paired=serial && r.serial==serial;
        bool delayed=paired && stats.held==held+1;
        serial=exchange.issued;held=stats.held;
        if(knownAim) sample(pawn,target,now,dt,onset,paired && fps>=55,delayed,r);
        return true;
    }
};
