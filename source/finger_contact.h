// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include <algorithm>
namespace bvr {
// SOMA H511/H520: compare movement of each actual phalanx against the
// depenetration direction. Equal overlap depth alone is not clearance.
struct FingerLinkContact {
    Vec3 center{},normal{};
    float depth=0;
    bool hit=false,valid=false;
};
inline bool fingerContactAllows(const FingerLinkContact& before,const FingerLinkContact& after) {
    if(!before.valid||!after.valid||!finite(before.center)||!finite(after.center)||
       !std::isfinite(before.depth)||!std::isfinite(after.depth)||before.depth<0||after.depth<0)return false;
    if(!after.hit)return true;
    if(!before.hit)return false;
    // A native touching result without a usable direction remains obstructed.
    auto bn=before.normal,an=after.normal;
    if(!unit(bn)||!unit(an))return false;
    const float outward=dot(subtract(after.center,before.center),bn),agreement=dot(bn,an);
    if(after.depth+.00035f<before.depth)return true;
    if(agreement>.20f&&after.depth<=before.depth+.00035f&&outward>=-.00020f)return true;
    return agreement>.20f&&outward>.00020f&&after.depth<=before.depth+.0015f;
}
struct FingerSweepResult {float fraction=0;bool complete=false,blocked=false;};
// Query returns false on both obstruction and unfinished/invalid work. Only
// previously proved samples are published; budget exhaustion cannot open a
// hole. Native callers separately retain a retry flag and rotate finger order.
template<class Query>FingerSweepResult sweepFinger(float travel,Query&& allows) {
    if(!std::isfinite(travel)||travel<0)return {};
    const unsigned samples=std::min(12u,static_cast<unsigned>(std::min(travel/.0055f,11.f))+1u);
    float safe=0;
    for(unsigned i=1;i<=samples;++i) {
        const float candidate=float(i)/samples;
        const int result=allows(candidate); // -1 incomplete, 0 blocked, 1 safe
        if(result<0)return {safe,false,true};
        if(result==0) {
            float hi=candidate;
            for(unsigned refine=0;refine<3;++refine) {
                const float mid=(safe+hi)*.5f;
                const int refined=allows(mid);
                if(refined<0)return {safe,false,true};
                if(refined)safe=mid;else hi=mid;
            }
            return {safe,true,true};
        }
        safe=candidate;
    }
    return {1,true,false};
}
}
