// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
namespace bvr {
// R88i P1 #9 (audit: headset focus loss or one inactive controller dropped every hold and a kept gun
// left the inventory; user decision 2026-11-28, "Freeze holds"): keep every held item in its hand
// while the headset input is unavailable and resume when it returns.
//
// "Input unavailable" is the existing world-input condition of the headset sample
// (script_bridge.cpp sampleScriptMenuInput): session focused, head valid, frame should render,
// both hands' grip and trigger actions live. It still raises the neutral barrier
// (bvr_observe_neutral(valid=0)), so world interaction stays disabled and every NEW interaction
// after the return needs the observed neutral input, as before. What changes is only that the
// holds that existed when the input was lost are not ended by that barrier:
//  - authority: a frozen hold keeps native authority while the lifecycle terms other than input
//    hold (holdFreezeRetains). Its press is not sampled, so it ages into staleOwned and waits in
//    stepGameplayHolds (R87 freezeHeldGap: no drive, no throw, no release, body stopped).
//  - presentation: the hand that owns the hold keeps its body lease (hidden, as today); a hand
//    without a hold is retired as today.
// The freeze starts only from enabled world interaction with at least one native hold, and it
// never extends a menu, inventory, cinematic, authored body state or world change: those end the
// hold through their existing paths (holdFreezeRetains is false). A world change also clears it
// (other epoch/world).
//
// Return rule: the freeze ends when world interaction is enabled again (the neutral barrier
// observed a neutral trigger/buttons; a closed grip on a resuming hand counts as neutral, as a
// post-pause or post-transition continuing hold does). From then on the hand's grip reads CLOSED
// for that hold (filter) until the player's first fresh close (raw >= resumeClose, the
// equipped-item release rule's close, equipment_release.hps phase 1); after it the hold is an
// ordinary hold again and the next opening is the player's release (throw/drop/stow as usual).
// Why not a grace window: a player returning to the headset usually picks the controllers up with
// the grip open (they were put down), and any bounded window would drop every item when it ended.
// Why not "open at return releases": that drops everything in the return frame (the defect).
// A close-then-open is the release gesture the player already uses for sticky items.
//
// R88j extension (user decision 2026-11-28 applied to MECHANISM grips): a hand-owned mechanism grip
// (door/lever/wheel/drawer/push/tear anchor, the shotgun pump slide, the detonator plunger) is not a
// native hold ticket; it is recorded beside the hold, by its own key (0 = none; the caller tags the
// family). Same rules: it starts the freeze like a hold, it is kept while the key is unchanged, it
// reads closed after the freeze until the first fresh close, and a world change clears it.
class HoldFreeze {
public:
    static constexpr float resumeClose=.72f;
    void clear(){active_=false;epoch_=world_=0;hands_[0]=hands_[1]=0;mech_[0]=mech_[1]=0;}
    // Once per headset input sample, BEFORE its neutral observation. inputAvailable: that sample's
    // world input; interaction: world interaction was enabled before it; held: each hand's native
    // hold ticket (0 = none). Returns whether the freeze is active after the sample.
    bool sample(uint64_t epoch,uint64_t world,bool inputAvailable,bool interaction,const uint64_t (&held)[2]){
        const uint64_t none[2]{};return sample(epoch,world,inputAvailable,interaction,held,none);
    }
    // mech: each hand's live mechanism-grip key (0 = none).
    bool sample(uint64_t epoch,uint64_t world,bool inputAvailable,bool interaction,const uint64_t (&held)[2],const uint64_t (&mech)[2]){
        if(epoch_&&(epoch!=epoch_||world!=world_))clear();
        for(unsigned s=0;s<2;++s){
            if(hands_[s]&&held[s]!=hands_[s])hands_[s]=0;   // that hold ended
            if(mech_[s]&&mech[s]!=mech_[s])mech_[s]=0;      // that mechanism grip ended
        }
        if(active_&&!hands_[0]&&!hands_[1]&&!mech_[0]&&!mech_[1])active_=false;   // nothing left to keep
        if(!active_&&!inputAvailable&&interaction&&epoch&&world&&(held[0]||held[1]||mech[0]||mech[1])){
            active_=true;epoch_=epoch;world_=world;hands_[0]=held[0];hands_[1]=held[1];mech_[0]=mech[0];mech_[1]=mech[1];++begun_;
        }
        return active_;
    }
    // R88u (user on 1906, 2026-12-01: "holding grip, with or without an item, must never freeze the hands across saves,
    // map changes, journal, inventory box, or anything that pauses"; "When I held the revolver while saving, it dropped my
    // revolver"): a gameplay suspension in the SAME world (save-lamp fade, pause menu, item box/journal, a flat cutscene
    // frame) begins the freeze like an input loss, from the render that first leaves stereo (runtime.cpp), before the
    // hands are retired. Same records, same resume rule; a world change still clears it (other epoch/world).
    bool beginSuspension(uint64_t epoch,uint64_t world,const uint64_t (&held)[2],const uint64_t (&mech)[2]){
        if(epoch_&&(epoch!=epoch_||world!=world_))clear();
        if(!active_&&epoch&&world&&(held[0]||held[1]||mech[0]||mech[1])){
            active_=true;epoch_=epoch;world_=world;hands_[0]=held[0];hands_[1]=held[1];mech_[0]=mech[0];mech_[1]=mech[1];++begun_;
            return true;
        }
        return false;
    }
    // After the neutral observation: world interaction is enabled again. Records stay (resume).
    void observeInteraction(uint64_t epoch,uint64_t world,bool interaction){
        if(active_&&interaction&&epoch==epoch_&&world==world_)active_=false;
    }
    bool active(uint64_t epoch,uint64_t world)const{return active_&&epoch&&epoch==epoch_&&world==world_;}
    // The hand still owns the hold it owned when the freeze began (during or after the freeze).
    bool resuming(uint64_t epoch,uint64_t world,unsigned side,uint64_t held)const{
        return side<2&&held&&hands_[side]==held&&epoch&&epoch==epoch_&&world==world_;
    }
    // Once per sample and hand with the RAW grip (non-finite = no live grip input). After the freeze,
    // the first fresh close ends the resume. A hold that ended or changed retires its record.
    void observeGrip(uint64_t epoch,uint64_t world,unsigned side,uint64_t held,float raw){
        if(side>1||!hands_[side])return;
        if(!resuming(epoch,world,side,held)){hands_[side]=0;return;}
        if(!active_&&std::isfinite(raw)&&raw>=resumeClose&&raw<=1.f)hands_[side]=0;
    }
    // The grip the resumed hold reads (finite raw only): closed until the fresh close.
    float filter(uint64_t epoch,uint64_t world,unsigned side,uint64_t held,float raw)const{
        return !active_&&std::isfinite(raw)&&raw<resumeClose&&resuming(epoch,world,side,held)?1.f:raw;
    }
    // Any record (cheap guard: with none, no hold lookup is needed).
    bool recorded(unsigned side)const{return side<2&&hands_[side]!=0;}
    uint64_t begun()const{return begun_;}
    // Mechanism grips (R88j). The same three steps as a hold, keyed by the mechanism key.
    bool mechanismRecorded(unsigned side)const{return side<2&&mech_[side]!=0;}
    bool mechanismResuming(uint64_t epoch,uint64_t world,unsigned side,uint64_t key)const{
        return side<2&&key&&mech_[side]==key&&epoch&&epoch==epoch_&&world==world_;
    }
    // During the loss (the grip stays engaged, undriven): active and this hand's grip is the recorded one.
    bool mechanismFrozen(uint64_t epoch,uint64_t world,unsigned side,uint64_t key)const{
        return active(epoch,world)&&mechanismResuming(epoch,world,side,key);
    }
    void observeMechanismGrip(uint64_t epoch,uint64_t world,unsigned side,uint64_t key,float raw){
        if(side>1||!mech_[side])return;
        if(!mechanismResuming(epoch,world,side,key)){mech_[side]=0;return;}
        if(!active_&&std::isfinite(raw)&&raw>=resumeClose&&raw<=1.f)mech_[side]=0;
    }
    float mechanismFilter(uint64_t epoch,uint64_t world,unsigned side,uint64_t key,float raw)const{
        return !active_&&std::isfinite(raw)&&raw<resumeClose&&mechanismResuming(epoch,world,side,key)?1.f:raw;
    }
private:
    bool active_=false;uint64_t epoch_=0,world_=0,hands_[2]{},mech_[2]{},begun_=0;
};
// R88j (mechanism grips, hold_freeze.h HoldFreeze mech records): the first updates after the freeze ended,
// before that hand's first controller frame of the returned input is published, a kept mechanism still
// holds still (no frame: nothing to drive it with, and no release either). Bounded by the mechanism grace.
inline bool mechanismFreezeSettling(bool frozen,bool resuming,bool interaction,bool frame,uint64_t ended,uint64_t now,uint64_t grace){
    return resuming&&(frozen||(interaction&&!frame&&ended&&now>=ended&&now-ended<=grace));
}
// Native authority of a hold kept by the freeze: every lifecycle term except the input ones.
inline bool holdFreezeRetains(bool frozen,bool motionInput,bool playing,bool worldReady,bool pause,
                              bool cinematic,bool inventory,bool sceneHands){
    return frozen&&motionInput&&playing&&worldReady&&!pause&&!cinematic&&!inventory&&!sceneHands;
}
// R88u (user decision 2026-12-01, beginSuspension): a kept hold also keeps its authority through a pause menu, the
// item box/journal (native inventory), a cinematic and a non-stereo presentation frame of the same world. Not through
// a death clip or an authored hidden-hands state (ladder: scene hands), a world change or motion off. Native removal of
// the held body during the suspension still ends the hold: stepGameplayHolds requires the live held body and lease.
inline bool holdFreezeRetainsSuspended(bool frozen,bool motionInput,bool playing,bool worldReady,bool death,bool sceneHands){
    return frozen&&motionInput&&playing&&worldReady&&!death&&!sceneHands;
}
// R88i P1 #9 gap (a) (xr_input.cpp sampleInput): one controller's interaction-profile transition inside a
// running session. Before, every transition started a new XR input generation, so a controller that switched
// off, went out of range or reconnected dropped every hold at its return even though the freeze kept them.
// A profile that drops (XR_NULL_PATH) is only that controller becoming inactive: its actions report
// isActive=false, which every consumer already treats as unavailable input (grip edges reset unowned presses,
// owned presses age into staleOwned, controller frames are discarded, the neutral barrier is raised and the
// freeze keeps the holds). It keeps the generation. A profile that comes back as the SAME profile this session
// last had active is the same device class with the same bindings and calibration: it keeps the generation,
// so the kept holds still own their presses and resume as after a focus loss (new actions still need the
// observed neutral input). A first profile, or a DIFFERENT profile (other bindings, other grip calibration),
// still starts a new generation and ends the holds, as before. lastActive: the session's last non-null
// profile (XrRuntime::calibrationProfiles, reset with a new session, which starts a new generation itself).
inline bool profileTransitionStartsInputGeneration(uint64_t lastActive,uint64_t next){
    return next!=0&&next!=lastActive;
}
// R88i P1 #9 gap (b) (script_bridge.cpp pause): a native menu opened (keyboard) while the freeze keeps a gun.
// The menu still releases the hold (holdFreezeRetains: pause), so the gun follows the existing menu-pause
// route (stowed in its holster, restored into the recorded hand by gun_restoration325.hps). The record is made
// for the frozen gun owner (world interaction is off, so the ordinary record is not). Its resume window
// (4 s, pauseGunResumePending) opens when the menu has closed AND the headset input is back: while the input is
// still unavailable after the menu closed, the stamp follows the clock.
inline bool recordFrozenPauseGun(bool interaction,bool freezeAuthority,bool resuming,unsigned kind){
    return !interaction&&freezeAuthority&&resuming&&kind<2;
}
inline uint64_t frozenPauseResumeStamp(uint64_t resumed,bool frozen,bool inputAvailable,uint64_t now){
    return frozen&&resumed&&!inputAvailable?now:resumed;
}
}
