#pragma once
#include <cstdint>
#include <cmath>
#include <cstring>
#include <mutex>
#include <atomic>

namespace projectile {
constexpr int capacity=32;
struct Key {
    uintptr_t state,control;
    bool operator==(const Key&) const = default;
};
static_assert(sizeof(Key)==16);
struct Entry {
    Key key{};
    double elapsed{},phase{};
    float credit{};
    bool started{};
};
struct Plan {
    float dt{};
    bool defer{};
    unsigned adjusted{};
};
struct Stats {
    unsigned active{},steps{},held{},adjusted{},bypass{},faults{},peak{};
    double input{},output{};
    unsigned first{},mixed{},advanced{};
    double shortest{1},longest{};
};
struct Clock {
    Entry entries[capacity]{};
    int count{};
    double pending{};
    void clear() {count=0;pending=0;}
    bool owesTime() const {
        for(int i=0;i<count;++i) if(entries[i].elapsed>0) return true;
        return false;
    }
    // Each live entry has its own cadence. If native processing is needed
    // for a sibling, consume a zero movement delta and retain the unused
    // time and original spawn correction until this entry is due.
    Plan step(const Key* keys,int n,float dt,bool enabled,Stats& stats) {
        if(!n) {clear();return {dt};}
        if(!(dt>0) || !std::isfinite(dt)) return {dt};
        constexpr double period=1./30;
        const bool pace=enabled && dt<1.f/35;
        if(!pace && !owesTime()) {
            clear();++stats.bypass;return {dt};
        }
        if(n<0 || n>capacity || !keys) return fail(dt,stats);
        Entry next[capacity]{};
        bool due[capacity]{};
        int ready=0;
        for(int i=0;i<n;++i) {
            if(keys[i].state<65536 || keys[i].state%8) return fail(dt,stats);
            for(int j=0;j<i;j++) if(keys[i].state==keys[j].state) return fail(dt,stats);
            auto& e=next[i];
            e.key=keys[i];
            for(int j=0;j<count;++j) if(entries[j].key==keys[i]) {
                e=entries[j];break;
            }
            e.elapsed+=dt;e.phase+=dt;
            due[i]=!pace || e.phase+1e-7>=period;
            ready+=due[i];
        }
        ++stats.active;
        if(unsigned(n)>stats.peak) stats.peak=n;
        stats.input+=dt;
        pending+=dt;
        if(!ready) {
            count=n;
            std::memcpy(entries,next,n*sizeof(Entry));
            ++stats.held;
            return {0,true};
        }
        Plan result{float(pending)};
        float offsets[capacity]{};
        bool change[capacity]{};
        for(int i=0;i<n;i++) {
            auto& e=next[i];
            float old;
            std::memcpy(&old,reinterpret_cast<void*>(keys[i].state+0x50),4);
            if(!std::isfinite(old) || std::abs(old)>.1f) return fail(dt,stats);
            if(!due[i]) {
                e.credit-=old;
                offsets[i]=result.dt;
            } else {
                offsets[i]=old-e.credit+(result.dt-float(e.elapsed));
                if(!e.started && pace) {
                    ++stats.first;
                    if(stats.shortest>e.elapsed) stats.shortest=e.elapsed;
                    if(stats.longest<e.elapsed) stats.longest=e.elapsed;
                }
                e.started=true;e.phase-=period;e.elapsed=0;e.credit=0;
            }
            change[i]=offsets[i]!=old;
        }
        for(int i=0;i<n;i++) if(change[i]) {
            std::memcpy(reinterpret_cast<void*>(keys[i].state+0x50),&offsets[i],4);
            ++result.adjusted;
        }
        stats.mixed+=ready<n;
        stats.advanced+=ready;
        stats.adjusted+=result.adjusted;
        ++stats.steps;stats.output+=result.dt;
        pending=0;count=pace?n:0;
        if(count) std::memcpy(entries,next,n*sizeof(Entry));
        return result;
    }
    Plan fail(float dt,Stats& stats) {
        clear();++stats.faults;return {dt};
    }
};
}
