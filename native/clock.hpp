#pragma once
#include <algorithm>
#include <mutex>
#include <cstdint>
#include "recovery.hpp"

namespace pacing {
using namespace recovery;
struct Clock {
    ptr owner{}, ticket{};
    double phase{};
    int ticks{}, windows{}, deferred{}, passed{}, urgent{};
    int remainingUs{}, movementSlots{}, parallelPasses{};
    int arrivalUs{}, expectedPass{-1}, arrivalSlots{};
    int sequence{}, followSlots{}, followHits{}, lastChoice{};
    int selectionHits{}, selectionSlots{}, priorChoice{};
    int swingUs{}, swingStarts{}, swingFrames{};
    bool afterNested{};
    void arm(ptr brain,int remaining=0,int arrival=0,int expected=-1,int choice=0,int swing=0) {
        if (brain!=owner) { *this={}; owner=brain; }
        ticket=brain;
        remainingUs=remaining;
        arrivalUs=arrival;
        expectedPass=expected;
        sequence=choice;
        swingUs=swing;
        if (remaining<=0 || arrival || choice<2 || choice>5) afterNested=false;
    }
    bool consume(ptr brain,float dt) {
        if (!brain || ticket!=brain) return false;
        ticket=0;
        ++ticks;
        // Never catch up across stalls or change the 30 FPS reference.
        if (!(dt>0 && dt<1.f/31)) { phase=0; return false; }
        phase+=double(dt)*30;
        if (phase>=1.-1.e-6) {
            phase=std::max(0.,phase-1.);
            ++windows;
            return false;
        }
        return true;
    }
};

// Only inactive-task continuations and loop restarts qualify. Stop, abort,
// decorator-driven replan and active-task updates take the original path.
inline bool ordinary(ptr b) {
    if ((get<uint8_t>(b,0x36a)&0x3e)!=0x14 || !(get<uint8_t>(b,0x188)&1)
        || (get<uint8_t>(b,0x28c)&3) || get<ptr>(b,0x2a8)
        || (get<uint8_t>(b,0x2b0)&7)!=2 || !get<ptr>(b,0x298)) return false;
    const auto index=get<uint16_t>(b,0x368);
    const auto count=get<int>(b,0x240);
    const auto stack=get<ptr>(b,0x238);
    if (!stack || count<=0 || count>32 || index>=count || get<uint16_t>(b,0x2a0)!=index) return false;
    const auto frame=stack+72*index;
    if (!get<ptr>(frame,8)) return rootQueued(b,frame);
    return get<uint8_t>(frame,0x41)==3 && get<uint8_t>(b,0x2a2)<=1
        && (get<uint8_t>(b,0x2a3)&3)==1;
}
// BO008_00 movement sequence, child 1 of 3. Its parallel main task
// is the conditional wait. The background child has not started yet.
// Only read the current instance on the component's own tick thread.
inline bool beforeNavigation(ptr brain,ptr frame) {
    if (get<int>(brain,0x240)!=1 || get<int>(frame,0x28)!=1
        || get<int>(frame,0x18)!=3 || get<uint8_t>(brain,0x2a2)!=0) return false;
    const auto node=get<ptr>(frame,8), tasks=get<ptr>(frame,0x20);
    if (!node || !tasks || get<ptr>(tasks,0)!=node || get<uint8_t>(tasks,8)!=0) return false;
    const auto parent=get<ptr>(node,0x48);
    if (!parent || parent!=get<ptr>(brain,0x298) || get<int>(parent,0x60)!=2
        || !selected(frame,parent,0)) return false;
    const auto kids=get<ptr>(parent,0x58);
    if (!kids || get<ptr>(kids,8)!=node || !get<ptr>(kids,48) || get<ptr>(kids,56)) return false;
    const auto sequence=get<ptr>(parent,0x48);
    if (!sequence || get<int>(sequence,0x60)!=3 || !selected(frame,sequence,1)) return false;
    const auto branches=get<ptr>(sequence,0x58);
    return branches && get<ptr>(branches,48)==parent && !get<ptr>(branches,56);
}
// BO008_00 exports 72 and 46: random task, then a four- or two-way selector.
// Each child has one SetBBInt task. Validate the entire active path so
// a stale ActionSequence from the previous attack cannot delay a walk.
inline int followChoice(ptr b,ptr frame) {
    if (get<int>(b,0x240)!=1 || get<int>(frame,0x28) || get<int>(frame,0x18)!=3
        || get<uint8_t>(b,0x2a2)!=0) return 0;
    const auto node=get<ptr>(frame,8), seq=get<ptr>(b,0x298);
    if (!node || !seq || get<ptr>(node,0x48)!=seq || get<int>(seq,0x60)!=1
        || !selected(frame,seq,0)) return 0;
    const auto task=get<ptr>(seq,0x58), selector=get<ptr>(seq,0x48);
    if (!task || get<ptr>(task,0) || get<ptr>(task,8)!=node || !selector
        || (get<int>(selector,0x60)!=4 && get<int>(selector,0x60)!=2)) return 0;
    const auto options=get<ptr>(selector,0x58), outer=get<ptr>(selector,0x48);
    if (!options || !outer || get<int>(outer,0x60)!=2 || !selected(frame,outer,1)) return 0;
    const auto kids=get<ptr>(outer,0x58);
    if (!kids || get<ptr>(kids,0) || !get<ptr>(kids,8)
        || get<ptr>(kids,48)!=selector || get<ptr>(kids,56)) return 0;
    for (int i=0;i<get<int>(selector,0x60);++i)
        if (get<ptr>(options,48*i)==seq && !get<ptr>(options,48*i+8)
            && selected(frame,selector,i)) return i+2;
    return 0;
}
// A repeated choice skips SetBBInt. Recognize the completed SetRandom
// before the selector runs. Never infer a repeat from the old value alone.
inline bool beforeSelection(ptr b,ptr frame,int choice) {
    if (get<int>(b,0x240)!=1 || get<int>(frame,0x28) || get<int>(frame,0x18)!=3
        || get<uint8_t>(b,0x2a2)!=0) return false;
    const auto node=get<ptr>(frame,8), outer=get<ptr>(b,0x298);
    if (!node || !outer || get<ptr>(node,0x48)!=outer || get<int>(outer,0x60)!=2
        || !selected(frame,outer,0)) return false;
    const auto kids=get<ptr>(outer,0x58);
    if (!kids || get<ptr>(kids,0) || get<ptr>(kids,8)!=node || get<ptr>(kids,56)) return false;
    const auto selector=get<ptr>(kids,48);
    if (!selector || get<ptr>(selector,0x48)!=outer) return false;
    const int count=get<int>(selector,0x60);
    if ((count!=4 && count!=2) || choice<2 || choice>=count+2) return false;
    const auto options=get<ptr>(selector,0x58);
    if (!options) return false;
    for (int i=0;i<count;++i) {
        const auto seq=get<ptr>(options,48*i);
        if (!seq || get<ptr>(options,48*i+8) || get<ptr>(seq,0x48)!=selector
            || get<int>(seq,0x60)!=1) return false;
        const auto child=get<ptr>(seq,0x58);
        if (!child || get<ptr>(child,0)) return false;
        const auto task=get<ptr>(child,8);
        if (!task || get<ptr>(task,0x48)!=seq) return false;
    }
    return true;
}
inline bool deferFollow(Clock& clock,ptr brain,ptr frame,float dt) {
    if (clock.remainingUs<=0 || clock.remainingUs>400000 || clock.arrivalUs
        || clock.sequence<2 || clock.sequence>5) return false;
    const bool nested=clock.sequence>=4;
    const bool selection=beforeSelection(brain,frame,clock.sequence);
    if (selection) {
        ++clock.selectionHits;
        clock.priorChoice=clock.sequence;
    } else {
        if (followChoice(brain,frame)!=clock.sequence) return false;
        ++clock.followHits;
        clock.lastChoice=clock.sequence;
    }
    // Normal 600/601 and 602/603 take 11 and 12 reference frames.
    // Budget one fewer before selection. A changed choice still goes
    // through the original final gate, using the same recovery timestamp.
    const double left=clock.remainingUs*1.e-6-(nested ? 0. : 1./30)-(selection ? 1./30 : 0.);
    if (dt>0 && dt<1.f/31 && left>(nested ? 4. : 3.)*dt+1./60) {
        if (selection) ++clock.selectionSlots;
        else ++clock.followSlots;
        return true;
    }
    clock.afterNested=selection && nested && dt>0 && dt<1.f/31;
    return false;
}
// PushInstance queues InProgress on the empty child root. The approach
// selector has two composite alternatives and RunBehavior in position 2.
// Direct follow-ups use a different selector and never arm this deadline.
inline bool openingSwing(ptr b) {
    if (get<int>(b,0x240)!=2 || get<uint16_t>(b,0x368)!=1
        || get<uint16_t>(b,0x2a0)!=1 || get<uint8_t>(b,0x2a2)!=3
        || (get<uint8_t>(b,0x36a)&0x3f)!=0x15 || !(get<uint8_t>(b,0x188)&1)
        || (get<uint8_t>(b,0x28c)&3) || get<ptr>(b,0x2a8)
        || (get<uint8_t>(b,0x2b0)&7)!=2) return false;
    const auto parent=get<ptr>(b,0x238);
    if (!parent || get<uint8_t>(parent,0x41)!=1 || get<int>(parent,0x28)) return false;
    const auto child=parent+72, root=get<ptr>(child,0);
    if (!root || root!=get<ptr>(b,0x298) || get<ptr>(child,8)
        || get<uint8_t>(child,0x41) || get<int>(child,0x28)
        || get<int>(root,0x60)!=3) return false;
    const auto task=get<ptr>(parent,8);
    if (!task) return false;
    const auto selector=get<ptr>(task,0x48);
    if (!selector || get<int>(selector,0x60)!=3 || !selected(parent,selector,2)) return false;
    const auto kids=get<ptr>(selector,0x58);
    return kids && get<ptr>(kids,0) && !get<ptr>(kids,8)
        && get<ptr>(kids,48) && !get<ptr>(kids,56)
        && !get<ptr>(kids,96) && get<ptr>(kids,104)==task;
}
struct Gate {
    ptr request{};
    void begin(Clock& clock,ptr brain,float dt) {
        if (clock.ticket!=brain || !brain) return;
        bool between=clock.consume(brain,dt);
        auto& flags=*reinterpret_cast<uint8_t*>(brain+0x36a);
        const bool afterNested=clock.afterNested;
        clock.afterNested=false;
        if (!(flags&4)) return;
        if (!ordinary(brain)) {
            if (clock.swingUs>0 && clock.swingUs<=200000 && !clock.remainingUs
                && clock.expectedPass>=0 && clock.passed==clock.expectedPass+1
                && dt>0 && dt<1.f/31 && openingSwing(brain)) {
                // Three game ticks remain from this request to action 602.
                // Release on the nearest frame, independent of the slot phase.
                if (clock.swingUs*1.e-6>3.5*dt) {
                    ++clock.swingFrames;
                    defer(clock,brain,flags);
                    return;
                }
                ++clock.swingStarts;
            }
            ++clock.urgent;
            return;
        }
        const auto frame=get<ptr>(brain,0x238)+72*get<uint16_t>(brain,0x368);
        // Switching from a nested choice to a direct one leaves no spare
        // 30 Hz slot. Allow only the immediately following verified setter.
        if (between && afterNested && (clock.sequence==2 || clock.sequence==3)
            && followChoice(brain,frame)==clock.sequence) between=false;
        if (!between) {
            const bool follow=deferFollow(clock,brain,frame,dt);
            if (!follow && dt>0 && dt<1.f/31 && clock.remainingUs>0 && clock.remainingUs<=400000
                && clock.remainingUs*1.e-6 > 4.*dt+1./60 && beforeNavigation(brain,frame)) {
                ++clock.movementSlots;
            } else if (!follow && clock.remainingUs==0 && dt>0 && dt<1.f/31
                && clock.arrivalUs>0 && clock.arrivalUs<=166667
                && clock.passed==clock.expectedPass && !get<int>(frame,0x28)
                && clock.arrivalUs*1.e-6 > 2.*dt+1./60) {
                ++clock.arrivalSlots;
            } else if (!follow) {
                if (get<int>(frame,0x28)>0) ++clock.parallelPasses;
                ++clock.passed;
                return;
            }
        }
        defer(clock,brain,flags);
    }
    void defer(Clock& clock,ptr brain,uint8_t& flags) {
        ++clock.deferred;
        request=get<ptr>(brain,0x298);
        flags &= 0xfb;
    }
    void end(ptr brain) const {
        if (!request) return;
        auto& flags=*reinterpret_cast<uint8_t*>(brain+0x36a);
        // Keep any new request or teardown produced by the real tick intact.
        if ((flags&0x1c)==0x10 && get<ptr>(brain,0x298)==request
            && get<int>(brain,0x240)>0 && (get<uint8_t>(brain,0x188)&1))
            flags |= 4;
    }
};

// Lua and TickComponent can run on different threads. Keep the lock local
// to the handoff. Never call Lua or the game's original tick under it.
class Bridge {
    std::mutex guard;
    Clock state;
public:
    Clock arm(ptr brain,int remaining=0,int arrival=0,int expected=-1,int choice=0,int swing=0) {
        std::lock_guard lock(guard);
        state.arm(brain,remaining,arrival,expected,choice,swing);
        return state;
    }
    void begin(Gate& gate, ptr brain, float dt) {
        std::lock_guard lock(guard);
        gate.begin(state,brain,dt);
    }
};
}
