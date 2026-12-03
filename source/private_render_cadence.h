// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R37 U0 (TEST HARNESS ONLY; private synthetic-source sessions, never a headset
// or production path). Why: the synthetic session drew one frame per 60 Hz
// update and its controller pose changed only at each update, while the
// headset draws two frames per update (120 Hz) and samples the controller at
// each frame's predicted display time (R37 log: "Display latch: applied=8866
// carried=4086"). Every "drawn at the update's pose" lag was invisible to the
// fixtures. This header holds the pure parts of the cadence mode:
//  - SyntheticPoseTrack: the history's per-update pose targets become one
//    continuous controller trajectory, evaluated per paced render by linear /
//    world-axis angular interpolation from the pose last shown to the newest
//    target over one update's renders (debug pass 1: no extrapolation).
//  - RenderCadencePacer: the render slot grid (period = update period / N) a
//    paced render waits for, as xrWaitFrame paces a headset.
// Units: metres, seconds, radians; positions and rotations are in the synthetic
// tracking space (identity world). Quaternions are (x,y,z,w); a world-space
// turn d is applied as d*q.
#include "vr_math.h"
#include <cmath>
#include <cstdint>
namespace bvr {
namespace cadence {
inline Quat multiply(Quat a,Quat b){
    return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
            a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
inline bool normalized(Quat q,Quat& out){
    const double n=double(q.x)*q.x+double(q.y)*q.y+double(q.z)*q.z+double(q.w)*q.w;
    if(!std::isfinite(n)||n<1e-12)return false;
    const float s=float(1/std::sqrt(n));out={q.x*s,q.y*s,q.z*s,q.w*s};return true;
}
}
struct SyntheticPoseSample {
    double time=0;          // when the history published it (seconds, monotonic clock)
    Vec3 position[3]{};     // 0 head, 1 left controller, 2 right controller
    Quat rotation[3]{};
    bool rotationSet[3]{};  // false: the history never oriented it (identity, no angular motion)
};
struct SyntheticPoseState {
    Vec3 position[3]{};Quat rotation[3]{};
    Vec3 linear[3]{};Vec3 angular[3]{};   // m/s and rad/s (world axis) of the trajectory
    double behind=0;                      // seconds the shown pose trails the newest sample
};
// R37 debug pass 1 (r37a on 1422: jerk windows measured 13.6 m/s and 197 mm physical lag
// for a 3.6 m/s design): the first version EXTRAPOLATED the newest update's velocity up to
// two updates past the newest sample. At every abrupt stop or reversal of a history (the
// 12 cm jerks) the pose ran on by up to 12 cm, then snapped back on the next publication:
// controller speeds 2-4x the design and lag spikes no headset shows (R37 headset: peak hand
// speed ~5 m/s, physical lag median 39 mm, p90 106 mm). A headset's pose at a display time
// is the real hand there; it never overshoots a stop by a whole update.
// Now each new publication starts a SEGMENT from the pose last shown (at the time it was shown)
// to the new target, timed on the render display clock: it ends one update after the previous
// segment's end (the targets' own spacing), kept between one render and one update from now.
// Render i of an update therefore shows i/N of the step at a steady speed; a missed or extra
// render (update/render phase jitter) neither compresses nor stretches the motion; the target
// is never passed (later renders hold it). Speeds are the history's own (|target step| per
// update), the path is continuous, and the controller trails the history's target by at most
// one update (as a runtime's latency), never ahead of it.
class SyntheticPoseTrack {
public:
    static constexpr double nominalInterval=1.0/60.0;   // default history publication interval
    // A step faster than this is a history relocation (setup teleport), not hand
    // motion: never interpolated (headset peak hand speeds in R37: 1-6 m/s).
    static constexpr float maxLinearSpeed=8.f;
    static constexpr float maxAngularSpeed=40.f;
    void reset(){count_=0;shownValid_=false;endValid_=false;}
    unsigned count()const{return count_;}
    const SyntheticPoseSample& newest()const{return current_;}
    // `now`: the display time of the render taking this sample (seconds); `period`: the
    // render slot (update interval / renders per update).
    // `updates`: how many history publications this sample stands for (more than one when two
    // updates ran between two renders: their motion still takes that many update intervals).
    void push(const SyntheticPoseSample& sample,double now,double period,unsigned updates=1,
              double publicationInterval=nominalInterval){
        if(!std::isfinite(publicationInterval)||publicationInterval<=0)return;
        const bool had=count_>0;const SyntheticPoseSample previous=current_;
        current_=sample;if(count_<2)++count_;
        for(unsigned i=0;i<3;++i){start_[i]=end_[i]=sample.position[i];startRotation_[i]=sample.rotation[i];moving_[i]=false;turning_[i]=false;}
        const double slot=std::isfinite(period)&&period>0?std::fmin(period,publicationInterval):publicationInterval;
        const double span=publicationInterval*double(updates<1?1:(updates>3?3:updates));
        const double wanted=endValid_?endTime_+span:now+slot;
        endTime_=std::fmin(std::fmax(wanted,now+slot),now+span);
        startTime_=shownValid_?std::fmin(shownTime_,endTime_-slot):endTime_-publicationInterval;
        endValid_=std::isfinite(endTime_);
        if(!had||!shownValid_)return;
        // A gap of more than three updates is a pause in the history: no motion across it.
        const double interval=sample.time-previous.time;
        if(!std::isfinite(interval)||interval<0)return;
        if(std::round(interval/publicationInterval)>3)return;
        for(unsigned i=0;i<3;++i){
            const Vec3 a=shown_.position[i],b=sample.position[i];
            const Vec3 d{b.x-a.x,b.y-a.y,b.z-a.z};
            const float speed=float(std::sqrt(double(d.x)*d.x+double(d.y)*d.y+double(d.z)*d.z)/span);
            if(finite(d)&&speed<=maxLinearSpeed){start_[i]=a;moving_[i]=speed>0;}
            if(!previous.rotationSet[i]||!sample.rotationSet[i])continue;
            Quat p,q;
            if(!cadence::normalized(shown_.rotation[i],p)||!cadence::normalized(sample.rotation[i],q))continue;
            // d = q * conj(p): the world-space turn of this segment (shortest).
            Quat t=cadence::multiply(q,Quat{-p.x,-p.y,-p.z,p.w});
            if(t.w<0)t={-t.x,-t.y,-t.z,-t.w};
            const double sine=std::sqrt(double(t.x)*t.x+double(t.y)*t.y+double(t.z)*t.z);
            if(sine<1e-9)continue;
            const double angle=2*std::atan2(sine,double(t.w)),rate=angle/span;
            if(!std::isfinite(rate)||rate>maxAngularSpeed)continue;
            axis_[i]={float(t.x/sine),float(t.y/sine),float(t.z/sine)};angle_[i]=angle;
            startRotation_[i]=p;turning_[i]=true;
        }
    }
    // The pose at display time t. `shown`: a paced render shows it (the next segment starts
    // from it).
    bool evaluate(double t,SyntheticPoseState& out,bool shown){
        out=SyntheticPoseState{};
        if(!count_||!std::isfinite(t))return false;
        const double span=endTime_-startTime_;
        const double s=span>1e-9?std::fmin(1.0,std::fmax(0.0,(t-startTime_)/span)):1.0;
        out.behind=std::fmax(0.0,endTime_-t);
        for(unsigned i=0;i<3;++i){
            const Vec3 a=start_[i],b=end_[i];
            out.position[i]={float(a.x+(b.x-a.x)*s),float(a.y+(b.y-a.y)*s),float(a.z+(b.z-a.z)*s)};
            if(moving_[i]&&s<1&&span>1e-9)out.linear[i]={float((b.x-a.x)/span),float((b.y-a.y)/span),float((b.z-a.z)/span)};
            out.rotation[i]=current_.rotation[i];
            if(!turning_[i])continue;
            const double half=angle_[i]*s*.5,sine=std::sin(half);
            const Quat turn{float(axis_[i].x*sine),float(axis_[i].y*sine),float(axis_[i].z*sine),float(std::cos(half))};
            Quat r;if(cadence::normalized(cadence::multiply(turn,startRotation_[i]),r))out.rotation[i]=r;
            if(s<1&&span>1e-9){const double rate=angle_[i]/span;out.angular[i]={float(axis_[i].x*rate),float(axis_[i].y*rate),float(axis_[i].z*rate)};}
        }
        if(shown){shown_=out;shownTime_=t;shownValid_=true;}
        return true;
    }
private:
    SyntheticPoseSample current_{};unsigned count_=0;
    Vec3 start_[3]{},end_[3]{},axis_[3]{};Quat startRotation_[3]{};double angle_[3]{};bool moving_[3]{},turning_[3]{};
    SyntheticPoseState shown_{};double shownTime_=0,startTime_=0,endTime_=0;bool shownValid_=false,endValid_=false;
};
// The paced render slots: a grid of `period` seconds started at the first
// render. Each render takes the first slot at or after `now` that is later than
// the previous render's slot, so two renders never share a slot and a late
// render skips the missed slots (as a compositor's vsync grid).
class RenderCadencePacer {
public:
    void configure(double period){period_=period>0&&std::isfinite(period)?period:0;started_=false;}
    double period()const{return period_;}
    bool active()const{return period_>0;}
    double next(double now,bool runWhenLate=false){
        if(!active()||!std::isfinite(now))return now;
        if(!started_){started_=true;origin_=now;last_=now;return now;}
        // Timing control for private performance replays. When processing
        // has used the entire period, start immediately and rebase the grid.
        // Subsequent renders still cannot run in a catch-up burst.
        if(runWhenLate && now>last_+period_){origin_=last_=now;return now;}
        double slot=origin_+std::ceil((now-origin_)/period_-1e-9)*period_;
        if(slot<last_+period_*.5)slot=last_+period_;
        last_=slot;return slot;
    }
private:
    double period_=0,origin_=0,last_=0;bool started_=false;
};
// Private source sessions only (implemented in script_bridge.cpp). Renders per
// native update requested by BUNKER_VR_PRIVATE_RENDER_CADENCE=1..4 in an
// isolated background synthetic-source test (0 = off: the old behaviour).
unsigned privateRenderCadence();
struct PrivateCadenceRates {unsigned physics=60,operatorHz=60,displayHz=0;};
PrivateCadenceRates privateCadenceRates();
double privateCadenceClock();
// The paced pre-render sample: the synthetic controller is evaluated at this
// render's predicted display time (seconds on privateCadenceClock).
void beginPrivateCadenceRender(double displayTime);
void endPrivateCadenceRender();
}
