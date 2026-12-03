// SPDX-License-Identifier: GPL-3.0-or-later
// Joint-space flexion from SOMA S26DI, independent of the destination hand rig.
#pragma once
#include <openxr/openxr.h>
#include <algorithm>
#include <cmath>

namespace bvr::handTracking {
inline XrVector3f sub(XrVector3f a,XrVector3f b) {return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline XrVector3f scale(XrVector3f a,float s) {return {a.x*s,a.y*s,a.z*s};}
inline float dot(XrVector3f a,XrVector3f b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline XrVector3f cross(XrVector3f a,XrVector3f b) {return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline bool unit(XrVector3f& v) {
    float n=dot(v,v);if(!std::isfinite(n)||n<1e-12f)return false;
    v=scale(v,1/std::sqrt(n));return true;
}
inline bool positionValid(XrVector3f p) {
    return p.x>-1000&&p.x<1000&&p.y>-1000&&p.y<1000&&p.z>-1000&&p.z<1000;
}
inline bool orientationValid(XrQuaternionf q) {
    float n=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    return std::isfinite(n)&&n>=.9f&&n<=1.1f;
}
inline bool position(const XrHandJointLocationEXT& joint,XrVector3f& out) {
    if(!(joint.locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT)||!positionValid(joint.pose.position))return false;
    out=joint.pose.position;return true;
}
// Position-only geometry remains usable when an orientation is unavailable.
// Physics consumers separately require valid orientations and joint radii.
inline bool positionsValid(const XrHandJointLocationsEXT& locations) {
    if(!locations.isActive||locations.jointCount!=XR_HAND_JOINT_COUNT_EXT||!locations.jointLocations)return false;
    XrVector3f unused{};
    for(unsigned i=0;i<XR_HAND_JOINT_COUNT_EXT;++i)if(!position(locations.jointLocations[i],unused))return false;
    return true;
}
inline bool posesValid(const XrHandJointLocationsEXT& locations) {
    if(!positionsValid(locations))return false;
    for(unsigned i=0;i<XR_HAND_JOINT_COUNT_EXT;++i) {
        const auto& joint=locations.jointLocations[i];
        if(!(joint.locationFlags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)||!orientationValid(joint.pose.orientation)||
           !(joint.radius>0&&joint.radius<.1f))return false;
    }
    return true;
}
inline bool bend(const XrHandJointLocationEXT* joints,unsigned a,unsigned b,unsigned c,float& angle) {
    XrVector3f pa{},pb{},pc{};
    if(!position(joints[a],pa)||!position(joints[b],pb)||!position(joints[c],pc))return false;
    auto u=sub(pb,pa),v=sub(pc,pb);float nu=dot(u,u),nv=dot(v,v);
    if(!(nu>1e-6f&&nu<.04f&&nv>1e-6f&&nv<.04f))return false;
    float cosine=std::clamp(dot(u,v)/std::sqrt(nu*nv),-1.f,1.f);
    angle=std::atan2(std::sqrt(std::max(0.f,1-cosine*cosine)),cosine);
    return std::isfinite(angle);
}
inline bool fingerCurl(const XrHandJointLocationEXT* joints,unsigned hand,unsigned finger,float& curl) {
    if(!joints||hand>1||finger>4)return false;
    if(finger==0) {
        float a=0,b=0;if(!bend(joints,2,3,4,a)||!bend(joints,3,4,5,b))return false;
        // SOMA's .55 thumb endpoint belongs to Simon's authored animation.
        // Publish normalized flexion here; Henri's pose clips supply the endpoint.
        curl=std::clamp((a+b-.566961826f)/(2.065302268f-.566961826f),0.f,1.f);return true;
    }
    constexpr float open[]{.12683541f,.11057418f,.23616299f,.20579153f};
    constexpr float closed[]{4.82845678f,4.96191741f,4.85911875f,4.38118567f};
    XrVector3f wrist{},index{},middle{},little{};
    if(!position(joints[1],wrist)||!position(joints[7],index)||!position(joints[12],middle)||!position(joints[22],little))return false;
    auto normal=cross(sub(middle,wrist),sub(index,little));if(!unit(normal))return false;
    XrVector3f p[5]{};unsigned start=6+(finger-1)*5;
    for(unsigned d=0;d<5;++d)if(!position(joints[start+d],p[d]))return false;
    auto forward=sub(p[1],p[0]);if(!unit(forward))return false;
    auto axis=cross(forward,normal);if(!unit(axis))return false;
    float sum=0;
    for(unsigned d=1;d<4;++d) {
        auto u=sub(p[d],p[d-1]),v=sub(p[d+1],p[d]);float nu=dot(u,u),nv=dot(v,v);
        if(!(nu>1e-6f&&nu<.04f&&nv>1e-6f&&nv<.04f))return false;
        // One anatomical plane for the whole chain prevents the >90-degree
        // sign inversion. Remove sideways motion without converting it to curl.
        u=sub(u,scale(axis,dot(u,axis)));v=sub(v,scale(axis,dot(v,axis)));
        if(dot(u,u)<nu*.01f||dot(v,v)<nv*.01f||!unit(u)||!unit(v))return false;
        float angle=std::atan2(dot(cross(u,v),axis),dot(u,v));
        if(!std::isfinite(angle))return false;sum+=hand?-angle:angle;
    }
    curl=std::clamp((sum-open[finger-1])/(closed[finger-1]-open[finger-1]),0.f,1.f);return true;
}
inline bool curls(const XrHandJointLocationsEXT& locations,unsigned hand,float (&output)[5]) {
    if(!positionsValid(locations))return false;
    float next[5]{};
    for(unsigned f=0;f<5;++f)if(!fingerCurl(locations.jointLocations,hand,f,next[f]))return false;
    std::copy(next,next+5,output);return true;
}
}
