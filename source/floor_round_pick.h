// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R37 debug pass 2c, row 19 (user on 1421: "ejected live shells on the floor can't be gripped";
// tr-pumpejectfloor 1455/1459: a standing player reaching palm-down pushes the controller under
// the floor, the floor holds the physical hand 10-15 cm above it, and the pinch closes 7.6-9.2 cm
// short of the shell). Decision (same rule as the wrench, 2026-11-16): when the physical hand is
// held up by the world at a fresh press, the loose round under the CONTROLLER-projected pinch is
// selected (the pinch where the controller would put it, pushed back out of the surfaces the hand
// rests on), not the round the physical fingers happen to touch. The nearest round to that point
// wins (one shell among several: the wrong-shell case).
//
// Pure geometry: the caller supplies world points; nothing here reads the engine.
#include "vr_math.h"
#include <cstdint>
namespace bvr {
struct FloorSurface {Vec3 point{},normal{};};   // a surface the hand rests on; normal toward the hand
namespace floor_round_pick {
inline float dot3(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 sub3(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
// The physical hand counts as held up by the world when it rests on a surface and is at least
// `minGap` from where its controller target would put it.
constexpr float minGap=.03f;
// A round is "under the pinch" when its centre is within this of the clamped point (the 6.5 cm
// shotgun shell's half length 3.3 cm plus 2.7 cm for the pinch landing beside it).
constexpr float radius=.06f;
// A lightly resting hand aims with its physical fingers. Allow a pinch near
// the end of a shell, without extending the deeper controller projection.
constexpr float restingRadius=.038f;
// R87 (user on 1783 "sometimes it takes multiple grabs"; log 30940: 8 of 16 presses refused with the
// open pinch 20-50 mm ABOVE a bullet lying on the floor, nearestMm 40.6-69.2 measured in 3D to the
// body origin, which is one END of the round). A lightly resting hand is judged by the distance
// ALONG the shelf to the round's centre, with the open pinch allowed this far above that centre.
constexpr float restingHeight=.06f;
// The press is bound to the *next* Newton step. A 50 ms contact can span
// six steps at 120 Hz, plus that dispatch step. Wall time also bounds the
// receipt across pauses and a lower simulation rate.
// R88j follow-up (rate parity, open risk from R88i "120 Hz grab of a genuinely sliding pickup"): the step bound
// for every other pickup was a fixed 4 steps. At 60 Hz that is the dispatch step plus three 16.7 ms
// intervals = 50 ms, the same as the wall bound; at 120 Hz it was 3 x 8.3 = 25 ms, so a press that
// followed the last ready contact of a sliding/rolling grenade, bottle or ammo box by 25-50 ms was
// refused at 120 Hz only. The bound is now those three 60 Hz intervals in real time: exactly 4 steps
// at 60 Hz (unchanged), 7 at 120 Hz. `stepSeconds` is the hand lease's last outer step
// (HandBodyLease::lastOuterStepSeconds, as the valve-rim window rimSteps); unknown or implausible
// values keep the 4-step bound. Live rounds keep their 7-step bound (never stricter than the others).
// The 50 ms wall bound is unchanged at every rate.
inline uint64_t readyContactSteps(bool liveRound,float stepSeconds){
    uint64_t steps=4;
    if(std::isfinite(stepSeconds)&&stepSeconds>.001f&&stepSeconds<.05f){
        const uint64_t scaled=1+uint64_t((3.f/60.f)/stepSeconds+.5f);
        if(scaled>steps)steps=scaled;
    }
    return liveRound&&steps<7?7:steps;
}
inline bool freshReadyContact(uint64_t readyStep,uint64_t pressStep,uint64_t readyTime,uint64_t now,bool liveRound,
                              float stepSeconds){
    return readyStep && pressStep>=readyStep && pressStep-readyStep<=readyContactSteps(liveRound,stepSeconds) &&
        now>=readyTime && now-readyTime<=50;
}
}
// Orients `normal` toward `hand` and normalises it; false for a degenerate normal.
inline bool orientSurfaceNormal(FloorSurface& s,Vec3 hand){
    using namespace floor_round_pick;
    const float n=std::sqrt(dot3(s.normal,s.normal));
    if(!std::isfinite(n)||n<1e-4f)return false;
    s.normal={s.normal.x/n,s.normal.y/n,s.normal.z/n};
    if(dot3(sub3(hand,s.point),s.normal)<0)s.normal={-s.normal.x,-s.normal.y,-s.normal.z};
    return true;
}
// The controller pinch pushed out of every surface it lies behind (two passes for a corner).
// `behind` reports how far the deepest surface had it (0 when it was already in front).
inline Vec3 clampToSurfaces(Vec3 p,const FloorSurface* surfaces,unsigned count,float* behind=nullptr){
    using namespace floor_round_pick;
    float deepest=0;
    for(unsigned pass=0;pass<2;++pass)for(unsigned i=0;i<count;++i){
        const float d=dot3(sub3(p,surfaces[i].point),surfaces[i].normal);
        if(d<0){if(-d>deepest)deepest=-d;p={p.x-surfaces[i].normal.x*d,p.y-surfaces[i].normal.y*d,p.z-surfaces[i].normal.z*d};}
    }
    if(behind)*behind=deepest;
    return p;
}
// A loose shell can support the hand. Its curved surface must not move
// the controller's selection sideways toward a neighboring pickup.
class FloorSupport {
public:
    void add(FloorSurface contact,Vec3 hand,bool fixed) {
        if(!finite(contact.point)||!orientSurfaceNormal(contact,hand))return;
        if(fixed) {
            if(fixedCount<8) fixedSurfaces[fixedCount++]=contact;
        } else if(contact.normal.y>=.25f) {
            if(!looseCount||contact.point.y>looseHeight)looseHeight=contact.point.y;
            ++looseCount;
        }
    }
    Vec3 project(Vec3 point,float* behind=nullptr)const{
        if(fixedCount)return clampToSurfaces(point,fixedSurfaces,fixedCount,behind);
        if(behind)*behind=looseCount?std::fmax(0.f,looseHeight-point.y):0.f;
        if(looseCount)point.y=std::fmax(point.y,looseHeight);
        return point;
    }
    Vec3 normal()const{return fixedCount?fixedSurfaces[0].normal:Vec3{0,1,0};}
    unsigned fixedContactCount()const{return fixedCount;}
    unsigned looseContactCount()const{return looseCount;}
    bool supportsRestingRound(Vec3 centre)const {
        bool aboveShelf=false;
        for(unsigned i=0;i<fixedCount;++i){
            const auto& plane=fixedSurfaces[i];
            const float height=floor_round_pick::dot3(floor_round_pick::sub3(centre,plane.point),plane.normal);
            if(height<-.002f)return false; // opposite side of a touched floor or divider
            if(plane.normal.y>.5f && height<=floor_round_pick::restingRadius)aboveShelf=true;
        }
        return aboveShelf;
    }
    // The first touched floor-like (upward) fixed surface: the shelf a resting round lies on.
    bool shelfNormal(Vec3& n)const{
        for(unsigned i=0;i<fixedCount;++i)if(fixedSurfaces[i].normal.y>.5f){n=fixedSurfaces[i].normal;return true;}
        return false;
    }
private:
    FloorSurface fixedSurfaces[8]{};
    unsigned fixedCount=0,looseCount=0;
    float looseHeight=0;
};

// Capture the free hand's actual aiming pinch before the closing gesture
// changes its fingers. The target follows the current controller transform.
// The captured value grants no touch or press and dies with the input lease.
class FloorGripAim {
public:
    bool captured(uint64_t hand,uint64_t input,uint32_t resets,uint64_t sample) const {
        return time_&&hand==hand_&&input==input_&&resets==resets_&&sample==time_;
    }
    void remember(uint64_t hand,uint64_t input,uint32_t resets,uint64_t sample,Vec3 point) {
        if(!hand||!input||!sample||!finite(point))return;
        hand_=hand;input_=input;resets_=resets;time_=sample;point_=point;
    }
    bool current(uint64_t hand,uint64_t input,uint32_t resets,uint64_t sample,Vec3& point)const {
        if(!time_||hand!=hand_||input!=input_||resets!=resets_||sample<time_||sample-time_>200)return false;
        point=point_;
        return true;
    }
private:
    uint64_t hand_=0,input_=0,time_=0;
    uint32_t resets_=0;
    Vec3 point_{};
};

// A closing hand can lose one solver contact update while its controller
// is still pressing below the same supporting surface. Remember only that
// surface's values and expire them when the approach or hand changes.
class FloorSupportMemory {
public:
    void remember(uint64_t hand,uint64_t step,Vec3 target,const FloorSupport& support) {
        hand_=hand;step_=step;target_=target;support_=support;
    }
    bool current(uint64_t hand,uint64_t step,Vec3 target,FloorSupport& support)const {
        if(!hand||hand!=hand_||step<step_||step-step_>2||!finite(target))return false;
        const auto motion=floor_round_pick::sub3(target,target_);
        if(motion.y>.005f||floor_round_pick::dot3(motion,motion)>.025f*.025f)return false;
        support=support_;
        return true;
    }
    void reset(){hand_=step_=0;}
private:
    uint64_t hand_=0,step_=0;
    Vec3 target_{};
    FloorSupport support_;
};

// Index of the round centre nearest `at` within `limit`, else -1.
inline int nearestRound(Vec3 at,const Vec3* centres,unsigned count,float limit,float* distance=nullptr){
    using namespace floor_round_pick;
    int best=-1;float bestD=limit*limit;
    for(unsigned i=0;i<count;++i){
        if(!finite(centres[i]))continue;
        const Vec3 d=sub3(centres[i],at);const float dd=dot3(d,d);
        if(dd<=bestD){bestD=dd;best=int(i);}
    }
    if(distance)*distance=best>=0?std::sqrt(bestD):-1.f;
    return best;
}
// A candidate of known kind (0 revolver, 1 shotgun) uses its own aim point.
// An unknown kind uses the nearer of the two. A captured open pinch supplies
// the same point for both kinds, while authored fallback points differ.
inline int nearestRoundPerKind(const Vec3 (&points)[2],const Vec3* centres,const unsigned* kinds,unsigned count,float limit,
                               float* distance=nullptr){
    using namespace floor_round_pick;
    int best=-1;float bestD=limit*limit;
    for(unsigned i=0;i<count;++i){
        if(!finite(centres[i]))continue;
        float dd=3.4e38f;
        for(unsigned k=0;k<2;++k){
            if(kinds&&kinds[i]<2&&kinds[i]!=k)continue;
            if(!finite(points[k]))continue;
            const Vec3 d=sub3(centres[i],points[k]);dd=std::fmin(dd,dot3(d,d));
        }
        if(dd<=bestD){bestD=dd;best=int(i);}
    }
    if(distance)*distance=best>=0?std::sqrt(bestD):-1.f;
    return best;
}
// R87 resting reach: the round whose CENTRE lies nearest the open pinch measured along the shelf
// (`up` = the shelf normal), within restingRadius sideways and with the pinch between 1 cm below and
// restingHeight above that centre. Per kind as nearestRoundPerKind. -1 when none qualifies.
inline int nearestRestingRound(const Vec3 (&points)[2],Vec3 up,const Vec3* centres,const unsigned* kinds,unsigned count,
                               float* distance=nullptr){
    using namespace floor_round_pick;
    int best=-1;float bestD=restingRadius*restingRadius;
    const float n=std::sqrt(dot3(up,up));
    if(!std::isfinite(n)||n<1e-4f){if(distance)*distance=-1.f;return -1;}
    up={up.x/n,up.y/n,up.z/n};
    for(unsigned i=0;i<count;++i){
        if(!finite(centres[i]))continue;
        for(unsigned k=0;k<2;++k){
            if(kinds&&kinds[i]<2&&kinds[i]!=k)continue;
            if(!finite(points[k]))continue;
            const Vec3 d=sub3(points[k],centres[i]);const float h=dot3(d,up);
            if(h<-.01f||h>restingHeight)continue;
            const Vec3 l{d.x-up.x*h,d.y-up.y*h,d.z-up.z*h};const float dd=dot3(l,l);
            if(dd<=bestD){bestD=dd;best=int(i);}
        }
    }
    if(distance)*distance=best>=0?std::sqrt(bestD):-1.f;
    return best;
}
// R87 fingertip reach (the user's "sometimes it takes multiple grabs"; r87g60 tr-stallshoulder: the
// middle fingertip 11.2 mm above a bullet's centre, ~5 mm off its surface, touching nothing, squeeze
// refused): a squeeze whose hand touches NOTHING (no touched body, no contact point, no support) takes
// the loose live round whose surface is within fingertipReach of the nearest thumb, index or middle
// fingertip, with a clear line from that fingertip. The round is a capsule from its asset profile
// (ammunition_collision.generated.h: revolver_live 49.4 x 12.1 mm, shotgun_live 45.4 x 16.4 mm), so
// "surface" is the distance to its axis segment minus its radius (over the middle: centre distance
// minus radius). Contact, resting and deep paths keep priority; readiness uses this same rule.
namespace floor_round_pick {
constexpr float fingertipReach=.012f;
inline bool hoverPickAllowed(unsigned touchedBodies,unsigned contactPoints,unsigned supportContacts){
    return !touchedBodies&&!contactPoints&&!supportContacts;
}
// R87 (1809 tr-stallhold): the fallback after the resting/deep pick found nothing: every contact is
// a static surface the hand rests on and nothing else is touched (no dynamic body, loose round, the
// other hand or Henri's body).
// R87b (sk1811 shakedown under qualification conditions, 6 of 24 presses refused): a static surface is
// any mass-0 body, entity-owned or not. The test range's floor patch is an entity (Range_Shell_Floor,
// range_shell_box.ent), as are the game's tables, crates and shelves; "no owner" refused every press
// resting on one. A touched mass-0 PICKUP is not stolen by this: the selector (touch_selection.hps,
// R30) already tries a touched loose round before touched static pickups, the same order this gives.
// R87b (openCad tr-dropabove :mid on 1813, headset render cadence): the fingertips came to rest ON the
// bullet (not the floor), the open pinch 50 mm above it, and the squeeze took nothing: a touched loose
// round blocked the rule meant to reach it. Loose live rounds touched by the hand are candidates, not
// blockers (the rule then picks the round nearest a fingertip: a touched one is at ~0 mm).
inline bool fingertipFallbackAllowed(unsigned staticContacts,unsigned looseRoundContacts,unsigned otherContacts){
    return (staticContacts||looseRoundContacts)&&!otherContacts;
}
// The contact classification above: mass 0 (whether or not a game entity owns it), never Henri's body.
// The entity owner is deliberately not an argument (sk1811: owned floor/table props are surfaces).
inline bool staticSurfaceContact(float mass,bool playerBody){
    return mass==0.f&&!playerBody;
}
}
struct RoundCapsule {Vec3 centre{},axis{1,0,0};float half=0,radius=0;};
// Profile size (length, diameter, diameter) along the body's local X: axis segment half length and radius.
inline RoundCapsule roundCapsule(Vec3 centre,Vec3 axis,float length,float diameter){
    using namespace floor_round_pick;
    RoundCapsule c;c.centre=centre;c.radius=diameter*.5f;c.half=std::fmax(0.f,length*.5f-c.radius);
    const float n=std::sqrt(dot3(axis,axis));
    c.axis=std::isfinite(n)&&n>1e-6f?Vec3{axis.x/n,axis.y/n,axis.z/n}:Vec3{1,0,0};
    return c;
}
inline float capsuleSurfaceDistance(Vec3 p,const RoundCapsule& c,Vec3* closest=nullptr){
    using namespace floor_round_pick;
    const Vec3 d=sub3(p,c.centre);
    const float t=std::fmax(-c.half,std::fmin(c.half,dot3(d,c.axis)));
    const Vec3 q{c.centre.x+c.axis.x*t,c.centre.y+c.axis.y*t,c.centre.z+c.axis.z*t};
    if(closest)*closest=q;
    const Vec3 e=sub3(p,q);
    return std::sqrt(dot3(e,e))-c.radius;
}
// The fingertip nearest a round's surface: its index and surface distance (tips may be non-finite).
inline float nearestFingertip(const Vec3* tips,unsigned tipCount,const RoundCapsule& c,unsigned* tip=nullptr){
    float best=3.4e38f;
    for(unsigned k=0;k<tipCount;++k){
        if(!finite(tips[k]))continue;
        const float d=capsuleSurfaceDistance(tips[k],c);
        if(d<best){best=d;if(tip)*tip=k;}
    }
    return best;
}
// Among rounds with a clear line from their nearest fingertip, the one whose surface is nearest, if
// within fingertipReach; -1 otherwise.
inline int nearestFingertipRound(const float* surfaceDistances,const bool* clear,unsigned count,float* distance=nullptr){
    int best=-1;float bestD=floor_round_pick::fingertipReach;
    for(unsigned i=0;i<count;++i){
        if(!std::isfinite(surfaceDistances[i])||(clear&&!clear[i]))continue;
        if(surfaceDistances[i]<=bestD){bestD=surfaceDistances[i];best=int(i);}
    }
    if(distance)*distance=best>=0?bestD:-1.f;
    return best;
}
// True when the physical hand is held up by the world: it rests on at least one surface and
// is `minGap` or more from its controller target.
inline bool handHeldUpByWorld(Vec3 physicalRoot,Vec3 targetRoot,unsigned surfaces){
    using namespace floor_round_pick;
    const Vec3 d=sub3(physicalRoot,targetRoot);
    return surfaces>0&&dot3(d,d)>=minGap*minGap;
}
}
