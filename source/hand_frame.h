// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"

namespace bvr {
inline Vec3 subtract(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline bool unit(Vec3& v) {
    float n=dot(v,v);if(!std::isfinite(n)||n<1e-8f)return false;
    float s=1.f/std::sqrt(n);v={v.x*s,v.y*s,v.z*s};return true;
}
// Match anatomical landmarks independently for each hand. No mirrored right
// mesh, controller-model orientation guess or user-height scaling is involved.
inline bool palmFrame(Vec3 wrist,Vec3 index,Vec3 middle,Vec3 little,Matrix& result) {
    if(!finite(wrist)||!finite(index)||!finite(middle)||!finite(little))return false;
    Vec3 forward=subtract(middle,wrist),right=subtract(index,little);
    if(!unit(forward))return false;
    float projection=dot(right,forward);
    right={right.x-projection*forward.x,right.y-projection*forward.y,right.z-projection*forward.z};
    if(!unit(right))return false;
    Vec3 back=cross(right,forward);if(!unit(back))return false;
    Matrix frame=identity();float x[]{right.x,right.y,right.z},y[]{forward.x,forward.y,forward.z},z[]{back.x,back.y,back.z};
    for(unsigned r=0;r<3;++r){frame.m[r*4]=x[r];frame.m[r*4+1]=y[r];frame.m[r*4+2]=z[r];}
    frame.m[3]=wrist.x;frame.m[7]=wrist.y;frame.m[11]=wrist.z;result=frame;return true;
}
}
