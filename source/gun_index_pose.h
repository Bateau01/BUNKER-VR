// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_pose.h"
#include "gun_trigger_profiles.generated.h"
namespace bvr {
// Geometry only. Selection does not accept firing or mutate a physics body.
// The wrist/socket and all non-index joints keep the verified idle grip.
struct GunIndexGrips {
    Matrix idle[2][19]{},pressed[2][19]{};bool valid=true;
    GunIndexGrips(){
        for(unsigned kind=0;kind<2;++kind){
            const int base=weaponHandClip(kind),fire=findAuthoredHandClip(gunTriggerProfiles[kind].handClip,1);
            Matrix source[19];
            if(base<0||fire<0||!authoredHandPose(static_cast<unsigned>(base),1,0,idle[kind])||
               !authoredHandPose(static_cast<unsigned>(fire),1,gunTriggerProfiles[kind].pressedTime,source)){valid=false;return;}
            for(unsigned i=0;i<19;++i)pressed[kind][i]=handJointDefinitions[1][i].finger==1?source[i]:idle[kind][i];
        }
    }
};
inline bool gunIndexPose(unsigned kind,bool pressed,Matrix (&out)[19]){
    if(kind>1)return false;
    static const GunIndexGrips poses;
    if(!poses.valid)return false;
    std::memcpy(out,pressed?poses.pressed[kind]:poses.idle[kind],sizeof(out));return true;
}
inline bool gunIndexPoseForHand(unsigned kind,bool pressed,unsigned side,Matrix (&out)[19]){
    if(side>1)return false;
    Matrix authored[19];
    return gunIndexPose(kind,pressed,authored)&&transferHandPose(1,side,authored,out);
}
struct GunTriggerParts {
    Matrix rest[2]{},pressed[2]{};bool valid=true;
    GunTriggerParts(){
        constexpr size_t count=sizeof(gunTriggerSourceKeys)/sizeof(gunTriggerSourceKeys[0]);
        std::array<NativeAnimationKey,count> keys{};
        for(size_t i=0;i<count;++i){const auto& s=gunTriggerSourceKeys[i];
            if(!packAnimationKey(s.time,s.translation,s.rotation,keys[i])){valid=false;return;}}
        for(unsigned kind=0;kind<2;++kind){
            const auto& p=gunTriggerProfiles[kind];
            if(p.first>count||p.count>count-p.first){valid=false;return;}
            for(unsigned state=0;state<2;++state){
                AnimationSample sample;Matrix result;
                if(!sampleNativeAnimation(keys.data()+p.first,p.count,state?p.pressedTime:0,false,sample)||
                   !applyNativeAnimation(p.bind,sample,result)){valid=false;return;}
                (state?pressed[kind]:rest[kind])=result;
            }
        }
    }
};
inline bool gunTriggerBonePose(unsigned kind,bool pressed,Matrix& out){
    if(kind>1)return false;
    static const GunTriggerParts poses;
    if(!poses.valid)return false;
    out=pressed?poses.pressed[kind]:poses.rest[kind];return true;
}
}
