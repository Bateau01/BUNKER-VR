// SPDX-License-Identifier: GPL-3.0-or-later
// Candidate exact-c214 kernel. The HPL owner adapter is a separate integration.
#include "native_ammo_kernel.h"
namespace bvr {void reportShellPlanes(unsigned,unsigned);bool isFreeSolverHand(const void*);unsigned freeHandWeaponPart(const void*);void reportCylinderHand(unsigned,unsigned,unsigned,unsigned);}
namespace bvr {void reportGunAmmo787(unsigned,unsigned,unsigned);}
#include "../swept_angular_padding790.h"
namespace bvr {void reportAngular790(unsigned,unsigned,unsigned,unsigned,unsigned);}
#include "../supported_hand_drive.h"
#include "../win_util.h"
#include <windows.h>
#include <MinHook.h>
#include <cstring>
#include <atomic>
#include <vector>
#include <optional>
#include "verified_targets.inc"
namespace bvr {void traceCylinderBounds419(unsigned,unsigned,unsigned,unsigned,unsigned); void traceCylinderAdmission415(unsigned); void* revolverCylinderPeer413(const void*); bool gunNarrowTrace412(); void traceWeaponCompoundDiagnostic246(const void*,bool,unsigned=0,unsigned=0,unsigned=0,unsigned=0,unsigned=0); bool gunCompoundDiagnostic309(const void*); void reportGunLeaf309(const void*,unsigned,unsigned,unsigned,unsigned,const unsigned*,unsigned,uintptr_t,unsigned,unsigned);}
namespace bvr {void reportGunNegative320(uint64_t);}
namespace bvr {void reportGunTransform693(const void*,const float*,const float*);}
namespace bvr {bool offeredGunCompound694(const void*);}
namespace bvr {bool slideWithdrawalRoot(const void*);bool separatingSlideLeaf(const void*,const void*,const void*,const void*);}
namespace kernelHooks {
void* targets[64]{};unsigned used=0;
MH_STATUS create(void* target,void* replacement,void** original){
    if(!target||used==64)return MH_ERROR_MEMORY_ALLOC;
    if(!verified(target))return MH_ERROR_UNSUPPORTED_FUNCTION;
    const auto result=MH_CreateHook(target,replacement,original);
    if(result==MH_OK)targets[used++]=target;return result;
}
MH_STATUS enable(void* target){
    for(unsigned i=0;i<used;++i)if(targets[i]==target){const auto result=MH_EnableHook(target);return result==MH_ERROR_ENABLED?MH_OK:result;}
    return MH_ERROR_NOT_CREATED;
}
void clear(){while(used){auto* target=targets[--used];MH_DisableHook(target);MH_RemoveHook(target);targets[used]=nullptr;}}
}
// The extracted algorithms can create/enable only tracked individual hooks.
// They cannot disable unrelated hooks or uninitialize the shared MinHook state.
#define MH_CreateHook kernelHooks::create
#define MH_EnableHook kernelHooks::enable
#include "fine_timing_123.inc"
#include "ccd_read_api_124.inc"
#include "contact_core.inc"
#include "separation_guard.inc"
#include "requested_steps.inc"
#include "angular_selection.inc"
#include "angular_admission.inc"
#include "mesh_motion.inc"
#include "static_support.inc"
#include "low_motion.inc"
#include "compound_coordination.inc"
#include "pair_observation.inc"
#include "hand_drive.inc"

