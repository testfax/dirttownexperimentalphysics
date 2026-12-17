// Standalone CPU benchmark. No DLL, game, disk or network calls. The
// pressure stub counts cell edits instead of running the game's soil solver.
#include "pack_log.hpp"
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <cassert>
using namespace dt::soil;
using namespace dt::soil::tamp;
namespace {
template<class T> void put(uintptr_t a,T x){memcpy((void*)a,&x,sizeof x);}
template<class T> Vec vec(T* a,size_t n){return {uintptr_t(a),uintptr_t(a+n),uintptr_t(a+n)};}
constexpr uint32_t base=8388628,area=128*128;
static uint64_t world[0x30000/8],machines[16][0x2000/8];
static float limits[area],surface[8],y,speed;
static unsigned calls,reads,frameReads;
static bool rocking;
static Buckets b;
static void silent(const char*,...){}
static void run(unsigned n,bool guest,bool active,bool measured,bool braced=false){
    rocking=braced;
    auto w=uintptr_t(world);
    Layout l{};RestLayout r{};
    l.width=300;l.height=304;l.scale=308;l.originX=312;l.originZ=316;
    l.speed=0x6ac;l.tread=0x6b0;
    l.tick=340;l.tools=400;l.dirty=460;l.machines=520;l.ground=600;
    r.excavators=0x11810;r.physics=0x4a20;r.bucket=0x1a20;r.body=0x1000;r.local=0x155b4;
    put(w+l.width,128u);put(w+l.height,128u);put(w+l.scale,.25f);put(w+l.tools,vec(limits,area));
    uint8_t fields[]={255,0,1,2};
    put(w+0x4a70,vec(fields,4));
    static const char name[]="excavator_own_bucket",part[]="excavator_bucket";
    uintptr_t roster[16]{},owners[8]{};
    Tool tools[8]{};Body bodies[9]{};
    Contact points[8*81]{};
    uint32_t ids[8*81]{},cover[8*81]{};
    static uint8_t mask[area]{};
    for(unsigned i=0;i<n;i++){
        auto m=roster[i]=uintptr_t(machines[i]);
        auto p=owners[i]=roster[n+i]=uintptr_t(machines[n+i]);
        put(m+r.bucket,p);put(m+0x20,int(i));put(p+0xfe0,uint8_t(3));
        put(p+0xff0,w+0x2000);put(p+r.body,base+i);
        put(p+8,uintptr_t(name));put(p+16,sizeof(name)-1);
        put(p+0x598,uintptr_t(part));put(p+0x5a0,sizeof(part)-1);
        bodies[i].id=tools[i].body=base+i;
        bodies[i].enabled=tools[i].push=1;
        for(unsigned j=0;j<81;j++){
            auto k=81*i+j;
            auto& c=points[k];c.body=ids[k]=base+i;c.other=0x00800001;c.ny=1;c.limit=10;c.impulse=12;
            unsigned x=i*14+3+j%9,z=12+j/9;
            c.p={(x+.5)*.25,0,(z+.5)*.25,0};
            cover[k]=z*128+x;mask[cover[k]]=1;
        }
    }
    auto exc=vec(roster,n);
    bodies[n].id=base+8;bodies[n].enabled=1;
    put(roster[0],w+0x2000);put(roster[0]+0x1130,base+8);
    r.seat=0x154ec;
    Controls controls[16]{};
    controls[0].lift=active?-.2f:0.f;
    put(w+0x15308,vec(controls,2*n));put(w+r.seat,0u);put(w+r.seat+4,2u);
    put(w+l.machines,vec(roster,2*n));put(w+r.excavators,uintptr_t(&exc));
    put(w+0x4a50,vec(bodies,n+1));put(w+0x5a68,vec(tools,n));put(w+0x5a80,vec(owners,n));
    put(w+0x5908,vec(points,measured?n*81:81));
    put(w+0x255f8,vec(cover,n*81));put(w+0x25610,vec(ids,n*81));put(w+0x256c8,vec(mask,area));
    put(w+0x256f8,vec(limits,area));put(w+0x256e0,vec(limits,area));
    Api api{
        [](uintptr_t,uint32_t)->const float*{return surface;},
        [](uintptr_t,uint32_t,float,float,float,float,float){++calls;},
        [](void* a,uintptr_t,uint32_t i){
            Velocity v{0,speed,0,0};
            if(rocking && i==base)v={.15f,-.1f,0,0};
            if(i==base+8)v={0,.14f,0,0};
            put(uintptr_t(a),v);return a;
        },
        [](void* a,uintptr_t,uint32_t){put(uintptr_t(a),Velocity{});return a;},
        [](void* a,uintptr_t,uint32_t i){
            if(i==base+8){++frameReads;i=base;}
            ++reads;put(uintptr_t(a),Point{(i-base)*3.5+1.875,y,4.125,0});return a;
        },
        [](uintptr_t,uint32_t i){return i!=base && i!=base+8;},
        [](uintptr_t,uintptr_t m){return fetch<int>(m+0x20);},true};
    api.frames.excavator=w+0x2000;
    b.reset();memset(b.report,0,sizeof b.report);
    LogState state{};
    constexpr unsigned samples=10000;
    static double times[samples];
    using Clock=std::chrono::steady_clock;
    calls=reads=frameReads=0;
    for(unsigned tick=1;tick<=samples;tick++){
        // At 100 ms RTT a 30 Hz state stream arrives three ticks after
        // sending, still spaced two ticks apart when jitter is absent.
        unsigned stamp=tick>3?(tick-3)/2:0;
        y=active?1.2f-.02f*(stamp%20):1.f;
        speed=active?-.6f:0.f;
        if(rocking)controls[0].lift=tick%25?-.4f:0.f;
        put(w+l.tick,tick);
        auto start=Clock::now();
        b.tick(w,l,r,api,1,guest?1:0);
        if(!guest)state.update(b,silent);
        times[tick-1]=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
    }
    std::sort(times,times+samples);
    if(rocking && !guest)assert(frameReads>9500 && frameReads<=samples);
    else assert(!frameReads);
    if(guest)assert(!calls && !reads);
    else if(!active)assert(!calls);
    else if(n==4)assert(calls>1800000 && calls<2100000);
    printf("%u players %s %s %s, median %.3f us, p99 %.3f us, %u pressure calls in %u ticks\n",
            n,guest?"guest":"host",active?"active":"idle",rocking?"braced":measured?"solver":"replicated",
            times[samples/2],times[samples*99/100],calls,samples);
}
}
int main(){
    run(4,true,true,false);
    run(4,false,false,false);
    run(4,false,true,true);
    run(4,false,true,true,true);
    run(4,false,true,false);
    run(8,false,true,false);
}
