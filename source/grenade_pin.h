// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "grenade_pin.generated.h"
#include "gas_grenade_pin.generated.h"
#include "weapon_geometry.h"
namespace bvr {
template<size_t N> struct PackedPinKeys {
    std::array<NativeAnimationKey,N> keys{};
    bool valid=true;
    PackedPinKeys(const AuthoredSourceKey (&source)[N]){for(size_t i=0;i<keys.size();++i){const auto& k=source[i];
        if(!packAnimationKey(k.time,k.translation,k.rotation,keys[i])){valid=false;break;}}}
};
template<size_t N,class Clip> inline bool samplePinProfile(const PackedPinKeys<N>& packed,
    const Clip (&clips)[2],const Matrix (&bind)[2],unsigned clip,float time,Matrix (&out)[2]) {
    if(!packed.valid||clip>1||!std::isfinite(time)||time<0||time>clips[clip].duration)return false;
    Matrix candidate[2];
    for(unsigned i=0;i<2;++i){const auto& track=clips[clip].tracks[i];AnimationSample pose;
        if(track.first>packed.keys.size()||track.count>packed.keys.size()-track.first||
           !sampleNativeAnimation(packed.keys.data()+track.first,track.count,time,false,pose)||
           !applyNativeAnimation(bind[i],pose,candidate[i]))return false;}
    out[0]=candidate[0];out[1]=candidate[1];return true;
}
inline bool authoredGrenadePinPose(unsigned clip,float time,Matrix (&out)[2]) {
    static const PackedPinKeys packed(grenadePinKeys);
    return samplePinProfile(packed,grenadePinClips,grenadePinBind,clip,time,out);
}
inline bool authoredGasGrenadePinPose(unsigned clip,float time,Matrix (&out)[2]) {
    static const PackedPinKeys packed(gasGrenadePinKeys);
    return samplePinProfile(packed,gasGrenadePinClips,gasGrenadePinBind,clip,time,out);
}
inline bool pinProfilePose(unsigned kind,unsigned clip,float time,Matrix (&out)[2]) {
    if(kind==0)return authoredGrenadePinPose(clip,time,out);
    return kind==1&&authoredGasGrenadePinPose(clip,time,out);
}
// Parent may carry the native .01 mesh scale; external frames use metres.
// No animation events or inventory/fuse actions occur during sampling.
inline bool grenadePinFrames(const Matrix& parent,const Matrix (&local)[2],Matrix& pin,Matrix& ring) {
    const Matrix first=multiply(parent,local[0]),second=multiply(first,local[1]);
    Matrix p,r;if(!weaponSocketFrame(first,p)||!weaponSocketFrame(second,r))return false;
    pin=p;ring=r;return true;
}
}
