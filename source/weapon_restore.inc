// SPDX-License-Identifier: GPL-3.0-or-later
// Same engine-owner restoration hooks as ammunition, separate authority.
// Entries contain copied identities only, never a borrowed entity/body pointer.
namespace {
struct WeaponRestoreReceipt243 {
    uint64_t generation=0;
    uintptr_t map=0,world=0,native=0;
    EntityIdentity owner{};
    unsigned kind=2;
    bool shapesRebuilt=false,firstStepObserved=false;
};
WeaponRestoreReceipt243 weaponRestoreReceipts243[16]{};
uint64_t weaponRestoreGeneration243=0;
uintptr_t weaponRestoreMap326=0,weaponRestoreWorld326=0;
unsigned weaponRestoreReports243=0;

unsigned weaponRestoreKind245(void* owner) {
    const unsigned physical=physicalWeaponOwnerKind(owner);
    if(physical<2)return physical;
    if(!owner||field<uint8_t>(owner,0x610))return 3;
    constexpr char path[]="entities/bunker/gameplay/revolver/revolver_pickup_soldiers_hand.ent";
    const auto length=field<uint64_t>(owner,0x130),capacity=field<uint64_t>(owner,0x138);
    if(length!=sizeof(path)-1||capacity<length||capacity>1048576)return 3;
    const auto* file=field<const char*>(owner,0x120);
    return file&&!std::memcmp(file,path,sizeof(path)-1)?2:3;
}

void retireWeaponRestoreWorld243(void* world) {
    const auto key=reinterpret_cast<uintptr_t>(world);
    for(auto& receipt:weaponRestoreReceipts243)if(receipt.world==key)receipt={};
}

uint64_t beginWeaponRestore243(uintptr_t map,uintptr_t physics,uintptr_t native) {
    // scriptLifecycle is also an engine-owner-thread check. Never perform
    // Newton cleanup on a loader worker or during an outer physics traversal.
    if(!map||!physics||!native||!scriptLifecycle()||physicsDepth||destructionDepth||
       weaponRestoreGeneration243==UINT64_MAX)return 0;
    auto* world=reinterpret_cast<void*>(physics);
    for(const auto& a:weaponAssemblies)if(a.world==world){
        bool cleanupFailed=false;
        for(unsigned side=0;side<2;++side){
            const auto& hold=gameplayHolds[side];
            if(hold.body&&hold.world==physics&&hold.semantic.entityID==a.identity&&
               !releaseGameplayHold(side,__FILE__,__LINE__)){
                cleanupFailed=true;
            }
        }
        if(cleanupFailed){
            // Native deserialization will proceed even if a normal property
            // rollback failed. Never leave pre-restore motor/flag tickets to
            // query a reused wrapper after that overwrite. Retire VALUES only
            // for this exact assembly; the native child load restores saved
            // properties and reconstruction independently checks its result.
            for(unsigned side=0;side<2;++side){
                auto& hold=gameplayHolds[side];
                if(hold.body&&hold.world==physics&&hold.semantic.entityID==a.identity){
                    hold={};grabOwners.released(side);
                }
            }
            for(unsigned i=0;i<a.count;++i)
                heldBodies.retireBody(reinterpret_cast<uintptr_t>(a.bodies[i].wrapper),[](uint64_t ticket){
                    heldFlags.retire(ticket);heldGrips.retire(ticket);
                });
            heldForceAuthority.collect([](uint64_t ticket){return heldBodies.find(ticket)!=nullptr;});
            if(weaponRestoreReports243++<24)
                log("Weapon restore243 cleanup fault: exact assembly authority retired before native replacement");
        }
    }
    // Native same-world replacement can retain addresses and full IDs. Retire
    // old joints before it writes child state, not after pointer reuse.
    retireWeaponContact246(world,nullptr); // Drop copied filter eligibility before native overwrite.
    retireNativeWeaponAssembly(world,nullptr);
    retireWeaponRestoreWorld243(world);
    weaponRestoreMap326=map;weaponRestoreWorld326=physics;
    return ++weaponRestoreGeneration243;
}

void recordWeaponRestore243(uint64_t generation,uintptr_t map,uintptr_t world,
    uintptr_t native,const EntityIdentity& owner,unsigned kind) {
    if(!generation||!map||!world||!native||owner.isInvalid()||kind>2||!scriptLifecycle())return;
    WeaponRestoreReceipt243* empty=nullptr;
    for(auto& row:weaponRestoreReceipts243){
        if(row.generation&&row.world==world&&row.owner==owner)return;
        if(!row.generation&&!empty)empty=&row;
    }
    if(empty)*empty={generation,map,world,native,owner,kind};
    if(weaponRestoreReports243++<24)log("Weapon restore243 receipt: kind=%u generation=%llu accepted=%d ownerThread=%lu",
        kind,generation,empty!=nullptr,GetCurrentThreadId());
}

WeaponRestoreReceipt243* currentWeaponRestore243(uint64_t epoch,void* world,void* owner) {
    const auto* state=scriptLifecycle();
    if(!state||!epoch||state->epoch!=epoch||!scriptExecutionScope()||physicsDepth||destructionDepth||
       !world||!owner||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return nullptr;
    const auto id=copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140);
    if(id.isInvalid()||reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&id)!=owner||
       field<uint8_t>(owner,0x610))return nullptr;
    void* global=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    if(!global)return nullptr;
    void* map=field<void*>(global,0x3f8);
    if(!map){void* handler=field<void*>(global,0x178);if(handler)map=field<void*>(handler,0x258);}
    if(!map||field<void*>(map,0x378)!=world)return nullptr;
    const auto kind=weaponRestoreKind245(owner);
    for(auto& row:weaponRestoreReceipts243)if(row.generation&&!row.shapesRebuilt&&row.owner==id&&row.kind==kind&&
        row.map==reinterpret_cast<uintptr_t>(map)&&row.world==reinterpret_cast<uintptr_t>(world)&&
        row.native==field<uintptr_t>(world,0x240))return &row;
    return nullptr;
}

