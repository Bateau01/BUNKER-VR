// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include <algorithm>

namespace bvr {
struct PropContactBox {
    Matrix toBox;
    Vec3 half;
};

// Points, boxes and the returned translation share the rigid prop frame.
// Only points inside a finite box contribute. Gaps in a compound stay open.
inline Vec3 freeHandBoxClearance(const Vec3* points,unsigned pointCount,const PropContactBox* boxes,unsigned boxCount) {
    Vec3 offset{};
    for(unsigned pass=0;pass<6;++pass){
        float deepest=0.f;
        Vec3 direction{};
        for(unsigned b=0;b<boxCount;++b){
            const auto& box=boxes[b];
            for(unsigned i=0;i<pointCount;++i){
                const Vec3 p=transform(box.toBox,{points[i].x+offset.x,points[i].y+offset.y,points[i].z+offset.z});
                const float distances[]={box.half.x-std::abs(p.x),box.half.y-std::abs(p.y),box.half.z-std::abs(p.z)};
                const unsigned axis=distances[0]<distances[1]?(distances[0]<distances[2]?0:2):(distances[1]<distances[2]?1:2);
                if(distances[axis]<=deepest)continue;
                deepest=distances[axis];
                const float sign=std::copysign(1.f,axis==0?p.x:axis==1?p.y:p.z);
                const float* row=&box.toBox.m[axis*4];
                direction={row[0]*sign,row[1]*sign,row[2]*sign};
            }
        }
        if(deepest==0.f)return offset;
        const float move=deepest+.0005f;
        offset={offset.x+direction.x*move,offset.y+direction.y*move,offset.z+direction.z*move};
        if(dot(offset,offset)>.05f*.05f)return {};
    }
    return {}; // Conflicting contacts cannot authorize a large visual jump.
}
}
