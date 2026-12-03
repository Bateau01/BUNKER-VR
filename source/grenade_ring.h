// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "grenade_ring.generated.h"
#include "gas_grenade_ring.generated.h"
#include "hand_surface.h"
namespace bvr {
// Detection only. This does not create a Newton collider or grant permission
// to pull. Query the physical fingertip in the current animated ring frame.
template<size_t V,size_t I> inline bool nearestPinRingSurface(const Vec3 (&points)[V],const uint16_t (&indices)[I],
    const Matrix& ringWorld,Vec3 fingertip,HandSurfacePoint& out) {
    if(!rigidMatrix(ringWorld)||!finite(fingertip))return false;
    const Vec3 local=transform(inverseRigid(ringWorld),fingertip);
    HandSurfacePoint best;best.distance=std::numeric_limits<float>::infinity();
    constexpr size_t count=I;
    constexpr size_t vertices=V;
    static_assert(count%3==0);
    for(size_t i=0;i<count;i+=3){
        const auto a=indices[i],b=indices[i+1],c=indices[i+2];
        if(a>=vertices||b>=vertices||c>=vertices)return false;
        auto candidate=nearestTriangle(local,points[a],points[b],points[c]);
        if(candidate.distance<best.distance){best=candidate;best.triangle=static_cast<unsigned>(i/3);}
    }
    if(!std::isfinite(best.distance))return false;
    best.point=transform(ringWorld,best.point);out=best;return true;
}
inline bool nearestGrenadeRing(const Matrix& ringWorld,Vec3 fingertip,HandSurfacePoint& out,unsigned kind=0) {
    if(kind==0)return nearestPinRingSurface(grenadeRingVertices,grenadeRingIndices,ringWorld,fingertip,out);
    if(kind==1)return nearestPinRingSurface(gasGrenadeRingVertices,gasGrenadeRingIndices,ringWorld,fingertip,out);
    return false;
}
inline float pinShaftLength(unsigned kind){return kind==0?grenadePinShaftLength:kind==1?gasGrenadePinShaftLength:-1.f;}
inline Vec3 pinRingCentre(unsigned kind){return kind==1?gasGrenadeRingBoundsCentre:grenadeRingBoundsCentre;}
}
