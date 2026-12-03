// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_fingers.h"
#include "hand_collision.h"
#include "native_collision_query.h"
namespace bvr {
// Borrowed shapes only. The native owner must validate current world/body
// lifetime and run this outside physics/destruction. Both shape arrays belong
// to that world: exact fitted capsules and persistent +2.5 mm guard capsules.
inline bool queryHeldFingerPose(NativeShapeCollision query,void* world,unsigned fit,
    const Matrix& hand,const float (&curl)[19],uint32_t mask,void* const (&exact)[19],
    void* const (&guard)[19],void* object,const Matrix& objectPose,HeldFingerSample& out,int* failure=nullptr) {
    out={};
    if(failure)*failure=1;
    if(!query||!world||fit>=4||!mask||(mask&~0x7ffffu)||!object||!rigidMatrix(hand)||!rigidMatrix(objectPose))return false;
    Matrix local[19];HandCollisionPose collision;
    if(failure)*failure=2;
    for(float value:curl)if(!std::isfinite(value)||value<0||value>1)return false;
    const auto needed=mask==0x7ffffu?mask:fingerPoseDependencies(fit,mask);
    if(!handPoseFromJointWeights(fit%2,curl,local,needed)||!handCollisionPose(fit,local,collision,mask))return false;
    HeldFingerSample result;
    for(unsigned i=0;i<19;++i)if(mask&(1u<<i)) {
        if(failure)*failure=100+int(i);
        if(!exact[i]||!guard[i])return false;
        const auto pose=multiply(hand,collision.fingers[i]);
        const auto contact=queryNativePenetration(query,world,exact[i],pose,object,objectPose);
        if(failure)*failure=200+int(i);
        if(!contact.valid)return false;
        result.depth[i]=contact.depth;
        const auto margin=queryNativePair(query,world,guard[i],pose,object,objectPose);
        if(failure)*failure=300+int(i);
        if(margin==ShapeQuery::Invalid)return false;
        result.guardClear[i]=margin==ShapeQuery::Clear;
    }
    if(failure)*failure=0;out=result;return true;
}
}
