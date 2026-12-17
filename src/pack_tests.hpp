#pragma once
#include "soil_tests.hpp"
#include "pack_log.hpp"
#include <stdarg.h>
#include <string>
namespace checks::packing {
using namespace dt::soil;
using namespace dt::soil::tamp;
using terrain::vec;
using terrain::put;
// Mock only the engine calls. The same registry, contact filtering, dispatch
// and density readback run in the DLL. No game code runs in offline tests.
inline std::string lines;
inline void capture(const char* format,...){
    char text[768];
    va_list args;
    va_start(args,format);
    int n=vsnprintf(text,sizeof text,format,args);
    va_end(args);
    assert(n>0 && n<int(sizeof text));
    lines+=text;lines+='\n';
}
inline void logTest(Buckets& b){
    lines.clear();LogState state{};
    memset(b.report,0,sizeof b.report);
    b.scan={};b.scan.tick=83000;b.scan.status="ready";
    b.scan.matched[Excavator]=1;
    auto& r=b.report[Excavator];b.scan.fitted[Excavator]=1;
    r.seen=r.loaded=r.motion=1;r.lastBody=8388628;r.firstContact=r.lastContact=b.scan.tick;
    state.update(b,capture);
    assert(lines.find("recognized excavator bucket")!=std::string::npos);
    auto n=lines.size();
    for(int i=0;i<90;i++){++b.scan.tick;++r.lastContact;++r.loaded;++r.motion;state.update(b,capture);}
    assert(lines.size()==n);
    b.scan.tick+=12;state.update(b,capture);
    assert(lines.find("motion 91")!=std::string::npos && lines.find("increased compaction")==std::string::npos);
    r.loaded=1;r.firstContact=r.lastContact=++b.scan.tick;r.submitted=4;
    state.update(b,capture);
    assert(lines.find("pressed 4 cells")!=std::string::npos && lines.find("increased compaction")==std::string::npos);
    r.increased=1;r.before=13107;r.after=26214;r.changedCell=512;
    r.slopePresses=3;r.slopeIncreases=1;r.fieldTicks=1;r.lowerTicks=2;r.squeezeTicks=1;r.dragTicks=3;
    r.bracedTicks=r.bracedIncreases=1;r.frameTicks=2;
    state.update(b,capture);n=lines.size();
    assert(lines.find("20.000% to 40.000%")!=std::string::npos);
    state.update(b,capture);assert(lines.size()==n);
    state.flush(b,capture);assert(!r.loaded && !state.previous.status);
    assert(lines.find("steep cells pressed 3, increased 1")!=std::string::npos);
    assert(lines.find("fitted excavator 1, loader 0")!=std::string::npos);
    assert(lines.find("field 0 ticks 1")!=std::string::npos);
    assert(lines.find("lowering ticks 2, assisted ticks 1, braced ticks 1")!=std::string::npos);
    assert(lines.find("frame samples 2, braced increases 1")!=std::string::npos);
    assert(lines.find("drag 3, released or lifting 0, motion")!=std::string::npos);
    puts("PASS. Bucket log recognition, contact filter counts, density change, quiet holds and reset.");
}
inline void run(Layout l={},RestLayout r={},uint8_t bucketClass=3){
    if(!l.ready()){
        l.speed=0x6ac;l.tread=0x6b0;
        l.width=300;l.height=304;l.scale=308;l.originX=312;l.originZ=316;
        l.tick=340;l.tools=400;l.dirty=460;l.machines=520;l.ground=600;
        r.excavators=0x11810;r.physics=0x4a20;r.bucket=0x1a20;r.body=0x1000;r.local=0x155b4;r.seat=0x154ec;
    }
    static Buckets b{};
    b.reset();
    memset(b.report,0,sizeof b.report);
    static Motion motion,frame;
    static bool frameRemote;
    static unsigned frameReads;
    static bool remote,change;
    static unsigned calls;
    static float pa[1024],travel,ground[1024][8];
    static uintptr_t expected,physics,terrain;
    std::vector<uint64_t> mem(0x30000/8),machine(0x2200/8),tool(0x1800/8);
    uintptr_t w=uintptr_t(mem.data()),m=uintptr_t(machine.data()),p=uintptr_t(tool.data());
    expected=w;physics=w+r.physics;terrain=w+l.ground;
    remote=false;change=true;calls=0;
    motion={{0,1,0,0},{0,-.6f,0,0},{}};
    for(auto& col:ground){col[0]=-.5f;col[2]=0;col[4]=.5f;}
    constexpr uint32_t id=8388628,frameId=8388615;
    frame={};frameReads=0;frameRemote=false;
    Api api{
        [](uintptr_t grid,uint32_t cell)->const float*{
            assert(grid==terrain && cell<1024);return ground[cell];
        },
        [](uintptr_t world,uint32_t cell,float pressure,float distance,float depth,float y,float vibration){
            assert(world==expected && cell<1024 && pressure>=1000 && pressure<=1.e6f);
            assert(distance>0 && distance<=.025f && depth==.30f && vibration==0);
            assert(y==ground[cell][0]+ground[cell][4]);
            pa[cell]=pressure;travel=distance;++calls;
            auto d=uintptr_t(ground[cell])+8;
            if(change)put(d,uint16_t(fetch<uint16_t>(d)+1));
        },
        [](void* a,uintptr_t x,uint32_t i){assert(x==physics && (i==id || i==frameId));memcpy(a,i==id?&motion.v:&frame.v,16);return a;},
        [](void* a,uintptr_t x,uint32_t i){assert(x==physics && (i==id || i==frameId));memcpy(a,i==id?&motion.w:&frame.w,16);return a;},
        [](void* a,uintptr_t x,uint32_t i){
            assert(x==physics && (i==id || i==frameId));if(i==frameId)++frameReads;
            memcpy(a,i==id?&motion.center:&frame.center,32);return a;
        },
        [](uintptr_t x,uint32_t i){assert(x==expected && (i==id || i==frameId));return i==id?remote:frameRemote;}
    };
    float limits[1024]{};
    put(w+l.width,32u);put(w+l.height,32u);put(w+l.scale,.25f);
    put(w+l.originX,-16);put(w+l.originZ,-16);put(w+l.tools,vec(limits,1024));
    uintptr_t machines[]={m,p};
    Controls inputs[2]{};
    auto& control=inputs[0];
    auto seat=[&](bool active){
        put(w+r.seat,0u);put(w+r.seat+4,active?2u:0u);
        put(w+0x15308,vec(inputs,2));
    };
    Vec exc=vec(machines,1),loaders{};
    put(w+l.machines,vec(machines,2));
    put(w+r.excavators,uintptr_t(&exc));put(w+0x11640,uintptr_t(&loaders));
    put(m+r.bucket,p);put(p+0xfe0,bucketClass);put(p+0xfe8,m);put(p+r.body,id);put(p+0x104c,id);
    put(w+0x11840,w+0x2000);put(w+0x11850,w+0x2010);put(w+0x11860,w+0x2020);
    put(p+0xff0,w+0x2000);
    Body body{};body.id=id;body.enabled=1;
    Tool t{};t.body=id;t.push=1;
    put(w+0x4a50,vec(&body,1));put(w+0x5a68,vec(&t,1));put(w+0x5a80,vec(machines+1,1));
    Contact c[82]{};
    for(unsigned i=0;i<81;i++){
        c[i].body=id;c[i].other=~0u;c[i].ny=1;c[i].impulse=12;
        c[i].p={.25*(int(i%9)-4)+.125,0,.25*(int(i/9)-4)+.125,0};
        c[i].limit=i==0?10.f:20.f;
    }
    put(w+0x5908,vec(c,81));
    uint32_t tick=57452;
    auto step=[&](unsigned n){
        put(w+l.tick,++tick);
        calls=0;
        b.tick(w,l,r,api);
        assert(calls==n);
    };
    put(p+0xfe0,uint8_t(4));step(0);assert(b.scan.unsupported==1); // tiltrotator
    put(p+0xfe0,bucketClass);put(p+r.body,id+1);step(0);assert(b.scan.mismatch==1);
    put(p+r.body,id);
    step(81);assert(b.scan.matched[Excavator]==1 && b.report[Excavator].after==1);
    assert(b.report[Excavator].increased==81 && pa[12*32+12]==46080 && fabs(travel-.01)<1.e-6);
    b.tick(w,l,r,api);assert(calls==81);
    motion.v.y=-.10f;step(81);assert(pa[12*32+12]==11520);
    motion.v.y=-.6f;
    c[0].limit=20;step(0);assert(b.report[Excavator].native==1); // native support
    c[0].limit=10;c[0].ignore=1;step(0);c[0].ignore=0;
    c[0].other=123;step(0);c[0].other=~0u;
    c[0].body=42;step(0);c[0].body=id;
    c[81]=c[0];put(w+0x5908,vec(c,82));step(81);
    assert(pa[12*32+12]==92160);
    c[81].impulse=5000;motion.v.y=-2;step(81);
    assert(pa[12*32+12]==1000000 && travel==.025f);
    put(w+0x5908,vec(c,81));motion.v.y=-.6f;
    put(p+0xff0,w+0x2010);step(81); // planing
    put(p+0xff0,w+0x2020);step(0); // rock
    put(p+0xff0,w+0x2000);
    body.enabled=0;step(0);body.enabled=1;remote=true;step(0);remote=false;
    t.bearing=1;step(0);t.bearing=0;t.push=0;step(0);t.push=1;
    motion.v={0,0,0,0};step(0);
    motion.v={0,.6f,0,0};step(0);
    motion.v={.8f,-.08f,0,0};step(0);
    motion.v={0,-.11f,-1,0};step(0);
    motion.v={0,-.6f,0,0};
    motion.w={0,0,2,0};step(0);motion.w={};
    for(int i=9;i<81;i++)c[i].impulse=.001f;
    step(0); // a few grazing contacts cannot widen a loaded edge
    for(int i=9;i<81;i++)c[i].impulse=12.f;
    put(w+0x5908,vec(c,9));step(0); // loaded cutting edge
    for(int i=0;i<9;i++)c[i].p.z=c[i].p.x;
    step(0);
    for(int i=0;i<9;i++)c[i].p.z=c[0].p.z;
    put(w+0x5908,vec(c,81));
    auto shape=[&](bool crest,float slope,double shift){
        for(unsigned i=0;i<81;i++){
            auto col=i%9,row=i/9,cell=(12+row)*32+12+col;
            double x=.25*(int(col)-4);
            float grade=crest && x>=0?-slope:slope;
            float top=2.f+float(x)*grade;
            ground[cell][4]=top-ground[cell][0];
            c[i].p.x=x+.125+shift;
            c[i].p.y=top+grade*shift;
            c[i].ny=1.f/sqrtf(1+grade*grade);c[i].nx=-grade*c[i].ny;
        }
    };
    auto level=[&](){
        shape(false,0,0);
        for(auto& col:ground)col[4]=.5f;
        for(int i=0;i<81;i++)c[i].p.y=0;
    };
    shape(false,0,0);step(81); // raised, level top
    assert(pa[12*32+12]==46080);
    auto& excavator=b.report[Excavator];
    shape(true,1,0);step(81); // 45 degrees on both sides
    assert(excavator.slopePresses==81 && excavator.slopeIncreases==81);
    assert(fabs(pa[12*32+12]-23040)<.1);
    change=false;step(81);change=true;
    assert(excavator.slopePresses==162 && excavator.slopeIncreases==81);
    shape(false,1,.11);step(81); // 11 cm above center on the uphill side
    for(int i=0;i<81;i++)c[i].p.y+=.11;
    step(0); // above the inclined surface
    shape(false,1,-.11);
    for(int i=0;i<81;i++)c[i].p.y-=.08;
    step(81); // shallow penetration near the downhill edge
    shape(false,1,0);
    motion.v={.32f,-.32f,0,0};step(81); // into the slope
    motion.v={-.32f,-.32f,0,0};step(0); // downhill along the surface
    motion.v={0,-.6f,0,0};
    put(w+0x5908,vec(c,9));step(0);put(w+0x5908,vec(c,81));
    shape(false,1.3f,0);step(81);
    shape(false,1.4f,0);step(0);
    shape(true,1,0);
    for(unsigned i=0;i<36;i++){c[i].nx=1;c[i].ny=0;}
    auto partial=excavator.partial;
    step(0);assert(excavator.partial==partial+1);
    // Loaded bucket over both sides of a crest. Pressure alone is not
    // enough. Require deliberate lowering for an arrested face.
    shape(true,1,0);motion.v={};seat(true);
    step(0);control.lift=-.02f;step(0);
    control.lift=-.15f;step(81);
    assert(fabs(travel-.0015/sqrt(2.))<1.e-7 && excavator.squeezeTicks==1);
    assert(fabs(pa[12*32+12]-11520/sqrt(2.))<.1); // no impact multiplier
    for(unsigned j=1;j<maxSqueezeTicks;j++)step(81);
    for(unsigned j=0;j<720;j++)step(0);
    assert(excavator.squeezeTicks==maxSqueezeTicks);
    control.lift=0;step(0);control.lift=-.15f;step(81);
    motion.v={0,-.02f,0,0};step(81); // actual slow press
    assert(fabs(travel-.02/60/sqrt(2.))<1.e-7);
    motion.v={.02f,0,0,0};step(0); // slow scrape
    motion.v={.06f,0,0,0};step(0); // sliding during a hold
    motion.v={.75f,-.06f,0,0};step(0);
    motion.v={0,0,-.55f,0};step(0);
    motion.v={0,.03f,0,0};step(0);
    shape(false,1,0);
    motion.v={-.02f,-.02f,0,0};step(0); // downhill
    motion.v={-.008f,-.008f,0,0};step(0);
    motion.v={.07f,-.06f,0,0};step(81); // boom arc into the bank
    shape(false,0,0);
    motion.v={.07f,-.06f,0,0};step(0); // horizontal travel dominates
    motion.v={.04f,-.06f,0,0};step(81);
    // A drag command must veto both a stationary snag and a downward
    // jolt, even if the earlier sample looked like a free impact.
    for(float* axis:{&control.reach,&control.slew,&control.throttle,&control.steer,
                     &control.left,&control.right,&control.tilt}){
        motion.v={0,-.35f,0,0};put(w+0x5908,Vec{});step(0);
        *axis=-.4f;put(w+0x5908,vec(c,81));motion.v={};step(0);
        motion.v.y=-.35f;step(0);*axis=0;
    }
    assert(excavator.dragTicks>=7);
    control.lift=.12f;step(0);control.lift=0;step(0);control.lift=-.12f;
    assert(excavator.releasedTicks>=2);
    motion.v={};step(81);control.lift=0;step(0);
    inputs[1].lift=-.3f;step(0); // tool slot is not the carrier
    control.lift=-.12f;put(w+r.seat,1u);step(0);
    seat(false);step(0);seat(true);put(w+0x15308,Vec{});step(0);
    put(w+0x15308,Vec{uintptr_t(inputs),uintptr_t(inputs)+1,uintptr_t(inputs)+1});step(0);
    seat(true);control.lift=NAN;step(0);control.lift=-.12f;
    put(w+0x5908,vec(c,9));step(0); // cutting edge
    put(w+0x5908,vec(c,81));c[0].limit=20;step(0); // no yield
    for(auto& point:c)point.impulse=.2f;
    c[0].limit=.1f;step(0); // weak load
    for(auto& point:c)point.impulse=12;
    c[0].limit=10;seat(false);control={};motion.v={0,-.6f,0,0};
    puts("PASS. Slow pressure and bounded stall on crest, release, lifting, drag transitions, downhill slip, seat and input validation.");
    Body pair[]={body,{}};
    pair[1].id=frameId;pair[1].enabled=1;
    put(w+0x4a50,vec(pair,2));
    api.frames={w+0x2000,w+0x2100};
    put(m,api.frames.excavator);put(m+0x1130,frameId);
    seat(true);control.lift=-.4f;
    shape(false,0,0);
    motion.v={.18f,-.1f,0,0};step(0); // moving across a stationary frame
    frame.center={0,1,-5,0};frame.w.x=-.12f;
    step(81);assert(excavator.bracedTicks==1 && fabs(travel-.0015)<1.e-7);
    assert(excavator.bracedIncreases==81 && frameReads==2);
    assert(pa[12*32+12]==11520); // no boost from frame rotation
    motion.v={0,-.6f,0,0};step(81);assert(excavator.bracedTicks==1);
    assert(frameReads==2); // clean vertical stroke bypasses the frame
    motion.v={.65f,-1.f,0,0};change=false;step(81);change=true; // fast, mostly vertical arc
    assert(excavator.bracedTicks==2 && excavator.bracedIncreases==81 && pa[12*32+12]==11520);
    motion.v={.18f,0,0,0};step(0);
    motion.v={.18f,-.02f,0,0};step(0);
    motion.v={.18f,.02f,0,0};step(0);
    shape(false,1,0);motion.v={-.1f,-.1f,0,0};step(0);
    shape(false,0,0);motion.v={.18f,-.1f,0,0};
    auto queries=frameReads;
    control.reach=.12f;step(0);control.reach=0;
    control.lift=0;step(0);control.lift=-.4f;
    put(m+l.speed,.5f);step(0);put(m+l.speed,0.f);
    put(m+l.tread,.2f);step(0);put(m+l.tread,0.f);
    put(m,api.frames.loader);step(0);put(m,api.frames.excavator);
    put(m+0x1130,id);step(0);put(m+0x1130,frameId);
    pair[1].enabled=0;step(0);pair[1].enabled=1;
    frameRemote=true;step(0);frameRemote=false;
    assert(frameReads==queries);
    frame.v.y=NAN;step(0);frame.v.y=0;
    frame.center.z=-60;step(0);frame.center.z=-5;
    put(w+0x5908,vec(c,9));step(0);put(w+0x5908,vec(c,81));
    c[0].limit=20;step(0);c[0].limit=10;
    for(unsigned j=0;j<maxSqueezeTicks;j++)step(81);
    step(0);step(0);control={};seat(false);motion.v={0,-.6f,0,0};
    puts("PASS. Frame rise, fast arcs, unchanged impacts, limit, drag, downhill, moving tread, foreign frame and unavailable motion.");
    level();
    // Model fitted attachments whose specification differs from both
    // standalone caches. Use the machine IDs and field labels shown in F8.
    auto key=[&](uintptr_t addr,const char* name){
        put(addr,uintptr_t(name));put(addr+8,strlen(name));
    };
    uint8_t fields[]={255,255,0,1,2,255};
    constexpr uint32_t fieldBody=0x00800002;
    put(w+0x4a70,vec(fields,6));
    key(p+8,"excavator_own_bucket");key(p+0x598,"excavator_bucket");
    put(p+0xff0,w+0x2300);
    step(81);assert(b.scan.fitted[Excavator]==1);
    key(p+8,"excavator_own_bucket_12");step(81);
    key(p+8,"excavator_own_bucket_12a");step(0);assert(b.scan.wrongSpec[Excavator]==1);
    key(p+8,"excavator_own_bucket");key(p+0x598,"rock_bucket");step(0);
    key(p+0x598,"excavator_bucket");put(p+0xff0,w+0x2020);step(0);
    put(p+0xff0,w+0x2300);put(p+0xfe0,uint8_t(4));step(0);
    assert(b.scan.wrongType[Excavator]==1);
    put(p+0xfe0,bucketClass);
    // F8 tick 92478. Positive bucket impulses and rounded surface
    // normals, translated by whole cells. Model a vertical stroke and
    // use the contact elevations for the missing per-tick grid heights.
    Contact recorded[6]{};
    double originZ=77;
    auto hit=[&](unsigned i,double x,double y,double z,float nx,float ny,float nz,float impulse){
        auto& a=recorded[i];
        a.body=id;a.other=fieldBody;a.p={x-72,y-30,z-originZ,0};
        a.nx=nx;a.ny=ny;a.nz=nz;a.impulse=impulse;
        auto cell=int(floor(a.p.z*4)+16)*32+int(floor(a.p.x*4)+16);
        ground[cell][4]=float(a.p.y)+.5f;
    };
    hit(0,72.02,30.70,76.65,-.36f,.69f,.62f,7);
    hit(1,72.71,30.67,77.75,-.68f,.71f,.21f,2);
    hit(2,72.04,30.75,76.62,-.11f,.20f,.97f,2);
    hit(3,71.88,30.59,77.62,-.16f,.98f,.07f,7);
    recorded[4]=recorded[5]=recorded[0];
    recorded[4].other=~0u;recorded[5].other=fieldBody+1;
    recorded[4].impulse=recorded[5].impulse=0;
    put(w+0x5908,vec(recorded,6));
    auto slope=excavator.slopePresses;
    step(3);assert(excavator.slopePresses==slope+2 && excavator.fieldTicks==1);
    for(uint8_t type:{1,2,3,5,6,255}){fields[2]=type;step(0);}
    fields[2]=0;
    put(w+0x4a70,Vec{});step(0);
    put(w+0x4a70,vec(fields,2));step(0);
    put(w+0x4a70,vec(fields,6));
    recorded[4].impulse=8;recorded[4].limit=16;step(0); // native support
    recorded[4].impulse=0;
    motion.v={.7f,-.06f,0,0};step(0);
    // F8 138953 in a zero-press window. Use the real command and rounded
    // history points, with modeled velocities and local surface heights.
    originZ=70;
    hit(0,72.08,31.04,69.09,-.27f,.96f,-.10f,277);
    hit(1,72.38,31.20,69.51,-.17f,.97f,-.19f,21);
    hit(2,71.58,30.96,69.63,-.33f,.94f,-.11f,7);
    hit(3,71.36,31.00,70.25,.05f,.92f,-.39f,26);
    hit(4,71.20,30.92,70.07,-.04f,.95f,-.32f,21);
    hit(5,71.10,30.86,69.89,.09f,.61f,-.79f,6);
    seat(true);control.lift=-.186f;control.tilt=-.007f;
    motion.v={0,-.02f,0,0};step(6);
    motion.v={};step(6);
    motion.v={.5f,-.02f,0,0};step(0);
    control={};motion.v={};step(0);seat(false);
    puts("PASS. F8 138953 command and six recorded contacts, slow descent and stall, no drag or neutral pressure.");
    // F8 153729. Shift both the frame and points to this grid. Inputs,
    // chassis motion, normals and impulses are recorded. Simulate the
    // missing bucket velocity and per-tick soil elevations.
    originZ=78;
    hit(0,74.12,30.25,78.54,.09f,.99f,.11f,284);
    hit(1,74.74,30.35,77.49,-.12f,.96f,.24f,40);
    hit(2,74.45,30.21,78.62,-.08f,.99f,.11f,346);
    hit(3,74.51,30.25,78.37,-.19f,.98f,.04f,28);
    put(w+0x5908,vec(recorded,4));
    frame={{3.598,1.848,-5.252,0},{.029f,.146f,-.066f,0},{-.202f,.018f,-.048f,0}};
    seat(true);control.lift=-.426f;control.tilt=-.008f;
    auto braced=excavator.bracedTicks;
    motion.v={0,-.10f,.15f,0};step(4);assert(excavator.bracedTicks==braced+1);
    control.reach=-.3f;step(0);control.reach=0;motion.v.y=0;step(0);
    seat(false);control={};
    puts("PASS. F8 153729 frame and four contacts, modeled oblique descent, no reach or horizontal pressure.");
    motion.v={0,-.6f,0,0};
    key(p+8,"");key(p+0x598,"");put(p+0xff0,w+0x2000);
    put(w+0x5908,vec(c,81));level();
    puts("PASS. F8 tick 92478 with simulated downward stroke, three supporting cells, no side drag.");
    puts("PASS. Raised top, 45-degree crest, uneven contacts, bank press, downhill slip, edge, angle and load cutoffs.");
    for(int i=0;i<81;i++){c[i].nx=1;c[i].ny=0;}
    step(0);
    for(int i=0;i<81;i++){c[i].nx=0;c[i].ny=1;c[i].p.y=-.45;}
    step(0);
    for(int i=0;i<81;i++)c[i].p.y=0;
    c[1].p.x=NAN;c[2].p.y=INFINITY;c[3].p.z=-20;c[4].impulse=NAN;
    step(77);
    for(int i=1;i<=4;i++){c[i]=c[0];c[i].p.x+=i*.25;}
    put(w+0x5908,Vec{});step(0);
    motion.v.y=0;put(w+0x5908,vec(c,81));step(81);
    for(int i=0;i<720;i++)step(0); // no extra packing from a stationary load
    put(w+0x5908,Vec{});motion.v.y=-.4f;step(0);
    ++tick;motion.v.y=0;put(w+0x5908,vec(c,81));step(0); // stale approach
    motion.v.y=-.4f;
    exc={};loaders=vec(machines+1,1);put(p+0xfe0,uint8_t(0));
    put(w+0x11688,w+0x2100);put(w+0x116c8,w+0x2110);
    put(p+0x1038,w+0x2100);put(p+0x104c,id+1);step(0);assert(b.scan.mismatch==1);
    put(p+0x104c,id);
    put(w+0x5a80,vec(machines+1,1));step(81);
    put(p+0x1038,w+0x2110);step(81);
    put(p+0xfe8,uintptr_t(0));step(0);put(p+0xfe8,m);
    auto node=w+0x2140;
    const char plan[]="loader_planing_bucket",rock[]="loader_rock_bucket";
    put(w+0x116a8,node);put(node+0x20,uintptr_t(rock));put(node+0x28,sizeof(rock)-1);
    put(node+0x40,w+0x2200);put(p+0x1038,w+0x2200);step(0);
    put(node+0x10,node+0x60);node+=0x60;
    put(node+0x20,uintptr_t(plan));put(node+0x28,sizeof(plan)-1);
    put(node+0x40,w+0x2210);put(p+0x1038,w+0x2210);step(81);
    assert(b.report[Loader].increased==243);
    change=false;step(81);assert(b.report[Loader].increased==243 && b.report[Loader].submitted==324);
    shape(true,1,0);change=true;step(81);assert(b.report[Loader].slopeIncreases==81);
    put(m,api.frames.loader);put(m+0x11c0,frameId);
    seat(true);control.lift=-.2f;motion.v={};step(81);
    level();motion.v={0,-.10f,.15f,0};step(81);assert(b.report[Loader].bracedTicks==1);
    motion.v={};
    control.throttle=-.5f;motion.v.y=-.10f;step(0);
    control={};seat(false);motion.v.y=-.40f;
    level();
    put(p+0x1038,w+0x2220);step(0); // unknown
    key(p+8,"large_loader_bucket");key(p+0x598,"bucket");
    step(81);assert(b.scan.fitted[Loader]==1);
    put(p+0x1034,uint8_t(1));step(0);assert(b.scan.wrongType[Loader]==1);
    put(p+0x1034,uint8_t(0));key(p+8,"medium_loader_bucket_2");step(81);
    key(p+8,"loader_rock_bucket");step(0);
    key(p+8,"large_loader_bucket");put(p+0x1038,w+0x2200);step(0); // rock spec wins
    put(p+0x1038,w+0x2220);key(p+0x598,"loader_rock_bucket");step(0);
    key(p+0x598,"bucket");key(p+8,"large_loader_bucket_custom");step(0);
    key(p+8,"large_loader_bucket");put(p+0x104c,id+1);step(0);put(p+0x104c,id);
    puts("PASS. Fitted excavator and loader, instance IDs, rock exclusions, field 0, other bodies, missing table and mixed native support.");
    put(w+0x5a80,Vec{});step(0);
    assert(!b.last.world);
    // Replay a host, guest, duplicate pose, role change, stale update,
    // handover and reconnect without a real network or any game writes.
    put(w+0x5a80,vec(machines+1,1));
    static int driver;
    api.simulator=[](uintptr_t world,uintptr_t){assert(world==expected);return driver;};
    api.guestCoverage=true;
    static unsigned poseReads;
    api.center=[](void* a,uintptr_t x,uint32_t i){
        assert(x==physics && (i==id || i==frameId));
        if(i==frameId)++frameReads;else ++poseReads;
        memcpy(a,i==id?&motion.center:&frame.center,32);return a;
    };
    auto net=[&](unsigned n,int player=0){
        put(w+l.tick,++tick);calls=0;
        b.tick(w,l,r,api,1,player);
        assert(calls==n);
    };
    change=true;driver=0;poseReads=0;motion.v.y=-.6f;
    for(int i=0;i<81;i++)c[i].other=fieldBody;
    for(int i=1;i<=8;i++)net(0,i);
    assert(poseReads==0 && !b.last.world);
    net(0);net(81);assert(b.scan.fitted[Loader]==1 && b.report[Loader].fieldTicks==1);
    seat(true);control.lift=-.25f;motion.v={};net(81);
    queries=frameReads;
    remote=true;driver=1;net(0);net(0);
    assert(b.history[0].intent==Intent::Unknown && !b.history[0].squeeze && frameReads==queries);
    control={};seat(false);
    motion.v.y=-.6f;
    motion.center.y-=.01;net(81); // verified solver contacts take precedence
    assert(b.report[Loader].guestMeasured==1 && !b.report[Loader].guestEstimated && b.report[Loader].fieldTicks==3);
    shape(true,1,0);motion.center.y-=.01;net(81);
    assert(b.report[Loader].guestMeasured==2 && b.report[Loader].slopeIncreases==243);
    motion.center.y-=.02/60.;net(81); // slow measured guest press
    motion.center.y-=.02/60.;motion.center.x+=.2/60.;net(0);
    level();
    net(0); // repeated pose
    uint32_t cells[]={495,496,527,528,495},ids[]={id,id,id,id,id};
    uint8_t mask[1024]{};float low[1024]{},high[1024]{};
    for(auto k:cells){mask[k]=1;low[k]=-.02f;high[k]=-.02f;}
    put(w+0x255f8,vec(cells,5));put(w+0x25610,vec(ids,5));
    put(w+0x256c8,vec(mask,1024));put(w+0x256f8,vec(low,1024));put(w+0x256e0,vec(high,1024));
    put(w+0x5908,Vec{});
    motion.center.y-=.02;net(4);assert(b.report[Loader].guestEstimated==1);
    for(auto k:cells){
        float top=k%32==15?.5f:.75f;
        ground[k][4]=top+.5f;low[k]=high[k]=top-.02f;
    }
    motion.center.y-=.01;net(4); // no host impulses, covered sloped fill
    assert(b.report[Loader].guestEstimated==2);
    for(auto k:cells){ground[k][4]=.5f;low[k]=high[k]=-.02f;}
    net(0);assert(!b.cover.tried);
    c[0].other=123;put(w+0x5908,vec(c,1));motion.center.y-=.02;net(0);
    assert(!b.cover.tried);c[0].other=~0u;put(w+0x5908,Vec{});
    motion.center.x+=.04;motion.center.y-=.003;net(0); // side push
    motion.center.y+=.01;net(0); // lift
    ids[4]=id+1;motion.center.y-=.01;net(0);ids[4]=id; // overlapping tools
    mask[495]=0;motion.center.y-=.01;net(0);mask[495]=1;
    low[495]=.05f;motion.center.y-=.01;net(0);low[495]=-.02f;
    driver=2;motion.center.y-=.01;net(0);
    motion.center.y-=.01;net(4); // new driver must first supply a fresh pose
    driver=-1;net(0);driver=2;net(0);
    for(int i=0;i<8;i++)net(0);
    motion.center.y-=.01;net(0); // stale
    motion.center.y-=1.;net(0); // discontinuity
    motion.center.y+=1.;net(0);
    for(int i=1;i<=8;i++){
        driver=i;net(0);motion.center.y-=.01;net(4);
        b.tick(w,l,r,api,1,0);assert(calls==4); // same tick re-entry
    }
    net(0,2);assert(!b.last.world);net(0); // guest then re-host
    put(w+r.local,3);net(0);put(w+r.local,0);net(0);
    api.guestCoverage=false;motion.center.y-=.01;net(0);
    put(w+0x15caa,uint8_t(1));net(0);put(w+0x15caa,uint8_t(0));
    puts("PASS. Host and guest authority, 8 driver slots, measured and estimated loads, duplicate poses, overlap, handover and re-host.");
    logTest(b);
    puts("PASS. Bucket presses, impact, 720 stationary ticks, sliding, rotation, edge, rocks, ownership, load and density readback.");
}
inline void probe(dt::discovery::Image& im,std::vector<uint8_t>& data){
    auto l=locate(im);auto r=locateRest(im,l);
    assert(locatePack(im,l,r).ready() && locatePack(im,l,r).guestCoverage);
    auto frames=locatePack(im,l,r).frames;
    assert(frames.excavator==im.base+0x1e46fb0 && frames.loader==im.base+0x1e45350);
    for(auto pos:{0x111884e,0x111c0ca,0x111c15d,0x111c179,0x1e470a0,0x2a266f,0x1e45440,0x1acb4e7}){
        data.at(pos)^=1;
        auto sites=locatePack(im,l,r);
        assert(sites.ready() && sites.guestCoverage && (!sites.frames.excavator || !sites.frames.loader));
        data.at(pos)^=1;
    }
    data.at(0x10ea5e4)^=1;
    assert(locatePack(im,l,r).ready() && !locatePack(im,l,r).guestCoverage);
    data.at(0x10ea5e4)^=1;
    for(auto pos:{0x1d0b759,0x10ed145,0x10eb1e2,0x10ed11c,0x10ed140,0x10ed557,0x10ef800,0x134d83,
                  0xf1306b,0x2a0365,0x2a0384,0x2a0fe4,0xf3e060,0x13502b,0x10ea830,0x10a77ed,
                  0x134db6,0x12d0ab,0x111867a,0x11186bb,0x110f2e3,0xf3e10c,0xf1af10,
                  0xf130f7,0xf14420,0x11cbee6,0x11cbef3,0x11cbf16,0x10eb156,
                  0x111863d,0x111a558,0x111baa8,0x111bac4,0x111bbd7,0x111bbcb,
                  0x111bb9f,0x111bb93,0x111bb57,0x111bb4b}){
        data.at(pos)^=1;
        assert(!locatePack(im,l,r).ready());
        data[pos]^=1;
    }
    // Use the actual class byte from the executable's excavator bucket constructor.
    assert(im.u8(0x2a0384)==3 && im.u8(0x2c1c60)==4);
    run(l,r,im.u8(0x2a0384));
    puts("PASS. Bucket sites verified on 25c710534b58. Modified tool, spec, motion and pressure signatures rejected.");
}
}
