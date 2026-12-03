// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
namespace bvr {
// SOMA HQ: union horizontally, shared vertical field, aspect-cropped center.
// Bounds are projection tangents [left,bottom,right,top], not world positions.
inline bool mirrorBox(const float* l,const float* r,int w,int h,float (&box)[4]) {
    if(!l||!r||w<1||h<1||w>32768||h>32768)return false;
    for(unsigned k=0;k<4;++k)if(!std::isfinite(l[k])||!std::isfinite(r[k])||
        std::fabs(l[k])>=100||std::fabs(r[k])>=100)return false;
    if(l[2]<=l[0]||r[2]<=r[0]||l[3]<=l[1]||r[3]<=r[1])return false;
    const float left=std::min(l[0],r[0]),right=std::max(l[2],r[2]);
    const float bottom=std::max(l[1],r[1]),top=std::min(l[3],r[3]);
    if(top-bottom<.01f||std::min(l[2],r[2])-std::max(l[0],r[0])<.01f)return false;
    float width=right-left,height=top-bottom,aspect=float(w)/h;
    if(width/height>aspect)width=height*aspect;else height=width/aspect;
    const float cx=(left+right)*.5f,cy=(bottom+top)*.5f;
    box[0]=cx-width*.5f;box[1]=cy-height*.5f;box[2]=cx+width*.5f;box[3]=cy+height*.5f;
    return true;
}
}
