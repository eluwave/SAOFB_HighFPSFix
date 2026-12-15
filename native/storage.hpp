#pragma once
#include <cmath>
#include <cstring>
#include <cstddef>

namespace aim_storage {
struct Point { float x,y,z; };
static_assert(sizeof(Point)==12);
inline bool usable(Point p) {
    return (p.x!=0 || p.y!=0) && std::abs(p.x)<1.e7f && std::abs(p.y)<1.e7f && std::abs(p.z)<1.e7f;
}
struct Matches {
    int bytes{},count{},xy{},position{},posOffset{};
    int offsets[4]{};
};
// Inspect only inline, float-aligned values within the reflected instance.
// Never follow embedded pointers or change any bytes.
inline Matches compare(const void* obj,int bytes,Point aim,Point origin) {
    Matches m{};
    if (!obj || bytes<52 || bytes>32768 || !usable(aim)) return m;
    m.bytes=bytes;
    const bool control=usable(origin);
    const auto* data=static_cast<const unsigned char*>(obj);
    for (int i=40;i<=bytes-int(sizeof(Point));i+=4) {
        Point v;
        std::memcpy(&v,data+i,sizeof v);
        if (v.x==aim.x && v.y==aim.y) {
            ++m.xy;
            if (v.z==aim.z) {
                if (m.count<4) m.offsets[m.count]=i;
                ++m.count;
            }
        }
        if (control && v.x==origin.x && v.y==origin.y && v.z==origin.z) {
            if (!m.position) m.posOffset=i;
            ++m.position;
        }
    }
    return m;
}
}
