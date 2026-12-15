#pragma once
#include "storage.hpp"

namespace aim_storage {
constexpr int lightSize=6784, positionOffset=0x142c, interestOffset=0x1438;

// One verified game-thread sample. Require the verified character layout.
inline int replaceInterest(void* obj,int bytes,Point current,Point origin,Point saved) {
    if (!obj || bytes!=lightSize || !usable(current) || !usable(origin) || !usable(saved)) return -1;
    auto* data=static_cast<unsigned char*>(obj);
    if (std::memcmp(data+positionOffset,&origin,sizeof origin) ||
        std::memcmp(data+interestOffset,&current,sizeof current) ||
        !std::memcmp(&current,&origin,sizeof origin)) return -2;
    const auto x=current.x-saved.x,y=current.y-saved.y,z=current.z-saved.z;
    if (x*x+y*y+z*z>250.f*250.f) return -3;
    if (!std::memcmp(&current,&saved,sizeof saved)) return 0;
    std::memcpy(data+interestOffset,&saved,sizeof saved);
    return 1;
}
}
