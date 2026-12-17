#pragma once
#include "handgun.hpp"
namespace spread {
constexpr bool supported(std::wstring_view path){
    // Named player families in 1.9.0. Exclude the unnamed 91-series.
    constexpr std::wstring_view root=L"/Game/Product/Weapon/";
    if(!path.starts_with(root) || path.size()<root.size()+4) return false;
    auto prefix=path.substr(0,root.size()+4);
    auto code=handgun::weaponCode(path,prefix);
    if(code.size()!=10 || prefix.back()!=L'/' || prefix.substr(root.size(),3)!=code.substr(0,3) ||
       code[5]!=L'_') return false;
    for(int i:{3,4,6,7,8,9}) if(code[i]<L'0' || code[i]>L'9') return false;
    auto kind=code.substr(0,3);
    int id=(code[3]-L'0')*10+code[4]-L'0';
    if(kind==L"WHG") return (id>=1 && id<=7) || (id>=51 && id<=53);
    if(kind==L"WSG") return id<=3 || id==51 || id==52;
    if(kind==L"WLC") return id<=5 || (id>=51 && id<=53);
    if(kind==L"WAS") return id<=11 || id==51;
    if(kind==L"WHF") return id<=4 || id==51;
    return (kind==L"WSM" || kind==L"WSR") && (id<=7 || id==51);
}
constexpr bool active(int posture,int trigger){
    return (posture==0 || handgun::dualPosture(posture)) && trigger>=1 && trigger<=4;
}
struct Profile { float kick,loss,limit; };
struct Row { float start,end,automatic; Profile hip,ads; };
static_assert(sizeof(Row)==36);
inline bool timeOk(float dt){return dt>=.002f && dt<.032f;}
// Match the native result before replacing it. Preserve shot impulses in
// either tick order, including saturation. Unknown modifiers pass through.
inline float recoil(float before,float after,Profile p,float dt){
    if(!timeOk(dt) || !(p.loss>0 && p.loss<1 && p.kick>0 && p.limit>0 && p.limit<500 &&
        before>=0 && before<=p.limit && after>0 && after<=p.limit)) return after;
    const float keep=1-p.loss;
    const float fired=std::min(p.limit,before+p.kick);
    const auto scaled=[&](float x){return x*std::pow(keep,30.f*dt);};
    if(after==before*keep) return scaled(before);
    if(after==fired*keep) return scaled(fired);
    if(after==std::min(p.limit,before*keep+p.kick)) return std::min(p.limit,scaled(before)+p.kick);
    return after;
}
inline float aiRecoil(float before,float after,const Row& row,float dt,int posture,int trigger,bool enabled){
    if(!enabled || posture==4 || !active(posture,trigger) || !std::isfinite(after)) return after;
    const auto hip=recoil(before,after,row.hip,dt);
    return hip!=after ? hip : recoil(before,after,row.ads,dt);
}
inline float focus(float before,float after,const Row& row,float dt){
    if(!timeOk(dt) || !(row.start<500 && row.start>=before && before>after &&
        after>row.end && row.end>=0) || after==row.automatic ||
        after!=before+(row.end-before)*.2f) return after;
    return row.end+(before-row.end)*std::pow(.8f,30.f*dt);
}
}
