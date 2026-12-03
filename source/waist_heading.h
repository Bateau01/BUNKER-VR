// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <openxr/openxr.h>
#include <cmath>
namespace bvr {
// LOCAL horizontal heading. A tracker can be mounted on any face; retain the
// selected axis and mount correction until an explicit calibration reset.
class WaistHeading {
    bool calibrated=false;
    unsigned axis=0;
    float offset=0;
public:
    void reset(){*this=WaistHeading{};}
    static bool rotation(const XrQuaternionf& q) {
        const float n=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
        return std::isfinite(n)&&n>.98f&&n<1.02f;
    }
    bool sample(const XrQuaternionf& q,const XrQuaternionf* head,float& yaw) {
        yaw=0;if(!rotation(q))return false;
        const float x=q.x,y=q.y,z=q.z,w=q.w;
        const float hx[3]{1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y)};
        const float hz[3]{2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y)};
        if(!calibrated) {
            if(!head||!rotation(*head))return false;
            axis=0;for(unsigned a=1;a<3;++a)
                if(hx[a]*hx[a]+hz[a]*hz[a]>hx[axis]*hx[axis]+hz[axis]*hz[axis])axis=a;
        }
        if(hx[axis]*hx[axis]+hz[axis]*hz[axis]<.15f*.15f)return false;
        const float raw=std::atan2(hx[axis],hz[axis]);
        if(!calibrated) {
            const auto& h=*head;const float fx=2*(h.x*h.z+h.w*h.y),fz=1-2*(h.x*h.x+h.y*h.y);
            if(fx*fx+fz*fz<.25f*.25f)return false;
            offset=std::atan2(fx,fz)-raw;calibrated=true;
        }
        yaw=std::remainder(raw+offset,6.283185307179586f);return std::isfinite(yaw);
    }
};
}
