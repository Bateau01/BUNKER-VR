// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_pose.h"
#include "mechanism_grip.h"
#include "health_lid_grip.generated.h"
#include "health_part_grip.generated.h"
#include "health_bandage_grip.generated.h"
namespace bvr {
inline int healthApplicationHandClip(unsigned kind,unsigned side) {
    if(kind>1||side>1)return -1;
    static constexpr const char* names[2][2]={
        {"tool_bandage_use_larm","tool_bandage_use_rarm"},
        {"tool_medkit_use_larm","tool_medkit_use_rarm"}};
    return findAuthoredHandClip(names[kind][side],side);
}
// Application socket in the chosen controller frame. Only wrist-relative
// socket curves are composed; the native full-body/camera motion is omitted.
// This does not model the roll's animated cloth or authorize healing.
inline bool controllerHealthApplicationPose(unsigned kind,unsigned side,float time,
        const Matrix& grip,Matrix& item,Matrix& hand) {
    const int clip=healthApplicationHandClip(kind,side);
    if(clip<0||!rigidMatrix(grip)||!std::isfinite(time))return false;
    const auto* points=nativeHandLandmarks[side];Matrix palm,socket;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm)||
       !authoredItemSocket(static_cast<unsigned>(clip),side,time,true,socket))return false;
    const Matrix model=multiply(grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    const Matrix result=multiply(model,socket);
    if(!rigidMatrix(model)||!rigidMatrix(result))return false;
    hand=model;item=result;return true;
}
// Authored left-hand cap grip from the verified native .4-second application
// pose. This supplies geometry only; callers must separately own and authorize
// manual acquisition. No native healing, inventory or animation is advanced.
inline bool controllerHealthLidPose(const Matrix& grip,Matrix& lid,Matrix& hand) {
    Matrix unused,model;
    if(!controllerHealthApplicationPose(0,0,healthLidGripTime,grip,unused,model))return false;
    const Matrix result=multiply(model,healthLidHandSocket);
    if(!rigidMatrix(result))return false;
    hand=model;lid=result;return true;
}
// R38 A2: the measured lid-in-hand relation (Henri's LEFT hand) on either hand. The
// lid disc and the tin are symmetric about their local Y (native meshes: 0.3% / 0.2%
// of their size), so Y is reflected.
inline bool healthLidHandSocketForHand(unsigned side,Matrix& socket){
    return side<2&&transferReflectedItemFrame(1,0,side,healthLidHandSocket,socket);
}
inline bool controllerHealthLidPoseForHand(unsigned side,const Matrix& grip,Matrix& lid,Matrix& hand) {
    if(side==0)return controllerHealthLidPose(grip,lid,hand);
    if(side>1||!rigidMatrix(grip))return false;
    const auto* points=nativeHandLandmarks[side];Matrix palm,socket;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm)||!healthLidHandSocketForHand(side,socket))return false;
    const Matrix model=multiply(grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    const Matrix result=multiply(model,socket);
    if(!rigidMatrix(model)||!rigidMatrix(result))return false;
    hand=model;lid=result;return true;
}
inline bool healthLidFingerPose(Matrix (&fingers)[19]) {
    const int clip=healthApplicationHandClip(0,0);
    return clip>=0&&authoredHandPose(static_cast<unsigned>(clip),0,healthLidGripTime,fingers);
}
inline bool healthLidFingerPoseForHand(unsigned side,Matrix (&fingers)[19]) {
    const int clip=healthApplicationHandClip(0,0);
    return clip>=0&&side<2&&authoredPoseForHand(static_cast<unsigned>(clip),side,healthLidGripTime,fingers);
}
// Bunker's Inventory.cfg attaches both health items to the right hand with
// UseParentBoneRotation. Native idle clips supply the socket and finger frame.
inline int healthHandClip(unsigned kind) {
    if(kind>1)return -1;
    return findAuthoredHandClip(kind==0?"tool_bandage_idle":"tool_medkit_idle",1);
}
// R29 (user on 1327: "It should grip the lower-left hand side/corner of the
// medkit so opening it feels more natural"; clarified 2026-11-14: the bottom
// corner on the player's right). Henri's tool_medkit_idle grips the flap's top
// edge; the medkit is held by the custom pose medkit_corner (Henri's hold
// rotated onto the kit's lower corner and refitted to the bag mesh in Blender,
// assets/custom-hand-poses.json). The bandage tin keeps Henri's native hold.
// Socket: hand model -> item (right hand), as authoredItemSocket returns.
// The medkit's mirrored corner uses its lateral X axis (customHandPose).
// The lid opens along -Z, so its front edge must stay on the same side of
// the hand in either grip. The bandage tin uses its own axial reflection.
inline bool healthItemSocketForHand(unsigned kind,unsigned side,Matrix& socket) {
    if(side>1)return false;
    if(kind==1){Matrix fingers[19];return customHandPose(customPose_medkit_corner,side,fingers,socket);}
    const int clip=healthHandClip(kind);Matrix source;
    return clip>=0&&authoredItemSocket(static_cast<unsigned>(clip),1,0,true,source)&&
        transferReflectedItemFrame(1,1,side,source,socket);
}
inline bool healthItemSocket(unsigned kind,Matrix& socket) {return healthItemSocketForHand(kind,1,socket);}
inline bool healthFingerPose(unsigned kind,unsigned side,Matrix (&fingers)[19]) {
    if(kind==1){Matrix socket;return side<2&&customHandPose(customPose_medkit_corner,side,fingers,socket);}
    const int clip=healthHandClip(kind);
    return clip>=0&&side<2&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
}
inline bool controllerHealthPoseForHand(unsigned kind,unsigned side,const Matrix& grip,Matrix& item,Matrix& hand) {
    if(kind>1||side>1||!rigidMatrix(grip))return false;
    const auto* points=nativeHandLandmarks[side];Matrix palm,socket;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm)||!healthItemSocketForHand(kind,side,socket))return false;
    const Matrix model=multiply(grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    const Matrix result=multiply(model,socket);
    if(!rigidMatrix(model)||!rigidMatrix(result))return false;
    hand=model;item=result;return true;
}
inline bool controllerHealthPose(unsigned kind,const Matrix& grip,Matrix& item,Matrix& hand) {
    return controllerHealthPoseForHand(kind,1,grip,item,hand);
}
}
