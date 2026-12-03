// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_support_grips_180.generated.h"
#include "reload_grip.h"
#include <algorithm>
#include <cmath>
namespace bvr {
// Keep the visual wrap steady through ordinary shared movement inside the
// grip zone. A short fade beyond its edge avoids a sudden change as the
// controller and the rendered gun move at different points in an update.
// The native press still uses the unchanged grip radius.
inline float revolverSupportPoseWeight(float distance,float radius,bool attached=false) {
    if(!std::isfinite(distance)||distance<0||!std::isfinite(radius)||radius<=0)return 0;
    // After full contact the grip stays wrapped inside its native radius,
    // including when wrist rotation shifts the controller origin. Both
    // approach and withdrawal end at the same outer boundary.
    const float width=attached?.12f:.37f;
    const float weight=std::clamp((1.12f-distance/radius)/width,0.f,1.f);
    return weight*weight*(3.f-2.f*weight);
}
struct PackedSupportKeys180 {
    std::array<NativeAnimationKey,sizeof(supportSourceKeys180)/sizeof(supportSourceKeys180[0])> keys{};
    bool valid=true;
    PackedSupportKeys180(){for(size_t i=0;i<keys.size();++i){const auto& s=supportSourceKeys180[i];
        if(!packAnimationKey(s.time,s.translation,s.rotation,keys[i])){valid=false;break;}}}
};
inline bool sourceSupportChain180(AuthoredTrack chain,float time,Matrix& out){
    static const PackedSupportKeys180 packed;
    constexpr size_t count=sizeof(supportChainBones180)/sizeof(supportChainBones180[0]);
    if(!packed.valid||!std::isfinite(time)||chain.first>count||chain.count>count-chain.first)return false;
    Matrix result=identity();
    for(unsigned i=0;i<chain.count;++i){const auto& node=supportChainBones180[chain.first+i];const auto& track=node.track;
        if(track.first>packed.keys.size()||track.count>packed.keys.size()-track.first)return false;
        AnimationSample sample;Matrix local;
        if(!sampleNativeAnimation(packed.keys.data()+track.first,track.count,time,false,sample)||!applyNativeAnimation(node.bind,sample,local))return false;
        result=multiply(result,local);
    }
    out=result;return true;
}
// Pure source frame reconstruction. It neither aligns a controller/physical
// hand nor chooses a contact time. Caller must prove its own live permission,
// collision-tested adoption, warmed presentation and restoration separately.
inline bool authoredSupportPose180(unsigned family,float time,Matrix& handToWeapon,Matrix (&fingers)[19]){
    handToWeapon=identity();
    if(family>=sizeof(supportGripSources180)/sizeof(supportGripSources180[0])||!std::isfinite(time))return false;
    const auto& source=supportGripSources180[family];if(time<0||time>source.duration)return false;
    Matrix left,right,leftRigid,rightRigid,wristRigid;
    if(!sourceSupportChain180(source.chains[0],time,left)||!sourceSupportChain180(source.chains[1],time,right)||
       !weaponSocketFrame(left,leftRigid)||!weaponSocketFrame(right,rightRigid)||
       !weaponSocketFrame(authoredSockets[0].wrist,wristRigid))return false;
    Matrix weapon=multiply(right,reloadSocketOffsets[1]);
    // Native Prop_PlayerBody attaches at socket translation while inheriting
    // its parent-bone rotation. Full-chain translations already carry .01scale.
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)weapon.m[r*4+c]=rightRigid.m[r*4+c];
    const auto relative=multiply(wristRigid,multiply(inverseRigid(leftRigid),weapon));
    const auto clip=findAuthoredHandClip(source.leftClip,0);
    Matrix pose[19];if(clip<0||!rigidMatrix(relative)||!authoredHandPose(static_cast<unsigned>(clip),0,time,pose))return false;
    handToWeapon=relative;std::memcpy(fingers,pose,sizeof(pose));return true;
}
inline bool authoredSupportPoseForHand180(unsigned family,float time,unsigned side,
    Matrix& handToWeapon,Matrix (&fingers)[19]){
    if(side>1)return false;
    Matrix source,sourceFingers[19],result,pending[19];
    if(!authoredSupportPose180(family,time,source,sourceFingers)||
       !transferWeaponItemFrame(0,side,source,result)||!transferHandPose(0,side,sourceFingers,pending))return false;
    handToWeapon=result;std::memcpy(fingers,pending,sizeof(pending));return true;
}
}
