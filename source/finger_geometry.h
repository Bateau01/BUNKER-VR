// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include "hand_collision.h"
#include "hand_pose.h"
#include "camera_lease.h"
#include "solid_bounds.h"
namespace bvr {
struct FingerEnvelope {Vec3 center{};float radius=0;};
// Complete capsule including round ends. The short-link factory uses a
// cylinder between two spheres with these same extremities.
inline SolidBounds fittedFingerBounds(const Matrix& pose,float radius,float height) {
    if(!rigidMatrix(pose)||!(radius>0)||!(height>0))return {};
    const float half=std::max(0.f,height*.5f-radius);
    const Vec3 center{pose.m[3],pose.m[7],pose.m[11]};
    const Vec3 extent{std::fabs(pose.m[0])*half+radius,std::fabs(pose.m[4])*half+radius,
                      std::fabs(pose.m[8])*half+radius};
    return {subtract(center,extent),{center.x+extent.x,center.y+extent.y,center.z+extent.z},true};
}
// Enclose the two full-squeeze presentations of a digit. This smaller region
// can certify an already closed finger only. It never authorizes a curl.
inline bool closedFingerEnvelopes(unsigned fit,FingerEnvelope (&out)[5],
                                  FingerEnvelope (*links)[19]=nullptr) {
    if(fit>=4)return false;
    float curls[5]{1,1,1,1,1};
    HandCollisionPose poses[2];
    for(unsigned model=0;model<2;++model){
        Matrix local[19];
        if(!freeHandPose(fit%2,curls,local,model?31:0)||!handCollisionPose(fit,local,poses[model]))return false;
    }
    for(unsigned digit=0;digit<5;++digit){
        Vec3 low{1e10f,1e10f,1e10f},high{-1e10f,-1e10f,-1e10f};
        for(unsigned model=0;model<2;++model)for(unsigned joint=0;joint<19;++joint){
            if(handJointDefinitions[fit%2][joint].finger!=digit)continue;
            const auto& pose=poses[model];
            const auto& link=metricHandFits[fit].fingers[joint];
            const float half=std::max(0.f,link.height*.5f-link.radius);
            if(links)links[model][joint]={transform(pose.fingers[joint],{}),half+link.radius+.0001f};
            for(float end:{-half,half}){
                const Vec3 p=transform(pose.fingers[joint],{end,0,0});
                low={std::min(low.x,p.x-link.radius),std::min(low.y,p.y-link.radius),std::min(low.z,p.z-link.radius)};
                high={std::max(high.x,p.x+link.radius),std::max(high.y,p.y+link.radius),std::max(high.z,p.z+link.radius)};
            }
        }
        const Vec3 span=subtract(high,low);
        out[digit]={{(low.x+high.x)*.5f,(low.y+high.y)*.5f,(low.z+high.z)*.5f},
                    .5f*std::sqrt(dot(span,span))+.0025f};
    }
    return true;
}
inline FingerEnvelope wholeFingerEnvelope(const FingerEnvelope (&digits)[5]) {
    FingerEnvelope result;
    for(const auto& digit:digits){
        result.center.x+=digit.center.x*.2f;
        result.center.y+=digit.center.y*.2f;
        result.center.z+=digit.center.z*.2f;
    }
    for(const auto& digit:digits){
        const auto offset=subtract(digit.center,result.center);
        result.radius=std::max(result.radius,std::sqrt(dot(offset,offset))+digit.radius);
    }
    result.radius+=.001f;
    return result;
}
inline bool outsideFingerEnvelope(Vec3 center,float radius,Vec3 low,Vec3 high) {
    // Distance from the sphere centre to the nearest point of the world AABB.
    // This rejects the empty corners returned by the cubical broadphase search.
    const Vec3 delta{std::max({low.x-center.x,center.x-high.x,0.f}),
                     std::max({low.y-center.y,center.y-high.y,0.f}),
                     std::max({low.z-center.z,center.z-high.z,0.f})};
    const float padded=radius+.002f;
    return dot(delta,delta)>padded*padded;
}
// Analytic bound for every curl on Henri's authored curve, not just sampled
// open/half/closed poses. Bone rotations preserve the length of each edge.
inline bool fingerEnvelopes(unsigned fitIndex,FingerEnvelope (&out)[5]) {
    if(fitIndex>=4)return false;
    const auto& fit=metricHandFits[fitIndex];
    const float metresPerRigUnit=.01f*metricHandFits.scale[fitIndex%2];
    float distance[19]{};FingerEnvelope next[5]{};
    for(unsigned i=0;i<19;++i) {
        const auto& joint=handJointDefinitions[fit.side][i];
        const auto& link=fit.fingers[i];
        if(joint.finger>=5||link.parent>=int(i)||link.parent< -1)return false;
        auto& envelope=next[joint.finger];
        Vec3 translation{joint.bind.m[3],joint.bind.m[7],joint.bind.m[11]};
        if(link.parent<0)envelope.center=transform(fit.wrist,translation);
        else distance[i]=distance[link.parent]+metresPerRigUnit*std::sqrt(dot(translation,translation));
        float endpoint=0;
        if(link.next<0)endpoint=metresPerRigUnit*std::sqrt(dot(link.tip,link.tip));
        else {
            const auto& child=handJointDefinitions[fit.side][link.next].bind;
            endpoint=metresPerRigUnit*std::sqrt(child.m[3]*child.m[3]+child.m[7]*child.m[7]+child.m[11]*child.m[11]);
        }
        // Centre is half-way along this edge plus its fitted local offset.
        // Bound the complete capsule conservatively, regardless of its axis.
        const float radius=distance[i]+endpoint*.5f+std::sqrt(dot(link.offset,link.offset))+
                           link.height*.5f+link.radius+.002f;
        envelope.radius=std::max(envelope.radius,radius);
    }
    for(unsigned f=0;f<5;++f)if(!finite(next[f].center)||!std::isfinite(next[f].radius)||next[f].radius<=0||next[f].radius>.4f)return false;
    for(unsigned f=0;f<5;++f)out[f]=next[f];return true;
}
inline bool fingerMatrices(unsigned fit,unsigned finger,float curl,const Matrix& root,Matrix (&out)[19]) {
    if(fit>=4||finger>=5||!rigidMatrix(root))return false;
    float curls[5]{};curls[finger]=curl;Matrix local[19];HandCollisionPose pose;
    if(!freeHandPose(fit%2,curls,local)||!handCollisionPose(fit,local,pose))return false;
    for(unsigned i=0;i<19;++i)if(handJointDefinitions[fit%2][i].finger==finger)out[i]=multiply(root,pose.fingers[i]);
    return true;
}
}
