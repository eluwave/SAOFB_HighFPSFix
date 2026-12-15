#pragma once
struct Pause {
    Handle brain;
    uintptr_t controller{},target{};
    bool recovery{};
    int retries{};
    void release(){
        auto b=brain.get();
        if(b && !flag(b,L"IsComponentTickEnabled")){
            auto fn=b->GetFunctionByNameInChain(L"SetComponentTickEnabled");
            if(fn && fn->GetParmsSize()==1){Byte on=1;b->ProcessEvent(fn,&on);}
        }
    }
};
struct Boss {
    Handle controller;
    bool butcher{};
    uintptr_t pawnId{},target{},clockBrain{};
    double previous{},progress=-1,sample=-1;
    int lastId=-1,move=-1,ticks{},urgent{};
    bool moving{},finished{},rejected{};
    Point pos{};
    struct Transition {
        bool arrival{},pace{},nav{};
        uintptr_t target{};
        double time{};
        int passed{},urgent{},parallel{};
    };
    std::optional<Transition> pending;
    bool update(double now,double fps,std::optional<Pause>& pause){
        if(now<controller.due) return true;
        Obj c=controller.get(),pawn=ref(c,L"Pawn"),comp=ref(pawn,L"m_action_component");
        if(!c) return false;
        if(!pawn || !comp || !ref(pawn,L"m_ai_team") || !read<Byte>(pawn,L"m_team_id"))
            return !pawnId && now-controller.due<5.75;
        if((pawnId && pawnId!=addr(pawn)) || !enemy(pawn)) return false;
        if(!pawnId && typePath(pawn)!=(butcher?
            L"/Game/Product/Character/Enemy/BO/BO008/BC_BO008_01.BC_BO008_01_C":
            L"/Game/Product/Character/Enemy/BO/BO008/BC_BO008_00.BC_BO008_00_C")) return false;
        pawnId=addr(pawn);
        auto board=ref(c,L"m_bb_component"),brain=ref(c,L"BrainComponent");
        if(!board){lastId=move=-1;target=0;pending.reset();if(pause) pause->brain.due=0;return true;}
        auto key=[&](const wchar_t* name){return FName(name,FNAME_Find);};
        auto obj=valid(call<Obj>(board,L"GetValueAsObject",key(L"AttackTargetActor")));
        if(!obj) obj=ref(c,L"m_current_target");
        auto tid=addr(obj);
        auto current=location(pawn);
        auto act=action(comp);
        int id=act.id,status=call<Byte>(c,L"GetMoveStatus");
        double dt=now-previous;
        if(dt<0 || dt>.2){lastId=move=-1;target=0;moving=false;sample=-1;pending.reset();}
        bool inMotion=dt>0 && dt<=.2 && distance2(pos,current)>=400*dt*dt;
        bool arrival=move==3 && !status && id==5 && lastId==5;
        bool completed=!id && lastId>=600 && lastId<=609 && finished && !move && !status && !inMotion;
        bool calm=!call<Byte>(board,L"GetValueAsBool",key(L"AngryMode"));
        auto sequence=[&](const wchar_t* name){return call<int>(board,L"GetValueAsInt",key(name));};
        auto run=[&]{return arrival && calm && moving && obj && sequence(L"ActionSequence")==1 &&
            call<Byte>(board,L"GetValueAsBool",key(L"RunMove")) && distance2(current,location(obj))<=850*850;};
        auto normal=[&]{int n=sequence(L"ActionSequence2");return !n || (butcher && n==1);};
        if(pause && (pause->controller!=addr(c) || pause->brain.link.object!=brain || tid!=pause->target ||
            status || id<0 || id>5 || (pause->recovery && (id || !calm)) || (butcher && !calm))) pause->brain.due=0;
        bool available=!pause && brain && flag(brain,L"IsComponentTickEnabled") && call<float>(brain,L"GetComponentTickInterval")==0;
        bool paced=false;
        if(available && !rejected){
            if(sample<0 || now-sample>.2 || now<sample) pending.reset();
            int left=0,choice=0,arrivalTime=0,swing=0,expected=-1;
            if(pending && (pending->target!=tid || !calm || now<pending->time || now-pending->time>2.5)) pending.reset();
            if(pending){
                auto& t=*pending;
                double elapsed=now-t.time;
                if(!t.arrival && !t.nav && !id && !status && tid){
                    if(normal()) choice=sequence(L"ActionSequence");
                    if(!butcher || (choice>=1 && choice<=5)) left=us(.4-elapsed);
                }
                if(t.pace){
                    if(id<0 || id>5 || status || elapsed>=.2 || fps<=40) t.pace=false;
                    else {arrivalTime=us(5./30-elapsed);swing=us(.2-elapsed);expected=t.passed+2;}
                }
            }
            if(!ready(addr(brain))){bridge.arm(0);watched=0;rejected=true;logFix(L"Boss clock unavailable, using fallback");}
            else {
                watched=addr(brain);
                auto stats=bridge.arm(addr(brain),left,arrivalTime,expected,choice,swing);
                if(clockBrain!=addr(brain)){
                    clockBrain=addr(brain);ticks=stats.ticks;progress=sample=-1;pending.reset();
                    logFix(L"Boss decision clock armed");
                }
                if(stats.ticks>ticks) progress=now;
                ticks=stats.ticks;
                paced=progress>=0 && now-progress<.25;
                if(!paced){pending.reset();sample=-1;}
                else {
                    if(pending){
                        auto& t=*pending;
                        if(stats.urgent>t.urgent || stats.parallelPasses>t.parallel) t.pace=false;
                        if(status==3) t.nav=true;
                        if(id<0 || id>5 || (!t.arrival && id)) pending.reset();
                    }
                    if(sample>=0 && (arrival || completed) && tid && tid==target && calm){
                        pending=Transition{arrival,arrival && fps>40 && normal() && run(),false,tid,
                            completed?sample:now,stats.passed,completed?urgent:stats.urgent,stats.parallelPasses};
                    }
                    sample=now;urgent=stats.urgent;
                }
            }
        }
        // Fallback for the two verified stop transitions if the clock is unavailable.
        if(!paced && available && !status && tid && tid==target && fps>40 && dt>0 && dt<=.04 &&
           ((completed && !butcher && calm) || (run() && !sequence(L"ActionSequence2")))){
            double extra=completed?.4-12/fps:4./30-5/fps;
            auto fn=brain->GetFunctionByNameInChain(L"SetComponentTickEnabled");
            Pause h{};
            if(extra>=.5/fps && fn && fn->GetParmsSize()==1 && h.brain.link.bind(brain)){
                h.controller=addr(c);h.target=tid;h.recovery=completed;
                h.brain.path=brain->GetPathName();h.brain.due=now+extra-.5/fps;
                pause=h;Byte off{};brain->ProcessEvent(fn,&off);
            }
        }
        lastId=id;move=status;target=tid;finished=act.finished;pos=current;moving=inMotion;previous=now;
        return true;
    }
};
