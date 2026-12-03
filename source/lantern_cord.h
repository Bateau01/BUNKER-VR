// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "lantern_cord.generated.h"
#include "weapon_geometry.h"
#include "lantern_pull_grip.h"
namespace bvr {
struct PackedCordKeys {
    std::array<NativeAnimationKey,sizeof(lanternCordKeys)/sizeof(lanternCordKeys[0])> keys{};
    bool valid=true;
    PackedCordKeys(){for(size_t i=0;i<keys.size();++i){const auto& k=lanternCordKeys[i];
        if(!packAnimationKey(k.time,k.translation,k.rotation,keys[i])){valid=false;break;}}}
};
inline bool authoredCordPose(unsigned clip,float time,Matrix (&out)[6]) {
    static const PackedCordKeys packed;
    if(!packed.valid||clip>1||!std::isfinite(time)||time<0||time>lanternCordClips[clip].duration)return false;
    for(unsigned i=0;i<6;++i){const auto& t=lanternCordClips[clip].tracks[i];AnimationSample sample;
        if(t.first>packed.keys.size()||t.count>packed.keys.size()-t.first||
           !sampleNativeAnimation(packed.keys.data()+t.first,t.count,time,false,sample)||
           !applyNativeAnimation(lanternCordBind[i],sample,out[i]))return false;}
    return true;
}
inline bool cordWorldFrames(const Matrix& parent,const Matrix (&local)[6],Matrix (&world)[6]) {
    Matrix scaled=parent;
    for(unsigned i=0;i<6;++i){scaled=multiply(scaled,local[i]);if(!weaponSocketFrame(scaled,world[i]))return false;}
    return true;
}
struct CordTravel {float resting=0,maximum=0;bool valid=false;};
inline CordTravel authoredCordTravel(bool loopCenter=false) {
    CordTravel result;Matrix local[6],world[6];
    if(!authoredCordPose(0,0,local)||!cordWorldFrames(lanternCordParent,local,world))return result;
    auto length=[&](){const Vec3 p=transform(world[5],loopCenter?lanternRingCenter:Vec3{});
        const Vec3 v{p.x-world[0].m[3],p.y-world[0].m[7],p.z-world[0].m[11]};return std::sqrt(dot(v,v));};
    result.resting=length();
    for(unsigned i=0;i<=400;++i) {
        if(!authoredCordPose(1,lanternCordClips[1].duration*float(i)/400,local)||!cordWorldFrames(lanternCordParent,local,world))return {};
        result.maximum=std::fmax(result.maximum,length());
    }
    result.valid=result.resting>.001f&&result.maximum>result.resting+.1f&&result.maximum<1.f;
    return result;
}
// A held cord is taut between its authored exit and the physical pinch.
// Keep the original skin/bones. Local translations remain centimetres;
// all external points are metres. The ring's own authored offset is retained.
inline bool tautCordPose(const Matrix& parent,Vec3 target,Matrix (&out)[6]) {
    Matrix parentRigid,idle[6],world[6];
    if(!finite(target)||!weaponSocketFrame(parent,parentRigid)||!authoredCordPose(0,0,idle)||
       !cordWorldFrames(parent,idle,world))return false;
    const Vec3 origin{world[0].m[3],world[0].m[7],world[0].m[11]};
    Vec3 down=subtract(target,origin);const float length=std::sqrt(dot(down,down));
    if(length<.025f||length>.75f||!unit(down))return false;
    Vec3 up{-down.x,-down.y,-down.z};
    Vec3 right{parentRigid.m[0],parentRigid.m[4],parentRigid.m[8]};
    float projection=dot(right,up);right={right.x-up.x*projection,right.y-up.y*projection,right.z-up.z*projection};
    if(!unit(right)) {
        right={parentRigid.m[2],parentRigid.m[6],parentRigid.m[10]};projection=dot(right,up);
        right={right.x-up.x*projection,right.y-up.y*projection,right.z-up.z*projection};
        if(!unit(right))return false;
    }
    const Vec3 back=cross(right,up);Matrix desired=identity();
    const float x[3]{right.x,right.y,right.z},y[3]{up.x,up.y,up.z},z[3]{back.x,back.y,back.z};
    for(unsigned r=0;r<3;++r){desired.m[r*4]=x[r];desired.m[r*4+1]=y[r];desired.m[r*4+2]=z[r];}
    desired.m[3]=origin.x;desired.m[7]=origin.y;desired.m[11]=origin.z;
    out[0]=multiply(inverseRigid(parentRigid),desired);
    for(unsigned k:{3u,7u,11u})out[0].m[k]*=100;
    // Subtract the ring's offset so its bone origin, rather than the preceding
    // bone, reaches target. The visible loop centre differs from this origin.
    const Vec3 inFrame=transform(inverseRigid(desired),target);
    const auto& ring=idle[5];
    const Vec3 step{(inFrame.x*100-ring.m[3])*.25f,(inFrame.y*100-ring.m[7])*.25f,(inFrame.z*100-ring.m[11])*.25f};
    for(unsigned i=1;i<5;++i){out[i]=identity();out[i].m[3]=step.x;out[i].m[7]=step.y;out[i].m[11]=step.z;}
    out[5]=ring;
    return true;
}
// Preserve an authored held ring orientation independently of the rope's
// direction. External frames are rigid metres; bone translations are cm.
inline bool tautCordPose(const Matrix& parent,const Matrix& ring,Matrix (&out)[6]) {
    if(!rigidMatrix(ring)||!tautCordPose(parent,Vec3{ring.m[3],ring.m[7],ring.m[11]},out))return false;
    Matrix world[6];
    if(!cordWorldFrames(parent,out,world))return false;
    out[5]=multiply(inverseRigid(world[4]),ring);
    for(unsigned k:{3u,7u,11u})out[5].m[k]*=100;
    return rigidMatrix(out[5]);
}
inline bool tautCordCenterPose(const Matrix& parent,Vec3 center,Matrix (&out)[6]) {
    Matrix world[6];
    if(!tautCordPose(parent,center,out)||!cordWorldFrames(parent,out,world))return false;
    Matrix ring=world[5];const Vec3 current=transform(ring,lanternRingCenter);
    ring.m[3]+=center.x-current.x;ring.m[7]+=center.y-current.y;ring.m[11]+=center.z-current.z;
    return tautCordPose(parent,ring,out);
}
}
