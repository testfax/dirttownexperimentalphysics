#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "modloader.h"
#include "bucket_rest.hpp"
#include "wheel_spread.hpp"
#include <stdlib.h>

namespace {
using namespace dt;
constexpr char MOD[]="DirtTownExperimentalPhysics";
const MLApi *ml;
uintptr_t game;
soil::Layout dirt{};
soil::Settlement settling{};
soil::WheelSites wheelSites{};
soil::RestLayout restLayout{};
// All discovery happens here, before the first subscription or hook.
// The module is already mapped and relocated by Windows.
bool resolve(){
    if(game!=(uintptr_t)GetModuleHandleW(nullptr))return false;
    const auto* dos=(const IMAGE_DOS_HEADER*)game;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<64 || dos->e_lfanew>0x10000)return false;
    const auto* nt=(const IMAGE_NT_HEADERS64*)(game+dos->e_lfanew);
    discovery::Image im{};
    if(!im.init(ml->game,nt->OptionalHeader.SizeOfImage,game))return false;
    __try {dirt=soil::locate(im);}
    __except(EXCEPTION_EXECUTE_HANDLER){dirt={};}
    __try {settling=soil::locateSettlement(im,dirt);}
    __except(EXCEPTION_EXECUTE_HANDLER){settling={};}
    __try {wheelSites=soil::locateWheels(im,dirt,settling);}
    __except(EXCEPTION_EXECUTE_HANDLER){wheelSites={};}
    __try {restLayout=soil::locateRest(im,dirt);}
    __except(EXCEPTION_EXECUTE_HANDLER){restLayout={};}
    return dirt.ready();
}
template<class T>bool install(uint32_t site,uint32_t dest,T replacement,void** saved){
    return site && dest && ml->HookCall(MOD,site,dest,(void*)replacement,saved) && *saved;
}
// World updates are single-threaded in the supported builds. Keep the two
// callbacks serialized and pass through on reentry, faults or partial install.
soil::Guard parking{};
using SoilStep=void(*)(uintptr_t);
void *oldMerge=nullptr,*oldDeposit=nullptr;
void *oldEarly=nullptr,*oldPhase=nullptr;
volatile LONG grainsOn=0,grainThread=0;
bool placed=false,exitSeen=false,pairedSeen=false,blend=true;
bool dampBanks=true,settleBanks=true,spill=true;
// The optional early stage and common stage use the same input. Handle
// each batch once, only within this simulation thread's deposit call.
void settleBank(uintptr_t site){
    if(InterlockedCompareExchange(&grainThread,0,0)!=LONG(GetCurrentThreadId()))return;
    __try {
        auto n=parking.bank.settle(site,dirt,settling,(soil::Surface)(game+dirt.getCell),
                                   parking.last(),parking.valid,spill);
        if(n && !placed){
            placed=true;
            ml->Log(MOD,"Dirt Physics offered %u real deposits to neighboring cells at tick %u.",n,parking.bank.site.tick);
        }
    } __except(EXCEPTION_EXECUTE_HANDLER){
        InterlockedExchange(&grainThread,0);
        InterlockedExchange(&grainsOn,0);
        ml->Log(MOD,"Dirt Physics neighboring settlement stopped after an invalid request.");
    }
}
void earlySettle(uintptr_t site){
    settleBank(site);
    ((SoilStep)oldEarly)(site);
}
void settlePhase(uintptr_t site,uint32_t phase){
    if(phase==5)settleBank(site);
    ((void(*)(uintptr_t,uint32_t))oldPhase)(site,phase);
}
volatile LONG soilOn=0,soilBusy=0;
bool guarded=false,tracks=false,capped=false,unavailable=false,guest=false;
// The loader installs both ends of the wheel transfer. Only the simulation
// thread that just processed a verified host pressure frame can redirect.
void *oldWheelLookup=nullptr,*oldWheelFlow=nullptr;
soil::WheelSpread spread{};
volatile LONG wheelsOn=0,wheelThread=0;
bool spreadSeen=false,spreadReady=false,spreadSkipped=false;
void clearSpread(){
    InterlockedExchange(&wheelThread,0);
    spread.reset();
}
soil::Tile* wheelLookup(soil::Tile* out,uintptr_t ground,uint32_t id,float y){
    auto originalLookup=(soil::WheelLookup)oldWheelLookup;
    auto result=originalLookup(out,ground,id,y);
    if(InterlockedCompareExchange(&wheelThread,0,0)!=LONG(GetCurrentThreadId()))return result;
    spread.pending.world=0;
    const auto& previous=parking.last().site;
    if(!previous.world || ground!=previous.world+dirt.ground || result!=out || !out)return result;
    __try {
        if(!spread.site.world){
            int player=-1;
            int session=ml->Session(&player);
            if(!soil::owner(session,player)){
                clearSpread();
                return result;
            }
            if(!spread.open(previous,dirt,settling,wheelSites)){
                if(!spreadSkipped){
                    spreadSkipped=true;
                    ml->Log(MOD,"Dirt Physics wheel spread skipped at tick %u. Grid or tread rows unavailable. Retrying next tick.",previous.tick);
                }
                return result;
            }
            if(!spreadReady){
                spreadReady=true;
                ml->Log(MOD,"Dirt Physics wheel spread active at tick %u, %u tread runs.",spread.site.tick,spread.used);
            }
        }
        if(spread.active && out->id==id && spread.site.tick==soil::fetch<uint32_t>(previous.world+dirt.tick))
            spread.redirect(*out,ground,y,(soil::Surface)(game+dirt.getCell),originalLookup,dampBanks);
    } __except(EXCEPTION_EXECUTE_HANDLER){
        clearSpread();
        InterlockedExchange(&wheelsOn,0);
        ml->Log(MOD,"Dirt Physics wheel spread stopped after an invalid lookup.");
    }
    return result;
}
void wheelFlow(uintptr_t world,uint32_t id,float y,void* cell,void* state,float arg6,float amount,float arg8,void* direction){
    uint32_t selected=id;
    if(InterlockedCompareExchange(&wheelThread,0,0)==LONG(GetCurrentThreadId()))
        selected=spread.pending.take(world,id,y);
    ((soil::WheelFlow)oldWheelFlow)(world,selected,y,cell,state,arg6,amount,arg8,direction);
    if(selected!=id && !spreadSeen){
        spreadSeen=true;
        ml->Log(MOD,"Dirt Physics redirected wheel soil off a peak at tick %u, cell %u to %u.",spread.site.tick,id,selected);
    }
}
void soilFault(){
    clearSpread();
    InterlockedExchange(&grainThread,0);
    InterlockedExchange(&soilOn,0);
    parking.reset();
    ml->Log(MOD,"Dirt Physics stopped after an invalid soil access.");
}
void undoSoil(){
    __try {parking.changes.undo();}
    __except(EXCEPTION_EXECUTE_HANDLER){soilFault();}
}
void beforeSoil(uintptr_t site,bool merge){
    if(merge)clearSpread();
    __try {
        int player=-1;
        int session=ml->Session(&player);
        if(!soil::owner(session,player)){
            clearSpread();
            parking.reset();
            if(!guest)ml->Log(MOD,"Dirt Physics passive on this client. The host owns the ground.");
            guest=true;
            return;
        }
        guest=false;
        if(merge){
            if(!parking.prepare(site,dirt,(soil::Surface)(game+dirt.getCell),blend,dampBanks,settleBanks)){
                parking.release(site,dirt);
                if(!unavailable)ml->Log(MOD,"Dirt Physics skipped an unverified grid or contact list.");
                unavailable=true;
                return;
            }
            if(InterlockedCompareExchange(&wheelsOn,0,0))
                InterlockedExchange(&wheelThread,LONG(GetCurrentThreadId()));
            if(!tracks && parking.last().rollers){
                tracks=true;
                ml->Log(MOD,"Dirt Physics anchored tracks at tick %u. Rollers %u, total protected cells %u.",
                    parking.last().site.tick,parking.last().rollers,parking.last().held);
            }
            if(!pairedSeen && parking.last().paired){
                pairedSeen=true;
                ml->Log(MOD,"Dirt Physics tread-only protection ready at tick %u. Both ends and center gap open.",parking.last().site.tick);
            }
            if(!exitSeen && parking.last().exits){
                exitSeen=true;
                ml->Log(MOD,"Dirt Physics drive-off protection active at tick %u.",parking.last().site.tick);
            }
            if(!guarded && parking.last().held){
                guarded=true;
                ml->Log(MOD,"Dirt Physics protecting %u stationary contact cells.",parking.last().held);
            }
        }else{
            bool loose=InterlockedCompareExchange(&grainsOn,0,0)!=0;
            parking.deposit(site,dirt,loose);
            if(loose && parking.bank.site.world)
                InterlockedExchange(&grainThread,LONG(GetCurrentThreadId()));
            if(!capped && parking.changes.count){
                capped=true;
                ml->Log(MOD,"Dirt Physics applied parked limits during soil deposition.");
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER){
        undoSoil();
        soilFault();
    }
}
void soilStep(uintptr_t site,bool merge){
    auto native=(SoilStep)(merge?oldMerge:oldDeposit);
    if(!InterlockedCompareExchange(&soilOn,0,0) || InterlockedCompareExchange(&soilBusy,1,0)){
        native(site);
        return;
    }
    __try {
        beforeSoil(site,merge);
        native(site);
    } __finally {
        InterlockedExchange(&grainThread,0);
        parking.bank.finish();
        undoSoil();
        InterlockedExchange(&soilBusy,0);
    }
}
void pressureStep(uintptr_t world){soilStep(world,true);}
void depositStep(uintptr_t world){soilStep(world,false);}
// Separate hook for the grain-to-body reaction, before the pressure
// pass. A failure here must not disable the ground hooks.
soil::BucketRest bucketRest{};
void* oldReaction=nullptr;
volatile LONG restOn=0,restBusy=0;
bool restSeen=false,quietSeen=false;
void restFault(){
    InterlockedExchange(&restOn,0);
    ml->Log(MOD,"Dirt Physics excavator rest stopped after an invalid physics input.");
}
void prepareRest(uintptr_t site){
    __try {
        int player=-1;
        int session=ml->Session(&player);
        bucketRest.prepare(site,dirt,restLayout,(soil::Active)(game+restLayout.active),session,player);
    } __except(EXCEPTION_EXECUTE_HANDLER){restFault();}
}
void restoreRest(){
    __try {bucketRest.restore();}
    __except(EXCEPTION_EXECUTE_HANDLER){restFault();}
}
void reactionStep(uintptr_t site){
    auto native=(SoilStep)oldReaction;
    if(!InterlockedCompareExchange(&soilOn,0,0) || !InterlockedCompareExchange(&restOn,0,0) ||
       InterlockedCompareExchange(&restBusy,1,0)){
        native(site);
        return;
    }
    __try {
        prepareRest(site);
        native(site);
    } __finally {
        restoreRest();
        InterlockedExchange(&restBusy,0);
    }
    if(!restSeen && bucketRest.armed){
        restSeen=true;
        ml->Log(MOD,"Dirt Physics steady excavator bucket load at tick %u.",bucketRest.lastTick);
    }
    if(!quietSeen && bucketRest.quiet){
        quietSeen=true;
        ml->Log(MOD,"Dirt Physics skipped a sleeping excavator bucket push at tick %u.",bucketRest.lastTick);
    }
}
// Defaults mirror mod.toml. Read settings once before installing callbacks.
bool enabled(const char* key){
    char value[32]{};
    if(ml->Setting)ml->Setting(MOD,key,value,sizeof value);
    value[sizeof value-1]=0;
    return !*value || !_stricmp(value,"on") || !_stricmp(value,"true") || !strcmp(value,"1");
}
void startSoil(){
    __try {
        if(!install(dirt.mergeSite,dirt.merge,pressureStep,&oldMerge) ||
           !install(dirt.depositSite,dirt.deposit,depositStep,&oldDeposit)){
            ml->Log(MOD,"Dirt Physics off. Both soil hooks are required.");
            return;
        }
        spill=enabled("loose dirt");
        blend=enabled("pile blend");
        dampBanks=enabled("pile damping");
        settleBanks=enabled("bank settling");
        bool grains=blend && settleBanks && settling.ready() && settling.limitA && settling.limitB &&
            install(settling.earlySite,settling.early,earlySettle,&oldEarly) &&
            install(settling.phaseSite,settling.phase,settlePhase,&oldPhase);
        InterlockedExchange(&grainsOn,grains?1:0);
        ml->Log(MOD,"Dirt Physics four-sided ground settlement %s. Width from %s.",
                grains?"ready":(!blend || !settleBanks)?"off in settings":"unverified layout",
                dirt.wheelDefaults?"standard roller data when available":"roller estimate");
        bool wantSpread=blend && settleBanks && enabled("wheel spread");
        bool wheelOK=wantSpread && wheelSites.ready() &&
            install(wheelSites.flowSite,wheelSites.flow,wheelFlow,&oldWheelFlow) &&
            install(wheelSites.lookupSite,wheelSites.lookup,wheelLookup,&oldWheelLookup);
        InterlockedExchange(&wheelsOn,wheelOK?1:0);
        ml->Log(MOD,"Dirt Physics wheel spread %s.",wheelOK?"ready":wantSpread?"unavailable on this layout":"off in settings");
        bool requested=enabled("excavator rest");
        bool ready=requested && restLayout.ready() &&
            install(restLayout.site,restLayout.push,reactionStep,&oldReaction);
        InterlockedExchange(&restOn,ready?1:0);
        ml->Log(MOD,"Dirt Physics excavator rest %s.",
                ready?"ready":requested?"unavailable on this layout":"off in settings");
        InterlockedExchange(&soilOn,1);
        ml->Log(MOD,"Dirt Physics ready. Single player and host, %u stationary ticks.",soil::stableTicks);
    } __except(EXCEPTION_EXECUTE_HANDLER){soilFault();}
}
void start(){
    ml->Log(MOD,"v0.1.0 game %s.",ml->game_id?ml->game_id:"unknown");
    if(!enabled("dirt physics")){
        ml->Log(MOD,"Dirt Physics off in %s.ini.",MOD);
        return;
    }
    if(!ml->Session || !resolve()){
        ml->Log(MOD,"Dirt Physics off. Session API unavailable or soil layout unverified. Check for another active soil mod.");
        return;
    }
    startSoil();
}
}
extern "C" BOOL WINAPI DllMain(HINSTANCE,DWORD reason,LPVOID){
    if(reason!=DLL_PROCESS_ATTACH)return TRUE;
    ml=MLBind();
    if(!ml || ml->version<5 || !ml->Log)return TRUE;
    if(!ml->engine || !ml->game || !ml->HookCall){
        ml->Log(MOD,"Mod Loader engine support is required for this game build.");
        return TRUE;
    }
    game=(uintptr_t)ml->game;
    __try {start();}
    __except(EXCEPTION_EXECUTE_HANDLER){
        InterlockedExchange(&soilOn,0);
        ml->Log(MOD,"Startup stopped after an unexpected layout or loader error.");
    }
    return TRUE;
}
