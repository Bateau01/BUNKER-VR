// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_anchor.h"
#include "ammunition_collision.generated.h"
namespace bvr {
// Same-press contact continuity for verified live ammo. Bound movement of
// EVERY hull vertex, rather than rejecting a tiny round for rotation alone.
// Convex interpolation bounds the displacement of all enclosed points too.
inline bool ammunitionContactTravel697(unsigned index,const Matrix& before,const Matrix& after) {
    if((index!=0&&index!=2)||!rigidMatrix(before)||!rigidMatrix(after))return false;
    const auto& profile=authoredAmmunition::profiles[index];
    unsigned count=0;
    for(unsigned s=0;s<profile.sectionCount;++s){
        const auto& section=profile.sections[s];
        for(unsigned i=0;i<section.count;++i){
            const Vec3 local{section.vertices[3*i]-profile.center[0],
                section.vertices[3*i+1]-profile.center[1],section.vertices[3*i+2]-profile.center[2]};
            const auto delta=subtract(transform(after,local),transform(before,local));
            if(!finite(delta)||dot(delta,delta)>.03f*.03f)return false;
            ++count;
        }
    }
    return count!=0;
}
}
