#pragma once
#include "bucket_pack.hpp"

namespace dt::soil::tamp {
using Writer=void(*)(const char*,...);
struct LogState {
    struct Flags {bool seen,pressed,changed;};
    Flags notified[3];
    Scan previous;
    uintptr_t world;
    uint32_t lastTick;
    static void summary(Writer write,const char* kind,const Report& x){
        if(!x.loaded && !x.excludedTicks)return;
        write("%s bucket ticks %u..%u | loaded %u, field 0 ticks %u, excluded contacts only %u | peak load %.2f kN | peak applied %.2f kPa | "
              "cell presses %u | density increases %u | steep cells pressed %u, increased %u | "
              "guest measured %u, estimated %u | lowering ticks %u, assisted ticks %u, braced ticks %u | "
              "frame samples %u, braced increases %u | "
              "skipped by reason [native %u, angle %u, drag %u, released or lifting %u, "
              "motion %u, surface %u, partial load %u, edge %u, weak %u]",
              kind,x.firstContact,x.lastContact,x.loaded,x.fieldTicks,x.excludedTicks,x.peakN*.001,x.peakPa*.001,x.submitted,
              x.increased,x.slopePresses,x.slopeIncreases,x.guestMeasured,x.guestEstimated,
              x.lowerTicks,x.squeezeTicks,x.bracedTicks,x.frameTicks,x.bracedIncreases,
              x.native,x.angle,x.dragTicks,x.releasedTicks,x.motion,x.offGrid,x.partial,x.edge,x.weak);
        if(x.increased)write("%s bucket largest measured change in cell %u | %.3f%% to %.3f%%",
                            kind,x.changedCell,x.before*(100./65535.),x.after*(100./65535.));
    }
    void flush(Buckets& b,Writer write){
        for(unsigned i=Excavator;i<=Loader;i++){
            summary(write,i==Excavator?"excavator":"loader",b.report[i]);
            b.report[i]={};
        }
        *this={};
    }
    void update(Buckets& b,Writer write){
        const auto& s=b.scan;
        if(!s.status)return;
        bool changed=!previous.status || previous.status!=s.status || previous.tools!=s.tools ||
                     previous.remote!=s.remote || previous.matched[Excavator]!=s.matched[Excavator] ||
                     previous.matched[Loader]!=s.matched[Loader];
        if(!previous.status || s.tick-previous.tick>=1800 || (changed && s.tick-previous.tick>=60)){
            write("Bucket scan tick %u | %s | tools %u, owners %u, bodies %u, contacts %u, "
                  "excavators %u, loader tools %u, push tools %u | matched excavator %u, loader %u | "
                  "other tools %u, detached %u, unsupported %u, body mismatch %u, disabled %u, remote %u, invalid motion %u, handover %u, idle %u | "
                  "fitted excavator %u, loader %u | rejected type excavator %u, loader %u | rejected spec excavator %u, loader %u | field slots %u",
                  s.tick,s.status,s.tools,s.attachments,s.bodies,s.contacts,s.excavators,s.loaders,s.push,
                  s.matched[Excavator],s.matched[Loader],s.unlisted,s.unmounted,s.unsupported,s.mismatch,
                  s.disabled,s.remote,s.invalid,s.handover,s.idle,
                  s.fitted[Excavator],s.fitted[Loader],s.wrongType[Excavator],s.wrongType[Loader],
                  s.wrongSpec[Excavator],s.wrongSpec[Loader],s.fieldSlots);
            previous=s;
        }
        for(unsigned i=Excavator;i<=Loader;i++){
            auto& x=b.report[i];auto& flags=notified[i];
            const char* kind=i==Excavator?"excavator":"loader";
            if(x.seen && !flags.seen){
                write("Dirt Physics recognized %s bucket at tick %u, body %u.",kind,s.tick,x.lastBody);
                flags.seen=true;
            }
            if(x.submitted && !flags.pressed){
                write("Dirt Physics %s bucket pressed %u cells at tick %u.",kind,x.submitted,s.tick);
                flags.pressed=true;
            }
            if(x.increased && !flags.changed){
                write("Dirt Physics %s bucket increased compaction at tick %u, cell %u, %.3f%% to %.3f%%.",
                      kind,s.tick,x.changedCell,x.before*(100./65535.),x.after*(100./65535.));
                flags.changed=true;
            }
            // Summarize on release. Limit sustained presses to once per
            // second and a bucket resting on the ground to once per 30 s.
            if((x.loaded || x.excludedTicks) && (s.tick-x.lastContact>=12 ||
               s.tick-x.firstContact>=(x.submitted?59u:1799u))){
                summary(write,kind,x);
                x={};
            }
        }
        lastTick=s.tick;
    }
};
}
