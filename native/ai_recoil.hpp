#pragma once
#include "spread.hpp"
// Game thread only. Reuse the controller rotation, never enumerate the world
// or query NPC state from a projectile worker.
struct AiRecoil {
    struct Entry {
        Link controller,pawn,component,weapon;
        Obj *controlled{},*owner{},*child{};
        double expires{};
        uintptr_t row{};
        float before{};
        Byte posture{};
        bool valid() const {
            return live(controller) && live(pawn) && live(component) && live(weapon) &&
                *controlled==pawn.object && *owner==controller.object && *child==weapon.object;
        }
    };
    Entry entries[64]{};
    float delta{};
    bool apply{};
    void observe(Obj controller,Obj pawn,double now){
        if(!apply) return;
        auto list=read<Array>(pawn,L"m_weapon_actor_components");
        if(!list.ok(64) || list.size>16 || !bullets::isAI(controller)) return;
        Entry b{};
        b.controlled=field<Obj>(controller,L"Pawn");
        b.owner=field<Obj>(pawn,L"Controller");
        if(!b.controlled || !b.owner || *b.controlled!=pawn || *b.owner!=controller ||
           !b.controller.bind(controller) || !b.pawn.bind(pawn)) return;
        for(int i=0;i<list.size;++i){
            auto component=static_cast<Obj*>(list.data)[i];
            if(!b.component.bind(component)) continue;
            b.child=field<Obj>(component,L"ChildActor");
            if(!b.child || !b.weapon.bind(*b.child)) continue;
            auto w=b.weapon.object;
            Entry* dest=nullptr;
            for(auto& e:entries){
                if(e.weapon.object==w && e.valid()){e.expires=now+2;dest=nullptr;break;}
                if(!dest && e.expires<=now) dest=&e;
            }
            if(!dest) continue;
            auto cls=w->GetClassPrivate();
            if(!cls || cls->GetPropertiesSize()<0x870 ||
               field<Obj>(w,L"m_bullet")!=reinterpret_cast<Obj*>(addr(w)+0x560)) continue;
            while(cls && cls->GetPathName()!=L"/Script/VOS_Product.VGWeaponActor") cls=cls->GetSuperClass();
            if(!cls) continue;
            b.expires=now+2;
            *dest=b;
        }
    }
    void begin(float dt,double now,double fps){
        delta=dt;
        apply=fps>=45 && spread::timeOk(dt);
        for(auto& e:entries){
            e.row=0;
            if(e.expires<=now || !apply) continue;
            if(!e.valid()){e.expires=0;continue;}
            auto a=addr(e.weapon.object);
            e.posture=recovery::get<Byte>(a,0x668);
            // Off-hand shots add recoil on the primary actor.
            if(e.posture==4) continue;
            e.before=recovery::get<float>(a,0x6ec);
            auto row=recovery::get<uintptr_t>(a,0x640);
            if(row>=65536 && row%4==0) e.row=row;
        }
    }
    static bool profile(uintptr_t row,spread::Row& data,Byte& trigger){
        __try {
            trigger=recovery::get<Byte>(row,0x68);
            memcpy(&data,reinterpret_cast<void*>(row+0x90),sizeof data);
            return true;
        } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    void finish(){
        for(auto& e:entries){
            auto row=e.row;e.row=0;
            if(!row || !e.valid()) continue;
            const auto a=addr(e.weapon.object);
            if(recovery::get<uintptr_t>(a,0x640)!=row || recovery::get<Byte>(a,0x668)!=e.posture) continue;
            auto& value=*reinterpret_cast<float*>(a+0x6ec);
            const float after=value;
            if(after<=0) continue;
            spread::Row data{};Byte trigger{};
            if(!profile(row,data,trigger)) continue;
            const float corrected=spread::aiRecoil(e.before,after,data,delta,e.posture,trigger,apply);
            if(corrected!=after && std::isfinite(corrected)) value=corrected;
        }
    }
};
