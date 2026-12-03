// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <algorithm>

namespace bvr {
// Native CheckCharacterFits owns collision eligibility and push conventions.
// Fit must initialize push and return its actual native fit result, including
// zero-depth floor contact. No axis-priority slide or collision flag changes.
template<class Fit> bool fitRoomscale(Vec3 start,Vec3 request,Fit fit,Vec3& accepted) {
    accepted={};
    const float length=std::hypot(request.x,request.z);
    if(!finite(start)||!finite(request)||std::fabs(request.y)>.000001f||
       !std::isfinite(length)||length>.10001f)return false;
    Vec3 push{};
    if(!fit(start,push)||!finite(push))return false;
    if(length<=.000001f)return true;
    const int count=static_cast<int>(length/.01f)+1;
    if(count<1||count>11)return false;
    const Vec3 step{request.x/count,0,request.z/count};Vec3 at=start;
    auto distance=[](Vec3 a,Vec3 b){return std::hypot(a.x-b.x,a.z-b.z);};
    for(int i=0;i<count;++i){
        const Vec3 previous=at;Vec3 next{at.x+step.x,at.y,at.z+step.z};
        push={};bool fits=fit(next,push);if(!finite(push))return false;
        if(fits)at=next;
        else {
            Vec3 slide=step;
            for(int plane=0;plane<2;++plane){
                const float norm=push.x*push.x+push.z*push.z;
                if(!(norm>1e-10f&&norm<100.f))break;
                const float dot=slide.x*push.x+slide.z*push.z;
                if(dot>=0)break;
                slide.x-=push.x*dot/norm;slide.z-=push.z*dot/norm;
                const float travel=std::hypot(slide.x,slide.z);
                if(!(travel>.000001f&&travel<=length/count+.000001f))break;
                next={at.x+slide.x,at.y,at.z+slide.z};push={};
                fits=fit(next,push);if(!finite(push))return false;
                if(fits){at=next;break;}
            }
        }
        if(distance(previous,at)<.000001f)break;
    }
    accepted={at.x-start.x,0,at.z-start.z};
    if(!finite(accepted)||std::hypot(accepted.x,accepted.z)>length+.00001f||
       accepted.x*request.x+accepted.z*request.z<-.000001f){accepted={};return false;}
    return true;
}
}
