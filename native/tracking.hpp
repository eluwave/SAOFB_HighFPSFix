#pragma once
enum class Kind {Asset,Missile,Input,Service,Controller};
struct Pending {Kind kind; Link link;};
struct Observer {
    std::mutex guard;
    std::vector<Pending> pending;
    // Loading threads only enqueue identities. No asset reads or ProcessEvent here.
    void created(Obj o){
        if(!o || o->HasAnyFlags(RF_ClassDefaultObject)) return;
        static const FName names[]={FName(L"VGActionAsset",FNAME_Add),FName(L"VGGuidedMissile",FNAME_Add),
            FName(L"VGBTT_InputKey",FNAME_Add),FName(L"VGBTS_UpdateAim",FNAME_Add),FName(L"VGAIController",FNAME_Add)};
        for(auto* c=o->GetClassPrivate();c;c=c->GetSuperClass()){
            for(int i=0;i<5;++i) if(c->GetNamePrivate().Equals(names[i])){
                Link l{};
                if(!l.bind(o)) return;
                std::lock_guard lock(guard);
                pending.push_back({Kind(i),l});return;
            }
        }
    }
};
struct Handle {
    Link link{};
    std::wstring path;
    double due{};
    Obj get(){
        auto& l=link;
        if(!l.object || l.index<=0 || l.index>=FUObjectArray::GetNumElements()) return nullptr;
        auto* item=FUObjectArray::IndexToObject(l.index);
        if(!item || item->GetUObject()!=l.object || !item->IsValid(false)) return nullptr;
        if(!l.serial) l.serial=item->GetSerialNumber();
        return l.live() && l.object->GetPathName()==path?l.object:nullptr;
    }
};
struct Task:Handle {
    bool input{};
    unsigned attempts{};
    double applied{},stock{};
    Link root{};
    bool update(double now,double desired,bool high){
        if(now<due && (!applied || closeTo(applied,input?desired:(high?1./30-.000001:stock)))) return true;
        due=now+.5;
        auto s=get();
        if(!s || typePath(s)!=(input?L"/Script/VOS_Product.VGBTT_InputKey":L"/Script/VOS_Product.VGBTS_UpdateAim")) return false;
        auto tree=ref(s,L"TreeAsset");
        if(!tree) return ++attempts<5;
        if(typePath(s->GetOuterPrivate())!=L"/Script/AIModule.BehaviorTreeManager") return false;
        auto key=tree->GetPathName();
        double next{};
        bool eligible{};
        if(input){
            if(key!=L"/Game/Product/AI/BehaviorTree/BT_Human_Fire.BT_Human_Fire") return false;
            stock=.05;
            auto parent=ref(s,L"ParentNode");
            eligible=read<Byte>(s,L"m_key")==20 && !read<Byte>(s,L"m_option",1) && read<Byte>(s,L"m_dodge_action") &&
                closeTo(read<float>(s,L"m_random_press_time",-1),0) && typePath(parent)==L"/Script/AIModule.BTComposite_Selector";
            next=eligible && applied?desired:stock;
            auto seq=ref(parent,L"ParentNode"),r=ref(seq,L"ParentNode");
            root={};
            if(eligible && typePath(seq)==L"/Script/AIModule.BTComposite_Sequence" &&
                typePath(r)==L"/Script/AIModule.BTComposite_Selector" && !ref(r,L"ParentNode")) root.bind(r);
        } else {
            double baseRate;
            if(key==L"/Game/Product/AI/BehaviorTree/BT_Human_Battle.BT_Human_Battle" ||
               key==L"/Game/Product/AI/BehaviorTree/BT_Human_AimAttack.BT_Human_AimAttack") baseRate=.001;
            else if(key==L"/Game/Product/AI/BehaviorTree/BT_Human_MoveAttack.BT_Human_MoveAttack") baseRate=.03;
            else return false;
            if(stock && stock!=baseRate) return false;
            stock=baseRate;
            eligible=closeTo(read<float>(s,L"RandomDeviation",-1),0) && closeTo(read<float>(s,L"m_homing_rate",-1),0);
            next=eligible && high ? 1./30-.000001:stock;
        }
        auto value=field<float>(s,input?L"m_press_time":L"Interval");
        if(!value || !closeTo(*value,applied?applied:stock)) return false;
        float old=*value;
        *value=float(next);
        if(!closeTo(*value,next)){*value=old;return false;}
        if(!applied && eligible) logFix(input?L"AI firing task verified":L"Human aim service verified");
        applied=next;
        return eligible;
    }
};
void missile(Obj o,double fps){
    if(fps<=31) return;
    auto cls=typePath(o);
    int limit=cls==L"/Game/Product/Character/Enemy/BO/BO002/Projectlie/PRJ_BO002_Missile.PRJ_BO002_Missile_C"?6000:
        cls==L"/Game/Product/Character/Enemy/EN/EN007/Projectile/PRJ_EN007_Missile.PRJ_EN007_Missile_C"?4000:0;
    auto a=field<float>(o,L"m_acceleration");
    if(limit && a && closeTo(*a,800) && closeTo(read<float>(o,L"m_velocity"),1000) && closeTo(read<float>(o,L"m_velocity_limit"),limit))
        *a=float(24000/fps);
}
Obj targetOf(Obj c){
    auto t=ref(c,L"m_current_target");
    return t?t:valid(call<Obj>(c,L"GetCurrentTarget"));
}
