// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <openxr/openxr.h>
#include <cmath>
#include <array>

namespace bvr {
// Value-only LOCAL-origin events. No space handles or runtime pointers survive
// session teardown. Composition follows SOMA S26Q, with Bunker's owned runtime.
class ReferenceSpaceChanges {
public:
    struct Change {XrTime time=0;bool valid=false;XrPosef pose{{0,0,0,1},{0,0,0}};};
    bool push(Change change) {
        if(disabled)return false;
        if(count==events.size()){disabled=true;count=0;return false;}
        unsigned i=count++;
        while(i&&events[i-1].time>change.time){events[i]=events[i-1];--i;}
        events[i]=change;return true;
    }
    bool take(XrTime now,Change& change) {
        if(disabled||!count||events[0].time>now)return false;
        change=events[0];--count;
        for(unsigned i=0;i<count;++i)events[i]=events[i+1];
        return true;
    }
    void disable(){disabled=true;count=0;}
    bool enabled()const{return !disabled;}
    static bool compose(const XrPosef& change,const XrPosef& old,XrPosef& next) {
        if(!validPose(change)||!validPose(old))return false;
        auto q=change.orientation;const auto b=old.orientation;
        const float n=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
        q={-q.x/n,-q.y/n,-q.z/n,q.w/n};
        next.orientation={q.w*b.x+q.x*b.w+q.y*b.z-q.z*b.y,
            q.w*b.y-q.x*b.z+q.y*b.w+q.z*b.x,
            q.w*b.z+q.x*b.y-q.y*b.x+q.z*b.w,
            q.w*b.w-q.x*b.x-q.y*b.y-q.z*b.z};
        auto& a=next.orientation;
        const float m=std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z+a.w*a.w);
        a={a.x/m,a.y/m,a.z/m,a.w/m};
        const XrVector3f v{old.position.x-change.position.x,old.position.y-change.position.y,old.position.z-change.position.z};
        const XrVector3f t{2*(q.y*v.z-q.z*v.y),2*(q.z*v.x-q.x*v.z),2*(q.x*v.y-q.y*v.x)};
        next.position={v.x+q.w*t.x+q.y*t.z-q.z*t.y,
            v.y+q.w*t.y+q.z*t.x-q.x*t.z,v.z+q.w*t.z+q.x*t.y-q.y*t.x};
        return validPose(next);
    }
private:
    static bool validPose(const XrPosef& p) {
        const auto q=p.orientation;const auto v=p.position;
        const float n=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
        return std::isfinite(n)&&n>.98f&&n<1.02f&&
            std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&
            std::fabs(v.x)<10000&&std::fabs(v.y)<10000&&std::fabs(v.z)<10000;
    }
    std::array<Change,8> events{};unsigned count=0;bool disabled=false;
};
}
