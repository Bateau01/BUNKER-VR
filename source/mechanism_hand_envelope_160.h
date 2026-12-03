// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "mechanism_hand_sweep_136.h"
#include <limits>
namespace bvr {
// A conservative ROOT-LOCAL bound for the complete already-guarded morph.
// No world query, body mutation, pose grant or input handling occurs here.
struct MechanismHandEnvelope160 {
    Vec3 lower{},upper{};bool valid=false;
    Vec3 partLower[24]{},partUpper[24]{};
    bool initialize(unsigned fit,const MechanismHandSweep136& sweep){
        valid=false;if(fit>=4||!sweep.steps()||sweep.steps()>128)return false;
        Vec3 lo{INFINITY,INFINITY,INFINITY},hi{-INFINITY,-INFINITY,-INFINITY};
        for(unsigned i=0;i<24;++i){partLower[i]=lo;partUpper[i]=hi;}
        const auto include=[&](unsigned part,Vec3 p){
            lo.x=std::min(lo.x,p.x);lo.y=std::min(lo.y,p.y);lo.z=std::min(lo.z,p.z);
            hi.x=std::max(hi.x,p.x);hi.y=std::max(hi.y,p.y);hi.z=std::max(hi.z,p.z);
            auto& a=partLower[part];auto& b=partUpper[part];
            a.x=std::min(a.x,p.x);a.y=std::min(a.y,p.y);a.z=std::min(a.z,p.z);
            b.x=std::max(b.x,p.x);b.y=std::max(b.y,p.y);b.z=std::max(b.z,p.z);
        };
        for(unsigned interval=0;interval<sweep.steps();++interval){
            Matrix local[19];HandCollisionPose pose;
            if(!sweep.sample((float(interval)+.5f)/sweep.steps(),local,pose))return false;
            for(unsigned palm=0;palm<5;++palm){
                const auto d=metricHandFits[fit].palms[palm].dimensions;
                for(unsigned corner=0;corner<8;++corner)
                    include(palm,transform(pose.palms[palm],{(corner&1?1.f:-1.f)*(d.x+.0001f)*.5f,
                        (corner&2?1.f:-1.f)*(d.y+.0001f)*.5f,(corner&4?1.f:-1.f)*(d.z+.0001f)*.5f}));
            }
            for(unsigned finger=0;finger<19;++finger){
                Matrix frame;float radius=0,height=0;
                if(!sweep.capsule(finger,pose,frame,radius,height)||!rigidMatrix(frame)||
                   !std::isfinite(radius)||radius<=0||!std::isfinite(height)||height<=0)return false;
                // Same intended centre-line as the fitted primitive union.
                const float half=std::max(height*.5f-radius,0.f);
                const Vec3 extent{std::fabs(frame.m[0])*half+radius,
                    std::fabs(frame.m[4])*half+radius,std::fabs(frame.m[8])*half+radius};
                include(5+finger,{frame.m[3]-extent.x,frame.m[7]-extent.y,frame.m[11]-extent.z});
                include(5+finger,{frame.m[3]+extent.x,frame.m[7]+extent.y,frame.m[11]+extent.z});
            }
        }
        if(!finite(lo)||!finite(hi)||hi.x<=lo.x||hi.y<=lo.y||hi.z<=lo.z)return false;
        lower=lo;upper=hi;valid=true;return true;
    }
    Matrix offset()const{Matrix m=identity();m.m[3]=(lower.x+upper.x)*.5f;m.m[7]=(lower.y+upper.y)*.5f;m.m[11]=(lower.z+upper.z)*.5f;return m;}
    Vec3 dimensions()const{return subtract(upper,lower);}
    Matrix partOffset(unsigned i)const{Matrix m=identity();m.m[3]=(partLower[i].x+partUpper[i].x)*.5f;m.m[7]=(partLower[i].y+partUpper[i].y)*.5f;m.m[11]=(partLower[i].z+partUpper[i].z)*.5f;return m;}
    Vec3 partDimensions(unsigned i)const{return subtract(partUpper[i],partLower[i]);}
};
}
