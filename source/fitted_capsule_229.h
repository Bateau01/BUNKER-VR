// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include <algorithm>
namespace bvr {
// Metres, X-axis, total height including round caps. Newton236's capsule
// minimum half shaft is10mm. These convex pieces represent the intended
// fitted capsule without changing the engine or stretching its short links.
struct FittedCapsulePart229 {unsigned type=0;float radius=0,height=0;Matrix frame{};};
struct FittedCapsule229 {
    FittedCapsulePart229 parts[3]{};unsigned count=0;float half=0;
    bool initialize(float radius,float height,const Matrix& frame){
        *this={};
        if(!std::isfinite(radius)||radius<=0||radius>.1f||!std::isfinite(height)||height<=0||height>.4f||!rigidMatrix(frame))return false;
        half=std::max(height*.5f-radius,0.f);
        if(half==0){parts[0]={2,radius,0,frame};count=1;}
        else if(half>=.01f){parts[0]={4,radius,height,frame};count=1;}
        else {
            parts[0]={3,radius,2*half,frame};
            for(unsigned i=0;i<2;++i){
                auto offset=frame;const float along=i?half:-half;
                for(unsigned axis=0;axis<3;++axis)offset.m[axis*4+3]+=frame.m[axis*4]*along;
                parts[i+1]={2,radius,0,offset};
            }
            count=3;
        }
        return true;
    }
};
constexpr unsigned fittedHandPartCapacity229=5+19*3;
}
