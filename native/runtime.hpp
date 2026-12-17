#include "objects.hpp"
#include "assets.hpp"
#include "world.hpp"
#include "camera.hpp"
#include "door_camera.hpp"
#include "player_cooldown.hpp"
class HighFPSFix final:public CppUserModBase {
    World world;
    Assets assets;
    Samples samples;
    Camera camera;
    DoorCamera door;
    hair::Timing hairTiming;
    HandgunTiming handgunTiming;
    Hook::GlobalCallbackId tickHook{},objectHook{},restoreHook{};
    bool reportedError{};
    void tick(float dt){
        using Clock=std::chrono::steady_clock;
        auto start=Clock::now();
        double now=std::chrono::duration<double>(start.time_since_epoch()).count();
        hairTiming.tick(dt,now);
        assets.swap(now,samples.hold(now));
        if(samples.sample(now)) assets.schedule(now,samples.fps);
        assets.step(now);
        camera.update(now,samples.fps);
        door.update(live(camera.local));
        static const bool compatibleRecoil=HandgunTiming::spreadCompatible();
        if(restoreHook && compatibleRecoil) world.recoil.begin(dt,now,samples.fps);
        world.update(assets,now,samples.fps);
        if(restoreHook) handgunTiming.update(live(camera.local),now,samples.fps,dt);
    }

public:
    HighFPSFix(){ModName=STR("HighFPSFix");ModVersion=STR("2.0-beta.7");}
    void on_unreal_init() override {
        auto* dos=reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        auto* nt=reinterpret_cast<IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
        if(nt->FileHeader.TimeDateStamp!=0x5e0517a6 || nt->OptionalHeader.SizeOfImage!=0xfa65000){
            logFix(L"Unsupported executable, timing disabled");return;
        }
        if(!UE4SSRuntime::IsEngineTickAvailable()){logFix(L"EngineTick unavailable");return;}
        objectHook=Hook::RegisterStaticConstructObjectPostCallback(
            [this](Hook::TCallbackIterationData<UObject*>& data,const FStaticConstructObjectParameters&){
                try {world.observer.created(data.GetCurrentResolvedReturnValue());} catch(...) {}
            },{false,false,STR("HighFPSFix"),STR("ObserveObjects")});
        restoreHook=Hook::RegisterEngineTickPostCallback(
            [this](Hook::TCallbackIterationData<void>&,UEngine*,float,bool){
                handgunTiming.restore(true);
                try {world.recoil.finish();} catch(...) {}
            },{false,false,STR("HighFPSFix"),STR("RestoreHandgun")});
        tickHook=Hook::RegisterEngineTickPreCallback(
            [this](Hook::TCallbackIterationData<void>&,UEngine*,float dt,bool){
                try {handgunTiming.restore();tick(dt);} catch(...) {if(!reportedError){logFix(L"Frame skipped due to reflection error");reportedError=true;}}
            },{false,false,STR("HighFPSFix"),STR("Timing")});
        logFix(tickHook && objectHook?L"2.0-beta.7 native timing initialized":L"Native callbacks unavailable");
    }
    ~HighFPSFix() override {
        if(restoreHook) Hook::UnregisterCallback(restoreHook);
        if(objectHook) Hook::UnregisterCallback(objectHook);
        if(tickHook) Hook::UnregisterCallback(tickHook);
        bullets::uninstall();
        if(clockInstalled) replace(pacedTick,original);
    }
};
