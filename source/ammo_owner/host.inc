// SPDX-License-Identifier: GPL-3.0-or-later
// HPL owner-thread adapter. See integration impact100 and native ABI evidence100.
// Presentation epochs do not retire committed resources in cached map worlds.
void drainNativeAmmoWorldRetirements165();
namespace {
NativeAmmoWorldDomains100 nativeAmmoDomains100;
NativeAmmoResources100 nativeAmmoResources100;
NativeAmmoRestoreReceipts100 nativeAmmoRestoreReceipts112;
using AmmoSetShape100=void (*)(void*,void*);
AmmoSetShape100 originalAmmoSetShape100=nullptr;
bool nativeAmmoOwnerReady100=false;
unsigned nativeAmmoReports100=0;
using AmmoQueueEntity108=void (*)(void*,void*);
AmmoQueueEntity108 originalAmmoQueueEntity108=nullptr;
std::atomic<DWORD> nativeAmmoOwnerThread108{0};
std::atomic<bool> nativeAmmoTerminalThreadFault108{false};
bool nativeAmmoTerminalOff108=false;
void armPairObservation104(const ammo::WorldKey& key);
bool nativeAmmoObservationEnabled103()
{
    wchar_t option[4]{};
    for(const auto* name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_CASING_LANDING_PROBE"})
        if(GetEnvironmentVariableW(name,option,4)!=1||option[0]!=L'1')return false;
    return true;
}
void observeAmmoRetirement103(const ammo::WorldKey& key,void* body,const char* reason)
{
    if(!nativeAmmoObservationEnabled103())return;
    bool owned=false;
    nativeAmmoResources100.eachBody(key,reinterpret_cast<uintptr_t>(body),[&](const auto&){owned=true;});
    static unsigned reports=0;if(!owned||reports>=16)return;++reports;
    void* frames[6]{};const auto count=CaptureStackBackTrace(0,6,frames,nullptr);
    log("Native ammunition retirement observation: event=%u reason=%s world=%llu body=%p frames=%u",
        reports,reason,static_cast<unsigned long long>(key.serial),body,unsigned(count));
    for(unsigned i=0;i<count;++i){HMODULE module=nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(frames[i]),&module);
        log("Native ammunition retirement caller: event=%u frame=%u image=%d newton=%d rva=%llx",reports,i,
            reinterpret_cast<uintptr_t>(module)==imageBase,module==GetModuleHandleW(L"Newton.dll"),
            static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(frames[i])-reinterpret_cast<uintptr_t>(module)));
    }
}

