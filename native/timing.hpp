#pragma once
#include <algorithm>
#include <cmath>
#include <deque>
#include <vector>
#include <string_view>
namespace timing {
struct Samples {
    std::deque<double> times;
    double start=-1,previous=-1,fps{};
    int frames{};
    bool warm{};
    int hold(double now) {
        if(now<previous || now-previous>.125) { times.clear(); warm=false; }
        times.push_back(now);
        const double cutoff=now-1./3;
        if(times.front()<=cutoff) warm=true;
        while(times.size()>1 && (times[0]+times[1])*.5<=cutoff) times.pop_front();
        if(times.size()>512) { times.clear(); warm=false; }
        return warm ? std::min(60,int(times.size())-1) : 0;
    }
    bool sample(double now) {
        if(previous<0 || now<previous || now-previous>.125) {start=now; frames=0;}
        else ++frames;
        previous=now;
        if(now-start<.5) return false;
        fps=frames/(now-start); start=now; frames=0;
        return true;
    }
};
inline double shift(double fps) {
    double t=4./30-4./std::clamp(fps,30.,240.);
    return t<.001 ? 0 : t;
}
inline double press(double fps) {
    if(fps<=61) return .05;
    if(fps>=228) return .0125;
    return std::abs(fps-120)<=3 ? .025 : 3/fps;
}
// Shared human AI input template, enabled only while tracking the quest variant.
inline bool useCoopTiming(bool tracking,double fps){
    return tracking && std::isfinite(fps) && fps>=150;
}
inline double lightStart(double previous,double now,double fps,double dt,bool coop,
                         bool airborne,bool interrupted,bool onset,bool pistol){
    if(interrupted || !(dt>0 && dt<.025) || !(fps>40) ||
       (airborne && !useCoopTiming(coop,fps))) return -1;
    if(onset) return pistol ? now : -1;
    return previous>=0 && now>=previous && now-previous<.35 ? previous : -1;
}
inline double power(double fps) { return fps<=31 ? 1 : 30/fps; }
inline double scale(double rate,double exponent) {return 1-std::pow(1-rate,exponent);}
inline bool closeTo(double a,double b) {return std::abs(a-b)<.00001;}
inline int us(double t) { return std::max(0,int(std::round(t*1e6))); }
struct Window {int frame,span; double first,last; bool loop; uintptr_t address{};};
struct Profile {
    std::wstring_view path;
    int id,layer;
    std::vector<Window> windows;
    double applied{},confirm{},seen=-100,check{};
    int attempts{};
    bool pending=true,active=false;
    void wake() { pending=true; active=false; attempts=0; confirm=0; }
    bool due(double now,double value) const {
        return pending || (active && ((confirm && now>=confirm) ||
            std::abs(value-applied)>.03*applied || (value==1 && applied!=1)));
    }
    void retry() {active=false;confirm=0;pending=++attempts<12;}
};
inline std::vector<Profile> profiles(){
    return {
#include "profiles.inc"
    };
}
}
