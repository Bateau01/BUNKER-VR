// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_surface.generated.h"
#include "hand_collision.h"
#include "camera_lease.h"
#include <algorithm>
#include <limits>
#include <array>
namespace bvr {
struct HandSurfacePoint {Vec3 point{},barycentric{};float distance=0;unsigned triangle=0;};
inline bool skinHandSurface(unsigned fit,const Matrix (&local)[19],Vec3 (&vertices)[2048],unsigned& count) {
    count=0;if(fit>=4)return false;
    const auto& geometry=handSurfaces[fit];const auto& definition=metricHandFits[fit];
    if(!geometry.vertexCount||geometry.vertexCount>2048)return false;
    // Also validates the centimetre bone transforms and hierarchy as used by
    // the physical capsule fit; a mixed/non-rigid input pose is never accepted.
    HandCollisionPose check;if(!handCollisionPose(fit,local,check))return false;
    Matrix world[19],skin[20];skin[19]=geometry.conversion;
    for(unsigned i=0;i<12;++i)skin[19].m[i]*=metricHandFits.scale[fit%2];
    for(unsigned i=0;i<19;++i) {
        const int parent=definition.fingers[i].parent;
        world[i]=multiply(parent<0?definition.wrist:world[parent],local[i]);
        skin[i]=multiply(world[i],geometry.inverseBind[i]);
    }
    for(unsigned i=0;i<geometry.vertexCount;++i) {
        const auto& source=geometry.vertices[i];Vec3 point{};
        for(unsigned slot=0;slot<4;++slot) {
            if(source.joint[slot]>=20||!std::isfinite(source.weight[slot])||source.weight[slot]<0)return false;
            const auto value=transform(skin[source.joint[slot]],source.position);const float weight=source.weight[slot];
            point.x+=value.x*weight;point.y+=value.y*weight;point.z+=value.z*weight;
        }
        if(!finite(point))return false;vertices[i]=point;
    }
    count=geometry.vertexCount;return true;
}
inline HandSurfacePoint nearestTriangle(Vec3 p,Vec3 a,Vec3 b,Vec3 c) {
    using D=std::array<double,3>;
    auto convert=[](Vec3 v)->D{return {v.x,v.y,v.z};};
    auto sub=[](D x,D y)->D{return {x[0]-y[0],x[1]-y[1],x[2]-y[2]};};
    auto product=[](D x,D y){return x[0]*y[0]+x[1]*y[1]+x[2]*y[2];};
    HandSurfacePoint best;double distance=std::numeric_limits<double>::infinity();
    const D points[]{convert(a),convert(b),convert(c)},target=convert(p);
    auto candidate=[&](D point,D bary){const auto delta=sub(point,target);const double d=product(delta,delta);
        if(d<distance){distance=d;best.point={float(point[0]),float(point[1]),float(point[2])};
            best.barycentric={float(bary[0]),float(bary[1]),float(bary[2])};}};
    // Segment minimizers also cover collapsed/degenerate triangles.
    for(unsigned i=0;i<3;++i) {
        const unsigned j=(i+1)%3;const auto edge=sub(points[j],points[i]);const double n=product(edge,edge);
        const double t=n>1e-30?std::clamp(product(sub(target,points[i]),edge)/n,0.,1.):0.;
        D bary{};bary[i]=1-t;bary[j]=t;
        candidate({points[i][0]+edge[0]*t,points[i][1]+edge[1]*t,points[i][2]+edge[2]*t},bary);
    }
    const auto ab=sub(points[1],points[0]),ac=sub(points[2],points[0]),ap=sub(target,points[0]);
    const double xx=product(ab,ab),xy=product(ab,ac),yy=product(ac,ac),px=product(ap,ab),py=product(ap,ac);
    const double determinant=xx*yy-xy*xy;
    if(determinant>1e-20) {
        const double u=(yy*px-xy*py)/determinant,v=(xx*py-xy*px)/determinant;
        if(u>=0&&v>=0&&u+v<=1)candidate({a.x+ab[0]*u+ac[0]*v,a.y+ab[1]*u+ac[1]*v,a.z+ab[2]*u+ac[2]*v},{1-u-v,u,v});
    }
    best.distance=std::sqrt(distance);return best;
}
// Freshly posed local surface only. The caller must transform an actual native
// contact into this hand frame and separately apply item/mechanism gap policy.
inline bool nearestHandSurface(unsigned fit,const Matrix (&local)[19],Vec3 contact,HandSurfacePoint& out) {
    out={};if(fit>=4||!finite(contact))return false;
    Vec3 vertices[2048];unsigned count=0;if(!skinHandSurface(fit,local,vertices,count))return false;
    const auto& mesh=handSurfaces[fit];if(mesh.indexCount%3)return false;
    HandSurfacePoint best;best.distance=std::numeric_limits<float>::infinity();
    for(unsigned i=0;i<mesh.indexCount;i+=3) {
        const auto a=mesh.indices[i],b=mesh.indices[i+1],c=mesh.indices[i+2];
        if(a>=count||b>=count||c>=count)return false;
        auto candidate=nearestTriangle(contact,vertices[a],vertices[b],vertices[c]);
        if(candidate.distance<best.distance){best=candidate;best.triangle=i/3;}
    }
    if(!std::isfinite(best.distance))return false;out=best;return true;
}
inline bool nearestWorldHandSurface(unsigned fit,const Matrix (&local)[19],const Matrix& physical,
                                    Vec3 contact,HandSurfacePoint& out) {
    out={};if(!rigidMatrix(physical)||!finite(contact))return false;
    HandSurfacePoint candidate;
    if(!nearestHandSurface(fit,local,transform(inverseRigid(physical),contact),candidate))return false;
    candidate.point=transform(physical,candidate.point);
    if(!finite(candidate.point))return false;
    out=candidate;return true;
}
}
