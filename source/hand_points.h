// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R17 (user 2026-11-11): "If any part of my finger or hand is in the grip
// radius/zone, if I press grip, it should grip that part." The points of one
// physical hand a grip zone tests: index 0 is the palm, 1..5 the fingertips of
// fingers 0..4 (readNativeHandPoint -1 and 0..4). Value-only: no permission.
#include "hand_frame.h"
#include <cmath>
namespace bvr {
// R17 curl catch (user 2026-11-12: "They should get the curl catch, like in
// SOMA VR"): after a grip press, a grip zone keeps accepting for this long while
// the grip stays held and the hand curls closed, exactly as the ordinary grab's
// closing-contact window (hand_grip_edge.h, SOMA HD: press + 200 ms, one catch).
inline constexpr uint64_t gripClosingCatchMs=200;
struct HandPoints {
    static constexpr unsigned count=6;
    static constexpr int palm=0,indexTip=2;   // finger 1 is the index finger
    Vec3 point[count]{};bool valid[count]{};
    bool any()const{for(bool v:valid)if(v)return true;return false;}
    static HandPoints single(int index,Vec3 p){
        HandPoints h;
        if(index>=0&&index<static_cast<int>(count)&&finite(p)){h.point[index]=p;h.valid[index]=true;}
        return h;
    }
    // A part already held keeps the point that took it (latched >= 0): the pull
    // follows that point, never jumps to another finger; -1 if it is missing.
    // Otherwise the valid point nearest the zone centre. distance is from centre.
    int select(Vec3 centre,int latched,float& distance)const{
        distance=-1.f;
        if(!finite(centre))return -1;
        if(latched>=0){
            if(latched>=static_cast<int>(count)||!valid[latched]||!finite(point[latched]))return -1;
            const Vec3 d=subtract(point[latched],centre);distance=std::sqrt(dot(d,d));return latched;
        }
        int best=-1;float square=0;
        for(unsigned i=0;i<count;++i){
            if(!valid[i]||!finite(point[i]))continue;
            const Vec3 d=subtract(point[i],centre);const float s=dot(d,d);
            if(best<0||s<square){best=static_cast<int>(i);square=s;}
        }
        if(best>=0)distance=std::sqrt(square);
        return best;
    }
};
}
