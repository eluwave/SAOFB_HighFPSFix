#pragma once
#include "scope.hpp"

struct Camera {
    Link local{},owner{};
    scope::Sway sway{};
    double due{};
    bool warned{};
    void update(double now,double fps){
        if(now<due || fps<=0) return;
        due=now+.10;
        auto player=live(local);
        if(!player){
            due=now+.5;
            if(!UnrealInitializer::ShouldUseHashTables()) return;
            player=UObjectGlobals::FindFirstOf(STR("LocalPlayer"));
            if(!local.bind(player)) return;
        }
        auto pc=ref(player,L"PlayerController");
        auto pawn=ref(pc,L"Pawn");
        if(!pawn || ref(pawn,L"Controller")!=pc) return;
        auto camera=ref(pawn,L"m_camera_component");
        if(!camera || camera->GetOuterPrivate()!=pawn || camera->HasAnyFlags(RF_ClassDefaultObject)) return;
        auto coef=field<float>(camera,L"k_scope_sway_coef");
        if(!coef) return;
        if(camera!=live(owner)){
            auto* cls=camera->GetClassPrivate();
            while(cls && cls->GetPathName()!=L"/Script/VOS_Product.VGPlayerCameraComponent")
                cls=cls->GetSuperClass();
            if(!cls) return;
            Link fresh{};
            if(!fresh.bind(camera)) return;
            if(owner.object!=camera || owner.index!=fresh.index || owner.serial){
                sway={};warned=false;
            }
            owner=fresh;
        }
        if(!sway.apply(*coef,fps)){
            if(!warned) logFix(L"Unrecognized scope sway coefficient, preserving camera values");
            warned=true;return;
        }
    }
};
