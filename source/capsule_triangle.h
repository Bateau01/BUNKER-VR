// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_collision_query.h"
#include <algorithm>
#include <limits>
namespace bvr {
namespace capsule_triangle_detail {
struct V {double x,y,z;};
inline V v(Vec3 p){return {p.x,p.y,p.z};}
inline V add(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V mul(V a,double s){return {a.x*s,a.y*s,a.z*s};}
inline double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double clamp(double x){return std::max(0.,std::min(1.,x));}
inline double pointSegment(V p,V a,V b){
    const auto edge=sub(b,a);const double square=dot(edge,edge);
    const auto d=sub(p,add(a,mul(edge,square>1e-24?clamp(dot(sub(p,a),edge)/square):0.)));
    return dot(d,d);
}
inline double segments(V p,V q,V a,V b){
    const auto u=sub(q,p),w=sub(b,a),r=sub(p,a);
    const double aa=dot(u,u),ee=dot(w,w),ff=dot(w,r);
    if(aa<=1e-24)return pointSegment(p,a,b);
    if(ee<=1e-24)return pointSegment(a,p,q);
    const double bb=dot(u,w),cc=dot(u,r),denom=aa*ee-bb*bb;
    double s=denom>1e-24?clamp((bb*ff-cc*ee)/denom):0.;
    double t=(bb*s+ff)/ee;
    if(t<0){t=0;s=clamp(-cc/aa);}else if(t>1){t=1;s=clamp((bb-cc)/aa);}
    const auto d=sub(add(p,mul(u,s)),add(a,mul(w,t)));return dot(d,d);
}
inline bool inside(V p,V a,V b,V c,V n,double n2){
    const double tolerance=-1e-10*n2;
    return dot(cross(sub(b,a),sub(p,a)),n)>=tolerance&&
        dot(cross(sub(c,b),sub(p,b)),n)>=tolerance&&dot(cross(sub(a,c),sub(p,c)),n)>=tolerance;
}
inline double pointTriangle(V p,V a,V b,V c,V n,double n2){
    double best=std::min({pointSegment(p,a,b),pointSegment(p,b,c),pointSegment(p,c,a)});
    if(n2>1e-24){const double signedPlane=dot(sub(p,a),n);
        const auto projected=sub(p,mul(n,signedPlane/n2));
        if(inside(projected,a,b,c,n,n2))best=std::min(best,signedPlane*signedPlane/n2);}
    return best;
}
inline double segmentTriangle(V p,V q,V a,V b,V c){
    const auto n=cross(sub(b,a),sub(c,a));const double n2=dot(n,n);
    if(n2>1e-24){
        const double first=dot(sub(p,a),n),last=dot(sub(q,a),n),denom=first-last;
        if((first<=0&&last>=0)||(first>=0&&last<=0)){
            if(std::fabs(denom)>1e-24){const auto hit=add(p,mul(sub(q,p),first/denom));
                if(inside(hit,a,b,c,n,n2))return 0.;}
        }
    }
    return std::min({pointTriangle(p,a,b,c,n,n2),pointTriangle(q,a,b,c,n,n2),
        segments(p,q,a,b),segments(p,q,b,c),segments(p,q,c,a)});
}
}
// Narrow clearance test for a shipped-Newton capsule and a mesh triangle in
// the same local space. Two-sided detection prevents clipping; no response,
// mesh mutation, permission or native gameplay callback is produced.
inline ShapeQuery capsuleTriangleSpan229(const Matrix& frame,float radius,float height,Vec3 a,Vec3 b,Vec3 c,double minimumHalf){
    if(!rigidMatrix(frame)||!std::isfinite(radius)||radius<=0||!std::isfinite(height)||height<2*radius||
       !finite(a)||!finite(b)||!finite(c))return ShapeQuery::Invalid;
    using namespace capsule_triangle_detail;
    const double half=std::max(double(height)*.5-radius,minimumHalf);
    const V centre{frame.m[3],frame.m[7],frame.m[11]},axis{frame.m[0],frame.m[4],frame.m[8]};
    const double distance=segmentTriangle(sub(centre,mul(axis,half)),add(centre,mul(axis,half)),v(a),v(b),v(c));
    if(!std::isfinite(distance)||distance<0)return ShapeQuery::Invalid;
    const double magnitude=std::fabs(centre.x)+std::fabs(centre.y)+std::fabs(centre.z)+1.;
    const double tolerance=std::max(.00005,2.*std::numeric_limits<float>::epsilon()*magnitude);
    const double limit=radius+tolerance;
    return distance<=limit*limit?ShapeQuery::Hit:ShapeQuery::Clear;
}
inline ShapeQuery nativeCapsuleTriangle(const Matrix& frame,float radius,float height,Vec3 a,Vec3 b,Vec3 c){
    return capsuleTriangleSpan229(frame,radius,height,a,b,c,.01);
}
inline ShapeQuery fittedCapsuleTriangle229(const Matrix& frame,float radius,float height,Vec3 a,Vec3 b,Vec3 c){
    return capsuleTriangleSpan229(frame,radius,height,a,b,c,0.);
}
}
