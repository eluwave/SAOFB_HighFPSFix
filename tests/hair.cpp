#define NOMINMAX
#include "hair.hpp"
#include <cstdio>
#include <vector>
#include <initializer_list>
using namespace physx;
static PxFilterFlags filter(PxFilterObjectAttributes,PxFilterData,PxFilterObjectAttributes,PxFilterData,PxPairFlags& flags,const void*,PxU32) {
 flags=PxPairFlag::eCONTACT_DEFAULT;return PxFilterFlag::eDEFAULT;
}
#include <Windows.h>
int wmain(int argc,wchar_t**argv){
 if(argc!=2 || GetModuleHandleW(L"PhysX3_x64.dll") || GetModuleHandleW(L"PhysX3Common_x64.dll"))return 5;
 puts("started without PhysX");
 if(!LoadLibraryExW(argv[1],nullptr,LOAD_WITH_ALTERED_SEARCH_PATH)){printf("error=%lu\\n",GetLastError());return 6;}
 if(!GetModuleHandleW(L"PhysX3Common_x64.dll"))return 7;
 setbuf(stdout,nullptr);
 PxDefaultAllocator alloc; PxDefaultErrorCallback error;
 auto* f=PxCreateFoundation(PX_FOUNDATION_VERSION,alloc,error);
 if(!f)return 1;
 PxTolerancesScale scale;scale.length=100;scale.speed=1000;
 auto* px=PxCreatePhysics(PX_PHYSICS_VERSION,*f,scale); if(!px)return 2;
 auto* pool=PxDefaultCpuDispatcherCreate(1);
 PxSceneDesc desc(scale);desc.cpuDispatcher=pool;desc.filterShader=filter;
 desc.flags|=PxSceneFlag::eENABLE_PCM;
 auto* scene=px->createScene(desc);if(!scene)return 3;
 auto* mat=px->createMaterial(0,0,0);

 auto add=[&](PxRigidDynamic* act,const PxGeometry& g,int id,int bone){
 auto* s=px->createShape(g,*mat,true);s->setContactOffset(.025f);s->setSimulationFilterData(PxFilterData(bone,1u<<17,id,17u<<21));act->attachShape(*s);s->release();scene->addActor(*act);return s;};
 auto* a=px->createRigidDynamic(PxTransform(PxVec3(0)));
 a->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC,true);
 auto* head=add(a,PxCapsuleGeometry(7.53125f,1.5625f),3,0);

 struct Case {unsigned index; float x,y,z; bool valid;};
 Case cases[]={
 {9,11.25f,7.5f,5.0f,true},
{14,11.25f,7.5f,5.0f,true},
{9,11.25f,7.5f,5.5f,true},
{4,9.5f,7.5f,5.0f,true},
{5,7.5f,2.5f,3.0f,false},
{8,7.5f,2.5f,3.0f,false},
{6,5.0f,0.5f,1.5f,false},
{9,3.0f,1.0f,2.0f,false},
{10,5.5f,1.0f,2.0f,false},
{12,11.0f,7.5f,5.0f,false},
{14,11.0f,6.5f,4.0f,false},
{6,7.0f,1.5f,2.0f,false},
{9,7.0f,1.5f,2.0f,false},
{8,15.0f,7.5f,5.5f,true},
{4,13.0f,5.5f,4.0f,false},
{19,15.0f,10.0f,5.0f,false},
{25,15.0f,10.0f,5.0f,false},
{2,7.5f,4.0f,1.5f,false},
{10,11.0f,4.0f,4.0f,false},
{2,5.5f,7.5f,2.5f,false},
{12,10.0f,8.0f,5.0f,false},
{2,3.0f,5.0f,1.0f,false},
{4,7.5f,2.0f,4.0f,false},
{3,5.0f,3.0f,7.0f,false},
{4,7.5f,3.0f,7.5f,false},
{6,5.0f,3.0f,7.0f,false},
{7,7.5f,3.0f,7.5f,false},
{8,12.0f,7.5f,6.0f,false},
{2,11.0f,7.5f,5.0f,false},
{2,7.5f,4.0f,1.5f,false},
{2,6.5f,5.0f,1.0f,false},
{4,7.0f,4.0f,4.0f,false},
{4,1.5f,7.5f,3.5f,false},
{2,2.0f,7.5f,4.0f,false},
{4,2.0f,7.5f,4.0f,false},
{5,5.5f,1.0f,1.5f,false},
{9,8.5f,8.5f,2.5f,false},
{12,5.5f,1.0f,1.5f,false},
{2,6.0f,6.5f,2.5f,false},
 };
 for(auto v:cases)for(float scale:{.8f,1.f,1.092f,1.3f}){
    if(bool(hair::identify(v.index,PxVec3(v.x,v.y,v.z)*(.5f*scale)))!=v.valid)return 14;
 }
 for(auto& p:hair::profiles)for(float scale:{.8f,1.f,1.092f,1.3f})for(bool scaled:{true,false}){
 auto* b=px->createRigidDynamic(PxTransform(PxVec3(14,0,0)));
 auto* box=add(b,PxBoxGeometry(PxVec3(p.x,p.y,p.z)*(.5f*scale)),4,p.index);
 float contact=p.z*.005f*(scaled?scale:1.f);box->setContactOffset(contact);
 auto* c=px->createRigidDynamic(PxTransform(PxVec3(14,0,-p.childDistance*scale)));
 add(c,PxCapsuleGeometry(p.childRadius*scale,4),4,p.index+1);
 auto* anchor=px->createRigidDynamic(PxTransform(PxVec3(14,0,p.anchorDistance*scale)));
 anchor->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC,true);
 add(anchor,PxCapsuleGeometry(p.anchorRadius*scale,1),4,p.index-1);
 if(p.index==8 && scale==1.092f && !scaled){
    hair::Controller capture;
    auto r=capture.update(-1.5f);
    printf("Geofront02 replay: contact=%.5f matches=%u rest=%.2f\n",contact,r.matches,box->getRestOffset());
    if(r.matches!=1 || box->getRestOffset()!=-1.5f)return 40;
    capture.update(0);
 }
 hair::Clock clk;
 hair::Controller ctrl;
 for(float fps:{15.f,30.f,60.f,120.f,240.f,360.f,120.f,60.f,30.f}){
    for(int i=0;i<fps;i++)clk.push(i==2?.09f:1.f/fps);
    float expected=fps<=30?0:fps==60?-.85f:fps==120?-1.3f:-1.5f;
    if(fabsf(clk.target-expected)>.001f)return 7;
    auto r=ctrl.update(clk.target);

    if(r.matches!=1||fabsf(box->getRestOffset()-expected)>.001f)return 8;
    if(head->getRestOffset()!=0||box->getContactOffset()!=contact||ctrl.update(clk.target).changed)return 9;
 }
 box->setContactOffset(.05f);
 if(ctrl.update(-1.5f).matches || box->getRestOffset()!=0)return 41;
 box->setContactOffset(contact);
 box->setRestOffset(-.42f);
 if(ctrl.update(-1.5f).skipped!=1||box->getRestOffset()!=-.42f)return 10;
 box->setRestOffset(0);ctrl.update(-1.5f);
 if(ctrl.update(0).changed!=1||box->getRestOffset()!=0)return 11;
 ctrl.update(-1.5f);anchor->release();
 if(ctrl.update(-1.5f).changed!=1||box->getRestOffset()!=0)return 12;

 b->release();c->release();
 }

 std::vector<PxRigidDynamic*> twins;
 std::vector<PxShape*> boxes;
 for(auto& p:std::initializer_list<hair::Profile>{{19,15,10,5,.5f,3,1.06f,12.74f},{25,15,10,5,.5f,3,1.06f,12.71f}}){
    if(p.index!=19 && p.index!=25)continue;
    auto* a1=px->createRigidDynamic(PxTransform(PxVec3(float(p.index),0,1.06f)));
    a1->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC,true);
    add(a1,PxCapsuleGeometry(.5f,1),44,p.index-1);
    auto* r1=px->createRigidDynamic(PxTransform(PxVec3(float(p.index),0,0)));
    boxes.push_back(add(r1,PxBoxGeometry(7.5f,5,2.5f),44,p.index));
    auto* c1=px->createRigidDynamic(PxTransform(PxVec3(float(p.index),0,-p.childDistance)));
    add(c1,PxCapsuleGeometry(3,5),44,p.index+1);
    twins.insert(twins.end(),{a1,r1,c1});
 }
 hair::Controller pair;
 if(pair.update(-1.5f).changed!=0 || pair.update(0).changed!=0)return 15;
 for(auto* s:boxes)if(s->getRestOffset()!=0)return 16;
 for(auto* t:twins)t->release();
 puts("excluded paired roots unchanged");
 auto* field=scene;
 auto* preview=px->createScene(desc);
 if(!preview)return 22;
 auto& p=hair::profiles[4];
 auto spawn=[&](PxScene* world,float scale){
 scene=world;
 auto* b=px->createRigidDynamic(PxTransform(PxVec3(14,0,0)));
 auto* box=add(b,PxBoxGeometry(PxVec3(p.x,p.y,p.z)*(.5f*scale)),4,p.index);
 float contact=p.z*.005f*scale;box->setContactOffset(contact);
 auto* c=px->createRigidDynamic(PxTransform(PxVec3(14,0,-p.childDistance*scale)));
 add(c,PxCapsuleGeometry(p.childRadius*scale,4),4,p.index+1);
 auto* anchor=px->createRigidDynamic(PxTransform(PxVec3(14,0,p.anchorDistance*scale)));
 anchor->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC,true);
 add(anchor,PxCapsuleGeometry(p.anchorRadius*scale,1),4,p.index-1);
 return std::pair{box,c};
 };
 auto fpair=spawn(field,1.092f);
 fpair.first->setContactOffset(.0275f);
 auto ppair=spawn(preview,1.f);
 hair::Controller ctrl;
 auto check=[&](int matches,int changed,float fieldRest,float previewRest){
 auto r=ctrl.update(-1.5f);
 printf("matches=%u changed=%u field=%.2f preview=%.2f\n",r.matches,r.changed,fpair.first->getRestOffset(),ppair.first->getRestOffset());
 return r.matches==matches && r.changed==changed && fpair.first->getRestOffset()==fieldRest && ppair.first->getRestOffset()==previewRest;
 };

 fpair.second->setGlobalPose(PxTransform(PxVec3(14,0,(-p.childDistance-2.1f)*1.092f)));
 // A new component in an invalid pose must not inherit preview approval.
 if(!check(1,1,0,-1.5f))return 24;
 fpair.second->setGlobalPose(PxTransform(PxVec3(14,0,-p.childDistance*1.092f)));
 if(!check(2,1,-1.5f,-1.5f))return 25;
 fpair.second->setGlobalPose(PxTransform(PxVec3(14,0,(-p.childDistance-2.1f)*1.092f)));
 if(!check(2,0,-1.5f,-1.5f))return 27;
 if(ctrl.update(-1.3f).retained!=1 || fpair.first->getRestOffset()!=-1.3f)return 28;
 if(ctrl.update(0).changed!=2 || fpair.first->getRestOffset()!=0)return 29;
 if(!check(2,2,-1.5f,-1.5f))return 30;
 fpair.first->setRestOffset(0);
 if(!check(2,1,-1.5f,-1.5f))return 31;
 // Replace a neighbor while stretched. The new chain must qualify afresh.
 field->removeActor(*fpair.second);
 auto* replacement=px->createRigidDynamic(fpair.second->getGlobalPose());
 scene=field;
 add(replacement,PxCapsuleGeometry(p.childRadius*1.092f,4),4,p.index+1);
 if(!check(1,1,0,-1.5f))return 32;
 fpair.second->release();
 replacement->setGlobalPose(PxTransform(PxVec3(14,0,-p.childDistance*1.092f)));
 if(!check(2,1,-1.5f,-1.5f))return 33;
 preview->release();
 if(ctrl.update(-1.5f).matches!=1||fpair.first->getRestOffset()!=-1.5f)return 26;
 ctrl.update(0);
 hair::Timing timing;
 for(int i=1;i<=13;++i)timing.tick(1.f/240,i/240.);
 if(fpair.first->getRestOffset()!=-1.5f)return 50;
 fpair.first->setRestOffset(0);
 for(int i=14;i<=26;++i)timing.tick(1.f/240,i/240.);
 if(fpair.first->getRestOffset()!=-1.5f)return 51;
 for(int i=1;i<=4;++i)timing.tick(1.f/30,.11+i/30.);
 if(fpair.first->getRestOffset()!=0)return 52;
 puts("Spawn, reset and 30 FPS restoration passed");
 a->release();
 mat->release();scene->release();pool->release();px->release();f->release();
}
