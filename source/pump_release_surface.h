// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include "pump_contact.generated.h"
namespace bvr {
// All inputs are in the original wooden fore-end's model space (metres).
// Source triangles are outward-wound, with 42 authored open boundary edges.
// This is an exit witness, not a closed-volume inside test. Only an existing
// leaf pair may request this certificate, while translating away on release.
inline bool pumpNearSideExit(Vec3 origin,Vec3 direction,float travel){
    if(!finite(origin)||!finite(direction)||!(travel>0.f&&travel<=.0031f))return false;
    // Articulation sweep samples can move tens of micrometres. The general
    // unit() helper's 0.1 mm cutoff would reject a valid direction here.
    const float magnitude=std::sqrt(dot(direction,direction));
    if(!(magnitude>1.e-7f))return false;
    direction={direction.x/magnitude,direction.y/magnitude,direction.z/magnitude};
    using namespace pumpContact129;
    Vec3 radial{0,origin.y-(lower[1]+upper[1])*.5f,origin.z-(lower[2]+upper[2])*.5f};
    if(!unit(radial)||dot(radial,direction)<.5f)return false;
    float front=INFINITY,back=INFINITY,nextEntry=INFINITY;
    bool frontExit=false,backExit=false;
    auto vertex=[](int i){return Vec3{vertices[3*i],vertices[3*i+1],vertices[3*i+2]};};
    for(unsigned face=0;face<faceCount;++face){
        const Vec3 a=vertex(indices[3*face]),e=subtract(vertex(indices[3*face+1]),a);
        const Vec3 f=subtract(vertex(indices[3*face+2]),a),h=cross(direction,f);
        const float det=dot(e,h);
        if(std::fabs(det)<1.e-12f)continue;
        const auto t=subtract(origin,a);
        const float u=dot(t,h)/det;
        if(u<0||u>1)continue;
        const auto q=cross(t,e);
        const float v=dot(direction,q)/det;
        if(v<0||u+v>1)continue;
        const float d=dot(f,q)/det;
        if(d>=0){
            if(d<front){front=d;frontExit=det<0;}
            if(det>0)nextEntry=std::min(nextEntry,d);
        }else if(-d<back){back=-d;backExit=det<0;}
    }
    // Stay on the near side. Do not authorize an outward stroke that would
    // enter another surface. The 10 mm cap is the fitted thumb radius.
    if(nextEntry<=travel)return false;
    // An opposite ray can leave through an authored opening. Existing native
    // penetration supplies contact eligibility; no opposite hit is required.
    if(frontExit&&!backExit)
        return front<=.010f&&front<back&&nextEntry>front+travel;
    return backExit&&back<=.003f&&front>travel;
}
}
