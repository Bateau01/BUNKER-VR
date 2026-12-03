// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "authored_hand_poses.generated.h"
#include "hand_rig.generated.h"
#include <array>
#include <cstring>
namespace bvr {
inline constexpr size_t authoredHandClipCount=sizeof(authoredHandClips)/sizeof(authoredHandClips[0]);
// R29 cleanup: clips nothing looked up keep their index but carry no keys
// (assets/authored-clips-stripped.json). They are never returned as found.
inline bool authoredClipStripped(const AuthoredHandClip& clip) {
    if(clip.socket.count)return false;
    for(const auto& track:clip.tracks)if(track.count)return false;
    return true;
}
inline int findAuthoredHandClip(const char* name,unsigned side) {
    if(!name||side>1)return -1;
    for(size_t i=0;i<authoredHandClipCount;++i)
        if(authoredHandClips[i].side==side&&!std::strcmp(authoredHandClips[i].name,name))
            return authoredClipStripped(authoredHandClips[i])?-1:static_cast<int>(i);
    return -1;
}
// Immutable per-process cache, initialized once with the same compressor
// used by the tested native animation sampler. No render-frame allocation.
struct PackedAuthoredKeys {
        std::array<NativeAnimationKey,sizeof(authoredSourceKeys)/sizeof(authoredSourceKeys[0])> keys{};
        bool valid=true;
        PackedAuthoredKeys() {
            for(size_t i=0;i<keys.size();++i) {
                const auto& s=authoredSourceKeys[i];
                if(!packAnimationKey(s.time,s.translation,s.rotation,keys[i])){valid=false;break;}
            }
        }
};
inline const PackedAuthoredKeys& packedAuthoredKeys() {
    static const PackedAuthoredKeys packed;return packed;
}
inline bool authoredHandPose(unsigned index,unsigned side,float time,Matrix (&out)[19]) {
    if(index>=authoredHandClipCount||side>1||authoredHandClips[index].side!=side||!std::isfinite(time))return false;
    const auto& packed=packedAuthoredKeys();
    if(!packed.valid)return false;
    const auto& clip=authoredHandClips[index];
    // Static grips use time zero; optional animation preview is clamped to
    // the authored clip. Game animation events are never invoked by posing.
    time=std::fmax(0.f,std::fmin(time,clip.duration));
    Matrix pending[19];
    for(unsigned joint=0;joint<19;++joint) {
        const auto& t=clip.tracks[joint];AnimationSample sample;
        if(t.first>packed.keys.size()||t.count>packed.keys.size()-t.first||
           !sampleNativeAnimation(packed.keys.data()+t.first,t.count,time,false,sample)||
           !applyNativeAnimation(handJointDefinitions[side][joint].bind,sample,pending[joint]))return false;
    }
    for(unsigned joint=0;joint<19;++joint)out[joint]=pending[joint];
    return true;
}
// Item transforms preserve the engine's authored socket offset. Certain item
// types request the socket parent bone rotation instead (Prop_PlayerBody.hps).
// Return wrist-centred model space; tracking placement is composed by caller.
inline bool authoredItemSocket(unsigned index,unsigned side,float time,bool parentRotation,Matrix& out) {
    if(index>=authoredHandClipCount||side>1||authoredHandClips[index].side!=side||!std::isfinite(time))return false;
    const auto& packed=packedAuthoredKeys();if(!packed.valid)return false;
    const auto& clip=authoredHandClips[index];const auto& track=clip.socket;
    if(track.first>packed.keys.size()||track.count>packed.keys.size()-track.first)return false;
    time=std::fmax(0.f,std::fmin(time,clip.duration));
    AnimationSample sample;Matrix animated;
    if(!sampleNativeAnimation(packed.keys.data()+track.first,track.count,time,false,sample)||
       !applyNativeAnimation(authoredSockets[side].bind,sample,animated))return false;
    Matrix parent=multiply(authoredSockets[side].wrist,animated);
    Matrix result=multiply(parent,authoredSockets[side].offset);
    if(parentRotation)for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)
        result.m[row*4+col]=parent.m[row*4+col]*100.f;
    // Imported root scale must cancel. Refuse to enlarge/shrink an item if
    // a changed asset violates this contract.
    Matrix check=multiply(result,inverseRigid(result));
    for(unsigned i=0;i<16;++i)
        if(!std::isfinite(result.m[i])||std::fabs(check.m[i]-identity().m[i])>2e-4f)return false;
    out=result;return true;
}
}
