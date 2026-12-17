#pragma once
#include "door_motion.hpp"
struct DoorCamera {
    struct Cache { float stamp; Byte padding[0x560-4]; };
    struct Target { Obj actor; Byte padding[0x570-8]; };
    Link last{},driver{};
    Point previous{};
    float stamp{};
    bool tracking{};

    // The level script can replace the movement actor's default Camera reference.
    // Resolve the live binding only on view changes, after blending in.
    bool match(Obj actor){
        auto cls=typePath(actor);
        if(cls!=L"/Script/Engine.CameraActor" && cls!=L"/Script/VOS_Product.VGCameraActor") return false;
        auto path=actor->GetPathName();
        if(!path.starts_with(L"/Game/Product/Map/") ||
           (path.find(L"_Game04:PersistentLevel.")==std::wstring::npos &&
            path.find(L"_Game04_A:PersistentLevel.")==std::wstring::npos)) return false;
        if(UnrealInitializer::ShouldUseHashTables()){
            std::vector<Obj> movers;
            UObjectGlobals::FindAllOf(STR("B_GOF_OpenOn_CameraMovement_C"),movers);
            for(auto m:movers){
                if(valid(m) && m->GetOuterPrivate()==actor->GetOuterPrivate() &&
                   typePath(m)==L"/Game/Product/Stage/GOF/Gimmick/B_GOF_OpenOn_CameraMovement.B_GOF_OpenOn_CameraMovement_C" &&
                   ref(m,L"Camera")==actor && driver.bind(m)) return true;
            }
        }
        return false;
    }
    static bool nearPoint(Point a,Point b,float tolerance){
        return std::abs(a.x-b.x)<=tolerance && std::abs(a.y-b.y)<=tolerance && std::abs(a.z-b.z)<=tolerance;
    }
    void stop(){
        tracking=false;last={};driver={};
    }
    void update(Obj local){
        auto manager=ref(ref(local,L"PlayerController"),L"PlayerCameraManager");
        auto active=field<Target>(manager,L"ViewTarget");
        auto next=field<Target>(manager,L"PendingViewTarget");
        if(!active || !next || next->actor || !active->actor){stop();return;}
        bool changed=active->actor!=live(last);
        if(!changed && !tracking) return;
        auto actor=active->actor;
        if(changed){
            stop();
            if(!last.bind(actor)) return;
        }
        auto cache=field<Cache>(manager,L"CameraCache");
        auto root=ref(actor,L"RootComponent");
        auto pos=field<Point>(root,L"RelativeLocation");
        if(!cache || !pos || root->GetOuterPrivate()!=actor || ref(root,L"AttachParent")){
            tracking=false;return;
        }
        if(changed){
            if(!match(actor)) return;
            previous=*pos;stamp=cache->stamp;tracking=true;
            return;
        }
        if(ref(live(driver),L"Camera")!=actor){stop();return;}
        const float delta=cache->stamp-stamp;
        stamp=cache->stamp;
        Point target=door_motion::corrected(previous,*pos,delta);
        previous=*pos;
        if(nearPoint(target,previous,0)) return;
        // Move via the engine so the root and component transforms stay in sync.
        auto fn=actor->GetFunctionByNameInChain(L"K2_SetActorLocation");
        auto arg=fn?fn->GetPropertyByName(L"NewLocation"):nullptr;
        alignas(16) Byte args[256]{};
        if(!arg || arg->GetOffset_Internal()!=0 || arg->GetElementSize()!=sizeof(Point) ||
           fn->GetParmsSize()<sizeof(Point) || fn->GetParmsSize()>sizeof(args)){
            tracking=false;return;
        }
        std::memcpy(args,&target,sizeof target);
        actor->ProcessEvent(fn,args);
        if(!nearPoint(*pos,target,.001f)){
            tracking=false;return;
        }
        previous=*pos;
    }
};
