// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "convex_distance.h"
namespace bvr::convex {
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
// Proper right-handed rigid pose, columns as returned by Newton GetMatrix.
// HPL's row-major Matrix must be explicitly transposed by its caller.
struct Pose {
    std::array<Vec,3> axes{{{1,0,0},{0,1,0},{0,0,1}}};Vec origin{};
    Vec direction(Vec p)const{return axes[0]*p.x+axes[1]*p.y+axes[2]*p.z;}
    Vec point(Vec p)const{return origin+direction(p);}
    Vec localDirection(Vec p)const{return {dot(p,axes[0]),dot(p,axes[1]),dot(p,axes[2])};}
    bool valid()const{
        if(!finite(origin))return false;
        for(unsigned i=0;i<3;++i){if(!finite(axes[i]))return false;for(unsigned j=0;j<3;++j)if(std::fabs(dot(axes[i],axes[j])-(i==j?1.:0.))>1e-4)return false;}
        return dot(cross(axes[0],axes[1]),axes[2])>.9999;
    }
};
inline bool poseFromNewton(const float* matrix,Pose& out){
    if(!matrix)return false;for(unsigned i=0;i<16;++i)if(!std::isfinite(matrix[i]))return false;
    if(std::fabs(matrix[3])+std::fabs(matrix[7])+std::fabs(matrix[11])+std::fabs(matrix[15]-1)>1e-5)return false;
    for(unsigned i=0;i<3;++i)out.axes[i]={matrix[i*4],matrix[i*4+1],matrix[i*4+2]};out.origin={matrix[12],matrix[13],matrix[14]};return out.valid();
}
// Constant WORLD angular velocity in radians/sec. Native deadbands, damping,
// force prediction and angular clamps must be handled by a verified adapter.
inline Vec rotate(Vec point,Vec angular,double seconds){
    const double magnitude=length(angular),angle=magnitude*seconds;
    if(magnitude==0||seconds==0)return point;
    const Vec axis=angular*(1/magnitude);
    // sin^2(angle/2) avoids losing the tiny axial term to 1-cos cancellation.
    const double sine=std::sin(angle),half=std::sin(angle*.5),oneMinusCos=2*half*half;
    return point*(1-oneMinusCos)+cross(axis,point)*sine+axis*(dot(axis,point)*oneMinusCos);
}
struct Motion {
    Pose pose{};Vec centre{},linear{},angular{}; // COM and velocities in common frame.
    bool valid()const{return pose.valid()&&finite(centre)&&finite(linear)&&finite(angular);}
    Vec point(Vec local,double seconds)const{return centre+linear*seconds+rotate(pose.point(local)-centre,angular,seconds);}
    template<class LocalSupport>Vec support(LocalSupport&& localSupport,Vec direction,double seconds)const{
        const Vec initialDirection=rotate(direction,-angular,seconds);
        return point(localSupport(pose.localDirection(initialDirection)),seconds);
    }
};
inline Pose poseAt(const Motion& motion,double seconds){
    Pose out;for(unsigned i=0;i<3;++i)out.axes[i]=rotate(motion.pose.axes[i],motion.angular,seconds);out.origin=motion.point({},seconds);return out;
}
inline Pose relativePose(const Pose& frame,const Pose& other){
    Pose out;for(unsigned i=0;i<3;++i)out.axes[i]=frame.localDirection(other.axes[i]);out.origin=frame.localDirection(other.origin-frame.origin);return out;
}
inline bool poseToNewton(const Pose& pose,float* matrix){
    if(!matrix||!pose.valid())return false;for(unsigned i=0;i<16;++i)matrix[i]=0;matrix[15]=1;
    for(unsigned i=0;i<3;++i){matrix[i*4]=float(pose.axes[i].x);matrix[i*4+1]=float(pose.axes[i].y);matrix[i*4+2]=float(pose.axes[i].z);}
    matrix[12]=float(pose.origin.x);matrix[13]=float(pose.origin.y);matrix[14]=float(pose.origin.z);Pose checked;return poseFromNewton(matrix,checked);
}
inline double pointSpeedBound(const Motion& a,double radiusA,const Motion& b,double radiusB){
    if(!a.valid()||!b.valid()||!std::isfinite(radiusA)||!std::isfinite(radiusB)||radiusA<0||radiusB<0)return std::numeric_limits<double>::quiet_NaN();
    return length(a.linear-b.linear)+length(a.angular)*radiusA+length(b.angular)*radiusB;
}
// For a fixed certified plane, translation parallel to it cannot close the
// gap. Its angular projection is bounded by |normal x omega|*radius, including
// COM offsets. This remains a proof for the whole interval with constant
// world velocities; it does not presume the closest-feature normal stays fixed.
inline double projectedClosingBound(const Motion& a,double radiusA,const Motion& b,double radiusB,Vec normal){
    if(!a.valid()||!b.valid()||!std::isfinite(radiusA)||!std::isfinite(radiusB)||radiusA<0||radiusB<0||!finite(normal)||std::fabs(dot(normal,normal)-1)>1e-6)return std::numeric_limits<double>::quiet_NaN();
    return std::max(0.,-dot(normal,a.linear-b.linear))+length(cross(normal,a.angular))*radiusA+length(cross(normal,b.angular))*radiusB;
}
// A distance query asks for many support directions at the same instant.
struct SupportAtTime {
    const Motion& motion;
    Vec centre,axis{};
    double sine=0,oneMinusCos=0;
    bool rotating=false;
    SupportAtTime(const Motion& value,double seconds)
        :motion(value),centre(value.centre+value.linear*seconds){
        if(seconds==0)return;
        const double speed=length(value.angular);
        if(speed==0)return;
        rotating=true;
        axis=value.angular*(1/speed);
        const double angle=speed*seconds;
        sine=std::sin(angle);
        const double half=std::sin(angle*.5);
        oneMinusCos=2*half*half;
    }
    Vec rotated(Vec point,Vec direction)const{
        return point*(1-oneMinusCos)+cross(direction,point)*sine+
            direction*(dot(direction,point)*oneMinusCos);
    }
    template<class LocalSupport> Vec support(LocalSupport& local,Vec direction)const{
        const Vec initial=rotating?rotated(direction,-axis):direction;
        const Vec offset=motion.pose.point(local(motion.pose.localDirection(initial)))-motion.centre;
        return centre+(rotating?rotated(offset,axis):offset);
    }
};

// Re-evaluate an axis against this pair's exact supports on every use.
// The angular and translational bounds cover the entire requested interval.
template<class SupportA,class SupportB>
bool planeClearForMotion(const Motion& a,SupportA& sa,double ra,const Motion& b,SupportB& sb,double rb,
                         Vec normal,double seconds){
    if(!std::isfinite(seconds)||seconds<0)return false;
    const double speed=projectedClosingBound(a,ra,b,rb,normal);
    if(!std::isfinite(speed))return false;
    const double gap=dot(normal,a.support(sa,-normal,0)-b.support(sb,normal,0));
    return gap>speed*seconds+1.e-5;
}

template<class SupportA,class SupportB>
Distance movingDistance(const Motion& a,SupportA&& supportA,const Motion& b,SupportB&& supportB,double seconds,Options options={}){
    if(!a.valid()||!b.valid()||!std::isfinite(seconds)||seconds<0)return {};
    const SupportAtTime first(a,seconds),second(b,seconds);
    return distance([&](Vec d){return first.support(supportA,d);},[&](Vec d){return second.support(supportB,d);},options);
}
}
