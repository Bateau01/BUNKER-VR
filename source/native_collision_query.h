// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include "finger_contact.h"
#include "solid_bounds.h"
#include <cstdint>

namespace bvr {
// Exact Bunker 0x72eb60 output layout. Only direct CheckShapeCollision may
// receive these borrowed stack shells: no virtual calls or native destructors.
// SOMA's point stride matches, but its count field is +38, versus Bunker's +30.
struct NativeCollisionPoint {
    uint64_t header[3]{};
    Vec3 point{},normal{};
    float depth=0;
    uint32_t padding=0;
};
struct NativeCollisionData {
    uint64_t header[3]{};
    NativeCollisionPoint* begin=nullptr;
    NativeCollisionPoint* end=nullptr;
    NativeCollisionPoint* capacity=nullptr;
    int count=0;
    uint32_t padding=0;
};
static_assert(sizeof(NativeCollisionPoint)==0x38);
static_assert(offsetof(NativeCollisionPoint,point)==0x18);
static_assert(offsetof(NativeCollisionPoint,normal)==0x24);
static_assert(offsetof(NativeCollisionPoint,depth)==0x30);
static_assert(offsetof(NativeCollisionData,begin)==0x18);
static_assert(offsetof(NativeCollisionData,count)==0x30);
static_assert(sizeof(NativeCollisionData)==0x38);
using NativeShapeCollision=bool (*)(void*,void*,const Matrix*,void*,const Matrix*,NativeCollisionData*,int,bool,int);
enum class ShapeQuery { Invalid, Clear, Hit };
using NewtonPairCollision=int (*)(const void*,int,const void*,const float*,const void*,const float*,float*,float*,float*,int);
// Newton 2.36 float ABI, owner thread only. Unlike HPL's wrapper, preserve
// zero-depth contact points. Shapes/world must be validated by the caller.
inline ShapeQuery queryNewtonTouch650(NewtonPairCollision query,const void* world,const void* a,const Matrix& am,
    const void* b,const Matrix& bm,NativeCollisionPoint& out) {
    out={};
    if(!query||!world||!a||!b||!rigidMatrix(am)||!rigidMatrix(bm))return ShapeQuery::Invalid;
    // c214's pruning routine only reduces manifolds when maximum > 1.
    // A request of one can return/write multiple contacts. Never use it here.
    constexpr int capacity=8;
    constexpr uint32_t sentinel=0xda381b29u;
    struct Vector {float v[capacity*3]{};uint32_t guard=sentinel;} point,normal;
    struct Depth {float v[capacity]{};uint32_t guard=sentinel;} depth;
    float ma[16],mb[16];
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){ma[c*4+r]=am.m[r*4+c];mb[c*4+r]=bm.m[r*4+c];}
    const int count=query(world,capacity,a,ma,b,mb,point.v,normal.v,depth.v,0);
    if(point.guard!=sentinel||normal.guard!=sentinel||depth.guard!=sentinel||count<0||count>capacity)return ShapeQuery::Invalid;
    if(!count)return ShapeQuery::Clear;
    NativeCollisionPoint selected{};
    for(int i=0;i<count;++i){
        Vec3 p{point.v[i*3],point.v[i*3+1],point.v[i*3+2]},n{normal.v[i*3],normal.v[i*3+1],normal.v[i*3+2]};
        if(!finite(p)||!finite(n)||!unit(n)||!std::isfinite(depth.v[i])||depth.v[i]<0||depth.v[i]>.25f)return ShapeQuery::Invalid;
        if(i==0||depth.v[i]>selected.depth){selected.point=p;selected.normal=n;selected.depth=depth.v[i];}
    }
    out=selected;return ShapeQuery::Hit;
}
// A full small manifold is needed for opening/escape tests. A boolean-only
// query cannot distinguish sliding out of contact from moving further in.
inline FingerLinkContact queryNativeContact(NativeShapeCollision query,void* world,void* a,const Matrix& poseA,
                                            void* b,const Matrix& poseB,int* failure=nullptr) {
    if(failure)*failure=1;
    FingerLinkContact result;result.center={poseA.m[3],poseA.m[7],poseA.m[11]};
    if(!query||!world||!a||!b||!rigidMatrix(poseA)||!rigidMatrix(poseB))return result;
    struct GuardedContacts {NativeCollisionPoint points[8];uint64_t sentinel=0x517ce80dda381b29ull;} contacts{};
    NativeCollisionData data;data.begin=contacts.points;data.end=data.capacity=contacts.points+8;
    const bool hit=query(world,a,&poseA,b,&poseB,&data,8,true,0);
    if(failure)*failure=2;
    if(contacts.sentinel!=0x517ce80dda381b29ull||data.begin!=contacts.points||data.end!=contacts.points+8||
       data.capacity!=contacts.points+8||data.count<0||data.count>8||(!hit&&data.count))return result;
    if(!hit){result.valid=true;if(failure)*failure=0;return result;}
    result.hit=true;
    if(failure)*failure=3;
    if(!data.count)return result; // Unknown touching manifold: no escape proof.
    for(int i=0;i<data.count;++i) {
        const auto& contact=contacts.points[i];auto normal=contact.normal;
        if(failure)*failure=10+i;
        if(!finite(contact.point)||!finite(normal)||!std::isfinite(contact.depth)||
           contact.depth<=0||contact.depth>.25f||!unit(normal))return result;
        // Keep the push directed toward this phalanx, matching SOMA's exact
        // pair-query correction even when native convex correction is absent.
        if(dot(subtract(result.center,contact.point),normal)<0){normal.x=-normal.x;normal.y=-normal.y;normal.z=-normal.z;}
        if(contact.depth>result.depth){result.depth=contact.depth;result.normal=normal;}
    }
    result.valid=true;if(failure)*failure=0;return result;
}
// Only the caller's current, verified solid bounds may prove separation.
// Unknown/touching bounds preserve the complete original manifold contract.
inline FingerLinkContact queryNativeContactBounded322(NativeShapeCollision query,void* world,void* a,const Matrix& am,
    void* b,const Matrix& bm,const SolidBounds& ab,const SolidBounds& bb) {
    if(solidBoundsGap(ab,bb)>.002f && query && world && a && b && rigidMatrix(am)&&rigidMatrix(bm)) {
        FingerLinkContact result;result.center={am.m[3],am.m[7],am.m[11]};result.valid=true;return result;
    }
    return queryNativeContact(query,world,a,am,b,bm);
}
struct NativePenetration {bool valid=false,hit=false;float depth=0;};
// Bunker 0x72eb60 compacts out exactly zero Newton depths but preserves the
// hit result. A zero-count hit establishes zero penetration, not a normal or
// clearance. Use only for depth limits; escape tests still require a manifold.
inline NativePenetration queryNativePenetration(NativeShapeCollision query,void* world,void* a,const Matrix& poseA,
                                               void* b,const Matrix& poseB) {
    NativePenetration result;
    if(!query||!world||!a||!b||!rigidMatrix(poseA)||!rigidMatrix(poseB))return result;
    struct Guarded {NativeCollisionPoint points[8];uint64_t sentinel=0x517ce80dda381b29ull;} contacts{};
    NativeCollisionData data;data.begin=contacts.points;data.end=data.capacity=contacts.points+8;
    const bool hit=query(world,a,&poseA,b,&poseB,&data,8,true,0);
    if(contacts.sentinel!=0x517ce80dda381b29ull||data.begin!=contacts.points||data.end!=contacts.points+8||
       data.capacity!=contacts.points+8||data.count<0||data.count>8||(!hit&&data.count))return result;
    float depth=0;
    for(int i=0;i<data.count;++i){
        const auto& contact=contacts.points[i];
        if(!finite(contact.point)||!finite(contact.normal)||!std::isfinite(contact.depth)||contact.depth<=0||contact.depth>.25f)return result;
        depth=std::max(depth,contact.depth);
    }
    return {true,hit,depth};
}
struct ShapeQueryBodies {
    const void* bodies[64]{};
    unsigned count=0;
    unsigned nullCallbacks217=0,overflowCallbacks217=0;
    bool incomplete=false;
    static void collect(const void* body,void* context) {
        auto& scan=*static_cast<ShapeQueryBodies*>(context);
        if(!body){++scan.nullCallbacks217;scan.incomplete=true;return;}
        for(unsigned i=0;i<scan.count;++i)if(scan.bodies[i]==body)return;
        if(scan.count==64){++scan.overflowCallbacks217;scan.incomplete=true;return;}
        scan.bodies[scan.count++]=body;
    }
};
inline ShapeQuery queryNativePair(NativeShapeCollision query,void* world,void* a,const Matrix& poseA,void* b,const Matrix& poseB,bool correct=false) {
    if(!query||!world||!a||!b||!rigidMatrix(poseA)||!rigidMatrix(poseB))return ShapeQuery::Invalid;
    struct GuardedPoint {NativeCollisionPoint value;uint64_t sentinel=0x517ce80dda381b29ull;} point;
    NativeCollisionData data;data.begin=&point.value;data.end=data.capacity=&point.value+1;
    const bool hit=query(world,a,&poseA,b,&poseB,&data,1,correct,0);
    if(point.sentinel!=0x517ce80dda381b29ull||data.begin!=&point.value||data.end!=&point.value+1||
       data.capacity!=&point.value+1||data.count<0||data.count>1)return ShapeQuery::Invalid;
    if(data.count&&(!finite(point.value.point)||!finite(point.value.normal)||!std::isfinite(point.value.depth)))return ShapeQuery::Invalid;
    // Newton can report touching compound children while HPL writes no
    // nonzero-depth points. The native hit still blocks hand expansion.
    return hit?ShapeQuery::Hit:data.count?ShapeQuery::Invalid:ShapeQuery::Clear;
}
}
