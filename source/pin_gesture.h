// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include "hand_frame.h"
#include "hand_points.h"
namespace bvr {
struct PinSample {float distance=0;bool held=false,extracted=false,event=false;};
// All points/axis are in the same item-local metric space. Caller supplies
// verified shaft direction and extraction distance. This grants no authority
// to ignite, debit inventory or throw; the native owner must accept those.
class PinGesture {
    uint64_t epoch_=0,frame_=0,stamp_=0;EntityIdentity owner_{};
    bool armed_=false,held_=false,extracted_=false;
    float distance_=0;Vec3 previous_{},grabLateral_{};
    float maximumTravel_=.15f;
    // Half-Life: Alyx style reach (1134 headset report: the pin and the flare
    // plug were too precise to take). The press takes the part from up to
    // 6 cm away; off-axis drift is measured from where it was taken.
    // R16: owners may set these from the grip tuning registry (grip_tuning.h);
    // the defaults are the previously baked values.
    float captureReach=.06f,lateralSlack=.07f;
    uint64_t heldGap_=100;
    uint64_t closing_=0;   // curl-catch deadline of the current press (0: none)
    unsigned lastCancel_=0; // R29 diagnostics: 1 step jump, 2 sideways
    // R88u (user on 1906: "I did grab the flare cord with my left hand. You could see the cord pulled out until it
    // abruptly stopped"; 60 fps review of video 5:00.767-5:01.067, sync log = video + 132.53 s from gunshot audio):
    // the left hand pinched the plug at 5:00.767, pulled the cord ~15-20 cm in 83 ms (5:00.967-5:01.050) mostly
    // LEFTWARD while the cord leaves the flare base down-left along the flare axis, and at 5:01.067 the drawn hand
    // snapped ~30-35 cm left to the controller: the rigid pin rule counted only the travel along the axis and
    // cancelled on the sideways error (slack .07 m + half the pulled distance). A cord is a string: a flexible cord
    // (opt-in, flare only; grenade pins keep the rigid rule) extends by the hand's distance from the cord's exit in
    // any direction in front of the flare base (more than 100 deg off the pull axis, i.e. back past the exit plane
    // toward the flare body, cancels), with a 20 cm
    // per-sample jump limit (a 12 m/s hand at 60 Hz).
    float slackPerDistance_=.5f,jumpLimit_=.12f;bool flexible_=false;Vec3 grabOffset_{};
    void cancel(){armed_=held_=false;closing_=0;}
    PinSample state() const{return {distance_,held_,extracted_,false};}
public:
    // Existing grenade callers retain their original limit. Other extracted
    // parts must explicitly provide a measured bound; no global broadening.
    explicit PinGesture(float maximumTravel=.15f):maximumTravel_(maximumTravel){}
    PinSample snapshot()const{return state();}
    unsigned lastCancel()const{return lastCancel_;}
    // Opt-in: an already-held pull may survive a host stall up to `gap` ms
    // (the mechanism hold grace); a new grip and every other caller keep 100.
    void setHeldGap(uint64_t gap){heldGap_=gap<100?100:(gap>500?500:gap);}
    // R88u: a flexible cord (see slackPerDistance_).
    void setFlexibleCord(){flexible_=true;jumpLimit_=.20f;}
    void setReach(float capture,float lateral){
        if(std::isfinite(capture)&&capture>0&&capture<.5f)captureReach=capture;
        if(std::isfinite(lateral)&&lateral>0&&lateral<.5f)lateralSlack=lateral;
    }
    void cancelInput(){cancel();}
    void clear(){epoch_=frame_=stamp_=0;owner_={};cancel();extracted_=false;distance_=0;previous_={};}
    bool restore(uint64_t epoch,EntityIdentity owner,float progress,float travel) {
        if(!epoch||!std::isfinite(progress)||progress<0||progress>1||
           !std::isfinite(maximumTravel_)||maximumTravel_<=0||maximumTravel_>.5f||
           !std::isfinite(travel)||travel<=0||travel>maximumTravel_)return false;
        clear();epoch_=epoch;owner_=owner;distance_=progress*travel;extracted_=progress==1.f;
        return true;
    }
    PinSample sample(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
        bool eligible,bool contacted,float pinch,Vec3 point,Vec3 rest,Vec3 axis,float travel) {
        if(epoch_!=epoch||owner_!=owner){clear();epoch_=epoch;owner_=owner;}
        if(!epoch||!frame||!finite(point)||!finite(rest)||!finite(axis)||!unit(axis)||
           !std::isfinite(pinch)||pinch<0||pinch>1||!std::isfinite(maximumTravel_)||maximumTravel_<=0||maximumTravel_>.5f||
           !std::isfinite(travel)||travel<=0||travel>maximumTravel_) {
            cancel();return state();
        }
        if(frame<=frame_)return state();
        if(now<stamp_||(frame_&&now-stamp_>(held_?heldGap_:100)))cancel();
        frame_=frame;stamp_=now;
        if(!eligible){cancel();return state();}
        if(extracted_)return state();
        if(pinch<.28f){held_=false;armed_=true;closing_=0;return state();}
        // The press opens the curl catch: the press frame and every new frame
        // within 200 ms while the grip stays held may take the part (the
        // curling fingers entering the zone count). One catch per press; after
        // the window the grip must be released before another press.
        if(armed_&&pinch>=.72f){armed_=false;closing_=now+gripClosingCatchMs;}
        if(!held_&&closing_){
            if(now>=closing_)closing_=0;
            else {
                const Vec3 target{rest.x+axis.x*distance_,rest.y+axis.y*distance_,rest.z+axis.z*distance_};
                const Vec3 offset=subtract(point,target);
                if(contacted&&dot(offset,offset)<=captureReach*captureReach){
                    held_=true;closing_=0;previous_=point;
                    const Vec3 fromRest=subtract(point,rest);const float along=dot(fromRest,axis);
                    grabLateral_={fromRest.x-axis.x*along,fromRest.y-axis.y*along,fromRest.z-axis.z*along};
                    // Flexible cord: the hand keeps its offset from the plug it took (the plug follows the hand).
                    grabOffset_=offset;
                }
            }
        }
        if(!held_)return state();
        const Vec3 delta=subtract(point,previous_);previous_=point;
        const Vec3 fromRest=subtract(point,rest);const float along=dot(fromRest,axis);
        const Vec3 lateral=subtract({fromRest.x-axis.x*along,fromRest.y-axis.y*along,fromRest.z-axis.z*along},grabLateral_);
        // R29 (user on 1327: the flare cord "almost fully extended, but it
        // required another grab and pull"): a pull is rarely along the exact
        // axis, so its sideways error grows with the distance pulled; the slack
        // now widens with the pulled distance (a cone, half its length), and the
        // last 5% of travel completes it.
        if(dot(delta,delta)>jumpLimit_*jumpLimit_){lastCancel_=1;cancel();return state();}
        if(flexible_){
            // A string: its extension is the hand's distance from the exit (minus where it was taken). A hand more
            // than 100 deg off the pull axis (back past the exit plane toward the flare body) is not a pull and ends
            // the hold.
            const Vec3 plug=subtract(fromRest,grabOffset_);
            const float radius=std::sqrt(dot(plug,plug)),plugAlong=dot(plug,axis);
            const bool backward=plugAlong<-.17f*radius;
            if(radius>.04f&&backward){lastCancel_=3;cancel();return state();}
            // 1907 r88u-1907 flaresideways: the first 4 cm of a backward push still extended the cord (22.7%);
            // a plug pushed back into the flare never extends it (the hold continues, the extension does not grow).
            if(!backward)distance_=std::fmax(0.f,std::fmin(travel,radius));
        } else {
            const float slack=lateralSlack+slackPerDistance_*distance_;
            if(dot(lateral,lateral)>slack*slack){lastCancel_=2;cancel();return state();}
            distance_=std::fmax(0.f,std::fmin(travel,distance_+dot(delta,axis)));
        }
        if(distance_>=travel*.95f){distance_=travel;extracted_=true;cancel();auto out=state();out.event=true;return out;}
        return state();
    }
};
}
