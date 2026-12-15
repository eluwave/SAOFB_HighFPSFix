// One game-thread lease per validated AI weapon. Native updates only
// inspect their own live simulation state and never invoke Lua.
namespace bullets {
using namespace RC::Unreal;
using Update=void(*)(uintptr_t,float);
const auto vtable=base+0x3943778;
const auto native=reinterpret_cast<Update>(base+0x3b58d0);
auto* const slot=reinterpret_cast<void**>(vtable+197*8);

struct Link {
    UObject* object{};
    int index{},serial{};
    bool bind(UObject* p) {
        if(!p) return false;
        index=p->GetInternalIndex();
        if(index<=0 || index>=FUObjectArray::GetNumElements()) return false;
        auto* item=FUObjectArray::IndexToObject(index);
        if(!item || item->GetUObject()!=p || !item->IsValid(false)) return false;
        serial=item->GetSerialNumber();
        object=p;
        return true;
    }
    bool live() const {
        auto* item=FUObjectArray::IndexToObject(index);
        return item && item->GetUObject()==object && item->IsValid(false) && item->GetSerialNumber()==serial;
    }
};
struct Binding {
    Link controller,pawn,component,weapon,bullet;
    UObject **controlled{},**owner{},**child{},**simulation{};
    bool valid() const {
        return controller.live() && pawn.live() && component.live() && weapon.live() && bullet.live()
            && *controlled==pawn.object && *owner==controller.object
            && *child==weapon.object && *simulation==bullet.object;
    }
};
struct Slot {
    std::atomic<uintptr_t> selected{};
    std::mutex guard;
    Binding binding{};
    projectile::Clock clockState{};
    projectile::Stats stats{};
    bool lease{};
    unsigned seen{};
};
Slot slots[64];
unsigned frame{};
bool installed{};
projectile::Plan inspect(Slot& slot,uintptr_t self,float dt,bool enabled) {
    auto& clockState=slot.clockState;
    auto& stats=slot.stats;
    __try {
        if(recovery::get<int>(self,0xc)!=slot.binding.bullet.index) return clockState.fail(dt,stats);
        auto first=recovery::get<uintptr_t>(self,0x5a0);
        auto last=recovery::get<uintptr_t>(self,0x5a8);
        if(first==last) return clockState.step(nullptr,0,dt,enabled,stats);
        if(first<65536 || first%8 || last<first || (last-first)%16 || last-first>16*projectile::capacity)
            return clockState.fail(dt,stats);
        return clockState.step(reinterpret_cast<const projectile::Key*>(first),int((last-first)/16),dt,enabled,stats);
    } __except(EXCEPTION_EXECUTE_HANDLER) {return clockState.fail(dt,stats);}
}

void update(uintptr_t self,float dt) {
    projectile::Plan p{dt};
    for(auto& slot:slots) {
        if(slot.selected.load(std::memory_order_relaxed)!=self) continue;
        std::lock_guard lock(slot.guard);
        if(slot.selected!=self) continue;
        p=inspect(slot,self,dt,slot.lease);
        slot.lease=false;
        if(slot.stats.faults) slot.selected=0;
        break;
    }
    if(!p.defer) native(self,p.dt);
}
bool exchange(Update from,Update to) {
    DWORD old{},ignored{};
    if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old)) return false;
    auto previous=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(to),reinterpret_cast<void*>(from));
    VirtualProtect(slot,sizeof(void*),old,&ignored);
    return previous==reinterpret_cast<void*>(from);
}
bool compatible() {
    constexpr unsigned char head[]={0x4c,0x8b,0xdc,0x55,0x41,0x56,0x49,0x8d,0xab,0x68,0xfe,0xff,0xff,0x48,0x81,0xec,0x88,0x02,0,0,0x48,0x8b,0x81,0xa8,5,0,0};
    constexpr unsigned char consume[]={0xf3,0x0f,0x5c,0x73,0x50,0xf2,0x0f,0x10,0x43,8,0xc7,0x43,0x50,0,0,0,0};
    __try {
        return !memcmp(reinterpret_cast<void*>(base+0x3b58d0),head,sizeof head)
            && !memcmp(reinterpret_cast<void*>(base+0x60b45bd),consume,sizeof consume)
            && *slot==reinterpret_cast<void*>(installed?update:native);
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
UObject** property(UObject* obj,const wchar_t* name) {
    return static_cast<UObject**>(obj->GetValuePtrByPropertyNameInChain(name));
}
bool isAI(UObject* controller) {
    for(auto* c=controller->GetClassPrivate();c;c=c->GetSuperClass())
        if(c->GetFullName().ends_with(STR(" /Script/VOS_Product.VGAIController"))) return true;
    return false;
}
bool compatibleBullet(UObject* bullet) {
    if(*reinterpret_cast<uintptr_t*>(bullet)!=vtable) return false;
    auto* cls=bullet->GetClassPrivate();
    if(!cls || cls->GetPropertiesSize()!=0x5e8) return false;
    auto name=cls->GetFullName();
    constexpr std::wstring_view prefix=L" /Game/Product/Weapon/Bullet/BLT_";
    auto pos=name.find(prefix);
    if(pos==name.npos) return false;
    auto family=name.substr(pos+prefix.size(),3);
    if(family!=L"WHF" && family!=L"WHG" && family!=L"WAS" &&
       family!=L"WSG" && family!=L"WSM" && family!=L"WSR") return false;
    struct Data {unsigned category; float life,speed,accel,gravity,limit;};
    Data data{};
    auto* ptr=bullet->GetValuePtrByPropertyNameInChain(STR("m_bullet_data"));
    if(!ptr) return false;
    std::memcpy(&data,ptr,sizeof data);
    return data.speed>=20000 && data.speed<=95000 && data.speed==data.limit &&
        data.accel==0 && data.gravity==0;
}
int enroll(const Binding& b) {
    if(!installed && (!compatible() || !(installed=exchange(native,update)))) return -1;
    auto id=uintptr_t(b.bullet.object);
    Slot* empty=nullptr;
    for(auto& slot:slots) {
        if(slot.selected==id) {
            std::lock_guard lock(slot.guard);
            if(slot.selected==id && slot.binding.pawn.object==b.pawn.object) slot.seen=frame;
            return 0;
        }
        if(!slot.selected && !empty) empty=&slot;
    }
    if(!empty) return 0;
    std::lock_guard lock(empty->guard);
    empty->binding=b;
    empty->clockState.clear();empty->stats={};
    empty->seen=frame;empty->lease=true;empty->selected=id;
    return 1;
}
int discover(UObject* controller,UObject* pawn) {
    Binding b{};
    if(!b.controller.bind(controller) || !b.pawn.bind(pawn) || !isAI(controller)) return 0;
    b.controlled=property(controller,STR("Pawn"));b.owner=property(pawn,STR("Controller"));
    if(!b.controlled || !b.owner || *b.controlled!=pawn || *b.owner!=controller) return 0;
    struct Array {UObject** items;int count,capacity;};
    auto* list=static_cast<Array*>(pawn->GetValuePtrByPropertyNameInChain(STR("m_weapon_actor_components")));
    if(!list || !list->items || list->count<1 || list->count>16 ||
        list->count>list->capacity || list->capacity>64) return 0;
    int added=0;
    for(int i=0;i<list->count;i++) {
        if(!b.component.bind(list->items[i])) continue;
        b.child=property(b.component.object,STR("ChildActor"));
        if(!b.child || !b.weapon.bind(*b.child)) continue;
        b.simulation=property(b.weapon.object,STR("m_bullet"));
        if(!b.simulation || !b.bullet.bind(*b.simulation) || !compatibleBullet(b.bullet.object)) continue;
        int result=enroll(b);
        if(result<0) return result;
        added+=result;
    }
    return added;
}
bool validate(const Binding& b) {
    __try {return b.valid();}
    __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
int guardedDiscover(UObject* controller,UObject* pawn) {
    __try {return discover(controller,pawn);}
    __except(EXCEPTION_EXECUTE_HANDLER) {return -1;}
}
int sync(const LuaVM& lua) {
    auto* c=reinterpret_cast<UObject*>(lua.get_integer());
    auto* pawn=reinterpret_cast<UObject*>(lua.get_integer());
    bool high=lua.get_integer()>35;
    ++frame;
    for(auto& slot:slots) {
        if(!slot.selected) continue;
        std::lock_guard lock(slot.guard);
        if(!slot.selected) continue;
        if(!validate(slot.binding)) {slot.selected=0;continue;}
        slot.lease=high && frame-slot.seen<=240;
        if(!slot.lease && !slot.clockState.owesTime()) slot.selected=0;
    }
    int result=high && c && pawn ? guardedDiscover(c,pawn):0;
    lua.set_integer(result);
    return 1;
}
void uninstall() {
    for(auto& slot:slots) slot.selected=0;
    if(installed) exchange(update,native);
}
}
