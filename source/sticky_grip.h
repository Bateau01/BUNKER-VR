// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
#include "two_hand_aim.h"
namespace bvr {
// R23 sticky holding (user 2026-11-13: "When I hold my revolver, or shotgun,
// or another item, I don't have to be holding grip to keep holding it";
// clarified: non-throwable items only, mechanisms keep hold-to-grip).
//
// One filter per physical hand, applied to the grip (squeeze) value every
// consumer reads for that hand. While the hand holds a sticky owner the
// filtered grip stays closed (1) after the acquisition press is let go. A
// SECOND press, let go, releases: the filter then reports the raw (open)
// value until the owner is gone or the grip closes again. A press claimed
// by something else (the flashlight ripcord caught by this hand) never
// releases the item when it is let go.
//
// Owner keys are opaque (0 = none). A new key starts sticky at once; a
// stale publication (pause, tracking gap) drops the latch so a resumed owner
// is adopted afresh, never released by a press made while it was absent.
// R37 U3 row 20 (user on 1421: "releasing grip inside a holster zone doesn't holster"; log:
// the shotgun's deposit armed, the release 344 ms later swallowed, "Sticky 1->2"): the sticky
// latch swallowed the FIRST release after pickup for every zone gesture (gun holsters, chest
// slots, the left shoulder / bag). Decision 2026-11-16: a release inside a deposit-ready zone
// holsters at once. `depositReady` = a zone that would act on this hand's release was ready
// at its latest sample (<= 100 ms): the first release passes through there (Holding ->
// Released). `depositPending` = the hand is inside such a zone that is waiting only for a
// transient native gate (the gun's post-shot aim linger, which the zone ends): a release
// latched there is passed through as soon as the zone becomes ready, within pendingMs, while
// the hand stays open in it. Everywhere else the R23 behaviour is unchanged.
// R88e (user on 1830: "my revolver keeps falling from my hand"; headset log 31596: the drops
// were second presses held 2.6 s and 4.4 s, i.e. the player squeezing the latched gun as one
// holds a gun, then relaxing; across 40 headset logs every deliberate drop press was 157-875 ms):
// the releasing second press is a click, let go within clickMs of crossing .72. A longer squeeze
// that opens again keeps the item (back to Latched). A release inside a ready deposit zone still
// passes through after any press length (holstering unchanged).
// R88g (user 2026-11-28: "make the shotgun, revolver, pocket watch and flashlight never be able
// to be dropped ... Oh, and the lighter too"; the fuel canister and the torch keep their
// behaviour): a KEPT owner is never released by a press. Its release outside a ready deposit
// zone returns to Latched; it leaves the hand only through a deposit zone (holster, chest slot,
// shoulder, bag), a hand-over, or its own native end (the temporary lighter retires with its
// petrol bomb). The flashlight has no press release at all (chest_lantern.hps) and needs no owner.
class StickyGrip {
public:
    enum class Phase : unsigned {Off,Holding,Latched,ReleasePress,Released};
    static constexpr uint64_t pendingMs=1000,clickMs=1000;
    void clear(){*this=StickyGrip{};}
    // raw: this sample's controller grip (0..1); owner: current sticky owner; kept: the owner is
    // never released by a press (R88g).
    float update(uint64_t owner,float raw,bool depositReady=false,bool depositPending=false,uint64_t now=0,
                 bool transferring=false,bool kept=false) {
        if(!std::isfinite(raw)||raw<0||raw>1){clear();return 0;}
        if(!owner){owner_=0;phase_=Phase::Off;claimed_=false;pending_=false;return raw;}
        if(owner!=owner_){owner_=owner;claimed_=false;pending_=false;phase_=raw>=.28f?Phase::Holding:Phase::Latched;}
        switch(phase_){
        case Phase::Holding:   // the acquisition press (or a re-grip)
            if(raw<.28f){
                if(depositReady){phase_=Phase::Released;pending_=false;passed_=true;return raw;}
                if(transferring){
                    if(raw>=GripDipFilter::open)break;
                    phase_=Phase::Released;pending_=false;return raw;
                }
                phase_=Phase::Latched;pending_=depositPending;pendingSince_=now;
            }
            break;
        case Phase::Latched:   // hand open, item kept
            if(pending_){
                if(raw<.28f&&depositReady&&now>=pendingSince_&&now-pendingSince_<=pendingMs){
                    phase_=Phase::Released;pending_=false;passed_=true;return raw;}
                if(raw>=.28f||(!depositReady&&!depositPending)||now<pendingSince_||now-pendingSince_>pendingMs)pending_=false;
            }
            if(raw>=.72f){phase_=Phase::ReleasePress;claimed_=false;pressSince_=now;}
            break;
        case Phase::ReleasePress:
            if(raw<.28f){
                const bool held=now>=pressSince_&&now-pressSince_>clickMs;
                if(depositReady&&!claimed_){phase_=Phase::Released;passed_=true;return raw;}
                if(claimed_||held||kept){phase_=Phase::Latched;claimed_=false;if(kept&&!held)keptPresses_++;}
                else {phase_=Phase::Released;return raw;}
            }
            break;
        case Phase::Released:  // the owner refused the release: a new grip holds again
            if(raw>=.72f){phase_=Phase::Holding;break;}
            return raw;
        case Phase::Off:break;
        }
        return 1.f;
    }
    // The current press belongs to another interaction of this hand.
    void claim(){if(phase_==Phase::ReleasePress)claimed_=true;}
    bool holding()const{return owner_&&phase_!=Phase::Off&&phase_!=Phase::Released;}
    Phase phase()const{return phase_;}
    uint64_t owner()const{return owner_;}
    bool pending()const{return pending_;}
    // True once after a release passed through a deposit zone (diagnostic log).
    bool takePassed(){const bool p=passed_;passed_=false;return p;}
    // Clicks a kept owner did not release (diagnostic log), since the last call.
    unsigned takeKeptPresses(){const unsigned n=keptPresses_;keptPresses_=0;return n;}
private:
    uint64_t owner_=0,pendingSince_=0,pressSince_=0;Phase phase_=Phase::Off;bool claimed_=false,pending_=false,passed_=false;
    unsigned keptPresses_=0;
};
}
