// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R37 U1 (render coherence; user on 1421: held keys and other items "lerp" with the
// hand, the crosshair flickers, the dog tag grip grabs air, grip zones lag, the
// insertion pose flickers). Pure helpers shared by the render path
// (native_hands.cpp, script_bridge.cpp) and its unit test.
#include "vr_math.h"
#include "hand_frame.h"
#include <algorithm>
#include <cmath>
namespace bvr {
// The carried-tool anchor weight (native_hands.cpp ToolAnchor): 1 = the hand and
// its script-placed item are drawn on this render's controller, 0 = on the
// physical hand body. R36 rule kept: a carried tool really pressed against
// something (contact AND > 3 cm short, nativeHandFreeAtPose) stops there.
// R37 (1421 headset log: `full=233/240 minWeight=0.14` in nearly every window):
// one refused render after a ~52 ms display-time step dropped the weight
// 1 -> 0.14 (the hand and item drawn 86% of the way onto the trailing body, then
// eased back over 6 renders). Now:
//  - the weight only falls after two CONSECUTIVE refused renders (a single
//    refusal holds it), and
//  - one render moves the weight by at most one nominal 60 Hz frame (dt cap),
//    so a hitch can never jump it;
//  - after a gap (first render of a tool, or > 250 ms without one) the weight
//    starts where this render's verdict puts it (1 free, 0 pressed): no ease in
//    from the physical body for a hand that is free.
struct CarriedAnchorEase {float weight=0;unsigned refusals=0;};
inline constexpr float carriedAnchorEaseSeconds=.060f;
inline constexpr float carriedAnchorMaxStep=1.f/60.f;
inline constexpr float carriedAnchorGapSeconds=.25f;
// dt: seconds of display time since the previous render of this anchor (<0: none).
// hold: dt is not counted this render (a replacement body still warming).
inline void stepCarriedAnchor(CarriedAnchorEase& a,bool freeNow,float dt,bool hold){
    if(!(dt>=0.f)||dt>carriedAnchorGapSeconds){a.weight=freeNow?1.f:0.f;a.refusals=freeNow?0u:1u;return;}
    if(hold)return;
    dt=std::min(dt,carriedAnchorMaxStep);
    if(freeNow){a.refusals=0;a.weight=std::min(1.f,a.weight+dt/carriedAnchorEaseSeconds);return;}
    if(a.refusals<1000)++a.refusals;
    if(a.refusals>=2)a.weight=std::max(0.f,a.weight-dt/carriedAnchorEaseSeconds);
}
// A pose published in a physics frame at script time (`published`, with that
// frame's pose `frameThen`) recomposed on the same frame now (`frameNow`) and
// moved to where the frame is DRAWN this render (`correction`: drawn = correction x
// physics, identity when the render draws the physics pose).
inline Matrix recomposeOnDrawnFrame(const Matrix& published,const Matrix& frameThen,const Matrix& frameNow,const Matrix& correction){
    return multiply(correction,multiply(frameNow,multiply(inverseRigid(frameThen),published)));
}
// Inverse of an affine matrix (rotation x scale + translation; drawn mesh/bone
// matrices may carry an item's authored scale). Identity when singular.
inline Matrix inverseAffine(const Matrix& m){
    const float a=m.m[0],b=m.m[1],c=m.m[2],d=m.m[4],e=m.m[5],f=m.m[6],g=m.m[8],h=m.m[9],i=m.m[10];
    const float A=e*i-f*h,B=-(d*i-f*g),C=d*h-e*g,det=a*A+b*B+c*C;
    Matrix r=identity();if(!(std::fabs(det)>1e-12f))return r;
    const float s=1.f/det;
    r.m[0]=A*s;r.m[1]=-(b*i-c*h)*s;r.m[2]=(b*f-c*e)*s;
    r.m[4]=B*s;r.m[5]=(a*i-c*g)*s;r.m[6]=-(a*f-c*d)*s;
    r.m[8]=C*s;r.m[9]=-(a*h-b*g)*s;r.m[10]=(a*e-b*d)*s;
    const Vec3 t{m.m[3],m.m[7],m.m[11]};
    r.m[3]=-(r.m[0]*t.x+r.m[1]*t.y+r.m[2]*t.z);r.m[7]=-(r.m[4]*t.x+r.m[5]*t.y+r.m[6]*t.z);r.m[11]=-(r.m[8]*t.x+r.m[9]*t.y+r.m[10]*t.z);
    return r;
}
// A point relative to a ray/axis frame: `origin` + t x `axis` (axis unit).
// along: t (m); lateral: distance to the line (m).
inline bool axisSplit(Vec3 origin,Vec3 axis,Vec3 point,float& along,float& lateral){
    const float n=std::sqrt(dot(axis,axis));
    if(!(n>1e-6f))return false;
    axis={axis.x/n,axis.y/n,axis.z/n};
    const Vec3 d=subtract(point,origin);along=dot(d,axis);
    const Vec3 c{d.x-axis.x*along,d.y-axis.y*along,d.z-axis.z*along};
    lateral=std::sqrt(dot(c,c));
    return std::isfinite(along)&&std::isfinite(lateral);
}
}
