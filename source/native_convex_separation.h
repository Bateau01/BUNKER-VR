// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_collision_query.h"
#include <algorithm>
#include <limits>
namespace bvr {
using NewtonClosestPoint=int (*)(const void*,const void*,const float*,const void*,const float*,float*,float*,float*,int);
using NewtonSupportVertex=void (*)(const void*,const float*,float*);
// Caller must verify both native collision kinds are supported convex shapes.
// Newton's zero result also covers unsupported pairs; never use it to certify
// separation or dispatch it to unverified mesh/heightfield/compound layouts.
inline ShapeQuery nativeConvexSeparation(NewtonClosestPoint query,NewtonSupportVertex support,const void* world,
    const void* a,const Matrix& poseA,const void* b,const Matrix& poseB,Vec3 translationA={}) {
    if(!query||!support||!world||!a||!b||!finite(translationA)||!rigidMatrix(poseA)||!rigidMatrix(poseB))return ShapeQuery::Invalid;
    float ma[16],mb[16];
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){ma[r*4+c]=poseA.m[c*4+r];mb[r*4+c]=poseB.m[c*4+r];}
    const float nan=std::numeric_limits<float>::quiet_NaN();
    float pa[4]{nan,nan,nan,0},pb[4]{nan,nan,nan,0},normal[4]{nan,nan,nan,0};
    const int separated=query(world,a,ma,b,mb,pa,pb,normal,0);
    if(!separated)return ShapeQuery::Hit; // Intersection or uncertainty blocks.
    if(separated!=1)return ShapeQuery::Invalid;
    const Vec3 p{pa[0],pa[1],pa[2]},q{pb[0],pb[1],pb[2]};
    Vec3 n{normal[0],normal[1],normal[2]};
    if(!finite(p)||!finite(q)||!unit(n))return ShapeQuery::Invalid;
    auto d=subtract(q,p);
    if(!unit(d))return ShapeQuery::Hit;
    if(dot(n,d)<0){n.x=-n.x;n.y=-n.y;n.z=-n.z;}
    // ClosestPoint's points are approximate. The shipped DLL reports a
    // nonzero point distance even at a verified touching capsule/box pair.
    // Certify an actual separating plane with exact support vertices instead.
    for(const Vec3 direction:{d,n}) {
        const auto localDirection=[](const Matrix& pose,Vec3 v){return Vec3{
            pose.m[0]*v.x+pose.m[4]*v.y+pose.m[8]*v.z,
            pose.m[1]*v.x+pose.m[5]*v.y+pose.m[9]*v.z,
            pose.m[2]*v.x+pose.m[6]*v.y+pose.m[10]*v.z};};
        const auto da=localDirection(poseA,direction),db=localDirection(poseB,{-direction.x,-direction.y,-direction.z});
        const float va[4]{da.x,da.y,da.z,0},vb[4]{db.x,db.y,db.z,0};
        float sa[4]{nan,nan,nan,0},sb[4]{nan,nan,nan,0};support(a,va,sa);support(b,vb,sb);
        const Vec3 la{sa[0],sa[1],sa[2]},lb{sb[0],sb[1],sb[2]};
        if(!finite(la)||!finite(lb))return ShapeQuery::Invalid;
        const auto wa=transform(poseA,la),wb=transform(poseB,lb);
        if(!finite(wa)||!finite(wb))return ShapeQuery::Invalid;
        const double gap=(double(wb.x)-wa.x)*direction.x+(double(wb.y)-wa.y)*direction.y+(double(wb.z)-wa.z)*direction.z;
        const double magnitude=std::fabs(wa.x)+std::fabs(wa.y)+std::fabs(wa.z)+std::fabs(wb.x)+std::fabs(wb.y)+std::fabs(wb.z)+1.;
        const double tolerance=std::max(.00005,2.*std::numeric_limits<float>::epsilon()*magnitude);
        // For a translating convex shape, the maximum support along this plane
        // occurs at one of the two endpoints. No rotation is permitted here.
        if(gap>tolerance+std::max(0.f,dot(translationA,direction)))return ShapeQuery::Clear;
    }
    return ShapeQuery::Hit;
}
}
