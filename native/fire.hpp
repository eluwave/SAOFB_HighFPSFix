#pragma once
#include "clock.hpp"
#include <atomic>

namespace pacing {
// One sync from the game thread permits at most one decision deferral.
// Never retain a node for dereference. Compare against the live stack.
struct FireStats { unsigned ticks{},requests{},roots{},held{},tasks{},passed{}; };
// IDs for comparison only. Never dereference a pawn or controller here.
struct TraceOwner {
    ptr controller{},pawn{},target{};
    bool operator==(const TraceOwner&) const = default;
};
struct FireReading {
    uint64_t serial{};
    ptr root{},task{};
    unsigned caller{},worker{};
    int phase{},active{-1};
};
struct FireExchange { FireReading previous{}; uint64_t issued{}; };
class FireBridge {
    std::mutex lock;
    ptr owner{},ticket{},root{},task{};
    int left{};
    FireStats stats{};
    TraceOwner actor{};
    uint64_t sequence{};
    FireReading pending{},completed{};

public:
    FireStats arm(ptr brain,ptr treeRoot,ptr input,int us,TraceOwner who={},unsigned caller=0,FireExchange* out=nullptr) {
        std::lock_guard guard(lock);
        const bool same=brain==owner && root==treeRoot && task==input && who==actor;
        if (!same) stats={};
        actor=who;
        pending={};
        if (out) {
            *out={};
            if (brain && who.controller && who.pawn && who.target) {
                if (same) out->previous=completed;
                out->issued=++sequence;
                pending={sequence,treeRoot,input,caller};
            }
        }
        completed={};
        ticket=owner=brain;
        root=treeRoot;
        task=input;
        left=us;
        return stats;
    }
    // A delayed completion cannot replace a newer sample or cross an actor change.
    void finish(FireReading result) {
        std::lock_guard guard(lock);
        if (result.serial && result.serial==pending.serial && !ticket && !completed.serial)
            completed=result;
    }
    void begin(Gate& gate,ptr brain,float dt,int* phase=nullptr,FireReading* result=nullptr) {
        if (result) *result={};
        if (phase) *phase=0;
        std::lock_guard guard(lock);
        if (!brain || ticket!=brain) return;
        ticket=0;
        if (result && pending.serial) {
            *result=pending;
            phase=&result->phase;
        }
        ++stats.ticks;
        const bool reference=dt>=0.025f;
        if (!root || !task || !(dt>0 && dt<0.05f) || (reference && !phase)) return;
        auto& flags=*reinterpret_cast<uint8_t*>(brain+0x36a);
        if (!(flags&4)) return;
        ++stats.requests;
        const int count=get<int>(brain,0x240);
        const auto index=get<uint16_t>(brain,0x368);
        const auto stack=get<ptr>(brain,0x238);
        if (!stack || count<2 || count>32 || index!=count-1) return;
        const auto frame=stack+72*index;
        if (get<ptr>(frame,0)!=root) return;
        if (get<ptr>(frame,8)==task) ++stats.tasks;
        // Only a new PushInstance for the verified BT_Human_Fire root.
        // Leave active tasks, decorator aborts and replans alone.
        if (get<ptr>(frame,8) || get<uint8_t>(frame,0x41) || get<int>(frame,0x28)
            || get<ptr>(brain,0x298)!=root || get<uint16_t>(brain,0x2a0)!=index
            || get<uint8_t>(brain,0x2a2)!=3 || (flags&0x3f)!=0x15
            || !(get<uint8_t>(brain,0x188)&1) || (get<uint8_t>(brain,0x28c)&3)
            || get<ptr>(brain,0x2a8) || (get<uint8_t>(brain,0x2b0)&7)!=2) return;
        if (reference) { *phase=2; return; }
        ++stats.roots;
        // Budget two remaining ticks to input and action observation.
        if (left<=0 || left>300000 || left*1.e-6<=2.5*dt) { ++stats.passed; if (phase) *phase=2; return; }
        if (phase && left<=25000) *phase=1;
        ++stats.held;
        gate.request=root;
        flags &= 0xfb;
    }
};

// Slots stay at fixed addresses while worker ticks finish. Serial checks
// in FireBridge reject completions from a previous occupant.
struct FireSlots {
    static constexpr int count=16;
    FireBridge bridges[count];
    std::atomic<ptr> tickets[count]{};
    void clear(int i){
        tickets[i]=0;
        bridges[i].arm(0,0,0,0);
    }
    FireBridge* take(ptr brain){
        if(!brain) return nullptr;
        for(int i=0;i<count;++i){
            if(tickets[i].load()!=brain) continue;
            auto expected=brain;
            if(tickets[i].compare_exchange_strong(expected,0)) return &bridges[i];
        }
        return nullptr;
    }
};
}
