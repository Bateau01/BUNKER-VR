// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_anchor.h"
#include "mechanism_grip.h"
#include <cmath>
namespace bvr {
// R29 (user: a chair held in both hands rotated in "jitter steps"; SOMA
// H57.55EF drives one target from both hands). One object pose from two hands
// holding the same rigid body:
//  - orientation: the rigid blend of the two single-hand object targets, then
//    turned by the shortest arc that lays the object's line between its two grip
//    points along the line between the two hands' grip points (so moving the
//    hands in opposite directions turns the object, as it does in real hands);
//  - position: the midpoint of the two grip points sits at the midpoint of the
//    two hands' grip points.
// objectA/B: each hand's single-hand object target; pointA/B: that hand's grip
// point in world (HeldAnchor::target outputs).
inline Matrix shortestArc(Vec3 from,Vec3 to){
    Matrix r=identity();
    if(!unit(from)||!unit(to))return r;
    const float c=std::clamp(dot(from,to),-1.f,1.f);
    Vec3 axis=cross(from,to);
    float s=std::sqrt(dot(axis,axis));
    if(s<1e-6f){
        if(c>0)return r;
        // Opposite: any axis perpendicular to `from`.
        axis=std::fabs(from.x)<.9f?cross(from,{1,0,0}):cross(from,{0,1,0});
        if(!unit(axis))return r;
        s=0;   // angle pi: sin 0, cos -1
    }else axis={axis.x/s,axis.y/s,axis.z/s};
    const float t=1.f-c,x=axis.x,y=axis.y,z=axis.z;
    r.m[0]=t*x*x+c;  r.m[1]=t*x*y-s*z;r.m[2]=t*x*z+s*y;
    r.m[4]=t*x*y+s*z;r.m[5]=t*y*y+c;  r.m[6]=t*y*z-s*x;
    r.m[8]=t*x*z-s*y;r.m[9]=t*y*z+s*x;r.m[10]=t*z*z+c;
    return r;
}
inline bool twoHandObjectTarget(const Matrix& objectA,Vec3 pointA,const Matrix& objectB,Vec3 pointB,Matrix& out){
    if(!rigidMatrix(objectA)||!rigidMatrix(objectB)||!finite(pointA)||!finite(pointB))return false;
    // Grip points in the object's own frame (constant for each hand's hold).
    const Vec3 localA=transform(inverseRigid(objectA),pointA),localB=transform(inverseRigid(objectB),pointB);
    Matrix blended;
    if(!blendRigid(objectA,objectB,.5f,blended))return false;
    Matrix rotation=blended;rotation.m[3]=rotation.m[7]=rotation.m[11]=0;
    const Vec3 between=subtract(localB,localA);
    Matrix oriented=rotation;
    if(dot(between,between)>.02f*.02f){
        Vec3 current=rotateVector(rotation,between),wanted=subtract(pointB,pointA);
        // R88ac (user on 1922: two-hand holds "more exaggerated, like magnets" with the hands close; see
        // two_hand_aim.h TwoHandAimLimits): the line between the hands steers fully from 30 cm apart and fades out
        // to 10 cm, where the object follows the blend of the two hands' own targets. Never more sensitive than
        // a 30 cm spread; 30 cm and more unchanged.
        const float spread=std::sqrt(dot(wanted,wanted));
        const float steer=std::clamp((spread-.10f)/.20f,0.f,1.f);
        if(spread>.02f&&steer>0.f&&unit(current)&&unit(wanted)){
            Vec3 partial=added(scaled(current,1.f-steer),scaled(wanted,steer));
            if(steer>=1.f)partial=wanted;
            if(unit(partial))oriented=multiply(shortestArc(current,partial),rotation);
        }
    }
    const Vec3 localMid=scaled(added(localA,localB),.5f),worldMid=scaled(added(pointA,pointB),.5f);
    const Vec3 at=subtract(worldMid,rotateVector(oriented,localMid));
    oriented.m[3]=at.x;oriented.m[7]=at.y;oriented.m[11]=at.z;
    if(!rigidifyNearRigid(oriented))return false;
    out=oriented;return true;
}
}