void observeWeaponRestoreStep243(void* world) {
    // A witness, never a substitute for a successful reconstruction. If the
    // native ordering differs from095, the frozen batch must fail this gate.
    // No world pause, forced final state or body mutation conceals that result.
    if(!scriptLifecycle()||physicsDepth||destructionDepth)return;
    for(auto& row:weaponRestoreReceipts243)if(row.generation&&row.world==reinterpret_cast<uintptr_t>(world)){
        if(!row.firstStepObserved&&weaponRestoreReports243++<24)
            log("Weapon restore243 first physics: kind=%u generation=%llu shapesRebuilt=%d",
                row.kind,row.generation,row.shapesRebuilt);
        row.firstStepObserved=true;
        if(row.shapesRebuilt)row={};
    }
}
}

uint64_t nativeGunRestoreSerial326(){
    if(!scriptLifecycle())return 0;
    void* map=weaponPickupCurrentMap();
    return map&&reinterpret_cast<uintptr_t>(map)==weaponRestoreMap326&&
        field<uintptr_t>(map,0x378)==weaponRestoreWorld326?weaponRestoreGeneration243:0;
}
uint64_t nativeWeaponRestorePending(uint64_t epoch,void* world,void* owner) {
    const auto* receipt=currentWeaponRestore243(epoch,world,owner);
    return receipt?receipt->generation:0;
}

bool restoreNativeWeaponCarrierShapes(uint64_t epoch,void* world,void* owner) {
    auto* receipt=currentWeaponRestore243(epoch,world,owner);
    if(!receipt)return false;
    const auto kind=receipt->kind;
    // The inherited script update made only the named bodies inactive. The
    // existing atomic constructor checks every exact part and retains all old
    // shapes until its motion-preserving assignment and joint creation finish.
    const bool rebuilt=kind==2?configureNativeSoldierGunShapes(epoch,world,owner):
        configureNativeWeaponCarrierShapes(epoch,world,owner,kind);
    if(rebuilt)receipt->shapesRebuilt=true;
    if(weaponRestoreReports243++<24)log("Weapon restore243 reconstruction: kind=%u rebuilt=%d epoch=%llu",kind,rebuilt,epoch);
    return rebuilt;
}
