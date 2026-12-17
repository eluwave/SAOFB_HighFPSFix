#include <initializer_list>
#include "fire.hpp"
#include "light_types.hpp"
namespace {
using namespace light_types;
static_assert(aimCandidate(lightType) && aimCandidate(coopLightType));
static_assert(!aimCandidate(baseLightType));
static_assert(!aimCandidate(L"/Game/Product/Asset/Quest/CoopEXQuest/Enemy/EXCoop02/BC_EN012_A_WHG_01_EX.Other_C"));
static_assert(!aimCandidate(L"/Game/Product/Character/Enemy/EN/EN012/BC_EN012_A_WHG_NM00.BC_EN012_A_WHG_NM00_C"));
static_assert(inspect(coopLightType) && supported(coopLightType));
static_assert(inspect(lightType) && supported(lightType) && supported(baseLightType));
static_assert(!inspect(L"/Game/Product/Asset/Quest/CoopEXQuest/Enemy/EXCoop02/BC_EN012_A_WHG_01_EX.Other_C"));
static_assert(!supported(L"/Game/Product/Character/Enemy/EN/EN012/BC_EN012_A_WHG_NM00.BC_EN012_A_WHG_NM00_C"));
}
#include "projectile.hpp"
#include "interest.hpp"
#include <cassert>
#include <thread>
#include <barrier>
#include <cstdio>
using namespace pacing;
struct Block {
    alignas(8) unsigned char data[1024]{};
    operator ptr() {return reinterpret_cast<ptr>(data);}
    template<class T> void put(int off,T value) { *reinterpret_cast<T*>(data+off)=value; }
};
#include "door_motion.hpp"
static void doorTest(){
    using door_motion::corrected;
    struct V {float x,y,z;};
    for(int fps:{30,60,120,240}) for(V dir:{V{1,0,0},V{0,1,0},V{-1,0,0},V{0,-1,0},V{0,0,-1},V{.6f,-.8f,0}}){
        V p{5500,17500,500};
        for(int i=1;i<=2*fps;++i){
            float t=float(i)/fps;
            if(t>1) t=2-t;
            float step=10*t*t*(3-2*t);
            V raw{p.x+step*dir.x,p.y+step*dir.y,p.z+step*dir.z};
            p=corrected(p,raw,1.f/fps);
            if(fps==30) assert(p.x==raw.x && p.y==raw.y && p.z==raw.z);
        }
        assert(std::abs(p.x-5500-300*dir.x)<.2f);
        assert(std::abs(p.y-17500-300*dir.y)<.2f);
        assert(std::abs(p.z-500-300*dir.z)<.2f);
    }
    assert(corrected(V{},V{8,8,0},.004f).x==8);
    assert(corrected(V{},V{5,0,0},0).x==5);
    std::puts("Door camera direction, frame rates and jump exclusions passed");
}
int main(){
    doorTest();
    {
        using namespace projectile;
        struct FakeShot {unsigned char padding[0x50]; float offset;};
        FakeShot a{},b{};
        Key list[]={{uintptr_t(&a),1},{uintptr_t(&b),2}};
        for(int fps:{10,30,60,90,120,144,165,180,236,240}) {
            projectile::Clock c{}; projectile::Stats stats{};
            float dt=1.f/fps;
            for(int i=0;i<fps*5;i++) {
                Plan p=c.step(list,1,dt,true,stats);
                if(fps<=30) assert(!p.defer && p.dt==dt);
                if(!p.defer) assert(p.dt>0);
            }
            if(fps>30) {
                assert(stats.steps>=149 && stats.steps<=150);
                assert(std::abs(stats.input-stats.output-c.pending)<.00001);
                assert(stats.adjusted==0 && !stats.faults);
            } else assert(stats.bypass==unsigned(fps*5) && stats.held==0);
        }
        projectile::Clock c{}; projectile::Stats stats{};
        float dt=1.f/240;
        for(int i=0;i<4;i++) assert(c.step(list,1,dt,true,stats).defer);
        b.offset=-.002f;
        for(int i=0;i<3;i++) assert(c.step(list,2,dt,true,stats).defer);
        std::swap(list[0],list[1]);
        auto p=c.step(list,2,dt,true,stats);
        assert(!p.defer && p.adjusted==1 && a.offset==0);
        assert(p.dt==b.offset && stats.mixed==1 && c.owesTime());
        b.offset=0;
        for(int i=0;i<3;i++) assert(c.step(list,2,dt,true,stats).defer);
        p=c.step(list,2,dt,true,stats);
        assert(!p.defer && p.dt==a.offset);
        assert(std::abs(p.dt-b.offset-(8*dt+.002f))<.000001);
        assert(stats.first==2 && stats.shortest>=1./30-1e-7);
        a.offset=b.offset=0;
        p=c.step(list,2,dt,false,stats);
        assert(!p.defer && std::abs(p.dt-a.offset-5*dt)<.000001 && p.dt==dt);
        a.offset=0;
        for(float jitter:{.032f,.033f,.031f,.034f,.030f})
            assert(c.step(list,2,jitter,true,stats).dt==jitter);
        for(int fps:{60,120,144,236,240}) {
            float frame=1.f/fps;
            for(int gap=1;gap<=fps/30+2;gap++) {
                projectile::Clock test{};projectile::Stats trace{};
                double travelA=0,travelB=0;
                for(int tick=0;tick<=fps;++tick) {
                    if(tick==gap) a.offset=-frame*.3f;
                    auto step=test.step(list,tick>=gap?2:1,frame,tick<fps,trace);
                    if(step.defer) continue;
                    travelB+=step.dt-b.offset;
                    b.offset=0;
                    if(tick>=gap) {
                        travelA+=step.dt-a.offset;
                        a.offset=0;
                        if((tick-gap+1)*double(frame)<1./30-1e-7) assert(travelA==0);
                    }
                }
                assert(std::abs(travelB-(fps+1)*double(frame))<1e-6);
                assert(std::abs(travelA-(fps+1-gap+.3)*frame)<1e-6);
                assert(trace.first==2 && !trace.faults && !test.owesTime());
            }
        }
        puts("Per-round minimum, staggered phase sweep, zero movement, spawn credit and jitter bypass passed");
        b.offset=0;
        assert(c.step(list,2,dt,true,stats).defer);
        assert(c.step(list,2,dt,false,stats).dt==2*dt);
        assert(c.step(list,1,dt,true,stats).defer);
        assert(std::abs(c.step(list,1,1.f/30,true,stats).dt-9*dt)<.000001);
        assert(c.step(list,1,dt,true,stats).defer);
        assert(!c.step(nullptr,0,dt,true,stats).defer && !c.pending);
        list[1]=list[0];
        assert(!c.step(list,2,dt,true,stats).defer && stats.faults==1);
        puts("Breaker 10-240 FPS, overlap, reorder, carry, reference, release and duplicate checks passed");
    }
    {
        using namespace aim_storage;
        unsigned char obj[lightSize]{},expected[lightSize]{};
        Point v{350,450,150}, o{20,30,40}, saved{288,418,154};
        memcpy(obj+positionOffset,&o,sizeof o);
        memcpy(obj+interestOffset,&v,sizeof v);
        memcpy(expected,obj,sizeof obj);
        assert(replaceInterest(obj,lightSize-1,v,o,saved)<0);
        assert(replaceInterest(obj,lightSize,saved,o,v)<0);
        assert(replaceInterest(obj,lightSize,v,saved,saved)<0);
        assert(replaceInterest(obj,lightSize,v,o,{NAN,1,1})<0);
        assert(replaceInterest(obj,lightSize,v,o,{800,450,150})<0);
        assert(replaceInterest(obj,lightSize,v,o,v)==0);
        assert(!memcmp(expected,obj,sizeof obj));
        assert(replaceInterest(obj,lightSize,v,o,saved)==1);
        memcpy(expected+interestOffset,&saved,sizeof saved);
        assert(!memcmp(expected,obj,sizeof obj));
        assert(replaceInterest(obj,lightSize,saved,o,v)==1);
        assert(!memcmp(obj+interestOffset,&v,sizeof v));
        puts("Light interest exact write, stale data, size, distance and restore checks passed");
    }

    {
        using namespace aim_storage;
        Block sample;
        Point aim{210.25f,-300.125f,99}, origin{25,13,70};
        sample.put(16,aim); // ignored object header
        sample.put(52,aim);
        sample.put(84,Point{aim.x,aim.y,0});
        sample.put(108,origin);
        sample.put(1012,aim);
        auto copy=sample;
        auto m=compare(sample.data,1024,aim,origin);
        assert(m.bytes==1024 && m.count==2 && m.xy==3 && m.position==1);
        assert(m.offsets[0]==52 && m.offsets[1]==1012 && m.posOffset==108);
        assert(compare(sample.data,1023,aim,origin).count==1);
        assert(!compare(sample.data,32769,aim,origin).bytes);
        assert(!compare(sample.data,1024,{},origin).bytes);
        assert(!compare(sample.data,1024,{NAN,1,1},origin).bytes);
        assert(!memcmp(copy.data,sample.data,1024));
        for (int i=160;i<=240;i+=16) sample.put(i,aim);
        m=compare(sample.data,1024,aim,origin);
        assert(m.count==8 && m.offsets[3]==192);
        puts("Inline aim bounds, duplicates, partial matches, control and read-only checks passed");
    }

    {
        Block b,f,root,task,other;
        b.put(0x36a,0x15); b.put(0x188,1); b.put(0x240,2);
        b.put<uint16_t>(0x368,1); b.put<uint16_t>(0x2a0,1); b.put<uint8_t>(0x2a2,3);
        b.put(0x2b0,2); b.put<ptr>(0x238,f); b.put<ptr>(0x298,root);
        f.put<ptr>(72,root);
        {
            FireSlots slots;
            for(int i=0;i<slots.count;++i) slots.tickets[i]=100+i;
            assert(!slots.take(0) && !slots.take(99));
            slots.clear(3);
            for(int i=slots.count-1;i>=0;--i){
                assert(slots.take(100+i)==(i==3?nullptr:&slots.bridges[i]));
                assert(!slots.take(100+i));
            }
            puts("Independent Light firing tickets passed");
        }
        FireBridge fire;
        for (int fps:{30,60,120,240}) {
            float dt=1.f/fps;
            Gate g;
            fire.arm(b,root,task,120000);
            fire.begin(g,other,dt); assert(!g.request);
            fire.begin(g,b,dt); assert(bool(g.request)==(fps>30));
            assert(bool(get<uint8_t>(b,0x36a)&4)==(fps==30));
            g.end(b); assert(get<uint8_t>(b,0x36a)==0x15);
            Gate second;fire.begin(second,b,dt);assert(!second.request);
            fire.arm(b,root,task,5000);fire.begin(second,b,dt);assert(!second.request);
        }
        for(int fps:{30,60,120,240}) {
            for(int us:{120000,24000,3000,0}) {
                int phase=-1;
                Gate g;
                fire.arm(b,root,task,us);
                fire.begin(g,b,1.f/fps,&phase);
                bool held=fps>30 && us>2500000.f/fps;
                assert(bool(g.request)==held);
                assert(phase==(held ? (us<=25000 ? 1 : 0) : 2));
                g.end(b);
                fire.begin(g,b,1.f/fps,&phase);
                assert(phase==0);
            }
        }
        puts("Native observation phases and reference bypass passed");
        {
            TraceOwner who{1,2,3};
            FireExchange x;
            std::barrier sync(2);
            std::thread worker([&]{
                for (int i=0;i<2400;i++) {
                    sync.arrive_and_wait();
                    Gate g;
                    FireReading r;
                    fire.begin(g,b,1.f/(i%3==0 ? 30 : 240),nullptr,&r);
                    assert(r.serial && r.caller==11);
                    assert(r.phase==(i%3==1 ? 1 : 2));
                    assert(bool(g.request)==(i%3==1));
                    g.end(b);
                    r.worker=22; r.active=i%2;
                    fire.finish(r);
                    r.active=99; fire.finish(r);
                    sync.arrive_and_wait();
                }
            });
            for(int i=0;i<2400;i++) {
                auto prev=x.issued;
                fire.arm(b,root,task,i%3==1 ? 20000 : 0,who,11,&x);
                assert(x.previous.serial==prev);
                if (i) assert(x.previous.worker==22 && x.previous.active==(i-1)%2);
                sync.arrive_and_wait();
                sync.arrive_and_wait();
            }
            worker.join();
            fire.arm(b,root,task,0,{1,2,4},11,&x);
            assert(!x.previous.serial);
            Gate g;
            FireReading late;
            fire.begin(g,b,1.f/240,nullptr,&late);
            fire.arm(b,root,task,0,who,11,&x);
            fire.finish(late);
            fire.arm(b,root,task,0,who,11,&x);
            assert(!x.previous.serial);
            fire.begin(g,b,1.f/240,nullptr,&late);
            fire.finish(late);
            fire.arm(b,root,task,0,{1,9,3},11,&x);
            assert(!x.previous.serial);
            puts("2400 cross-thread Light observations, duplicate, stale and identity guards passed");
        }
        auto bypass=[&](){
            Gate g;fire.arm(b,root,task,120000);fire.begin(g,b,1.f/240);assert(!g.request);
        };
        f.put<ptr>(72,other);bypass();f.put<ptr>(72,root);
        f.put<ptr>(80,task);bypass();f.put<ptr>(80,0);
        b.put(0x28c,1);bypass();b.put(0x28c,0);
        b.put(0x2a2,1);bypass();b.put(0x2a2,3);
        b.put(0x240,1);bypass();
        puts("Light Fire entry, deadline, task, interruption and ownership guards passed");
    }
    Block b,f,other;
    b.put(0x36a,0x15); b.put(0x188,1); b.put(0x240,1);
    b.put<uint8_t>(0x2a3,1); b.put(0x2b0,2); b.put<ptr>(0x238,f);
    b.put<ptr>(0x298,other); f.put<ptr>(8,other); f.put(0x41,3);
    for (int fps:{10,30,32,45,60,90,120,144,165,180,240,360}) {
        Clock c;
        int runs=0;
        for(int i=0;i<fps*10;i++){
            c.arm(b);
            Gate g;
            g.begin(c,other,1.f/fps); assert(!g.request);
            g.begin(c,b,1.f/fps);
            if (get<uint8_t>(b,0x36a)&4) ++runs;
            g.end(b);
            assert(get<uint8_t>(b,0x36a)==0x15);
            assert(!c.consume(b,1.f/fps));
        }
        assert(runs==10*std::min(fps,30) && runs==c.passed && c.ticks==10*fps);
    }
    {
        Block node,tasks,parent,kids,seq,branches,memory;
        f.put<ptr>(8,node); f.put<ptr>(0x20,tasks);
        f.put(0x28,1); f.put(0x18,3);
        f.put<ptr>(0x30,memory); f.put(0x38,16);
        tasks.put<ptr>(0,node);
        b.put<ptr>(0x298,parent); node.put<ptr>(0x48,parent);
        parent.put<ptr>(0x48,seq); parent.put(0x60,2);
        parent.put<ptr>(0x58,kids); kids.put<ptr>(8,node); kids.put<ptr>(48,other);
        seq.put(0x60,3); seq.put<ptr>(0x58,branches); branches.put<ptr>(48,parent);
        seq.put<uint16_t>(0x52,4);
        memory.put<uint8_t>(1,255); memory.put<uint8_t>(4,1); memory.put<uint8_t>(5,255);
        assert(beforeNavigation(b,f));
        for (auto fps:{30,60,90,120,144,180,240}) {
            Clock clock;
            int first=0;
            for (int i=0;i<fps;++i) {
                clock.arm(b,std::max(0,400000-i*1000000/fps));
                Gate gate;
                if(i<fps/5) b.put(0x36a,0x11); else b.put(0x36a,0x15);
                gate.begin(clock,b,1.f/fps); gate.end(b);
                if (clock.passed) {first=i;break;}
            }
            if(fps==30) assert(first==6 && !clock.movementSlots);
            else {
                const double walk=(first+4.)/fps;
                assert(clock.movementSlots && walk>=.38 && walk<=.425);
                printf("Simulated %d Hz walk %.1f ms\n",fps,walk*1000);
            }
        }
        auto bypass=[&](Block& block,int offset,int value,int remaining=200000) {
            unsigned char old=block.data[offset];
            block.data[offset]=value;
            Clock clock;
            clock.arm(b,remaining); clock.phase=.99;
            Gate gate;gate.begin(clock,b,1.f/120);
            if(gate.request) fprintf(stderr,"unexpected block offset=%d value=%d remaining=%d\n",offset,value,remaining);
            assert(!gate.request && !clock.movementSlots);
            block.data[offset]=old;
        };
        bypass(tasks,8,1); bypass(f,0x28,2); bypass(memory,4,0);
        bypass(memory,1,1); bypass(b,0x2a3,3); bypass(parent,0x60,3);
        bypass(f,0x28,1,0); bypass(f,0x28,1,30000);
        f.put(0x28,0);f.put<ptr>(8,other);b.put<ptr>(0x298,other);
    }
    {
        Block node,seq,task,selector,options,outer,kids,memory;
        f.put<ptr>(8,node); f.put<ptr>(0x30,memory); f.put(0x38,16);
        b.put<ptr>(0x298,seq); node.put<ptr>(0x48,seq);
        seq.put(0x60,1); seq.put<ptr>(0x58,task); task.put<ptr>(8,node);
        seq.put<ptr>(0x48,selector); selector.put(0x60,4);
        selector.put<ptr>(0x58,options); selector.put<ptr>(0x48,outer);
        outer.put(0x60,2); outer.put<ptr>(0x58,kids);
        kids.put<ptr>(8,other); kids.put<ptr>(48,selector);
        selector.put<uint16_t>(0x52,4); outer.put<uint16_t>(0x52,8);
        for(int i:{1,5,9}) memory.put<uint8_t>(i,255);
        memory.put<uint8_t>(8,1);
        for(int choice:{2,3,4,5}) {
            const int pos=choice-2;
            options.put<ptr>(pos*48,seq); memory.put<uint8_t>(4,pos);
            assert(followChoice(b,f)==choice);
            for(int fps:{30,60,90,120,144,165,240,360}) {
                for(int phase=0;phase<100;++phase) {
                    Clock c; c.arm(b); c.phase=phase/100.;
                    int start=fps/5;
                    for(int i=start;i<fps;++i) {
                        c.arm(b,400000-i*1000000/fps,0,-1,choice);
                        Gate g;g.begin(c,b,1.f/fps);g.end(b);
                        if(!c.passed) continue;
                        assert(c.followHits==c.followSlots+(400000-i*1000000/fps>0) && c.lastChoice==choice);
                        if(fps==30) assert(c.followSlots==0);
                        else {
                            const int tail=choice>=4?4:3;
                            double delta=(i+tail)/double(fps)-(choice>=4?12.:11.)/30;
                            // Noninteger FPS/30 can alternate short and long slots.
                            const double halfSlot=((fps+29)/30)/(2.*fps);
                            assert(delta>=-halfSlot-1e-6 && delta<=halfSlot+1e-6);
                        }
                        break;
                    }
                    assert(c.passed==1 && !c.arrivalSlots && !c.movementSlots);
                }
            }
            options.put<ptr>(pos*48,0);
        }
        options.put<ptr>(0,seq); memory.put<uint8_t>(4,0);
        auto bypass=[&](Block& block,int off,unsigned char value,int choice=2) {
            auto saved=block.data[off];block.data[off]=value;
            Clock c;c.arm(b,180000,0,-1,choice);c.phase=.99;
            Gate g;g.begin(c,b,1.f/240);g.end(b);
            assert(!g.request && !c.followHits);
            block.data[off]=saved;
        };
        bypass(memory,4,1); bypass(memory,8,0); bypass(memory,1,1);
        bypass(f,0x28,1); bypass(b,0x36a,0x35); bypass(f,0x18,2);
        bypass(seq,0x60,2); bypass(selector,0x60,5); bypass(b,0x2a2,1);
        bypass(memory,4,0,3); bypass(memory,4,0,0);
        f.put<ptr>(8,other);b.put<ptr>(0x298,other);f.put<ptr>(0x30,0);
        puts("Follow-up branch, timing, reference, nested and bypass tests passed");
    }
    {
        Block random,outer,kids,selector,options,seq[4],child[4],task[4],memory;
        f.put<ptr>(0x30,memory); f.put(0x38,32);
        outer.put(0x60,2); outer.put<ptr>(0x58,kids);
        random.put<ptr>(0x48,outer); kids.put<ptr>(8,random); kids.put<ptr>(48,selector);
        selector.put<ptr>(0x48,outer); selector.put<ptr>(0x58,options);
        selector.put<uint16_t>(0x52,4);
        for(int i:{1,5,9}) memory.put<uint8_t>(i,255);
        for(int j=0;j<4;++j) {
            options.put<ptr>(48*j,seq[j]);seq[j].put<ptr>(0x48,selector);
            seq[j].put(0x60,1);seq[j].put<ptr>(0x58,child[j]);
            seq[j].put<uint16_t>(0x52,8);
            child[j].put<ptr>(8,task[j]);task[j].put<ptr>(0x48,seq[j]);
        }
        auto select=[&] {
            b.put<ptr>(0x298,outer);f.put<ptr>(8,random);memory.put<uint8_t>(0,0);
        };
        auto write=[&](int j) {
            b.put<ptr>(0x298,seq[j]);f.put<ptr>(8,task[j]);
            memory.put<uint8_t>(0,1);memory.put<uint8_t>(4,j);
        };
        for(int n:{2,4}) {
            selector.put(0x60,n);
            for(int old=2;old<n+2;++old) for(int next=2;next<n+2;++next)
            for(int fps:{30,60,90,120,144,165,240,360}) for(int phase=0;phase<100;++phase) {
                select();
                assert(beforeSelection(b,f,old));
                Clock c;c.arm(b);c.phase=phase/100.;
                bool done=false;
                for(int i=fps/5;i<fps;++i) {
                    const bool first=c.passed==0;
                    c.arm(b,400000-i*1000000/fps,0,-1,first?old:next);
                    Gate g;g.begin(c,b,1.f/fps);g.end(b);
                    if(g.request) continue;
                    if(first && old!=next) {write(next-2);continue;}
                    assert(c.selectionHits && c.priorChoice==old);
                    assert(!c.arrivalSlots && !c.movementSlots);
                    if(old==next) assert(!c.followHits);
                    if(fps==30) assert(!c.followSlots && !c.selectionSlots);
                    else {
                        const double target=((next>=4?12:11)-(old==next))/30.;
                        const double delta=(i+(next>=4?4:3))/double(fps)-target;
                        const double halfSlot=((fps+29)/30)/(2.*fps);
                        assert(delta>=-halfSlot-1e-6 && delta<=halfSlot+1e-6);
                    }
                    done=true;break;
                }
                assert(done);
            }
        }
        select();
        auto reject=[&](Block& block,int off,int value){
            auto saved=block.data[off];block.data[off]=value;
            assert(!beforeSelection(b,f,2));block.data[off]=saved;
        };
        reject(f,0x28,1);reject(memory,0,1);reject(memory,1,1);
        reject(selector,0x60,3);reject(seq[3],0x60,2);reject(b,0x2a2,1);
        reject(child[1],0,1);reject(options,8,1);
        Clock c;c.arm(b,50000,0,-1,5);c.phase=.99;
        Gate g;g.begin(c,b,1.f/240);assert(c.afterNested);
        write(0);c.arm(b);Gate cancelled;cancelled.begin(c,b,1.f/240);
        assert(cancelled.request && !c.afterNested);cancelled.end(b);
        f.put<ptr>(8,other);b.put<ptr>(0x298,other);f.put<ptr>(0x30,0);
        puts("Repeated and changed choices, two/four-way selectors and cancellation passed");
    }
    {
        Block brain,stack,root,task,selector,kids,memory;
        brain.put(0x36a,0x15);brain.put(0x188,1);brain.put(0x240,2);
        brain.put<uint16_t>(0x368,1);brain.put<uint16_t>(0x2a0,1);
        brain.put<uint8_t>(0x2a2,3);brain.put(0x2b0,2);
        brain.put<ptr>(0x238,stack);brain.put<ptr>(0x298,root);
        stack.put<ptr>(72,root);root.put(0x60,3);
        stack.put<ptr>(8,task);stack.put<uint8_t>(0x41,1);
        stack.put<ptr>(0x30,memory);stack.put(0x38,16);
        memory.put<uint8_t>(0,2);memory.put<uint8_t>(1,255);
        task.put<ptr>(0x48,selector);selector.put(0x60,3);
        selector.put<ptr>(0x58,kids);kids.put<ptr>(0,other);
        kids.put<ptr>(48,other);kids.put<ptr>(104,task);
        assert(openingSwing(brain) && !ordinary(brain));
        for (int fps:{30,60,90,120,144,165,180,240,360}) {
            Clock c;c.arm(brain);c.passed=3;
            const int start=fps/6-1;
            for(int i=start;i<=fps/5;++i){
                c.arm(brain,0,0,2,0,200000-i*1000000/fps);
                Gate g;g.begin(c,brain,1.f/fps);
                if(!g.request) {
                    if(fps<=60) assert(i==start && c.swingFrames==0);
                    else assert(std::abs((i+3.)/fps-.2)<=.501/fps);
                    break;
                }
                assert(get<uint8_t>(brain,0x36a)==0x11);
                g.end(brain);assert(get<uint8_t>(brain,0x36a)==0x15);
            }
            assert(c.urgent==1 && c.swingStarts==(fps>30) && c.passed==3);
        }
        auto bypass=[&](Block& block,int off,int value,int us=38000,int expected=2,int recovery=0) {
            auto saved=block.data[off];block.data[off]=value;
            Clock c;c.arm(brain,recovery,0,expected,0,us);c.passed=3;
            Gate g;g.begin(c,brain,1.f/240);
            assert(!g.request && !c.swingFrames && !c.swingStarts);
            block.data[off]=saved;
        };
        bypass(brain,0x36a,0x35);bypass(brain,0x28c,1);bypass(brain,0x2a2,2);
        bypass(brain,0x240,1);bypass(brain,0x2a0,0);bypass(brain,0x368,0);
        bypass(stack,0x41,2);bypass(stack,72+0x41,1);bypass(stack,0x28,1);
        bypass(memory,0,1);bypass(selector,0x60,9);bypass(kids,96,1);
        bypass(root,0x60,2);bypass(memory,0,2,0);bypass(memory,0,2,38000,1);
        bypass(memory,0,2,38000,2,80000);
        Clock c;c.arm(brain,0,0,2,0,38000);c.passed=3;
        Gate g;g.begin(c,brain,1.f/240);assert(g.request);
        brain.put<ptr>(0x298,other);g.end(brain);assert(get<uint8_t>(brain,0x36a)==0x11);
        puts("Swing startup deadline, invalid paths, abort and superseding request passed");
    }
    // Sweep arrival phase relative to the free-running decision clock.
    for (int fps:{30,60,90,120,144,180,240,360}) {
        for(int phase=0;phase<100;++phase) {
            Clock c;
            c.arm(b);
            c.phase=phase/100.;
            for(int i=0;i<fps;++i) {
                c.arm(b,0,std::max(0,166667-i*1000000/fps),2);
                Gate gate;
                gate.begin(c,b,1.f/fps); gate.end(b);
                if(c.passed<3) {
                    assert(c.arrivalSlots==0 || c.passed==2);
                    continue;
                }
                if(fps==30) assert(i==2 && !c.arrivalSlots);
                else {
                    const double arrival=(i+2.)/fps;
                    assert(arrival>=.149 && arrival<=.184 && !c.movementSlots);
                }
                break;
            }
            assert(c.passed==3);
        }
    }
    for(int mode=0;mode<5;++mode) {
        Clock c;
        c.arm(b); c.passed=2; c.phase=.99;
        f.put(0x28,mode==1?1:0);
        b.put(0x36a,mode==2?0x35:0x15);
        c.arm(b,0,mode==3?0:90000,mode==4?3:2);
        Gate gate;gate.begin(c,b,1.f/240);gate.end(b);
        assert(bool(gate.request)==(mode==0));
        c.arm(b);c.phase=.99;
        Gate released;released.begin(c,b,1.f/240);
        assert(!released.request);
    }
    puts("Arrival phase sweep, urgent bypass, cancellation and parallel guards passed");
    // Two distinct threads, one ticket per frame. Exercise every high-FPS
    // slot and ensure neither an unrelated brain nor a second tick consumes it.
    Bridge bridge;
    std::barrier sync(2);
    std::thread worker([&]{
        for(int i=0;i<2400;++i){
            sync.arrive_and_wait();
            Gate unrelated,gate,extra;
            bridge.begin(unrelated,other,1.f/240);
            assert(!unrelated.request);
            bridge.begin(gate,b,1.f/240);
            assert(bool(gate.request)==((i+1)%8!=0));
            gate.end(b);
            assert(get<uint8_t>(b,0x36a)==0x15);
            bridge.begin(extra,b,1.f/240);
            assert(!extra.request);
            sync.arrive_and_wait();
        }
    });
    for(int i=0;i<2400;++i){
        auto snapshot=bridge.arm(b);
        assert(snapshot.ticks==i);
        sync.arrive_and_wait();
        sync.arrive_and_wait();
    }
    worker.join();
    auto result=bridge.arm(b);
    assert(result.ticks==2400 && result.windows==300 && result.deferred==2100);
    assert(bridge.arm(other).ticks==0);
    puts("Cross-thread test passed: 2400 ticks, 300 slots, 2100 deferrals");
    Clock c;
    auto pass=[&](Block& block,int off,int value){
        auto old=block.data[off];block.data[off]=value;
        c.arm(b); Gate g;g.begin(c,b,1.f/240);assert(!g.request);
        g.end(b);assert(block.data[off]==value);block.data[off]=old;
    };
    pass(b,0x36a,0x35); pass(b,0x36a,0x17);pass(b,0x2a3,3);
    pass(b,0x2a2,2);pass(f,0x41,1);pass(b,0x28c,2);
    f.put<ptr>(0,other);f.put<ptr>(8,0);f.put(0x41,0);b.put<uint8_t>(0x2a2,3);
    assert(ordinary(b));
    for (float dt:{.1f,1.f/30,.33f,0.f}) { c.arm(b);assert(!c.consume(b,dt)); }
    Gate g;c.arm(b);g.begin(c,b,1.f/240);assert(g.request);
    b.put(0x36a,0);g.end(b);assert(!get<uint8_t>(b,0x36a));
    puts("30 Hz pacing, reference caps, interruption, ownership and teardown tests passed");
}
