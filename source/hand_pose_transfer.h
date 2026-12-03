// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "reload_grips.generated.h"
#include "weapon_geometry.h"

namespace bvr {
// The generated transfer describes Bunker's two distinct authored rigs. These
// orthogonal basis changes may include reflection; conjugating a joint's
// rotation keeps the OUTPUT rotation proper. No mesh or Euler-angle reflection.
// Translations retain authoredHandPose's local bone units and destination bind.
inline bool transferHandPose(unsigned sourceSide,unsigned destinationSide,
                             const Matrix (&source)[19],Matrix (&out)[19]){
    if(sourceSide>1||destinationSide>1)return false;
    for(const auto& joint:source)if(!rigidMatrix(joint))return false;
    if(sourceSide==destinationSide){if(&out[0]!=&source[0])std::memcpy(out,source,sizeof(source));return true;}
    Matrix pending[19];
    for(unsigned i=0;i<19;++i){
        const auto& transfer=reloadFingerTransfer[i];
        const auto& destination=handJointDefinitions[destinationSide][i].bind;
        const auto& original=handJointDefinitions[sourceSide][i].bind;
        const Matrix rotation=sourceSide==1?transfer.rotation:inverseRigid(transfer.rotation);
        const Matrix parent=sourceSide==1?transfer.parent:inverseRigid(transfer.parent);
        Matrix delta=multiply(inverseRigid(original),source[i]);delta.m[3]=delta.m[7]=delta.m[11]=0;
        pending[i]=multiply(destination,multiply(rotation,multiply(delta,inverseRigid(rotation))));
        const Vec3 shift=rotateVector(parent,{source[i].m[3]-original.m[3],source[i].m[7]-original.m[7],source[i].m[11]-original.m[11]});
        pending[i].m[3]=destination.m[3]+shift.x;pending[i].m[7]=destination.m[7]+shift.y;pending[i].m[11]=destination.m[11]+shift.z;
        if(!rigidMatrix(pending[i]))return false;
    }
    std::memcpy(out,pending,sizeof(pending));return true;
}
// Explicit new entry point. The original authoredHandPose keeps its same-rig
// contract, so no existing caller silently gains a different hand or authority.
inline bool authoredPoseForHand(unsigned clip,unsigned destinationSide,float time,Matrix (&out)[19]){
    if(clip>=authoredHandClipCount||destinationSide>1)return false;
    const unsigned sourceSide=authoredHandClips[clip].side;Matrix source[19];
    return authoredHandPose(clip,sourceSide,time,source)&&transferHandPose(sourceSide,destinationSide,source,out);
}
// Native weapon/cartridge model X is axial. Reflect its radial Y together
// with the generated wrist-rig reflection so the resulting attachment is a
// proper rigid transform; the mesh and its cylinder/ejection chirality stay
// unchanged. Input/output translations are metres, not bone centimetres.
inline bool transferWeaponItemFrame(unsigned sourceSide,unsigned destinationSide,
                                   const Matrix& source,Matrix& out){
    if(sourceSide>1||destinationSide>1||!rigidMatrix(source))return false;
    if(sourceSide==destinationSide){out=source;return true;}
    // Guns have longitudinal X, vertical Y and lateral Z model axes.
    // Preserve the barrel/grip vertical relationship when changing hands.
    Matrix lateral=identity();lateral.m[10]=-1;
    const Matrix wrist=sourceSide==1?reloadRightToLeftModel:inverseRigid(reloadRightToLeftModel);
    const Matrix result=multiply(wrist,multiply(source,lateral));
    if(!rigidMatrix(result))return false;out=result;return true;
}
// Batch D-b: an item whose model X is lateral (the dynamo lantern and its
// pull ring). Reflect X with the wrist-rig reflection so the result stays a
// proper rigid transform: beam/up axes keep their relation to the hand.
inline bool transferLateralItemFrame(unsigned sourceSide,unsigned destinationSide,
                                     const Matrix& source,Matrix& out){
    if(sourceSide>1||destinationSide>1||!rigidMatrix(source))return false;
    if(sourceSide==destinationSide){out=source;return true;}
    Matrix lateral=identity();lateral.m[0]=-1;
    const Matrix wrist=sourceSide==1?reloadRightToLeftModel:inverseRigid(reloadRightToLeftModel);
    const Matrix result=multiply(wrist,multiply(source,lateral));
    if(!rigidMatrix(result))return false;out=result;return true;
}
inline bool transferAxialItemFrame(unsigned sourceSide,unsigned destinationSide,
                                  const Matrix& source,Matrix& out){
    if(sourceSide>1||destinationSide>1||!rigidMatrix(source))return false;
    if(sourceSide==destinationSide){out=source;return true;}
    Matrix radial=identity();radial.m[5]=-1;
    const Matrix wrist=sourceSide==1?reloadRightToLeftModel:inverseRigid(reloadRightToLeftModel);
    const Matrix result=multiply(wrist,multiply(source,radial));
    if(!rigidMatrix(result))return false;out=result;return true;
}
// R38 A1 (left-handed parity): an item socket moved to the other hand with ONE
// chosen item-local axis reflected (0 = X, 1 = Y, 2 = Z) next to the wrist-rig
// reflection, so the result stays a proper rigid transform. The drawn item is the
// exact mirror image of Henri's hold where the mesh is symmetric under that axis;
// a feature at item coordinate f moves 2*f[axis] from its mirror place. The axis
// per item is chosen from the native meshes (R38-failure-map.md "Unit A1+A2").
inline bool transferReflectedItemFrame(unsigned axis,unsigned sourceSide,unsigned destinationSide,
                                       const Matrix& source,Matrix& out){
    if(axis>2)return false;
    return axis==0?transferLateralItemFrame(sourceSide,destinationSide,source,out):
        axis==1?transferAxialItemFrame(sourceSide,destinationSide,source,out):
        transferWeaponItemFrame(sourceSide,destinationSide,source,out);
}
}
