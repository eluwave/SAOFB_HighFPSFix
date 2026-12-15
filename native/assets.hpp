#pragma once
#include <chrono>
struct Branch {
    Path path;
    int frame,span,dest;
    bool pending=true,active=false,stopped=false;
    int attempts{};
    double applied{};
    void apply(double shift) {
        if(stopped || (!pending && (!active || (std::abs(shift-applied)<.002 && !(shift==0 && applied!=0))))) return;
        Obj a=findObject(path);
        if(!a){pending=active=false;return;}
        active=false; pending=++attempts<6;
        if(number(a,L"action_id")!=301 || number(a,L"layer_index")!=2) return;
        auto events=read<Array>(a,L"action_events");
        if(!events.ok(2048)) return;
        Obj match{};
        for(int i=0;i<events.size;++i){
            Obj e=valid(static_cast<Obj*>(events.data)[i]);
            if(!e || read<Byte>(e,L"is_invalidate",1) || number(e,L"start_frame")!=frame || number(e,L"num_frames")!=span) continue;
            Obj state=ref(e,L"notify_state");
            if(number(state,L"action_id")!=dest || (dest==43 && (number(state,L"early_frame")!=6 || !closeTo(read<float>(state,L"early_time"),.2)))) continue;
            if(match){stopped=true;return;}
            match=e;
        }
        auto x=field<float>(match,L"start_time"),y=field<float>(match,L"end_time");
        if(!x || !y) return;
        double start=frame/30.,end=(frame+span)/30.;
        auto matches=[&](double delta){return closeTo(*x,start+delta) && closeTo(*y,end+(dest==43?0:delta));};
        if(!matches(0) && !matches(applied)){stopped=true;logFix(L"Custom firing action preserved");return;}
        float oldX=*x,oldY=*y;
        *x=float(start+shift);
        if(dest!=43) *y=float(end+shift);
        if(!matches(shift)){*x=oldX;*y=oldY;stopped=true;return;}
        if(!applied) logFix(std::wstring(L"Firing action active ")+std::wstring(path));
        active=true;pending=false;attempts=0;applied=shift;
    }
};
struct Assets {
    std::vector<Profile> aim=profiles();
    Branch playerActions[4]={
        {L"/Game/Product/Character/Human/Common/Action/WSR/ACT_AF1_WSR_WG1_FireAdditive_WSR06.ACT_AF1_WSR_WG1_FireAdditive_WSR06",4,1,42},
        {L"/Game/Product/Character/Human/Common/Action/WSR/ACT_AF1_WSR_WG1_FireAdditive_WSR04.ACT_AF1_WSR_WG1_FireAdditive_WSR04",8,1,42},
        {L"/Game/Product/Character/Human/Common/Action/WSR/ACT_AF1_WSR_WG1_FireAdditive.ACT_AF1_WSR_WG1_FireAdditive",15,1,42},
        {L"/Game/Product/Character/Human/Common/Action/WSG/ACT_AF1_WSG_WG1_FireAdditive.ACT_AF1_WSG_WG1_FireAdditive",1,21,43}
    };
    double retry{},refresh{};
    int applied{};
    bool stopped{};
    void swap(double now,int hold){
        if(stopped || hold<2 || now<retry || (hold==applied && now<refresh)) return;
        refresh=now+.25;
        auto tap=field<int>(findObject(L"/Game/Product/Character/Human/Common/Command/CMD_Human_WeaponChange.CMD_Human_WeaponChange"),L"m_button_keep_frame");
        auto disarm=field<int>(findObject(L"/Game/Product/Character/Human/Common/Command/CMD_Human_WeaponDisarm.CMD_Human_WeaponDisarm"),L"m_button_keep_frame");
        if(!tap || !disarm){
            if(!retry) logFix(L"Waiting for swap assets");
            retry=refresh;return;
        }
        if((*tap!=9 && (!applied || *tap!=applied-1)) || (*disarm!=10 && *disarm!=12 && (!applied || *disarm!=applied))){
            stopped=true;logFix(L"Unexpected swap thresholds, preserving other mod values");return;
        }
        *tap=hold-1;*disarm=hold;
        if(!applied) logFix(L"Native swap timing active");
        applied=hold;
    }
    void created(Path key){
        for(auto& a:playerActions) if(a.path==key){a.pending=true;a.active=false;a.attempts=0;}
        for(auto& p:aim) if(p.path==key){p.wake();p.applied=0;}
    }
    void family(Path cls,double now){
        auto pos=cls.find(L"/Character/Enemy/");
        if(pos==Path::npos) return;
        auto end=cls.find(L'/',pos+20);
        if(end==Path::npos) return;
        for(auto& p:aim) if(p.path.starts_with(cls.substr(0,end+1))){
            bool arrived=now-p.seen>10;p.seen=now;
            if(!arrived && now<p.check) continue;
            p.check=now+3;
            if(p.active) p.confirm=now;
            else if(!p.pending && (p.attempts<12 || arrived)) p.wake();
        }
    }
    bool homing(Profile& p,Obj a,double exponent){
        if(number(a,L"action_id")!=p.id || number(a,L"layer_index")!=p.layer) return false;
        auto list=read<Array>(a,L"action_events");
        if(!list.ok(2048)) return false;
        struct Edit {Window* w;Obj n;float *x,*y,oldX,oldY;};
        std::vector<Edit> edits;
        for(int i=0;i<list.size;++i){
            Obj e=valid(static_cast<Obj*>(list.data)[i]);
            if(!e || read<Byte>(e,L"is_invalidate",1)) continue;
            Obj n=ref(e,L"notify_state");
            if(typePath(n)!=L"/Script/VOS_Product.VGANSAimHoming") continue;
            auto w=std::find_if(p.windows.begin(),p.windows.end(),[&](auto& v){
                return number(e,L"start_frame")==v.frame && number(e,L"num_frames")==v.span && read<Byte>(e,L"is_loop_event",2)==Byte(v.loop);
            });
            if(w==p.windows.end()) return false;
            for(auto& prev:edits) if(prev.w==&*w || prev.n==n) return false;
            auto x=field<float>(n,L"start_rate"),y=field<float>(n,L"end_rate");
            if(!x || !y) return false;
            if(!(closeTo(*x,w->first) && closeTo(*y,w->last)) &&
                !(p.applied && w->address==addr(n) && closeTo(*x,scale(w->first,p.applied)) && closeTo(*y,scale(w->last,p.applied)))) return false;
            edits.push_back({&*w,n,x,y,*x,*y});
        }
        if(edits.size()!=p.windows.size()) return false;
        for(auto& edit:edits){
            *edit.x=float(scale(edit.w->first,exponent));*edit.y=float(scale(edit.w->last,exponent));
            if(!closeTo(*edit.x,scale(edit.w->first,exponent)) || !closeTo(*edit.y,scale(edit.w->last,exponent))){
                for(auto& undo:edits){*undo.x=undo.oldX;*undo.y=undo.oldY;}
                return false;
            }
        }
        for(auto& edit:edits) edit.w->address=addr(edit.n);
        return true;
    }
    // Keep at most one outstanding check per action. A new measurement
    // updates the target for unfinished work without restarting the queue.
    std::deque<size_t> jobs;
    double fps{};
    static constexpr size_t branches=4;
    void schedule(double now,double measured){
        fps=measured;
        auto enqueue=[&](size_t index){
            if(std::find(jobs.begin(),jobs.end(),index)==jobs.end()) jobs.push_back(index);
        };
        for(size_t i=0;i<branches;++i) if(playerActions[i].pending || playerActions[i].active) enqueue(i);
        for(size_t i=0;i<aim.size();++i) if(aim[i].due(now,power(fps))) enqueue(branches+i);
    }
    void checkAction(size_t index,double now){
        if(index<branches){playerActions[index].apply(shift(fps));return;}
        auto& p=aim[index-branches];
        double exponent=power(fps);
        if(!p.due(now,exponent)) return;
        Obj a=findObject(p.path);
        if(!a){
            // A missing package has no partially initialized data to retry.
            // Creation or a matching AI controller will wake the profile.
            p.pending=p.active=false;p.confirm=0;p.attempts=0;
            return;
        }
        if(!homing(p,a,exponent)){
            p.retry();
            if(!p.pending) logFix(L"Skipped mismatched aim profile "+std::wstring(p.path));
            return;
        }
        if(!p.active && p.path.find(L"ACT_EN001_A_Fire.")!=Path::npos)
            Output::send<LogLevel::Normal>(STR("[HighFPSFix] aim verified ACT_EN001_A_Fire fps={:.1f}\n"),fps);
        p.confirm=p.confirm && now>=p.confirm?0:now+1;
        p.applied=exponent;p.attempts=0;p.pending=false;p.active=true;
    }
    void step(double now){
        if(jobs.empty()) return;
        using Clock=std::chrono::steady_clock;
        const auto deadline=Clock::now()+std::chrono::microseconds(400);
        // At 240 FPS process one action per frame. Allow more work at
        // lower caps while checking the elapsed time between actions.
        int limit=std::clamp(int(std::ceil(144/std::max(fps,1.))),1,16);
        do {
            size_t index=jobs.front();jobs.pop_front();
            checkAction(index,now);
        } while(!jobs.empty() && --limit && Clock::now()<deadline);
    }
};
