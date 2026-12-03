// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "reload_grips.generated.h"
#include "weapon_geometry.h"
#include "weapon_pose.h"
#include "hand_pose_transfer.h"
#include "ammunition_pinch.generated.h"
namespace bvr {
struct PackedReloadKeys {
    std::array<NativeAnimationKey,sizeof(reloadSourceKeys)/sizeof(reloadSourceKeys[0])> keys{};
    bool valid=true;
    PackedReloadKeys() {
        for(size_t i=0;i<keys.size();++i) {
            const auto& s=reloadSourceKeys[i];
            if(!packAnimationKey(s.time,s.translation,s.rotation,keys[i])){valid=false;break;}
        }
    }
};
inline bool reloadChain(AuthoredTrack chain,float time,Matrix& out) {
    static const PackedReloadKeys packed;
    constexpr size_t count=sizeof(reloadChainBones)/sizeof(reloadChainBones[0]);
    if(!packed.valid||!std::isfinite(time)||chain.first>count||chain.count>count-chain.first)return false;
    Matrix result=identity();
    for(unsigned i=0;i<chain.count;++i) {
        const auto& b=reloadChainBones[chain.first+i];const auto t=b.track;
        if(t.first>packed.keys.size()||t.count>packed.keys.size()-t.first)return false;
        AnimationSample s;Matrix local;
        if(!sampleNativeAnimation(packed.keys.data()+t.first,t.count,time,false,s)||
           !applyNativeAnimation(b.bind,s,local))return false;
        result=multiply(result,local);
    }
    out=result;return true;
}
// Both player clips have identical common-ancestor curves (export checked).
// Preserve attachment translation, then apply the native parent rotation.
// Normalize centimetre bone bases exactly once, leaving metre translations.
inline bool authoredReloadGrip(unsigned kind,float time,Matrix& cartridge,Matrix (&fingers)[19]) {
    if(kind>=2||!std::isfinite(time))return false;
    const auto& d=reloadGrips[kind];
    if(time<d.start||time>=d.end)return false;
    Matrix left,right,round,leftRigid,rightRigid,roundRigid,wristRigid;
    if(!reloadChain(d.chains[0],time,left)||!reloadChain(d.chains[1],time,right)||
       !reloadChain(d.chains[2],time,round)||!weaponSocketFrame(left,leftRigid)||
       !weaponSocketFrame(right,rightRigid)||!weaponSocketFrame(round,roundRigid)||
       !weaponSocketFrame(authoredSockets[d.side].wrist,wristRigid))return false;
    Matrix weapon=multiply(right,reloadSocketOffsets[1-d.side]);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)weapon.m[r*4+c]=rightRigid.m[r*4+c];
    Matrix result=multiply(wristRigid,multiply(inverseRigid(leftRigid),multiply(weapon,roundRigid)));
    const int clip=findAuthoredHandClip(d.clip,d.side);
    if(clip<0||!rigidMatrix(result)||!authoredHandPose(static_cast<unsigned>(clip),d.side,time,fingers))return false;
    cartridge=result;return true;
}
inline bool controllerReloadGrip(unsigned kind,const Matrix& grip,Matrix& cartridge,Matrix& hand,Matrix (&fingers)[19]) {
    if(kind>=2||!rigidMatrix(grip))return false;
    const unsigned side=reloadGrips[kind].side;
    const auto* p=nativeHandLandmarks[side];Matrix palm,local;
    if(!palmFrame(p[0],p[1],p[2],p[3],palm)||!authoredReloadGrip(kind,reloadGrips[kind].time,local,fingers))return false;
    const Matrix model=multiply(grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    const Matrix result=multiply(model,local);
    if(!rigidMatrix(model)||!rigidMatrix(result))return false;
    cartridge=result;hand=model;return true;
}
// Manual ammunition uses the user-selected pinch349, independently of native
// reload animation playback. Keep acquisition, recovery and finger collision
// on the same grip. Mirror through the verified rig transfer, never the mesh.
inline bool ammunitionPinchForHand(unsigned kind,unsigned side,Matrix& cartridge,Matrix (&fingers)[19]) {
    if(kind>=2||side>1)return false;
    Matrix frame,pending[19];
    if(!transferHandPose(0,side,ammunitionPinchFingers[kind],pending)||
       !transferAxialItemFrame(0,side,ammunitionPinchFrames[kind],frame))return false;
    cartridge=frame;std::memcpy(fingers,pending,sizeof(pending));return true;
}
inline bool leftReloadGrip(unsigned kind,Matrix& cartridge,Matrix (&fingers)[19]) {
    return ammunitionPinchForHand(kind,0,cartridge,fingers);
}
// Use the selected hand's authored rig without changing the existing
// leftReloadGrip contract or treating pose selection as acquisition permission.
inline bool reloadGripForHand(unsigned kind,unsigned side,Matrix& cartridge,Matrix (&fingers)[19]){
    return ammunitionPinchForHand(kind,side,cartridge,fingers);
}
}
