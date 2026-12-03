// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_mechanism_pose.h"
namespace bvr {
inline float shotgunCheckProgress() {
    Matrix check,rear;
    if(!mechanismPose(9,0,check)||!mechanismPose(6,.53333336f,rear))return -1;
    const float travel=rear.m[3]-mechanismTracks[6].bind.m[3];
    return travel>0?(check.m[3]-mechanismTracks[6].bind.m[3])/travel:-1;
}
// Manual pump position, not elapsed animation time, drives the receiver.
// The native rearward stroke is monotonic from .467 to .53333336 seconds.
// Bone translations remain native centimetres; callers apply the native bind.
inline bool shotgunReceiverTime(float progress,float& time) {
    if(!std::isfinite(progress)||progress<0||progress>1)return false;
    if(progress==0){time=.467f;return true;}
    if(progress==1){time=.53333336f;return true;}
    Matrix rear;if(!mechanismPose(6,.53333336f,rear))return false;
    const float start=mechanismTracks[6].bind.m[3];
    const float target=start+(rear.m[3]-start)*progress;
    float low=.467f,high=.53333336f;
    for(unsigned i=0;i<24;++i) {
        const float mid=(low+high)*.5f;Matrix pump;
        if(!mechanismPose(6,mid,pump))return false;
        if(pump.m[3]<target)low=mid;else high=mid;
    }
    time=(low+high)*.5f;return true;
}
inline bool shotgunReceiverPose(unsigned part,float progress,Matrix& out) {
    if(part>=3||!std::isfinite(progress)||progress<0||progress>1)return false;
    const float checkProgress=shotgunCheckProgress();
    if(!(checkProgress>0&&checkProgress<1))return false;
    float time,checkTime;
    if(!shotgunReceiverTime(progress,time)||!shotgunReceiverTime(checkProgress,checkTime))return false;
    AnimationSample native,check,sourceCheck;
    const unsigned track=11+2*part;
    if(!mechanismAnimation(track,time,native)||!mechanismAnimation(track,checkTime,sourceCheck)||
       !mechanismAnimation(track+1,0,check))return false;
    // These audited parts have one slide or a Z hinge. Refuse a future asset
    // that introduces another axis instead of silently flattening it.
    for(const auto* sample:{&native,&check,&sourceCheck})
        if(std::fabs(sample->rotation.x)+std::fabs(sample->rotation.y)>.0001f)return false;
    // The dedicated check clip differs slightly from the firing curve at the
    // same pump travel. Retain that check pose, fading the correction to zero
    // at both mechanical endpoints. Reversal retraces this physical pose;
    // no timed feed/ejection animation events are played.
    const float weight=progress<=checkProgress?progress/checkProgress:(1-progress)/(1-checkProgress);
    native.translation.x+=(check.translation.x-sourceCheck.translation.x)*weight;
    native.translation.y+=(check.translation.y-sourceCheck.translation.y)*weight;
    native.translation.z+=(check.translation.z-sourceCheck.translation.z)*weight;
    const float angle=2*std::atan2(native.rotation.z,native.rotation.w)+
        2*(std::atan2(check.rotation.z,check.rotation.w)-std::atan2(sourceCheck.rotation.z,sourceCheck.rotation.w))*weight;
    native.rotation={0,0,std::sin(angle*.5f),std::cos(angle*.5f)};
    if(!applyNativeAnimation(mechanismTracks[track].bind,native,out))return false;
    if(part==0) {
        // The bolt and pump form one physical slide. Native epsilon-biased
        // interpolation of separately keyed tracks differs by fractions of a
        // millimetre near key boundaries; do not turn that into mechanical play.
        Matrix pump;if(!shotgunPumpPose(progress,pump))return false;
        out.m[3]=mechanismTracks[track].bind.m[3]+pump.m[3]-mechanismTracks[6].bind.m[3];
    }
    return true;
}
inline float shotgunHammerTravel() {
    Matrix pump,rear;
    if(!mechanismPose(6,.5f,pump)||!mechanismPose(6,.53333336f,rear))return -1;
    return (pump.m[3]-mechanismTracks[6].bind.m[3])/(rear.m[3]-mechanismTracks[6].bind.m[3]);
}
inline bool shotgunHammerPose(float progress,Matrix& out) {
    if(!std::isfinite(progress)||progress<0||progress>1)return false;
    AnimationSample released,cocked,sourceEnd;float time;
    if(!shotgunReceiverTime(progress*shotgunHammerTravel(),time)||
       !mechanismAnimation(17,time,released)||!mechanismAnimation(18,0,cocked)||
       !mechanismAnimation(17,.5f,sourceEnd))return false;
    // A spring-loaded hammer follows the furthest accepted cocking stroke;
    // caller retains progress on reversal. Never replay the timed fire clip.
    if(std::fabs(released.rotation.x)+std::fabs(released.rotation.y)+
       std::fabs(cocked.rotation.x)+std::fabs(cocked.rotation.y)>.0001f)return false;
    const float angle=2*std::atan2(released.rotation.z,released.rotation.w)+2*progress*
        (std::atan2(cocked.rotation.z,cocked.rotation.w)-std::atan2(sourceEnd.rotation.z,sourceEnd.rotation.w));
    released.rotation={0,0,std::sin(angle*.5f),std::cos(angle*.5f)};
    return applyNativeAnimation(mechanismTracks[17].bind,released,out);
}
// After the rear detent, physical return travel drives the authored feeding
// phase through its chambering event. Native pump translation has already
// stopped before that event, so inverting that translation would omit the
// last ~2cm of shell seating. Remap the whole return phase to manual travel;
// the bolt itself remains mechanically constrained to the actual pump.
// Native timeline is reference geometry only: no events or elapsed-time drive.
inline bool shotgunReturnPose(unsigned part,float progress,Matrix& out) {
    if(part>3||!std::isfinite(progress)||progress<0||progress>1)return false;
    constexpr float rear=.53333336f,chambered=shotgunFeedChamberTime;
    const unsigned track=part==3?19:11+part*2;
    if(!mechanismPose(track,rear+(chambered-rear)*(1-progress),out))return false;
    if(part==0) {
        Matrix pump;if(!shotgunPumpPose(progress,pump))return false;
        out.m[3]=mechanismTracks[track].bind.m[3]+pump.m[3]-mechanismTracks[6].bind.m[3];
    }
    return true;
}
}
