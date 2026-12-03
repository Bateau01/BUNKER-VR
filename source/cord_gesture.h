// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include "hand_frame.h"
#include "hand_points.h"
namespace bvr {
// R87 cord diagnostics (reporting only; no behaviour depends on these fields).
// ended: why a held stroke ended on this sample (or a press was not caught).
enum class CordEnd : unsigned {None,Ineligible,Released,Jump,Short,Stale,Missed};
struct CordSample {Vec3 point{};bool held=false,charge=false;
    CordEnd ended=CordEnd::None;float length=0,jump=0,miss=-1;};
class CordGesture {
    uint64_t epoch_=0,frame_=0,stamp_=0;EntityIdentity owner_{};
    bool armed_=false,held_=false,fired_=false;Vec3 point_{},previous_{};
    // R87: the catch point's offset from the ring, and the stroke value at neutral (handBase_). A lantern-body grip closes up to ~12 cm from the ring, so the stroke is read two
    // ways (see the held block): the hand itself, and the ring moved by the hand's travel.
    Vec3 grab_{};float handBase_=0;
    uint64_t closing_=0;   // curl-catch deadline of the current press (0: none)
public:
    void clear(){epoch_=frame_=stamp_=closing_=0;owner_={};armed_=held_=fired_=false;point_=previous_=grab_={};handBase_=0;}
    // On release, start the existing spring from the rendered loop's centre.
    // Never feed visual finger-pose changes into held stroke accumulation.
    bool releaseAt(Vec3 visiblePoint) {
        if(held_||!epoch_||!finite(visiblePoint))return false;
        point_=visiblePoint;return true;
    }
    // pinch: the grip (squeeze) of the cord hand (user 2026-11-09; was the stronger of grip and trigger). reach: that hand
    // is on the lantern (caller's grab volume), so the press takes the ring
    // without fingertip precision; otherwise the fingertip must be at the ring.
    CordSample sample(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
        bool eligible,float pinch,Vec3 finger,Vec3 origin,Vec3 rest,float maximum,bool reach=false) {
        CordSample out{rest,false,false};
        if(!epoch||!frame||!finite(finger)||!finite(origin)||!finite(rest)||!std::isfinite(pinch)||
           pinch<0||pinch>1||!std::isfinite(maximum)||maximum<.15f||maximum>.75f){clear();return out;}
        if(epoch_!=epoch||owner_!=owner){clear();epoch_=epoch;owner_=owner;point_=rest;}
        out.point=point_;out.held=held_;
        if(frame<=frame_)return out;
        float dt=frame_&&now>=stamp_?float(now-stamp_)*.001f:0;
        // R88l: a stale gap no longer rearms the stroke (fired_ kept); only the ring's return to neutral does (below).
        if(now<stamp_||dt>.1f){if(held_)out.ended=CordEnd::Stale;armed_=held_=false;closing_=0;dt=0;}
        frame_=frame;stamp_=now;
        if(!eligible){if(held_)out.ended=CordEnd::Ineligible;armed_=held_=false;closing_=0;}
        else if(pinch<.28f){if(held_)out.ended=CordEnd::Released;armed_=true;held_=false;closing_=0;}
        else {
            // R17 curl catch: the press opens a 200 ms window in which the
            // curling hand may still take the ring (one catch per press).
            if(armed_&&pinch>=.72f){armed_=false;closing_=now+gripClosingCatchMs;}
            if(!held_&&closing_) {
                if(now>=closing_){
                    closing_=0;out.ended=CordEnd::Missed;
                    const Vec3 offset=subtract(finger,point_);out.miss=std::sqrt(dot(offset,offset));
                }
                else {
                    const Vec3 offset=subtract(finger,point_);
                    // Alyx-style reach (1134 headset report): 6 cm from the ring.
                    // R88l (audit: pull, let go, catch the springing ring, pull = a second charge without the full
                    // cycle): a catch keeps fired_; it clears only once the cord is back at neutral, in hand (the
                    // in-hold rearm below) or as the released ring springing back (the !held_ block).
                    if(reach||dot(offset,offset)<.06f*.06f){held_=true;closing_=0;previous_=finger;grab_=offset;
                        // The stroke value at neutral: the ring at rest, the hand at rest + grab offset.
                        const Vec3 ringRest=subtract(rest,origin),handRest{ringRest.x+offset.x,ringRest.y+offset.y,ringRest.z+offset.z};
                        handBase_=std::fmax(std::sqrt(dot(ringRest,ringRest)),std::sqrt(dot(handRest,handRest)));}
                }
            }
        }
        if(held_) {
            // R87 lanternpull, flashlight right, left hand gripping the lantern body:
            // - r87b60, pull toward the player: measured from the HAND, the stroke first crossed the
            //   cord exit (8 -> 2.9 cm) and peaked at 30.6 cm, under the 32.3 cm charge point.
            // - r87c60, pull down: measured as the RING plus hand travel, the ring point crossed the exit
            //   (the authored rest ring lies on the far side of it) and the 2.5 cm rule dropped the cord.
            // Each reading crosses the exit in one of the two directions, so the cord follows the more
            // extended one (the stroke length), and a return is a return in either reading.
            const Vec3 at=subtract(finger,grab_);
            const Vec3 delta=subtract(finger,previous_),handRadius=subtract(finger,origin),ringRadius=subtract(at,origin);
            const float handLength=std::sqrt(dot(handRadius,handRadius)),ringLength=std::sqrt(dot(ringRadius,ringRadius));
            const bool byHand=handLength>ringLength;
            const Vec3 radius=byHand?handRadius:ringRadius;const float length=byHand?handLength:ringLength;
            out.length=length;out.jump=std::sqrt(dot(delta,delta));
            if(dot(delta,delta)>.12f*.12f||length<.025f){
                out.ended=dot(delta,delta)>.12f*.12f?CordEnd::Jump:CordEnd::Short;held_=false;armed_=false;}
            else {
                // Pulling past the cord's full draw keeps the grip: the ring
                // stays at full length (user 2026-11-11) so the next stroke
                // needs no re-grip; the stroke still charges once per cycle.
                point_=length>maximum?Vec3{origin.x+radius.x*(maximum/length),origin.y+radius.y*(maximum/length),
                    origin.z+radius.z*(maximum/length)}:(byHand?finger:at);
                previous_=finger;
                const Vec3 baseline=subtract(rest,origin);const float resting=std::sqrt(dot(baseline,baseline));
                if(!fired_&&length>=resting+(maximum-resting)*.8f){out.charge=true;fired_=true;}
                // A deliberate return permits another full stroke while the
                // ring remains pinched. Jitter near full extension cannot.
                // R87: the return uses the SAME stroke value that charges: back within 3 cm of its
                // neutral value (one charge per out-and-back; motion around the exit cannot rearm).
                if(fired_&&length<=handBase_+.03f)fired_=false;
            }
        }
        if(!held_) {
            Vec3 delta=subtract(rest,point_);const float length=std::sqrt(dot(delta,delta));
            if(length<=dt*1.5f||length<.00001f)point_=rest;
            else if(dt>0){const float t=dt*1.5f/length;point_={point_.x+delta.x*t,point_.y+delta.y*t,point_.z+delta.z*t};}
            // R88l: the released ring rearms at the in-hold neutral threshold, read on the ring (rest length + 3 cm).
            if(fired_){const Vec3 ring=subtract(point_,origin),base=subtract(rest,origin);
                if(std::sqrt(dot(ring,ring))<=std::sqrt(dot(base,base))+.03f)fired_=false;}
        }
        out.point=point_;out.held=held_;return out;
    }
};
}
