// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "authored_hand_pose.h"
#include "controller_hand_reference.generated.h"
#include "hand_reference.generated.h"
#include "hand_frame.h"
#include "camera_lease.h"
#include "hand_pose_transfer.h"
namespace bvr {
inline int fuelHandClip(unsigned kind) {
    if(kind>1)return -1;
    return findAuthoredHandClip(kind==0?"tool_fuel_idle":"tool_fuel_bottle_idle",1);
}
// R38 A1: the reflected item axis of each family's left-hand hold (Henri's
// right-hand socket mirrored; transferReflectedItemFrame). From the native meshes
// (R38-failure-map.md "Unit A1+A2"): the canister's spout corner stays in front
// with Z (X would put it behind the hand); the fuel bottle is round about Y (X
// keeps its neck up; Y would turn it upside down).
inline unsigned fuelMirrorAxis(unsigned kind){return kind==0?2u:0u;}
inline bool fuelItemSocketForHand(unsigned kind,unsigned side,Matrix& socket) {
    const int clip=fuelHandClip(kind);Matrix source;
    return clip>=0&&side<2&&authoredItemSocket(static_cast<unsigned>(clip),1,0,true,source)&&
        transferReflectedItemFrame(fuelMirrorAxis(kind),1,side,source,socket);
}
inline bool controllerFuelPoseForHand(unsigned kind,unsigned side,const Matrix& grip,Matrix& item,Matrix& hand) {
    if(side>1||!rigidMatrix(grip))return false;
    const auto* points=nativeHandLandmarks[side];Matrix palm,socket;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm)||!fuelItemSocketForHand(kind,side,socket))return false;
    const Matrix model=multiply(grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    const Matrix result=multiply(model,socket);
    if(!rigidMatrix(model)||!rigidMatrix(result))return false;
    hand=model;item=result;return true;
}
inline bool controllerFuelPose(unsigned kind,const Matrix& grip,Matrix& item,Matrix& hand) {
    return controllerFuelPoseForHand(kind,1,grip,item,hand);
}
inline int throwableHandClip(unsigned kind) {
    if(kind>2)return -1;
    return findAuthoredHandClip(kind==0?"tool_grenade_idle":kind==1?"tool_flare_idle":"tool_gas_grenade_idle",1);
}
// All three models stand along Y. Both grenade rings project along X
// from the pin joint, so preserve that axis to mirror the ring toward
// the work hand. Pin targeting and extraction share the item frame.
inline bool throwableItemSocketForHand(unsigned kind,unsigned side,Matrix& socket) {
    const int clip=throwableHandClip(kind);Matrix source;
    return clip>=0&&side<2&&authoredItemSocket(static_cast<unsigned>(clip),1,0,true,source)&&
        transferReflectedItemFrame(kind==1?0u:2u,1,side,source,socket);
}
inline bool controllerThrowablePoseForHand(unsigned kind,unsigned side,const Matrix& grip,Matrix& item,Matrix& hand) {
    if(side>1||!rigidMatrix(grip))return false;
    const auto* points=nativeHandLandmarks[side];Matrix palm,socket;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm)||!throwableItemSocketForHand(kind,side,socket))return false;
    const Matrix model=multiply(grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    const Matrix result=multiply(model,socket);
    if(!rigidMatrix(model)||!rigidMatrix(result))return false;
    hand=model;item=result;return true;
}
inline bool controllerThrowablePose(unsigned kind,const Matrix& grip,Matrix& item,Matrix& hand) {
    return controllerThrowablePoseForHand(kind,1,grip,item,hand);
}
inline int weaponHandClip(unsigned kind) {
    if(kind>1)return -1;
    return findAuthoredHandClip(kind==0?"tool_gun_relaxed_idle":"tool_shotgun_idle",1);
}
// Henri's left-hand lantern socket, transferred to the right rig for D-b.
inline bool lanternItemSocketForHand(unsigned side,Matrix& socket) {
    const int clip=findAuthoredHandClip("tool_magnetlampe_idle_larm",0);Matrix source;
    return clip>=0&&side<2&&authoredItemSocket(static_cast<unsigned>(clip),0,0,true,source)&&
        transferLateralItemFrame(0,side,source,socket);
}
inline bool controllerLanternPoseForHand(unsigned side,const Matrix& grip,Matrix& item,Matrix& hand) {
    if(side>1||!rigidMatrix(grip))return false;
    const auto* points=nativeHandLandmarks[side];Matrix palm,socket;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm)||!lanternItemSocketForHand(side,socket))return false;
    hand=multiply(grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    item=multiply(hand,socket);return rigidMatrix(hand)&&rigidMatrix(item);
}
inline bool controllerLanternPose(const Matrix& grip,Matrix& item,Matrix& hand) {
    return controllerLanternPoseForHand(0,grip,item,hand);
}
// Preserve Bunker's authored socket translation and parent-bone rotation.
// The controller-to-palm reference and inverse native palm cancel exactly
// once; never apply a mesh's existing world transform to this result.
inline bool weaponItemSocketForHand(unsigned kind,unsigned side,Matrix& socket) {
    const int clip=weaponHandClip(kind);Matrix source;
    return clip>=0&&side<2&&authoredItemSocket(static_cast<unsigned>(clip),1,0,true,source)&&
        transferWeaponItemFrame(1,side,source,socket);
}
inline bool controllerWeaponPoseForHand(unsigned kind,unsigned side,const Matrix& grip,Matrix& item,Matrix& hand) {
    const int clip=weaponHandClip(kind);
    if(clip<0||side>1||!rigidMatrix(grip))return false;
    const auto* points=nativeHandLandmarks[side];Matrix palm,socket;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm)||
       !weaponItemSocketForHand(kind,side,socket))return false;
    const Matrix model=multiply(grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    const Matrix result=multiply(model,socket);
    if(!rigidMatrix(model)||!rigidMatrix(result))return false;
    item=result;hand=model;return true;
}
inline bool controllerWeaponPose(unsigned kind,const Matrix& grip,Matrix& item,Matrix& hand) {
    return controllerWeaponPoseForHand(kind,1,grip,item,hand);
}
}
