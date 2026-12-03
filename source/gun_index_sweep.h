// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gun_index_pose.h"
#include "hand_collision.h"
namespace bvr {
// A collision-test path between two static authored poses. This does not alter
// native ANM interpolation, animate the display or accept a trigger action.
class GunIndexSweep {
    Matrix first[19]{},last[19]{};
    Vec3 axes[19]{};float angles[19]{},padding[19]{};
    bool fittedCenter[19]{};
    unsigned fit=0,segments=0;bool ready=false;
    static float length(Vec3 a){return std::sqrt(dot(a,a));}
    static Vec3 position(const Matrix& m){return {m.m[3],m.m[7],m.m[11]};}
public:
    unsigned steps()const{return ready?segments:0;}
    bool initialize(unsigned fitIndex,const Matrix (&a)[19],const Matrix (&b)[19]){
        ready=false;segments=0;
        if(fitIndex>=4)return false;
        const unsigned side=fitIndex%2;
        // Matrices alone do not identify the mirrored hand. All callers use
        // the authored weapon grip with only the index allowed to move.
        static const auto reference=[]{
            struct Grips{Matrix pose[2][2][19]{};bool valid=true;} grips;
            for(unsigned hand=0;hand<2;++hand)for(unsigned gun=0;gun<2;++gun)
                grips.valid=gunIndexPoseForHand(gun,false,hand,grips.pose[hand][gun])&&grips.valid;
            return grips;
        }();
        if(!reference.valid)return false;
        bool matches[2]{true,true};
        for(unsigned i=0;i<19;++i)if(handJointDefinitions[side][i].finger!=1)
            for(unsigned gun=0;gun<2;++gun)
                matches[gun]=matches[gun]&&!std::memcmp(&a[i],&reference.pose[side][gun][i],sizeof(Matrix));
        if(!matches[0]&&!matches[1])return false;
        const auto& model=metricHandFits[fitIndex];
        const float scale=std::sqrt(model.wrist.m[0]*model.wrist.m[0]+model.wrist.m[4]*model.wrist.m[4]+model.wrist.m[8]*model.wrist.m[8]);
        if(!std::isfinite(scale)||std::fabs(scale-.01f)>1e-6f)return false;
        float speed[19]{},omega[19]{},capsuleSpeed[19]{};
        for(unsigned i=0;i<19;++i){
            if(!rigidMatrix(a[i])||!rigidMatrix(b[i]))return false;
            first[i]=a[i];last[i]=b[i];axes[i]={};angles[i]=padding[i]=0;
            if(handJointDefinitions[side][i].finger!=1){
                for(unsigned k=0;k<16;++k)if(std::fabs(a[i].m[k]-b[i].m[k])>1e-6f)return false;
                continue;
            }
            const auto delta=multiply(inverseRigid(a[i]),b[i]);
            const float cosine=std::fmax(-1.f,std::fmin(1.f,(delta.m[0]+delta.m[5]+delta.m[10]-1.f)*.5f));
            // R^T*R is not exactly identity in floating point. For identical
            // native rotation keys, acos(trace) can invent an angle although
            // the antisymmetric axis is zero. Preserve that exact input case;
            // do not widen clearance or discard a real small rotation.
            bool sameRotation=true;
            for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)
                sameRotation=sameRotation&&a[i].m[r*4+c]==b[i].m[r*4+c];
            angles[i]=sameRotation?0.f:std::acos(cosine);
            if(!std::isfinite(angles[i])||angles[i]>3.f)return false;
            if(angles[i]>.0001f){
                axes[i]={delta.m[9]-delta.m[6],delta.m[2]-delta.m[8],delta.m[4]-delta.m[1]};
                if(!unit(axes[i]))return false;
            }
            const int parent=model.fingers[i].parent;
            if(parent>=int(i)||parent< -1||(parent>=0&&handJointDefinitions[side][parent].finger!=1))return false;
            const float parentSpeed=parent<0?0:speed[parent],parentOmega=parent<0?0:omega[parent];
            const auto ta=position(a[i]),tb=position(b[i]);
            speed[i]=parentSpeed+scale*(parentOmega*std::max(length(ta),length(tb))+length(subtract(tb,ta)));
            // Include a rounding allowance for nearly identical native keys.
            omega[i]=parentOmega+angles[i]+.0001f;
        }
        float maximum=0,axisRates[19]{};
        for(unsigned i=0;i<19;++i)if(handJointDefinitions[side][i].finger==1){
            const auto& link=model.fingers[i];
            float endpointSpeed=0,axisSpeed=0;
            if(link.next<0){
                const float distance=scale*length(link.tip);
                if(distance<.0001f)return false;
                endpointSpeed=speed[i]+omega[i]*distance;axisSpeed=omega[i];
            }else{
                if(link.next>=19||model.fingers[link.next].parent!=int(i))return false;
                const auto ta=position(a[link.next]),tb=position(b[link.next]),dt=subtract(tb,ta);
                const float square=dot(dt,dt);
                const float t=square>1e-12f?std::fmax(0.f,std::fmin(1.f,-dot(ta,dt)/square)):0;
                const Vec3 closest{ta.x+t*dt.x,ta.y+t*dt.y,ta.z+t*dt.z};
                const float minimum=scale*length(closest),maximumLength=scale*std::max(length(ta),length(tb));
                if(minimum<.0001f)return false;
                endpointSpeed=speed[link.next];
                axisSpeed=(omega[i]*maximumLength+scale*length(dt))/minimum;
            }
            // Bound both cap endpoints. Fitted transverse offsets may change
            // frame at the native reference-axis switch; their whole norm is
            // covered separately, so that switch cannot create a missed gap.
            // Fitted primitive unions preserve the requested half straight span.
            // Bound its exact solid, including caps and fitted offsets;
            // the engine minimum is avoided by the primitive union.
            const float axialExtent=std::max(link.height*.5f-link.radius,0.f)+link.radius;
            capsuleSpeed[i]=(speed[i]+endpointSpeed)*.5f+axialExtent*axisSpeed;
            axisRates[i]=axisSpeed;
            if(!std::isfinite(capsuleSpeed[i])||capsuleSpeed[i]>1.f)return false;
            maximum=std::max(maximum,capsuleSpeed[i]);
        }
        segments=std::max(1u,static_cast<unsigned>(std::ceil(maximum/.002f)));
        if(segments>128){segments=0;return false;}
        fit=fitIndex;ready=true;
        const bool stationary=!std::memcmp(a,b,sizeof(first));
        std::fill_n(fittedCenter,19,true);
        if(!stationary){
            for(unsigned step=0;step<=segments;++step){
                Matrix sampled[19];HandCollisionPose pose;
                if(!sample(float(step)/segments,sampled,pose)){ready=false;return false;}
                for(unsigned i=0;i<19;++i)if(handJointDefinitions[side][i].finger==1){
                    const float referenceMargin=std::fabs(std::fabs(pose.fingers[i].m[4])-.90f);
                    if(referenceMargin<=axisRates[i]/(2.f*segments)+1e-5f)fittedCenter[i]=false;
                }
            }
        }
        for(unsigned i=0;i<19;++i)if(handJointDefinitions[side][i].finger==1){
            const auto offset=model.fingers[i].offset;
            // x = normalize(ref cross z), y = z cross x. Away from the
            // reference switch, |ref cross z| >= sqrt(1-.9^2) > 1/2.3.
            const float offsetRate=axisRates[i]*(2.3f*std::fabs(offset.x)+3.3f*std::fabs(offset.y)+std::fabs(offset.z));
            padding[i]=stationary?0.f:capsuleSpeed[i]/(2.f*segments)+.00005f+
                (fittedCenter[i]?offsetRate/(2.f*segments):length(offset));
        }
        return true;
    }
    bool sample(float fraction,Matrix (&local)[19],HandCollisionPose& collision)const{
        if(!ready||!std::isfinite(fraction)||fraction<0||fraction>1)return false;
        Matrix result[19];std::memcpy(result,first,sizeof(result));
        if(fraction==1)std::memcpy(result,last,sizeof(result));
        else if(fraction>0)for(unsigned i=0;i<19;++i)if(handJointDefinitions[fit%2][i].finger==1){
            if(!std::memcmp(&first[i],&last[i],sizeof(Matrix)))continue;
            if(angles[i]>.0001f){
                const float half=angles[i]*fraction*.5f,sine=std::sin(half);Matrix rotation;
                if(!poseMatrix({axes[i].x*sine,axes[i].y*sine,axes[i].z*sine,std::cos(half)},{},rotation))return false;
                result[i]=multiply(first[i],rotation);
            }
            for(unsigned k:{3u,7u,11u})result[i].m[k]=first[i].m[k]+fraction*(last[i].m[k]-first[i].m[k]);
        }
        HandCollisionPose posed;
        if(!handCollisionPose(fit,result,posed))return false;
        std::memcpy(local,result,sizeof(result));collision=posed;return true;
    }
    bool capsule(unsigned joint,const HandCollisionPose& sampled,Matrix& frame,float& radius,float& height)const{
        if(!ready||joint>=19||handJointDefinitions[fit%2][joint].finger!=1)return false;
        const auto& link=metricHandFits[fit].fingers[joint];
        Matrix result=sampled.fingers[joint];
        if(!fittedCenter[joint])for(unsigned r=0;r<3;++r)
            result.m[r*4+3]-=result.m[r*4+1]*link.offset.x+result.m[r*4+2]*link.offset.y+result.m[r*4]*link.offset.z;
        // Grow full axial height as well as radius. Otherwise APIs whose
        // height includes the caps shorten the centre line when inflated.
        frame=result;radius=link.radius+padding[joint];height=link.height+2.f*padding[joint];return true;
    }
};
}
