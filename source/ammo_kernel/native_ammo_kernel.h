// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../native_ammo_leases.h"
namespace bvr {struct Matrix;struct Vec3;struct HandServoTarget;struct HandServoRows;}
namespace bvr::ammo::kernel {
struct Bounds {double minimum[3]{},maximum[3]{};int platform=-1;};
// Native owner thread only, outside Newton update and callbacks that can
// replace owners. The caller supplies fresh, independently validated HPL IDs,
// physical-world incarnation and exact factory/clone/manifest proof.
// This API does not establish resource permission or validate pointer lifetime.
bool initialize();
bool shutdown(); // Refuses active updates, captures, queries or remaining leases.
bool registerWorld(const WorldKey&);
Result reserve(const Lease& pending,const Bounds&,Handle&);
// current is a newly validated current-body proof, never a cached-pointer
// liveness test. No callbacks, allocation or input revalidation in this commit.
// The caller performs native debit/acceptance before commit and rolls it back
// if commit rejects. Pending reserve itself never changes the shape metric.
Result commit(const Handle&,const Lease& current,Resource,uint64_t revision);
// Value-only invalidation. Before DestroyBody/SetShape, the native adapter
// restores the old metric using its valid current body if that body survives.
// World teardown invalidates keys before destruction without querying bodies.
Result retire(const Handle&);
Result retireWorld(const WorldKey&);
// R20: the thread that registered the kernel's worlds (0 before any).
// Read-only; used to defer retirements reached on another thread.
unsigned long ownerThreadId();
bool idle();
// Private owner-idle diagnostic. Invocation-local pointers may not be retained
// or mutated. nullptr disables capture; native integration remains unchanged.
using IntegrationObserver719=void (*)(void*,float,const void*,bool);
bool setIntegrationObserver719(IntegrationObserver719);
bool isLooseLiveRound(uintptr_t physicsWorld,uintptr_t wrapper,uintptr_t raw,uintptr_t root);
// Owner-thread, outside Newton update. Caller proves both current shapes and
// the gun assembly. No acquisition authority; scope cannot outlive this call.
class FingerQueryScope323 {
    bool active=false;
public:
    FingerQueryScope323(void* world,const void* finger,const void* gun);
    ~FingerQueryScope323();
    FingerQueryScope323(const FingerQueryScope323&)=delete;
    FingerQueryScope323& operator=(const FingerQueryScope323&)=delete;
};
// Explicit private owner-idle diagnostic. Integer-only worker measurements;
// no borrowed addresses in these values. Nested phase times overlap.
struct CcdPairTiming784 {
    uint64_t body[2]{},method[2]{},samples=0;
    unsigned vertices[2]{},caller=0,flags=0;
};
struct FineTiming123 {
    uint64_t frequency=0,calls[7]{},samples[7]{},ticks[7]{},peak[7]{},valid=0,invalid=0;
    uint64_t outsideCalls781=0,outsideClear781=0,outsidePositive781=0;
    CcdPairTiming784 pairs784[16]{};
};
bool beginFineTiming123();
bool endFineTiming123(FineTiming123&);
// Values-only, owner-idle diagnostics for a short explicit native capture.
// This neither enrolls a resource nor queries cached engine addresses.
struct Diagnostics {
    bool found=false;
    unsigned profile=0,resource=0,worldActive=0;
    uint64_t updates[16]{},sourceScopes[4]{},permission[16]{},staticSupport[16]{};
    uint64_t clock[24]{},requested[8]{},neighborhood[24]{},angular[12]{};
    uint64_t handDrive[8]{};
};
bool diagnostics(const WorldKey&,uintptr_t rawBody,uintptr_t root,Diagnostics&);
bool conditionHandDrive(const void*,float,const Matrix&,Vec3,Vec3,HandServoTarget&,HandServoRows&);
struct PairObservation {
    uint64_t sequence=0,update=0;
    uintptr_t bodies[2]{};
    unsigned profile=0,ownedSide=0,originalCount=0,finalCount=0,copied=0;
    bool continuous=false,trigger=false;
    float duration=0,inverseMass[2]{},position[2][3]{},velocity[2][3]{},omega[2][3]{};
    struct Point {float position[3]{},normal[3]{},depth=0;uintptr_t children[2]{};} points[16]{};
};
bool beginPairObservation(const WorldKey&);
bool endPairObservation(const WorldKey&,std::array<PairObservation,256>&,unsigned& count,uint64_t& written,uint64_t& dropped);
}
