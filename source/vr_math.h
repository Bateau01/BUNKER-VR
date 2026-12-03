// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <initializer_list>

namespace bvr {
struct Vec3 {float x=0,y=0,z=0;};
struct Quat {float x=0,y=0,z=0,w=1;};
// HPL row-major storage, column-vector multiplication. Translation is 3/7/11.
struct Matrix {float m[16]{};};
inline Matrix identity() {Matrix a{};a.m[0]=a.m[5]=a.m[10]=a.m[15]=1;return a;}
inline bool finite(Vec3 v) {return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
inline Matrix multiply(const Matrix& a,const Matrix& b) {
    Matrix c{};
    for(unsigned r=0;r<4;++r) for(unsigned k=0;k<4;++k)
        for(unsigned j=0;j<4;++j) c.m[r*4+k]+=a.m[r*4+j]*b.m[j*4+k];
    return c;
}
inline Vec3 transform(const Matrix& a,Vec3 v) {
    return {a.m[0]*v.x+a.m[1]*v.y+a.m[2]*v.z+a.m[3],
            a.m[4]*v.x+a.m[5]*v.y+a.m[6]*v.z+a.m[7],
            a.m[8]*v.x+a.m[9]*v.y+a.m[10]*v.z+a.m[11]};
}
inline bool poseMatrix(Quat q,Vec3 p,Matrix& result) {
    double n=double(q.x)*q.x+double(q.y)*q.y+double(q.z)*q.z+double(q.w)*q.w;
    if(!finite(p)||!std::isfinite(n)||n<1e-12) return false;
    float s=static_cast<float>(1/std::sqrt(n));
    q.x*=s;q.y*=s;q.z*=s;q.w*=s;
    Matrix a=identity();
    a.m[0]=1-2*(q.y*q.y+q.z*q.z);a.m[1]=2*(q.x*q.y-q.z*q.w);a.m[2]=2*(q.x*q.z+q.y*q.w);
    a.m[4]=2*(q.x*q.y+q.z*q.w);a.m[5]=1-2*(q.x*q.x+q.z*q.z);a.m[6]=2*(q.y*q.z-q.x*q.w);
    a.m[8]=2*(q.x*q.z-q.y*q.w);a.m[9]=2*(q.y*q.z+q.x*q.w);a.m[10]=1-2*(q.x*q.x+q.y*q.y);
    a.m[3]=p.x;a.m[7]=p.y;a.m[11]=p.z;result=a;return true;
}
inline Matrix inverseRigid(const Matrix& a) {
    Matrix b=identity();
    for(unsigned r=0;r<3;++r) for(unsigned c=0;c<3;++c) b.m[4*r+c]=a.m[4*c+r];
    for(unsigned r=0;r<3;++r) b.m[4*r+3]=-(b.m[4*r]*a.m[3]+b.m[4*r+1]*a.m[7]+b.m[4*r+2]*a.m[11]);
    return b;
}
// Right-handed asymmetric perspective, -Z forward. HPL supports both depth
// conventions; OpenGL's native camera uses minus-one-to-one. No transpose here.
inline bool perspective(float left,float right,float up,float down,float nearClip,float farClip,
                        bool zeroToOne,bool infinite,Matrix& result) {
    constexpr float limit=1.57079632679f;
    for(float angle:{left,right,up,down})
        if(!std::isfinite(angle)||angle<=-limit||angle>=limit) return false;
    if(!std::isfinite(nearClip)||nearClip<=0||(!infinite&&(!std::isfinite(farClip)||farClip<=nearClip))) return false;
    double l=std::tan(double(left)),r=std::tan(double(right)),u=std::tan(double(up)),d=std::tan(double(down));
    if(r-l<1e-6||u-d<1e-6) return false;
    Matrix a{};
    a.m[0]=float(2/(r-l));a.m[2]=float((r+l)/(r-l));
    a.m[5]=float(2/(u-d));a.m[6]=float((u+d)/(u-d));a.m[14]=-1;
    if(infinite) {a.m[10]=-1;a.m[11]=-(zeroToOne?1.f:2.f)*nearClip;}
    else {
        double range=double(farClip)-nearClip;
        a.m[10]=float(-(double(farClip)+(zeroToOne?0:nearClip))/range);
        a.m[11]=float(-(zeroToOne?1.0:2.0)*double(farClip)*nearClip/range);
    }
    for(float value:a.m) if(!std::isfinite(value)) return false;
    result=a;return true;
}
}
