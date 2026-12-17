#pragma once
#include <Windows.h>
#include <chrono>
#include <PxPhysicsAPI.h>
#include <PxSceneLock.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <array>
namespace hair {
using namespace physx;
// Interpolate in frame time. The 30 and 240 FPS endpoints are the only calibrated points.
inline float offset(float dt){
    if(!std::isfinite(dt)||dt<=0||dt>=1.f/30.5f)return 0;
    float t=std::clamp((1.f/30-dt)/(1.f/30-1.f/240),0.f,1.f);
    return -std::round(30*t)*.05f;
}
struct Clock {
    std::array<float,128> times{};
    unsigned count{};
    float elapsed{},median{},target{};
    bool push(float dt){
        if(!std::isfinite(dt)||dt<=0||dt>.2f){count=0;elapsed=0;return false;}
        times[count++]=dt;elapsed+=dt;
        if(elapsed<.05f && count<times.size())return false;
        auto mid=times.begin()+count/2;
        std::nth_element(times.begin(),mid,times.begin()+count);
        median=*mid;count=0;elapsed=0;
        float value=offset(median);
        if(value==0||value==-1.5f||fabsf(value-target)>.074f)target=value;
        return true;
    }
};
struct Key {
    PxScene* scene{}; PxRigidDynamic* actor{}; PxShape* shape{}; PxU32 id{};
    bool operator==(const Key&) const=default;
};
struct Profile {PxU32 index;float x,y,z,anchorRadius,childRadius,anchorDistance,childDistance;};
inline constexpr Profile profiles[]={
    {9,11.25f,7.5f,5.0f,0.505f,4.0f,1.18f,11.83f}, // PA_AF_HAIR_002_000
    {14,11.25f,7.5f,5.0f,0.505f,4.0f,1.18f,11.83f}, // PA_AF_HAIR_005_000
    {9,11.25f,7.5f,5.5f,0.505f,4.0f,1.18f,11.83f}, // PA_AF_HAIR_008_000
    {4,9.5f,7.5f,5.0f,0.505f,3.0f,1.18f,10.09f}, // PA_AF_HAIR_020_000
    {8,15.0f,7.5f,5.5f,0.505f,4.0f,1.18f,11.83f}, // PA_AF_HAIR_052_000
};
inline const Profile* identify(PxU32 index,PxVec3 h){
    for(auto& p:profiles){
        if(p.index!=index) continue;
        float scale=h.z*2/p.z;
        if(scale>=.75f && scale<=1.35f && fabsf(h.x/h.z-p.x/p.z)<.045f && fabsf(h.y/h.z-p.y/p.z)<.045f)return &p;
    }
    return nullptr;
}
// UE can resize a box after creating its shape. In Geofront02 a 1.092x
// box retained the asset's unscaled contact offset. Only read this value.
inline bool matchesContact(float contact,float halfZ,const Profile& profile){
    return fabsf(contact-.01f*halfZ)<.001f ||
           fabsf(contact-.005f*profile.z)<.00001f;
}
struct Result {unsigned matches=0,changed=0,skipped=0,retained=0;};
struct Controller {
    // Keys are identities only. Read and write exclusively via fresh scene enumeration.
    struct Neighbor {
        PxRigidDynamic* actor{};
        PxShape* shape{};
        bool operator==(const Neighbor&) const=default;
    };
    struct Edit {Key key;float applied;const Profile* profile;Neighbor anchor,child;};
    std::vector<Edit> edits,next;
    std::vector<PxActor*> list;
    Result update(float value){
        Result r;
        if(!(value>=-1.5f && value<=0))return r;
        PxScene* scenes[16];
        auto n=PxGetPhysics().getScenes(scenes,16);
        next.clear();
        for(PxU32 si=0;si<n;++si){
            auto& scene=*scenes[si];
            PxSceneWriteLock guard(scene);
            auto count=scene.getNbActors(PxActorTypeFlag::eRIGID_DYNAMIC);
            if(!count)continue;
            if(count>50000){for(auto& e:edits)if(e.key.scene==&scene)next.push_back(e);continue;}
            list.resize(count);
            count=scene.getActors(PxActorTypeFlag::eRIGID_DYNAMIC,list.data(),count);
            for(PxU32 i=0;i<count;++i){
                auto* a=static_cast<PxRigidDynamic*>(list[i]);
                if(a->getRigidBodyFlags().isSet(PxRigidBodyFlag::eKINEMATIC)||a->getNbShapes()!=1)continue;
                PxShape* s=nullptr;
                if(a->getShapes(&s,1)!=1||s->getGeometryType()!=PxGeometryType::eBOX||!s->isExclusive())continue;
                auto f=s->getSimulationFilterData();
                if((f.word3>>21)!=17)continue;
                auto h=s->getGeometry().box().halfExtents;
                auto* profile=identify(f.word0,h);
                if(!profile)continue;
                float scale=2*h.z/profile->z;
                Key k{&scene,a,s,f.word2};
                auto prev=std::find_if(edits.begin(),edits.end(),[&](const Edit& e){return e.key==k;});
                float old=s->getRestOffset();
                if(old!=0 && (prev==edits.end()||old!=prev->applied)){++r.skipped;continue;}
                // Require a full initial match. A known chain may stretch
                // without losing its correction. Never dereference cached objects.
                const bool known=prev!=edits.end() && prev->profile==profile;
                Neighbor anchor{},child{};
                bool anchorNear=false,childNear=false;
                auto pos=a->getGlobalPose().p;
                for(PxU32 j=0;j<count;++j){
                    auto* other=static_cast<PxRigidDynamic*>(list[j]);
                    PxShape* shape=nullptr;
                    if(other==a||other->getShapes(&shape,1)!=1)continue;
                    auto b=shape->getSimulationFilterData();
                    if(b.word2!=f.word2 || (b.word0!=f.word0-1&&b.word0!=f.word0+1))continue;
                    auto v=other->getGlobalPose().p-pos;
                    float dist=v.magnitude();
                    bool kin=other->getRigidBodyFlags().isSet(PxRigidBodyFlag::eKINEMATIC);
                    PxCapsuleGeometry capsule;
                    if(shape->getGeometryType()!=PxGeometryType::eCAPSULE || !shape->getCapsuleGeometry(capsule))continue;
                    float radius=capsule.radius/scale;
                    if(!std::isfinite(dist))continue;
                    if(b.word0==f.word0-1 && kin && fabsf(radius-profile->anchorRadius)<.15f){
                        anchor={other,shape};
                        anchorNear=fabsf(dist/scale-profile->anchorDistance)<1.f;
                    }
                    if(b.word0==f.word0+1 && !kin && fabsf(radius-profile->childRadius)<.35f){
                        child={other,shape};
                        childNear=fabsf(dist/scale-profile->childDistance)<2.f;
                    }
                }
                const bool nearPose=anchorNear && childNear;
                const bool sameChain=known && anchor==prev->anchor && child==prev->child;
                bool valid=anchor.actor && child.actor && (nearPose || sameChain) &&
                    (f.word1&(1u<<17)) && matchesContact(s->getContactOffset(),h.z,*profile);
                if(!valid && prev==edits.end())continue;
                float desired=valid?value:0;
                if(valid)++r.matches;
                if(old!=desired){
                    s->setRestOffset(desired);
                    if(s->getRestOffset()!=desired){++r.skipped;if(prev!=edits.end())next.push_back(*prev);continue;}
                    a->wakeUp();++r.changed;
                }
                if(valid){
                    if(!nearPose)++r.retained;
                    // At stock FPS remember the identity, not a nonzero offset.
                    next.push_back({k,desired,profile,anchor,child});
                }
            }
        }
        edits.swap(next);return r;
    }
};

// Poll on the game thread only. Back off costly scans in crowded scenes,
// while still restoring stock offsets immediately on a return to 30 FPS.
struct Timing {
    Clock clock;
    Controller controller;
    double nextScan{};
    bool disabled{};
    void tick(float dt,double now){
        if(disabled || !clock.push(dt))return;
        if(clock.target==0){
            if(controller.edits.empty())return;
        }else if(now<nextScan)return;
        if(!GetModuleHandleW(L"PhysX3_x64.dll") || !GetModuleHandleW(L"PhysX3Common_x64.dll"))return;
        try{
            auto begin=std::chrono::steady_clock::now();
            controller.update(clock.target);
            if(clock.target==0){
                controller.edits.clear();
                nextScan=0;
            }else{
                double cost=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
                nextScan=now+(cost>.0005 ? std::min(.25,cost*100) : 0.);
            }
        }catch(...){disabled=true;}
    }
};
}
