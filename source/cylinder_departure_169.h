// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_sweep.h"
namespace bvr {
struct CylinderContact169 {Vec3 point{},normal{};float depth=0;};
// Raw Newton normals point toward the first shape (the stationary hand).
// A zero-depth Hit remains contact; it supplies no normal by itself.
inline bool cylinderManifoldDeparture169(const Matrix& from,const Matrix& to,
    const CylinderContact169* contacts,unsigned count,bool atCandidate){
    if(!rigidMatrix(from)||!rigidMatrix(to)||!contacts||!count||count>=128)return false;
    const Matrix delta=atCandidate?multiply(from,inverseRigid(to)):multiply(to,inverseRigid(from));
    for(unsigned i=0;i<count;++i){
        const auto& c=contacts[i];const float n2=dot(c.normal,c.normal);
        if(!finite(c.point)||!finite(c.normal)||!std::isfinite(c.depth)||c.depth<0||c.depth>.25f||
           !std::isfinite(n2)||std::fabs(n2-1.f)>.001f)return false;
        const auto other=transform(delta,c.point);
        const auto movement=atCandidate?subtract(c.point,other):subtract(other,c.point);
        // Strict separation only: no zero/tangent/unknown direction grant.
        if(!finite(movement)||!(dot(movement,c.normal)<0))return false;
    }
    return true;
}
}