bool currentAmmoWorld100(void* world,ammo::WorldKey& key)
{
    key={};
    if(!world||!physicsReady||physicsDepth||destructionDepth||!scriptExecutionScope())return false;
    // R20: a world retired off the owner thread is removed before any new
    // world (possibly at the same address) is observed.
    drainNativeAmmoWorldRetirements165();
    void* global=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    if(!global)return false;
    void* map=field<void*>(global,0x3f8);
    if(!map){void* handler=field<void*>(global,0x178);if(handler)map=field<void*>(handler,0x258);}
    // Compare to the currently supplied map before dereferencing the world.
    if(!map||field<void*>(map,0x378)!=world||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return false;
    void* raw=field<void*>(world,0x240);
    if(!raw||!nativeAmmoDomains100.observe(reinterpret_cast<uintptr_t>(map),
        reinterpret_cast<uintptr_t>(world),reinterpret_cast<uintptr_t>(raw),key))return false;
    return ammo::kernel::registerWorld(key);
}

void restoreCurrentAmmoMetric100(const ammo::WorldKey& key,void* currentBody)
{
    // Only called with a native callee's live body argument, before its
    // SetShape or destruction. Cached addresses are comparison keys only.
    if(!currentBody||field<void*>(currentBody,0x128)!=reinterpret_cast<void*>(key.physics))return;
    const auto id=copyEntityIdentity(static_cast<unsigned char*>(currentBody)+0x30);
    void* raw=field<void*>(currentBody,0x2b8);
    if(!raw||bodyData(raw)!=currentBody)return;
    void* root=const_cast<void*>(bodyCollision(raw));
    nativeAmmoResources100.eachBody(key,reinterpret_cast<uintptr_t>(currentBody),[&](const auto& row){
        const auto& proof=row.factory.pending;
        if(proof.body!=id||proof.rawBody!=reinterpret_cast<uintptr_t>(raw)||
           proof.root!=reinterpret_cast<uintptr_t>(root)||!root)return;
        // The unique body's old clone is still valid at this boundary.
        if(row.resource!=ammo::Resource::Pending&&field<float>(root,0x74)==proof.metric.corrected)
            std::memcpy(static_cast<unsigned char*>(root)+0x74,&proof.metric.original,4);
    });
}

void ammoSetShape100(void* body,void* shape)
{
    // Retire fine-contact keys before the native setter can release userdata.
    retireFineCylinderBody118(nullptr,body,true);
    retirePumpContactBody129(nullptr,body,true);
    retireCylinderHandContact167(nullptr,body,true);
    retireShotgunRoundContact157(nullptr,body,true);
    // Native7449c0 releases the old shape before assigning the new one,
    // including same-shape calls. Never inspect that old shape afterward.
    if(body){void* world=field<void*>(body,0x128);
        if(const auto* found=nativeAmmoDomains100.find(reinterpret_cast<uintptr_t>(world))){
            const auto key=*found;
            observeAmmoRetirement103(key,body,"SetShape");
            restoreCurrentAmmoMetric100(key,body);
            if(!nativeAmmoResources100.retireBody(key,reinterpret_cast<uintptr_t>(body))){
                nativeAmmoOwnerReady100=false;
                if(log)log("Native ammunition retirement failed before SetShape; new grants disabled");
            }
        }
    }
    originalAmmoSetShape100(body,shape);
}
void ammoQueueEntity108(void* map,void* owner)
{
    //21cb30's caller supplies a live entity/map. Copy values before the
    // original; never dereference the old entity after native code returns.
    const DWORD thread=nativeAmmoOwnerThread108.load(std::memory_order_acquire);
    if(!thread){originalAmmoQueueEntity108(map,owner);return;}
    if(thread!=GetCurrentThreadId()){
        // R20: report this (previously silent) grant shutdown, bounded.
        if(!nativeAmmoTerminalThreadFault108.exchange(true,std::memory_order_acq_rel)&&log)
            log("Native ammunition terminal queue off the owner thread: thread=%lu owner=%lu; new grants disabled",
                GetCurrentThreadId(),thread);
        originalAmmoQueueEntity108(map,owner);return;
    }
    ammo::WorldKey key;EntityIdentity ownerID{};void* world=nullptr;
    if(map&&owner){
        world=field<void*>(map,0x378);
        const auto* found=nativeAmmoDomains100.find(reinterpret_cast<uintptr_t>(world));
        if(found&&found->logical==reinterpret_cast<uintptr_t>(map)){
            key=*found;ownerID=copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140);
        }
    }
    originalAmmoQueueEntity108(map,owner);
    if(!key.valid()||ownerID.isInvalid())return;
    const unsigned before=nativeAmmoResources100.countOwner(key,ownerID);
    if(!before)return;
    if(!nativeAmmoTerminalOff108)nativeAmmoResources100.markTerminal(key,ownerID);
    // Collision callbacks can queue deletion while an actual update token is
    // active. Mark only then; the outer world boundary drains it after Newton.
    if(!physicsDepth&&!destructionDepth)flushTerminalNativeAmmo108(world);
    static unsigned reports=0;
    if(nativeAmmoObservationEnabled103()&&reports++<24)
        log("Native ammunition terminal owner108: off=%d world=%llu before=%u remaining=%u physicsDepth=%u thread=%lu",
            nativeAmmoTerminalOff108,static_cast<unsigned long long>(key.serial),before,
            nativeAmmoResources100.countOwner(key,ownerID),physicsDepth,thread);
}
}

