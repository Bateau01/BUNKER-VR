// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cmath>
namespace bvr {
// The eye centre as the same neck would place it at level gaze (OpenXR LOCAL
// metres; rotation columns m[0..10], translation m[3]/m[7]/m[11]). Pitching or
// rolling the head about the cervical pivot moves the eyes ~5-11 cm forward and
// ~9-19 cm down; that is not a body step, a crouch or a torso motion. The pivot
// is 10 cm below and 9 cm behind the eyes in VIEW axes (+Y up, -Z forward). The
// result equals the eye position whenever the head is level, so references
// taken from the eyes stay consistent. Used by roomscale/crouch (head travel)
// and, since R87, by the body-slot frame (holsters ride the neck, not the eyes).
// Near-vertical gaze: the horizontal "back" direction comes from the view Z and
// view Y axes together (Zh - sign(Z.y)*Yh never vanishes without extreme roll),
// so looking straight down at a hip holster no longer drops the point back to
// the raw eye (a 19 cm step in the pre-R87 fallback).
// R87e: the cervical pivot itself (eye centre minus the view-axes offset). It
// does not move when the head yaws, pitches or rolls about the neck.
inline Vec3 neckPivot(const Matrix& head){
    constexpr float oy=-.10f,oz=.09f;
    return {head.m[3]+head.m[1]*oy+head.m[2]*oz,head.m[7]+head.m[5]*oy+head.m[6]*oz,head.m[11]+head.m[9]*oy+head.m[10]*oz};
}
// The eye centre a level head facing `yaw` (OpenXR yaw, +Z back = (sin,0,cos))
// would have on that neck: the body-frame anchor, invariant to head-only looks.
inline Vec3 torsoEyeAnchor(Vec3 neck,float yaw){
    return {neck.x-.09f*std::sin(yaw),neck.y+.10f,neck.z-.09f*std::cos(yaw)};
}
inline Vec3 levelHeadPosition(const Matrix& head){
    constexpr float oy=-.10f,oz=.09f;
    const Vec3 eye{head.m[3],head.m[7],head.m[11]};
    const Vec3 tilted{head.m[1]*oy+head.m[2]*oz,head.m[5]*oy+head.m[6]*oz,head.m[9]*oy+head.m[10]*oz};
    float bx=head.m[2],bz=head.m[10];
    if(std::hypot(bx,bz)<.5f){
        const float s=head.m[6]>0?1.f:-1.f;
        bx-=s*head.m[1];bz-=s*head.m[9];
    }
    const float hz=std::hypot(bx,bz);
    if(!(hz>.05f)||!finite(tilted)||!finite(eye))return eye;
    const Vec3 level{bx/hz*oz,oy,bz/hz*oz};
    return {eye.x+tilted.x-level.x,eye.y+tilted.y-level.y,eye.z+tilted.z-level.z};
}
}
