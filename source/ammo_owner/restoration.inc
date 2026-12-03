// SPDX-License-Identifier: GPL-3.0-or-later
// Bunker-only native restoration receipts. See restoration impact112,
// native095/096/098 ordering and native297160/295f00/297710 decompilations108.
namespace {
using AmmoRestoreFour112=void (*)(void*,void*,void*,void*);
AmmoRestoreFour112 originalAmmoRestoreFull112=nullptr,originalAmmoRestoreStored112=nullptr,
    originalAmmoRestoreEntity112=nullptr;
struct AmmoRestoreContext112 {
    uint64_t generation=0;
    uint64_t weaponGeneration=0;
    uintptr_t map=0,physics=0,native=0;
    unsigned kind=0;
};
thread_local const AmmoRestoreContext112* activeAmmoRestore112=nullptr;
std::atomic<unsigned> ammoRestoreReports112{0};

int nativeAmmoOwnerProfile112(void* owner)
{
    // Only the current native297710 argument is inspected, before callbacks.
    if(!owner)return -1;
    const auto length=field<size_t>(owner,0x130),capacity=field<size_t>(owner,0x138);
    if(length>127||capacity<length||capacity>1048576)return -1;
    const char* text=capacity<16?static_cast<const char*>(owner)+0x120:field<const char*>(owner,0x120);
    if(!text)return -1;
    const char* names[]{"entities/bunker_vr/ammunition/revolver_live.ent","entities/bunker_vr/ammunition/revolver_spent.ent",
        "entities/bunker_vr/ammunition/shotgun_live.ent","entities/bunker_vr/ammunition/shotgun_spent.ent"};
    for(int i=0;i<4;++i)if(std::strlen(names[i])==length&&!std::memcmp(text,names[i],length))return i;
    return -1;
}

bool resetNativeAmmoRestoredWorld112(const AmmoRestoreContext112& context)
{
    const auto thread=nativeAmmoOwnerThread108.load(std::memory_order_acquire);
    // No accepted record exists before the first source/restore admission.
    if(!thread)return true;
    if(thread!=GetCurrentThreadId()||physicsDepth||destructionDepth||!ammo::kernel::idle()){
        nativeAmmoTerminalThreadFault108.store(true,std::memory_order_release);return false;
    }
    const auto* found=nativeAmmoDomains100.find(context.physics);
    if(!found)return true;
    const auto key=*found;
    if(key.logical!=context.map||key.native!=context.native)return false;
    auto* world=reinterpret_cast<void*>(context.physics);
    nativeAmmoResources100.eachWorld(key,[&](const auto& row){
        auto* body=reinterpret_cast<void*>(row.factory.pending.bodyWrapper);
        if(row.handle&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))restoreCurrentAmmoMetric100(key,body);
    });
    // The original roots are still valid here, before native state replacement.
    // This retires old authority even when native keeps the same world address.
    retireNativeAmmoWorld100(world);
    return nativeAmmoOwnerReady100;
}

void ammoRestoreParent112(AmmoRestoreFour112 original,unsigned kind,void* a,void* b,void* c,void* map)
{
    AmmoRestoreContext112 context;context.kind=kind;context.map=reinterpret_cast<uintptr_t>(map);
    if(map){auto* world=field<void*>(map,0x378);
        if(world){context.physics=reinterpret_cast<uintptr_t>(world);context.native=field<uintptr_t>(world,0x240);}}
    context.weaponGeneration=beginWeaponRestore243(context.map,context.physics,context.native);
    bool accepted=context.map&&context.physics&&context.native&&resetNativeAmmoRestoredWorld112(context);
    if(accepted){context.generation=nativeAmmoRestoreReceipts112.begin(context.physics);accepted=context.generation!=0;}
    struct Scope {const AmmoRestoreContext112* previous;~Scope(){activeAmmoRestore112=previous;}} scope{activeAmmoRestore112};
    activeAmmoRestore112=&context;
    if(nativeAmmoObservationEnabled103()&&ammoRestoreReports112.fetch_add(1)<48)
        log("Native ammunition restore parent112: kind=%u generation=%llu accepted=%d producer=%lu ownerThread=%lu map=%p world=%p",
            kind,static_cast<unsigned long long>(context.generation),accepted,GetCurrentThreadId(),
            nativeAmmoOwnerThread108.load(),map,reinterpret_cast<void*>(context.physics));
    original(a,b,c,map);
}
void ammoRestoreFull112(void* a,void* b,void* c,void* map){ammoRestoreParent112(originalAmmoRestoreFull112,2,a,b,c,map);}
void ammoRestoreStored112(void* a,void* b,void* c,void* map){ammoRestoreParent112(originalAmmoRestoreStored112,1,a,b,c,map);}
void ammoRestoreEntity112(void* a,void* b,void* c,void* owner)
{
    const auto caller=reinterpret_cast<uintptr_t>(__builtin_return_address(0));
    const auto context=activeAmmoRestore112?*activeAmmoRestore112:AmmoRestoreContext112{};
    const bool expectedCaller=context.kind==1?(caller==imageBase+bvr::retail::stored_restore_return_one||caller==imageBase+bvr::retail::stored_restore_return_two):
        context.kind==2&&(caller==imageBase+bvr::retail::full_restore_return_one||caller==imageBase+bvr::retail::full_restore_return_two);
    const int profile=context.generation&&expectedCaller?nativeAmmoOwnerProfile112(owner):-1;
    const EntityIdentity id=profile>=0?copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140):EntityIdentity{};
    const unsigned weaponKind=context.weaponGeneration&&expectedCaller?weaponRestoreKind245(owner):3;
    const EntityIdentity weaponID=weaponKind<3?copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140):EntityIdentity{};
    originalAmmoRestoreEntity112(a,b,c,owner);
    // All post-call work is copied values. The callback can retire its entity.
    if(weaponKind<3)recordWeaponRestore243(context.weaponGeneration,context.map,context.physics,context.native,weaponID,weaponKind);
    if(profile<0||id.isInvalid())return;
    const bool accepted=nativeAmmoRestoreReceipts112.add(context.generation,context.map,context.physics,context.native,id,unsigned(profile));
    if(nativeAmmoObservationEnabled103()&&ammoRestoreReports112.fetch_add(1)<48)
        log("Native ammunition restored receipt112: profile=%d generation=%llu accepted=%d producer=%lu caller=%llx",
            profile,static_cast<unsigned long long>(context.generation),accepted,GetCurrentThreadId(),
            static_cast<unsigned long long>(caller-imageBase));
}