namespace {
bool installed=false;
bool ownerIdle(){return installed&&ownedRegistry::ownerThread==GetCurrentThreadId()&&!ownedRegistry::token.load(std::memory_order_acquire)&&!activePairQueries.load(std::memory_order_acquire);}
bool sameProof(const bvr::ammo::Lease& a,const bvr::ammo::Lease& b){
    return a.world==b.world&&a.owner==b.owner&&a.body==b.body&&a.ownerWrapper==b.ownerWrapper&&
        a.bodyWrapper==b.bodyWrapper&&a.rawBody==b.rawBody&&a.root==b.root&&a.children==b.children&&
        a.childCount==b.childCount&&a.profile==b.profile&&a.provenance==b.provenance&&
        a.metric.factory==b.metric.factory&&a.metric.clone==b.metric.clone&&
        a.metric.original==b.metric.original&&a.metric.corrected==b.metric.corrected&&a.resourceRevision==b.resourceRevision;
}
ownedRegistry::Metadata* metadata(const bvr::ammo::Handle& h){
    for(auto& m:ownedRegistry::metadata)if(m.handle.serial==h.serial&&m.handle.world==h.world&&m.handle.owner==h.owner&&
        m.handle.body==h.body&&m.handle.ownerWrapper==h.ownerWrapper&&m.handle.bodyWrapper==h.bodyWrapper&&
        m.handle.rawBody==h.rawBody&&m.handle.root==h.root)return &m;
    return nullptr;
}
bool currentBody(const bvr::ammo::Lease& current){
    // Caller already established fresh native HPL membership/full IDs. These
    // current-body public queries check the supplied factory clone contract;
    // no query is used to establish liveness from a retained pointer.
    const auto module=GetModuleHandleW(L"Newton.dll");using Get=void* (*)(const void*);
    const auto shape=symbol<Get>(module,"NewtonBodyGetCollision"),world=symbol<Get>(module,"NewtonBodyGetWorld");
    return shape&&world&&shape(reinterpret_cast<void*>(current.rawBody))==reinterpret_cast<void*>(current.root)&&
        world(reinterpret_cast<void*>(current.rawBody))==reinterpret_cast<void*>(current.world.native);
}
bool installCore(unsigned char* module){
    struct Hook {uintptr_t rva;void* replacement;void** original;};
    const Hook hooks[]{
        {0x9ac20,reinterpret_cast<void*>(ownedDiscrete::query),reinterpret_cast<void**>(&ownedDiscrete::original)},
        {0x8ed90,reinterpret_cast<void*>(simdSeparate),reinterpret_cast<void**>(&separateSimd)},
        {0x882b0,reinterpret_cast<void*>(scalarGenerate),reinterpret_cast<void**>(&generateScalar)},
        {0x87420,reinterpret_cast<void*>(simdGenerate),reinterpret_cast<void**>(&generateSimd)},
        {0x69c50,reinterpret_cast<void*>(rectify),reinterpret_cast<void**>(&rectifyOriginal)},
        {0x3b560,reinterpret_cast<void*>(prune),reinterpret_cast<void**>(&pruneOriginal)},
        {0x97d20,reinterpret_cast<void*>(finalContacts),reinterpret_cast<void**>(&finalOriginal)},
        {0x3c7a0,reinterpret_cast<void*>(validateCache),reinterpret_cast<void**>(&cacheOriginal)},
        {0x6dd50,reinterpret_cast<void*>(nativeDerivative),reinterpret_cast<void**>(&derivativeOriginal)},
        {0x6e410,reinterpret_cast<void*>(nativeScalarAcceleration),reinterpret_cast<void**>(&accelerationScalarOriginal)},
        {0x6e200,reinterpret_cast<void*>(nativeSimdAcceleration),reinterpret_cast<void**>(&accelerationSimdOriginal)},
        {0x944a0,reinterpret_cast<void*>(scalarContinuous),reinterpret_cast<void**>(&continuousScalarOriginal)},
        {0x93af0,reinterpret_cast<void*>(simdContinuous),reinterpret_cast<void**>(&continuousSimdOriginal)},
        {0x6a630,reinterpret_cast<void*>(scalarSection),reinterpret_cast<void**>(&sectionScalarOriginal)},
        {0x6a000,reinterpret_cast<void*>(simdSection),reinterpret_cast<void**>(&sectionSimdOriginal)},
        {0x9ca50,reinterpret_cast<void*>(observeScalarPair),reinterpret_cast<void**>(&pairScalarOriginal)},
        {0x9c1e0,reinterpret_cast<void*>(observeSimdPair),reinterpret_cast<void**>(&pairSimdOriginal)},
        {0x98ef0,reinterpret_cast<void*>(observeScalarConvex),reinterpret_cast<void**>(&convexScalarOriginal)},
        {0x98790,reinterpret_cast<void*>(observeSimdConvex),reinterpret_cast<void**>(&convexSimdOriginal)},
        // 2026-11-10: bounded degenerate simplex search (separation_guard.inc).
        {0x8a750,reinterpret_cast<void*>(separationGuard::search),reinterpret_cast<void**>(&separationGuard::searchOriginal)},
        {0x83980,reinterpret_cast<void*>(separationGuard::support),reinterpret_cast<void**>(&separationGuard::supportOriginal)}};
    for(const auto& h:hooks)if(MH_CreateHook(module+h.rva,h.replacement,h.original)!=MH_OK)return false;
    const auto handle=reinterpret_cast<HMODULE>(module);
    updateSimdOriginal=reinterpret_cast<PlaneUpdate>(module+0x8d870);
    if(!constraints.configure(freshDepthDerivative,accelerationScalarOriginal,accelerationSimdOriginal,
        symbol<bvr::NativeAmmoConstraints::Body>(handle,"NewtonJointGetBody0"),symbol<bvr::NativeAmmoConstraints::Body>(handle,"NewtonJointGetBody1"),
        symbol<bvr::NativeAmmoConstraints::Motion>(handle,"NewtonBodyGetVelocity"),symbol<bvr::NativeAmmoConstraints::Motion>(handle,"NewtonBodyGetOmega"))||
        !freshContactDepth::configure(handle))return false;
    for(const auto& h:hooks)if(MH_EnableHook(module+h.rva)!=MH_OK)return false;
    return true;
}
}
namespace bvr::ammo::kernel {
unsigned long ownerThreadId(){return ownedRegistry::ownerThread;}
bool isLooseLiveRound(uintptr_t physicsWorld,uintptr_t wrapper,uintptr_t raw,uintptr_t root){
    if(!physicsWorld||!wrapper||!raw||!root)return false;
    const auto matches=[&](const Lease& lease){
        return lease.world.physics==physicsWorld&&lease.bodyWrapper==wrapper&&
            lease.rawBody==raw&&lease.root==root&&lease.eligible()&&!(lease.profile&1);
    };
    const auto update=ownedRegistry::token.load(std::memory_order_acquire);
    if(update){
        ownedRegistry::Registry::Read view(ownedRegistry::registry,update);
        const auto* lease=view?view.body(raw,root):nullptr;
        return lease&&matches(*lease);
    }
    if(!ownerIdle())return false;
    for(const auto& record:ownedRegistry::metadata)
        if(record.handle&&matches(record.proof))return true;
    return false;
}
bool initialize(){
    if(installed)return true;
    const auto module=GetModuleHandleW(L"Newton.dll");
    if(!module||bvr::sha256File(bvr::modulePath(module))!="c214d87360e0996226478350562af5cb2e9fc36275666c0b852a4670fff9edc9")return false;
    const auto mh=MH_Initialize();if(mh!=MH_OK&&mh!=MH_ERROR_ALREADY_INITIALIZED)return false;
    auto* base=reinterpret_cast<unsigned char*>(module);
    kernelHooks::moduleBase=reinterpret_cast<uintptr_t>(module);
    const unsigned char expected[]{0x44,0x0f,0x2f,0x05,0x77,0xc5,0x03,0x00,0x0f,0x86,0x7b,0x02,0,0};
    if(std::memcmp(base+0x9c589,expected,sizeof(expected)))return false;
    SmallCCDContinueCompare=base+0x9c591;
    if(!ccdReadApi124::configure(module)||!ownedRegistry::configureBindings319(module))return false;
    bool ok=installCore(base)&&MH_CreateHook(base+0x9c589,reinterpret_cast<void*>(smallCCDCompareHook),&SmallCCDOriginalCompare)==MH_OK&&
        MH_EnableHook(base+0x9c589)==MH_OK&&installOwnedMeshMotion(base)&&installAngularSelection(base)&&ownedRegistry::install(base)&&
        ownedClock::install(base)&&ownedPairPermission::install(base)&&ownedThinSection::configure(base)&&ownedNeighborhood::install(base);
    if(ok){
        // Only the original native compound dispatcher is retained here. The
        // rejected experimental overlap-bound expansion has been removed.
        ok=installCompoundCoordination(base)&&handDrive::initialize(module);
    }
    if(!ok){kernelHooks::clear();ccdReadApi124::clear();return false;}
    ownedPairPermission::publicationComplete=staticSupport::complete;
    angularPairCompletion=ownedAngularAdmission::pair;cacheAngularCompletion=ownedAngularAdmission::cache;
    angularMode=3;combinedPointMotion=true;freshContactDepth::mode=2;smallMeshMode=2;ownedSeedRecovery::mode=2;
    ownedAngularAdmission::mode=2;ownedClock::mode=2;requestedSteps::mode=2;ownedThinSection::mode=2;
    ownedNeighborhood::mode=2;staticSupport::mode=2;installed=true;return true;
}
bool idle(){return installed&&!ownedRegistry::token.load(std::memory_order_acquire)&&!activePairQueries.load(std::memory_order_acquire)&&
    !ownedClock::activeIslands.load(std::memory_order_acquire)&&!ownedClock::activeIntegrations.load(std::memory_order_acquire);}
FingerQueryScope323::FingerQueryScope323(void* world,const void* finger,const void* gun){
    if(!world||!finger||!gun||!idle()||fingerLeaf323::current.world||
       (ownedRegistry::ownerThread&&ownedRegistry::ownerThread!=GetCurrentThreadId()))return;
    fingerLeaf323::current={world,finger,gun};++activePairQueries;active=true;
}
FingerQueryScope323::~FingerQueryScope323(){
    if(active){fingerLeaf323::current={};--activePairQueries;}
}
bool beginFineTiming123(){
    if(!ownerIdle()||!idle()||fineTiming123::active.load())return false;
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency)||frequency.QuadPart<=0)return false;
    fineTiming123::frequency=static_cast<uint64_t>(frequency.QuadPart);
    for(auto& row:fineTiming123::rows){row.calls=0;row.samples=0;row.ticks=0;row.peak=0;}
    fineTiming123::valid=0;fineTiming123::invalid=0;
    fineTiming123::outsideCalls781=0;fineTiming123::outsideClear781=0;fineTiming123::outsidePositive781=0;
    fineTiming123::pairCalls784=0;for(auto& row:fineTiming123::pairs784)row={};
    fineTiming123::active.store(true,std::memory_order_release);return true;
}
bool endFineTiming123(FineTiming123& out){
    out={};
    if(!installed||ownedRegistry::ownerThread!=GetCurrentThreadId())return false;
    const bool wasActive=fineTiming123::active.exchange(false,std::memory_order_acq_rel);
    if(!wasActive||!ownerIdle()||!idle())return false;
    out.frequency=fineTiming123::frequency;
    for(unsigned p=0;p<7;++p){const auto& row=fineTiming123::rows[p];
        out.calls[p]=row.calls.load();out.samples[p]=row.samples.load();out.ticks[p]=row.ticks.load();out.peak[p]=row.peak.load();}
    out.valid=fineTiming123::valid.load();out.invalid=fineTiming123::invalid.load();
    out.outsideCalls781=fineTiming123::outsideCalls781.load();out.outsideClear781=fineTiming123::outsideClear781.load();out.outsidePositive781=fineTiming123::outsidePositive781.load();
    std::memcpy(out.pairs784,fineTiming123::pairs784,sizeof(out.pairs784));return true;
}
bool diagnostics(const WorldKey& key,uintptr_t rawBody,uintptr_t root,Diagnostics& out){
    out={};
    if(!ownerIdle()||!idle())return false;
    auto* w=ownedRegistry::world(reinterpret_cast<void*>(key.native));
    if(!w||!(w->key==key))return false;
    out.worldActive=w->active;
    const auto copy=[](auto& to,const auto& from){
        static_assert(sizeof(to)/sizeof(to[0])==sizeof(from)/sizeof(from[0]));
        for(unsigned i=0;i<sizeof(to)/sizeof(to[0]);++i)to[i]=from[i].load(std::memory_order_relaxed);
    };
    copy(out.updates,ownedRegistry::counts);copy(out.permission,ownedPairPermission::counts);
    copy(out.staticSupport,staticSupport::counts);copy(out.clock,ownedClock::counts);
    copy(out.requested,requestedSteps::counts);copy(out.neighborhood,ownedNeighborhood::counts);copy(out.angular,angularCounts);
    copy(out.handDrive,handDrive::counts);
    for(unsigned i=0;i<128;++i){const auto& m=ownedRegistry::metadata[i];
        if(m.handle&&m.handle.world==key&&m.handle.rawBody==rawBody&&m.handle.root==root){
            out.found=true;out.profile=m.proof.profile;out.resource=unsigned(m.proof.resource);
            copy(out.sourceScopes,ownedRegistry::sourceScopes[i]);break;
        }
    }
    return true;
}
bool beginPairObservation(const WorldKey& key){
    if(!ownerIdle()||!idle()||pairObservation::active.load())return false;
    auto* w=ownedRegistry::world(reinterpret_cast<void*>(key.native));if(!w||!(w->key==key))return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    pairObservation::shape=symbol<pairObservation::Shape>(module,"NewtonBodyGetCollision");
    pairObservation::velocity=symbol<pairObservation::Motion>(module,"NewtonBodyGetVelocity");
    pairObservation::omega=symbol<pairObservation::Motion>(module,"NewtonBodyGetOmega");
    if(!pairObservation::shape||!pairObservation::velocity||!pairObservation::omega)return false;
    pairObservation::key=key;pairObservation::used.store(0);pairObservation::dropped.store(0);
    for(auto& row:pairObservation::rows)row.ready.store(0);
    pairObservation::active.store(true,std::memory_order_release);
    ownedPairPermission::publicationObserver.store(pairObservation::collect,std::memory_order_release);
    return true;
}
bool conditionHandDrive(const void* hand,float delta,const Matrix& body,Vec3 velocity,Vec3 omega,
    HandServoTarget& target,HandServoRows& rows){
    return handDrive::condition(hand,delta,body,velocity,omega,target,rows);
}
bool setIntegrationObserver719(IntegrationObserver719 observer){
    if(!ownerIdle()||!idle())return false;
    ownedClock::integrationObserver719.store(observer,std::memory_order_release);
    return true;
}
bool endPairObservation(const WorldKey& key,std::array<PairObservation,256>& output,unsigned& count,uint64_t& written,uint64_t& dropped){
    count=0;written=0;dropped=0;
    if(!ownerIdle()||!idle()||!(pairObservation::key==key)||!pairObservation::active.load())return false;
    ownedPairPermission::publicationObserver.store(nullptr,std::memory_order_release);
    pairObservation::active.store(false,std::memory_order_release);
    written=pairObservation::used.load();dropped=pairObservation::dropped.load();const auto begin=written>256?written-256:0;
    for(uint64_t index=begin;index<written;++index){const auto& slot=pairObservation::rows[index%256];
        if(slot.ready.load(std::memory_order_acquire)!=index+1){count=0;return false;}
        output[count++]=slot.value;
    }
    return true;
}
bool shutdown(){
    if(!idle()||ownedClock::capturing.load()||pairObservation::active.load()||fineTiming123::active.load())return false;
    for(const auto& m:ownedRegistry::metadata)if(m.handle)return false;
    for(const auto& l:ownedNeighborhood::leases)if(l.joint)return false;
    ownedClock::integrationObserver719.store(nullptr,std::memory_order_release);
    kernelHooks::clear();ccdReadApi124::clear();for(auto& w:ownedRegistry::worlds)w={};ownedRegistry::ownerThread=0;
    ownedPairPermission::publicationComplete=nullptr;installed=false;return true;
}
bool registerWorld(const WorldKey& key){
    if(!key.valid()||!idle())return false;
    if(ownedRegistry::ownerThread&&ownedRegistry::ownerThread!=GetCurrentThreadId())return false;
    ownedRegistry::World* vacant=nullptr;
    for(auto& w:ownedRegistry::worlds){if(w.raw==reinterpret_cast<void*>(key.native))return w.key==key;if(!w.raw&&!vacant)vacant=&w;}
    if(!vacant){try{ownedRegistry::worlds.emplace_back();vacant=&ownedRegistry::worlds.back();}catch(...){return false;}}
    *vacant={reinterpret_cast<void*>(key.native),key,0};ownedRegistry::ownerThread=GetCurrentThreadId();return true;
}
Result reserve(const Lease& pending,const Bounds& bounds,Handle& handle){
    ownedQueryObserver::FP fp;
    if(!ownerIdle())return Result::Busy;
    if(!pending.valid()||pending.resource!=Resource::Pending||bounds.platform!=1)return Result::Invalid;
    auto* world=ownedRegistry::world(reinterpret_cast<void*>(pending.world.native));if(!world||!(world->key==pending.world))return Result::Stale;
    for(unsigned i=0;i<3;++i)if(!std::isfinite(bounds.minimum[i])||!std::isfinite(bounds.maximum[i])||bounds.minimum[i]>bounds.maximum[i]||
        bounds.maximum[i]-bounds.minimum[i]>.32)return Result::Invalid;
    ownedRegistry::Metadata* vacant=nullptr;
    for(auto& m:ownedRegistry::metadata){if(!m.handle&&!vacant)vacant=&m;else if(m.handle&&m.handle.world==pending.world&&
        (m.handle.rawBody==pending.rawBody||m.handle.root==pending.root))return Result::Conflict;}
    if(!vacant)return Result::Full;
    if(!currentBody(pending)||ownedQueryObserver::read<float>(reinterpret_cast<void*>(pending.root),0x74)!=pending.metric.original)return Result::Invalid;
    const auto result=ownedRegistry::registry.publish(pending,handle);if(result!=Result::Accepted)return result;
    vacant->handle=handle;vacant->proof=pending;vacant->platform=1;
    std::memcpy(vacant->bounds[0],bounds.minimum,sizeof(bounds.minimum));std::memcpy(vacant->bounds[1],bounds.maximum,sizeof(bounds.maximum));
    return Result::Accepted;
}
Result commit(const Handle& h,const Lease& current,Resource resource,uint64_t revision){
    ownedQueryObserver::FP fp;
    if(!ownerIdle())return Result::Busy;
    auto* m=metadata(h);if(!m)return Result::Stale;
    if(!current.valid()||current.resource!=Resource::Pending||m->proof.resource!=Resource::Pending||!sameProof(m->proof,current))return Result::Invalid;
    auto next=current;next.resource=resource;next.resourceRevision=revision;
    if(resource==Resource::Pending||revision<=current.resourceRevision||!next.valid())return Result::Invalid;
    auto* world=ownedRegistry::world(reinterpret_cast<void*>(current.world.native));if(!world||!(world->key==current.world))return Result::Stale;
    if(!currentBody(current)||ownedQueryObserver::read<float>(reinterpret_cast<void*>(current.root),0x74)!=current.metric.original)return Result::Invalid;
    // Native owner guarantees this body-specific clone remains valid for this
    // callback-free region. Failed atomic publication restores the old metric.
    auto* at=reinterpret_cast<unsigned char*>(current.root)+0x74;
    std::memcpy(at,&current.metric.corrected,4);
    const auto result=ownedRegistry::registry.commit(h,current.resourceRevision,resource,revision);
    if(result!=Result::Accepted){std::memcpy(at,&current.metric.original,4);return result;}
    m->proof=next;++world->active;return Result::Accepted;
}
Result retire(const Handle& h){
    if(!ownerIdle())return Result::Busy;auto* m=metadata(h);if(!m)return Result::Stale;
    const auto result=ownedRegistry::registry.retire(h);
    if(result==Result::Accepted){if(m->proof.eligible()){auto* w=ownedRegistry::world(reinterpret_cast<void*>(h.world.native));if(w&&w->active)--w->active;}*m={};}
    return result;
}
Result retireWorld(const WorldKey& key){
    if(!ownerIdle())return Result::Busy;auto* w=ownedRegistry::world(reinterpret_cast<void*>(key.native));if(!w||!(w->key==key))return Result::Stale;
    if(pairObservation::active.load()&&pairObservation::key==key){
        ownedPairPermission::publicationObserver.store(nullptr,std::memory_order_release);
        pairObservation::active.store(false,std::memory_order_release);
    }
    const auto result=ownedRegistry::registry.retireWorld(key);if(result!=Result::Accepted&&result!=Result::Stale)return result;
    for(auto& m:ownedRegistry::metadata)if(m.handle&&m.handle.world==key)m={};*w={};return Result::Accepted;
}
}
#undef MH_CreateHook
#undef MH_EnableHook
