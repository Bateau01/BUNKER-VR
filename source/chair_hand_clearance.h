// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "prop_hand_clearance.h"
#include <limits>

namespace bvr {
// In translation space, each solid chair part forbids an interval on each of
// its three axes. The origin represents the current, uncorrected hand pose.
struct ChairHandObstacle {
    Vec3 axis[3];
    float lo[3], hi[3];
    bool containsOrigin() const {
        for(unsigned k=0;k<3;++k)if(lo[k]>=0.f || hi[k]<=0.f)return false;
        return true;
    }
};

inline ChairHandObstacle chairHandObstacle(const PropContactBox& box,const Vec3* skin,unsigned count) {
    ChairHandObstacle result{};
    const float half[]={box.half.x,box.half.y,box.half.z};
    for(unsigned k=0;k<3;++k){
        const float* r=box.toBox.m+4*k;
        result.axis[k]={r[0],r[1],r[2]};
        float lo=std::numeric_limits<float>::max(),hi=-lo;
        for(unsigned j=0;j<count;++j){
            const float projected=dot(result.axis[k],skin[j]);
            lo=std::min(lo,projected);hi=std::max(hi,projected);
        }
        result.lo[k]=-half[k]-.0005f-r[3]-hi;
        result.hi[k]= half[k]+.0005f-r[3]-lo;
    }
    return result;
}

// Merge the intersections of this ray with all the forbidden boxes. The end
// of the interval containing zero is the first position clear of the compound.
inline float chairHandExit(const ChairHandObstacle* obstacles,unsigned count,Vec3 direction){
    struct Interval {float begin,end;};
    Interval intervals[32];unsigned used=0;
    for(unsigned i=0;i<count;++i){
        const auto& box=obstacles[i];
        float begin=-std::numeric_limits<float>::max(),end=-begin;
        for(unsigned k=0;k<3 && begin<end;++k){
            const float v=dot(direction,box.axis[k]);
            if(std::abs(v)<1e-6f){
                if(box.lo[k]>=0.f || box.hi[k]<=0.f){end=begin;break;}
            }else{
                const float a=box.lo[k]/v,b=box.hi[k]/v;
                begin=std::max(begin,std::min(a,b));end=std::min(end,std::max(a,b));
            }
        }
        if(begin<end && end>0.f)intervals[used++]={begin,end};
    }
    std::sort(intervals,intervals+used,[](auto a,auto b){return a.begin<b.begin;});
    float travel=0.f;
    for(unsigned i=0;i<used && intervals[i].begin<=travel;++i)travel=std::max(travel,intervals[i].end);
    return travel;
}

inline Vec3 clearChairHand(const Vec3* skin,unsigned vertices,const PropContactBox* boxes,unsigned count,
                           float reachSquared,Vec3 previous){
    if(!vertices || !count || count>32)return {};
    ChairHandObstacle obstacles[32];bool intersects=false;
    for(unsigned i=0;i<count;++i){
        obstacles[i]=chairHandObstacle(boxes[i],skin,vertices);
        intersects|=obstacles[i].containsOrigin();
    }
    if(!intersects)return {};
    Vec3 best{};float cost=std::numeric_limits<float>::max();
    auto tryDirection=[&](Vec3 d){
        const float t=chairHandExit(obstacles,count,d);
        if(t<=0.f || t*t>reachSquared)return;
        const Vec3 offset{d.x*t,d.y*t,d.z*t};
        const auto change=subtract(offset,previous);
        const float distance=dot(change,change);
        if(distance<cost){cost=distance;best=offset;}
    };
    Vec3 lastDirection=previous;
    if(unit(lastDirection))tryDirection(lastDirection);
    for(unsigned i=0;i<count;++i){
        if(!obstacles[i].containsOrigin())continue;
        for(const auto axis:obstacles[i].axis){tryDirection(axis);tryDirection({-axis.x,-axis.y,-axis.z});}
    }
    return best;
}
}