bool nativeAmmoCommitMarker112(void* owner)
{
    // Windows MSVC tString: heap-view pointer, reserved word,length,capacity.
    // Native189420 is a verified read-only scalar getter; it never owns/frees
    // this borrowed immutable name and never invokes an authored callback.
    static constexpr char text[]="BunkerVR_AmmoCommitted";
    struct Name {const char* data;uintptr_t unused;size_t length,capacity;};
    const Name name{text,0,sizeof(text)-1,sizeof(text)-1};
    return reinterpret_cast<int (*)(void*,const void*)>(imageBase+bvr::retail::entity_get_var_bool)(owner,&name)==1;
}
}

bool prepareNativeAmmoRestoration112()
{
    void* targets[]{reinterpret_cast<void*>(imageBase+bvr::retail::ammo_full_entity_restore),reinterpret_cast<void*>(imageBase+bvr::retail::ammo_stored_entity_restore),
        reinterpret_cast<void*>(imageBase+bvr::retail::ammo_restore_entity_components)};
    void* replacements[]{reinterpret_cast<void*>(ammoRestoreFull112),reinterpret_cast<void*>(ammoRestoreStored112),
        reinterpret_cast<void*>(ammoRestoreEntity112)};
    void** originals[]{reinterpret_cast<void**>(&originalAmmoRestoreFull112),reinterpret_cast<void**>(&originalAmmoRestoreStored112),
        reinterpret_cast<void**>(&originalAmmoRestoreEntity112)};
    for(unsigned i=0;i<3;++i)if(MH_CreateHook(targets[i],replacements[i],originals[i])!=MH_OK||MH_QueueEnableHook(targets[i])!=MH_OK)return false;
    return true;
}

bool refreshNativeRoundResource112(uint64_t epoch,void* world,void* body,void* owner,
    const EntityIdentity& ownerID,const EntityIdentity& bodyID)
{
    if(!nativeAmmoOwnerReady100||nativeAmmoTerminalThreadFault108.load(std::memory_order_acquire))return false;
    DWORD expected=0;
    if(!nativeAmmoOwnerThread108.compare_exchange_strong(expected,GetCurrentThreadId(),std::memory_order_acq_rel)&&expected!=GetCurrentThreadId())return false;
    ammo::WorldKey key;if(!currentAmmoWorld100(world,key))return false;
    auto* current=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&ownerID);
    if(!current||current!=owner||field<uint8_t>(current,0x610)||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||
       copyEntityIdentity(static_cast<unsigned char*>(body)+0x30)!=bodyID||field<void*>(body,0x128)!=world)return false;
    if(const auto* owned=nativeAmmoResources100.committed(key,ownerID)){
        const auto copy=*owned;
        if(copy.terminal)return false;
        if(copy.handle&&copy.factory.pending.body==bodyID&&copy.factory.pending.bodyWrapper==reinterpret_cast<uintptr_t>(body)){
            const auto* raw=field<void*>(body,0x2b8);
            return raw&&bodyData(raw)==body&&copy.factory.pending.rawBody==reinterpret_cast<uintptr_t>(raw)&&
                copy.factory.pending.root==reinterpret_cast<uintptr_t>(bodyCollision(raw));
        }
        NativeAmmoFactoryProof100 fresh;
        return captureNativeAmmoFactoryProof100(epoch,key,ownerID,bodyID,world,body,owner,fresh)&&nativeAmmoResources100.rebindCommitted(fresh);
    }
    if(!nativeAmmoCommitMarker112(current))return false;
    NativeAmmoRestoreReceipts100::Receipt receipt;
    for(unsigned profile:{0u,2u})if(nativeAmmoRestoreReceipts112.peek(key,ownerID,profile,receipt))break;
    if(!receipt.token)return false;
    NativeAmmoFactoryProof100 proof;
    if(!captureNativeAmmoFactoryProof100(epoch,key,ownerID,bodyID,world,body,owner,proof)||proof.pending.profile!=receipt.profile||
       !nativeAmmoResources100.publishAccepted(proof,ammo::Resource::SavedLive))return false;
    if(!nativeAmmoRestoreReceipts112.consume(receipt)){
        restoreCurrentAmmoMetric100(key,body);nativeAmmoResources100.retireOwner(key,ownerID);return false;
    }
    static unsigned reports=0;
    if(nativeAmmoObservationEnabled103()&&reports++<24)
        log("Native ammunition saved resource112: profile=%u generation=%llu world=%llu accepted=1 thread=%lu",
            receipt.profile,static_cast<unsigned long long>(receipt.generation),static_cast<unsigned long long>(key.serial),GetCurrentThreadId());
    return true;
}
