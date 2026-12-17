#pragma once
using Obj=UObject*;
using Point=aim_storage::Point;
using namespace timing;
using Path=std::wstring_view;
using Byte=unsigned char;
using Link=bullets::Link;
uintptr_t addr(Obj o){return reinterpret_cast<uintptr_t>(o);}
void logFix(Path msg){Output::send<LogLevel::Normal>(STR("[HighFPSFix] {}\n"),msg);}
Obj live(const Link& l){
    return l.object && l.index>0 && l.index<FUObjectArray::GetNumElements() && l.live() ? l.object : nullptr;
}
Obj valid(Obj o){Link l{};return l.bind(o)?o:nullptr;}
Obj findObject(Path path){
    // These are exact top-level package paths. The general UE4SS helper
    // scans GUObjectArray on a hash miss to also support nested objects.
    auto* o=valid(UnrealInitializer::ShouldUseHashTables()
        ? FUObjectHashTables::StaticFindObjectByPath(nullptr,path.data())
        : UObjectGlobals::StaticFindObject<UObject*>(nullptr,nullptr,path.data()));
    return o && o->GetPathName()==path ? o : nullptr;
}
std::wstring typePath(Obj o){return o && o->GetClassPrivate()?o->GetClassPrivate()->GetPathName():L"";}
template<typename T> T* field(Obj o,const wchar_t* name){
    if(!o || o->HasAnyFlags(static_cast<EObjectFlags>(RF_NeedLoad|RF_NeedPostLoad|RF_BeginDestroyed|RF_FinishDestroyed))) return nullptr;
    auto* p=o->GetPropertyByNameInChain(name);
    if(!p || p->GetElementSize()!=sizeof(T) || p->GetOffset_Internal()<0 ||
       p->GetOffset_Internal()+int(sizeof(T))>o->GetClassPrivate()->GetPropertiesSize()) return nullptr;
    return reinterpret_cast<T*>(addr(o)+p->GetOffset_Internal());
}
template<typename T> T read(Obj o,const wchar_t* name,T missing={}){
    auto* p=field<T>(o,name);
    return p?*p:missing;
}
int number(Obj o,const wchar_t* n){return read<int>(o,n,-1);}
Obj ref(Obj o,const wchar_t* n){return valid(read<Obj>(o,n));}
struct Array {void* data; int size,capacity;
    bool ok(int max) const {return data && size>0 && size<=capacity && size<=max;}
};
// UE 4.17 functions used below have either no input, a byte or one FName.
// Read the reflected return offset rather than relying on C++ struct padding.
template<typename R,typename A=Byte> R call(Obj o,const wchar_t* name,A arg={},bool out=false){
    auto* fn=o?o->GetFunctionByNameInChain(name):nullptr;
    alignas(16) Byte params[64]{};
    if(!fn || fn->GetParmsSize()>sizeof(params)) throw std::runtime_error("missing function");
    unsigned offset=out?0:fn->GetReturnValueOffset();
    if(offset+sizeof(R)>fn->GetParmsSize()) throw std::runtime_error("unexpected return layout");
    std::memcpy(params,&arg,sizeof(arg));
    o->ProcessEvent(fn,params);
    R value{};
    std::memcpy(&value,params+offset,sizeof(value));
    return value;
}
bool flag(Obj o,const wchar_t* fn){return call<Byte>(o,fn)!=0;}
bool player(Obj o){return flag(o,L"IsPlayerControlled");}
bool enemy(Obj o){
    auto team=ref(o,L"m_ai_team");
    return read<Byte>(o,L"m_team_id")==3 && team && !flag(team,L"IsPlayerTeam");
}
Point location(Obj o){return call<Point>(o,L"K2_GetActorLocation");}
double distance2(Point a,Point b){double x=a.x-b.x,y=a.y-b.y;return x*x+y*y;}
struct Action {int id=-1; bool finished{},pistol{},wg1{},wg5{},wg3{};};
Action action(Obj comp,bool checkWG1=false,Path dualFire={},bool checkWG3=false){
    Action result;
    auto list=read<Array>(comp,L"m_actions");
    if(!list.ok(64)) return result;
    auto* prop=static_cast<FArrayProperty*>(comp->GetPropertyByNameInChain(L"m_actions"));
    auto* inner=static_cast<FStructProperty*>(prop->GetInner());
    if(!inner) return result;
    auto* slot=inner->GetStruct().Get();
    if(!slot || slot->GetName()!=L"VGActionSlot") return result;
    auto* act=slot->GetPropertyByName(L"action");
    auto* done=slot->GetPropertyByName(L"is_anim_finished");
    int stride=inner->GetElementSize();
    if(!act || !done || act->GetElementSize()!=8 || done->GetElementSize()!=1 ||
       stride<8 || stride>1024 || act->GetOffset_Internal()+8>stride || done->GetOffset_Internal()>=stride) return result;
    for(int i=0;i<list.size;++i){
        auto* row=static_cast<Byte*>(list.data)+stride*i;
        auto asset=valid(*reinterpret_cast<Obj*>(row+act->GetOffset_Internal()));
        if(!asset) continue;
        int layer=number(asset,L"layer_index"),id=number(asset,L"action_id");
        if(layer==0){result.id=id;result.finished=row[done->GetOffset_Internal()]!=0;}
        if(layer!=1 || id!=300) continue;
        if(checkWG3)
            result.wg3=asset->GetPathName()==L"/Game/Product/Character/Human/Common/Action/WLC/ACT_AF1_WLC_WG3_Fire.ACT_AF1_WLC_WG3_Fire";
        else if(!dualFire.empty())
            result.wg5=asset->GetPathName()==dualFire;
        else if(checkWG1)
            result.wg1=asset->GetPathName()==L"/Game/Product/Character/Human/Common/Action/WAS/ACT_AF1_WAS_WG1_Fire.ACT_AF1_WAS_WG1_Fire";
        else if(asset->GetPathName()==L"/Game/Product/Character/Human/Common/Action/WHG/ACT_AF1_WHG_WG2_Fire.ACT_AF1_WHG_WG2_Fire") result.pistol=true;
    }
    return result;
}
