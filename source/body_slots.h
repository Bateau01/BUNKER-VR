// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "world_metric.h"
#include "torso_heading.h"
#include "tracking_origin.h"
#include "grip_tuning.h"
#include "shoulder_admission.h"
#include "head_pivot.h"
namespace bvr {
// Placement reference only. Reach guards do NOT grant inventory admission.
// 0/1 retain shoulder defaults, 2 is the legacy left hip, 3 the legacy centre
// chest (no longer used by an item; kept for saved configuration), 4 the
// revised revolver right hip, 5 the left chest (flashlight) and 6 the right
// chest (pocket watch), Batch D. Do not repurpose saved configuration
// indices. Hip/chest defaults still need headset fitting.
inline constexpr unsigned bodySlotCount=7;
// Logical body space: X points toward the holster hip for either handedness.
class HolsterConfirm {
    bool armed=false;
    uint64_t last=0;
public:
    static bool eligible(const Vec3* at){return at&&finite(*at)&&at->x>=.05f&&at->y<=-.28f&&at->z>=-.34f;}
    void reset(){armed=false;last=0;}
    bool update(uint64_t now,int signal,const Vec3* at){
        if(!at || signal<0){reset();return false;}
        if(now<last || now-last>150)armed=false;
        last=now;
        const bool pressed=signal==1&&armed;
        armed=signal==0;
        return pressed&&eligible(at);
    }
};
// R87: a holster placement's clock and presses advance only while the player can act.
// Pause, the inventory and every state without world interaction (cinematic, the
// loading/intro phases before the gameplay handoff, a non-stereo presentation) wait:
// the 30 s restart from the resume and a press during them never saves.
inline bool holsterPlacementWaits(bool pause,bool inventory,bool interaction){return pause||inventory||!interaction;}
// R87: the placement prompt (gui_hooks drawInteractionHints, VR_HolsterPlacementPrompt).
// Untracked: the hip hand gave no usable pose this update (not "lower your hand").
enum class HolsterPrompt : unsigned {None,Save,Away,Untracked};
inline HolsterPrompt holsterPrompt(bool active,bool positioned,const Vec3& at){
    if(!active)return HolsterPrompt::None;
    if(!positioned)return HolsterPrompt::Untracked;
    return HolsterConfirm::eligible(&at)?HolsterPrompt::Save:HolsterPrompt::Away;
}
class BodySlots {
    struct Slot {Vec3 offset;float radius;};
    Slot slots[bodySlotCount]{{{-.215f,-.070f,.085f},.125f},{{.215f,-.070f,.085f},.125f},
                  {{-.22f,-.55f,.02f},.12f},{{0,-.35f,-.10f},.12f},
                  {{.22f,-.55f,.02f},.12f},
                  // Left/right chest: centres 22 cm apart, radius 10 cm, no overlap.
                  {{-.11f,-.34f,-.09f},.10f},{{.11f,-.34f,-.09f},.10f}};
    TorsoHeading heading;
    Matrix frame=identity();
    Matrix backpackFrame=identity();
    float backpackYaw=0.f;
    bool backpackValid=false,backpackUsedWaist=false,backpackWaistFallback=false;
    uint64_t epoch=0,world=0,generation=0,stamp=0;
    int64_t prediction=0;
    bool valid=false;
    // R38 A3 "Left-handed" VR setting (user decision 2026-11-17): every body zone mirrored
    // left/right through the body's sagittal plane. Indices stay LOGICAL (the item's own
    // zone: 0 context/ammo/bag shoulder, 1 shotgun shoulder, 4 revolver hip, 5 flashlight
    // chest, 6 watch chest) and offsets stay stored as configured for the right-handed
    // layout; only the placement (read, reach intent) takes x -> -x. Off: unchanged.
    bool mirrored_=false;
    Vec3 placed(unsigned index)const{Vec3 o=slots[index].offset;if(mirrored_)o.x=-o.x;return o;}
    void updateBackpack(const Matrix& origin,Matrix local,float headAngle,bool waistTracked,
                        const Matrix* left,const Matrix* right,int64_t xrTime) {
        if(!prediction||xrTime<prediction||xrTime-prediction>250000000||waistTracked) {
            backpackYaw=waistTracked?heading.yaw():headAngle;
            backpackWaistFallback=false;
        } else {
            if(backpackUsedWaist)backpackWaistFallback=true;
            const float c=std::cos(backpackYaw),s=std::sin(backpackYaw);
            bool reaching=false;
            const Vec3 slot=placed(0);
            const float radius=slots[0].radius*gripTune(GripTune::BodySlotScale);
            for(const Matrix* hand:{left,right}) {
                if(!hand||!rigidMatrix(*hand))continue;
                const float dx=hand->m[3]-local.m[3],dz=hand->m[11]-local.m[11];
                const Vec3 relative{c*dx-s*dz-slot.x,hand->m[7]-local.m[7]-slot.y,s*dx+c*dz-slot.z};
                if(shoulderScore(relative,std::min(radius+.035f,.34f),true)<=1.f)reaching=true;
            }
            if(!reaching) {
                const float dt=std::min(float(xrTime-prediction)*1e-9f,.05f);
                const float difference=std::remainder(headAngle-backpackYaw,6.283185307f);
                // Alyx's separate planar target, normalized here because our
                // frame must stay rigid. A tracked waist takes priority above.
                const float rate=1.5f*dt;
                const float similarity=std::cos(difference);
                if(similarity>=.3f)backpackWaistFallback=false;
                // Tracker loss is not a physical turn. Converge in angle even
                // from an opposite-facing HMD, where vector blending stalls.
                const float turn=backpackWaistFallback?rate*difference:similarity<.3f
                    ? difference : std::atan2(rate*std::sin(difference),1.f-rate+rate*similarity);
                backpackYaw=std::remainder(backpackYaw+turn,6.283185307f);
            }
        }
        backpackUsedWaist=waistTracked;
        local.m[0]=local.m[10]=std::cos(backpackYaw);
        local.m[2]=std::sin(backpackYaw);local.m[8]=-local.m[2];
        backpackFrame=multiply(origin,gameplayMetric.trackingPose(local));
        backpackValid=rigidMatrix(backpackFrame);
    }
public:
    void setMirrored(bool on){mirrored_=on;}
    bool mirrored()const{return mirrored_;}
    // A body-frame point (toLocal) as the logical, right-handed-layout offset.
    Vec3 logicalOffset(Vec3 local)const{if(mirrored_)local.x=-local.x;return local;}
    void clear(){heading.reset();valid=backpackValid=backpackUsedWaist=backpackWaistFallback=false;epoch=world=generation=stamp=0;prediction=0;}
    void invalidateBackpackPose(){backpackValid=false;}
    static bool validOffset(unsigned index,Vec3 offset,float radius) {
        if(index>=bodySlotCount||!finite(offset)||!std::isfinite(radius)||radius<.05f||radius>.30f)return false;
        if(offset.z<-.5f||offset.z>.4f)return false;
        if(index<2) {
            if(offset.y<-.6f||offset.y>.35f)return false;
            if(index==0&&(offset.x<-.75f||offset.x>-.05f))return false;
            if(index==1&&(offset.x<.05f||offset.x>.75f))return false;
        } else if(std::fabs(offset.x)>.75f||offset.y<-1.f||offset.y>0)return false;
        return true;
    }
    bool configure(unsigned index,Vec3 offset,float radius) {
        if(!validOffset(index,offset,radius))return false;
        slots[index]={offset,radius};clear();return true;
    }
    // At the title screen there is no world body. Use the same head origin and
    // upright yaw axes as the gameplay hip slot, in OpenXR local metres.
    bool menuHipOffset(const Matrix& head,Vec3 hand,bool waist,float yaw,Vec3& offset)const{
        if(!rigidMatrix(head)||!finite(hand))return false;
        if(!waist){
            if(std::hypot(head.m[2],head.m[10])<.25f)return false;
            yaw=std::atan2(head.m[2],head.m[10]);
        }
        // R87: the same neck anchor as the gameplay frame (sample()).
        const Vec3 neck=torsoEyeAnchor(neckPivot(head),yaw);   // R87e: invariant to head-only looks
        const float x=hand.x-neck.x,z=hand.z-neck.z;
        float c=std::cos(yaw),s=std::sin(yaw);
        offset=logicalOffset({c*x-s*z,hand.y-neck.y,s*x+c*z});
        return validOffset(4,offset,.12f);
    }
    // R18 holster placement (user 2026-11-12: seated/standing presets, "hold
    // the gun where you want it and press to save"). Moving one slot keeps the
    // body frame and heading (configure() resets them; placement must not).
    bool adjust(unsigned index,Vec3 offset) {
        if(index>=bodySlotCount||!validOffset(index,offset,slots[index].radius))return false;
        slots[index].offset=offset;return true;
    }
    Vec3 offset(unsigned index)const{return index<bodySlotCount?slots[index].offset:Vec3{};}
    float baseRadius(unsigned index)const{return index<bodySlotCount?slots[index].radius:0.f;}
    // A world point in the current body frame (same freshness as read()).
    bool toLocal(uint64_t e,uint64_t w,uint64_t g,uint64_t now,Vec3 point,Vec3& local)const {
        if(!valid||e!=epoch||w!=world||g!=generation||now<stamp||now-stamp>100||!finite(point))return false;
        local=transform(inverseRigid(frame),point);
        const float s=gameplayMetric.unitsPerMetre;
        local={local.x/s,local.y/s,local.z/s};return finite(local);
    }
    bool sample(uint64_t e,uint64_t w,uint64_t g,int64_t xrTime,uint64_t now,
                const Matrix& origin,const Matrix& head,const Matrix* left,const Matrix* right,
                unsigned reachMask=3,bool waistTracked=false,float waist=0) {
        if(e!=epoch||w!=world||g!=generation){clear();epoch=e;world=w;generation=g;}
        if(!e||!w||!g||xrTime<=0||now<stamp||!rigidMatrix(origin)||!rigidMatrix(head)) {
            clear();return false;
        }
        if(xrTime==prediction)return valid; // no duplicate-eye freshness extension
        // Project the headset forward axis, retaining the last reliable yaw
        // through near-vertical pitch. Shoulder orientation never inherits roll.
        const float horizontal=std::sqrt(head.m[2]*head.m[2]+head.m[10]*head.m[10]);
        const float headAngle=heading.stableHead(e,g,std::atan2(head.m[2],head.m[10]),horizontal);
        const float previous=heading.active()?heading.yaw():headAngle;
        const float c=std::cos(previous),s=std::sin(previous);
        // R87 (user report on 1783: holsters shift with Henri's body): the frame
        // rides the neck pivot, not the eyes. Looking down at a chest holster
        // moved the eyes, and with them every zone, ~9 cm down and ~4 cm forward.
        // Level gaze is unchanged (the point equals the eye centre).
        // R87e: and it rides the cervical pivot, not the eyes, so a head-only
        // yaw (the eyes swing ~9 cm about the neck) does not move the zones
        // either: the anchor is the eye point of a head facing the torso.
        const Vec3 pivot=neckPivot(head);
        const Vec3 neck=torsoEyeAnchor(pivot,previous);
        Vec3 relative[2]{};bool good[2]{};bool reach=false,approach=false;
        const Matrix* hands[2]{left,right};
        for(unsigned side=0;side<2;++side) {
            if(!hands[side]||!rigidMatrix(*hands[side]))continue;
            Vec3 d{hands[side]->m[3]-neck.x,hands[side]->m[7]-neck.y,hands[side]->m[11]-neck.z};
            if(std::fabs(d.x)>=3||std::fabs(d.y)>=3||std::fabs(d.z)>=3)continue;
            relative[side]={c*d.x-s*d.z,d.y,s*d.x+c*d.z};good[side]=true;
            // R87e: the chest zones (5, 6) guard the heading too when masked in.
            for(unsigned slot=0;slot<bodySlotCount;++slot) {
                if(!(reachMask&(1u<<slot)))continue;
                const Vec3 at=placed(slot);const Vec3 local=relative[side];
                // SOMA FN/FV: approach intent must cover the shoulder's wider
                // lateral volume. Actual deposit/draw tests are separate.
                const float dx=(local.x-at.x)/(slot<2?1.5f:1.f),dy=local.y-at.y,dz=local.z-at.z;
                const float distance=dx*dx+dy*dy+dz*dz;
                // An approaching hand is not a carry pose (no corroboration).
                const float margin=slots[slot].radius+(heading.reach()?.18f:.12f);
                if(distance<margin*margin)approach=true;
                // R87: the heading's reach guard (70 deg deadzone) is the zone
                // itself (tuned radius, 3 cm hysteresis), not the 12-18 cm
                // approach margin that held the heading whenever a gun rested
                // near the hip or shoulder.
                const float zone=slots[slot].radius*gripTune(GripTune::BodySlotScale)+(heading.reach()?.03f:0.f);
                if(distance<zone*zone)reach=true;
            }
        }
        bool corroborate=good[0]&&good[1]&&!approach&&!reach;
        float handAngle=headAngle;
        if(corroborate) {
            for(unsigned side=0;side<2;++side)if(relative[side].z>-.10f||relative[side].y>-.15f)corroborate=false;
            const float dx=right->m[3]-left->m[3],dz=right->m[11]-left->m[11];
            if(relative[1].x-relative[0].x<.15f||dx*dx+dz*dz>1.44f)corroborate=false;
            // R22: the hands are the torso only in a symmetric carry pose. Since
            // they now steer the heading (torso_heading.h), a hand on the floor
            // with the other at the side, or one hand far forward, must not
            // pass (gun-save recovery 1255: a 35 deg swing mid-carry):
            // similar heights, both hands about as far from the head (a turned
            // torso keeps that; one hand reaching far forward does not), both
            // within reach. (A lateral-line test in the current heading's frame
            // would reject exactly the turned torsos the hands must correct.)
            float reachOf[2];
            for(unsigned side=0;side<2;++side)
                reachOf[side]=std::sqrt(relative[side].x*relative[side].x+relative[side].z*relative[side].z);
            if(std::fabs(relative[0].y-relative[1].y)>.20f||std::fabs(reachOf[0]-reachOf[1])>.15f||
               reachOf[0]>.75f||reachOf[1]>.75f)corroborate=false;
            if(corroborate)handAngle=std::atan2(-dz,dx);
        }
        if(!heading.step(xrTime,e,g,true,headAngle,reach,handAngle,corroborate,waistTracked,waist)) {clear();return false;}
        Matrix local=identity();const float yaw=heading.yaw();
        local.m[0]=local.m[10]=std::cos(yaw);local.m[2]=std::sin(yaw);local.m[8]=-local.m[2];
        const Vec3 anchor=torsoEyeAnchor(pivot,yaw);
        local.m[3]=anchor.x;local.m[7]=anchor.y;local.m[11]=anchor.z;
        const Matrix candidate=multiply(origin,gameplayMetric.trackingPose(local));
        if(!rigidMatrix(candidate)){clear();return false;}
        updateBackpack(origin,local,headAngle,waistTracked&&std::isfinite(waist),left,right,xrTime);
        frame=candidate;stamp=now;prediction=xrTime;valid=true;return true;
    }
    bool read(uint64_t e,uint64_t w,uint64_t g,unsigned index,uint64_t now,Matrix& pose,float& radius) const {
        if(!valid||index>=bodySlotCount||e!=epoch||w!=world||g!=generation||now<stamp||now-stamp>100||
           (index==0&&!backpackValid))return false;
        const Vec3 at=placed(index);
        Matrix local=identity();local.m[3]=at.x;local.m[7]=at.y;local.m[11]=at.z;
        // R16: every body-zone radius scales with the tuning registry (x1 default).
        pose=multiply(index==0?backpackFrame:frame,gameplayMetric.trackingPose(local));
        radius=slots[index].radius*gripTune(GripTune::BodySlotScale)*gameplayMetric.unitsPerMetre;
        // R37 U1 row 14: a body zone is drawn on the tracking origin as of each render.
        gripZones().publishFramed(GripTune::BodySlotScale,{pose.m[3],pose.m[7],pose.m[11]},radius,now,0,GripZoneOrigin);
        return true;
    }
};
}