void flushTerminalNativeAmmo108(void* world)
{
    if(!world||physicsDepth||destructionDepth||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId()||!ammo::kernel::idle())return;
    drainNativeAmmoWorldRetirements165();
    const auto* found=nativeAmmoDomains100.find(reinterpret_cast<uintptr_t>(world));
    if(!found)return;const auto key=*found;
    nativeAmmoResources100.eachTerminal(key,[&](const auto& row){
        // Membership is established by the live world's list before querying
        // a cached address. Full body/raw/root identities are checked again
        // by restoreCurrentAmmoMetric100. A missing body requires no query.
        auto* body=reinterpret_cast<void*>(row.factory.pending.bodyWrapper);
        if(row.handle&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))restoreCurrentAmmoMetric100(key,body);
        if(!nativeAmmoResources100.retireOwner(key,row.factory.pending.owner)){
            nativeAmmoOwnerReady100=false;
            static unsigned reports=0;
            if(log&&reports++<4)log("Native ammunition terminal retirement deferred; new grants disabled");
        }
    });
}

// R33 (loose_ammo_pairs.h): the committed live ammunition bodies of this world,
// published on the owner thread before each Newton step for the overlap filter.
// Anything uncertain publishes nothing (the filter is then off for that step,
// native collision unchanged); a stale list never outlives the step.
void publishLooseAmmoBodies248(void* world)
{
    if(!world||physicsDepth||destructionDepth||!nativeAmmoOwnerReady100||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId()||!ammo::kernel::idle()){
        looseAmmoBodies248.clear();return;
    }
    const auto* found=nativeAmmoDomains100.find(reinterpret_cast<uintptr_t>(world));
    if(!found){looseAmmoBodies248.clear();return;}
    uintptr_t bodies[LooseAmmoBodies::capacity+1];unsigned char kinds[LooseAmmoBodies::capacity+1];unsigned count=0,total=0;
    nativeAmmoResources100.eachWorld(*found,[&](const auto& row){
        if(row.terminal||!row.handle||row.resource==ammo::Resource::Pending)return;
        const auto wrapper=row.factory.pending.bodyWrapper;
        if(!wrapper||!worldContains(world,0x20,wrapper))return;
        // R37 debug 2d: the kind from the authored profile (0/1 revolver, 2/3 shotgun; even = live).
        const unsigned profile=unsigned(row.factory.pending.profile);
        ++total;if(count<LooseAmmoBodies::capacity){kinds[count]=static_cast<unsigned char>(profile<4?profile/2:2);bodies[count++]=wrapper;}
    });
    looseAmmoBodies248.publish(reinterpret_cast<uintptr_t>(world),bodies,total,kinds);
    // Bounded: one line per 10 s at most while pairs are being skipped (40 lines).
    static LONG64 reported=0;static uint64_t lastReport=0;static unsigned reports=0;
    const auto skipped=looseAmmoSkippedPairs248;const auto now=GetTickCount64();
    if(log&&skipped!=reported&&now-lastReport>=10000&&reports<40){
        ++reports;lastReport=now;reported=skipped;
        log("Loose ammunition pair filter: bodies=%u skippedPairs=%lld",count,static_cast<long long>(skipped));
    }
    static unsigned overflowReports=0;
    if(looseAmmoBodies248.overflow()&&log&&overflowReports++<4)
        log("Loose ammunition pair filter: %u bodies beyond the %u filtered",looseAmmoBodies248.overflow(),LooseAmmoBodies::capacity);
}

void retireNativeAmmoBody100(void* world,void* body)
{
    const auto* found=nativeAmmoDomains100.find(reinterpret_cast<uintptr_t>(world));
    if(!found)return;
    const auto key=*found;
    observeAmmoRetirement103(key,body,"DestroyBody");
    restoreCurrentAmmoMetric100(key,body);
    if(!nativeAmmoResources100.retireBody(key,reinterpret_cast<uintptr_t>(body))){
        nativeAmmoOwnerReady100=false;
        if(log)log("Native ammunition retirement failed before DestroyBody; new grants disabled");
    }
}

