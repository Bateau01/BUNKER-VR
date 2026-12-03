// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include "hand_frame.h"
namespace bvr {
enum class PumpDecision {Invalid,Duplicate,Denied,Neutral,Unarmed,Expired,OutsideGrip,Held,Lateral,MotionJump};
struct PumpSample {float position=0;bool held=false;PumpDecision decision=PumpDecision::Invalid;};
struct PumpObservation {Vec3 start{};float position=0;uint64_t frame=0,stamp=0;bool armed=false,held=false;};
class PumpGesture {
    uint64_t epoch_=0,frame_=0,stamp_=0;EntityIdentity owner_{};
    bool armed_=false,held_=false;Vec3 start_{};float position_=0;
public:
    PumpObservation observation()const{return {start_,position_,frame_,stamp_,armed_,held_};}
    void clear(){epoch_=frame_=stamp_=0;owner_={};armed_=held_=false;start_={};position_=0;}
    bool held(uint64_t epoch,EntityIdentity owner,uint64_t now)const {
        return held_&&epoch_==epoch&&owner_==owner&&now>=stamp_&&now-stamp_<=100;
    }
    // A pose/collision rebuild can temporarily hide the physical point on
    // the initiating press. Preserve only its already observed input context;
    // acceptance and motion still require a fresh real point in sample().
    bool retainPointGap(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
                        bool eligible,float squeeze) {
        if(epoch_!=epoch||owner_!=owner||!frame_||frame<frame_||now<stamp_||now-stamp_>100||
           !eligible||!std::isfinite(squeeze)||squeeze<0||squeeze>1) {clear();return false;}
        if(squeeze<.28f){held_=false;armed_=true;}
        return true; // Do not extend the last valid physical-point timestamp.
    }
    PumpSample sample(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
        bool eligible,float squeeze,Vec3 palm,Vec3 closed,Vec3 travel,float current) {
        PumpSample out{current,false};
        const float length2=dot(travel,travel);
        if(!epoch||!frame||!std::isfinite(current)||current<0||current>1||!std::isfinite(squeeze)||
           squeeze<0||squeeze>1||!finite(palm)||!finite(closed)||!finite(travel)||length2<.0001f||length2>.04f){clear();return out;}
        if(epoch_!=epoch||owner_!=owner){clear();epoch_=epoch;owner_=owner;}
        if(frame<=frame_){out.decision=PumpDecision::Duplicate;return out;}
        const bool expired=now<stamp_||(frame_&&now-stamp_>100);
        if(expired)armed_=held_=false;
        frame_=frame;stamp_=now;
        if(!eligible){armed_=held_=false;out.decision=PumpDecision::Denied;return out;}
        if(squeeze<.28f){armed_=true;held_=false;out.decision=PumpDecision::Neutral;return out;}
        out.decision=expired?PumpDecision::Expired:PumpDecision::Unarmed;
        // Not on the live path (R17 audit: script_bridge only clears it; the live
        // pump grant is sampleNativePumpGrip136, which reads GripTune::PumpZone
        // and PumpLateral). Kept with its original literals for its unit test.
        const float capture=.06f,slack=.06f;
        const Vec3 grip{closed.x+travel.x*current,closed.y+travel.y*current,closed.z+travel.z*current};
        if(armed_&&squeeze>=.72f) {
            armed_=false;
            Vec3 distance=subtract(palm,grip);
            if(dot(distance,distance)<capture*capture){held_=true;start_=palm;position_=current;}
            else out.decision=PumpDecision::OutsideGrip;
        }
        if(!held_)return out;
        const Vec3 delta=subtract(palm,start_);
        const float progress=dot(delta,travel)/length2;
        const Vec3 lateral=subtract(delta,{travel.x*progress,travel.y*progress,travel.z*progress});
        // Losing the physical grasp cancels the lease without completing a
        // pump stroke, even if the controller teleports to the front stop.
        if(dot(lateral,lateral)>slack*slack||std::fabs(progress+position_-current)>.5f){
            out.decision=dot(lateral,lateral)>slack*slack?PumpDecision::Lateral:PumpDecision::MotionJump;
            held_=false;return out;
        }
        out.position=std::fmax(0.f,std::fmin(1.f,position_+progress));out.held=true;out.decision=PumpDecision::Held;return out;
    }
};
}
