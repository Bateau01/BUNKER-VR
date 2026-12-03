// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cstddef>
#include <cstdint>

namespace bvr {
// Bunker 0x55d2c0/0x55d050: native keys compress XY to signed 16 bits,
// Z to signed 15 bits, and preserve the sign of W in bit 15.
struct NativeAnimationKey {
    Vec3 translation{};
    float time=0;
    int16_t x=0,y=0;
    uint16_t zAndSign=0,reserved=0;
};
static_assert(sizeof(NativeAnimationKey)==24);
struct AnimationSample {Vec3 translation{};Quat rotation{};};
inline bool normalizeAnimationQuat(Quat& q) {
    float n=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    if(!std::isfinite(n)||n<1e-12f)return false;
    float inverse=1.f/std::sqrt(n);
    q.x*=inverse;q.y*=inverse;q.z*=inverse;q.w*=inverse;return true;
}
inline bool packAnimationKey(float time,Vec3 translation,Quat q,NativeAnimationKey& out) {
    if(!std::isfinite(time)||!finite(translation)||!normalizeAnimationQuat(q))return false;
    NativeAnimationKey key;
    key.time=time;key.translation=translation;
    key.x=static_cast<int16_t>(q.x*32767.f);key.y=static_cast<int16_t>(q.y*32767.f);
    key.zAndSign=static_cast<uint16_t>((static_cast<int>(q.z*16383.f)&0x7fff)|(q.w<0?0x8000:0));
    out=key;return true;
}
inline bool unpackAnimationKey(const NativeAnimationKey& key,AnimationSample& out) {
    if(!finite(key.translation)||!std::isfinite(key.time))return false;
    int z=key.zAndSign&0x7fff;if(z&0x4000)z-=0x8000;
    Quat q{key.x/32768.f,key.y/32768.f,z/16384.f,0};
    float w2=1.f-(q.x*q.x+q.y*q.y+q.z*q.z);
    // Reject corrupt packed data instead of publishing NaNs to a bone.
    if(w2<0||!std::isfinite(w2))return false;
    q.w=std::sqrt(w2)*((key.zAndSign&0x8000)?-1.f:1.f);
    out={key.translation,q};return true;
}
// 0x4e3ac0: native binary search, epsilon-biased interpolation, 30 Hz
// last-to-first continuation. The caller owns time wrapping. Do not clamp
// negative keys, force shortest-arc interpolation, or replace this with slerp.
inline bool sampleNativeAnimation(const NativeAnimationKey* keys,size_t count,float time,bool loop,AnimationSample& out) {
    if(!std::isfinite(time)||count>65536||(!keys&&count))return false;
    if(!count){out={};return true;}
    int left=0,right=static_cast<int>(count)-1,first=-1,second=-1;
    float blend=0;
    while(left<=right) {
        int mid=(left+right)/2,previous=mid>0?mid-1:0;
        if(keys[previous].time<=time) {
            if(time<=keys[mid].time) {
                if(mid>0) {
                    first=mid-1;second=mid;
                    blend=(time-keys[first].time)/(keys[mid].time-keys[first].time+.0001f);
                }
                break;
            }
            left=mid+1;
        } else right=mid-1;
    }
    if(first<0) {
        first=0;
        if(keys[count-1].time<=time) {
            first=static_cast<int>(count)-1;
            if(loop){second=0;blend=(time-keys[first].time)*30.f;}
        }
    }
    AnimationSample a{},b{};
    if(!unpackAnimationKey(keys[first],a))return false;
    if(second>=0&&blend!=0) {
        if(!std::isfinite(blend)||!unpackAnimationKey(keys[second],b))return false;
        float remaining=1.f-blend;
        a.translation={blend*b.translation.x+remaining*a.translation.x,
                       blend*b.translation.y+remaining*a.translation.y,
                       blend*b.translation.z+remaining*a.translation.z};
        a.rotation={blend*b.rotation.x+remaining*a.rotation.x,
                    blend*b.rotation.y+remaining*a.rotation.y,
                    blend*b.rotation.z+remaining*a.rotation.z,
                    blend*b.rotation.w+remaining*a.rotation.w};
        if(!finite(a.translation)||!normalizeAnimationQuat(a.rotation))return false;
    }
    out=a;return true;
}
// 0x3180c0: postmultiply bind rotation, then add translation in parent space.
// Multiplying bind * a full translation matrix would rotate the offset twice.
inline bool applyNativeAnimation(const Matrix& bind,const AnimationSample& pose,Matrix& out) {
    for(float value:bind.m)if(!std::isfinite(value))return false;
    if(!finite(pose.translation))return false;
    Matrix rotation{};
    if(!poseMatrix(pose.rotation,{},rotation))return false;
    Matrix result=multiply(bind,rotation);
    result.m[3]=bind.m[3]+pose.translation.x;
    result.m[7]=bind.m[7]+pose.translation.y;
    result.m[11]=bind.m[11]+pose.translation.z;
    for(float value:result.m)if(!std::isfinite(value))return false;
    out=result;return true;
}
}
