// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_collision_query.h"
#include <cstring>
namespace bvr {
// Verified solely for the fingerprinted Bunker Newton DLL; see impact195.
// This reducer sorts point.x and computes xyz distances. Other record fields
// are copied, never used to choose contacts. Do not generalize its ABI.
struct alignas(16) CylinderNativeContact195 {
    float point[4]{},normal[4]{};
    unsigned char metadata[40]{};
    float depth=0;uint32_t padding=0;
};
static_assert(sizeof(CylinderNativeContact195)==80&&offsetof(CylinderNativeContact195,depth)==72);
using CylinderNativeReduce195=int (*)(const void*,int,CylinderNativeContact195*,int,float,int);
struct CylinderRawContacts195 {
    float points[384]{},normals[384]{},depths[128]{};
    uint64_t fence=0x32d146cfee9a517bull;
    int count=-1;
};
inline bool validCylinderRaw195(const CylinderRawContacts195& raw){
    if(raw.fence!=0x32d146cfee9a517bull||raw.count<0||raw.count>=128)return false;
    for(int i=0;i<raw.count;++i){
        for(unsigned j=0;j<3;++j)if(!std::isfinite(raw.points[i*3+j])||!std::isfinite(raw.normals[i*3+j]))return false;
        if(!std::isfinite(raw.depths[i])||raw.depths[i]<0||raw.depths[i]>.25f)return false;
    }
    return true;
}
inline bool reduceCylinderContacts195(CylinderNativeReduce195 reduce,const void* world,
    const CylinderRawContacts195& raw,CylinderNativeContact195 (&small)[128],int& count){
    count=-1;if(!reduce||!world||!validCylinderRaw195(raw))return false;
    for(int i=0;i<raw.count;++i){
        small[i]={};for(unsigned j=0;j<3;++j){small[i].point[j]=raw.points[i*3+j];small[i].normal[j]=raw.normals[i*3+j];}
        small[i].depth=raw.depths[i];
    }
    count=raw.count>8?reduce(world,raw.count,small,8,.01f,0):raw.count;
    return count>=0&&count<=8&&count==std::min(raw.count,8);
}
inline NativePenetration cylinderPrimary195(const CylinderNativeContact195* small,int count){
    if(!small||count<0||count>8)return {};
    float depth=0;
    for(int i=0;i<count;++i){
        const auto& c=small[i];
        // HPL compacts exactly zero depth, while retaining Newton's hit.
        if(c.depth==0)continue;
        for(unsigned j=0;j<3;++j)if(!std::isfinite(c.point[j])||!std::isfinite(c.normal[j]))return {};
        if(!std::isfinite(c.depth)||c.depth<=0||c.depth>.25f)return {};
        depth=std::max(depth,c.depth);
    }
    return {true,count>0,depth};
}
}
