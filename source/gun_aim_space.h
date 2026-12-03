// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_world_query.h"
namespace bvr {
// R88l: the VR pose is the gun bore box (weapon_trigger_patches.py BunkerVRBorePose), not the camera box.
enum class GunAimSpace {Invalid=-1,Clear=0,Blocked=1};
inline GunAimSpace queryGunAimSpace(NativeWorldCollision query,void* world,void* shape,
    const Matrix& pose,HeldObstacleClassifier classify,void* context) {
    if(!query||!world||!shape||!rigidMatrix(pose)||!classify)return GunAimSpace::Invalid;
    HeldWorldCollector::Table table{nullptr,HeldWorldCollector::collect};
    HeldWorldCollector collector;collector.table=&table;collector.classify=classify;collector.context=context;
    Vec3 push{};
    // Bunker 0x69ae10 script flags, not the held-object helper's character flag.
    const bool hit=query(world,&push,shape,&pose,nullptr,0,0,0,&collector,0,0,1,0xffffffffu,0,0)!=0;
    if(collector.invalid||!finite(push)||(hit&&!collector.count)||(!hit&&collector.count))return GunAimSpace::Invalid;
    return hit&&collector.solid?GunAimSpace::Blocked:GunAimSpace::Clear;
}
}
