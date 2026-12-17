#pragma once
#include <cmath>
namespace door_motion {
// Scale the full displacement with one factor so diagonal moves keep their direction.
template<class V> V corrected(V from,V to,float dt){
    const float x=to.x-from.x,y=to.y-from.y,z=to.z-from.z;
    const float d2=x*x+y*y+z*z;
    if(!(dt>0 && dt<.033f && d2>0 && d2<=10.1f*10.1f)) return to;
    const float scale=30.f*dt;
    return {from.x+x*scale,from.y+y*scale,from.z+z*scale};
}
}
