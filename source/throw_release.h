// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Release (throw) velocity, ported from SOMA VR 1.1.1-S26JL H31/H32/H5755DZ
// (source/s26n.c:16772-16850, h31_release_velocity and its histories).
// User decision F-11 (2026-11-09): a throw follows the controller's real
// release velocity, measured correctly; no fixed boost.
//
// Three per-hand histories:
//  - target: velocity of the tracked hand target (SOMA records the held body's
//    grip target per physics step; Bunker records the tracked grip per
//    accepted controller sample, clamped as SOMA does: 8 m/s, 20 rad/s);
//  - runtime: the OpenXR space velocities of the last 12 samples;
//  - tracked positions (raw tracking space, display time, held flag) of the
//    last 16 samples, for the held-grip finite-difference peak.
// Selection (each of linear and angular separately):
//  - runtime history peak (aligned samples >=35%/30% of the peak, weighted
//    (0.15+m^2)/(1+0.22 age) resp. (0.10+m^2)/(1+0.22 age)): if it exceeds the
//    current sample by >15%, 0.88 hist + 0.12 now; else 0.68 now + 0.32 hist;
//    else now; else the target history;
//  - linear only: a held finite-difference peak >0.45 m/s, >1.10x the chosen
//    speed and direction dot >0.15 gives 0.88 fd + 0.12 chosen;
//  - then omega x r once (r from the controller origin to the released point);
//  - clamp to the linear and angular caps.
// All outputs are world-space metres/second and radians/second. Tracking
// deltas are rotated into the world with the current origin rotation only.
#include "weapon_geometry.h"
#include <cstdint>
#include <cmath>
namespace bvr {
// User decision 2026-11-28 ("Count as throw"): a hand release whose world
// linear velocity reaches the slowest launch a native throw can produce marks
// the body thrown by the player (iPhysicsBody +0x2b1, setter 14069ad10 Steam;
// identical "mov [rcx+2b1],dl; ret" accessor in the Epic image), so AI and
// impact sounds treat it exactly as a native throw. Newton AddImpulse is a
// point velocity change, so native launch speeds are mass independent:
//  - grab throw (Utility_Throw.hps:57-61,86-93): Grab_ThrowImpulse x 1.0
//    (mass >= 3; 1.5 below) x power 1.2..1.6; the lowest authored
//    Grab_ThrowImpulse is 2 (scatter rocks, ab_debris_brick03, seasack; all
//    mass >= 3; entities/*.ent), so 2 x 1.0 x 1.2 = 2.4 m/s;
//  - inventory throwables (PlayerState_UsingThrowable.hps ThrowProp): forward
//    max(expo x 15, 5) m/s, so never below 5 m/s.
// Natively the engine clears the flag after the body's next processed contact
// pair (cPhysicsWorldNewton::Update SolveContacts, 1403973c0 after the impact
// sound copied it), so setting it once at release matches native lifetime.
constexpr float nativeMinimumThrowSpeed=2.4f;
inline bool releaseCountsAsThrow(const Vec3& v){
    const float s=v.x*v.x+v.y*v.y+v.z*v.z;
    return std::isfinite(s)&&s>=nativeMinimumThrowSpeed*nativeMinimumThrowSpeed;
}
struct ThrowReport {
    bool runtimeLinear=false,runtimeAngular=false,peakUsed=false,finiteDifference=false,targetUsed=false;
    float before=0,finiteSpeed=0;
};
class ThrowHistory {
public:
    static constexpr unsigned TargetSize=6,RuntimeSize=12,PositionSize=16;
    void clear(){*this=ThrowHistory{};}
    // One accepted controller sample. velocity/angular are tracking-space
    // (unrotated) runtime velocities, null when the runtime did not report
    // them; grip is the raw tracking-space controller pose.
    void record(const Vec3* velocity,const Vec3* angular,const Matrix& grip,int64_t displayTime,bool held){
        uint8_t flags=0;
        const unsigned k=runtimeHead%RuntimeSize;
        if(velocity&&finite(*velocity)){runtimeV[k]=*velocity;flags|=1;}else runtimeV[k]={};
        if(angular&&finite(*angular)){runtimeW[k]=*angular;flags|=2;}else runtimeW[k]={};
        if(flags){runtimeFlags[k]=flags;runtimeHead=(k+1)%RuntimeSize;if(runtimeCount<RuntimeSize)++runtimeCount;}
        if(!rigidMatrix(grip)||displayTime<=0)return;
        const Vec3 position{grip.m[3],grip.m[7],grip.m[11]};
        // Target history: the tracked grip's rate between consecutive samples
        // (SOMA h26_prepare_lock_slot: clamped to 8 m/s and 20 rad/s).
        if(positionCount&&rigidMatrix(lastGrip)){
            const unsigned last=(positionHead+PositionSize-1)%PositionSize;
            const int64_t dtN=displayTime-times[last];
            if(dtN>500000&&dtN<200000000){
                const float dt=float(double(dtN)*1e-9);
                Vec3 v{(position.x-positions[last].x)/dt,(position.y-positions[last].y)/dt,(position.z-positions[last].z)/dt};
                clampLength(v,8.f);
                // h26_rotation_delta: half the summed cross products of the
                // corresponding axes (columns) approximates the rotation vector.
                Vec3 w{};
                for(unsigned axis=0;axis<3;++axis){
                    const Vec3 a{lastGrip.m[axis],lastGrip.m[4+axis],lastGrip.m[8+axis]},b{grip.m[axis],grip.m[4+axis],grip.m[8+axis]};
                    const Vec3 c=cross(a,b);w={w.x+c.x*.5f,w.y+c.y*.5f,w.z+c.z*.5f};
                }
                w={w.x/dt,w.y/dt,w.z/dt};clampLength(w,20.f);
                const unsigned t=targetHead%TargetSize;
                targetV[t]=v;targetW[t]=w;targetHead=(t+1)%TargetSize;if(targetCount<TargetSize)++targetCount;
            }
        }
        const unsigned p=positionHead%PositionSize;
        positions[p]=position;times[p]=displayTime;heldFlags[p]=held;
        positionHead=(p+1)%PositionSize;if(positionCount<PositionSize)++positionCount;
        lastGrip=grip;
    }
    // R22 (user decision 2026-11-12: "implement how Alyx handles throws";
    // supersedes F-11's "no fixed boost"). Half-Life: Alyx server.dll, read in
    // Ghidra (audit/alyx-throw-body-R22.md):
    //  - CHandUseController::AttachmentThink_UseHeldObject (180d53250) takes
    //    the hand's throw velocity (180c1d160), multiplies it by
    //    vr_throw_velocity_scale = 1.6 and releases the object with it
    //    (teleport with velocity; no angular velocity passed, no omega x r).
    //  - 180c1d160, vr_throw_velocity_type = 0: when the hand's VR skeleton is
    //    active (m_bVrSkeletonActive, the normal SteamVR case) the velocity is
    //    the controller pose velocity of the newest history sample; otherwise
    //    the position history (180c1daa0/180c1df70): finite differences of
    //    consecutive samples (each clamped to 2000 in/s = 50.8 m/s), the 3
    //    newest left out (vr_handinfo_history_ignore_size), direction = the
    //    normalised sum of the remaining unit directions, speed = their peak.
    //  - History (CHandDataHistory::Update 180c1d2d0): ignore + size = 3 + 5 =
    //    8 samples, one per server tick; the tick is locked to the display
    //    rate (gameinfo.gi TickRateLockedToDisplayRate 1); all-zero samples
    //    are rejected.
    // Bunker mapping: the OpenXR runtime velocity stands for the skeleton-
    // active pose velocity; an exactly zero runtime velocity is treated as no
    // data (Alyx rejects zeroed samples; synthetic input publishes zeros), so
    // the position method applies. Angular: Alyx leaves the object's own spin
    // (it was physically driven by the hand); Bunker's exactly seated items
    // carry none, so the runtime angular velocity x vr_throw_ang_scale (1.0)
    // stands for it. The caps are Bunker parity limits (native throw range),
    // not part of Alyx's estimate.
    static constexpr float alyxVelocityScale=1.6f,alyxAngularScale=1.f,alyxDifferenceCap=50.8f;
    static constexpr unsigned alyxHistorySize=5,alyxIgnoreSize=3;
    // nowV/nowW: the current runtime sample (tracking space), if valid.
    // origin: current tracking->world transform (rotation used only).
    // offset: world vector from the controller origin to the released point
    // (unused: Alyx adds no omega x r).
    bool release(const Vec3* nowV,const Vec3* nowW,const Matrix& origin,const Vec3& offset,
                 float linearCap,float angularCap,Vec3& rv,Vec3& rw,ThrowReport* report=nullptr)const{
        rv={};rw={};ThrowReport local;ThrowReport& r=report?*report:local;r=ThrowReport{};
        if(!rigidMatrix(origin)||!finite(offset)||!(linearCap>0)||!(angularCap>0))return false;
        const bool runtimeV=nowV&&finite(*nowV)&&(nowV->x!=0||nowV->y!=0||nowV->z!=0);
        bool any=false;
        if(runtimeV){rv=rotate(origin,*nowV);r.runtimeLinear=any=true;}
        else {
            Vec3 fd{};
            if(alyxPositionVelocity(origin,fd)){rv=fd;r.finiteDifference=any=true;r.finiteSpeed=length(fd);}
            else if(positionCount)any=true; // a still or too-short history: zero velocity
        }
        r.before=length(rv);
        rv={rv.x*alyxVelocityScale,rv.y*alyxVelocityScale,rv.z*alyxVelocityScale};
        if(nowW&&finite(*nowW)){
            const Vec3 w=rotate(origin,*nowW);rw={w.x*alyxAngularScale,w.y*alyxAngularScale,w.z*alyxAngularScale};
            r.runtimeAngular=any=true;
        }
        if(!any)return false;
        clampLength(rv,linearCap);clampLength(rw,angularCap);
        return finite(rv)&&finite(rw);
    }
    unsigned samples()const{return runtimeCount;}
private:
    Vec3 targetV[TargetSize]{},targetW[TargetSize]{};unsigned targetHead=0,targetCount=0;
    Vec3 runtimeV[RuntimeSize]{},runtimeW[RuntimeSize]{};uint8_t runtimeFlags[RuntimeSize]{};unsigned runtimeHead=0,runtimeCount=0;
    Vec3 positions[PositionSize]{};int64_t times[PositionSize]{};bool heldFlags[PositionSize]{};unsigned positionHead=0,positionCount=0;
    Matrix lastGrip{};
    static float length(const Vec3& v){return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);}
    static Vec3 mix(const Vec3& a,const Vec3& b,float wa,float wb){return {a.x*wa+b.x*wb,a.y*wa+b.y*wb,a.z*wa+b.z*wb};}
    static void clampLength(Vec3& v,float cap){const float m=length(v);if(m>cap&&m>1e-6f){const float q=cap/m;v={v.x*q,v.y*q,v.z*q};}}
    static Vec3 rotate(const Matrix& m,const Vec3& v){
        return {m.m[0]*v.x+m.m[1]*v.y+m.m[2]*v.z,m.m[4]*v.x+m.m[5]*v.y+m.m[6]*v.z,m.m[8]*v.x+m.m[9]*v.y+m.m[10]*v.z};
    }
    // Alyx 180c1daa0 + 180c1df70 on the newest ignore+size (8) samples, oldest
    // first: per-step finite differences (each clamped to 50.8 m/s), the
    // newest 3 left out; with no more than 3 differences, the oldest alone.
    bool alyxPositionVelocity(const Matrix& origin,Vec3& out)const{
        out={};
        const unsigned n=positionCount<alyxHistorySize+alyxIgnoreSize?positionCount:alyxHistorySize+alyxIgnoreSize;
        if(n<2)return false;
        Vec3 diffs[alyxHistorySize+alyxIgnoreSize];unsigned count=0;
        for(unsigned i=1;i<n;++i){
            const unsigned older=(positionHead+PositionSize-n+i-1)%PositionSize,newer=(positionHead+PositionSize-n+i)%PositionSize;
            const int64_t dtN=times[newer]-times[older];if(dtN<=0)continue;
            const float dt=float(double(dtN)*1e-9);
            Vec3 v=rotate(origin,{(positions[newer].x-positions[older].x)/dt,(positions[newer].y-positions[older].y)/dt,(positions[newer].z-positions[older].z)/dt});
            if(!finite(v))continue;
            clampLength(v,alyxDifferenceCap);diffs[count++]=v;
        }
        if(!count)return false;
        if(count<=alyxIgnoreSize){out=diffs[0];return length(out)>0;}
        const unsigned used=count-alyxIgnoreSize;Vec3 direction{};float peak=0;
        for(unsigned i=0;i<used;++i){
            const float m=length(diffs[i]);if(m>peak)peak=m;
            if(m>1e-6f)direction={direction.x+diffs[i].x/m,direction.y+diffs[i].y/m,direction.z+diffs[i].z/m};
        }
        const float dm=length(direction);if(dm<1e-6f||peak<=0)return false;
        out={direction.x/dm*peak,direction.y/dm*peak,direction.z/dm*peak};return true;
    }
};
}
