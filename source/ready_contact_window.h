// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include "held_servo.h"

namespace bvr {
inline bool staysOnContactApproach(Vec3 surface,const Matrix& before,const Matrix& after,float sideways,float withdraw=.0005f){
    const Vec3 start=heldPosition(before),travel=subtract(heldPosition(after),start);
    Vec3 toward=subtract(surface,start);
    const float depth=heldLength(toward);
    if(!unit(toward))return false;
    const float advance=dot(travel,toward);
    const Vec3 across=subtract(travel,heldScale(toward,advance));
    // A squeeze can take several steps while a player continues reaching.
    // Keep the original contact ahead of the wrist and reject withdrawal
    // or sliding sideways off the touched patch.
    return advance>=-withdraw && advance<=depth && dot(across,across)<=sideways*sideways;
}
// R88p (arenawheel r88pm60: a hand resting on a free-turning wheel rim, controller unmoved (trackedMm=0), was
// refused 4 times in 6: the solver separated the PHYSICAL hand 0.5-0.8 mm from the rim between the ready contact
// and the squeeze, more than the 0.5 mm withdrawal bound). The controller (the player's intent) keeps 0.5 mm; the
// physical hand may rebound up to 3 mm, still far below a real withdrawal (18 mm in the tests).
constexpr float physicalHandReboundWithdraw=.003f;
// A loose pickup can roll between a verified single-object touch and the
// first squeeze. Compare the two material points that touched in world space.
inline bool pickupPatchStayedTogether(Vec3 at,const Matrix& handBefore,const Matrix& handNow,
                                      const Matrix& bodyBefore,const Matrix& bodyNow,float gap=.012f) {
    if(!rigidMatrix(handBefore)||!rigidMatrix(handNow)||!rigidMatrix(bodyBefore)||!rigidMatrix(bodyNow))return false;
    const Vec3 handPoint=transform(multiply(handNow,inverseRigid(handBefore)),at);
    const Vec3 bodyPoint=transform(multiply(bodyNow,inverseRigid(bodyBefore)),at);
    return heldLength(subtract(handPoint,bodyPoint))<=gap;
}
// A fresh readiness pulse already identifies the single loose body the finger
// touched. During the first squeeze, input may keep advancing while that body
// rolls across the finger and the solver deflects the wrist.
inline bool loosePickupSqueezeAtContact(Vec3 contact,const Matrix& before,const Matrix& press) {
    return rigidMatrix(before) && rigidMatrix(press) &&
           heldLength(subtract(heldPosition(press),heldPosition(before)))<=.020f &&
           heldLength(handRotationError(before,press))<=.10f &&
           staysOnContactApproach(contact,before,press,.012f);
}
inline bool trackedPickupContactAtSqueeze(Vec3 contact,const Matrix& readyController,const Matrix& pressController,
                                          const Matrix& readyBody,const Matrix& bodyNow) {
    if(!loosePickupSqueezeAtContact(contact,readyController,pressController) ||
       !rigidMatrix(readyBody) || !rigidMatrix(bodyNow))return false;
    const Vec3 pivot=heldPosition(readyBody);
    if(heldLength(subtract(heldPosition(bodyNow),pivot))>.020f ||
       heldLength(handRotationError(readyBody,bodyNow))>.35f)return false;
    // A rounded pickup rolls a different bit of its surface under the same
    // closing finger. The two retail floor pickups have their contact skin
    // within 10.5 cm of the body pivot. Keep remote ends of longer props
    // subject to the original material-point travel limit.
    if(heldLength(subtract(contact,pivot))<=.105f)return true;
    const Vec3 bodyPoint=transform(multiply(bodyNow,inverseRigid(readyBody)),contact);
    return heldLength(subtract(bodyPoint,contact))<=.020f;
}
// A script may consume the edge after an additional Newton step. Use the
// sampled pose at the edge to distinguish ordinary rolling across those two
// intervals from a single jump. Keep the total displacement and original reach bounded.
inline bool compactPickupAcrossPress(Vec3 at,const Matrix& readyController,const Matrix& pressController,
                                    const Matrix& dispatchController,const Matrix& before,
                                    const Matrix& atPress,const Matrix& after) {
    if(!rigidMatrix(before)||!rigidMatrix(atPress)||!rigidMatrix(after) ||
       heldLength(subtract(at,heldPosition(before)))>.105f ||
       heldLength(subtract(heldPosition(after),heldPosition(before)))>.020f ||
       !loosePickupSqueezeAtContact(at,readyController,dispatchController) ||
       !trackedPickupContactAtSqueeze(at,readyController,pressController,before,atPress))return false;
    const Vec3 atEdge=transform(multiply(atPress,inverseRigid(before)),at);
    return trackedPickupContactAtSqueeze(atEdge,pressController,dispatchController,atPress,after);
}
// A readiness pulse was issued for a real, single-body contact. Only the
// original squeeze while the hand is still on that surface may use it.
inline bool handStayedAtReadySurface(Vec3 surface,const Matrix& targetAtTouch,const Matrix& targetAtPress,
                                   const Matrix& handAtTouch,const Matrix& handAtPress) {
    if(!rigidMatrix(targetAtTouch) || !rigidMatrix(targetAtPress) ||
       !rigidMatrix(handAtTouch) || !rigidMatrix(handAtPress))return false;
    return staysOnContactApproach(surface,targetAtTouch,targetAtPress,.008f) &&
           heldLength(handRotationError(targetAtTouch,targetAtPress))<=.10f &&
           staysOnContactApproach(surface,handAtTouch,handAtPress,.012f,physicalHandReboundWithdraw);
}
}
