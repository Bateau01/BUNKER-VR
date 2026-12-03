// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <openxr/openxr.h>
#include <cmath>
namespace bvr {
// Value-only snapshot in compensated LOCAL metres, orientation xyzw.
// Unknown is never interpreted as blinking or looking away.
struct GazeSample {
    XrPosef eye{{0,0,0,1},{0,0,0}},head{{0,0,0,1},{0,0,0}};
    XrTime time=0;
    bool valid=false,timestampSupplied=false;
    XrTime evaluatedAt=0; // runtime clock used by producer for freshness
    static bool fresh(XrTime sample,XrTime now) {
        return sample>0&&now>0&&(sample>=now?sample-now:now-sample)<=100000000;
    }
    static bool poseValid(const XrPosef& p) {
        auto q=p.orientation;float n=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
        return std::isfinite(n)&&n>.98f&&n<1.02f&&
            std::isfinite(p.position.x)&&std::fabs(p.position.x)<1000&&
            std::isfinite(p.position.y)&&std::fabs(p.position.y)<1000&&
            std::isfinite(p.position.z)&&std::fabs(p.position.z)<1000;
    }
    static bool originsMatch(const XrPosef& eye,const XrPosef& head) {
        const float x=eye.position.x-head.position.x,y=eye.position.y-head.position.y,z=eye.position.z-head.position.z;
        return x*x+y*y+z*z<=.04f;
    }
};
}
