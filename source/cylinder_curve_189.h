// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "cylinder_travel_guard_167.h"
#include "weapon_mechanism_pose.h"
#include "weapon_profiles.generated.h"
#include "revolver_collision.generated.h"
namespace bvr {
// Verified168curve rotates about parent+X. Inputs/source vertices are metres;
// the native bone translations and generated hinge are centimetres.
inline bool cylinderSweepRadius189(float chamberAngle,float& radius){
    radius=0;Matrix closed,lever;
    if(!revolverMechanismPose(true,1,chamberAngle,closed,lever))return false;
    closed.m[3]*=.01f;closed.m[7]*=.01f;closed.m[11]*=.01f;
    const auto restToParent=multiply(closed,inverseRigid(revolverCylinderRest));
    if(!rigidMatrix(restToParent))return false;
    float squared=0;
    for(size_t i=0;i<sizeof(privateRevolverCollision::cylinderVertices)/sizeof(float);i+=3){
        const auto* v=privateRevolverCollision::cylinderVertices+i;
        const auto p=transform(restToParent,{v[0],v[1],v[2]});
        const float y=p.y-revolverHingeY168*.01f,z=p.z-revolverHingeZ168*.01f;
        squared=std::max(squared,y*y+z*z);
    }
    radius=std::sqrt(squared)+.000001f; // Outward bound for source-float evaluation.
    return std::isfinite(radius)&&radius>.001f&&radius<.25f;
}
// Finite exact-curve samples, not continuous collision detection. The caller
// freezes the parent/hand frames during this single owner-idle operation.
template<class Frame,class Query,class Departure>
bool cylinderCurve189(float current,float wanted,float radius,const Matrix& from,
    NativePenetration& preceding,unsigned& queries,Frame frameAt,Query query,Departure departure,
    float& accepted,CylinderGuard167& reason,NativePenetration& rejected){
    accepted=current;reason=CylinderGuard167::Invalid;rejected={};
    if(!std::isfinite(current)||!std::isfinite(wanted)||current<0||wanted<current||wanted>1||
       !std::isfinite(radius)||radius<=0||radius>=.25f||!rigidMatrix(from)||!preceding.valid)return false;
    if(current==wanted){reason=CylinderGuard167::Clear;return true;}
    const double travel=double(radius)*double(revolverHingeSwing168)*(double(wanted)-double(current));
    const unsigned count=std::max(1u,static_cast<unsigned>(std::ceil(travel/.00025)));
    if(count>512){reason=CylinderGuard167::Budget;return false;}
    Matrix previous=from;
    for(unsigned i=1;i<=count;++i){
        if(queries>=512){reason=CylinderGuard167::Budget;return false;}
        const float next=i==count?wanted:current+(wanted-current)*float(i)/float(count);
        Matrix pose;if(!frameAt(next,pose)||!rigidMatrix(pose))return false;
        const auto result=query(pose);++queries;if(!result.valid)return false;
        if(result.hit&&(!preceding.hit||preceding.depth<=0||result.depth>preceding.depth)){
            if(!(preceding.hit&&preceding.depth==0&&result.depth==0&&departure(previous,pose))){
                rejected=result;reason=CylinderGuard167::Blocked;return false;
            }
        }
        accepted=next;preceding=result;previous=pose;
    }
    reason=CylinderGuard167::Clear;return true;
}
}
