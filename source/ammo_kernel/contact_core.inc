// SPDX-License-Identifier: GPL-3.0-or-later
// Exact c214 accepted-path extraction. Candidate until integration acceptance.
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <atomic>
#include <xmmintrin.h>
#include "MinHook.h"
#include "../native_ammo_budget.h"
#include "../native_ammo_constraints.h"
#include "../convex_motion.h"
#include "small_contact_cache.h"
#include "native_convex_vertices.h"
#include "owned_overlap_penetration.h"
namespace {
template<class F> F symbol(HMODULE module,const char* name){F result=nullptr;const auto address=GetProcAddress(module,name);static_assert(sizeof(result)==sizeof(address));std::memcpy(&result,&address,sizeof(result));return result;}
std::atomic<int64_t> activePairQueries{0};
std::atomic<uint64_t> registrationVersion{0};
using Generate=unsigned (*)(void*,void*,unsigned,void*,int);
using Prune=unsigned (*)(void*,unsigned,void*,int);
using Final=unsigned (*)(void*,unsigned,void*);
using PairQuery=unsigned (*)(void*,void*);
using CacheValidate=int (*)(void*,void*,void*,void*);
using Continuous=uintptr_t (*)(void*,float*,void*,unsigned,unsigned,int);
using Section=uintptr_t (*)(void*,const float*,const float*,float*);
using Separate=int (*)(void*,void**,const float*);
using PlaneUpdate=uintptr_t (*)(void*,void**,const float*);
using Rectify=unsigned (*)(void*,int,const float*,float*);
Generate generateScalar=nullptr,generateSimd=nullptr;
Prune pruneOriginal=nullptr;Final finalOriginal=nullptr;CacheValidate cacheOriginal=nullptr;
PairQuery pairScalarOriginal=nullptr,pairSimdOriginal=nullptr,convexScalarOriginal=nullptr,convexSimdOriginal=nullptr;
Continuous continuousScalarOriginal=nullptr,continuousSimdOriginal=nullptr;
Section sectionScalarOriginal=nullptr,sectionSimdOriginal=nullptr;
Separate separateSimd=nullptr;PlaneUpdate updateSimdOriginal=nullptr;Rectify rectifyOriginal=nullptr;
bvr::NativeAmmoConstraints constraints;
bvr::NativeAmmoConstraints::Derivative derivativeOriginal=nullptr;
bvr::NativeAmmoConstraints::Accelerate accelerationScalarOriginal=nullptr,accelerationSimdOriginal=nullptr;
constexpr bool nativeConstraints=true,geometricDepth=true,smallCache=true,smallPrune=true,smallFinal=true,scaledSlices=true;
constexpr bool smallDepth=false,contactEnvelope=false;
constexpr unsigned independentCcdMode=2;
std::atomic<unsigned> contactQueryCorrections{3},ownedRoleMode{2};
std::atomic<uint64_t> contactDecisionCounts[8]{},independentCcdCounters[12]{},cacheCounters[13]{},scopeCounters[17]{},depthCounters[6]{},pruneCounters[8]{},finalCounters[8]{},counters[30]{};
thread_local bool candidateManifoldScope=false,observedPairAdmitted=false,intersectionTraceActive=false;
thread_local void* scopeWorld=nullptr;thread_local void* precisionBody=nullptr;thread_local void* scopeLeaves[16]{};
thread_local unsigned scopeLeafCount=0,observedPairDepth=0;
thread_local int scopePlatform=-1;thread_local double ownedBounds[2][3]{};thread_local bool ownedBoundsValid=false;
thread_local void* currentSectionContext=nullptr;
namespace ownedQueryObserver {
template<class T>T read(const void* p,unsigned offset){T x{};std::memcpy(&x,static_cast<const char*>(p)+offset,sizeof(x));return x;}
struct FP{unsigned value=_mm_getcsr();~FP(){_mm_setcsr(value);}};
}
#include "gun_leaf_shadow309.inc"
#include "finger_leaf323.inc"
#include "pair_publication.inc"
#include "owner_registry.inc"
using PairAngularCompletion=void (*)(void*,void*,unsigned,float);
PairAngularCompletion angularPairCompletion=nullptr;
using CacheAngularCompletion=void (*)(void*,void*,void*,int,uintptr_t);
CacheAngularCompletion cacheAngularCompletion=nullptr;
namespace ownedDiscrete {thread_local void* proxy=nullptr;PairQuery original=nullptr;
unsigned query(void* world,void* p){auto* before=proxy;proxy=observedPairAdmitted?p:nullptr;const auto result=original(world,p);proxy=before;return result;}}
#include "simplex_recovery.inc"
unsigned observePairQuery(PairQuery original,unsigned simd,void* world,void* proxy,bool directCompound320=false){
    if(!ownedRegistry::token.load(std::memory_order_acquire))return original(world,proxy);
    if(directCompound320&&ownedRegistry::negativeCompound320&&ownedRegistry::negativeCompound320->admit(proxy)){
        ownedRegistry::NegativeLeaf320 empty;
        float delta=0;std::memcpy(&delta,static_cast<char*>(proxy)+0xa0,4);
        const auto result=original(world,proxy);
        if(angularPairCompletion)angularPairCompletion(world,proxy,result,delta);
        return result;
    }
    ownedRegistry::Scope currentOwner(ownedRegistry::Kind::Pair,proxy);
    (void)registrationVersion.load(std::memory_order_acquire);++activePairQueries;
    ++scopeCounters[simd];const bool previous=observedPairAdmitted;const unsigned previousDepth=observedPairDepth;
    if(previousDepth)++scopeCounters[6];observedPairDepth=previousDepth+1;observedPairAdmitted=false;
    if(proxy){
        void *body0=nullptr,*body1=nullptr,*floating=nullptr,*reference=nullptr;uint32_t flags=0;
        std::memcpy(&body0,proxy,sizeof(body0));std::memcpy(&body1,static_cast<char*>(proxy)+8,sizeof(body1));
        std::memcpy(&floating,static_cast<char*>(proxy)+0x10,sizeof(floating));std::memcpy(&reference,static_cast<char*>(proxy)+0x18,sizeof(reference));
        std::memcpy(&flags,static_cast<char*>(proxy)+0xd0,sizeof(flags));
        const bool owner=precisionBody&&(body0==precisionBody||body1==precisionBody);
        bool ref=false,other=false;for(unsigned i=0;i<scopeLeafCount;++i){ref=ref||reference==scopeLeaves[i];other=other||floating==scopeLeaves[i];}
        if(owner)++scopeCounters[2];if(ref)++scopeCounters[3];if(other)++scopeCounters[4];
        if(!owner&&ref)++scopeCounters[16];
        observedPairAdmitted=((body1==precisionBody&&ref)||(ownedRoleMode.load()==2&&body0==precisionBody&&other))&&world==scopeWorld&&!(flags&1);
        if(observedPairAdmitted){int sweep=0;std::memcpy(&sweep,static_cast<char*>(proxy)+0xa8,sizeof(sweep));++scopeCounters[sweep?12:11];}
        if(observedPairAdmitted)++scopeCounters[5];else ++scopeCounters[14];
        if(owner&&world!=scopeWorld)++scopeCounters[15];
    }
    float originalDelta=0;if(proxy)std::memcpy(&originalDelta,static_cast<char*>(proxy)+0xa0,4);
    const auto result=original(world,proxy);
    if(angularPairCompletion)angularPairCompletion(world,proxy,result,originalDelta);
    observedPairAdmitted=previous;observedPairDepth=previousDepth;--activePairQueries;return result;
}
unsigned observeScalarPair(void* world,void* proxy){return observePairQuery(pairScalarOriginal,0,world,proxy);}
unsigned observeSimdPair(void* world,void* proxy){return observePairQuery(pairSimdOriginal,1,world,proxy);}
unsigned observeScalarConvex(void* world,void* proxy){return observePairQuery(convexScalarOriginal,0,world,proxy);}
[[maybe_unused]] unsigned emptyGunLeaf311(void*,void* proxy){
    const auto flags=ownedQueryObserver::read<unsigned>(proxy,0xd0)&~2u;
    std::memcpy(static_cast<char*>(proxy)+0xd0,&flags,4);return 0;
}
unsigned observeSimdConvex(void* world,void* proxy){
    auto* shadow=gunLeaf309::current;
    if(shadow&&shadow->slideWithdrawal&&proxy&&bvr::separatingSlideLeaf(
       ownedQueryObserver::read<const void*>(proxy,0),ownedQueryObserver::read<const void*>(proxy,8),
       ownedQueryObserver::read<const void*>(proxy,0x10),ownedQueryObserver::read<const void*>(proxy,0x18)))
        return emptyGunLeaf311(world,proxy);
    int decision=-1,tight412=-1;
    bool compareHand=false,compareAmmo787=false,compareAngular790=false;
    unsigned char beforeHand[0xd4];
    const auto* api=ccdReadApi124::published.load(std::memory_order_acquire);
    const bool nativeCall=api&&reinterpret_cast<uintptr_t>(__builtin_return_address(0))==api->base+0x81c9e;
    if(shadow&&nativeCall&&world&&ownedQueryObserver::read<unsigned>(world,0x2138)==1){
        const bool unowned=ownedRegistry::negativeCompound320&&ownedRegistry::negativeCompound320->matches(proxy);
        static const bool referenceHand=[](){
            wchar_t flag[4]{},test[4]{};
            return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1&&test[0]==L'1'&&
                GetEnvironmentVariableW(L"BUNKER_VR_HAND_BOUNDS_REFERENCE",flag,4)==1&&flag[0]==L'1';
        }();
        const bool hand=unowned&&(shadow->freeHandCylinderPair||shadow->freeHandWeaponPart!=0);
        ownedQueryObserver::FP restore;
        const unsigned handPart=shadow->freeHandWeaponPart;
        const bool referenceLoadHand=hand&&referenceHand&&(handPart==10||handPart==14||handPart==17);
        // In the verification run send every proposed skipped loading-hand
        // pair to Newton, including pairs separated in the body-local basis.
        decision=referenceLoadHand?0:gunLeaf309::empty(proxy,(shadow->registeredCylinderPair||shadow->registeredGunAmmo787||shadow->liveCylinder413||(hand&&!referenceHand))?.002f:.02f,unowned);
        if(decision!=1&&gunLeaf309::angularMode790()==2){
            compareAngular790=gunLeaf309::empty(proxy,
                (shadow->registeredCylinderPair||shadow->registeredGunAmmo787||shadow->liveCylinder413||(hand&&!referenceHand))?.002f:.02f,
                unowned,true)==1;
            if(compareAngular790)std::memcpy(beforeHand,proxy,sizeof(beforeHand));
        }
        if(decision!=1&&shadow->referenceGunAmmo787){
            // This family had no cached baseline bounds or body-local basis.
            // Reference calculation deliberately remains uncached, then
            // restores its old basis before the unchanged native query.
            const bool oldValid787=shadow->boundFrameValid;
            float oldFrame787[16];std::memcpy(oldFrame787,shadow->boundFrame,sizeof(oldFrame787));
            gunLeaf309::useBodyFrame(shadow->gunBody787);
            compareAmmo787=gunLeaf309::empty(proxy,.002f)==1;
            shadow->boundFrameValid=oldValid787;
            std::memcpy(shadow->boundFrame,oldFrame787,sizeof(oldFrame787));
            if(compareAmmo787)std::memcpy(beforeHand,proxy,sizeof(beforeHand));
        }
        // Observation only: never replace a baseline native call with this
        // proposed tighter envelope until its independent acceptance is done.
        if(decision==0&&!hand&&!shadow->liveCylinder413&&bvr::gunNarrowTrace412())tight412=gunLeaf309::empty(proxy,.008f);
        if(decision==0&&hand&&referenceHand){
            compareHand=gunLeaf309::empty(proxy,.002f,true)==1;
            if(compareHand)std::memcpy(beforeHand,proxy,sizeof(beforeHand));
        }
    }
    if(!shadow&&fingerLeaf323::current.world){
        ownedQueryObserver::FP restore;
        decision=fingerLeaf323::empty(world,proxy,reinterpret_cast<uintptr_t>(__builtin_return_address(0)));
    }
    if(shadow&&decision==1&&(shadow->liveCylinder413||
       (ownedRegistry::negativeCompound320&&ownedRegistry::negativeCompound320->admit(proxy)))){
        // The root already proved immutable live-round ownership. An empty
        // leaf has no manifold/CCD completion: both installed angular paths
        // return on count0 before physical writes. Avoid rebuilding registry
        // scopes and contended counters thousands of times for this zero.
        ++shadow->queries;++shadow->empty;
        return emptyGunLeaf311(world,proxy);
    }
    // Preserve owner scopes and angular completion, even for a native empty leaf.
    //317 verified conservative omission, including zero remaining sweep time.
    const auto result=observePairQuery(decision==1?emptyGunLeaf311:convexSimdOriginal,1,world,proxy,nativeCall&&shadow);
    if(compareHand||compareAmmo787||compareAngular790){
        auto& separated=compareAngular790?shadow->separated790:compareAmmo787?shadow->separated787:shadow->handSeparated;
        auto& positive=compareAngular790?shadow->positive790:compareAmmo787?shadow->positive787:shadow->handPositive;
        auto& effects=compareAngular790?shadow->effects790:compareAmmo787?shadow->effects787:shadow->handSideEffects;
        ++separated;
        if(result)++positive;
        for(unsigned offset=0;offset<sizeof(beforeHand);offset+=4){
            if(offset==0xc0||offset==0xc4)continue; // Expired native scratch.
            auto before=ownedQueryObserver::read<unsigned>(beforeHand,offset);
            if(offset==0xd0)before&=~2u;
            if(before!=ownedQueryObserver::read<unsigned>(proxy,offset)){++effects;break;}
        }
    }
    if(shadow){++shadow->queries;if(decision<0)++shadow->unsupported;
        if(tight412==1){++shadow->tightEmpty412;if(result)++shadow->tightPositive412;}
        if(decision==1){++shadow->empty;if(result)++shadow->positive;}}
    return result;
}
bool queryMotion(const ccdReadApi124::Api& api,void* body,const float* shapeWorld,float dt,bvr::convex::Motion& motion,unsigned& reason){
    if(!body||!api.matrix||!api.centre||!bvr::convex::poseFromNewton(shapeWorld,motion.pose)){reason=1;return false;}
    alignas(16) float bodyMatrix[16]{},local[4]{},v[4]{},w[4]{};api.matrix(body,bodyMatrix);api.centre(body,local);
    bvr::convex::Pose bodyPose;if(!bvr::convex::poseFromNewton(bodyMatrix,bodyPose)){reason=1;return false;}
    api.predict(body,dt,v,w);
    motion.centre=bodyPose.point({local[0],local[1],local[2]});motion.linear={v[0],v[1],v[2]};motion.angular={w[0],w[1],w[2]};
    const auto square=bvr::convex::dot(motion.angular,motion.angular);
    if(square<=4.759639793405768e-8)motion.angular={};
    // Clamping depends on the ACTUAL integration substep. Do not treat a
    // full-frame clamp as the velocity of a shorter, prospective CCD step.
    if(square*double(dt)*dt>0.6168493032455444){reason=2;return false;}
    if(!motion.valid()){reason=3;return false;}return true;
}
struct SpeculativeSnapshot {
    alignas(16) unsigned char context[0x28d0];
    alignas(16) unsigned char proxy[0xd8];
    alignas(16) double hull[160][4],average[160][4];
    alignas(16) unsigned char contacts[128*80];
    float padding=0;
    bool valid=false;
};
// Private current-call values. No copied shape/body pointer is used after the
// original native caller returns; all geometry and motion copies are bounded.
struct CcdInput {
    SpeculativeSnapshot scratch;
    nativeVertices::CompactSnapshot reference,floating;
    bvr::convex::Motion a,b;
    bvr::convex::Vec anchor{};
    double radiusA=0,radiusB=0;
    float dt=0,toi=0;uintptr_t caller=0;bool valid=false;unsigned diagnosticIndex=4096;
};
namespace ownedSectionProbe {thread_local const CcdInput* input=nullptr;
struct InputScope{const CcdInput* previous=input;explicit InputScope(const CcdInput& x){input=&x;}~InputScope(){input=previous;}};}
unsigned pruneImpl(void*,unsigned,void*,int);
#include "neighborhood.inc"
#include "thin_section.inc"
void captureCcd(CcdInput& input,void* context,float dt,unsigned capacity,int conditional,uintptr_t caller){
    if((!independentCcdMode&&!contactEnvelope)||!observedPairAdmitted||!geometricDepth||!nativeConstraints)return;
    ++independentCcdCounters[0];const auto fp=_mm_getcsr();
    const auto* api=ccdReadApi124::published.load(std::memory_order_acquire);
    if(!api){++independentCcdCounters[1];_mm_setcsr(fp);return;}
    const auto rva=caller-api->base;
    if(scopePlatform!=1||(rva!=0x98a70&&rva!=0x9b8e5)||conditional||!capacity||capacity>128||!std::isfinite(dt)||dt<0||dt>.1f){++independentCcdCounters[1];_mm_setcsr(fp);return;}
    void *proxy=nullptr,*referenceBody=nullptr,*floatingBody=nullptr,*reference=nullptr,*floating=nullptr;
    std::memcpy(&proxy,static_cast<char*>(context)+0x28a0,sizeof(proxy));std::memcpy(&referenceBody,static_cast<char*>(context)+0x2888,sizeof(referenceBody));std::memcpy(&floatingBody,static_cast<char*>(context)+0x2880,sizeof(floatingBody));
    std::memcpy(&reference,static_cast<char*>(context)+0x2898,sizeof(reference));std::memcpy(&floating,static_cast<char*>(context)+0x2890,sizeof(floating));
    bool leaf=false;for(unsigned i=0;i<scopeLeafCount;++i)leaf=leaf||reference==scopeLeaves[i]||(ownedRoleMode.load()==2&&floating==scopeLeaves[i]);
    const auto world=api->world;const auto enabled=api->ccd;uint32_t flags=1;
    if(proxy)std::memcpy(&flags,static_cast<char*>(proxy)+0xd0,4);
    bool valid=proxy&&(referenceBody==precisionBody||(ownedRoleMode.load()==2&&floatingBody==precisionBody))&&floatingBody&&referenceBody&&leaf&&scopeWorld&&world&&enabled&&!(flags&1);
    if(valid)valid=world(referenceBody)==scopeWorld&&world(floatingBody)==scopeWorld&&enabled(precisionBody)==1;
    if(valid)valid=nativeVertices::snapshot(reference,api->base,input.reference)&&nativeVertices::snapshot(floating,api->base,input.floating);
    // Whole support-cloud size is independent of native generated section size.
    // Only the optional envelope copies whole clouds to64point arrays.
    // Support-only rigidCCD uses bounded Snapshot arrays, never those arrays.
    if(valid)valid=contactEnvelope?(input.reference.count<=64&&input.floating.count<=64&&input.reference.count+input.floating.count<=128):(input.reference.count<=256&&input.floating.count<=(ownedRoleMode.load()==2?256:64));
    unsigned reason=0;
    if(valid)valid=queryMotion(*api,referenceBody,reinterpret_cast<const float*>(static_cast<char*>(proxy)+0x60),dt,input.a,reason)&&queryMotion(*api,floatingBody,reinterpret_cast<const float*>(static_cast<char*>(proxy)+0x20),dt,input.b,reason);
    if(valid){
        input.anchor=input.a.centre;input.a.pose.origin=input.a.pose.origin-input.anchor;input.a.centre=input.a.centre-input.anchor;
        input.b.pose.origin=input.b.pose.origin-input.anchor;input.b.centre=input.b.centre-input.anchor;
        for(unsigned i=0;i<input.reference.count;++i)input.radiusA=std::max(input.radiusA,bvr::convex::length(input.a.pose.point(input.reference.point(i))-input.a.centre));
        for(unsigned i=0;i<input.floating.count;++i)input.radiusB=std::max(input.radiusB,bvr::convex::length(input.b.pose.point(input.floating.point(i))-input.b.centre));
        std::memcpy(input.scratch.context,context,0x28c4);std::memcpy(input.scratch.proxy,proxy,sizeof(input.scratch.proxy));
        input.dt=dt;input.caller=rva;input.valid=true;
        if(fineTiming123::active.load(std::memory_order_relaxed)){
            bvr::ammo::kernel::CcdPairTiming784 value;
            value.body[0]=reinterpret_cast<uintptr_t>(referenceBody);value.body[1]=reinterpret_cast<uintptr_t>(floatingBody);
            value.method[0]=input.reference.method;value.method[1]=input.floating.method;
            value.vertices[0]=input.reference.count;value.vertices[1]=input.floating.count;value.caller=unsigned(rva);
            value.flags=(gunLeaf309::current?1u:0u)|(ownedNeighborhood::rootPair?2u:0u)|
                (bvr::gunCompoundDiagnostic309(proxy)?4u:0u);
            fineTiming123::pair784(value);
        }
    }else ++independentCcdCounters[1];
    _mm_setcsr(fp);
}
unsigned independentContacts(CcdInput& input,unsigned originalCount,float originalTime,unsigned id,unsigned capacity){
    if(!input.valid)return 0;
    if(originalCount&&originalTime<=0)return 0; // Native current-overlap contract.
    ++independentCcdCounters[2];
    
    const auto supportA=[&](bvr::convex::Vec n){return input.reference.support(n);};const auto supportB=[&](bvr::convex::Vec n){return input.floating.support(n);};
    // The last successful axis is a direction hint only. Even an axis left
    // over from a different world must certify the new geometry and motion.
    static thread_local bvr::convex::Vec previousPlane{1,0,0};
    auto* root=gunLeaf309::current;
    const bool shell=root&&root->liveShotgunShell;
    const bool certified=shell&&bvr::convex::planeClearForMotion(input.a,supportA,input.radiusA,
        input.b,supportB,input.radiusB,previousPlane,input.dt);
    const bool verify=certified&&bvr::gunNarrowTrace412();
    bvr::convex::Sweep hit;
    if(certified&&!verify){
        hit.state=bvr::convex::SweepState::Clear;
    }else{
        hit=bvr::convex::sweepWithBound([&](double t){return bvr::convex::movingDistance(input.a,supportA,input.b,supportB,t,{1e-6,1e-9,64});},
        [&](const bvr::convex::Distance& d){return bvr::convex::projectedClosingBound(input.a,input.radiusA,input.b,input.radiusB,d.separatingNormal);},input.dt,2e-6,128);
        if(verify){
            ++root->verifiedPlanes;
            if(hit.state==bvr::convex::SweepState::Hit)++root->planeHits;
        }
        if(shell&&hit.closest.lower>0)previousPlane=hit.closest.separatingNormal;
    }
    
    if(hit.state==bvr::convex::SweepState::Clear){
        const auto count=ownedNeighborhood::proximity(input,originalCount,id,capacity);
        if(count){
            ++independentCcdCounters[8];
            
            return count;
        }
    }
    if(hit.state!=bvr::convex::SweepState::Hit){const auto reason=hit.state==bvr::convex::SweepState::Clear?3u:hit.state==bvr::convex::SweepState::Uncertain?4u:5u;++independentCcdCounters[reason];return 0;}
    if((contactQueryCorrections.load(std::memory_order_acquire)&6)&&!originalCount&&hit.time==0&&
       hit.closest.state==bvr::convex::DistanceState::Touching&&bvr::convex::length(hit.separatingNormal)<.99){
        ++contactDecisionCounts[0];
        const auto overlap=ownedOverlap::penetration(
            [&](bvr::convex::Vec n){return input.a.support(supportA,n,0);},
            [&](bvr::convex::Vec n){return input.b.support(supportB,n,0);},1e-7,128);
        if(overlap.state==ownedOverlap::State::Ready){
            if(contactQueryCorrections.load(std::memory_order_acquire)&2){hit.separatingNormal=overlap.normal;hit.closest.a=overlap.a;hit.closest.b=overlap.b;}
            ++contactDecisionCounts[1];
        }else ++contactDecisionCounts[overlap.state==ownedOverlap::State::Separated?2:overlap.state==ownedOverlap::State::Uncertain?3:4];
    }
    auto normal=hit.separatingNormal;const auto norm=bvr::convex::length(normal);
    if(!std::isfinite(norm)||norm<.99||norm>1.01){++independentCcdCounters[6];return 0;}normal=normal*(1/norm);
    auto a=bvr::convex::poseAt(input.a,hit.time),b=bvr::convex::poseAt(input.b,hit.time);const auto relative=bvr::convex::relativePose(a,b);
    const auto witnessA=a.localDirection(hit.closest.a-a.origin),witnessB=a.localDirection(hit.closest.b-a.origin);
    const auto localNormal=a.localDirection(-normal);const auto normalLength=bvr::convex::length(localNormal);
    if(!a.valid()||!b.valid()||!relative.valid()||!std::isfinite(normalLength)||normalLength<.99||normalLength>1.01){++independentCcdCounters[10];return 0;}
    const auto faceNormal=localNormal*(1/normalLength),average=witnessA+witnessB,difference=witnessA-witnessB;
    a.origin=a.origin+input.anchor;b.origin=b.origin+input.anchor;
    alignas(16) float relativeMatrix[16]{},referenceMatrix[16]{},floatingMatrix[16]{};
    if(!bvr::convex::poseToNewton(relative,relativeMatrix)||!bvr::convex::poseToNewton(a,referenceMatrix)||!bvr::convex::poseToNewton(b,floatingMatrix)){++independentCcdCounters[10];return 0;}
    auto& scratch=input.scratch;void* proxy=scratch.proxy;const float* localMatrix=relativeMatrix;void* output=scratch.contacts;
    std::memcpy(scratch.context,relativeMatrix,sizeof(relativeMatrix));std::memcpy(scratch.context+0x28a0,&proxy,sizeof(proxy));
    std::memcpy(scratch.proxy+0x20,floatingMatrix,sizeof(floatingMatrix));std::memcpy(scratch.proxy+0x60,referenceMatrix,sizeof(referenceMatrix));
    std::memcpy(scratch.proxy+0xc0,&localMatrix,sizeof(localMatrix));std::memcpy(scratch.proxy+0xb8,&output,sizeof(output));std::memcpy(scratch.proxy+0xb4,&capacity,sizeof(capacity));
    alignas(16) float face[16]{float(faceNormal.x),float(faceNormal.y),float(faceNormal.z),float(-bvr::convex::dot(faceNormal,difference))};
    const float diff[4]{float(difference.x),float(difference.y),float(difference.z),0},aver[4]{float(average.x),float(average.y),float(average.z),0};
    std::memcpy(scratch.context+0x70,diff,sizeof(diff));std::memcpy(scratch.context+0xa70,aver,sizeof(aver));std::memset(scratch.contacts,0,sizeof(scratch.contacts));
    const auto generate=reinterpret_cast<Generate>(reinterpret_cast<uintptr_t>(GetModuleHandleW(L"Newton.dll"))+0x882b0);
    ownedSectionProbe::InputScope probeScope(input);
    const bool previous=candidateManifoldScope;candidateManifoldScope=true;const unsigned count=generate(scratch.context,face,id,scratch.contacts,int(capacity));candidateManifoldScope=previous;
    if(!count){++independentCcdCounters[7];return 0;}
    if(count>capacity){++independentCcdCounters[10];++independentCcdCounters[11];return 0;}
    double minimum=INFINITY,maximum=0;
    for(unsigned i=0;i<count;++i){
        auto* contact=reinterpret_cast<float*>(scratch.contacts+i*80);bvr::convex::Vec n{contact[4],contact[5],contact[6]};const auto length=bvr::convex::length(n);
        if(!std::isfinite(length)||length<.99||length>1.01||!std::isfinite(contact[0])||!std::isfinite(contact[1])||!std::isfinite(contact[2])){++independentCcdCounters[10];return 0;}
        n=n*(1/length);if(bvr::convex::dot(n,normal)<.999){++independentCcdCounters[10];return 0;}
        const auto initialA=input.a.support(supportA,-n,0),initialB=input.b.support(supportB,n,0);
        const auto gap=bvr::convex::dot(n,initialA-initialB),depth=-gap-.0001;
        if(!std::isfinite(depth)||depth<-.125||depth>.125){++independentCcdCounters[5];return 0;}
        contact[18]=float(depth);minimum=std::min(minimum,gap);maximum=std::max(maximum,std::fabs(depth));
    }
    input.toi=float(hit.time);++independentCcdCounters[8];
    
    return count;
}
__declspec(noinline) uintptr_t runIndependentCcd(Continuous original,void* context,float* dt,void* points,unsigned id,unsigned capacity,int conditional,uintptr_t caller){
    auto* shadow=gunLeaf309::current;
    bool supplementaryClear=false;
    bool angularClear790=false;
    static const bool outsideCandidate781=[](){wchar_t test[4]{},flag[4]{};return
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1&&test[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_WORLD_SWEEP_BOUNDS_CANDIDATE",flag,4)==1&&flag[0]==L'1';}();
    // No root pair means the existing two-owned-resource neighborhood helper
    // cannot produce even a proximity graph side effect. Other compound
    // roots are deliberately excluded from this private experiment.
    bool nestedGun782=false;
    if(outsideCandidate781&&!shadow&&ownedNeighborhood::rootPair&&bvr::gunCompoundDiagnostic309(ownedNeighborhood::rootPair)){
        const auto* material=ownedQueryObserver::read<const void*>(ownedNeighborhood::rootPair,0x18);
        nestedGun782=material&&!ownedQueryObserver::read<const void*>(material,0xb8);
    }
    const bool outside781=outsideCandidate781&&!shadow&&(!ownedNeighborhood::rootPair||nestedGun782);
    const bool countOutside781=outside781&&fineTiming123::active.load(std::memory_order_relaxed);
    if(countOutside781)++fineTiming123::outsideCalls781;
    // Both entry points require an admitted live-ammunition query. The root
    // scope additionally proves a registered gun with no custom material
    // callback. Separation is geometric, independent of which gun part owns
    // the convex child. Native CCD still runs with exactly its original inputs.
    if((shadow||outside781)&&context&&dt){
        auto* proxy=ownedQueryObserver::read<void*>(context,0x28a0);
        ownedQueryObserver::FP preserve;
        if(proxy&&ownedQueryObserver::read<float>(proxy,0xa0)==*dt){
            supplementaryClear=gunLeaf309::empty(proxy,.0001f)==1;
            if(shadow&&!supplementaryClear&&gunLeaf309::angularMode790()==2){
                angularClear790=gunLeaf309::empty(proxy,.0001f,false,true)==1;
                if(angularClear790)++shadow->sweepClear790;
            }
        }
    }
    if(supplementaryClear){
        if(shadow)++shadow->supplementaryClear419;
        if(countOutside781)++fineTiming123::outsideClear781;
        static const bool reference780=[](){wchar_t test[4]{},flag[4]{};return
            GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1&&test[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_GUN_SWEEP_BOUNDS_REFERENCE",flag,4)==1&&flag[0]==L'1';}();
        if(!reference780)return original(context,dt,points,id,capacity,conditional);
    }
    fineTiming123::Measure captureTime123(0);
    CcdInput input;captureCcd(input,context,*dt,capacity,conditional,caller);
    captureTime123.finish();fineTiming123::snapshot(input.valid);
    fineTiming123::Measure nativeTime123(1);
    auto result=original(context,dt,points,id,capacity,conditional);const auto fp=_mm_getcsr();
    nativeTime123.finish();fineTiming123::Measure independentTime123(2);
    const auto candidate=independentCcdMode?independentContacts(input,uint32_t(result),*dt,id,capacity):0;
    if(angularClear790&&candidate)++shadow->sweepPositive790;
    if(supplementaryClear&&candidate){
        if(shadow)++shadow->supplementaryPositive419;
        if(countOutside781)++fineTiming123::outsidePositive781;
    }
    independentTime123.finish();
    if(candidate&&independentCcdMode==2&&points){
        const bool earlierNative=(contactQueryCorrections.load(std::memory_order_acquire)&1)&&uint32_t(result)&&input.toi>=*dt;
        if(earlierNative)++contactDecisionCounts[5];
        else{std::memcpy(points,input.scratch.contacts,candidate*80);result=candidate;*dt=input.toi;++independentCcdCounters[9];if(input.toi==0)++contactDecisionCounts[6];}
    }
    _mm_setcsr(fp);return result;
}
uintptr_t scalarContinuous(void* context,float* dt,void* points,unsigned id,unsigned cap,int unconditional){return observedPairAdmitted?runIndependentCcd(continuousScalarOriginal,context,dt,points,id,cap,unconditional,reinterpret_cast<uintptr_t>(__builtin_return_address(0))):continuousScalarOriginal(context,dt,points,id,cap,unconditional);}
uintptr_t simdContinuous(void* context,float* dt,void* points,unsigned id,unsigned cap,int unconditional){return observedPairAdmitted?runIndependentCcd(continuousSimdOriginal,context,dt,points,id,cap,unconditional,reinterpret_cast<uintptr_t>(__builtin_return_address(0))):continuousSimdOriginal(context,dt,points,id,cap,unconditional);}
bool referenceContactsOwned(void* joint){
    if(!precisionBody||!scopeLeafCount||!joint)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    using First=void* (*)(const void*);using Next=void* (*)(const void*,const void*);using Material=void* (*)(const void*);
    const auto firstPoint=symbol<First>(module,"NewtonContactJointGetFirstContact");
    const auto nextPoint=symbol<Next>(module,"NewtonContactJointGetNextContact");
    const auto getMaterial=symbol<Material>(module,"NewtonContactGetMaterial");
    if(!firstPoint||!nextPoint||!getMaterial)return false;
    unsigned count=0;
    for(auto* node=firstPoint(joint);node;node=nextPoint(joint,node)){
        if(++count>16)return false;const auto* material=static_cast<const char*>(getMaterial(node));if(!material)return false;
        void *owner=nullptr,*collision=nullptr;std::memcpy(&owner,material+0x20,sizeof(owner));std::memcpy(&collision,material+0x30,sizeof(collision));
        bool leaf=false;for(unsigned i=0;i<scopeLeafCount;++i)leaf=leaf||scopeLeaves[i]==collision;
        if(ownedRoleMode.load()==2&&(owner!=precisionBody||!leaf)){
            std::memcpy(&owner,material+0x28,8);std::memcpy(&collision,material+0x38,8);
            leaf=false;for(unsigned i=0;i<scopeLeafCount;++i)leaf|=scopeLeaves[i]==collision;
        }
        if(owner!=precisionBody||!leaf)return false;
    }
    return count>0;
}
bool constraintAdmitted(void* joint){
    (void)registrationVersion.load(std::memory_order_acquire);
    if(!nativeConstraints||!geometricDepth||!precisionBody||!scopeWorld||!joint)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto first=symbol<bvr::NativeAmmoConstraints::Body>(module,"NewtonJointGetBody0");
    const auto second=symbol<bvr::NativeAmmoConstraints::Body>(module,"NewtonJointGetBody1");
    using World=void* (*)(const void*);const auto world=symbol<World>(module,"NewtonBodyGetWorld");
    if(!first||!second||!world)return false;
    auto* a=first(joint);auto* b=second(joint);
    return a&&b&&(a==precisionBody||b==precisionBody)&&world(a)==scopeWorld&&world(b)==scopeWorld&&referenceContactsOwned(joint);
}
#include "fresh_depth.inc"
unsigned nativeDerivative(void* joint,void* descriptor){
    // Only a synchronously published registry update can admit a correction.
    // Ordinary world contacts go straight to Newton, including after retirement.
    if(!ownedRegistry::token.load(std::memory_order_acquire))return derivativeOriginal(joint,descriptor);
    ownedRegistry::Scope currentOwner(ownedRegistry::Kind::Joint,joint);
    return constraints.derivative(joint,descriptor,constraintAdmitted(joint));
}
void nativeAcceleration(unsigned slot,void* joint,void* address){
    if(!ownedRegistry::token.load(std::memory_order_acquire)){
        const auto native=slot==0?accelerationScalarOriginal:accelerationSimdOriginal;
        native(joint,address);
        return;
    }
    ownedRegistry::Scope currentOwner(ownedRegistry::Kind::Joint,joint);
    constraints.accelerate(slot,joint,address,constraintAdmitted(joint));
}
void nativeScalarAcceleration(void* joint,void* params){nativeAcceleration(0,joint,params);}
void nativeSimdAcceleration(void* joint,void* params){nativeAcceleration(1,joint,params);}
int validateCacheWithoutAngular(void* callerArgument0,void* callerArgument1,void* callerArgument2,void* contact){
    (void)registrationVersion.load(std::memory_order_acquire);++cacheCounters[0];
    const int result=cacheOriginal(callerArgument0,callerArgument1,callerArgument2,contact);
    if(result<=0)return result;++cacheCounters[1];
    // Cold explicitbody registration; unrelatedcachedpairs retainnativepath.
    const unsigned rejection=!smallCache?7:!geometricDepth?8:!precisionBody||!scopeWorld?9:!contact?10:0;
    if(rejection){++cacheCounters[4];++cacheCounters[rejection];return result;}
    void *owners[2]{};std::memcpy(owners,static_cast<char*>(contact)+0x10,sizeof(owners));
    // Optimizednativefunction consumesonlyR9. At3d090/3cef0, unusedRDX/R8
    // stillhold the collectorPair/proxy, NOT bodies. Read onlycurrentcontact.
    if(!owners[0]||!owners[1]||(owners[0]!=precisionBody&&owners[1]!=precisionBody)){++cacheCounters[4];++cacheCounters[12];return result;}
    using World=void* (*)(const void*);
    const auto getWorld=symbol<World>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetWorld");
    // NoneofRCX/RDX/R8 areinputstothisoptimizednativefunction. Determine
    // worldfromthecurrentlivecontactbodies throughverifiedpublicAPI.
    if(!getWorld||getWorld(owners[0])!=scopeWorld||getWorld(owners[1])!=scopeWorld){++cacheCounters[4];++cacheCounters[11];return result;}
    if(!referenceContactsOwned(contact)){++cacheCounters[4];++cacheCounters[12];return result;}
    ++cacheCounters[2];
    using Matrix=void (*)(const void*,float*);using Construct=float* (*)(float*,const float*,const float*);
    using First=void* (*)(const void*);using Next=void* (*)(const void*,const void*);using Material=void* (*)(const void*);
    const auto module=GetModuleHandleW(L"Newton.dll");const auto matrix=symbol<Matrix>(module,"NewtonBodyGetMatrix");
    const auto first=symbol<First>(module,"NewtonContactJointGetFirstContact");
    const auto next=symbol<Next>(module,"NewtonContactJointGetNextContact");const auto material=symbol<Material>(module,"NewtonContactGetMaterial");
    const auto construct=reinterpret_cast<Construct>(reinterpret_cast<uintptr_t>(module)+0xa020);
    if(!matrix||!first||!next||!material){++cacheCounters[6];return result;}
    alignas(16) float previous[2][16]{},current[2][16]{};
    for(unsigned i=0;i<2;++i){
        construct(previous[i],reinterpret_cast<const float*>(static_cast<char*>(contact)+0x90+i*16),
            reinterpret_cast<const float*>(static_cast<char*>(contact)+0x70+i*16));
        matrix(owners[i],current[i]);
    }
    unsigned count=0;
    for(auto* node=first(contact);node&&count<128;node=next(contact,node)){
        ++count;const auto* point=static_cast<const float*>(material(node));double squared=0;
        if(!point||!smallContactCache::separationSquared(previous[0],current[0],previous[1],current[1],point,squared)){++cacheCounters[6];return result;}
        if(squared>1e-8){++cacheCounters[3];return 0;}
    }
    if(count!=unsigned(result)){++cacheCounters[6];return result;}
    ++cacheCounters[5];return result;
}
int validateCache(void* a,void* collector,void* proxy,void* contact){
    if(!ownedRegistry::token.load(std::memory_order_acquire))return cacheOriginal(a,collector,proxy,contact);
    ownedRegistry::Scope currentOwner(ownedRegistry::Kind::Joint,contact);
    const auto result=validateCacheWithoutAngular(a,collector,proxy,contact);
    if(result>0&&cacheAngularCompletion)cacheAngularCompletion(collector,proxy,contact,result,reinterpret_cast<uintptr_t>(__builtin_return_address(0)));
    return result;
}
int simdSeparate(void* context,void** face,const float* guess){
    fineTiming123::Measure nativeTime123(3);const auto result=separateSimd(context,face,guess);nativeTime123.finish();
    fineTiming123::Measure recoveryTime123(4);return ownedSeedRecovery::recover(context,face,guess,result);
}
uintptr_t scalarSection(void* shape,const float* n,const float* p,float* out){return ownedThinSection::adjust(sectionScalarOriginal,shape,n,p,out,sectionScalarOriginal(shape,n,p,out),reinterpret_cast<uintptr_t>(__builtin_return_address(0)));}
uintptr_t simdSection(void* shape,const float* n,const float* p,float* out){return ownedThinSection::adjust(sectionSimdOriginal,shape,n,p,out,sectionSimdOriginal(shape,n,p,out),reinterpret_cast<uintptr_t>(__builtin_return_address(0)));}
unsigned generate(Generate original,void* a,void* face,unsigned id,void* points,int limit){
    (void)registrationVersion.load(std::memory_order_acquire);
    ++counters[14];
    // Preserve exact source geometry values before the native query uses its
    // temporary workspace. Actual882b0/87420 formula verified in Ghidra.
    const float faceW=static_cast<const float*>(face)[3];
    float padding=0;std::memcpy(&padding,static_cast<char*>(a)+0x2878,sizeof(padding));
    // Verified actual contact-generator fields at2898(reference) and2890
    // (floating polygon). Never replace a sharedcollision's vtable: native
    // workers can query the sameconvexleaf concurrently. TLS scopes the
    // existing69c50 cleanup hook without changing anycollision dispatch.
    void* shapes[2]{};
    const bool outer=!intersectionTraceActive;
    if(outer){
        intersectionTraceActive=true;
        std::memcpy(&shapes[0],static_cast<char*>(a)+0x2898,sizeof(void*));
        std::memcpy(&shapes[1],static_cast<char*>(a)+0x2890,sizeof(void*));
    }
    auto* previousSectionContext=currentSectionContext;currentSectionContext=a;
    fineTiming123::Measure generateTime123(5);
    const unsigned result=original(a,face,id,points,limit);currentSectionContext=previousSectionContext;
    generateTime123.finish();fineTiming123::Measure depthTime123(6);

    if((smallDepth||geometricDepth)&&outer&&observedPairAdmitted&&!candidateManifoldScope){
        ++depthCounters[0];
        // This generator's reference shape is convex; its floating shape may
        // be a large world polygon. Use public ABI to admit only small box/
        // hull references, rather than guessed RTTI fields or vtable slots.
        using Info=void (*)(const void*,void*);
        using Support=void (*)(const void*,const float*,float*);
        const auto module=GetModuleHandleW(L"Newton.dll");
        const auto info=symbol<Info>(module,"NewtonCollisionGetInfo");
        const auto support=symbol<Support>(module,"NewtonCollisionSupportVertex");
        alignas(16) unsigned char record[512]{};int type=-1;
        bool small=info&&support;
        if(small){
            void* smallShape=shapes[0];
            if(ownedRoleMode.load()==2){
                bool referenceOwned=false,floatingOwned=false;
                for(unsigned i=0;i<scopeLeafCount;++i){referenceOwned|=scopeLeaves[i]==shapes[0];floatingOwned|=scopeLeaves[i]==shapes[1];}
                if(!referenceOwned&&floatingOwned)smallShape=shapes[1];
            }
            info(smallShape,record);std::memcpy(&type,record+64,sizeof(type));
            small=type==0||type==6; // Newton2.36 public BOX / CONVEXHULL IDs.
            // CollisionCalculateAABB includes native12.5cm broadphase padding,
            // verified with a fresh known box. Use actual convex support; no
            // padding subtraction, geometry inflation or origin assumption.
            float radius2=0;
            for(unsigned axis=0;small&&axis<3;++axis){
                float positive[4]{},negative[4]{},direction[4]{};direction[axis]=1;
                support(smallShape,direction,positive);direction[axis]=-1;
                support(smallShape,direction,negative);
                const float half=(positive[axis]-negative[axis])*.5f;
                small=std::isfinite(half)&&half>=0;radius2+=half*half;
            }
            small=small&&radius2<=.08f*.08f;
        }
        if(!small){++depthCounters[4];}
        else if(result&&result<=unsigned(limit)&&result<=64&&points&&std::isfinite(faceW)&&std::isfinite(padding)&&std::fabs(padding)<.1251f){
            ++depthCounters[1];
            const float geometric=-(faceW-padding),native=std::fmax(geometric-.0078125f,0.f);
            float corrected=std::fmax(geometric-.0001f,0.f);
            if(geometricDepth){
                void* proxy=nullptr;const float* relative=nullptr;
                std::memcpy(&proxy,static_cast<char*>(a)+0x28a0,sizeof(proxy));
                std::memcpy(&relative,static_cast<char*>(proxy)+0xc0,sizeof(relative));
                float n[4]{},back[4]{},floatDirection[4]{},refPoint[4]{},floatPoint[4]{};
                for(unsigned axis=0;axis<3;++axis){n[axis]=-static_cast<const float*>(face)[axis];back[axis]=-n[axis];}
                for(unsigned col=0;col<3;++col)for(unsigned row=0;row<3;++row)floatDirection[col]+=relative[col*4+row]*n[row];
                support(shapes[0],back,refPoint);support(shapes[1],floatDirection,floatPoint);
                // Keep signed distance: a negative value is a predicted
                // contact with a real gap, not an already touching surface.
                corrected=-.0001f;
                for(unsigned row=0;row<3;++row){
                    float point=relative[12+row];
                    for(unsigned col=0;col<3;++col)point+=relative[col*4+row]*floatPoint[col];
                    corrected+=n[row]*(point-refPoint[row]);
                }
            }
            bool matches=std::isfinite(corrected)&&corrected>=-.125f&&corrected<=.125f;
            for(unsigned i=0;i<result;++i){
                auto* contact=static_cast<float*>(points)+i*20;
                float n2=0;for(unsigned axis=0;axis<3;++axis){matches=matches&&std::isfinite(contact[axis])&&std::isfinite(contact[4+axis]);n2+=contact[4+axis]*contact[4+axis];}
                matches=matches&&n2>.98f&&n2<1.02f&&std::isfinite(contact[18])&&std::fabs(contact[18]-native)<.00001f;
            }
            if(matches){for(unsigned i=0;i<result;++i){static_cast<float*>(points)[i*20+18]=corrected;++depthCounters[3];}}
            else ++depthCounters[2];
        }else ++depthCounters[5];
    }
    if(outer)intersectionTraceActive=false;
    if(result)++counters[15];counters[16]+=result;return result;
}
unsigned scalarGenerate(void* a,void* face,unsigned id,void* points,int limit){return generate(generateScalar,a,face,id,points,limit);}
unsigned simdGenerate(void* a,void* face,unsigned id,void* points,int limit){return generate(generateSimd,a,face,id,points,limit);}
unsigned rectify(void* shape,int count,const float* normal,float* points){
    ++counters[23];if(count>0)counters[24]+=unsigned(count);
    unsigned result=0;
    if(scaledSlices&&intersectionTraceActive&&observedPairAdmitted&&count>=2&&count<=64){
        float scaled[64*4]{};double center[3]{};bool finite=true;
        for(int i=0;i<count;++i)for(unsigned axis=0;axis<3;++axis){finite=finite&&std::isfinite(points[i*4+axis]);center[axis]+=points[i*4+axis]/double(count);}
        if(finite){
            for(int i=0;i<count;++i){for(unsigned axis=0;axis<3;++axis)scaled[i*4+axis]=float((points[i*4+axis]-center[axis])*100.);scaled[i*4+3]=points[i*4+3];}
            result=rectifyOriginal(shape,count,normal,scaled);
            if(result<=unsigned(count)){
                for(unsigned i=0;i<result;++i){for(unsigned axis=0;axis<3;++axis)points[i*4+axis]=float(scaled[i*4+axis]/100.+center[axis]);points[i*4+3]=scaled[i*4+3];}
                ++counters[28];
            }else{++counters[29];result=0;}
        }else{++counters[29];result=rectifyOriginal(shape,count,normal,points);}
    }else result=rectifyOriginal(shape,count,normal,points);
    if(result)++counters[25];counters[26]+=result;if(!result)++counters[27];return result;
}
unsigned pruneImpl(void* world,unsigned count,void* contacts,int capacity){
    (void)registrationVersion.load(std::memory_order_acquire);
    ++pruneCounters[0];bool matched=precisionBody&&contacts&&count&&count<=128&&capacity>0&&capacity<=128;
    bool recordsMatched=matched&&!observedPairAdmitted;
    for(unsigned i=0;recordsMatched&&i<count;++i){
        void *a=nullptr,*collision=nullptr;std::memcpy(&a,static_cast<char*>(contacts)+i*80+32,sizeof(a));std::memcpy(&collision,static_cast<char*>(contacts)+i*80+48,sizeof(collision));
        bool leaf=false;for(unsigned j=0;j<scopeLeafCount;++j)leaf=leaf||scopeLeaves[j]==collision;
        if(ownedRoleMode.load()==2&&(a!=precisionBody||!leaf)){
            std::memcpy(&a,static_cast<char*>(contacts)+i*80+40,8);std::memcpy(&collision,static_cast<char*>(contacts)+i*80+56,8);
            leaf=false;for(unsigned j=0;j<scopeLeafCount;++j)leaf|=scopeLeaves[j]==collision;
        }
        recordsMatched=a==precisionBody&&leaf;
    }
    // Early records do nothaveassignedbodyfields; onlytheircurrentqueryscope
    // canauthorizeprecision. Laterassignedrecords mustallmatchbodyANDleaf.
    matched=matched&&(observedPairAdmitted||recordsMatched);
    if(observedPairAdmitted&&count){++scopeCounters[8];++scopeCounters[recordsMatched?10:9];}
    if(!matched)return pruneOriginal(world,count,contacts,capacity);
    ++pruneCounters[1];
    if(!smallPrune){const auto result=pruneOriginal(world,count,contacts,capacity);pruneCounters[2]+=count;pruneCounters[3]+=result;return result;}
    alignas(16) unsigned char original[128*80]{},scaled[128*80]{},published[128*80]{};
    std::memcpy(original,contacts,count*80);std::memcpy(scaled,contacts,count*80);double centre[3]{};
    for(unsigned i=0;i<count;++i){const auto* point=reinterpret_cast<const float*>(original+i*80);for(unsigned axis=0;axis<3;++axis){if(!std::isfinite(point[axis]))return pruneOriginal(world,count,contacts,capacity);centre[axis]+=point[axis]/double(count);}}
    for(unsigned i=0;i<count;++i){auto* point=reinterpret_cast<float*>(scaled+i*80);for(unsigned axis=0;axis<3;++axis){const double delta=point[axis]-centre[axis];if(std::fabs(delta)>.16)return pruneOriginal(world,count,contacts,capacity);point[axis]=float(delta*100.);}}
    // Retain a separate scaled input for exact selected-record mapping.
    alignas(16) unsigned char input[128*80]{};std::memcpy(input,scaled,count*80);
    const auto result=pruneOriginal(world,count,scaled,capacity);bool restored=result<=count&&result<=unsigned(capacity);
    for(unsigned i=0;restored&&i<result;++i){
        bool found=false;for(unsigned j=0;j<count;++j)if(!std::memcmp(scaled+i*80,input+j*80,80)){std::memcpy(published+i*80,original+j*80,80);found=true;break;}
        restored=found;
    }
    if(!restored){++pruneCounters[6];return pruneOriginal(world,count,contacts,capacity);}
    std::memcpy(contacts,published,result*80);pruneCounters[4]+=count;pruneCounters[5]+=result;return result;
}
unsigned prune(void* world,unsigned count,void* points,int capacity){ownedRegistry::Scope currentOwner(ownedRegistry::Kind::Parent,points,count,reinterpret_cast<uintptr_t>(__builtin_return_address(0)));return pruneImpl(world,count,points,capacity);}
unsigned finalContacts(void* owner,unsigned count,void* points){
    (void)registrationVersion.load(std::memory_order_acquire);
    if(observedPairAdmitted&&count)++scopeCounters[7];
    ++finalCounters[0];unsigned result=0;
    const bool admitted=smallFinal&&observedPairAdmitted&&points&&count>0&&count<=128;
    if(admitted){
        ++finalCounters[1];alignas(16) unsigned char original[128*80]{},scaled[128*80]{},input[128*80]{},published[128*80]{};
        std::memcpy(original,points,count*80);std::memcpy(scaled,points,count*80);double centre[3]{};bool valid=true;
        for(unsigned i=0;i<count;++i){const auto* p=reinterpret_cast<const float*>(original+i*80);for(unsigned axis=0;axis<3;++axis){valid=valid&&std::isfinite(p[axis]);centre[axis]+=p[axis]/double(count);}}
        for(unsigned i=0;valid&&i<count;++i){auto* p=reinterpret_cast<float*>(scaled+i*80);for(unsigned axis=0;axis<3;++axis){const double d=p[axis]-centre[axis];valid=valid&&std::fabs(d)<=.16;p[axis]=float(d*100.);}}
        if(valid){
            std::memcpy(input,scaled,count*80);result=finalOriginal(owner,count,scaled);valid=result<=count;
            for(unsigned i=0;valid&&i<result;++i){
                bool found=false;for(unsigned j=0;j<count;++j)if(!std::memcmp(scaled+i*80,input+j*80,80)){std::memcpy(published+i*80,original+j*80,80);found=true;break;}valid=found;
            }
            if(valid){std::memcpy(points,published,result*80);finalCounters[4]+=count;finalCounters[5]+=result;}
        }
        if(!valid){++finalCounters[6];result=finalOriginal(owner,count,points);}
    }else{result=finalOriginal(owner,count,points);finalCounters[2]+=count;finalCounters[3]+=result;}
    return result;
}
}
