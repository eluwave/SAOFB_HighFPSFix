#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <atomic>
#include <Mod/CppUserModBase.hpp>
#include <LuaMadeSimple/LuaMadeSimple.hpp>
#include "fire.hpp"
#include "interest.hpp"
#include "projectile.hpp"
#include <chrono>
#include <Unreal/AActor.hpp>
#include <Unreal/UObjectArray.hpp>
#include <Unreal/UObject.hpp>
#include <Unreal/CoreUObject/UObject/Class.hpp>
using namespace RC;
using LuaVM=LuaMadeSimple::Lua;
namespace {
using Tick=void(*)(uintptr_t,float,int,void*);
const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
const auto table=base+0x3968e30;
const auto original=reinterpret_cast<Tick>(base+0x1c073e0);
pacing::Bridge bridge;
pacing::FireBridge fireBridge;
std::atomic<uintptr_t> light{};
// Diagnostic counters only. No game state is shared across threads.
std::atomic<uintptr_t> watched{};
std::atomic<unsigned> calls{}, matches{}, foreign{};
std::atomic<DWORD> caller{};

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
    calls.fetch_add(1,std::memory_order_relaxed);
    if (self && self==watched.load(std::memory_order_relaxed)) {
        matches.fetch_add(1,std::memory_order_relaxed);
        if (GetCurrentThreadId()!=caller.load(std::memory_order_relaxed))
            foreign.fetch_add(1,std::memory_order_relaxed);
    }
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
bool ready(uintptr_t brain) {
    constexpr unsigned char check[]={0xf6,0x87,0x6a,3,0,0,4,0x74,8,0x48,0x8b,0xcf,0xe8,0x79,0x9b,0xff,0xff};
    __try {
        if (!brain || recovery::get<uintptr_t>(brain,0)!=table) return false;
        auto slot=recovery::get<Tick>(table,97*8);
        if (slot==pacedTick) return true;
        if (slot!=original || memcmp(reinterpret_cast<void*>(base+0x1c073f6),check,sizeof(check))) return false;
        return replace(original,pacedTick);
    } __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
int lightImpl(const LuaVM& lua,bool trace) {
    const uintptr_t brain=lua.get_integer();
    const uintptr_t root=lua.get_integer();
    const uintptr_t task=lua.get_integer();
    const int left=static_cast<int>(lua.get_integer());
    if (!brain || !root || !task || brain==watched.load() || !ready(brain)) {
        fireBridge.arm(0,0,0,0);
        light=0;
        return 0;
    }
    pacing::TraceOwner who{};
    pacing::FireExchange exchange{};
    if (trace) {
        who.controller=lua.get_integer();
        who.pawn=lua.get_integer();
        who.target=lua.get_integer();
    }
    const auto stats=fireBridge.arm(brain,root,task,left,who,GetCurrentThreadId(),trace ? &exchange : nullptr);
    light=brain;
    lua.set_integer(stats.ticks);
    lua.set_integer(stats.requests);
    lua.set_integer(stats.roots);
    lua.set_integer(stats.held);
    lua.set_integer(stats.tasks);
    lua.set_integer(stats.passed);
    if (!trace) return 6;
    const auto& r=exchange.previous;
    lua.set_integer(r.phase);
    lua.set_integer(r.active);
    lua.set_integer(r.caller);
    lua.set_integer(r.worker);
    lua.set_integer(r.serial);
    lua.set_integer(exchange.issued);
    return 12;
}
int armLight(const LuaVM& lua) { return lightImpl(lua,false); }
int traceLight(const LuaVM& lua) { return lightImpl(lua,true); }
int arm(const LuaVM& lua) {
    const uintptr_t brain=lua.get_integer();
    if (!ready(brain)) { bridge.arm(0); watched=0; return 0; }
    // One authorization per game-thread callback, only for this exact component.
    if (watched.load(std::memory_order_relaxed)!=brain) {
        matches=0; foreign=0; watched=brain;
    }
    caller.store(GetCurrentThreadId(),std::memory_order_relaxed);
    const int recoveryUs=static_cast<int>(lua.get_integer());
    const int arrivalUs=static_cast<int>(lua.get_integer());
    const int expected=static_cast<int>(lua.get_integer());
    const int choice=static_cast<int>(lua.get_integer());
    const int swing=static_cast<int>(lua.get_integer());
    const auto timer=bridge.arm(brain,recoveryUs,arrivalUs,expected,choice,swing);
    lua.set_integer(timer.ticks);
    lua.set_integer(timer.windows);
    lua.set_integer(timer.deferred);
    lua.set_integer(timer.passed);
    lua.set_integer(timer.urgent);
    lua.set_integer(calls.load());
    lua.set_integer(matches.load());
    lua.set_integer(foreign.load());
    lua.set_integer(timer.movementSlots);
    lua.set_integer(timer.parallelPasses);
    lua.set_integer(timer.arrivalSlots);
    lua.set_integer(timer.followHits);
    lua.set_integer(timer.followSlots);
    lua.set_integer(timer.lastChoice);
    lua.set_integer(timer.selectionHits);
    lua.set_integer(timer.selectionSlots);
    lua.set_integer(timer.priorChoice);
    lua.set_integer(timer.swingStarts);
    lua.set_integer(timer.swingFrames);
    return 19;
}
// Called synchronously from the game-thread sampler, never from pacedTick.
// The object is resolved by the Lua sampler for this call only.
int replaceLight(uintptr_t address,aim_storage::Point current,aim_storage::Point origin,aim_storage::Point saved) {
    auto* pawn=reinterpret_cast<RC::Unreal::UObject*>(address);
    auto* cls=pawn ? pawn->GetClassPrivate() : nullptr;
    if (!cls || cls->GetPropertiesSize()!=aim_storage::lightSize) return -4;
    const auto name=cls->GetFullName();
    if (!name.ends_with(STR(" /Game/Product/Character/Enemy/EN/EN012/BC_EN012_A_WHG_01.BC_EN012_A_WHG_01_C"))) return -5;
    return aim_storage::replaceInterest(pawn,cls->GetPropertiesSize(),current,origin,saved);
}
int applyInterest(const LuaVM& lua) {
    const auto address=static_cast<uintptr_t>(lua.get_integer());
    aim_storage::Point current{lua.get_float(),lua.get_float(),lua.get_float()};
    aim_storage::Point origin{lua.get_float(),lua.get_float(),lua.get_float()};
    aim_storage::Point saved{lua.get_float(),lua.get_float(),lua.get_float()};
    int result=-6;
    __try { result=replaceLight(address,current,origin,saved); }
    __except(EXCEPTION_EXECUTE_HANDLER) { result=-6; }
    lua.set_integer(result);
    return 1;
}

#include "ai_projectiles.hpp"

class HighFPSFix final : public CppUserModBase {
public:
    HighFPSFix() { ModName=STR("HighFPSFix"); ModVersion=STR("2.0-beta.1"); }
    ~HighFPSFix() override {
        bullets::uninstall();
        if (recovery::get<Tick>(table,97*8)==pacedTick) replace(pacedTick,original);
    }
    void on_lua_start(StringViewType name,LuaVM&,LuaVM& main,LuaVM&,LuaVM*) override {
        if (name!=STR("EnemyTiming")) return;
        main.register_function("ArmBO008Clock12",arm);
        main.register_function("ArmLightFire13",armLight);
        main.register_function("TraceLightFire15",traceLight);
        main.register_function("ApplyLightInterest17",applyInterest);
        main.register_function("SyncAIProjectiles",bullets::sync);
    }
};
}
extern "C" __declspec(dllexport) CppUserModBase* start_mod(){ return new HighFPSFix; }
extern "C" __declspec(dllexport) void uninstall_mod(CppUserModBase* mod){ delete mod; }
