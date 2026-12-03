// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_sweep.h"
#include <cstring>
namespace bvr {
enum class CylinderGuard167 {Clear,Blocked,Invalid,Budget};
struct RejectCylinderDeparture167 {bool operator()(const Matrix&,const Matrix&)const{return false;}};
// Finite geometry checks between two native part poses. This does not change
// native animation interpolation and is not a continuous-collision proof.
template<class Query,class Departure=RejectCylinderDeparture167>
bool cylinderInterval167(const Matrix& from,const Matrix& to,float radius,
                         NativePenetration& previous,unsigned& queries,Query&& query,CylinderGuard167* reason=nullptr,
                         NativePenetration* rejected=nullptr,Departure departure={}){
    if(rejected)*rejected={};
    const auto report=[&](CylinderGuard167 value){if(reason)*reason=value;return value==CylinderGuard167::Clear;};
    report(CylinderGuard167::Invalid);
    if(!previous.valid||!rigidMatrix(from)||!rigidMatrix(to)||!std::isfinite(radius)||radius<=0)return false;
    if(!std::memcmp(from.m,to.m,sizeof(from.m)))return report(CylinderGuard167::Clear); // Native idle interval.
    const auto delta=subtract(Vec3{to.m[3],to.m[7],to.m[11]},Vec3{from.m[3],from.m[7],from.m[11]});
    const float distance=std::sqrt(dot(delta,delta));float trace=0;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)trace+=from.m[r*4+c]*to.m[r*4+c];
    const float angle=std::acos(std::clamp((trace-1.f)*.5f,-1.f,1.f));
    if(!std::isfinite(angle)||angle>1.f||!std::isfinite(distance)||distance>.1f)return false;
    // Factor two bounds the normalized-basis interpolation speed below one
    // radian. Quarter-millimetre intervals include translation and rotation.
    const unsigned count=std::max(1u,static_cast<unsigned>(std::ceil((distance+2*radius*angle)/.00025f)));
    if(count>512||queries>512-count)return report(CylinderGuard167::Budget);
    Matrix previousPose=from;
    for(unsigned i=1;i<=count;++i){
        if(queries>=512)return report(CylinderGuard167::Budget);
        Matrix pose;if(!heldRigidLerp(from,to,float(i)/count,pose))return false;
        const auto result=query(pose);++queries;if(!result.valid)return false;
        // Existing positive penetration may decrease. Zero-depth Hit is not
        // clearance and cannot independently authorize further metal travel.
        if(result.hit&&(!previous.hit||previous.depth<=0||result.depth>previous.depth)){
            if(!(previous.hit&&previous.depth==0&&result.depth==0&&departure(previousPose,pose))){
                if(rejected)*rejected=result;return report(CylinderGuard167::Blocked);
            }
        }
        previous=result;previousPose=pose;
    }
    return report(CylinderGuard167::Clear);
}
}
