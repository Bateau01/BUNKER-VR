// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R37 U2 (rows 3 and 4, user report on 1421: "the pump grip releases when I move the
// controller a little" / "I can't use my support hand to move the shotgun" / a two-hand
// hold "releases when the support controller moves away"). Pure value code, no engine
// access; native_physics.cpp and native_hands.cpp apply it.
#include "two_hand_target.h"
#include "weapon_geometry.h"
#include <cmath>
#include <cstdint>
namespace bvr {
// ---- Two-hand long-gun aim (user decision 2026-11-16: the support hand FULLY steers the
// shotgun; barrel along primary grip -> support controller; the primary hand's roll kept).
// `primary` is the primary hand's target (hand frame; the gun follows it through its
// authored grip). `axisLocal` is the direction from the primary hand root to the support
// controller in the primary hand's frame, captured once when the support grip is granted
// (twoHandAimAxis), so the grant itself never turns the gun. Each later target is the
// primary target turned about its own origin by the shortest arc that lays that captured
// axis along the line to the support controller now: the support hand alone sets the barrel
// direction, the primary keeps the position and the roll about the barrel (shortest arc =
// no twist about the axis). At crossed or coincident controllers the primary alone
// determines the orientation. The transition to that pose is continuous in both
// angle and separation, so small changes in tracking cannot switch poses abruptly.
// R88ac (user on 1922: "when the controllers are closer to each other, the two-handed support/movement on the
// object is more exaggerated, like magnets"): a hand moved by s across the line turns the item by ~s/d, so close
// hands steered hardest (full steering already at 2 x minLength = 20 cm). Steering now fades in from minLength to
// fullLength (30 cm): two-hand steering is never more sensitive than with the hands 30 cm apart. Spreads of 30 cm
// and more are unchanged.
struct TwoHandAimLimits {float minLength=.10f,maxTurn=1.4f,fullLength=.30f;};
inline bool twoHandAimAxis(const Matrix& primary,Vec3 support,Vec3& axisLocal,TwoHandAimLimits limits=TwoHandAimLimits{}){
    axisLocal={};
    if(!rigidMatrix(primary)||!finite(support))return false;
    Vec3 d=subtract(support,Vec3{primary.m[3],primary.m[7],primary.m[11]});
    if(dot(d,d)<limits.minLength*limits.minLength||!unit(d))return false;
    // inverse rotation (rigid): R^T d
    axisLocal={primary.m[0]*d.x+primary.m[4]*d.y+primary.m[8]*d.z,
               primary.m[1]*d.x+primary.m[5]*d.y+primary.m[9]*d.z,
               primary.m[2]*d.x+primary.m[6]*d.y+primary.m[10]*d.z};
    return unit(axisLocal);
}
inline bool twoHandAimTarget(const Matrix& primary,Vec3 axisLocal,Vec3 support,Matrix& out,TwoHandAimLimits limits=TwoHandAimLimits{}){
    out=primary;
    if(!rigidMatrix(primary)||!finite(axisLocal)||!finite(support))return false;
    Vec3 a=rotateVector(primary,axisLocal);
    Vec3 d=subtract(support,Vec3{primary.m[3],primary.m[7],primary.m[11]});
    const float distance=std::sqrt(dot(d,d));
    if(distance<=limits.minLength||!unit(a)||!unit(d))return false;
    const float cosine=std::clamp(dot(a,d),-1.f,1.f);
    constexpr float pi=3.14159265f;
    const float angle=std::acos(cosine);
    if(angle>=pi-.001f)return false;
    // Beyond the steering range, return toward the primary pose as the hands
    // cross. At nearly coincident controllers the measured direction is noisy.
    // A vertical sweep to the floor can exceed 90 degrees with both hands
    // still on opposite ends of the item. Apply the narrower crossover
    // guard only to horizontal steering. Keep the antipodal fade continuous.
    Vec3 plane=cross(a,d);
    float polarRange=0.f;
    if(unit(plane))polarRange=1.f-plane.y*plane.y;
    const float fullTurn=limits.maxTurn+(2.617994f-limits.maxTurn)*polarRange;
    const float steering=std::min(1.f,(pi-angle)/(pi-fullTurn));
    const float separation=std::clamp((distance-limits.minLength)/std::fmax(limits.fullLength-limits.minLength,1e-3f),0.f,1.f);
    const float turn=std::min(angle,fullTurn)*steering*separation;
    if(turn<angle && angle>1e-5f){
        Vec3 tangent=subtract(d,{a.x*cosine,a.y*cosine,a.z*cosine});
        if(!unit(tangent))return false;
        const float c=std::cos(turn),s=std::sin(turn);
        d={a.x*c+tangent.x*s,a.y*c+tangent.y*s,a.z*c+tangent.z*s};
    }
    Matrix aimed=multiply(shortestArc(a,d),primary);
    aimed.m[3]=primary.m[3];aimed.m[7]=primary.m[7];aimed.m[11]=primary.m[11];
    aimed.m[12]=aimed.m[13]=aimed.m[14]=0;aimed.m[15]=1;
    if(!rigidifyNearRigid(aimed))return false;
    out=aimed;return true;
}
// ---- Held-grip squeeze dips (rows 3 and 4; 1421 headset log: 7 of 27 pump releases were
// squeeze samples below .28 while the user kept squeezing; Steam Frame raw dips to .16-.27).
// Applied only to a hand that already holds something (a gameplay hold or the pump grip):
// a sample below the release threshold (.28, HandGripEdge) counts as a release only when it
// is the 3rd consecutive new sample below it (25 ms at 120 Hz, the wrench second hand's
// 3-update rule, tool_use.hps), or at once when it is below .15 (a deliberate open). Until
// then the edge sees the threshold value (no release, no new press: the edge only presses
// above .55). Repeated passes of one input frame are not new samples.
// R37 U2 (tr-twohandprop on 1433: one update's dip to .27 was three render samples when an
// update spanned three renders, and released the chair): the dip must ALSO have lasted ~25 ms (24 ms) of
// input time (frame = the sample's display time in ns), so a dip shorter than 25 ms never
// releases at any render rate, and one of 3+ samples lasting 25 ms or more does.
class GripDipFilter {
    int64_t lastFrame_=0,firstLow_=0;unsigned low_=0;
public:
    static constexpr float release=.28f,open=.15f;static constexpr unsigned samples=3;
    static constexpr int64_t minimumNs=24000000;   // 25 ms nominal (3 intervals at 120 Hz), 1 ms rounding margin
    void reset(){lastFrame_=0;firstLow_=0;low_=0;}
    unsigned low()const{return low_;}
    float filter(int64_t frame,float squeeze){
        if(!std::isfinite(squeeze)){reset();return squeeze;}
        const bool fresh=frame!=lastFrame_;lastFrame_=frame;
        if(squeeze>=release){low_=0;firstLow_=0;return squeeze;}
        if(squeeze<open){low_=samples;return squeeze;}
        if(fresh){if(!low_)firstLow_=frame;if(low_<samples)++low_;}
        return low_>=samples&&frame-firstLow_>=minimumNs?squeeze:release;
    }
};
}
