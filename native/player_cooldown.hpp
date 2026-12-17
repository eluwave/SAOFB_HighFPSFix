#pragma once
#include "spread.hpp"
// Experimental 1.9.0 player-only cooldown. Never edit shared range data.
struct HandgunTiming {
    Link weapon{};
    double previous=-1;
    int rate{};
    bool wg1{},dual{},supportsDual{},edge{},ninja{},wg3Semi{},dualOnlyLauncher{};
    handgun::RepeatWindow clock{};
    bool checkSpread{};
    Link spreadOwner{};
    Byte spreadPosture{};
    uintptr_t pendingRow{};
    float recoilBefore{},focusBefore{},stepDt{};
    spread::Row spreadRow{};
    static bool spreadCompatible(){
        // Weapon tick, recoil decay/store, ADS convergence and spread sum.
        constexpr Byte callSite[]={0x48,0x89,0xd9,0xe8,0x61,0x24,0x31,0xfa};
        constexpr Byte decay[]={0xf3,0x0f,0x59,0x83,0xec,6,0,0,0x48,0x8b,0xcf,0x48,0x8b,7,0xf3,0x0f,0x11,0x83,0xec,6,0,0};
        constexpr Byte focus[]={0xf3,0x0f,0x10,0x83,0x78,6,0,0,0xf3,0x0f,0x10,0x8e,0x94,0,0,0};
        constexpr Byte sum[]={0xf3,0x0f,0x58,0xbd,0x78,6,0,0,0xf3,0x0f,0x58,0xfe};
        return !memcmp(reinterpret_cast<void*>(base+0x60b4377),callSite,sizeof callSite) &&
               !memcmp(reinterpret_cast<void*>(base+0x3c68b0),decay,sizeof decay) &&
               !memcmp(reinterpret_cast<void*>(base+0x3c68e8),focus,sizeof focus) &&
               !memcmp(reinterpret_cast<void*>(base+0x607d685),sum,sizeof sum);
    }
    // 0x60a49e0 redirects off-hand impulses to a weakly referenced
    // primary. Only follow a validated pair on this same local pawn.
    Obj primary(Obj current){
        auto a=addr(current);
        if(recovery::get<Byte>(a,0x668)!=4) return current;
        constexpr Byte redirect[]={0x48,0x8d,0x88,0x0c,8,0,0,0xe8,0x24,0xa1,0x13,0xfb};
        if(memcmp(reinterpret_cast<void*>(base+0x60a49e0),redirect,sizeof redirect)) return nullptr;
        int index=recovery::get<int>(a,0x80c),serial=recovery::get<int>(a,0x810);
        if(!serial || index<=0 || index>=FUObjectArray::GetNumElements()) return nullptr;
        auto item=FUObjectArray::IndexToObject(index);
        if(!item || !item->IsValid(false) || item->GetSerialNumber()!=serial) return nullptr;
        auto other=static_cast<Obj>(item->GetUObject());
        if(!other || other->GetClassPrivate()!=current->GetClassPrivate() ||
           recovery::get<Byte>(addr(other),0x668)!=3 ||
           recovery::get<Obj>(a,0x98)!=recovery::get<Obj>(addr(other),0x98)) return nullptr;
        return other;
    }
    void captureSpread(Obj current,float delta){
        if(!spread::timeOk(delta)) return;
        auto target=primary(current);
        if(!target || !spreadOwner.bind(target)) return;
        auto w=addr(target);
        spreadPosture=recovery::get<Byte>(w,0x668);
        __try {
            auto row=recovery::get<uintptr_t>(w,0x640);
            if(row<65536 || row%4 || !spread::active(spreadPosture,recovery::get<Byte>(row,0x68))) return;
            memcpy(&spreadRow,reinterpret_cast<void*>(row+0x90),sizeof spreadRow);
            recoilBefore=recovery::get<float>(w,0x6ec);
            focusBefore=recovery::get<float>(w,0x678);
            stepDt=delta;
            pendingRow=row;
        } __except(EXCEPTION_EXECUTE_HANDLER){pendingRow=0;}
    }
    void finishSpread(){
        const auto row=pendingRow;
        pendingRow=0;
        auto w=live(spreadOwner);
        auto current=live(weapon);
        if(!w || !current || primary(current)!=w || recovery::get<uintptr_t>(addr(w),0x640)!=row ||
           recovery::get<Byte>(addr(w),0x668)!=spreadPosture) return;
        auto& value=*reinterpret_cast<float*>(addr(w)+0x6ec);
        auto& focus=*reinterpret_cast<float*>(addr(w)+0x678);
        float fixed=spread::recoil(recoilBefore,value,spreadRow.hip,stepDt);
        if(fixed==value) fixed=spread::recoil(recoilBefore,value,spreadRow.ads,stepDt);
        if(fixed!=value) value=fixed;
        float aimed=spread::focus(focusBefore,focus,spreadRow,stepDt);
        if(aimed!=focus) focus=aimed;
    }
    bool masked{};
    // Pair each pre-tick edit with a post-tick restore. A reset or action
    // change takes precedence, even if the player switches guns mid-frame.
    void restore(bool post=false){
        if(post && pendingRow) finishSpread();
        pendingRow=0;
        if(!masked) return;
        masked=false;
        if(auto w=live(weapon)){
            auto a=addr(w);
            if(recovery::get<int>(a,0x6d4)==3 && recovery::get<Byte>(a,0x6e0)==0 &&
               recovery::get<Byte>(a,0x6c9)<=1 && clock.sameCooldown(recovery::get<float>(a,0x6e4)))
                *reinterpret_cast<Byte*>(a+0x6e0)=1;
        }
    }
    static bool burstCompatible(){
        constexpr Byte complete[]={0xc7,0x83,0xd4,6,0,0,3,0,0,0,0x40,0x88,0xb3,0xe0,6,0,0,
                                   0xc7,0x83,0x88,6,0,0,0,0,0,0};
        constexpr Byte countdown[]={0xf3,0x0f,0x10,0x81,0xdc,6,0,0,0xf3,0x0f,0x5c,0xc2,
                                    0xf3,0x0f,0x11,0x81,0xdc,6,0,0};
        constexpr Byte reset[]={0xc7,0x83,0xdc,6,0,0,0xcd,0xcc,0xcc,0x3d};
        return !memcmp(reinterpret_cast<void*>(base+0x3b3bf1),complete,sizeof complete) &&
               !memcmp(reinterpret_cast<void*>(base+0x3b3906),countdown,sizeof countdown) &&
               !memcmp(reinterpret_cast<void*>(base+0x3b3b9a),reset,sizeof reset);
    }
    static bool dualCompatible(){
        // Native release checks posture 3/4 and skips automatic triggers.
        constexpr Byte check[]={0x2c,3,0xf3,0x0f,0x5e,0xc1,0x3c,1,0x77,0x13,0x48,0x85,0xc9,
                                0x74,6,0x80,0x79,0x68,1,0x74,8,0xf3,0x0f,0x59,5,0x68,0x83,0x83,0xfd};
        return !memcmp(reinterpret_cast<void*>(base+0x60916b7),check,sizeof check);
    }
    static bool compatible(){
        constexpr Byte shot[]={0xc6,0x83,0xe0,6,0,0,1,0x89,0xb3,0xd4,6,0,0};
        constexpr Byte clear[]={0x44,0x88,0xb3,0xe0,6,0,0};
        constexpr Byte fired[]={0x0f,0xb6,0xbe,0xe0,6,0,0};
        constexpr Byte reset[]={0x4c,0x89,0xb3,0xd4,6,0,0,0x44,0x89,0xb3,0xdc,6,0,0};
        constexpr Byte tick[]={0xf3,0x0f,0x10,0x83,0xe4,6,0,0,0x48,0x89,0xd9,0xf3,0x0f,0x5c,0xc6};
        constexpr Byte test[]={0x0f,0x2e,0xb0,0xe4,6,0,0};
        return !memcmp(reinterpret_cast<void*>(base+0x3b3b49),shot,sizeof shot) &&
               !memcmp(reinterpret_cast<void*>(base+0x3adc38),clear,sizeof clear) &&
               !memcmp(reinterpret_cast<void*>(base+0x3ddc19),fired,sizeof fired) &&
               !memcmp(reinterpret_cast<void*>(base+0x3ade7b),reset,sizeof reset) &&
               !memcmp(reinterpret_cast<void*>(base+0x60b4357),tick,sizeof tick) &&
               !memcmp(reinterpret_cast<void*>(base+0x3ddba5),test,sizeof test);
    }
    static bool range(uintptr_t w,int& trigger,int& rpm){
        __try {
            auto row=recovery::get<uintptr_t>(w,0x640);
            if(row<65536 || row%4) return false;
            trigger=recovery::get<Byte>(row,0x68);
            rpm=recovery::get<int>(row,0x74);
            return true;
        } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    void update(Obj local,double now,double fps,float delta){
        static const bool supported=compatible();
        const double dt=now-previous;
        previous=now;
        if(!supported || !local || !(fps>=45 && dt>0 && dt<.025)){clock={};return;}
        auto pc=ref(local,L"PlayerController"),pawn=ref(pc,L"Pawn");
        if(!pawn || ref(pawn,L"Controller")!=pc ||
           !field<Array>(pawn,L"m_weapon_actor_components")){clock={};return;}
        auto w=valid(call<Obj>(pawn,L"GetCurrentWeapon"));
        if(!w){clock={};return;}
        if(w!=live(weapon)){
            clock={};rate=0;checkSpread=false;
            Link fresh{};
            if(!fresh.bind(w)) return;
            weapon=fresh;
            const auto path=typePath(w);
            edge=handgun::miasmaEdge(path);
            ninja=handgun::glNinja(path);
            dualOnlyLauncher=handgun::dualOnlyLauncher(path);
            wg3Semi=dualOnlyLauncher || handgun::isWG3Semi(path);
            rate=handgun::wg1Rate(path);
            wg1=rate!=0;
            if(!wg1) rate=(wg3Semi || handgun::crimsonRoar(path)) ? 90 : handgun::rate(path);
            if(!rate) rate=handgun::dualPumpRate(path);
            const bool pump=rate==66 || rate==78;
            supportsDual=(wg3Semi || pump || handgun::dualWG1(wg1,rate) || handgun::dualPistol(rate) ||
                         handgun::supportsDualBurst(wg1,rate)) && dualCompatible();
            if((pump || dualOnlyLauncher) && !supportsDual) rate=0;
            if(!wg3Semi && handgun::burstGaps(wg1,rate) && !burstCompatible()) rate=0;
            const bool candidate=spread::supported(path) && spreadCompatible();
            if(!rate && !candidate) return;
            auto cls=w->GetClassPrivate();
            if(!cls || cls->GetPropertiesSize()<0x870 ||
               field<Obj>(w,L"m_bullet")!=reinterpret_cast<Obj*>(addr(w)+0x560)){
                rate=0;return;
            }
            checkSpread=candidate;
        }
        if(checkSpread) captureSpread(w,delta);
        if(!rate) return;
        const int phase=recovery::get<int>(addr(w),0x6d4);
        const int posture=recovery::get<Byte>(addr(w),0x668);
        // A handgun can switch between WG2 and WG5 on the same actor.
        // Never carry an active hold across the posture change.
        const bool useDual=supportsDual && handgun::dualPosture(posture);
        if(dual!=useDual){clock={};dual=useDual;}
        if((dualOnlyLauncher || (wg1 && rate==150)) && !dual) return;
        const float remaining=recovery::get<float>(addr(w),0x6e4);
        const int prior=clock.phase;
        int trigger=-1,rpm=0;
        const bool inBurst=!wg3Semi && phase==2 && handgun::burstGaps(wg1,rate);
        if((phase==3 || inBurst) && !range(addr(w),trigger,rpm)){clock={};return;}
        const int fired=recovery::get<Byte>(addr(w),0x6e0);
        const int recovering=recovery::get<Byte>(addr(w),0x6c9);
        const bool entering=phase==3 && prior!=3;
        const bool inspect=inBurst || entering || (clock.deadline>=0 && phase==3);
        const auto active=inspect ? action(ref(pawn,L"m_action_component"),wg1,
                                           handgun::dualFirePath(dual,rate),!dual && rate==90) : Action{};
        const bool matched=dual ? active.wg5 : rate==90 ? active.wg3 : wg1 ? active.wg1 : active.pistol;
        if(inBurst){
            auto& timer=*reinterpret_cast<float*>(addr(w)+0x6dc);
            const float adjusted=clock.bullet(phase,rpm==rate?rpm:0,trigger,posture,fps,dt,now,timer,matched,wg1,dual);
            if(adjusted>0) timer=adjusted;
        }
        const bool hold=clock.step(phase,rpm==rate?rpm:0,trigger,posture,fps,dt,now,
                                   fired==1,recovering,remaining,matched,wg1,dual,edge,ninja,wg3Semi,dualOnlyLauncher);
        if(hold){
            masked=true;
            *reinterpret_cast<Byte*>(addr(w)+0x6e0)=0;
        }
    }
};
