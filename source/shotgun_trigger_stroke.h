// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gun_index_sweep.h"
namespace bvr {
struct ShotgunTriggerStroke {
    static constexpr int end=8,entry=4;
    Matrix pose[2][end+1][19]{};
    bool valid=true;
    ShotgunTriggerStroke(){
        const auto& profile=gunTriggerProfiles[1];
        const int clip=findAuthoredHandClip(profile.handClip,1);
        if(clip<0||!gunIndexPoseForHand(1,false,1,pose[1][0])||!gunIndexPoseForHand(1,true,1,pose[1][end])){valid=false;return;}
        for(int i=entry;i<end;++i){
            Matrix key[19];
            if(!authoredHandPose(clip,1,profile.pressedTime*float(i-entry)/(end-entry),key)){valid=false;return;}
            for(unsigned j=0;j<19;++j)pose[1][i][j]=handJointDefinitions[1][j].finger==1?key[j]:pose[1][0][j];
        }
        GunIndexSweep logToFirst;
        if(!logToFirst.initialize(1,pose[1][0],pose[1][entry])){valid=false;return;}
        for(int i=1;i<entry;++i){
            HandCollisionPose unused;
            if(!logToFirst.sample(float(i)/entry,pose[1][i],unused)){valid=false;return;}
        }
        for(int i=0;i<=end;++i)if(!transferHandPose(1,0,pose[1][i],pose[0][i])){valid=false;return;}
    }
    int index(unsigned side,const Matrix (&local)[19])const{
        if(valid&&side<2)for(int i=0;i<=end;++i)if(!std::memcmp(local,pose[side][i],sizeof(local)))return i;
        return -1;
    }
};
inline const ShotgunTriggerStroke& shotgunTriggerStroke(){static const ShotgunTriggerStroke stroke;return stroke;}
inline bool intermediateShotgunIndex(unsigned kind,unsigned side,const Matrix (&local)[19]){
    if(kind!=1)return false;
    const int i=shotgunTriggerStroke().index(side,local);
    return i>0&&i<ShotgunTriggerStroke::end;
}
}
