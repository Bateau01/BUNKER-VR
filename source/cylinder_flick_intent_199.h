// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_pose.h"
#include "weapon_geometry.h"
namespace bvr {
// Flicks express controller intent. Contact/recoil-driven hand motion cannot
// supply that intent. The caller independently validates current physical
// ownership and uses the actual gun frame for every geometric interaction.
// R38 A3 (user decision 2026-11-17: the left revolver flick is the MIRRORED wrist
// motion): `side` is the holding hand. The controller's weapon frame is that hand's
// (Henri's right socket mirrored for the left, weaponItemSocketForHand), and the roll
// about the barrel is reported in the holding hand's sense: a mirrored wrist roll is
// the opposite rotation about the (unmirrored) barrel axis, so the left hand's gun-local
// X is negated. CylinderGesture keeps "positive = the opening roll" for either hand.
inline bool cylinderFlickIntent199(bool physical,bool physicalCurrent,bool trackedMotion,
    const Matrix& controller,const Matrix& actualWeapon,Vec3 trackedOmega,Vec3& localOmega,unsigned side=1){
    localOmega={};
    if(side>1||!trackedMotion||!finite(trackedOmega)||!rigidMatrix(actualWeapon))return false;
    Matrix frame=actualWeapon;
    if(physical){
        Matrix hand;
        if(!physicalCurrent||!controllerWeaponPoseForHand(0,side,controller,frame,hand))return false;
    }
    localOmega=rotateVector(inverseRigid(frame),trackedOmega);
    if(side==0)localOmega.x=-localOmega.x;
    return finite(localOmega);
}
}
