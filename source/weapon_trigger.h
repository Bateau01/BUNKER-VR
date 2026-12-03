// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
namespace bvr {
// Engine-thread consumer. Aim/Fire are requests to the native permission
// chain, never declarations of acceptance. No engine pointers are retained.
enum class WeaponTriggerAction {None,Aim,Fire,ReleaseAim};
enum class WeaponFireGate {Ready,Waiting,Denied};
// R88e (user on 1830: "my revolver never fired nor dry-fired despite multiple trigger presses";
// headset log 31596: six presses entered the native aim and left it ~1.7 s later, the linger
// after a press whose shot was dropped, with nothing logged). Why an accepted press ended
// without a shot, taken once by the bridge for its bounded production log.
enum class WeaponShotDrop : unsigned {None,Denied,PhysicalTimeout,LeftAim,Expired,Withdrawn,Cleared};
class WeaponTrigger {
public:
    void clear(){
        const auto linger=lingerMs;const auto drop=pending?WeaponShotDrop::Cleared:lastDrop;
        *this=WeaponTrigger{};lingerMs=linger;lastDrop=drop;}
    WeaponShotDrop takeDrop(){const auto d=lastDrop;lastDrop=WeaponShotDrop::None;return d;}
    bool shotPending()const{return pending;}
    // R12 #5 (revolver shot delay): every release used to leave the native aim
    // state, so the next press waited for the outro, a new intro and the
    // cooldown. With a linger, a released trigger keeps the owned aim for this
    // long; a new press inside it fires in the same aim state. 0 = no linger.
    void setLinger(uint64_t milliseconds){lingerMs=milliseconds;}
    // R23 (user 2026-11-13: "I had to press it twice before I could shoot"):
    // a press from Normal is a shot. Letting the trigger go before the native
    // aim state is ready keeps that one request (and its owned aim) until it
    // fires or this bound expires; it never becomes a second shot.
    static constexpr uint64_t committedPressMs=400;
    bool holdsAim()const{return aimOwned&&(held||lingering||(pending&&fromNormal));}
    // R37 U3 row 20 (decision 2026-11-16: holstering during the post-shot aim linger ends the
    // aim): only a LINGERING aim (trigger already released, no shot pending) is withdrawn; the
    // native aim state then leaves through its own outro (holdsAim false). A held trigger, a
    // pending shot or no owned aim is left alone.
    bool endLinger(){
        if(!lingering||held||!aimOwned)return false;
        lingering=false;pending=false;aimOwned=false;return true;
    }
    // Resume an already accepted, UNFIRED native-aim request only. The bridge
    // separately proves a newer tracked sample and the exact physical grip.
    // The original aim deadline is never extended; this cannot create an edge.
    bool pendingNativeAim(uint64_t epoch,uint64_t generation,uint64_t owner,uint64_t now)const{
        return epoch==map&&generation==input&&owner==item&&pending&&fromNormal&&
            aimOwned&&held&&!armed&&!physicalWaiting&&stamp&&now>=stamp&&
            now>=started&&now-started<=2000;
    }
    bool resumeNativeAim(uint64_t epoch,uint64_t generation,uint64_t owner,uint64_t now){
        if(!pendingNativeAim(epoch,generation,owner,now)||now-stamp<=100)return false;
        stamp=now;return true;
    }
    WeaponTriggerAction step(uint64_t epoch,uint64_t generation,uint64_t owner,
        uint64_t simulationStep,uint64_t now,bool valid,float trigger,
        bool normal,bool aiming,bool canUse,WeaponFireGate physical=WeaponFireGate::Ready) {
        if(!valid||!epoch||!generation||!owner||!std::isfinite(trigger)||trigger<0||trigger>1){clear();return WeaponTriggerAction::None;}
        if(epoch!=map||generation!=input||owner!=item){clear();map=epoch;input=generation;item=owner;}
        if(lastStep==simulationStep)return WeaponTriggerAction::None;
        if((lastStep&&simulationStep<lastStep)||(stamp&&now<stamp)||(stamp&&now-stamp>100)){
            clear();map=epoch;input=generation;item=owner;
        }
        lastStep=simulationStep;stamp=now;
        if(!normal&&!aiming){clear();return WeaponTriggerAction::None;}
        if(trigger<=.28f){
            held=false;armed=true;deferring=false;
            if(lingering){
                // Expired, or native already left the aim (Normal would
                // otherwise re-enter it from the owned-aim poll): release.
                if(!aiming||now<lingerStart||now-lingerStart>lingerMs){
                    lingering=false;pending=false;aimOwned=false;return WeaponTriggerAction::ReleaseAim;
                }
                return WeaponTriggerAction::None;
            }
            // Only an aim the native state actually entered lingers.
            if(aimOwned&&lingerMs&&aiming&&!pending){lingering=true;lingerStart=now;return WeaponTriggerAction::None;}
            // R23: an unfired press from Normal stays committed (bounded below);
            // a denied one, or one past its bound, is withdrawn.
            const bool committed=pending&&fromNormal&&aimOwned&&physical!=WeaponFireGate::Denied&&
                now>=started&&now-started<=committedPressMs;
            if(!committed){
                if(pending)lastDrop=physical==WeaponFireGate::Denied?WeaponShotDrop::Denied:
                    (now<started||now-started>committedPressMs)?WeaponShotDrop::Expired:WeaponShotDrop::Withdrawn;
                const bool release=aimOwned;pending=false;aimOwned=false;
                return release?WeaponTriggerAction::ReleaseAim:WeaponTriggerAction::None;
            }
            if(aiming&&canUse&&physical==WeaponFireGate::Ready){pending=false;return WeaponTriggerAction::Fire;}
            return WeaponTriggerAction::None;
        }
        if(armed&&trigger>=.72f){
            // R88i (audit; user on 1830: presses that neither fired nor dry-fired): after the linger released the
            // owned aim (ReleaseAim, or endLinger at the holster), the native aim state plays its outro: aiming,
            // not Normal, not ready. A press there used to be consumed silently (no shot, no dry fire, no drop
            // record) and holding the trigger never re-aimed. It now stays armed through the outro, bounded by
            // committedPressMs, and acts as a fresh press when Normal returns; past the bound it is recorded.
            // A cooldown looks the same at the press (aiming, not ready) but ends with the aim READY again: that
            // press stays consumed as natively ("holding cannot fire later"). Only a return to Normal (the outro
            // ended) turns the deferred press into a fresh one.
            if(!normal&&aiming&&!aimOwned&&!lingering&&(deferring||!canUse)){
                if(canUse){deferring=false;armed=false;held=true;return WeaponTriggerAction::None;}
                if(!deferring){deferring=true;deferStart=now;}
                held=true;
                if(now>=deferStart&&now-deferStart<=committedPressMs)return WeaponTriggerAction::None;
                deferring=false;armed=false;lastDrop=WeaponShotDrop::Expired;return WeaponTriggerAction::None;
            }
            deferring=false;
            armed=false;held=true;
            if(lingering){
                lingering=false;
                // The lingering aim is the native aim state: fire inside it.
                if(aiming&&!normal){
                    if(!canUse||physical==WeaponFireGate::Denied)return WeaponTriggerAction::None;
                    if(physical==WeaponFireGate::Ready)return WeaponTriggerAction::Fire;
                    pending=true;fromNormal=false;started=physicalStarted=now;physicalWaiting=true;
                    return WeaponTriggerAction::None;
                }
                // Native left the aim during the linger: an ordinary fresh press.
                aimOwned=false;
            }
            if(normal){
                pending=physical!=WeaponFireGate::Denied;fromNormal=true;started=now;aimOwned=true;
                physicalWaiting=physical==WeaponFireGate::Waiting;physicalStarted=now;
                return WeaponTriggerAction::Aim;
            }
            // Cooldown rejection consumes this edge. Holding cannot fire later.
            if(!canUse||physical==WeaponFireGate::Denied)return WeaponTriggerAction::None;
            if(physical==WeaponFireGate::Ready)return WeaponTriggerAction::Fire;
            pending=true;fromNormal=false;started=physicalStarted=now;physicalWaiting=true;
            return WeaponTriggerAction::None;
        }
        if(pending){
            if(physical==WeaponFireGate::Denied||(!fromNormal&&(!aiming||!canUse))){
                lastDrop=physical==WeaponFireGate::Denied?WeaponShotDrop::Denied:WeaponShotDrop::LeftAim;
                pending=false;return WeaponTriggerAction::None;}
            if(physicalWaiting&&(now<physicalStarted||now-physicalStarted>150)){
                lastDrop=WeaponShotDrop::PhysicalTimeout;pending=false;return WeaponTriggerAction::None;}
            if(physical==WeaponFireGate::Waiting){
                if(!physicalWaiting){physicalWaiting=true;physicalStarted=now;}
                // A physical change gets a short validation window. It must
                // never become a delayed shot after obstruction/recovery.
            }else physicalWaiting=false;
            if(now<started||now-started>2000){lastDrop=WeaponShotDrop::Expired;pending=false;held=false;aimOwned=false;return WeaponTriggerAction::ReleaseAim;}
            if(aiming&&canUse&&physical==WeaponFireGate::Ready){pending=false;return WeaponTriggerAction::Fire;}
        }
        return WeaponTriggerAction::None;
    }
private:
    uint64_t map=0,input=0,item=0,lastStep=0,stamp=0,started=0,physicalStarted=0,lingerStart=0,lingerMs=0,deferStart=0;
    bool armed=false,held=false,pending=false,aimOwned=false,fromNormal=false,physicalWaiting=false,lingering=false,deferring=false;
    WeaponShotDrop lastDrop=WeaponShotDrop::None;
};
}
