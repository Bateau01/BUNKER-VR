// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include "hand_frame.h"

namespace bvr {
inline Vec3 rotateVector(const Matrix& m,Vec3 v) {
    return {m.m[0]*v.x+m.m[1]*v.y+m.m[2]*v.z,
            m.m[4]*v.x+m.m[5]*v.y+m.m[6]*v.z,
            m.m[8]*v.x+m.m[9]*v.y+m.m[10]*v.z};
}
struct ProjectileRay {Vec3 origin,direction;};
// Bunker cMatrixf::GetForward (0x673470) reads positive row 2. The native
// firing script transposes first, so the muzzle's positive Z COLUMN is the
// projectile direction. This differs from OpenXR grip's negative Z axis.
// Caller supplies a current, authorized weapon pose, never a camera fallback.
inline bool weaponProjectile(const Matrix& weaponWorld,const Matrix& muzzleLocal,
                             Vec3 localSpread,ProjectileRay& out) {
    if(!rigidMatrix(weaponWorld)||!rigidMatrix(muzzleLocal)||!finite(localSpread)||
       dot(localSpread,localSpread)>.010001f)return false;
    Matrix muzzle=multiply(weaponWorld,muzzleLocal);
    Vec3 direction=rotateVector(muzzle,{localSpread.x,localSpread.y,1+localSpread.z});
    if(!unit(direction))return false;
    ProjectileRay result{{muzzle.m[3],muzzle.m[7],muzzle.m[11]},direction};
    if(!finite(result.origin))return false;
    out=result;return true;
}
struct EjectionMotion {Matrix pose;Vec3 velocity;};
// Native weapon bone world matrices retain the authored .01 skeleton scale.
// Preserve metre-space translation and remove that scale once from the basis.
// A refreshed native bone matrix is required; this cannot detect stale caches.
inline bool weaponSocketFrame(const Matrix& boneWorld,Matrix& out) {
    for(float value:boneWorld.m)if(!std::isfinite(value))return false;
    if(std::fabs(boneWorld.m[12])>1e-6f||std::fabs(boneWorld.m[13])>1e-6f||
       std::fabs(boneWorld.m[14])>1e-6f||std::fabs(boneWorld.m[15]-1)>1e-6f)return false;
    Matrix result=boneWorld;
    for(unsigned column=0;column<3;++column) {
        float scale=0;
        for(unsigned row=0;row<3;++row)scale+=boneWorld.m[row*4+column]*boneWorld.m[row*4+column];
        scale=std::sqrt(scale);
        // R24 r24p: the pump bone of the held shotgun read scale 0.010001 while the
        // pump hand aligned (float drift in the animated bone chain); the 1e-6
        // tolerance (0.01%) then dropped the slide contact and the pump grip.
        // 0.1% still rejects any real rescale; orthonormality is checked below.
        if(std::fabs(scale-.01f)>1e-5f)return false;
        for(unsigned row=0;row<3;++row)result.m[row*4+column]/=scale;
    }
    // R24 r24aa/r24ab: column lengths alone leave the animated chain's shear;
    // two such frames composed failed rigidMatrix (pump stroke, support pose).
    if(!rigidifyNearRigid(result))return false;
    out=result;return true;
}
// Authored ejection socket follows the moving gun. Once released, native
// physics supplies WORLD gravity; it must not tilt with the controller.
inline bool weaponEjection(const Matrix& weaponWorld,const Matrix& socketLocal,
                           Vec3 weaponVelocity,Vec3 worldAngularVelocity,
                           Vec3 socketVelocity,EjectionMotion& out,
                           Vec3 articulationVelocity={}) {
    if(!rigidMatrix(weaponWorld)||!rigidMatrix(socketLocal)||!finite(weaponVelocity)||
       !finite(worldAngularVelocity)||!finite(socketVelocity)||!finite(articulationVelocity))return false;
    Matrix pose=multiply(weaponWorld,socketLocal);
    Vec3 offset=rotateVector(weaponWorld,{socketLocal.m[3],socketLocal.m[7],socketLocal.m[11]});
    Vec3 tangential=cross(worldAngularVelocity,offset),relative=rotateVector(pose,socketVelocity);
    // Cylinder/pump motion is measured relative to the weapon, so rotate it
    // by the gun only. The authored ejection kick is socket-local instead.
    Vec3 articulated=rotateVector(weaponWorld,articulationVelocity);
    Vec3 v{weaponVelocity.x+tangential.x+relative.x+articulated.x,
           weaponVelocity.y+tangential.y+relative.y+articulated.y,
           weaponVelocity.z+tangential.z+relative.z+articulated.z};
    if(!rigidMatrix(pose)||!finite(v))return false;
    out={pose,v};return true;
}
// S26EF/EH initial holster draw invariant. Physical contact POSITION anchors
// the item, but physical-hand rotation is not applied a second time. Regrabs
// must use their measured contact relation instead of calling this helper.
inline bool initialItemGrip(const Matrix& controller,const Matrix& authoredRotation,
                            Vec3 itemAnchor,Vec3 physicalContact,Matrix& out) {
    if(!rigidMatrix(controller)||!rigidMatrix(authoredRotation)||!finite(itemAnchor)||!finite(physicalContact))return false;
    if(authoredRotation.m[3]!=0||authoredRotation.m[7]!=0||authoredRotation.m[11]!=0)return false;
    Matrix result=multiply(controller,authoredRotation);
    Vec3 anchor=rotateVector(result,itemAnchor);
    result.m[3]=physicalContact.x-anchor.x;result.m[7]=physicalContact.y-anchor.y;result.m[11]=physicalContact.z-anchor.z;
    if(!rigidMatrix(result))return false;
    out=result;return true;
}
}
