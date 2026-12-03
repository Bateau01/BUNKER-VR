// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_world_query.h"
#include "hand_servo.h"
#include <algorithm>
namespace bvr {
// H504 interpolation, transposed from Newton columns to HPL row-major storage.
// Degenerate intermediate axes fail closed instead of accepting a non-rigid pose.
inline bool heldRigidLerp(const Matrix& a,const Matrix& b,float t,Matrix& out) {
    if(!rigidMatrix(a)||!rigidMatrix(b)||!std::isfinite(t)||t<0||t>1)return false;
    if(t==0){out=a;return true;}if(t==1){out=b;return true;}
    Vec3 axes[3];
    for(unsigned i=0;i<3;++i)axes[i]={a.m[i]+(b.m[i]-a.m[i])*t,
        a.m[4+i]+(b.m[4+i]-a.m[4+i])*t,a.m[8+i]+(b.m[8+i]-a.m[8+i])*t};
    auto x=axes[0],y=axes[1];if(!unit(x))return false;
    const float d=dot(x,y);y={y.x-x.x*d,y.y-x.y*d,y.z-x.z*d};
    if(!unit(y))return false;
    auto z=cross(x,y);if(!unit(z))return false;
    if(dot(z,axes[2])<0)z={-z.x,-z.y,-z.z};
    y=cross(z,x);if(!unit(y))return false;
    Matrix pose=identity();const Vec3 normalized[3]{x,y,z};
    for(unsigned i=0;i<3;++i){pose.m[i]=normalized[i].x;pose.m[4+i]=normalized[i].y;pose.m[8+i]=normalized[i].z;}
    for(unsigned i:{3u,7u,11u})pose.m[i]=a.m[i]+(b.m[i]-a.m[i])*t;
    if(!rigidMatrix(pose))return false;out=pose;return true;
}
struct HeldSweepResult {bool clear=false,invalid=false,freeHandOnly=false;unsigned queries=0,departures=0;Matrix lastClear=identity();};
// SOMA H569/S26EE free-space branch. This is a bounded predictive sample,
// not a continuous collision guarantee; Newton retains physical authority.
// departures=false (R22): the query's hits are always mixed aggregates (gun
// assemblies), which heldDepartureCompatible rejects, so the base query that
// would only feed that test is skipped. The clear/invalid outcome is unchanged.
// R37 U2 L5 (1421: the shotgun near the right shoulder was held back up to 0.9 m, "Held seat
// blocked targetMm=324-547" with BOTH ends clear): a path longer than 0.25 m was refused as a
// tracking discontinuity, so a hold that had once fallen 25 cm behind (servo-coupled by a brief
// contact) could never re-seat while the hand kept moving. `reach` (default 0.25 m) is the
// longest path accepted; a longer one is sampled at <= 6 cm spacing (at most 16 samples).
template<class Query> HeldSweepResult sweepHeldTarget(const Matrix& from,const Matrix& to,bool handWorldContact,Query&& query,bool departures=true,float reach=.25f) {
    HeldSweepResult result;result.lastClear=from;
    if(!rigidMatrix(from)||!rigidMatrix(to)){result.invalid=true;return result;}
    if(handWorldContact)return result;
    const Vec3 delta{to.m[3]-from.m[3],to.m[7]-from.m[7],to.m[11]-from.m[11]};
    const float dp=std::sqrt(dot(delta,delta));
    // Actual angle also detects 180-degree jumps, where a cross-product error
    // vanishes. Tracking discontinuities must not become one endpoint sample.
    float trace=0;for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)trace+=from.m[i*4+j]*to.m[i*4+j];
    const float dr=std::acos(std::clamp((trace-1)*.5f,-1.f,1.f));
    if(!std::isfinite(dp)||dp>std::max(.25f,reach)||dr>1.f){result.invalid=true;return result;}
    unsigned samples=1;
    if(dp>.25f)samples=std::min(16u,std::max(unsigned(dp/.060f)+1,unsigned(dr/.20f)+1));
    else if(dp>=.040f||dr>=.15f)samples=std::min(4u,std::max(unsigned(dp/.050f)+1,unsigned(dr/.20f)+1));
    bool baseKnown=false;HeldWorldContact base;
    for(unsigned i=1;i<=samples;++i) {
        Matrix pose;if(!heldRigidLerp(from,to,float(i)/samples,pose)){result.invalid=true;return result;}
        auto contact=query(pose);++result.queries;
        if(contact.state==ShapeQuery::Invalid){result.invalid=true;return result;}
        if(contact.state==ShapeQuery::Clear){result.lastClear=pose;continue;}
        if(!departures){result.freeHandOnly=contact.freeHandOnly;return result;}
        if(!baseKnown){base=query(from);++result.queries;baseKnown=true;}
        if(base.state==ShapeQuery::Invalid){result.invalid=true;return result;}
        // The native aggregate includes ignored bodies. Mixed attribution
        // cannot prove that penetration of the solid obstacle is decreasing.
        if(heldDepartureCompatible(base,contact)) {
            ++result.departures;result.lastClear=pose;continue;
        }
        result.freeHandOnly=contact.freeHandOnly&&(base.state!=ShapeQuery::Hit||base.freeHandOnly);
        return result;
    }
    result.clear=true;return result;
}
}
