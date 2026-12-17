#pragma once
#include "bucket_rest.hpp"

namespace dt::soil::tamp {
// The tool and contact arrays are separate from the wheel pressure grid.
// Use the game's own pressure path on the one verified public build.
// The bucket constructor writes class 3. The tiltrotator is class 4 and
// also holds a digging bucket specification, so the spec alone is insufficient.
constexpr uint8_t excavatorBucketClass=3;
struct FrameSites {uintptr_t excavator,loader;};
struct Sites {
    uint32_t pressure,linear,angular,center,remote;
    bool guestCoverage=false;
    FrameSites frames{};
    bool ready() const {return pressure && linear && angular && center && remote;}
};
inline Sites locatePack(const discovery::Image& im,const Layout& l,const RestLayout& r){
    if(!l.ready() || !r.ready() || r.physics!=0x4a20 || r.excavators!=0x11810 ||
       r.bucket!=0x1a20 || l.ground!=0x3990 || l.getCell!=0x89f8b0 ||
       !im.stringAt(im.rodata,0x1d0b759,"25c710534b58") ||
       l.mergeSite!=0x11693a3 || im.target(l.mergeSite-23)!=0x10e8ef0 ||
       !im.at(im.text,0x10e94ca,"488bb3685a00004839f5") ||
       !im.at(im.text,0x10ed23d,"488b83805a00004c8b2cc8") ||
       !im.at(im.text,0x110deb0,"498b87504a0000498b97584a0000") ||
       !im.at(im.text,0x10ed145,"488b8308590000488b9310590000") ||
       !im.at(im.text,0x114bd49,"c4e27d196820c4627d194028") ||
       !im.at(im.text,0x10ef800,"807868000f85d4d9ffffc5f82f4058") ||
       !im.at(im.text,0x10eb1a0,"8b0ec744243000000000c5e057db") ||
       !im.at(im.text,0x10a6f6e,"c5fa109c24d8010000488d9390390000") ||
       !im.at(im.text,0x10a77ed,"899424a8000000761d0fb7ca") ||
       im.target(0xf3e060)!=0x2a02d0 || r.body!=0x1000 ||
       !im.at(im.text,0x2a0365,"c5fa7f83f00f0000") ||
       !im.at(im.text,0x2a037e,"c683e00f0000") || im.u8(0x2a0384)!=excavatorBucketClass ||
       !im.at(im.text,0x2a0fe4,"898300100000") ||
       !im.at(im.text,0xf1a3e5,"488bbe40160100") ||
       !im.at(im.text,0x13502b,"89834c100000") ||
       !im.at(im.text,0x134d83,"c5fa7f8338100000") ||
       !im.at(im.text,0x134db6,"4488a334100000") ||
       !im.at(im.text,0x12d0ab,"c60200b801000000c3") ||
       !im.at(im.text,0x111867a,"488b7e104885ff74414c8b6608") ||
       !im.at(im.text,0x11186bb,"41803c2c5f480f44fd") ||
       // Match the machine, input vector and per-axis reads in the F8 report.
       l.machines!=0x15110 || r.seat!=0x154ec ||
       !im.at(im.text,0x111863d,"498d8710510100") ||
       !im.at(im.text,0x111a558,"4d8baf08530100498b8710530100") ||
       !im.at(im.text,0x111baa8,"4869c3e4000000488d158294c2004901c5c4c14a5a4504") ||
       !im.at(im.text,0x111bac4,"c4c14a5a4500") ||
       !im.at(im.text,0x111bbd7,"c4c14a5a4508c5f913442420") ||
       !im.at(im.text,0x111bbcb,"c4c14a5a450c") ||
       !im.at(im.text,0x111bb9f,"c4c14a5a4518") ||
       !im.at(im.text,0x111bb93,"c4c14a5a451c") ||
       !im.at(im.text,0x111bb57,"c4c14a5a4530") ||
       !im.at(im.text,0x111bb4b,"c4c14a5a4534") ||
       !im.at(im.text,0x110f2e3,"4d8b4c2408") ||
       !im.at(im.text,0xf3e10c,"c6839005000001488d8b98050000") ||
       !im.at(im.text,0xf1af10,"c68390050000014489f94c8dbb98050000") ||
       !im.at(im.text,0xf130f7,"488b8660180100") ||
       !im.at(im.text,0xf14420,"488b8650520100") ||
       !im.at(im.text,0x11cbee6,"488b92704a0000") ||
       !im.at(im.text,0x11cbef3,"488b87784a00004181e4ffff7f00") ||
       !im.at(im.text,0x11cbf16,"420fbe142283fa03") ||
       !im.at(im.text,0x10eb156,"837804ff75e4c5ea585050") ||
       !im.at(im.text,0x111922d,"4c8b45004939b0e80f0000") ||
       !im.at(im.text,0xf1306b,"488b8650180100") ||
       !im.at(im.text,0xf085b3,"4c8ba3a8160100488d8ba0160100") ||
       !im.at(im.text,0xf084c0,"488b8388160100") ||
       !im.at(im.text,0xf08507,"488b83c8160100"))return {};
    Sites s{im.target(0x10eb1e2),im.target(0x10ed11c),im.target(0x10ed140),
            im.target(0x10ed557),im.target(0x10e9751)};
    if(s.pressure!=0x10a6ea0 || s.linear!=0x441430 || s.angular!=0x441490 ||
       s.center!=0x441460 || s.remote!=0xcba450 || im.target(0x10ea830)!=s.remote)return {};
    // The host builds the same cell/body pairs used in F8 ceilings.csv.
    // If only these optional sites change, local presses remain available.
    s.guestCoverage=im.at(im.text,0x10e8f7a,"488b81f8550200483b8100560200") &&
        im.at(im.text,0x10e8f91,"488b8310560200483b8318560200") &&
        im.at(im.text,0x1108d8d,"498b97f8550200") && im.at(im.text,0x1108e76,"498b8710560200") &&
        im.at(im.text,0x10ea37d,"488b83c85602004801e88038") &&
        im.at(im.text,0x10ea3a4,"488b83f8560200c5fa1104a8") &&
        im.at(im.text,0x10ea5c7,"4c03b3f8560200") && im.at(im.text,0x10ea5e4,"c5f25dc2c4c17a1106");
    // F8 takes the first ID from the machine's body list as the frame.
    // Verify the two implementations independently. Never call the list
    // builder (it allocates), or use a frame field on an unknown class.
    if(im.at(im.text,0x111884e,"488b06488d9424600900004889f1ff90f0000000") &&
       im.at(im.text,0x111c0ca,"498daf204a0000448b004889ea498d8e20010000") &&
       im.at(im.text,0x111c15d,"488b842460090000488d159c82c200") &&
       im.at(im.text,0x111c179,"448b00")){
        if(im.ptr(0x1e46fb0+0xf0)==0x2a2660 &&
           im.at(im.text,0x2a266f,"8b8130110000894424408b8134110000"))
            s.frames.excavator=im.base+0x1e46fb0;
        if(im.ptr(0x1e45350+0xf0)==0x1acb4e0 &&
           im.at(im.text,0x1acb4e7,"8b81c0110000894424408b81c4110000"))
            s.frames.loader=im.base+0x1e45350;
    }
    return s;
}
using Pressure=void(*)(uintptr_t,uint32_t,float,float,float,float,float);
using Query=void*(*)(void*,uintptr_t,uint32_t);
using Remote=bool(*)(uintptr_t,uint32_t);
struct Api {
    Surface get;
    Pressure press;
    Query linear,angular,center;
    Remote remote;
    int (*simulator)(uintptr_t,uintptr_t)=nullptr;
    bool guestCoverage=false;
    FrameSites frames{};
};
struct Tool {uint32_t body,unused;uint8_t bearing,push,tail[10];};
struct Body {uint32_t id;uint8_t unused[69],enabled,tail[30];};
struct Contact {
    uint32_t body,other;
    uint8_t unused[24];
    Point p;
    float nx,ny,nz,pad,impulse,penetration,limit,rate;
    uint8_t reserved[8],ignore,tail[23];
};
static_assert(sizeof(Tool)==20 && sizeof(Body)==104 && offsetof(Body,enabled)==0x49);
static_assert(sizeof(Contact)==128 && offsetof(Contact,p)==0x20 && offsetof(Contact,ny)==0x44 &&
              offsetof(Contact,impulse)==0x50 && offsetof(Contact,ignore)==0x68);
struct Velocity {float x,y,z,pad;};
// F8 machine input, indexed by the seated carrier (never its attachment).
// A guest's controls need not be present on the host. Only use local input
// for the locally operated machine. Other buckets need measured motion.
struct Controls {
    float throttle,steer,lift,tilt,brake,handbrake,slew,reach;
    float unused[4],left,right;
    uint8_t tail[0xe4-0x38];
};
static_assert(sizeof(Controls)==0xe4 && offsetof(Controls,lift)==8 && offsetof(Controls,slew)==0x18 &&
              offsetof(Controls,reach)==0x1c && offsetof(Controls,left)==0x30);
enum class Intent : uint8_t {Unknown,Neutral,Lower,Raise,Drag};
inline Intent command(const Site& s,const RestLayout& r,uintptr_t carrier){
    if(!r.seat || fetch<uint32_t>(s.world+r.seat+4)!=2)return Intent::Unknown;
    auto slot=fetch<uint32_t>(s.world+r.seat);
    View<Controls> controls{};
    if(slot>=s.machines.size || s.machines.get(slot)!=carrier ||
       !controls.open(s.world+0x15308,maxSlots) || slot>=controls.size)return Intent::Unknown;
    auto a=controls.at(slot);
    auto lift=fetch<float>(a+offsetof(Controls,lift));
    auto tilt=fetch<float>(a+offsetof(Controls,tilt));
    if(!(fabsf(lift)<=1.01f && fabsf(tilt)<=1.01f))return Intent::Unknown;
    // Allow small corrections to bucket angle. Reaching, swinging or
    // travelling vetoes even a downward jolt against an uneven surface.
    if(!(fabsf(fetch<float>(a+offsetof(Controls,throttle)))<=.04f &&
         fabsf(fetch<float>(a+offsetof(Controls,steer)))<=.04f &&
         fabsf(fetch<float>(a+offsetof(Controls,slew)))<=.04f &&
         fabsf(fetch<float>(a+offsetof(Controls,reach)))<=.04f &&
         fabsf(fetch<float>(a+offsetof(Controls,left)))<=.04f &&
         fabsf(fetch<float>(a+offsetof(Controls,right)))<=.04f &&
         fabsf(tilt)<=.05f+.5f*fabsf(lift)))return Intent::Drag;
    if(lift<-.035f)return Intent::Lower;
    return lift>.035f?Intent::Raise:Intent::Neutral;
}
constexpr float slowDown=.012f, minClosing=.006f;
struct Motion {
    Point center;
    Velocity v,w;
    bool read(const Api& api,uintptr_t physics,uint32_t body){
        alignas(32) Point p{};
        alignas(16) Velocity a{},b{};
        if(api.center(&p,physics,body)!=&p || api.linear(&a,physics,body)!=&a ||
           api.angular(&b,physics,body)!=&b)return false;
        center=p;v=a;w=b;
        return fabs(p.x)<1.e6 && fabs(p.y)<1.e5 && fabs(p.z)<1.e6 &&
               v.x*v.x+v.y*v.y+v.z*v.z<400. && w.x*w.x+w.y*w.y+w.z*w.z<100.;
    }
    bool moving(bool slow=false) const {
        // Upper bound on downward point speed at a horizontal radius of 10 m.
        float threshold=slow?slowDown:.045f;
        return -v.y>threshold*.5f || w.x*w.x+w.z*w.z>threshold*threshold/400.f;
    }
    Velocity at(Point p) const {
        float x=float(p.x-center.x),y=float(p.y-center.y),z=float(p.z-center.z);
        return {v.x+w.y*z-w.z*y,v.y+w.z*x-w.x*z,v.z+w.x*y-w.y*x,0};
    }
};
// A vertical press has a tangential component on a sloping surface.
// Test the bucket travel and the closing speed independently. A stroke
// aimed into a bank may also follow the local normal instead of world Y.
constexpr float minUp=.60f;
inline float down(Velocity v,const Contact& c,bool slow=false){
    float normal=-(v.x*c.nx+v.y*c.ny+v.z*c.nz);
    float lateral=v.x*v.x+v.z*v.z;
    if(!(v.y<-(slow?slowDown:.045f) && normal>(slow?minClosing:.045f) && lateral<.2025f))return 0;
    float vertical=v.y*v.y;
    if(lateral<.36f*vertical && normal>=-.65f*v.y*c.ny)return normal;
    float slip=lateral+vertical-normal*normal;
    if(c.ny<.95f && lateral<=2.f*vertical && slip<.12f*normal*normal)return normal;
    return 0;
}
// The ground solver can arrest a loaded face while the operator keeps
// lowering. Allow only a short squeeze, never a continuing source of travel.
constexpr uint8_t maxSqueezeTicks=24;
inline bool resisted(Velocity v,const Contact& c){
    float closing=-(v.x*c.nx+v.y*c.ny+v.z*c.nz);
    float lateral=v.x*v.x+v.z*v.z;
    // Tiny solver vibration, or the small horizontal arc of a lowering
    // boom. A face tracking downhill has little or no inward velocity.
    if(lateral<slowDown*slowDown && fabsf(v.y)<=slowDown)
        return v.y<=.008f && closing>=-.008f &&
               (v.y>=-.005f || closing>=-.45f*v.y*c.ny);
    return v.y<-slowDown && lateral<.12f*.12f && lateral<.81f*v.y*v.y &&
           closing>=-.60f*v.y*c.ny;
}
// When the tracks rock, the frame's upward velocity at the bucket can
// be much larger than at its center. Use relative motion for direction
// only. Never convert chassis lift into extra impact speed or force.
inline bool braced(const Motion& frame,Velocity v,const Contact& c){
    const float downSpeed=-v.y,side2=v.x*v.x+v.z*v.z;
    const float inward=downSpeed*c.ny-v.x*c.nx-v.z*c.nz;
    if(!(downSpeed>slowDown && inward>=.55f*downSpeed*c.ny))return false;
    // A rapid downward arc can pass the old absolute lateral speed cap
    // even with a clean lowering command and a stationary undercarriage.
    if(downSpeed>=.12f && side2<1.2f*1.2f && side2<.81f*downSpeed*downSpeed)return true;
    // Reject horizontal, grazing and downhill travel in world space
    // before considering the motion relative to the lifting machine.
    if(side2>=.45f*.45f || side2>9.f*downSpeed*downSpeed)return false;
    auto base=frame.at(c.p);
    float dx=v.x-base.x,dz=v.z-base.z,relative=base.y+downSpeed;
    return base.y>.06f && dx*dx+dz*dz<.81f*relative*relative;
}
// Soil heights are sampled at cell centers. A contact near the edge
// of a sloping cell can be above or below the center by several cm.
inline bool onSurface(const Site& s,uint32_t id,float top,const Contact& c){
    double gap=c.p.y-top;
    if(gap>=-.17 && gap<=.09)return true;
    if(c.ny<minUp || gap<-.35 || gap>.27)return false;
    auto center=Guard::cellCenter(s,id);
    double rise=-((c.p.x-center.x)*c.nx+(c.p.z-center.z)*c.nz)/c.ny;
    return fabs(rise)<=.18 && gap-rise>=-.17 && gap-rise<=.09;
}
struct Previous {
    uintptr_t tool,carrier;
    uint32_t body,tick;
    Motion motion;
    bool touching;
    int driver;
    uint32_t moved;
    bool remote;
    Intent intent;
    uint8_t squeeze;
};
enum Kind : unsigned {None,Excavator,Loader};
inline bool contains(View<uintptr_t> list,uintptr_t p){
    for(uint32_t i=0;i<list.size;i++)if(list.get(i)==p)return true;
    return false;
}
// The game uses the internal machine ID for the F8 class, removing only
// a trailing _<digits> on duplicate instances. Never match a substring.
struct Key {
    const char* text;
    size_t size;
    static Key read(uintptr_t at,bool instance=false){
        auto n=fetch<size_t>(at+8);
        auto p=fetch<uintptr_t>(at);
        if(!n)return {};
        if(n>96 || !pointer(p,1))return {nullptr,SIZE_MAX};
        auto text=reinterpret_cast<const char*>(p);
        if(instance){
            size_t i=n;
            while(i && text[i-1]>='0' && text[i-1]<='9')--i;
            if(i<n && i && text[i-1]=='_')n=i-1;
        }
        return {text,n};
    }
    template<size_t N> bool is(const char (&name)[N]) const {
        return size==N-1 && text && !memcmp(text,name,N-1);
    }
};
// Special loader attachments share a registry, including rock buckets.
template<size_t N> inline bool special(uintptr_t world,uintptr_t spec,const char (&key)[N]){
    constexpr size_t n=N-1;
    auto node=fetch<uintptr_t>(world+0x116a8);
    for(unsigned i=0;i<32 && pointer(node,8) && node!=world+0x116a0;i++){
        auto text=fetch<uintptr_t>(node+0x20),len=fetch<uintptr_t>(node+0x28);
        if(!pointer(text,1) || !len || len>256)return false;
        int diff=memcmp((const void*)text,key,len<n?len:n);
        if(!diff && len==n)return fetch<uintptr_t>(node+0x40)==spec;
        node=fetch<uintptr_t>(node+((diff>0 || (!diff && len>n))?0x10:0x18));
    }
    return false;
}
struct Scan {
    const char* status;
    uint32_t tick,tools,attachments,bodies,contacts,excavators,loaders;
    uint32_t push,unlisted,unmounted,unsupported,mismatch,disabled,remote,invalid;
    uint32_t matched[3],handover,idle;
    uint32_t fitted[3],wrongType[3],wrongSpec[3],fieldSlots;
    Kind reject(Kind kind,bool type=false){
        ++unsupported;
        ++(type?wrongType:wrongSpec)[kind];
        return None;
    }
};
struct Registry {
    View<Tool> tools;
    View<uintptr_t> attachments,excavators,loaders;
    View<Contact> contacts;
    View<Body> bodies;
    View<uint8_t> fields;
    bool open(uintptr_t world,const RestLayout& r,Scan& scan){
        auto e=fetch<uintptr_t>(world+r.excavators),l=fetch<uintptr_t>(world+0x11640);
        // Independent class lists. A missing loader list must not suppress
        // excavator buckets, or vice versa.
        if(pointer(e,8) && !excavators.open(e,maxSlots))excavators={};
        if(pointer(l,8) && !loaders.open(l,maxSlots))loaders={};
        scan.excavators=excavators.size;scan.loaders=loaders.size;
        scan.status="tool list unavailable";
        if(!tools.open(world+0x5a68,maxSlots) || !(scan.tools=tools.size))return false;
        scan.status="attachment list unavailable";
        if(!attachments.open(world+0x5a80,maxSlots) || !(scan.attachments=attachments.size))return false;
        scan.status="body list unavailable";
        if(!bodies.open(world+0x4a50,maxRefs) || !(scan.bodies=bodies.size))return false;
        scan.status="soil contact list unavailable";
        if(!contacts.open(world+0x5908,maxRefs))return false;
        scan.contacts=contacts.size;
        // Same body-index table the game uses for F8 surface labels.
        // A missing table must never turn an arbitrary object into terrain.
        if(!fields.open(world+0x4a70,0x800000))fields={};
        scan.fieldSlots=fields.size;
        scan.status="ready";
        return true;
    }
    bool enabled(uint32_t id) const {
        for(uint32_t i=0;i<bodies.size;i++)if(fetch<uint32_t>(bodies.at(i))==id)
            return fetch<uint8_t>(bodies.at(i)+offsetof(Body,enabled))==1;
        return false;
    }
    bool readFrame(const Site& s,const Layout& l,const Api& api,uintptr_t physics,Kind kind,
                   const Previous& next,Motion& frame) const {
        auto type=kind==Excavator?api.frames.excavator:api.frames.loader;
        auto carrier=next.carrier;
        if(!type || fetch<uintptr_t>(carrier)!=type || !Stop::still(carrier,l,true))return false;
        auto id=fetch<uint32_t>(carrier+(kind==Excavator?0x1130:0x11c0));
        return id!=UINT32_MAX && id!=next.body && enabled(id) && !api.remote(s.world,id) &&
               frame.read(api,physics,id) && horizontal(frame.center,next.motion.center)<400. &&
               fabs(frame.center.y-next.motion.center.y)<12.;
    }
    Kind identify(const Site& s,const RestLayout& r,uintptr_t tool,uint32_t body,
                  uintptr_t& carrier,Scan& scan) const {
        if(!pointer(tool,8) || !contains(s.machines,tool)){++scan.unlisted;return None;}
        for(uint32_t i=0;i<excavators.size;i++){
            auto m=excavators.get(i);
            if(!pointer(m,8) || fetch<uintptr_t>(m+r.bucket)!=tool)continue;
            if(!contains(s.machines,m)){++scan.unmounted;return None;}
            if(fetch<uint8_t>(tool+0xfe0)!=excavatorBucketClass)return scan.reject(Excavator,true);
            auto spec=fetch<uintptr_t>(tool+0xff0);
            if(!pointer(spec,8) || spec==fetch<uintptr_t>(s.world+0x11860))return scan.reject(Excavator);
            // Built-in buckets can use the carrier's definition, bypassing
            // both standalone caches. Check the game's exact attachment ID.
            bool fitted=spec!=fetch<uintptr_t>(s.world+0x11840) && spec!=fetch<uintptr_t>(s.world+0x11850);
            if(fitted){
                auto name=Key::read(tool+8,true),part=Key::read(tool+0x598);
                if(!(name.is("excavator_own_bucket") || name.is("excavator_bucket") ||
                     name.is("delivered_excavator_bucket")) ||
                   (part.size && !part.is("excavator_bucket") && !part.is("bucket")))
                    return scan.reject(Excavator);
            }
            if(fetch<uint32_t>(tool+r.body)!=body){++scan.mismatch;return None;}
            if(fitted)++scan.fitted[Excavator];
            carrier=m;
            return Excavator;
        }
        if(!contains(loaders,tool)){++scan.unlisted;return None;}
        carrier=fetch<uintptr_t>(tool+0xfe8);
        if(!pointer(carrier,8) || !contains(s.machines,carrier)){++scan.unmounted;return None;}
        if(fetch<uint8_t>(tool+0x1034)!=0)return scan.reject(Loader,true);
        auto spec=fetch<uintptr_t>(tool+0x1038);
        if(!pointer(spec,8))return scan.reject(Loader);
        bool fitted=spec!=fetch<uintptr_t>(s.world+0x11688) &&
                    spec!=fetch<uintptr_t>(s.world+0x116c8) && !special(s.world,spec,"loader_planing_bucket");
        if(fitted){
            auto name=Key::read(tool+8,true),part=Key::read(tool+0x598);
            if(!(name.is("large_loader_bucket") || name.is("medium_loader_bucket")) ||
               (part.size && !part.is("bucket") && !part.is("large_bucket")) ||
               special(s.world,spec,"loader_rock_bucket"))return scan.reject(Loader);
        }
        if(fetch<uint32_t>(tool+0x104c)!=body){++scan.mismatch;return None;}
        if(fitted)++scan.fitted[Loader];
        return Loader;
    }
};
struct Patch {
    struct Cell {uint32_t id;float force,work;bool slope;};
    Cell cells[512];
    uint32_t count;
    double load,x,z,xx,zz,xz;
    // Measure load distribution relative to the tool center on large maps.
    // Reject single points and thin rows at any yaw, including diagonal edges.
    void add(uint32_t id,float force,float speed,double dx,double dz,bool slope=false){
        uint32_t i=0;
        while(i<count && cells[i].id!=id)++i;
        if(i==count){
            cells[count++]={id,0,0,false};
        }
        load+=force;
        x+=force*dx;z+=force*dz;xx+=force*dx*dx;zz+=force*dz*dz;xz+=force*dx*dz;
        cells[i].force+=force;
        cells[i].work+=speed*force;
        cells[i].slope|=slope;
    }
    bool broad() const {
        if(count<3 || !(load>0))return false;
        constexpr double variance=.075*.075;
        double a=xx/load-x*x/load/load-variance,b=zz/load-z*z/load/load-variance;
        double c=xz/load-x*z/load/load;
        return a>0 && b>0 && a*b>c*c;
    }
};
// One count per body-tick for each mutually exclusive skip reason.
// Submitted and increased refer to cell applications, including repeat presses.
struct Report {
    uint32_t seen,submitted,increased,loaded,native,angle,motion,offGrid,partial,edge,weak;
    uint32_t lastBody,firstContact,lastContact,changedCell;
    float peakN,peakPa;
    uint16_t before,after;
    uint32_t guestMeasured,guestEstimated,slopePresses,slopeIncreases;
    uint32_t fieldTicks,excludedTicks,lowerTicks,squeezeTicks,dragTicks,releasedTicks;
    uint32_t frameTicks,bracedTicks,bracedIncreases;
};
// Lazy lookup of only cells already covered by a tool this tick. No map
// traversal. Reject overlapping tools and never infer a press from proximity.
struct Coverage {
    View<uint32_t> cells,bodies;
    View<uint8_t> mask;
    View<float> low,high;
    struct Entry {uint32_t stamp,id,index;};
    Entry slots[8192];
    uint32_t stamp;
    bool tried,valid;
    Entry* slot(uint32_t id){
        uint32_t pos=(id*2654435769u)>>19;
        for(uint32_t j=0;j<16;j++){
            auto& a=slots[(pos+j)&8191u];
            if(a.stamp!=stamp || a.id==id)return &a;
        }
        return nullptr;
    }
    bool open(const Site& s){
        if(tried)return valid;
        tried=true;valid=false;
        if(!++stamp){memset(slots,0,sizeof slots);stamp=1;}
        auto w=s.world;auto n=s.limits.size;
        if(!cells.open(w+0x255f8,4096) || cells.size<4 || !bodies.open(w+0x25610,4096) ||
           cells.size!=bodies.size || !mask.open(w+0x256c8,n) || mask.size!=n ||
           !low.open(w+0x256f8,n) || low.size!=n || !high.open(w+0x256e0,n) || high.size!=n)return false;
        for(uint32_t i=0;i<cells.size;i++){
            auto id=cells.get(i);
            if(id>=n)return false;
            auto a=slot(id);
            if(!a)return false;
            if(a->stamp!=stamp)*a={stamp,id,i};
            else if(a->index!=UINT32_MAX && bodies.get(a->index)!=bodies.get(i))a->index=UINT32_MAX;
        }
        valid=true;return true;
    }
};
struct Buckets {
    Previous history[maxSlots];
    Site last;
    Patch patch;
    // Scratch for extra contacts on a single local press. Never widen a
    // patch that the ordinary test already accepted or submit it twice.
    struct Extra {uint32_t id;float force,ny;double x,z;};
    Extra extra[512];
    Report report[3];
    Scan scan;
    Coverage cover;
    int lastSession;
    uint32_t writes;
    void reset(){last={};memset(history,0,sizeof history);}
    void apply(const Site& s,const Layout& l,const Api& api,const Registry& table,uintptr_t physics,
               Kind kind,const Previous* old,Previous& next,Report& out){
        const auto& now=next.motion;
        const auto& contacts=table.contacts;
        const auto& fields=table.fields;
        Motion frame{};
        bool sampled=false,haveFrame=false;
        patch.count=0;
        patch.load=patch.x=patch.z=patch.xx=patch.zz=patch.xz=0;
        double total=0,accepted=0;
        bool yielded=false,up=false,pressing=false,groundLoad=false,fieldLoad=false,positive=false;
        bool assisted=false;
        uint32_t pending=0;
        const bool lowering=next.intent==Intent::Lower;
        const bool blocked=!lowering && next.intent!=Intent::Unknown;
        const bool canSqueeze=lowering && next.squeeze<maxSqueezeTicks &&
            now.v.x*now.v.x+now.v.z*now.v.z<.25f*.25f;
        for(uint32_t i=0;i<contacts.size;i++){
            if(fetch<uint32_t>(contacts.at(i))!=next.body)continue;
            auto c=contacts.get(i);
            // The native pressure loop only sums the ground sentinel.
            // A pile can instead carry the entire load on field 0, with
            // zero impulse on the coincident ground and other field rows.
            if(!(c.impulse>0 && c.impulse<1.e6f))continue;
            positive=true;
            if(next.remote)next.touching=true;
            if(c.ignore)continue;
            bool ground=c.other==0xffffffffu;
            uint32_t slot=c.other & 0x7fffffu;
            if(!ground && (!c.other || slot>=fields.size || fields.get(slot)!=0))continue;
            if(ground){
                groundLoad=true;
                if(c.limit>=0 && c.impulse>=c.limit)yielded=true;
            }else fieldLoad=true;
            next.touching=true;
            total+=c.impulse*60.;
            float n=c.nx*c.nx+c.ny*c.ny+c.nz*c.nz;
            if(!(c.ny>=minUp && n>.98f && n<1.02f && horizontal(c.p,now.center)<100. &&
                 fabs(c.p.y-now.center.y)<8.))continue;
            up=true;
            if(blocked || (ground && !(c.limit>=0)))continue;
            auto v=now.at(c.p);
            float speed=down(v,c,lowering || next.remote);
            // A solver can stop the bucket in the impact frame. Allow just
            // that first loaded frame to use its measured approach velocity.
            if(!speed && old && !old->touching && old->intent==next.intent &&
               fabsf(v.y)<slowDown && v.x*v.x+v.z*v.z<.0004f)
                speed=down(old->motion.at(c.p),c,lowering);
            bool squeeze=!speed && canSqueeze && resisted(v,c);
            if(squeeze)speed=.09f*c.ny;
            // One lazy lookup per local carrier. Direct presses, hovering,
            // drag commands and guest buckets need no extra physics reads.
            if(!speed && lowering && next.squeeze<maxSqueezeTicks && v.y<-slowDown && !sampled){
                sampled=true;
                haveFrame=table.readFrame(s,l,api,physics,kind,next,frame);
                if(haveFrame)++out.frameTicks;
            }
            bool candidate=!speed && haveFrame && braced(frame,v,c);
            if(!speed && !candidate)continue;
            if(speed)pressing=true;
            double x=floor(c.p.x/s.step)-s.ox,z=floor(c.p.z/s.step)-s.oz;
            if(!(x>=0 && x<s.w && z>=0 && z<s.h))continue;
            uint32_t id=uint32_t(z)*s.w+uint32_t(x);
            float top;
            if(!Guard::sample(api.get,s.world+l.ground,id,top) ||
               !onSurface(s,id,top,c))continue;
            if(candidate){
                if(pending<512)extra[pending++]={id,c.impulse*60.f,c.ny,c.p.x-now.center.x,c.p.z-now.center.z};
                continue;
            }
            if(patch.count==512)return;
            assisted|=squeeze;
            // Test the share of accepted impulses in the same units as
            // the total. Only the vertical component contributes pressure.
            accepted+=c.impulse*60.;
            patch.add(id,c.impulse*60.f*c.ny,speed,c.p.x-now.center.x,c.p.z-now.center.z,c.ny<=.82f);
        }
        if(!positive)return;
        if(!out.loaded && !out.excludedTicks)out.firstContact=s.tick;
        out.lastContact=s.tick;
        if(total<=0){++out.excludedTicks;return;}
        ++out.loaded;
        if(lowering)++out.lowerTicks;
        if(fieldLoad)++out.fieldTicks;
        if(total>out.peakN)out.peakN=float(total);
        // Leave an already supported ground patch to the game, including
        // mixed ground/field loads. A field-only hit has no ground limit.
        if(groundLoad && !yielded){++out.native;return;}
        if(!up){++out.angle;return;}
        if(next.intent==Intent::Drag){++out.dragTicks;return;}
        if(blocked){++out.releasedTicks;return;}
        bool rescue=pending && (accepted<.6*total || !patch.broad());
        if(rescue){
            for(uint32_t i=0;i<pending && patch.count<512;i++){
                const auto& a=extra[i];
                accepted+=a.force;
                patch.add(a.id,a.force*a.ny,.09f*a.ny,a.x,a.z,a.ny<=.82f);
            }
            pressing=assisted=true;
        }
        if(!pressing){++out.motion;return;}
        if(!patch.count){++out.offGrid;return;}
        if(accepted<.6*total){++out.partial;return;}
        if(!patch.broad()){++out.edge;return;}
        if(assisted && patch.load<4000.){++out.weak;return;}
        if(next.remote)++out.guestMeasured;
        auto before=out.submitted,priorIncreases=out.increased;
        submit(s,l,api,out,false);
        if(assisted && out.submitted!=before){
            ++next.squeeze;++out.squeezeTicks;
            if(rescue){
                ++out.bracedTicks;
                out.bracedIncreases+=out.increased-priorIncreases;
            }
        }
    }
    void submit(const Site& s,const Layout& l,const Api& api,Report& out,bool estimated){
        auto submitted=out.submitted;
        for(uint32_t i=0;i<patch.count;i++){
            if(writes>=512)break;
            auto t=patch.cells[i];
            float pa=t.force/(s.step*s.step);
            if(!(pa>=1000.f))continue;
            auto before=api.get(s.world+l.ground,t.id);
            if(!before)continue;
            float y=before[0]+before[4]+before[5]+before[6]+before[7];
            if(!height(y))continue;
            auto density=fetch<uint16_t>(uintptr_t(before)+8);
            if(density==UINT16_MAX)continue;
            // Experimental impact tuning. The recorded 59 kN loader load
            // spread evenly over 81 quarter-meter cells gives only 11.7 kPa.
            // Keep light presses at measured pressure. Ramp to 4x at .6 m/s,
            // never bypass the soil's own non-vibrating density limit.
            float speed=t.work/t.force;
            if(speed>.15f)pa*=speed>=.60f?4.f:speed/.15f;
            float travel=speed/60.f;
            if(pa>1000000.f)pa=1000000.f;
            if(estimated){
                // No guest-supplied pressure. Limit the motion estimate to
                // 55 kPa per cell and 100 kN over the entire working face.
                float cap=100000.f/(patch.count*s.step*s.step);
                if(pa>cap)pa=cap;
                if(pa>55000.f)pa=55000.f;
            }
            if(pa>out.peakPa)out.peakPa=pa;
            api.press(s.world,t.id,pa,travel>.025f?.025f:travel,.30f,y,0.f);
            ++out.submitted;++writes;
            if(t.slope)++out.slopePresses;
            auto after=api.get(s.world+l.ground,t.id);
            if(after){
                auto current=fetch<uint16_t>(uintptr_t(after)+8);
                if(current>density){
                    ++out.increased;
                    if(t.slope)++out.slopeIncreases;
                    if(current-density>out.after-out.before){
                        out.before=density;out.after=current;out.changedCell=t.id;
                    }
                }
            }
        }
        if(out.submitted==submitted)++out.weak;
    }
    // The driver simulates its bucket. Some host frames have the pose
    // and the native contact footprint but no local solver impulses.
    void remoteFace(const Site& s,const Layout& l,const Api& api,Previous& next,Report& out){
        const auto& m=next.motion;
        Contact plane{};plane.ny=1;
        float speed=down(m.v,plane,true);
        if(!speed || !cover.open(s))return;
        patch.count=0;
        patch.load=patch.x=patch.z=patch.xx=patch.zz=patch.xz=0;
        for(uint32_t i=0;i<cover.cells.size;i++){
            if(cover.bodies.get(i)!=next.body)continue;
            auto id=cover.cells.get(i);
            auto slot=cover.slot(id);
            if(!slot || slot->index!=i || cover.mask.get(id)!=1)continue;
            float y=cover.low.get(id),upper=cover.high.get(id),top;
            if(!height(y) || !(upper>=y && upper-y<.15f) ||
               !Guard::sample(api.get,s.world+l.ground,id,top) || y>top || y<top-.12f)continue;
            auto point=Guard::cellCenter(s,id);point.y=top;
            if(horizontal(point,m.center)>36. || fabs(point.y-m.center.y)>4.)continue;
            float local=down(m.at(point),plane,true);
            if(local<=0)continue;
            if(patch.count==256)return;
            patch.add(id,14000.f*s.step*s.step,local<speed?local:speed,
                      point.x-m.center.x,point.z-m.center.z);
        }
        if(!patch.count)return;
        next.touching=true;
        if(!out.loaded && !out.excludedTicks)out.firstContact=s.tick;
        ++out.loaded;out.lastContact=s.tick;
        if(patch.count<4 || !patch.broad()){++out.edge;return;}
        // Require a filled 2x2 patch to reject diagonal and stair-step edges.
        bool face=false;
        for(uint32_t i=0;i<patch.count && !face;i++){
            auto id=patch.cells[i].id;
            if(id%s.w==s.w-1)continue;
            unsigned found=0;
            for(uint32_t j=0;j<patch.count;j++){
                auto other=patch.cells[j].id;
                if(other==id+1 || other==id+s.w || other==id+s.w+1)++found;
            }
            face=found==3;
        }
        if(!face){++out.edge;return;}
        ++out.guestEstimated;
        submit(s,l,api,out,true);
    }
    void tick(uintptr_t world,const Layout& l,const RestLayout& r,const Api& api,
              int session=0,int player=-1){
        if(!owner(session,player) || !pointer(world,8) ||
           (session==1 && (fetch<int32_t>(world+r.local)!=0 || fetch<uint8_t>(world+0x15caa)!=0))){
            if(last.world)reset();
            scan={};scan.status="passive";
            return;
        }
        if(last.world && session!=lastSession)reset();
        lastSession=session;
        Site s{};Registry table{};
        if(!s.open(world,l)){
            scan={};scan.status="terrain grid unavailable";scan.tick=s.tick;
            if(last.world)reset();
            return;
        }
        if(!s.follows(last))reset();
        else if(s.tick==last.tick)return;
        scan={};scan.tick=s.tick;
        if(!table.open(world,r,scan)){if(last.world)reset();return;}
        last=s;
        cover.tried=false;writes=0;
        // Rotate the start across tools so heavy simultaneous use cannot
        // permanently exhaust the per-tick budget before the last driver.
        uint32_t first=session==1?(s.tick/2)%table.tools.size:0;
        for(uint32_t k=0;k<table.tools.size;k++){
            auto i=first+k;
            if(i>=table.tools.size)i-=table.tools.size;
            auto tool=table.tools.get(i);
            if(tool.body==0xffffffffu || tool.bearing || tool.push!=1)continue;
            ++scan.push;
            if(i>=table.attachments.size){++scan.unlisted;continue;}
            auto p=table.attachments.get(i);
            uintptr_t carrier=0;
            auto kind=table.identify(s,r,p,tool.body,carrier,scan);
            if(!kind)continue;
            ++scan.matched[kind];
            if(!table.enabled(tool.body)){++scan.disabled;continue;}
            auto& prev=history[i];
            bool remote=api.remote(world,tool.body);
            int driver=session==1?(api.simulator?api.simulator(world,carrier):-1):0;
            if(remote)++scan.remote;
            if(driver<0 || (remote && !driver)){prev={};++scan.handover;continue;}
            bool recent=prev.tick+1==s.tick && prev.body==tool.body && prev.tool==p &&
                        prev.carrier==carrier && prev.driver==driver && prev.remote==remote;
            Previous next{p,carrier,tool.body,s.tick,{},false,driver,s.tick,remote,Intent::Unknown,0};
            if(!next.motion.read(api,world+r.physics,tool.body)){++scan.invalid;continue;}
            if(!remote && !driver)next.intent=command(s,r,carrier);
            if(recent && next.intent==Intent::Lower && prev.intent==Intent::Lower)
                next.squeeze=prev.squeeze;
            auto& out=report[kind];
            out.lastBody=tool.body;
            ++out.seen;
            if(session==1 && !recent){++scan.handover;prev=next;continue;}
            if(remote){
                // Ignore repeated, late and discontinuous poses. Infer
                // velocity only from distinct host observations.
                auto dt=s.tick-prev.moved;
                const auto a=next.motion.center,b=prev.motion.center;
                double dy=a.y-b.y,dist=horizontal(a,b)+dy*dy;
                if(dist<1.e-12){next.moved=prev.moved;prev=next;++scan.idle;continue;}
                if(!dt || dt>4 || dist>.0225){prev=next;++scan.handover;continue;}
                float hz=60.f/dt;
                next.motion.v={float(a.x-b.x)*hz,float(dy)*hz,float(a.z-b.z)*hz,0};
                if(next.motion.v.y>=-slowDown){prev=next;++scan.idle;continue;}
            }
            bool slow=next.remote || next.intent==Intent::Lower;
            if(!(next.intent==Intent::Lower && next.squeeze<maxSqueezeTicks) &&
               !next.motion.moving(slow) && !(recent && !prev.touching && prev.motion.moving(slow))){
                ++scan.idle;prev=next;continue;
            }
            apply(s,l,api,table,world+r.physics,kind,recent && !remote?&prev:nullptr,next,out);
            if(remote && !next.touching && api.guestCoverage)remoteFace(s,l,api,next,out);
            prev=next;
        }
    }
};
}
