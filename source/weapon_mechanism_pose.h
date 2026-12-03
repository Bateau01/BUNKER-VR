// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_mechanisms.generated.h"
#include "weapon_geometry.h"
#include "revolver_hinge_168.generated.h"
namespace bvr {
struct PackedMechanismKeys {
    std::array<NativeAnimationKey,sizeof(mechanismSourceKeys)/sizeof(mechanismSourceKeys[0])> keys{};
    bool valid=true;
    PackedMechanismKeys(){
        for(size_t i=0;i<keys.size();++i){const auto& k=mechanismSourceKeys[i];
            if(!packAnimationKey(k.time,k.translation,k.rotation,keys[i])){valid=false;break;}}
    }
};
inline bool mechanismAnimation(unsigned track,float time,AnimationSample& pose) {
    static const PackedMechanismKeys packed;
    if(!packed.valid||track>=sizeof(mechanismTracks)/sizeof(mechanismTracks[0])||!std::isfinite(time))return false;
    const auto& d=mechanismTracks[track];
    if(time<0||time>d.duration||d.keys.first>packed.keys.size()||d.keys.count>packed.keys.size()-d.keys.first)return false;
    return sampleNativeAnimation(packed.keys.data()+d.keys.first,d.keys.count,time,false,pose);
}
inline bool mechanismPose(unsigned track,float time,Matrix& out) {
    AnimationSample pose;
    return mechanismAnimation(track,time,pose)&&applyNativeAnimation(mechanismTracks[track].bind,pose,out);
}
// Unmodified source reconstruction for evidence and native curve comparisons.
// Flat reload/check clips include axial spin and a chamber-index correction.
inline bool sourceRevolverMechanismPose(bool closing,float progress,float chamberAngle,Matrix& cylinder,Matrix& release) {
    if(!std::isfinite(progress)||progress<0||progress>1||!std::isfinite(chamberAngle))return false;
    const unsigned index=closing?2:0;Matrix local,lever,roll;
    const float time=progress*mechanismTracks[index].duration;
    if(!mechanismPose(index,time,local)||!mechanismPose(index+1,time,lever)||
       !poseMatrix({std::sin(chamberAngle*.5f),0,0,std::cos(chamberAngle*.5f)},{},roll))return false;
    cylinder=multiply(local,roll);release=lever;return true;
}
// VR moves the retained closed cylinder rigidly about the source-derived
// hinge. No copied full-animation spin and no logical chamber reindexing.
inline bool revolverMechanismPose(bool closing,float progress,float chamberAngle,Matrix& cylinder,Matrix& release){
    if(!std::isfinite(progress)||progress<0||progress>1||!std::isfinite(chamberAngle))return false;
    Matrix closed,unused,roll;
    if(!sourceRevolverMechanismPose(true,1,0,closed,unused)||
       !poseMatrix({std::sin(chamberAngle*.5f),0,0,std::cos(chamberAngle*.5f)},{},roll))return false;
    const float angle=revolverHingeSwing168*(closing?1-progress:progress),c=std::cos(angle),s=std::sin(angle);
    Matrix swing=identity();swing.m[5]=swing.m[10]=c;swing.m[6]=-s;swing.m[9]=s;
    swing.m[7]=revolverHingeY168-(c*revolverHingeY168-s*revolverHingeZ168);
    swing.m[11]=revolverHingeZ168-(s*revolverHingeY168+c*revolverHingeZ168);
    cylinder=multiply(multiply(swing,closed),roll);
    const unsigned track=closing?3:1;
    return mechanismPose(track,progress*mechanismTracks[track].duration,release)&&rigidMatrix(cylinder);
}
inline bool revolverClosedFrame168(const Matrix& parent,Matrix& closedWorld){
    Matrix closed,lever;
    return sourceRevolverMechanismPose(true,1,0,closed,lever)&&weaponSocketFrame(multiply(parent,closed),closedWorld);
}
inline bool shotgunPumpPose(float progress,Matrix& out) {
    if(!std::isfinite(progress)||progress<0||progress>1)return false;
    Matrix rear;if(!mechanismPose(6,.53333336f,rear))return false;
    out=mechanismTracks[6].bind;
    // The pump is a linear slide. Keep its bind orientation and interpolate
    // the source animation's mechanical endpoints, not its timed easing.
    for(unsigned i: {3u,7u,11u})out.m[i]+=(rear.m[i]-out.m[i])*progress;
    return true;
}
inline bool shotgunEjectPose(float progress,Matrix& out,Vec3& kick) {
    if(!std::isfinite(progress)||progress<0||progress>1)return false;
    // Native case extraction reaches the side port at .585 seconds. Retain
    // that path up to physical release; do not play its authored airborne arc.
    constexpr float start=.467f,release=.585f,step=.001f;
    Matrix checkPump,rear;
    if(!mechanismPose(9,0,checkPump)||!mechanismPose(6,.53333336f,rear))return false;
    const float checkProgress=(checkPump.m[3]-mechanismTracks[6].bind.m[3])/
        (rear.m[3]-mechanismTracks[6].bind.m[3]);
    if(!(checkProgress>0&&checkProgress<1))return false;
    AnimationSample check,pose;
    if(!mechanismAnimation(10,0,check))return false;
    if(progress<=checkProgress) {
        // Physical partial rack: retain the native chamber-check shell pose,
        // instead of advancing the firing animation towards airborne motion.
        const float t=progress/checkProgress;
        pose.translation={check.translation.x*t,check.translation.y*t,check.translation.z*t};
        pose.rotation={check.rotation.x*t,check.rotation.y*t,check.rotation.z*t,1+(check.rotation.w-1)*t};
    } else {
        const float t=(progress-checkProgress)/(1-checkProgress);
        AnimationSample initial;
        if(!mechanismAnimation(8,start,initial)||
           !mechanismAnimation(8,start+(release-start)*t,pose))return false;
        // Anchor the native extraction curve at the check endpoint, fading
        // the offset out before release. Preserve its final pose and kick.
        pose.translation.x+=(check.translation.x-initial.translation.x)*(1-t);
        pose.translation.y+=(check.translation.y-initial.translation.y)*(1-t);
        pose.translation.z+=(check.translation.z-initial.translation.z)*(1-t);
        pose.rotation={check.rotation.x*(1-t)+pose.rotation.x*t,
            check.rotation.y*(1-t)+pose.rotation.y*t,
            check.rotation.z*(1-t)+pose.rotation.z*t,
            check.rotation.w*(1-t)+pose.rotation.w*t};
    }
    if(!normalizeAnimationQuat(pose.rotation)||!applyNativeAnimation(shotgunEjectBind,pose,out))return false;
    Matrix before,after,releasePose;
    if(!mechanismPose(8,release-step,before)||!mechanismPose(8,release+step,after)||
       !mechanismPose(8,release,releasePose))return false;
    const Vec3 parentVelocity{(after.m[3]-before.m[3])*.01f/(2*step),
        (after.m[7]-before.m[7])*.01f/(2*step),(after.m[11]-before.m[11])*.01f/(2*step)};
    kick=rotateVector(inverseRigid(releasePose),parentVelocity);
    return finite(kick);
}
}