// R20 (user trench session, 1233): Bunker can destroy a departing map's physics
// world on a loading thread (trenches -> no_mans_land: teardown on t32144). The
// ammunition kernel is owner-thread only (ownerIdle), so retirement there
// returned Busy and permanently disabled every ammunition grant (shoulder
// rounds/shells) for the rest of the session. Off the owner thread only the
// dying world's identity (physics wrapper and its Newton world) is recorded;
// nothing shared is read. The owner thread retires it at its next idle point.
// A recorded identity whose address was meanwhile reused by a different world
// (other Newton world) is dropped; a busy kernel leaves it queued.
struct PendingAmmoWorld165 {uintptr_t physics=0,native=0;};
SRWLOCK nativeAmmoPendingLock165=SRWLOCK_INIT;
PendingAmmoWorld165 nativeAmmoPending165[16];
std::atomic<unsigned> nativeAmmoPendingCount165{0};
void retireNativeAmmoDomain165(uintptr_t physics,uintptr_t native)
{
    const auto* found=nativeAmmoDomains100.find(physics);
    if(!found||(native&&found->native!=native))return;
    ammo::WorldKey key;
    if(!nativeAmmoDomains100.retire(physics,key))return;
    if(!nativeAmmoResources100.retireWorld(key)){
        nativeAmmoOwnerReady100=false;
        if(log)log("Native ammunition world retirement failed; new grants disabled");
    }
}
// Owner thread, outside Newton update, kernel idle. Returns at once otherwise.
void drainNativeAmmoWorldRetirements165()
{
    if(!nativeAmmoPendingCount165.load(std::memory_order_acquire)||physicsDepth||destructionDepth)return;
    DWORD owner=static_cast<DWORD>(ammo::kernel::ownerThreadId());
    if(!owner)owner=nativeAmmoOwnerThread108.load(std::memory_order_acquire);
    if(owner!=GetCurrentThreadId()||!ammo::kernel::idle())return;
    PendingAmmoWorld165 local[16];unsigned count=0;
    AcquireSRWLockExclusive(&nativeAmmoPendingLock165);
    count=nativeAmmoPendingCount165.load(std::memory_order_relaxed);
    for(unsigned i=0;i<count;++i)local[i]=nativeAmmoPending165[i];
    nativeAmmoPendingCount165.store(0,std::memory_order_release);
    ReleaseSRWLockExclusive(&nativeAmmoPendingLock165);
    for(unsigned i=0;i<count;++i){
        retireNativeAmmoDomain165(local[i].physics,local[i].native);
        if(log){static unsigned reports=0;if(reports++<8)log("Native ammunition world retirement deferred and completed: world=%p",reinterpret_cast<void*>(local[i].physics));}
    }
}
void retireNativeAmmoWorld100(void* world)
{
    loadingClockRetire165(world);
    nativeAmmoRestoreReceipts112.retire(reinterpret_cast<uintptr_t>(world));
    // World retirement is value-only. Bulk native destruction owns its roots;
    // querying retired bodies here would violate that ownership contract.
    // The kernel's world owner (set at its first world registration) is the
    // authority; the adapter's grant owner may not be set yet.
    DWORD owner=static_cast<DWORD>(ammo::kernel::ownerThreadId());
    if(!owner)owner=nativeAmmoOwnerThread108.load(std::memory_order_acquire);
    if(owner&&owner!=GetCurrentThreadId()){
        // The world is still valid inside its own teardown on this thread.
        const PendingAmmoWorld165 entry{reinterpret_cast<uintptr_t>(world),reinterpret_cast<uintptr_t>(field<void*>(world,0x240))};
        bool queued=false;
        AcquireSRWLockExclusive(&nativeAmmoPendingLock165);
        const unsigned count=nativeAmmoPendingCount165.load(std::memory_order_relaxed);
        if(count<16){nativeAmmoPending165[count]=entry;nativeAmmoPendingCount165.store(count+1,std::memory_order_release);queued=true;}
        ReleaseSRWLockExclusive(&nativeAmmoPendingLock165);
        if(!queued){
            nativeAmmoOwnerReady100=false;
            if(log)log("Native ammunition world retirement queue full; new grants disabled");
        }
        return;
    }
    drainNativeAmmoWorldRetirements165();
    retireNativeAmmoDomain165(reinterpret_cast<uintptr_t>(world),0);
}

