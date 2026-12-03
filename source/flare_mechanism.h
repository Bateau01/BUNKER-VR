// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "flare_mechanism.generated.h"
namespace bvr {
struct PackedFlareKeys {
    std::array<NativeAnimationKey,sizeof(flareKeys)/sizeof(flareKeys[0])> keys{};
    bool valid=true;
    PackedFlareKeys(){for(size_t i=0;i<keys.size();++i){const auto& k=flareKeys[i];
        if(!packAnimationKey(k.time,k.translation,k.rotation,keys[i])){valid=false;break;}}}
};
// Native local bone matrices, including authored scale. No gameplay side effects.
inline bool authoredFlareBone(unsigned clip,float time,unsigned bone,Matrix& output){
    if(clip>1||bone>=9||!std::isfinite(time)||time<0||time>flareClips[clip].duration)return false;
    static const PackedFlareKeys packed;
    if(!packed.valid)return false;
    const auto& t=flareClips[clip].tracks[bone];AnimationSample pose;Matrix candidate;
    if(t.first>packed.keys.size()||t.count>packed.keys.size()-t.first||
       !sampleNativeAnimation(packed.keys.data()+t.first,t.count,time,false,pose)||
       !applyNativeAnimation(flareBind[bone],pose,candidate))return false;
    output=candidate;return true;
}
}
