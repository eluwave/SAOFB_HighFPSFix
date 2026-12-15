#pragma once
#include <cstdint>

// Read-only preflight for 1.9.0. Only follow a successful, ordinary continuation.
namespace recovery {
using ptr = uintptr_t;
template<class T> T get(ptr p, size_t offset) {
    return *reinterpret_cast<const T*>(p + offset);
}
inline bool selected(ptr frame, ptr parent, int child) {
    const auto offset=get<uint16_t>(parent,0x52);
    const auto memory=get<ptr>(frame,0x30);
    return memory && offset+2<=get<int>(frame,0x38)
        && get<int8_t>(memory,offset)==child && get<int8_t>(memory,offset+1)==-1;
}
// OnTreeFinished can clear ActiveNode and queue the root for a new search.
inline bool rootQueued(ptr brain, ptr frame) {
    return get<ptr>(frame,0) && !get<ptr>(frame,8) && !get<uint8_t>(frame,0x41)
        && (get<uint8_t>(brain,0x36a)&0x3f)==0x15 && !get<uint16_t>(brain,0x368)
        && get<ptr>(brain,0x298)==get<ptr>(frame,0) && !get<uint16_t>(brain,0x2a0)
        && get<uint8_t>(brain,0x2a2)==3;
}
enum class Step { Random, Target, Wait };
// Returns the expected next task, or zero. Caller checks names before dispatch.
inline ptr next(ptr brain, ptr node, Step step) {
    const bool selector=step==Step::Target;
    if ((get<uint8_t>(brain,0x36a)&0x3e)!=0x14 || !(get<uint8_t>(brain,0x188)&1)
        || get<int>(brain,0x240)!=1 || get<uint16_t>(brain,0x368)!=0
        || (get<uint8_t>(brain,0x28c)&3) || get<uint16_t>(brain,0x2a0)
        || get<uint8_t>(brain,0x2a2)!=0 || (get<uint8_t>(brain,0x2a3)&3)!=1
        || get<ptr>(brain,0x2a8) || (get<uint8_t>(brain,0x2b0)&7)!=2) return 0;
    const auto frame=get<ptr>(brain,0x238);
    if (!frame || get<ptr>(frame,8)!=node || get<uint8_t>(frame,0x41)!=3
        || get<int>(frame,0x28) || get<int>(frame,0x18)!=3) return 0;
    const auto parent=get<ptr>(node,0x48);
    if (!parent || parent!=get<ptr>(brain,0x298)) return 0;
    const auto seq=selector ? get<ptr>(parent,0x48) : parent;
    const int pos=selector ? 2 : 0;
    if (!seq || get<int>(seq,0x60)!=(step==Step::Wait ? 3 : 4) || !selected(frame,seq,pos)) return 0;
    const auto children=get<ptr>(seq,0x58);
    if (!children) return 0;
    const auto current=children+48*pos;
    if (get<ptr>(current,selector ? 0 : 8)!=(selector ? parent : node)) return 0;
    if (selector) {
        if (get<int>(parent,0x60)!=5) return 0;
        const auto tasks=get<ptr>(parent,0x58);
        bool match=false;
        for (int i=0;tasks && i<5;++i)
            if (get<ptr>(tasks+i*48,8)==node && selected(frame,parent,i)) match=true;
        if (!match) return 0;
    }
    const auto child=current+48;
    if (step==Step::Wait) {
        // Only the undecorated main task of the stock 2-child parallel.
        // Never dispatch the background branch or its movement command.
        const auto parallel=get<ptr>(child,0);
        if (!parallel || get<ptr>(child,8) || get<int>(child,24) || get<int>(child,40)
            || get<ptr>(parallel,0x48)!=seq || get<int>(parallel,0x60)!=2) return 0;
        const auto first=get<ptr>(parallel,0x58);
        if (!first || get<ptr>(first,0) || get<int>(first,24) || get<int>(first,40)
            || !get<ptr>(first,48) || get<ptr>(first,56)) return 0;
        const auto wait=get<ptr>(first,8);
        return wait && get<ptr>(wait,0x48)==parallel ? wait : 0;
    }
    if (get<ptr>(child,0) || get<int>(child,24) || get<int>(child,40)) return 0;
    const auto task=get<ptr>(child,8);
    return task && get<ptr>(task,0x48)==seq ? task : 0;
}
}
