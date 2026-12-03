// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include "vr_math.h"
#include "camera_lease.h"
namespace bvr {
// The accepted surface point follows the physical palm, independently of
// changes in finger articulation. All matrices and points are metric world
// space; the stored point is local to the collision-displaced hand root.
class PullContact {
    uint64_t epoch_=0,generation_=0,stamp_=0;
    EntityIdentity owner_{};Vec3 local_{};bool active_=false;
public:
    void clear(){active_=false;epoch_=generation_=stamp_=0;owner_={};local_={};}
    bool active()const{return active_;}
    bool acquire(uint64_t epoch,uint64_t generation,EntityIdentity owner,uint64_t now,
                 const Matrix& physicalRoot,Vec3 point){
        clear();if(!epoch||!generation||!rigidMatrix(physicalRoot)||!finite(point))return false;
        local_=transform(inverseRigid(physicalRoot),point);if(!finite(local_))return false;
        epoch_=epoch;generation_=generation;owner_=owner;stamp_=now;active_=true;return true;
    }
    bool sample(uint64_t epoch,uint64_t generation,EntityIdentity owner,uint64_t now,
                const Matrix& physicalRoot,Vec3& point){
        if(!active_||epoch!=epoch_||generation!=generation_||owner!=owner_||now<stamp_||
           now-stamp_>100||!rigidMatrix(physicalRoot)){clear();return false;}
        point=transform(physicalRoot,local_);if(!finite(point)){clear();return false;}
        stamp_=now;return true;
    }
};
}
