#pragma once
#include <cmath>

namespace scope {
// The camera adds a sway increment each frame. Its phase advances separately.
// Keep the original amplitude per second, including the stock 30 FPS behavior.
struct Sway {
    float base{},last{};
    bool apply(float& coefficient,double fps){
        if(!std::isfinite(fps) || fps<=0) return false;
        if(!base || coefficient!=last){
            // The shipped player camera uses .025. Also accept the .03
            // constructor default, but leave custom camera values alone.
            if(coefficient!=.025f && coefficient!=.03f) return false;
            base=coefficient;
        }
        const float desired=fps<=31?base:float(base*30./fps);
        if(coefficient!=desired) coefficient=desired;
        last=desired;
        return true;
    }
};
}
