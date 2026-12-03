// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "metric_hand_fit.h"
#include "weapon_pose.h"
#include "weapon_mechanism_pose.h"
#include "weapon_profiles.generated.h"
namespace bvr {
// The wooden fore-end runs along X. Reflect the support wrist across
// the shotgun's lateral Z plane so either palm cups the underside.
inline bool transferPumpSocket(unsigned side,const Matrix& native,Matrix& out) {
    if(side>1||!rigidMatrix(native))return false;
    if(side==0){out=native;return true;}
    Matrix lateral=identity();lateral.m[10]=-1;
    out=multiply(inverseRigid(reloadRightToLeftModel),multiply(native,lateral));
    return rigidMatrix(out);
}
// Native authored support palm, anchored to the visible moving forend rather
// than to its internal pivot. Pure geometry: no permission or input grant.
inline bool authoredPumpGripLocal129(unsigned fit,Vec3& pumpLocal) {
    if(fit>=4)return false;
    const int clip=findAuthoredHandClip("player_shotgun_aim_idle_larm",0);
    Matrix nativeSocket,socket;if(clip<0||!authoredItemSocket(static_cast<unsigned>(clip),0,0,true,nativeSocket)||
        !transferPumpSocket(fit%2,nativeSocket,socket))return false;
    Vec3 palm{};
    for(const auto& part:metricHandFits[fit].palms) {
        palm.x+=part.matrix.m[3]*.2f;palm.y+=part.matrix.m[7]*.2f;palm.z+=part.matrix.m[11]*.2f;
    }
    const Vec3 item=transform(inverseRigid(socket),palm);
    pumpLocal=transform(inverseRigid(shotgunPumpRest),item);
    return finite(pumpLocal);
}
inline bool pumpGripTravel129(unsigned fit,const Matrix& parent,Vec3& closed,Vec3& rear) {
    Vec3 local;Matrix first,last,firstWorld,lastWorld;
    if(!authoredPumpGripLocal129(fit,local)||!shotgunPumpPose(0,first)||!shotgunPumpPose(1,last)||
       !weaponSocketFrame(multiply(parent,first),firstWorld)||!weaponSocketFrame(multiply(parent,last),lastWorld))return false;
    closed=transform(firstWorld,local);rear=transform(lastWorld,local);
    return finite(closed)&&finite(rear);
}
// Complete native support-hand root, in world metres. Native pump bone keys
// remain centimetres until weaponSocketFrame removes that authored basis scale.
inline bool pumpHandTravel136(unsigned fit,const Matrix& parent,Matrix& closed,Matrix& rear) {
    if(fit>=4)return false;
    const int clip=findAuthoredHandClip("player_shotgun_aim_idle_larm",0);
    Matrix nativeSocket,socket,first,last,firstWorld,lastWorld;
    if(clip<0||!authoredItemSocket(static_cast<unsigned>(clip),0,0,true,nativeSocket)||
       !transferPumpSocket(fit%2,nativeSocket,socket)||
       !shotgunPumpPose(0,first)||!shotgunPumpPose(1,last)||
       !weaponSocketFrame(multiply(parent,first),firstWorld)||
       !weaponSocketFrame(multiply(parent,last),lastWorld))return false;
    const Matrix local=multiply(inverseRigid(shotgunPumpRest),inverseRigid(socket));
    const Matrix a=multiply(firstWorld,local),b=multiply(lastWorld,local);
    if(!rigidMatrix(a)||!rigidMatrix(b))return false;closed=a;rear=b;return true;
}
}
