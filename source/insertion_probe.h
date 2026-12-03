// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R37 debug 2d (row 17; user on 1421: the inserted round "almost penetrates the cylinder for a
// millisecond" and the insertion pose flickers). Pure geometry for the fixture's per-render insertion
// probe (native_hands.cpp measureInsertionProbe): the DRAWN round against chamber axes and a cylinder
// solid given by the fixture from the gun's own mesh data (revolver_bunker.msh: the seated Bullet_00x
// centroids, the hole rings of the cylinder submesh), never from the code's socket constants.
//
// Frames: everything here is in the reference frame (the drawn j_cylinder bone, unit axes, metres).
// The round is a line (origin, unit axis) with radial samples (s along the axis, radius r) from its
// own mesh. A sample point is inside the cylinder's solid when it lies between the two hole faces
// (a0..a1 along the chamber axis), within the cylinder's outer radius of its main axis, and its
// surface (lateral offset from the nearest chamber axis + r) reaches past the hole wall.
#include "vr_math.h"
#include <cmath>
namespace bvr {
struct InsertionAxis {Vec3 origin{},dir{};float hole=0,a0=0,a1=0;};
struct InsertionSample {float s=0,r=0;};
struct InsertionMeasure {
    int axis=-1;          // nearest chamber axis (to the round's middle sample)
    float lateral=0;      // max offset of the round's samples from that axis (m)
    float angleDeg=0;     // round axis vs chamber axis (deg, direction-agnostic)
    float penetration=0;  // deepest sample surface past the hole wall inside the solid (m), 0 if none
    float along=0;        // the middle sample's position along the chamber axis (m, from its origin)
    bool valid=false;
};
namespace insertion_probe {
inline float dot3(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 sub3(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 add3(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 mul3(Vec3 a,float s){return {a.x*s,a.y*s,a.z*s};}
inline bool norm3(Vec3& v){const float n=std::sqrt(dot3(v,v));if(!std::isfinite(n)||n<1e-9f)return false;v=mul3(v,1.f/n);return true;}
// Distance of p from the line (o, unit d) and its coordinate along it.
inline float lineSplit(Vec3 p,Vec3 o,Vec3 d,float* along){
    const Vec3 r=sub3(p,o);const float t=dot3(r,d);if(along)*along=t;
    const Vec3 q=sub3(r,mul3(d,t));return std::sqrt(dot3(q,q));
}
}
inline InsertionMeasure measureInsertion(const InsertionAxis* axes,unsigned axisCount,Vec3 cylCentre,Vec3 cylAxis,float cylOuter,
                                         Vec3 roundOrigin,Vec3 roundAxis,const InsertionSample* samples,unsigned sampleCount){
    using namespace insertion_probe;
    InsertionMeasure m;
    if(!axes||!samples||!axisCount||!sampleCount||!finite(roundOrigin)||!norm3(roundAxis)||!norm3(cylAxis))return m;
    float mid=0;for(unsigned i=0;i<sampleCount;++i)mid+=samples[i].s;mid/=float(sampleCount);
    const Vec3 middle=add3(roundOrigin,mul3(roundAxis,mid));
    float best=3.4e38f;
    for(unsigned a=0;a<axisCount;++a){
        Vec3 d=axes[a].dir;if(!norm3(d))continue;
        const float l=lineSplit(middle,axes[a].origin,d,nullptr);
        if(l<best){best=l;m.axis=int(a);}
    }
    if(m.axis<0)return m;
    const auto& ax=axes[m.axis];Vec3 d=ax.dir;norm3(d);
    lineSplit(middle,ax.origin,d,&m.along);
    m.angleDeg=std::acos(std::fmin(1.f,std::fabs(dot3(d,roundAxis))))*57.2957795f;
    for(unsigned i=0;i<sampleCount;++i){
        const Vec3 p=add3(roundOrigin,mul3(roundAxis,samples[i].s));
        float t=0;const float lateral=lineSplit(p,ax.origin,d,&t);
        m.lateral=std::fmax(m.lateral,lateral);
        if(t<ax.a0||t>ax.a1)continue;                                   // beyond the hole faces
        if(lineSplit(p,cylCentre,cylAxis,nullptr)-samples[i].r>=cylOuter)continue;   // outside the cylinder
        // The nearest wall of ANY hole: a sample entering a neighbouring hole is not penetrating.
        float wall=-3.4e38f;
        for(unsigned a=0;a<axisCount;++a){
            Vec3 e=axes[a].dir;if(!norm3(e))continue;
            float ta=0;const float la=lineSplit(p,axes[a].origin,e,&ta);
            const float depth=la+samples[i].r-axes[a].hole;
            if(wall==-3.4e38f||depth<wall)wall=depth;
        }
        if(wall>m.penetration)m.penetration=wall;
    }
    m.valid=true;return m;
}
}
