#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <atomic>
#include <Mod/CppUserModBase.hpp>
#include <DynamicOutput/DynamicOutput.hpp>
#include <UE4SSRuntime.hpp>
#include <Unreal/Hooks/Hooks.hpp>
#include <Unreal/UObjectGlobals.hpp>
#include <Unreal/UObjectHashTables.hpp>
#include <Unreal/UnrealInitializer.hpp>
#include <Unreal/CoreUObject/UObject/UnrealType.hpp>
#include <vector>
#include <deque>
#include <set>
#include <optional>
#include "timing.hpp"
#include "fire.hpp"
#include "interest.hpp"
#include "projectile.hpp"
#include <chrono>
#include <Unreal/AActor.hpp>
#include <Unreal/UObjectArray.hpp>
#include <Unreal/UObject.hpp>
#include <Unreal/CoreUObject/UObject/Class.hpp>
using namespace RC;
using namespace RC::Unreal;
namespace {
using Tick=void(*)(uintptr_t,float,int,void*);
const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
const auto table=base+0x3968e30;
const auto original=reinterpret_cast<Tick>(base+0x1c073e0);
pacing::Bridge bridge;
pacing::FireBridge fireBridge;
std::atomic<uintptr_t> light{},watched{};
// The worker inspects only its own live behavior-tree stack.
int activeInput(uintptr_t brain,const pacing::FireReading& w) {
    using namespace pacing;
    int count=get<int>(brain,0x240);
    auto stack=get<ptr>(brain,0x238);
    if (!stack || count<2 || count>32 || get<uint16_t>(brain,0x368)!=count-1) return -1;
    auto top=stack+72*(count-1);
    if (get<ptr>(top,0)!=w.root) return -1;
    return get<ptr>(top,8)==w.task ? 1 : 0;
}
void pacedTick(uintptr_t self,float dt,int mode,void* fn) {
    auto expectedLight=self;
    if (self && light.compare_exchange_strong(expectedLight,0)) {
        pacing::Gate fireGate;
        pacing::FireReading r{};
        fireBridge.begin(fireGate,self,dt,nullptr,&r);
        __try { original(self,dt,mode,fn); }
        __finally { fireGate.end(self); }
        if (r.serial) {
            r.worker=GetCurrentThreadId();
            if (r.phase) r.active=activeInput(self,r);
            fireBridge.finish(r);
        }
        return;
    }
    if (!self || watched.load(std::memory_order_relaxed)!=self) { original(self,dt,mode,fn); return; }
    pacing::Gate gate;
    bridge.begin(gate,self,dt);
    __try { original(self,dt,mode,fn); }
    __finally { gate.end(self); }
}

bool replace(Tick from,Tick to) {
    auto slot=reinterpret_cast<void**>(table+97*sizeof(void*));
    DWORD old{},ignored{};
    if (!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old)) return false;
    auto prev=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(to),
                                               reinterpret_cast<void*>(from));
    VirtualProtect(slot,sizeof(void*),old,&ignored);
    return prev==reinterpret_cast<void*>(from);
}
bool clockInstalled{};
bool ready(uintptr_t brain) {
    constexpr unsigned char check[]={0xf6,0x87,0x6a,3,0,0,4,0x74,8,0x48,0x8b,0xcf,0xe8,0x79,0x9b,0xff,0xff};
    __try {
        if (!brain || recovery::get<uintptr_t>(brain,0)!=table) return false;
        auto slot=recovery::get<Tick>(table,97*8);
        if (slot==pacedTick) return true;
        if (slot!=original || memcmp(reinterpret_cast<void*>(base+0x1c073f6),check,sizeof(check))) return false;
        clockInstalled=replace(original,pacedTick);
        return clockInstalled;
    } __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
int replaceLight(uintptr_t address,aim_storage::Point current,aim_storage::Point origin,aim_storage::Point saved) {
    auto* pawn=reinterpret_cast<RC::Unreal::UObject*>(address);
    auto* cls=pawn ? pawn->GetClassPrivate() : nullptr;
    if (!cls || cls->GetPropertiesSize()!=aim_storage::lightSize) return -4;
    const auto name=cls->GetFullName();
    if (!name.ends_with(STR(" /Game/Product/Character/Enemy/EN/EN012/BC_EN012_A_WHG_01.BC_EN012_A_WHG_01_C"))) return -5;
    return aim_storage::replaceInterest(pawn,cls->GetPropertiesSize(),current,origin,saved);
}

#include "ai_projectiles.hpp"
#include "runtime.hpp"
}
extern "C" __declspec(dllexport) CppUserModBase* start_mod(){ return new HighFPSFix; }
extern "C" __declspec(dllexport) void uninstall_mod(CppUserModBase* mod){ delete mod; }
