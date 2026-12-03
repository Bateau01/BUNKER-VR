// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_collision_query.h"
namespace bvr {
// Bunker 140384e90. The script wrappers 14069ae10/14069aed0 establish
// argument order; unlike SOMA, character and collision-priority arguments
// precede the contact limit. Native callback virtual slot 1 receives the body.
using NativeWorldCollision=uint64_t (*)(void*,Vec3*,void*,const Matrix*,void*,
    uint8_t,uint8_t,uint8_t,void*,uint8_t,int,int,uint32_t,int,uint8_t);
enum class HeldObstacle {Solid,Ignore,FreeHand};
using HeldObstacleClassifier=HeldObstacle (*)(void*,void*);
struct HeldWorldCollector {
    using Callback=void (*)(HeldWorldCollector*,void*,const NativeCollisionData*);
    struct Table {void* destructor=nullptr;Callback contact=nullptr;};
    Table* table=nullptr;
    HeldObstacleClassifier classify=nullptr;
    void* context=nullptr;
    void* bodies[16]{};
    unsigned count=0,solid=0,freeHands=0;
    bool invalid=false;
    static void collect(HeldWorldCollector* self,void* body,const NativeCollisionData*) {
        if(!self||!body){if(self)self->invalid=true;return;}
        for(unsigned i=0;i<self->count;++i)if(self->bodies[i]==body)return;
        if(self->count==16){self->invalid=true;return;}
        self->bodies[self->count++]=body;
        // Unknown owner is solid. The classifier must use only current live
        // wrapper identities; cached Newton handles must never be dereferenced.
        const auto kind=self->classify?self->classify(self->context,body):HeldObstacle::Solid;
        if(kind!=HeldObstacle::Ignore)++self->solid;
        if(kind==HeldObstacle::FreeHand)++self->freeHands;
    }
};
static_assert(offsetof(HeldWorldCollector,table)==0);
static_assert(offsetof(HeldWorldCollector::Table,contact)==sizeof(void*));
struct HeldWorldContact {
    ShapeQuery state=ShapeQuery::Invalid;Vec3 push{};bool mixedIgnored=false,freeHandOnly=false;
    // Ephemeral identities for this synchronous query only; never dereferenced.
    void* bodies[16]{};unsigned count=0;
};
inline HeldWorldContact queryHeldWorld(NativeWorldCollision query,void* world,void* shape,
    const Matrix& pose,void* heldBody,HeldObstacleClassifier classify=nullptr,void* context=nullptr) {
    HeldWorldContact result;
    if(!query||!world||!shape||!heldBody||!rigidMatrix(pose))return result;
    HeldWorldCollector::Table table{nullptr,HeldWorldCollector::collect};
    HeldWorldCollector collector;collector.table=&table;collector.classify=classify;collector.context=context;
    Vec3 push{};
    const bool hit=query(world,&push,shape,&pose,heldBody,0,0,0,&collector,1,0,1,0xffffffffu,0,0)!=0;
    if(collector.invalid||!finite(push)||(!hit&&collector.count))return result;
    // Native hits without an attributed body cannot prove clearance.
    if(hit&&!collector.count)return result;
    if(!hit||!collector.solid){result.state=ShapeQuery::Clear;return result;}
    result.state=ShapeQuery::Hit;result.push=push;
    result.count=collector.count;
    for(unsigned i=0;i<collector.count;++i)result.bodies[i]=collector.bodies[i];
    result.mixedIgnored=collector.solid!=collector.count;
    result.freeHandOnly=collector.solid==collector.freeHands;return result;
}
inline bool heldPushNonworsening(Vec3 previous,Vec3 candidate) {
    return finite(previous)&&finite(candidate)&&
        (previous.x!=0||previous.y!=0||previous.z!=0)&&
        previous.x*candidate.x>=0&&previous.y*candidate.y>=0&&previous.z*candidate.z>=0&&
        std::fabs(candidate.x)<=std::fabs(previous.x)+.0008f&&
        std::fabs(candidate.y)<=std::fabs(previous.y)+.0008f&&
        std::fabs(candidate.z)<=std::fabs(previous.z)+.0008f;
}
inline bool heldDepartureCompatible(const HeldWorldContact& previous,const HeldWorldContact& candidate) {
    if(previous.state!=ShapeQuery::Hit||candidate.state!=ShapeQuery::Hit||
       previous.mixedIgnored||candidate.mixedIgnored||previous.count!=1||candidate.count!=1||
       !heldPushNonworsening(previous.push,candidate.push))return false;
    // Multiple-body aggregate push can hide increasing penetration of one
    // obstacle behind decreasing penetration of another. Require one body.
    for(unsigned i=0;i<candidate.count;++i) {
        if(!candidate.bodies[i])return false;
        bool known=false;
        for(unsigned j=0;j<previous.count;++j)if(candidate.bodies[i]==previous.bodies[j])known=true;
        if(!known)return false;
    }
    return true;
}
}
