// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "revolver_aux_tracks.generated.h"
#include "shotgun_aux_tracks.generated.h"
namespace bvr {
struct RevolverAuxSource241 {
    inline static constexpr const auto& keys=revolverAuxKeys241;
    inline static constexpr const auto& clips=revolverAuxClips241;
    inline static constexpr const auto& bind=revolverAuxBind241;
    static constexpr unsigned clipCount=12;
};
struct ShotgunAuxSource242 {
    inline static constexpr const auto& keys=shotgunAuxKeys242;
    inline static constexpr const auto& clips=shotgunAuxClips242;
    inline static constexpr const auto& bind=shotgunAuxBind242;
    static constexpr unsigned clipCount=29;
};
template<class Source>struct PackedWeaponAux {
    std::array<NativeAnimationKey,sizeof(Source::keys)/sizeof(Source::keys[0])> keys{};
    bool valid=true;
    PackedWeaponAux(){for(size_t i=0;i<keys.size();++i){const auto& k=Source::keys[i];
        if(!packAnimationKey(k.time,k.translation,k.rotation,keys[i])){valid=false;break;}}}
};
// Values only. The host supplies a current assembly/scope lease; no native
// animation, mesh, bone or world pointer survives a script call in this state.
template<class Source>struct WeaponAuxMotion {
    static_assert(Source::clipCount<=32);
    uint64_t token=0,scope=0,epoch=0;
    unsigned mask=0;
    bool normalizeWeights=false,normalizeLayers=true;
    float total=0;
    Vec3 translations[2]{};
    Quat rotations[2]{{0,0,0,0},{0,0,0,0}};
    bool add(unsigned clip,float time,float weight,bool loop){
        static const PackedWeaponAux<Source> packed;
        if(!token||clip>=Source::clipCount||(mask&(1u<<clip))||!packed.valid||
           !std::isfinite(time)||time<0||!std::isfinite(weight)||weight<=0||
           !std::isfinite(total+weight))return false;
        const auto& source=Source::clips[clip];
        if(time>source.duration)return false;
        AnimationSample sample[2];
        for(unsigned part=0;part<2;++part){
            const auto& track=source.tracks[part];
            if(track.first>packed.keys.size()||track.count>packed.keys.size()-track.first||
               !sampleNativeAnimation(packed.keys.data()+track.first,track.count,time,loop,sample[part]))return false;
        }
        for(unsigned part=0;part<2;++part){
            auto q=sample[part].rotation;auto& accumulated=rotations[part];
            // Native4e2ec0 folds W first, then3168e0 aligns with the running
            // layer accumulator. Preserve native animation enumeration order.
            if(q.w<0)q={-q.x,-q.y,-q.z,-q.w};
            if(q.x*accumulated.x+q.y*accumulated.y+q.z*accumulated.z+q.w*accumulated.w<0)
                q={-q.x,-q.y,-q.z,-q.w};
            accumulated={accumulated.x+q.x*weight,accumulated.y+q.y*weight,
                accumulated.z+q.z*weight,accumulated.w+q.w*weight};
            const auto& t=sample[part].translation;auto& sum=translations[part];
            sum={sum.x+t.x*weight,sum.y+t.y*weight,sum.z+t.z*weight};
        }
        total+=weight;mask|=1u<<clip;return true;
    }
    bool poses(Matrix (&out)[2])const{
        if(!token||!std::isfinite(total)||total<0)return false;
        Matrix pending[2];
        const float factor=normalizeWeights&&total>0?1.f/total:1.f;
        // All supported source tracks belong to the unmodified Default layer
        // (native missing-layer weight=1). No extra skeleton weight belongs
        // in the mechanical target; that would dilute it a second time.
        const float strength=normalizeLayers?1.f:total*factor;
        for(unsigned part=0;part<2;++part){
            AnimationSample sample{};sample.rotation={0,0,0,1};
            if(total>0){
                sample.translation={translations[part].x*factor,translations[part].y*factor,translations[part].z*factor};
                auto q=rotations[part];
                if(!normalizeAnimationQuat(q))return false;
                if(strength<.999f){
                    q={q.x*strength,q.y*strength,q.z*strength,1.f+(q.w-1.f)*strength};
                    if(!normalizeAnimationQuat(q))return false;
                }
                sample.rotation=q;
            }
            if(!applyNativeAnimation(Source::bind[part],sample,pending[part]))return false;
        }
        out[0]=pending[0];out[1]=pending[1];return true;
    }
};
using PackedRevolverAux241=PackedWeaponAux<RevolverAuxSource241>;
using RevolverAuxMotion241=WeaponAuxMotion<RevolverAuxSource241>;
using ShotgunAuxMotion242=WeaponAuxMotion<ShotgunAuxSource242>;
}
