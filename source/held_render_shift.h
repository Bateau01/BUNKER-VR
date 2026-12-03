// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include "weapon_geometry.h"
#include <algorithm>
#include <cmath>
namespace bvr {
// R23b held-item render lag (user: held items "keep lerping with my hand
// movements"; measured on 1261: 0.1 mm still, 25-30 mm average / 78 mm peak
// behind the tracked hand at ~2 m/s). A held body is seated onto the hand
// request (or, for an authored gun grip, the physical hand) of the PREVIOUS
// input sample, and the displayed hand is derived from that body, so both
// trail the controller by one sample. For one render the held parts are drawn
// moved by the rigid world correction C = tracked * visual^-1, which puts the
// derived hand exactly on this render's tracked hand. Physics is untouched.
//
// R27 (audit of the user's 1269 headset log): the "tracked" pose given to this
// correction was the PHYSICAL hand body (a servo chasing the previous render's
// controller pose), captured after the presenter had replaced the controller
// pose with it. The item was drawn on the lagging physical hand, and the
// residual was measured against that same pose (zero by construction). In the
// session the held body trailed by 22 mm median / 165 mm p90 and the 10 cm
// limit refused the correction exactly when the lag was largest. `tracked` is
// now this render's controller pose; the limit is the distance beyond which a
// held item is taken as held back by the world rather than lagging, and the
// caller sweeps the path (heldRenderSweepSteps) so a correction never carries
// an item through thin geometry.
struct HeldRenderLimits {float distance=.30f,angle=1.2f,minimum=.0002f;};
enum class HeldRenderVerdict {Apply,Aligned,Beyond,Invalid};
inline HeldRenderVerdict heldRenderCorrectionVerdict(const Matrix& visual,const Matrix& tracked,const HeldRenderLimits& limits,
                                                     Matrix& correction,float* distance=nullptr) {
    if(!rigidMatrix(visual)||!rigidMatrix(tracked))return HeldRenderVerdict::Invalid;
    const Matrix c=multiply(tracked,inverseRigid(visual));
    if(!rigidMatrix(c))return HeldRenderVerdict::Invalid;
    const float angle=std::acos(std::clamp((c.m[0]+c.m[5]+c.m[10]-1.f)*.5f,-1.f,1.f));
    // Distance the derived hand moves (C's own translation also carries the
    // lever arm of its rotation about the world origin, so it is not used).
    const float hx=tracked.m[3]-visual.m[3],hy=tracked.m[7]-visual.m[7],hz=tracked.m[11]-visual.m[11];
    const float handDistance=std::sqrt(hx*hx+hy*hy+hz*hz);
    if(!std::isfinite(handDistance)||!std::isfinite(angle))return HeldRenderVerdict::Invalid;
    if(distance)*distance=handDistance;
    if(handDistance>limits.distance||angle>limits.angle)return HeldRenderVerdict::Beyond;
    if(handDistance<limits.minimum&&angle<limits.minimum)return HeldRenderVerdict::Aligned;
    correction=c;return HeldRenderVerdict::Apply;
}
// False when no correction is needed (below `minimum`) or allowed (beyond the
// limits: a held item kept back that far is blocked, not lagging).
inline bool heldRenderCorrection(const Matrix& visual,const Matrix& tracked,const HeldRenderLimits& limits,Matrix& correction) {
    return heldRenderCorrectionVerdict(visual,tracked,limits,correction)==HeldRenderVerdict::Apply;
}
// The last visible hand offset belongs to its controller sample. Carry it with
// the current controller, then close at most 5 mm of the remaining gap.
inline bool resumeHeldRenderPosition(const Matrix& previousHand,const Matrix& previousController,
                                     const Matrix& tracked,float maxStep,Matrix& out) {
    if(!rigidMatrix(previousHand)||!rigidMatrix(previousController)||!rigidMatrix(tracked))return false;
    const Vec3 worldOffset{previousHand.m[3]-previousController.m[3],previousHand.m[7]-previousController.m[7],
                           previousHand.m[11]-previousController.m[11]};
    const float gap=std::sqrt(dot(worldOffset,worldOffset));
    if(gap<=maxStep)return false;
    const Vec3 offset=rotateVector(multiply(tracked,inverseRigid(previousController)),worldOffset);
    const float keep=1.f-maxStep/gap;
    out=tracked;
    out.m[3]+=offset.x*keep;out.m[7]+=offset.y*keep;out.m[11]+=offset.z*keep;
    return true;
}
// A previously shown loose round may lose its clear render path during a
// lift. Offer one short step toward the physical pose. The caller must
// check the resulting item pose against the live static world again.
inline bool retreatHeldRenderPosition(const Matrix& previousHand,const Matrix& physical,
                                      float maxStep,Matrix& out) {
    if(!rigidMatrix(previousHand)||!rigidMatrix(physical)||!(maxStep>0.f))return false;
    const Vec3 delta{physical.m[3]-previousHand.m[3],physical.m[7]-previousHand.m[7],
                     physical.m[11]-previousHand.m[11]};
    const float distance=std::sqrt(dot(delta,delta));
    if(distance<=maxStep)return false;
    const float fraction=maxStep/distance;
    out=physical;
    out.m[3]=previousHand.m[3]+fraction*delta.x;
    out.m[7]=previousHand.m[7]+fraction*delta.y;
    out.m[11]=previousHand.m[11]+fraction*delta.z;
    return true;
}
// Intermediate poses, spaced by at most 6 cm or 30 degrees while within the
// caller's sweep bounds. The endpoint is always tested separately.
inline unsigned heldRenderSweepSteps(float handDistance,float turnRadians=0.f) {
    if(!std::isfinite(handDistance)||!std::isfinite(turnRadians))return 0;
    constexpr float thirtyDegrees=.523598776f;
    const float intervals=std::max(handDistance/.06f,turnRadians/thirtyDegrees);
    if(intervals<=1.f)return 0;
    return static_cast<unsigned>(std::ceil(std::min(intervals,6.f)))-1u;
}
}
