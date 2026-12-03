// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include "entity_identity.h"
#include "hand_frame.h"
#include "rotation_vector.h"
#include "grip_tuning.h"
namespace bvr {
enum class CylinderTurnAudio : unsigned { None, Index, Spin };
class CylinderTurn {
    Vec3 previous_{};
    Vec3 lastContactPoint_{};
    uint64_t lastContactTime_=0;
    Vec3 lastPalm_{};
    Matrix previousWrist_{};
    uint64_t frame_=0,stamp_=0,epoch_=0;
    int64_t trackingTime_=0;
    EntityIdentity owner_{};
    unsigned side_=2;
    float travel_=0;
    float coastTime_=0,coastDuration_=0,coastAngle_=0;
    int coastIndex_=0;
    bool strikeContact_=false;
    bool contactInterrupted_=false;
    bool armed_=false,held_=false;
    CylinderTurnAudio audio_=CylinderTurnAudio::None;
public:
    void clear(){*this={};}
    bool holding()const{return held_;}
    bool armed()const{return armed_;}
    CylinderTurnAudio audio()const{return audio_;}
    bool slapContact(uint64_t epoch,EntityIdentity owner)const{return epoch_==epoch&&owner_==owner&&strikeContact_;}
    // Directions are measured in the gun frame, independent of cylinder spin.
    int sample(uint64_t epoch,EntityIdentity owner,unsigned side,uint64_t frame,uint64_t now,
               float squeeze,bool contact,Vec3 radial,Vec3 axis,float& partial,const Matrix* wrist=nullptr,
               int64_t trackingTime=0,const Vec3* contactRadius=nullptr){
        partial=0;audio_=CylinderTurnAudio::None;
        if(!epoch||side>1||!frame||!unit(axis)||!finite(radial)||!std::isfinite(squeeze)){clear();return 0;}
        if(epoch!=epoch_||owner!=owner_||side!=side_||now<stamp_||(frame_&&now-stamp_>100))clear();
        epoch_=epoch;owner_=owner;side_=side;
        if(frame<=frame_){partial=travel_;return 0;}
        const float dt=frame_?float(now-stamp_)*.001f:0.f;
        // Strike speed belongs to the two sampled controller poses. The
        // mechanical coast advances in elapsed game time independently.
        float sampleDelta=dt;
        if(trackingTime>0)
            sampleDelta=trackingTime_>0&&trackingTime>trackingTime_&&trackingTime-trackingTime_<=100000000?
                float(trackingTime-trackingTime_)*1.e-9f:0.f;
        trackingTime_=trackingTime;
        if(wrist&&!rigidMatrix(*wrist)){clear();return 0;}
        const Vec3 strike=wrist?Vec3{wrist->m[3],wrist->m[7],wrist->m[11]}:radial;
        if(!finite(strike)){clear();return 0;}
        const Vec3 displacement=subtract(strike,lastPalm_);
        lastPalm_=strike;
        const Vec3 relativePalm=radial;
        if(!contact)strikeContact_=false;
        const float axial=dot(radial,axis);
        radial=subtract(radial,{axis.x*axial,axis.y*axial,axis.z*axial});
        constexpr float step=1.04719755f;
        if(squeeze<.28f&&contact&&!held_&&!strikeContact_&&sampleDelta>0&&!coastDuration_){
            Vec3 tangent=cross(axis,contactRadius?*contactRadius:radial);
            if(dot(tangent,tangent)>.000025f&&unit(tangent)){
                const float along=dot(tangent,displacement),speed=along/sampleDelta;
                // A closing push or a hand arriving along the bore must not
                // start a spin. Require the contact velocity to be mainly tangential.
                // 1134 headset report: spinning felt stiff. A lighter, less
                // precise brush now spins it (0.20 m/s, half tangential).
                if(std::fabs(speed)>=.20f&&along*along>.50f*dot(displacement,displacement)){
                    const int steps=std::min(15,3+int(std::min(2.f,std::fabs(speed)-.20f)/.10f));
                    coastAngle_=std::copysign(step*steps,speed);
                    coastDuration_=2.f*std::fabs(coastAngle_)/std::min(22.f,8.f+8.f*std::fabs(speed));
                    coastTime_=0;coastIndex_=0;strikeContact_=true;
                    audio_=CylinderTurnAudio::Spin;
                }
            }
        }
        if(coastDuration_>0&&squeeze<.28f){
            frame_=frame;stamp_=now;armed_=true;held_=false;
            coastTime_=std::min(coastDuration_,coastTime_+dt);
            const float t=coastTime_/coastDuration_;
            const float angle=coastAngle_*t*(2.f-t);
            const int index=t>=1.f?int(std::round(coastAngle_/step)):int(angle/step);
            const int crossed=index-coastIndex_;
            coastIndex_=index;
            partial=travel_=t>=1.f?0.f:angle-index*step;
            if(t>=1.f)coastDuration_=0;
            return crossed;
        }
        coastDuration_=0;
        if(squeeze<.28f){held_=false;armed_=true;travel_=0;contactInterrupted_=false;}
        if(held_&&!contact&&lastContactTime_&&now-lastContactTime_<=100){
            const Vec3 drift=subtract(relativePalm,lastContactPoint_);
            if(dot(drift,drift)<=.006f*.006f){
                // Newton can omit a manifold for one step as a finger shape
                // changes. Keep the existing grip, credit no movement while
                // separated, and rebase on the next verified contact.
                contactInterrupted_=true;frame_=frame;stamp_=now;partial=travel_;return 0;
            }
        }
        if(contact){lastContactPoint_=relativePalm;lastContactTime_=now;}
        if(!contact||dot(radial,radial)<.000025f||!unit(radial)){
            if(held_)armed_=false;
            held_=false;travel_=0;
        }else if(!held_&&armed_&&squeeze>=.72f){
            held_=true;armed_=false;previous_=radial;
            if(wrist)previousWrist_=*wrist;
        }
        frame_=frame;stamp_=now;
        if(!held_){contactInterrupted_=false;return 0;}
        if(contactInterrupted_){
            previous_=radial;if(wrist)previousWrist_=*wrist;
            contactInterrupted_=false;partial=travel_;return 0;
        }
        float delta=std::atan2(dot(axis,cross(previous_,radial)),dot(previous_,radial));
        if(wrist){
            // Turning a grasped cylinder can keep the palm centre almost
            // stationary. Read the twist about its axle, once per input frame.
            const float twist=dot(worldRotationVector(previousWrist_,*wrist),axis);
            previousWrist_=*wrist;
            if(std::fabs(twist)>std::fabs(delta))delta=twist;
        }
        previous_=radial;
        if(std::fabs(delta)>.7853982f){held_=false;travel_=0;return 0;}
        travel_+=delta;
        int index=0;
        if(travel_>=step){travel_-=step;index=1;}
        else if(travel_<=-step){travel_+=step;index=-1;}
        partial=travel_;
        if(index)audio_=CylinderTurnAudio::Index;
        return index;
    }
};
enum class CylinderAction : unsigned {None,Open,PushClosed,FlickClosed,ButtonOpen,FlickOpen};
// R87 (user on 1783: "flicking the cylinder in and out is difficult now; it takes very hard
// flicks at 120Hz physics"): the 1134 rule counted controller samples (>7 rad/s on two
// consecutive samples), so the swept roll it demanded depended on the frame rate. At 45-60
// rendered fps (heavier 120 Hz physics) a brisk flick often had one sample above 7 rad/s
// and never opened. A flick is now one roll stroke measured in time: consecutive fresh
// samples rolling the same way at >= 4 rad/s, roll-dominant (1.5x the other axes), trigger
// finger off, over two or more samples, peaking at >= 6 rad/s and sweeping >= 0.11 rad (6 deg) of roll (trapezoidal;
// every stroke the 1134 rule accepted at 90 fps still sweeps that much). Aiming rolls
// (1134 headset report: about 5 rad/s) never reach the peak. The shortest stroke the 1134
// rule accepted, two samples at 7 rad/s from rest at 90 fps (11.1 ms apart), sweeps
// 3.5*.0111 + 7*.0111 = .117 rad and is still accepted; the same stroke at 120 fps (.087 rad)
// needs a third sample, and at 45 fps a 4 rad/s sample then a 6 rad/s one (.155 rad) suffices.
// R88d (user on 1828: "I wasn't able to flick the revolver's cylinder in and out ... it was very
// responsive" before). The rule above is unchanged since 1819; the sampling changed. The user's
// test range runs 120 Hz updates, the main game profile 60 Hz, and the gesture reads ONE controller
// sample per game update. The user's real flick is a snap of about 0.5 rad in 20-40 ms (1819/test
// range log 47020: peaks 20-42 rad/s over two 120 Hz samples). At 60 Hz the same snap gave one
// sample, often off its peak (1828 log 32580: "samples=1", peaks 4-11 rad/s), and was refused.
// The caller now passes the controller's MEAN angular velocity over the update interval (the
// rotation between consecutive tracked grips divided by their display-time gap, intervalMean), so
// the whole snap is measured at any update rate: the swept roll is exact (mean x dt), and one
// interval that alone carries twice the minimum sweep (>= 0.22 rad) is a complete snap. Every
// other threshold (peak, dominance, trigger, floor, settling) is the R87 rule.
// R88t (user on 1898, 2026-12-01: "Opening the revolver cylinder is too sensitive. Even on 60Hz/native, if I
// slightly and slowly turn my wrist, it opens the revolver cylinder"; headset log 19728): the user's
// demonstration of slow small wrist turns (video 40:41-41:02) was accepted 15 times with peaks 6.1-9.6 rad/s
// (11 of 15) sweeping 0.22-0.58 rad, i.e. ordinary rolls, while every deliberate flick of the session peaked
// at 11.4-47 rad/s. The peak is now 10 rad/s (twice the ~5 rad/s aiming roll of 1134) and a multi-window
// stroke must sweep 0.20 rad (11 deg); a single window still counts as a complete snap at 0.22 rad, as before
// (the deliberate one-window snaps of this log swept 0.22-0.97 rad). Floor, dominance, trigger, settling and
// the 11 ms windows are unchanged. These are development values chosen from logs, not user-chosen values.
// R88u (user on 1906, 2026-12-01: "My revolver cylinder is still too sensitive. Look at 16:25 ... where the beast
// appears, and how my revolver's cylinder kept opening and closing without performing the gesture"; log 11320).
// The unwanted operations passed every rate rule: an open 0.26 s after the revolver was drawn from the hip (16:28.7,
// 16.0 rad/s one window; the user pulled the trigger 0.22 s later) and another 0.31 s after a draw (25:05.2), both
// the swing of the draw itself, and a reopen 0.74 s after a deliberate close (16:32.9, 11.85 rad/s), the wrist
// returning from the close snap. The deliberate flicks of both headset logs came >= 0.68 s after a pickup/draw
// (0.68, 0.70, 0.78, 1.38 s) and opposite deliberate flicks >= 1.1 s apart (1.1, 1.2, 1.7, 1.9 s). Two lockouts, in
// display time (60 and 120 Hz alike): (A) a stroke that STARTS within 0.5 s of the gun being taken into the hand
// (first sample of a hold, or a new hold key, when the caller asks for it) never operates; (B) a stroke that starts
// within 0.9 s of an accepted flick and goes the opposite way never operates. A same-direction stroke is unaffected.
inline constexpr int64_t cylinderAcquireLockNs=500000000ll,cylinderReboundLockNs=900000000ll;
// R88ac (user on 1922: "The revolver cylinder still opens unintentionally when making quick movements"; log 48640 /
// video 0:12.83-0:13.5 and 1:00.0 at 60 fps: the draw went straight into a fast swing up and left and the cylinder
// opened 0.72 s and 0.91 s after the grab, past the fixed 0.5 s lock, with no flick in the footage). (A) now lasts
// until the revolver has SETTLED after the grab: 80 ms with the windowed rotation under 3 rad/s and the grip under
// 0.4 m/s, never shorter than 0.5 s and never longer than 1.2 s. A deliberate flick after a short pause (the
// 0.68-0.78 s ones of the earlier logs) still operates once the gun has been held still for 80 ms.
inline constexpr int64_t cylinderAcquireLockMaxNs=1200000000ll;
inline constexpr float cylinderSettleSeconds=.08f,cylinderSettleOmega=3.f,cylinderSettleSpeed=.4f;
struct CylinderFlickStroke {float peak=0,swept=0;unsigned samples=0;int sign=0;bool accepted=false;
    // R88u diagnostics: mean grip speed (m/s, -1 unknown) and mean off-axis rate (rad/s) over the stroke's windows;
    // milliseconds from the hold's acquisition, the last accepted flick and the last gun-trigger press to the stroke's
    // start (-1 none); the lockout that refused it (0 none, 1 acquisition, 2 rebound).
    int64_t startNs=0;float linSum=0,offSum=0;unsigned linSamples=0;
    float linMean=-1.f,offAxisMean=0.f;int msSinceAcquire=-1,msSinceAccept=-1,msSinceTrigger=-1;unsigned lock=0;};
inline constexpr float cylinderFlickPeak=10.f,cylinderFlickFloor=4.f,cylinderFlickSweep=.20f,cylinderFlickSnapSweep=.22f;
class CylinderGesture {
    uint64_t epoch_=0,frame_=0,stamp_=0;EntityIdentity owner_{};
    bool triggerArmed_=false,flickArmed_=false,pushing_=false,wasOpen_=false;
    Vec3 pushStart_{};
    unsigned hand_=2;
    int64_t prediction_=0;float previousRoll_=0;
    CylinderFlickStroke stroke_{},finished_{};uint64_t strokes_=0;
    // User report (R26KS, 120 Hz physics): "the revolver cylinder is a bit too sensitive now when opening and
    // closing, where I accidentally open or close the cylinder with hand movements". The interval-mean roll rate
    // was measured per game update: at 120 Hz over ~8 ms, half the 60 Hz interval, so ordinary hand motion showed
    // higher, noisier peaks and crossed the 6 rad/s flick peak more often. Interval means are now accumulated
    // into windows of at least 11 ms before the flick rule sees them: the shortest interval 60 Hz updates ever
    // see on a 90/120/144 Hz headset is 11.1/16.7/13.9 ms (the predicted-display gap of one or two renders), so
    // 60 Hz is unchanged, while 120 Hz updates on a 120/144 Hz headset (8.3/6.9 ms) are merged into 60 Hz-like
    // windows (16.7/13.9 ms).
    float windowRoll_=0,windowY_=0,windowZ_=0,windowTime_=0,windowLin_=0,windowLinTime_=0;
    void clearWindow(){windowRoll_=windowY_=windowZ_=windowTime_=windowLin_=windowLinTime_=0;}
    // R88u lockouts (display time, ns; -1 none).
    int64_t acquireNs_=-1,acceptNs_=-1,triggerNs_=-1;int acceptSign_=0;uint64_t holdKey_=0;
    float settleSeconds_=0;bool settled_=false;   // R88ac: stillness since the grab
    static int msSince(int64_t from,int64_t to){return from<0||to<from?-1:static_cast<int>((to-from)/1000000);}
    void finishStroke(){
        stroke_.offAxisMean=stroke_.samples?stroke_.offSum/static_cast<float>(stroke_.samples):0.f;
        stroke_.linMean=stroke_.linSamples?stroke_.linSum/static_cast<float>(stroke_.linSamples):-1.f;
    }
public:
    static constexpr float flickWindowSeconds=.011f;
    void clear(){epoch_=frame_=stamp_=0;prediction_=0;previousRoll_=0;owner_={};hand_=2;triggerArmed_=flickArmed_=pushing_=wasOpen_=false;stroke_={};clearWindow();
        acquireNs_=acceptNs_=triggerNs_=-1;acceptSign_=0;holdKey_=0;settleSeconds_=0;settled_=false;}
    // The most recent completed roll stroke (diagnostics); serial changes per stroke.
    uint64_t strokeSerial()const{return strokes_;}
    const CylinderFlickStroke& lastStroke()const{return finished_;}
    CylinderAction sample(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
        bool open,bool moving,bool leftFree,float trigger,Vec3 indexTip,Vec3 palm,
        Vec3 release,Vec3 closedCentre,Vec3 openCentre,bool angularValid,Vec3 omega,
        bool physical=false,bool contactPush=false,unsigned hand=1,float gunTrigger=0.f,int64_t prediction=0,
        bool intervalMean=false,bool acquisitionLock=false,uint64_t holdKey=0,float gripSpeed=-1.f) {
        if(hand>1||!epoch||!frame||!std::isfinite(trigger)||trigger<0||trigger>1||!finite(indexTip)||!finite(palm)||
           !finite(release)||!finite(closedCentre)||!finite(openCentre)||(angularValid&&!finite(omega))) {clear();return CylinderAction::None;}
        bool acquired=false;
        if(epoch_!=epoch||owner_!=owner||hand_!=hand){clear();epoch_=epoch;owner_=owner;hand_=hand;acquired=true;}
        if(holdKey!=holdKey_){holdKey_=holdKey;acquired=true;}
        if(frame<=frame_)return CylinderAction::None;
        // R88u: display time (ns) for the lockouts; the millisecond clock when no prediction is known.
        const int64_t nowNs=prediction>0?prediction:static_cast<int64_t>(now)*1000000ll;
        if(acquired&&acquisitionLock){acquireNs_=nowNs;settleSeconds_=0;settled_=false;}
        if(std::isfinite(gunTrigger)&&gunTrigger>=.5f)triggerNs_=nowNs;
        // Sample interval from the OpenXR predicted display times (ns) when known,
        // else the millisecond clock; bounded so one long gap cannot sweep a flick.
        float dt=frame_&&now>=stamp_?static_cast<float>(now-stamp_)*.001f:0.f;
        if(prediction>0&&prediction_>0&&prediction>prediction_)dt=static_cast<float>(prediction-prediction_)*1e-9f;
        dt=dt<.004f?.004f:(dt>.04f?.04f:dt);
        prediction_=prediction;
        if(now<stamp_||(frame_&&now-stamp_>100)){triggerArmed_=flickArmed_=pushing_=false;stroke_={};clearWindow();}
        frame_=frame;stamp_=now;
        if(wasOpen_!=open){flickArmed_=pushing_=false;wasOpen_=open;clearWindow();}
        if(trigger<.28f)triggerArmed_=true;
        const bool press=triggerArmed_&&trigger>=.72f;
        if(press)triggerArmed_=false;
        if(moving){flickArmed_=pushing_=false;clearWindow();return CylinderAction::None;}
        // Flick windows (see windowRoll_): interval means are summed until they cover one 60 Hz interval; until
        // then the flick rule is not evaluated (the press and the push-close below still are, every update).
        bool flickSample=true;
        if(intervalMean){
            if(!angularValid)clearWindow();
            else {
                windowRoll_+=omega.x*dt;windowY_+=omega.y*dt;windowZ_+=omega.z*dt;windowTime_+=dt;
                if(std::isfinite(gripSpeed)&&gripSpeed>=0.f){windowLin_+=gripSpeed*dt;windowLinTime_+=dt;}
                if(windowTime_<flickWindowSeconds)flickSample=false;
                else {
                    omega={windowRoll_/windowTime_,windowY_/windowTime_,windowZ_/windowTime_};dt=windowTime_;
                    gripSpeed=windowLinTime_>0.f?windowLin_/windowLinTime_:-1.f;clearWindow();
                }
            }
        }
        // Native right-hand/socket clips: opening roll is positive gun-local
        // X, closing is negative. Require settling before either new flick.
        // 1134 headset report: aiming movements flicked the cylinder. A flick
        // is now a deliberate roll: >7 rad/s, dominant over the other axes by
        // 1.5x, on two consecutive samples, with the trigger finger mostly off.
        const bool flickReady=flickArmed_;
        int rollSign=0;
        if(flickSample){
            // R88ac: settling after the grab (windowed rates; rate neutral: seconds of display time).
            if(!settled_&&acquireNs_>=0){
                const float spin=angularValid?std::sqrt(omega.x*omega.x+omega.y*omega.y+omega.z*omega.z):1e9f;
                const bool still=spin<cylinderSettleOmega&&(!(std::isfinite(gripSpeed)&&gripSpeed>=0.f)||gripSpeed<cylinderSettleSpeed);
                settleSeconds_=still?settleSeconds_+dt:0.f;
                if(settleSeconds_>=cylinderSettleSeconds)settled_=true;
            }
            if(!angularValid)flickArmed_=false;
            else if(std::fabs(omega.x)<1.f)flickArmed_=true;
            const float offAxis=angularValid?std::sqrt(omega.y*omega.y+omega.z*omega.z):0.f;
            rollSign=!angularValid||!std::isfinite(gunTrigger)||gunTrigger>=.5f||std::fabs(omega.x)<=1.5f*offAxis?0:
                (omega.x>=cylinderFlickFloor?1:(omega.x<=-cylinderFlickFloor?-1:0));
            if(rollSign==0||rollSign!=stroke_.sign) {
                if(stroke_.samples&&!stroke_.accepted){finishStroke();finished_=stroke_;++strokes_;}
                stroke_={};stroke_.sign=rollSign;
                if(rollSign!=0){
                    // R88u: the lockouts are judged at the stroke's START (a draw swing that runs past 0.5 s stays refused).
                    stroke_.startNs=nowNs;
                    stroke_.msSinceAcquire=msSince(acquireNs_,nowNs);stroke_.msSinceAccept=msSince(acceptNs_,nowNs);
                    stroke_.msSinceTrigger=msSince(triggerNs_,nowNs);
                    if(acquireNs_>=0&&(nowNs-acquireNs_<cylinderAcquireLockNs||(!settled_&&nowNs-acquireNs_<cylinderAcquireLockMaxNs)))stroke_.lock=1;
                    else if(acceptNs_>=0&&acceptSign_==-rollSign&&nowNs-acceptNs_<cylinderReboundLockNs)stroke_.lock=2;
                }
            }
            if(rollSign!=0){
                // A point sample integrates trapezoidally from the previous one; a mean over the
                // interval (R88d) already is the interval's rotation.
                const float before=intervalMean?std::fabs(omega.x):std::fmax(0.f,static_cast<float>(rollSign)*previousRoll_);
                stroke_.peak=std::fmax(stroke_.peak,std::fabs(omega.x));stroke_.swept+=(before+std::fabs(omega.x))*.5f*dt;++stroke_.samples;
                stroke_.offSum+=std::sqrt(omega.y*omega.y+omega.z*omega.z);
                if(std::isfinite(gripSpeed)&&gripSpeed>=0.f){stroke_.linSum+=gripSpeed;++stroke_.linSamples;}
            }
            previousRoll_=angularValid?omega.x:0.f;
        }
        const bool flick=flickSample&&flickReady&&rollSign!=0&&!stroke_.accepted&&stroke_.lock==0&&
            (stroke_.samples>=2||(intervalMean&&stroke_.swept>=cylinderFlickSnapSweep))&&
            stroke_.peak>=cylinderFlickPeak&&stroke_.swept>=cylinderFlickSweep;
        const bool flickOpen=flick&&rollSign>0,flickClose=flick&&rollSign<0;
        const auto accept=[&]{flickArmed_=false;stroke_.accepted=true;acceptNs_=stroke_.startNs;acceptSign_=rollSign;
            finishStroke();finished_=stroke_;++strokes_;};
        if(!open) {
            if(flickOpen){accept();return CylinderAction::FlickOpen;}
            const auto d=subtract(indexTip,release);
            // R16: release-latch press reach from the tuning registry.
            const float reach=gripTune(GripTune::CylinderReleaseReach);
            return leftFree&&press&&dot(d,d)<=reach*reach?CylinderAction::Open:CylinderAction::None;
        }
        if(flickClose){accept();pushing_=false;return CylinderAction::FlickClosed;}
        // A displaced physical hand cannot pass through a solid cylinder to
        // satisfy the old 12mm proximity gesture. Its joined contact reaction
        // is the authority; raw palm movement remains a nonphysical fallback.
        if(physical){
            Vec3 direction=subtract(closedCentre,openCentre);
            if(!leftFree||!contactPush||!unit(direction)){pushing_=false;return CylinderAction::None;}
            if(!pushing_){pushStart_=palm;pushing_=true;return CylinderAction::None;}
            const auto motion=subtract(palm,pushStart_);
            const float inward=dot(motion,direction);
            if(inward>.012f&&inward*inward>.65f*dot(motion,motion)){
                pushing_=false;return CylinderAction::PushClosed;
            }
            return CylinderAction::None;
        }
        const Vec3 d=subtract(palm,openCentre);Vec3 direction=subtract(closedCentre,openCentre);
        if(!leftFree||dot(d,d)>.06f*.06f||!unit(direction)){pushing_=false;return CylinderAction::None;}
        if(!pushing_) {
            if(dot(d,d)<=.045f*.045f){pushStart_=palm;pushing_=true;}
            return CylinderAction::None;
        }
        if(dot(subtract(palm,pushStart_),direction)>.012f) {
            pushing_=false;flickArmed_=false;return CylinderAction::PushClosed;
        }
        return CylinderAction::None;
    }
};
}
