// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cstdint>
namespace bvr {
// Synthetic tracking producer only. Never substitutes a physics-body velocity
// for controller intent or claims a physical-controller observation.
class PrivateSourceAngular200 {
    uint64_t epoch_=0;int64_t prediction_=0;Quat previous_{};Vec3 rate_{};bool valid_=false;
    static bool same(Quat a,Quat b){
        return (a.x==b.x&&a.y==b.y&&a.z==b.z&&a.w==b.w)||
            (a.x==-b.x&&a.y==-b.y&&a.z==-b.z&&a.w==-b.w);
    }
public:
    void clear(){epoch_=0;prediction_=0;previous_={};rate_={};valid_=false;}
    bool sample(uint64_t epoch,int64_t prediction,Quat q,Vec3& rate){
        rate={};
        const double n=double(q.x)*q.x+double(q.y)*q.y+double(q.z)*q.z+double(q.w)*q.w;
        if(!epoch||prediction<=0||!std::isfinite(n)||n<1.e-12){clear();return false;}
        const float scale=float(1./std::sqrt(n));q.x*=scale;q.y*=scale;q.z*=scale;q.w*=scale;
        if(epoch_==epoch&&prediction_==prediction){
            if(!same(q,previous_)){clear();return false;}
            rate=rate_;return valid_; // Same publication, no new time/edge.
        }
        const auto old=previous_;const auto before=prediction_;const bool continuous=epoch_==epoch&&before>0&&prediction>before&&prediction-before<=100000000;
        epoch_=epoch;prediction_=prediction;previous_=q;valid_=false;rate_={};
        if(!continuous)return false;
        // current * conjugate(previous), shortest signed world-space turn.
        double x=-double(q.w)*old.x+double(q.x)*old.w-double(q.y)*old.z+double(q.z)*old.y;
        double y=-double(q.w)*old.y+double(q.x)*old.z+double(q.y)*old.w-double(q.z)*old.x;
        double z=-double(q.w)*old.z-double(q.x)*old.y+double(q.y)*old.x+double(q.z)*old.w;
        double w=double(q.w)*old.w+double(q.x)*old.x+double(q.y)*old.y+double(q.z)*old.z;
        if(w<0){x=-x;y=-y;z=-z;w=-w;}
        const double sine=std::sqrt(x*x+y*y+z*z);
        if(sine>1.e-12){
            const double factor=2.*std::atan2(sine,w)/(sine*(double(prediction-before)*1.e-9));
            rate_={float(x*factor),float(y*factor),float(z*factor)};
        }
        valid_=finite(rate_);if(!valid_)rate_={};rate=rate_;return valid_;
    }
};
}
