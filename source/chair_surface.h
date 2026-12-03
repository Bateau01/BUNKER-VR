// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_surface.h"
#include "mesh_chair_contact.generated.h"
namespace bvr::chair_surface {
inline Vec3 minus(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 plus(Vec3 a,Vec3 b,float s){return {a.x+s*b.x,a.y+s*b.y,a.z+s*b.z};}
inline float inner(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 normal(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct Gap {
    float squared;
    Vec3 toward{};
    bool found=false;
    void consider(Vec3 hand,Vec3 wood){
        const Vec3 difference=minus(wood,hand);
        const float d=inner(difference,difference);
        if(d<squared){squared=d;toward=difference;found=true;}
    }
};
inline bool pierces(Vec3 p,Vec3 q,const Vec3 (&face)[3]){
    const Vec3 edge=minus(face[1],face[0]),other=minus(face[2],face[0]),ray=minus(q,p);
    const Vec3 axis=normal(ray,other),from=minus(p,face[0]);
    const float det=inner(edge,axis);
    if(std::fabs(det)<1e-13f)return false;
    const float u=inner(from,axis)/det;
    if(u<0||u>1)return false;
    const Vec3 cross=normal(from,edge);
    const float v=inner(ray,cross)/det,t=inner(other,cross)/det;
    return v>=0 && u+v<=1 && t>=0 && t<=1;
}
inline void edges(Gap& gap,Vec3 a,Vec3 b,Vec3 c,Vec3 d){
    const Vec3 u=minus(b,a),v=minus(d,c),r=minus(a,c);
    const float aa=inner(u,u),bb=inner(u,v),cc=inner(v,v),dd=inner(u,r),ee=inner(v,r);
    if(aa<=1e-14f||cc<=1e-14f)return; // endpoints are covered by the vertex tests
    const float denom=aa*cc-bb*bb;
    float s=denom>aa*cc*1e-6f?std::clamp((bb*ee-cc*dd)/denom,0.f,1.f):0.f;
    float t=(bb*s+ee)/cc;
    if(t<0){t=0;s=std::clamp(-dd/aa,0.f,1.f);}
    else if(t>1){t=1;s=std::clamp((bb-dd)/aa,0.f,1.f);}
    gap.consider(plus(a,u,s),plus(c,v,t));
}
inline void compare(Gap& gap,const Vec3 (&hand)[3],const Vec3 (&wood)[3]){
    for(unsigned i=0;i<3;++i){
        const unsigned j=(i+1)%3;
        if(pierces(hand[i],hand[j],wood)||pierces(wood[i],wood[j],hand)){
            gap.consider(hand[i],hand[i]);return;
        }
        gap.consider(hand[i],nearestTriangle(hand[i],wood[0],wood[1],wood[2]).point);
        gap.consider(nearestTriangle(wood[i],hand[0],hand[1],hand[2]).point,wood[i]);
        for(unsigned k=0;k<3;++k)edges(gap,hand[i],hand[j],wood[k],wood[(k+1)%3]);
    }
}
inline float axisGap(float a,float b,float c,float d){return std::max({0.f,c-b,a-d});}
inline float boundsGap(Vec3 lo,Vec3 hi,Vec3 otherLo,Vec3 otherHi){
    const Vec3 v{axisGap(lo.x,hi.x,otherLo.x,otherHi.x),axisGap(lo.y,hi.y,otherLo.y,otherHi.y),
                 axisGap(lo.z,hi.z,otherLo.z,otherHi.z)};
    return inner(v,v);
}
inline Vec3 low(const Vec3 (&t)[3]){return {std::min({t[0].x,t[1].x,t[2].x}),std::min({t[0].y,t[1].y,t[2].y}),std::min({t[0].z,t[1].z,t[2].z})};}
inline Vec3 high(const Vec3 (&t)[3]){return {std::max({t[0].x,t[1].x,t[2].x}),std::max({t[0].y,t[1].y,t[2].y}),std::max({t[0].z,t[1].z,t[2].z})};}
// Acquisition only. Both triangle soups are in the same rigid submesh's coordinates.
// A translation shorter than their minimum separation cannot cross either surface.
inline Gap closest(unsigned fit,const Vec3* posed,float radius){
    Gap gap{radius*radius};
    const auto& skin=handSurfaces[fit];
    for(unsigned i=0;i<skin.indexCount;i+=3){
        Vec3 hand[]{posed[skin.indices[i]],posed[skin.indices[i+1]],posed[skin.indices[i+2]]};
        const Vec3 lo=low(hand),hi=high(hand);
        for(unsigned n=0;n<std::size(nodes);){
            const auto& node=nodes[n];
            if(boundsGap(lo,hi,node.lo,node.hi)>=gap.squared){n=node.end;continue;}
            ++n;
            for(unsigned j=node.first;j<unsigned(node.first+node.count);++j){
                const auto& f=faces[j];
                Vec3 wood[]{vertices[f[0]],vertices[f[1]],vertices[f[2]]};
                if(boundsGap(lo,hi,low(wood),high(wood))>=gap.squared)continue;
                compare(gap,hand,wood);
                if(gap.squared<1e-10f)return gap;
            }
        }
    }
    return gap;
}
}
