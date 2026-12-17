#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "modloader.h"
#include "pack_log.hpp"
#include "wheel_spread.hpp"
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>

namespace {
using namespace dt;
constexpr char MOD[]="DirtTownExperimentalPhysics";
const MLApi *ml;
// Follow this DLL, even when the game runs with a different working
// directory. Write each complete line in one append and allow live reads.
HANDLE diagnostics=INVALID_HANDLE_VALUE;
void openLog(HINSTANCE module){
    static wchar_t path[32768];
    constexpr wchar_t name[]=L"DirtTownExperimentalPhysics.log";
    DWORD n=GetModuleFileNameW(module,path,32768);
    if(n==0 || n>=32768)return;
    while(n && path[n-1]!=L'\\' && path[n-1]!=L'/')--n;
    if(!n || n+sizeof(name)/sizeof(*name)>32768)return;
    memcpy(path+n,name,sizeof name);
    diagnostics=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                            nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
}
void logLine(const char* format,...){
    char message[768],line[864];
    va_list args;
    va_start(args,format);
    int result=vsnprintf(message,sizeof message,format,args);
    va_end(args);
    if(result<0)return;
    message[sizeof message-1]=0;
    if(diagnostics!=INVALID_HANDLE_VALUE){
        SYSTEMTIME t{};
        GetLocalTime(&t);
        int count=snprintf(line,sizeof line,"%04u-%02u-%02u %02u:%02u:%02u.%03u [pid %lu] %s\r\n",
            unsigned(t.wYear),unsigned(t.wMonth),unsigned(t.wDay),unsigned(t.wHour),unsigned(t.wMinute),
            unsigned(t.wSecond),unsigned(t.wMilliseconds),GetCurrentProcessId(),message);
        DWORD written=0;
        if(count>0 && count<int(sizeof line) && WriteFile(diagnostics,line,DWORD(count),&written,nullptr)
           && written==DWORD(count))return;
    }
    // A read-only mod folder must not prevent the simulation from running.
    if(ml && ml->Log)ml->Log(MOD,"Local log unavailable. %s",message);
}
uintptr_t game;
soil::Layout dirt{};
soil::Settlement settling{};
soil::WheelSites wheelSites{};
soil::RestLayout restLayout{};
soil::tamp::Sites packSites{};
soil::tamp::Buckets buckets{};
soil::tamp::LogState packLog{};
bool packOn=false;
int previousRole=-1;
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
    __try {packSites=soil::tamp::locatePack(im,dirt,restLayout);}
    __except(EXCEPTION_EXECUTE_HANDLER){packSites={};}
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
            logLine("Dirt Physics offered %u real deposits to neighboring cells at tick %u.",n,parking.bank.site.tick);
        }
    } __except(EXCEPTION_EXECUTE_HANDLER){
        InterlockedExchange(&grainThread,0);
        InterlockedExchange(&grainsOn,0);
        logLine("Dirt Physics neighboring settlement stopped after an invalid request.");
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
bool spreadSeen=false,spreadReady=false,spreadSkipped=false,treadSpill=false,lowered=false;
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
            if(!spread.open(previous,dirt,settling,wheelSites,&parking.last())){
                if(!spreadSkipped){
                    spreadSkipped=true;
                    logLine("Dirt Physics wheel spread skipped at tick %u. Grid or tread rows unavailable. Retrying next tick.",previous.tick);
                }
                return result;
            }
            if(!spreadReady){
                spreadReady=true;
                logLine("Dirt Physics wheel spread active at tick %u, %u tread runs.",spread.site.tick,spread.used);
            }
        }
        if(spread.active && out->id==id && spread.site.tick==soil::fetch<uint32_t>(previous.world+dirt.tick))
            spread.redirect(*out,ground,y,(soil::Surface)(game+dirt.getCell),originalLookup,dampBanks);
    } __except(EXCEPTION_EXECUTE_HANDLER){
        clearSpread();
        InterlockedExchange(&wheelsOn,0);
        logLine("Dirt Physics wheel spread stopped after an invalid lookup.");
    }
    return result;
}
void wheelFlow(uintptr_t world,uint32_t id,float y,void* cell,void* state,float arg6,float amount,float arg8,void* direction){
    uint32_t selected=id;
    if(InterlockedCompareExchange(&wheelThread,0,0)==LONG(GetCurrentThreadId()))
        selected=spread.pending.take(world,id,y);
    ((soil::WheelFlow)oldWheelFlow)(world,selected,y,cell,state,arg6,amount,arg8,direction);
    if(selected!=id && (!spreadSeen || !treadSpill)){
        if(spread.under(id,true)){
            if(!treadSpill)logLine("Dirt Physics redirected a parked tread transfer at tick %u, cell %u to %u.",spread.site.tick,id,selected);
            treadSpill=true;
        }else if(!spreadSeen){
            spreadSeen=true;
            logLine("Dirt Physics redirected wheel soil off a peak at tick %u, cell %u to %u.",spread.site.tick,id,selected);
        }
    }
}
void soilFault(){
    clearSpread();
    InterlockedExchange(&grainThread,0);
    InterlockedExchange(&soilOn,0);
    parking.reset();
    logLine("Dirt Physics stopped after an invalid soil access.");
}
void undoSoil(){
    __try {parking.changes.undo();}
    __except(EXCEPTION_EXECUTE_HANDLER){soilFault();}
}
// The original tool pass has finished. Supply only the missing pressure
// before the parked support heights are sampled for this same tick.
void compactBuckets(uintptr_t world,int session,int player){
    if(!packOn)return;
    using namespace soil::tamp;
    __try {
        Api api{(soil::Surface)(game+dirt.getCell),(Pressure)(game+packSites.pressure),
                (Query)(game+packSites.linear),(Query)(game+packSites.angular),
                (Query)(game+packSites.center),(Remote)(game+packSites.remote),ml->Simulator,packSites.guestCoverage,
                packSites.frames};
        auto tick=soil::fetch<uint32_t>(world+dirt.tick);
        if(packLog.world!=world || tick<packLog.lastTick || tick-packLog.lastTick>1){
            packLog.flush(buckets,logLine);
            packLog.world=world;
        }
        buckets.tick(world,dirt,restLayout,api,session,player);
        packLog.update(buckets,logLine);
    } __except(EXCEPTION_EXECUTE_HANDLER){
        packOn=false;
        logLine("Dirt Physics bucket compaction stopped after an invalid input.");
    }
}
void beforeSoil(uintptr_t site,bool merge){
    if(merge)clearSpread();
    __try {
        int player=-1;
        int session=ml->Session(&player);
        int role=soil::owner(session,player)?session:2;
        if(previousRole!=role){
            previousRole=role;
            if(packLog.world)packLog.flush(buckets,logLine);
            if(buckets.last.world)buckets.reset();
            parking.reset();clearSpread();
            logLine("Physics role %s. Player %d.",role==0?"single player":role==1?"host":"guest or joining",player);
        }
        if(role==2){
            clearSpread();
            if(!guest)logLine("Dirt Physics passive on this client. The host owns the ground.");
            guest=true;
            return;
        }
        guest=false;
        if(merge){
            compactBuckets(site,session,player);
            if(!parking.prepare(site,dirt,(soil::Surface)(game+dirt.getCell),blend,dampBanks,settleBanks)){
                parking.release(site,dirt);
                if(!unavailable)logLine("Dirt Physics skipped an unverified grid or contact list.");
                unavailable=true;
                return;
            }
            if(InterlockedCompareExchange(&wheelsOn,0,0))
                InterlockedExchange(&wheelThread,LONG(GetCurrentThreadId()));
            if(!tracks && parking.last().rollers){
                tracks=true;
                logLine("Dirt Physics anchored tracks at tick %u. Rollers %u, total protected cells %u.",
                    parking.last().site.tick,parking.last().rollers,parking.last().held);
            }
            if(!pairedSeen && parking.last().paired){
                pairedSeen=true;
                logLine("Dirt Physics tread-only protection ready at tick %u. Tread edge coverage active.",parking.last().site.tick);
            }
            if(!lowered && parking.last().tightened){
                lowered=true;
                logLine("Dirt Physics lowered %u tread limits after ground settled at tick %u.",parking.last().tightened,parking.last().site.tick);
            }
            if(!exitSeen && parking.last().exits){
                exitSeen=true;
                logLine("Dirt Physics drive-off protection active at tick %u.",parking.last().site.tick);
            }
            if(!guarded && parking.last().held){
                guarded=true;
                logLine("Dirt Physics protecting %u stationary contact cells.",parking.last().held);
            }
        }else{
            bool loose=InterlockedCompareExchange(&grainsOn,0,0)!=0;
            parking.deposit(site,dirt,loose);
            if(loose && parking.bank.site.world)
                InterlockedExchange(&grainThread,LONG(GetCurrentThreadId()));
            if(!capped && parking.changes.count){
                capped=true;
                logLine("Dirt Physics applied parked limits during soil deposition.");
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
    logLine("Dirt Physics excavator rest stopped after an invalid physics input.");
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
        logLine("Dirt Physics steady excavator bucket load at tick %u.",bucketRest.lastTick);
    }
    if(!quietSeen && bucketRest.quiet){
        quietSeen=true;
        logLine("Dirt Physics skipped a sleeping excavator bucket push at tick %u.",bucketRest.lastTick);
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
            logLine("Dirt Physics off. Both soil hooks are required.");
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
        logLine("Dirt Physics four-sided ground settlement %s. Width from %s.",
                grains?"ready":(!blend || !settleBanks)?"off in settings":"unverified layout",
                dirt.wheelDefaults?"standard roller data when available":"roller estimate");
        bool wantSpread=blend && settleBanks && enabled("wheel spread");
        bool wheelOK=wantSpread && wheelSites.ready() &&
            install(wheelSites.flowSite,wheelSites.flow,wheelFlow,&oldWheelFlow) &&
            install(wheelSites.lookupSite,wheelSites.lookup,wheelLookup,&oldWheelLookup);
        InterlockedExchange(&wheelsOn,wheelOK?1:0);
        logLine("Dirt Physics wheel spread %s.",wheelOK?"ready":wantSpread?"unavailable on this layout":"off in settings");
        bool requested=enabled("excavator rest");
        bool ready=requested && restLayout.ready() &&
            install(restLayout.site,restLayout.push,reactionStep,&oldReaction);
        InterlockedExchange(&restOn,ready?1:0);
        logLine("Dirt Physics excavator rest %s.",
                ready?"ready":requested?"unavailable on this layout":"off in settings");
        bool wantPack=enabled("bucket compaction");
        packOn=wantPack && packSites.ready();
        logLine("Dirt Physics bucket compaction %s.",
                packOn?"ready":wantPack?"unavailable on this layout":"off in settings");
        if(packOn)logLine("Host guest bucket coverage %s.",packSites.guestCoverage && ml->Simulator?"ready":"unavailable");
        if(packOn)logLine("Bucket frame motion | excavator %s, loader %s.",
                         packSites.frames.excavator?"ready":"unavailable",packSites.frames.loader?"ready":"unavailable");
        InterlockedExchange(&soilOn,1);
        logLine("Dirt Physics ready. Single player and host, %u stationary ticks.",soil::stableTicks);
    } __except(EXCEPTION_EXECUTE_HANDLER){soilFault();}
}
void start(){
    logLine("v0.2.5 game %s. Loader %s.",ml->game_id?ml->game_id:"unknown",ml->loader_version?ml->loader_version:"unknown");
    if(!enabled("dirt physics")){
        logLine("Dirt Physics off in %s.ini.",MOD);
        return;
    }
    if(!ml->Session || !resolve()){
        logLine("Dirt Physics off. Session API unavailable or soil layout unverified. Check for another active soil mod.");
        return;
    }
    startSoil();
}
}
extern "C" BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_DETACH && diagnostics!=INVALID_HANDLE_VALUE){
        CloseHandle(diagnostics);
        diagnostics=INVALID_HANDLE_VALUE;
    }
    if(reason!=DLL_PROCESS_ATTACH)return TRUE;
    ml=MLBind();
    if(!ml || ml->version<5 || !ml->Log)return TRUE;
    openLog(module);
    if(!ml->engine || !ml->game || !ml->HookCall){
        logLine("Mod Loader engine support is required for this game build.");
        return TRUE;
    }
    game=(uintptr_t)ml->game;
    __try {start();}
    __except(EXCEPTION_EXECUTE_HANDLER){
        InterlockedExchange(&soilOn,0);
        logLine("Startup stopped after an unexpected layout or loader error.");
    }
    return TRUE;
}
