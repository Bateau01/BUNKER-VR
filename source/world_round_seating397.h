// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include "weapon_geometry.h"
#include "ammunition_collision.generated.h"
#include "revolver_bore_sections.generated.h"
namespace bvr {
// Geometry only. Caller validates genuine live-round ownership, current world,
// native weapon permission, open cylinder and the nearest empty chamber.
// No controller, release distance or approach-history requirement.
inline constexpr float revolverLiveLength=.0493561514f;
inline bool revolverRoundFitsBore(const Matrix& relative,unsigned chamber,float contactAllowance=0.f){
    if(chamber>=6||!rigidMatrix(relative)||!std::isfinite(contactAllowance)||contactAllowance<0.f||contactAllowance>.00025f)return false;
    constexpr float length=revolverLiveLength;
    const Vec3 base{relative.m[3],relative.m[7],relative.m[11]};
    const Vec3 tip=transform(relative,{-length,0,0});
    if(relative.m[0]<=.939692621f||base.y*base.y+base.z*base.z>=.01f*.01f||
       tip.y*tip.y+tip.z*tip.z>=.01f*.01f||base.x<-.012f)return false;
    for(const auto& section:authoredAmmunition::profile0Sections){
        Vec3 vertices[64];
        if(section.count>64)return false;
        float first=1,last=-1;
        for(unsigned i=0;i<section.count;++i){
            const float* p=section.vertices+i*3;
            vertices[i]=transform(relative,{p[0],p[1],p[2]});
            first=std::min(first,vertices[i].x);last=std::max(last,vertices[i].x);
        }
        for(const auto& slice:revolverBore::chamber[chamber]){
            if(slice.x<first||slice.x>last)continue;
            for(const auto& edge:slice.edges){
                // A plane through this bore edge can tilt along X. It contains
                // the sliced convex cartridge if one slope satisfies every vertex.
                float lower=-INFINITY,upper=INFINITY;
                for(unsigned i=0;i<section.count;++i){
                    const auto p=vertices[i];
                    const float over=p.y*edge.y+p.z*edge.z-edge.limit-contactAllowance;
                    const float dx=p.x-slice.x;
                    if(dx>0)lower=std::max(lower,over/dx);
                    else if(dx<0)upper=std::min(upper,over/dx);
                    else if(over>0)return false;
                    if(lower>upper)return false;
                }
            }
        }
    }
    return true;
}
// An entered nose may be guided while the wider case still bears on the rim.
// Test actual authored tip-face vertices, not the rear's distance to the axis.
// This grants bounded transverse guidance, never collision bypass or seating.
inline bool revolverTipEnteredBore711(const Matrix& relative,unsigned chamber){
    if(chamber>=6||!rigidMatrix(relative))return false;
    unsigned vertices=0;
    for(const auto& section:authoredAmmunition::profile0Sections)for(unsigned i=0;i<section.count;++i){
        const float* p=section.vertices+3*i;
        if(std::fabs(p[0]+revolverLiveLength)>.000001f)continue;
        ++vertices;const auto tip=transform(relative,{p[0],p[1],p[2]});
        if(tip.x>=revolverBore::chamber[chamber][0].x)return false;
        for(const auto& slice:revolverBore::chamber[chamber])if(tip.x<=slice.x)
            for(const auto& edge:slice.edges)if(tip.y*edge.y+tip.z*edge.z>=edge.limit)return false;
    }
    return vertices>=3;
}
// Native caller separately requires consecutive-step permission and same body.
inline bool looseRoundEnteredBore(const Matrix& relative,unsigned chamber,bool continuous){
    (void)continuous;
    if(chamber>=6||!rigidMatrix(relative))return false;
    const auto nose=transform(relative,{-revolverLiveLength,0,0});
    const auto inside=[](float y,float z){return y*y+z*z<.004f*.004f;};
    if(nose.x>revolverBore::chamber[chamber][0].x||relative.m[3]<-.012f||relative.m[0]<.98f||
       !inside(nose.y,nose.z))return false;
    return revolverTipEnteredBore711(relative,chamber);
}
inline bool worldRevolverRoundSeated397(const Matrix& cartridge,const Matrix& target,unsigned chamber=0) {
    if(!rigidMatrix(cartridge)||!rigidMatrix(target))return false;
    const Matrix relative=multiply(inverseRigid(target),cartridge);
    // Native resting contact captures590 have up to0.202mm plane excess,
    // despite reaching full depth. Accept this bounded contact error only at
    // seating; initial guide entry stays strict and real collision stays on.
    return relative.m[3]<=revolverLiveLength/3.f&&revolverRoundFitsBore(relative,chamber,.00025f);
}
}
