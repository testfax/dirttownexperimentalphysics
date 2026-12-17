#pragma once
#include "soil.hpp"

namespace dt::soil {
// A wheel cuts a cell, then looks up each destination, adds the cut
// material, runs local flow and commits the result. The two callbacks
// have to agree on the destination. Never redirect the cutting lookup.
struct WheelSites {
    uint32_t lookupSite,lookup,flowSite,flow,press;
    bool ready() const {return lookupSite && lookup && flowSite && flow && press;}
};
inline WheelSites locateWheels(const discovery::Image& im,const Layout& l,const Settlement& path){
    if(!l.ready() || !path.ready() || !path.limitA || !path.limitB)return {};
    auto work=im.function(im.target(l.mergeSite-57));
    auto receive=im.find(work,"488d8c2430030000c5fa109c2490010000898424880100008b8484600300004189c089842480010000|e8........8b842430030000448bbc2434030000");
    auto apply=im.find(work,"488b842400020000c57a114c24384889442440488d8424400200004889442420c5fa117c2430c5fa11742428c5fa7f842410030000|e8........");
    if(!receive || !apply || apply<=receive || !work.contains(apply-191,286))return {};
    // The same saved column ID and height must feed both calls. Require
    // the Win64 argument layout and the commit using the lookup result.
    if(!im.at(work,apply-191,"8b9424800100004c8d8c24600400004c89f1") ||
       !im.at(work,apply-141,"c5fa10942490010000") ||
       !im.at(work,apply+5,"488b842430030000488b9424780100004c8d842460040000488b4c247048898424600200008b84243803000089842468020000e8........") ||
       !im.at(work,apply+61,"488384241001000001488b842410010000488384244001000004483b8424a80100000f85........") ||
       apply+101+im.u32(apply+97)!=receive-54)return {};
    auto cut=im.find(work,"8b84242c03000089842468020000|e8........488d84247003000048c784241001000000000000");
    auto commit=im.find(im.function(l.deposit),"488d9424d0000000898424d8000000|e8........418b0c2431d2");
    if(!cut || cut>=receive || !commit || !im.target(commit) || im.target(commit)!=im.target(cut) ||
       im.target(cut)!=im.target(apply+56))return {};
    auto lookup=im.target(receive),flow=im.target(apply);
    auto read=im.function(lookup),balance=im.function(flow);
    auto base=im.find(read,"|e8........85ff4c8b5424507ed6");
    auto neighbor=im.find(balance,"448d04304889542440|e8........8b8c24880000008b842484000000");
    auto grid=im.find(balance,"c4c17a1086|........89e831d24189ea41f7b6........");
    if(!read || !balance || !base || !neighbor || !grid || im.u32(grid)!=l.scale ||
       im.u32(grid+14)!=l.width || im.target(base)!=l.getCell || im.target(neighbor)!=lookup ||
       !im.at(read,lookup,"5756534883ec304989ca4489c04889d131d2f7b1........45890241c74204ffffffff") ||
       im.u32(lookup+20)+l.ground!=l.width ||
       !im.find(read,"45894a08488d3440") ||
       !im.at(balance,flow,"4157415641554154555756534881ec68010000") ||
       !im.find(balance,"c4c17a10491c488b8424f00100004c8ba424d0010000c5f82fc8c57a6f004989ce89d5c57810d24c89cf"))return {};
    auto pressure=im.find(im.function(l.merge),"8b16c5fa1056044889e9|e8........");
    if(!pressure)return {};
    auto field=im.find(im.function(im.target(pressure)),"488b81|........89d24889cb488d04904889d60f2e107a060f84........f30f1110");
    if(!field || im.u32(field)>0x100000)return {};
    auto press=l.ground+im.u32(field);
    if(press!=path.limitB+sizeof(Vec) || press+sizeof(Vec)!=path.limitA)return {};
    return {receive,lookup,apply,flow,press};
}

struct Tile {
    uint32_t id;
    int32_t layer;
    uint32_t offset;
    bool surface(uint32_t cell,uint32_t width) const {
        return id==cell && layer==-1 && offset==((cell/width)%32)*32+(cell%width)%32;
    }
};
static_assert(sizeof(Tile)==12);
using WheelLookup=Tile*(*)(Tile*,uintptr_t,uint32_t,float);
using WheelFlow=void(*)(uintptr_t,uint32_t,float,void*,void*,float,float,float,void*);

// Only the current simulation thread passes between the two sites.
// Consume once. No tile pointer survives the lookup.
struct Handoff {
    uintptr_t world;
    uint32_t from,to;
    float y;
    uint32_t take(uintptr_t site,uint32_t id,float at){
        bool match=world && site==world && id==from && at==y;
        world=0;
        return match?to:id;
    }
};

// Wheel displacement happens before the grain queue exists. In particular,
// the game can pile material underneath a very thin surface film. Look at
// the total solid height, independent of the top material or grain count.
struct WheelSpread {
    static constexpr unsigned maxRows=128;
    Site site;
    Run rows[maxRows];
    Area bands[maxRows];
    bool anchored[maxRows];
    View<float> a,b,press;
    unsigned used,offers;
    Handoff pending;
    bool active;
    void reset(){site.world=0;active=false;pending.world=0;}
    bool open(const Site& previous,const Layout& l,const Settlement& path,const WheelSites& ws,
              const Frame* frame=nullptr){
        reset();used=offers=0;
        if(!previous.world || !ws.ready() || !path.limitA || !path.limitB ||
           !site.open(previous.world,l) || !site.follows(previous) || site.step>.50f)return false;
        auto size=site.limits.size;
        if(!a.open(site.world+path.limitA,size) || a.size!=size ||
           !b.open(site.world+path.limitB,size) || b.size!=size ||
           !press.open(site.world+ws.press,size) || press.size!=size)return false;
        // Use this tick's actual geometry even if a vehicle is driving and
        // no longer has a parking guard. This is a local placement test.
        for(unsigned slot=0;slot<site.machines.size;++slot){
            auto m=site.machines.get(slot);
            if(!m)continue;
            if(!pointer(m,8))return false;
            View<Vec> wheels{};View<Wheel> poses{};
            if(!wheels.open(m+l.contacts,512))return false;
            if(wheels.size<6 || wheels.size>Tracks::maxRollers)continue;
            if(!poses.open(m+l.poses,512) || poses.size!=wheels.size)continue;
            Tracks shape{};
            if(!shape.fit(poses,Size::read(l,m)))continue;
            if(used+shape.count>maxRows)return false;
            const Stop* stop=frame && &frame->site==&previous && slot<previous.machines.size
                ?&frame->stops[slot]:nullptr;
            const bool parked=stop && stop->age==stableTicks &&
                stop->rocks(m,poses,site.step) && Stop::still(m,l,true);
            for(unsigned i=0;i<shape.count;i++){
                auto& r=shape.run[i];
                auto range=sqrt(r.wx*r.wx+r.wz*r.wz)+1.50;
                rows[used]=r;
                anchored[used]=parked;
                bands[used++]={slot,r.a,r.dx,r.dz,r.dx*r.dx+r.dz*r.dz,range*range};
            }
        }
        active=used!=0;
        return active;
    }
    bool under(uint32_t id,bool parkedOnly=false) const {
        auto p=Guard::cellCenter(site,id);
        double sole;
        for(unsigned i=0;i<used;++i)
            if((!parkedOnly || anchored[i]) && rows[i].overlaps(p,site.step,sole))return true;
        return false;
    }
    bool openGround(uint32_t id,float top) const {
        // A wheel transfer can include multiple materials. Avoid any
        // receiver with a local obstruction or insufficient clearance.
        return !under(id) && press.get(id)>top+.25f && a.get(id)>top+.25f &&
               b.get(id)>top+.25f && site.limits.get(id)>top+.25f;
    }
    // The wheel pass already cut this material. When it aims back under
    // a parked tread, offer the same transfer at the nearest free edge.
    // Stay on this block, avoid uphill moves and never skip an obstruction.
    uint32_t outside(uintptr_t ground,uint32_t id,float h,Surface surface) const {
        int x=int(id%site.w),z=int(id/site.w);
        constexpr int dir[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        bool closed[4]{};
        for(int step=1;step<=5 && step*site.step<=1.25f;++step){
            uint32_t best=id;
            float low=h+allowance;
            bool more=false;
            for(int i=0;i<4;++i){
                if(closed[i])continue;
                closed[i]=true;
                int xx=x+step*dir[i][0],zz=z+step*dir[i][1];
                if(uint32_t(xx)>=site.w || uint32_t(zz)>=site.h ||
                   xx/32!=x/32 || zz/32!=z/32)continue;
                uint32_t next=uint32_t(zz)*site.w+uint32_t(xx);
                float top;
                if(!Guard::sample(surface,ground,next,top) || top>h+allowance ||
                   !(a.get(next)>top && b.get(next)>top && site.limits.get(next)>top))continue;
                if(under(next,true)){
                    closed[i]=false;more=true;
                }else if(top<low && openGround(next,top)){
                    low=top;best=next;
                }
            }
            if(best!=id || !more)return best;
        }
        // The native transfer owns its volume. Never discard a transfer.
        return id;
    }
    uint32_t pick(uintptr_t ground,uint32_t id,Surface surface,bool gentle){
        if(!active || offers>=4096 || id>=site.limits.size)return id;
        ++offers;
        auto p=Guard::cellCenter(site,id);
        bool local=false;
        for(unsigned i=0;i<used;++i)if(bands[i].inRange(p)){local=true;break;}
        if(!local)return id;
        int x=int(id%site.w),z=int(id/site.w);
        if(x<1 || z<1 || x+1>=int(site.w) || z+1>=int(site.h))return id;
        float h;
        if(!Guard::sample(surface,ground,id,h))return id;
        if(under(id,true))return outside(ground,id,h,surface);
        // Count the eight inclines. A uniform slope, trench edge or flat
        // shoulder has at most four downhill neighbors. Never redirect
        // simply because a particular machine is close to the soil.
        struct Neighbor {uint32_t id;float top,run;bool clear;};
        Neighbor ring[9]{};
        unsigned lower=0;
        float grade=gentle?.55f:.70f;
        for(int dz=-1;dz<=1;++dz)for(int dx=-1;dx<=1;++dx){
            if(!dx && !dz)continue;
            auto& n=ring[4+dz*3+dx];
            n.id=uint32_t(z+dz)*site.w+uint32_t(x+dx);
            if(!Guard::sample(surface,ground,n.id,n.top))return id;
            n.run=site.step*(dx && dz?1.41421356f:1.f);
            if(h-n.top>grade*n.run)++lower;
        }
        if(lower<5)return id;
        // Stay inside this already active 32 x 32 block. Re-read the
        // surface for every offer so successive wheels see earlier fills.
        for(int i=0;i<9;i++){
            if(i==4)continue;
            auto& n=ring[i];
            n.clear=(n.id%site.w)/32==uint32_t(x)/32 && (n.id/site.w)/32==uint32_t(z)/32 &&
                    openGround(n.id,n.top);
        }
        uint32_t best=id;
        float score=h;
        for(int i=0;i<9;i++){
            auto& n=ring[i];
            if(!n.clear || h-n.top<=grade*n.run)continue;
            if(!(i&1) && !ring[3+i%3].clear && !ring[1+(i/3)*3].clear)continue;
            float cost=n.top+grade*n.run;
            if(cost<score){best=n.id;score=cost;}
        }
        return best;
    }
    bool redirect(Tile& tile,uintptr_t ground,float y,Surface surface,WheelLookup lookup,bool gentle){
        pending.world=0;
        if(!active || !height(y) || !tile.surface(tile.id,site.w))return false;
        auto target=pick(ground,tile.id,surface,gentle);
        if(target==tile.id)return false;
        Tile next{};
        if(lookup(&next,ground,target,y)!=&next || !next.surface(target,site.w))return false;
        pending={site.world,tile.id,target,y};
        tile=next;
        return true;
    }
};
}
