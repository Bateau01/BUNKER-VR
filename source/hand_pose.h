// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_rig.generated.h"
namespace bvr {
// Blend the analog fist into free-hand tracking. A single trigger press
// still permits pointing and leaves independently tracked fingers available.
inline void freeHandButtonCurls(float grip,float trigger,const float* tracked,float (&out)[5]) {
    float both=std::fmin(grip,trigger);
    for(unsigned i=0;i<5;++i) {
        float fallback=i==0?.55f*grip:i==1?trigger:grip;
        out[i]=std::fmax(both,tracked?tracked[i]:fallback);
    }
}
// Compute a complete pose before writing any native node. Invalid tracking
// cannot leave a mixture of current and previous finger transforms.
inline bool handPoseFromJointWeights(unsigned side,const float (&curls)[19],Matrix (&out)[19],unsigned mask=0x7ffffu) {
    Matrix pending[19];
    for(unsigned i=0;i<19;++i) if(mask&(1u<<i)) {
        const auto& joint=handJointDefinitions[side][i];
        float half=joint.angle*curls[i]*.5f,s=std::sin(half);
        Matrix rotation{};
        if(!poseMatrix({joint.axis.x*s,joint.axis.y*s,joint.axis.z*s,std::cos(half)},{},rotation))return false;
        pending[i]=multiply(joint.bind,rotation);
    }
    for(unsigned i=0;i<19;++i)if(mask&(1u<<i))out[i]=pending[i];
    return true;
}
inline bool jointHandPose(unsigned side,const float (&curls)[19],Matrix (&out)[19]) {
    if(side>1)return false;
    for(float curl:curls)if(!std::isfinite(curl)||curl<0||curl>1)return false;
    return handPoseFromJointWeights(side,curls,out);
}
inline bool freeHandPose(unsigned side,const float* curls,Matrix (&out)[19],
                         unsigned clearFingers=31,const float* trackedCurls=nullptr) {
    if(side>1||!curls)return false;
    const float* intent=trackedCurls?trackedCurls:curls;
    for(unsigned f=0;f<5;++f)
        if(!std::isfinite(curls[f])||curls[f]<0||curls[f]>1||
           !std::isfinite(intent[f])||intent[f]<0||intent[f]>1)return false;
    static constexpr Quat fist[2][19]=
#include "free_fist.generated.inc"
    ;
    float closed=intent[1];
    for(unsigned f=2;f<5;++f)closed=std::fmin(closed,intent[f]);
    const float blend=std::fmax(0.f,(closed-.75f)*4.f);
    Matrix pending[19];
    for(unsigned i=0;i<19;++i) {
        const auto& joint=handJointDefinitions[side][i];
        const float half=joint.angle*curls[joint.finger]*.5f, sine=std::sin(half);
        Quat q{joint.axis.x*sine,joint.axis.y*sine,joint.axis.z*sine,std::cos(half)};
        // A blocked digit stays on the exact swept curve independently of its neighbours.
        if(blend>0 && (clearFingers&(1u<<joint.finger))) {
            const Quat target=fist[side][i];
            const float sign=q.x*target.x+q.y*target.y+q.z*target.z+q.w*target.w<0?-1.f:1.f;
            q={q.x*(1-blend)+sign*target.x*blend,q.y*(1-blend)+sign*target.y*blend,
               q.z*(1-blend)+sign*target.z*blend,q.w*(1-blend)+sign*target.w*blend};
        }
        Matrix rotation;
        if(!poseMatrix(q,{},rotation))return false;
        pending[i]=multiply(joint.bind,rotation);
    }
    for(unsigned i=0;i<19;++i)out[i]=pending[i];
    return true;
}
}
