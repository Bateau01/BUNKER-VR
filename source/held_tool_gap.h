// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// R87 (user on 1783: "Lag spikes / low FPS cause me to lose grip on held objects"; log 30940
// line 2769: a recovered revolver round held 2.5 s was dropped through an expired script tool
// frame, native_hands caller 3933 -> releaseNativeHandBody). A script publishes a hand's tool on
// every update and the presenter reads it on every controller sample (toolPublicationSample).
//
// Two different events age a published tool frame past 100 ms:
//  - a host stall: no script update ran, so at most two controller samples followed the
//    publication. A live native hold keeps its tool (the hold's own checks still apply).
//  - the publisher stopped while samples kept arriving (log 30940 line 2630: the inventory
//    round seated in its chamber 109 ms before its hand was retired). That stays an expiry:
//    insertion and consumption commits end the hold through it.
constexpr uint64_t heldToolStallSamples=2;
inline bool toolFrameLive(uint64_t age,uint64_t maxAge,bool held,uint64_t publicationSample,uint64_t currentSample){
    if(age<=maxAge)return true;
    return held&&publicationSample&&currentSample>=publicationSample&&
        currentSample-publicationSample<=heldToolStallSamples;
}
// R87 C1 (audit of 1787): a zeroed or stale hand target is a wait, not an authority loss. Besides
// world-not-ready and suspended hands (authority terms below), a solver rollback (native_physics
// "Native hand solver recovery") and a refused driveNativeHandBody also clear the target; the
// presenter only refreshes it on the next render, so a second physics step before that render (120 Hz,
// catch-up steps after a lag spike) used to release the hold. With the input itself stale (tracking
// gap, host stall) the hold waits for as long as the press stays owned; with LIVE input and no
// accepted target it waits heldTargetWaitMs, so a drive that stays refused cannot keep a hold forever.
constexpr uint64_t heldTargetWaitMs=500;
inline bool heldGapWaits(bool inputStale,uint64_t since,uint64_t now){
    return inputStale||!since||(now>=since&&now-since<=heldTargetWaitMs);
}
enum class HeldStep : uint8_t {Drive,Freeze,Release,Throw};
struct HeldStepInput {
    bool authority=false;          // lifecycle epoch, interaction, owner, hand/body world, not pending
    bool worldReady=false,handsSuspended=false,leaseCurrent=false;
    uint64_t target=0,now=0;bool deltaValid=false;
    bool gripHolding=false,pressOwned=false,staleOwned=false;uint64_t waitSince=0;
};
// Throw = an opened grip in a live, fresh hold (the release gets the hand's velocity); Release = any
// other end (no velocity: the body keeps its own, frozen, motion).
inline HeldStep heldStep(const HeldStepInput& in){
    const bool authority=in.authority&&in.worldReady&&!in.handsSuspended;
    const bool fresh=in.target&&in.now>=in.target&&in.now-in.target<=100&&in.deltaValid;
    if(authority&&in.leaseCurrent&&in.pressOwned&&(!fresh||!in.gripHolding)&&
       heldGapWaits(in.staleOwned,in.waitSince,in.now))return HeldStep::Freeze;
    if(authority&&fresh)return in.gripHolding?HeldStep::Drive:HeldStep::Throw;
    return HeldStep::Release;
}
// R87 C2: in a two-hand hold of one body only the first grabber drives it (held_grip_pair.h: the
// other is Passive and skips the step). When the driver's input goes stale nothing drives the body,
// so it is stopped like a single body; a stale Passive hand leaves the live driver alone.
inline bool heldGapStopsBody(bool shared,bool driver){return !shared||driver;}
// R87 (r87f60 on 1788, tr-stallrollback: a refused driveNativeHandBody made the presenter retire the hand,
// "Native physical presentation release: caller=1768", and the held round was dropped). A refused drive
// on a hand that holds something (a native hold, the shotgun slide or the revolver support grip) keeps
// the hand: the hold waits as for a stale target (heldStep). Only an empty hand or a genuine authority
// loss (hand lease gone, other world epoch, world not ready, hands suspended, interaction disabled:
// menu, death, map change, scripted takeaway) still retires it; holds also keep their own endings.
inline bool heldDriveRefusalKeepsHand(bool holding,bool leaseLive,bool epochMatch,bool worldReady,
                                      bool handsSuspended,bool interaction){
    return holding&&leaseLive&&epochMatch&&worldReady&&!handsSuspended&&interaction;
}
}
