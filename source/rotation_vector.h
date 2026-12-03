// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include <algorithm>
namespace bvr {
// Shortest world-space rotation vector. The reference sin(angle) measure is
// suitable near alignment but vanishes at 180 degrees; using it for either
// deadband or convergence can incorrectly freeze an inverted held object.
// Callers validate both rigid matrices before entering this calculation.
inline Vec3 worldRotationVector(const Matrix& from,const Matrix& to) {
    const Matrix r=multiply(to,inverseRigid(from));
    float q[4]{};
    const float trace=r.m[0]+r.m[5]+r.m[10];
    if(trace>0) {
        const float s=2*std::sqrt(std::max(0.f,1+trace));
        q[3]=s*.25f;q[0]=(r.m[9]-r.m[6])/s;
        q[1]=(r.m[2]-r.m[8])/s;q[2]=(r.m[4]-r.m[1])/s;
    } else {
        unsigned i=0;if(r.m[5]>r.m[0])i=1;if(r.m[10]>r.m[i*5])i=2;
        const unsigned j=(i+1)%3,k=(i+2)%3;
        const float s=2*std::sqrt(std::max(0.f,1+r.m[i*5]-r.m[j*5]-r.m[k*5]));
        q[i]=s*.25f;q[j]=(r.m[j*4+i]+r.m[i*4+j])/s;
        q[k]=(r.m[k*4+i]+r.m[i*4+k])/s;q[3]=(r.m[k*4+j]-r.m[j*4+k])/s;
    }
    if(q[3]<0)for(float& v:q)v=-v;
    const float length=std::sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]);
    const float scale=length>1e-7f?2*std::atan2(length,q[3])/length:2.f;
    return {q[0]*scale,q[1]*scale,q[2]*scale};
}
// Rotation matrix (row-major, column vectors) for a world rotation vector.
inline Matrix rotationVectorMatrix(const Vec3& v) {
    Matrix r=identity();
    const float angle=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);
    if(!(angle>1e-7f))return r;
    const float x=v.x/angle,y=v.y/angle,z=v.z/angle,c=std::cos(angle),s=std::sin(angle),t=1-c;
    r.m[0]=t*x*x+c;r.m[1]=t*x*y-s*z;r.m[2]=t*x*z+s*y;
    r.m[4]=t*x*y+s*z;r.m[5]=t*y*y+c;r.m[6]=t*y*z-s*x;
    r.m[8]=t*x*z-s*y;r.m[9]=t*y*z+s*x;r.m[10]=t*z*z+c;
    return r;
}
// Rigid blend from `a` (t = 0) to `b` (t = 1) along the shortest rotation;
// translation is linear. Display use only (Alyx-style pickup pose slerp).
inline Matrix blendRigid(const Matrix& a,const Matrix& b,float t) {
    t=std::clamp(t,0.f,1.f);
    if(t<=0)return a;
    if(t>=1)return b;
    const Vec3 v=worldRotationVector(a,b);
    Matrix out=multiply(rotationVectorMatrix({v.x*t,v.y*t,v.z*t}),a);
    out.m[3]=a.m[3]+(b.m[3]-a.m[3])*t;out.m[7]=a.m[7]+(b.m[7]-a.m[7])*t;out.m[11]=a.m[11]+(b.m[11]-a.m[11])*t;
    return out;
}
}