bool prepareNativeAmmoOwnerHooks100()
{
    if(!ammo::kernel::initialize())return false;
    NewtonHandJoint::setDriveConditioner(ammo::kernel::conditionHandDrive);
    auto* target=reinterpret_cast<void*>(imageBase+bvr::retail::physics_body_set_shape);
    // Full executable/profile identity is checked before this startup gate;
    // target prologue is additionally fingerprinted by the existing profile.
    if(MH_CreateHook(target,reinterpret_cast<void*>(ammoSetShape100),
        reinterpret_cast<void**>(&originalAmmoSetShape100))!=MH_OK||MH_QueueEnableHook(target)!=MH_OK)return false;
    nativeAmmoOwnerReady100=true;
    auto* queue=reinterpret_cast<void*>(imageBase+bvr::retail::map_queue_entity_destruction_entry);
    if(MH_CreateHook(queue,reinterpret_cast<void*>(ammoQueueEntity108),
        reinterpret_cast<void**>(&originalAmmoQueueEntity108))!=MH_OK||MH_QueueEnableHook(queue)!=MH_OK){nativeAmmoOwnerReady100=false;return false;}
    wchar_t option[4]{};
    nativeAmmoTerminalOff108=GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)==1&&option[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_AMMO_TERMINAL_OFF",option,4)==1&&option[0]==L'1';
    if(!prepareNativeAmmoRestoration112()){nativeAmmoOwnerReady100=false;return false;}
    return true;
}

uint64_t prepareNativeRoundResource100(uint64_t epoch,unsigned side,uint64_t source,uint64_t held,
    void* world,void* body,void* owner,const EntityIdentity& ownerID,const EntityIdentity& bodyID)
{
    if(!nativeAmmoOwnerReady100||nativeAmmoTerminalThreadFault108.load(std::memory_order_acquire))return 0;
    ammo::WorldKey key;
    if(!currentAmmoWorld100(world,key))return 0;
    NativeAmmoFactoryProof100 proof;
    if(!captureNativeAmmoFactoryProof100(epoch,key,ownerID,bodyID,world,body,owner,proof)||
       proof.pending.profile>2||(proof.pending.profile&1))return 0;
    DWORD expected=0;
    if(!nativeAmmoOwnerThread108.compare_exchange_strong(expected,GetCurrentThreadId(),std::memory_order_acq_rel)&&
       expected!=GetCurrentThreadId())return 0;
    const auto permit=nativeAmmoResources100.prepare(epoch,side,source,held,proof);
    if(nativeAmmoReports100<16){++nativeAmmoReports100;
        log("Native ammunition resource prepared: epoch=%llu world=%llu side=%u profile=%u accepted=%d",
            static_cast<unsigned long long>(epoch),static_cast<unsigned long long>(key.serial),
            side,proof.pending.profile,permit!=0);}
    return permit;
}

bool commitPreparedNativeRoundResource100(uint64_t epoch,uint64_t permit)
{
    // Called only inside the exact-stack tentative debit. No callbacks,
    // hand/input changes, allocation or late tracking revalidation here.
    return nativeAmmoOwnerReady100&&nativeAmmoResources100.commit(epoch,permit,ammo::Resource::DebitedLive);
}

uint64_t prepareNativeEjectedRound113(uint64_t epoch,const EntityIdentity& weapon,unsigned profile,
    void* world,void* body,void* owner,const EntityIdentity& ownerID,const EntityIdentity& bodyID)
{
    if(!nativeAmmoOwnerReady100||profile>3||profile==0||weapon.isInvalid()||
       nativeAmmoTerminalThreadFault108.load(std::memory_order_acquire))return 0;
    ammo::WorldKey key;NativeAmmoFactoryProof100 proof;
    if(!currentAmmoWorld100(world,key)||!captureNativeAmmoFactoryProof100(epoch,key,ownerID,bodyID,world,body,owner,proof)||
       proof.pending.profile!=profile)return 0;
    auto* producer=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&weapon);
    if(!producer||field<uint8_t>(producer,0x610))return 0;
    DWORD expected=0;
    if(!nativeAmmoOwnerThread108.compare_exchange_strong(expected,GetCurrentThreadId(),std::memory_order_acq_rel)&&
       expected!=GetCurrentThreadId())return 0;
    const auto permit=nativeAmmoResources100.prepareEjection(epoch,weapon,proof);
    if(nativeAmmoReports100++<48)log("Native ammunition ejection prepared113: world=%llu profile=%u accepted=%d",
        static_cast<unsigned long long>(key.serial),profile,permit!=0);
    return permit;
}
bool commitNativeEjectedRound113(uint64_t epoch,uint64_t permit,const EntityIdentity& weapon)
{
    // Producer primitive assignment immediately precedes this call. No late
    // tracking read, allocation, native callback or world query at commit.
    return nativeAmmoOwnerReady100&&nativeAmmoResources100.commitEjection(epoch,permit,weapon);
}

