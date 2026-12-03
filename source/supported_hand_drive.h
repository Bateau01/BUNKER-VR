// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_servo.h"
namespace bvr {
// World metres/seconds. The caller proves a current hand -> owned round ->
// static support contact chain. This function creates no contact or ownership.
inline bool supportedHandDrive(Vec3 normal,Vec3 contact,float delta,const Matrix& massBody,
    Vec3 velocity,Vec3 omega,HandServoTarget& target,HandServoRows& rows)
{
    if(!finite(normal)||!finite(contact)||!finite(velocity)||!finite(omega)||
       !rigidMatrix(massBody)||!rigidMatrix(target.pose)||!finite(target.velocity)||!finite(target.omega)||
       !std::isfinite(delta)||delta<=0||delta>.016666668f||
       std::fabs(dot(normal,normal)-1.f)>.001f)return false;
    const auto& law=rows.law.linear;
    if(!std::isfinite(law.acceleration)||law.acceleration<=0)return false;
    const Vec3 centre{massBody.m[3],massBody.m[7],massBody.m[11]};
    const Vec3 arm{contact.x-centre.x,contact.y-centre.y,contact.z-centre.z};
    const Vec3 local=transform(inverseRigid(massBody),contact);
    const Vec3 wantedPoint=transform(target.pose,local);
    Vec3 wantedArm{wantedPoint.x-target.pose.m[3],wantedPoint.y-target.pose.m[7],wantedPoint.z-target.pose.m[11]};
    const auto wantedSpin=cross(target.omega,wantedArm),spin=cross(omega,arm);
    const Vec3 wantedVelocity{target.velocity.x+wantedSpin.x,target.velocity.y+wantedSpin.y,target.velocity.z+wantedSpin.z};
    const Vec3 pointVelocity{velocity.x+spin.x,velocity.y+spin.y,velocity.z+spin.z};
    const Vec3 displacement{wantedPoint.x-contact.x,wantedPoint.y-contact.y,wantedPoint.z-contact.z};
    const float penetration=dot(displacement,normal),wantSpeed=dot(wantedVelocity,normal),speed=dot(pointVelocity,normal);
    // Withdrawal and tangential intent retain the exact baseline rows.
    if(penetration>=-.000001f&&wantSpeed>=-.0001f&&speed>=-.0001f)return false;
    HandServoTarget next=target;HandServoRows result=rows;
    if(penetration<0){next.pose.m[3]-=normal.x*penetration;next.pose.m[7]-=normal.y*penetration;next.pose.m[11]-=normal.z*penetration;}
    if(wantSpeed<0){next.velocity.x-=normal.x*wantSpeed;next.velocity.y-=normal.y*wantSpeed;next.velocity.z-=normal.z*wantSpeed;}
    Vec3 acceleration{
        std::clamp(law.kp*(next.pose.m[3]-centre.x)+law.kd*(next.velocity.x-velocity.x),-law.acceleration,law.acceleration),
        std::clamp(law.kp*(next.pose.m[7]-centre.y)+law.kd*(next.velocity.y-velocity.y),-law.acceleration,law.acceleration),
        std::clamp(law.kp*(next.pose.m[11]-centre.z)+law.kd*(next.velocity.z-velocity.z),-law.acceleration,law.acceleration)};
    const auto angular=cross(rows.angularAcceleration,arm),centripetal=cross(omega,cross(omega,arm));
    const Vec3 rotationAcceleration{angular.x+centripetal.x,angular.y+centripetal.y,angular.z+centripetal.z};
    const float braking=std::min(law.acceleration,std::max(0.f,-speed/delta)+std::max(0.f,-dot(rotationAcceleration,normal)));
    const float inward=dot(acceleration,normal);
    if(inward<braking){const float correction=braking-inward;
        acceleration.x+=normal.x*correction;acceleration.y+=normal.y*correction;acceleration.z+=normal.z*correction;}
    const float maximum=std::max({std::fabs(acceleration.x),std::fabs(acceleration.y),std::fabs(acceleration.z)});
    if(maximum>law.acceleration){const float scale=law.acceleration/maximum;
        acceleration.x*=scale;acceleration.y*=scale;acceleration.z*=scale;}
    if(!finite(acceleration)||!rigidMatrix(next.pose)||!finite(next.velocity))return false;
    result.linearAcceleration=acceleration;
    target=next;rows=result;return true;
}
}