void finishNativeRoundResourceScope100(uint64_t scope)
{
    if(!scope||!nativeAmmoOwnerReady100)return;
    if(!nativeAmmoResources100.cancelScope(scope)){
        nativeAmmoOwnerReady100=false;
        if(log)log("Native ammunition pending-scope cancellation failed; new grants disabled");
    }
}

int observeCommittedNativeAmmo103(void* world,void* body,const void* raw,const void* root,int shapeKind)
{
    // Caller established current native map/world membership and raw userdata.
    // Saved keys select a row; fresh native IDs/resolution establish liveness.
    const auto* domain=nativeAmmoDomains100.find(reinterpret_cast<uintptr_t>(world));
    if(!domain)return -1;
    const auto key=*domain;
    const auto bodyID=copyEntityIdentity(static_cast<unsigned char*>(body)+0x30);
    int profile=-1,hint=-1;bool logical=false,physical=false,bodyMatches=false,rawMatches=false,rootMatches=false,ownerLive=false;
    nativeAmmoResources100.eachLogicalBody(key,reinterpret_cast<uintptr_t>(body),[&](const auto& borrowed){
        const auto row=borrowed;const auto& p=row.factory.pending;
        logical=true;physical=bool(row.handle);hint=int(p.profile);bodyMatches=p.body==bodyID;
        rawMatches=p.rawBody==reinterpret_cast<uintptr_t>(raw);rootMatches=p.root==reinterpret_cast<uintptr_t>(root);
        auto* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&p.owner);
        ownerLive=owner&&reinterpret_cast<uintptr_t>(owner)==p.ownerWrapper&&!field<uint8_t>(owner,0x610);
        if(row.resource!=ammo::Resource::Pending&&physical&&bodyMatches&&rawMatches&&rootMatches&&ownerLive)profile=int(p.profile);
    });
    if(profile>=0)armPairObservation104(key);
    struct Counter {ammo::WorldKey key{};EntityIdentity body{};unsigned calls=0,reports=0;};
    static Counter counter;
    if(!(counter.key==key)||counter.body!=bodyID)counter={key,bodyID,0,0};
    if(++counter.calls%8!=1||counter.reports>=96)return profile;
    ammo::kernel::Diagnostics values;
    const bool readable=ammo::kernel::diagnostics(key,reinterpret_cast<uintptr_t>(raw),reinterpret_cast<uintptr_t>(root),values);
    ++counter.reports;
    const auto ccd=procedure<int (*)(const void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetContinuousCollisionMode");
    std::ostringstream data;data<<std::setprecision(9);
    data<<"{\"sample\":"<<counter.reports<<",\"world\":"<<key.serial<<",\"profile\":"<<profile
        <<",\"profileHint\":"<<hint<<",\"shapeKind\":"<<shapeKind<<",\"logical\":"<<logical<<",\"physical\":"<<physical
        <<",\"bodyMatches\":"<<bodyMatches<<",\"rawMatches\":"<<rawMatches<<",\"rootMatches\":"<<rootMatches
        <<",\"ownerLive\":"<<ownerLive<<",\"readable\":"<<readable
        <<",\"found\":"<<values.found<<",\"resource\":"<<values.resource<<",\"worldActive\":"<<values.worldActive
        <<",\"ccd\":"<<(ccd?ccd(raw):-1)<<",\"metric\":"<<field<float>(const_cast<void*>(root),0x74);
    const auto append=[&](const char* name,const auto& array){data<<",\""<<name<<"\":[";
        for(unsigned i=0;i<sizeof(array)/sizeof(array[0]);++i){if(i)data<<',';data<<array[i];}data<<']';};
    append("updates",values.updates);append("sourceScopes",values.sourceScopes);append("permission",values.permission);
    append("staticSupport",values.staticSupport);append("clock",values.clock);append("requested",values.requested);
    append("neighborhood",values.neighborhood);append("angular",values.angular);append("handDrive",values.handDrive);data<<'}';
    log("Native ammunition kernel observation: %s",data.str().c_str());
    return profile;
}
