// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// R87 (store 1801: tr-pumpsoundleft failed intermittently at its first check on epic60 r87-1801c
// and steam60 r87-1801d, passed in the other 1801 runs and in every R86 run). The free hand
// squeezes in the shotgun's pump zone while touching the gun (contacts 3-5). The pump sampler
// (shotgun script update) always refuses the press on its first sample ("Pump acquisition refused:
// why=7": the edge is not yet published by a completed hand step). On a later update the
// published edge goes to whichever script runs first: the pump sampler (passing runs: "Native pump
// grant136" 16 ms after the press) or the player's direct-grab dispatch (failing runs: "Sticky grip
// phase 0->1", a shared passive hold on the gun, "Weapon grip staging refused ... line=223").
// The slide is the more specific target and the pump zone is its readiness: while the zone is ready
// for this hand, the gun is held by the other hand, the pump is permitted and the press is still in
// its 200 ms catch, the direct-grab dispatch leaves the press to the pump.
struct PumpGrabPriorityInput {
    bool pumpSide=false;          // this hand is the pump proxy's hand
    bool otherHandHoldsGun=false; // the other hand holds the proxy's shotgun
    bool proxyFresh=false;        // the pump proxy was published within 100 ms
    bool pumpPermitted=false;     // the shotgun script offered the pump within 100 ms (eligible)
    bool pumpFree=false;          // no pump binding exists yet
    bool inZoneOrTouching=false;  // pump zone reach or slide touch (nativePumpContactReady129's rule)
    int64_t catchPress=0;         // the hand's unconsumed press within its 200 ms catch, 0 = none
};
inline bool directGrabYieldsToPump(const PumpGrabPriorityInput& in){
    return in.catchPress>0&&in.pumpSide&&in.otherHandHoldsGun&&in.proxyFresh&&in.pumpPermitted&&
        in.pumpFree&&in.inZoneOrTouching;
}
// R87 (1802 r87s60a tr-pumpsoundleft: "Pump acquisition refused: why=2 zoneMm=-1.0", the physical hand
// "stuck" 190 mm off its controller against the held shotgun, then the direct grab took the press).
// The pump zone is normally measured on the physical hand. When that hand is held back by a body of
// the shotgun the other hand holds, the player's hand is where the controller is: the tracked hand
// root within the zone counts as reaching the slide. A tracked hand elsewhere, a hand touching
// something else, or no gun in the other hand keep the physical rule (passive barrel holds unchanged).
struct PumpReachInput {
    bool trackedValid=false;      // tracked, not retained, rigid controller-driven hand target
    bool otherHandHoldsGun=false; // the other hand holds the pump proxy's shotgun
    bool touchingThatGun=false;   // this physical hand has a manifold with a body of that shotgun
    float trackedDistance=-1.f;   // tracked hand root to the slide's zone axis (m), as drawn
    float zone=0.f;               // GripTune::PumpZone (m)
};
inline bool pumpBlockedTrackedReach(const PumpReachInput& in){
    return in.trackedValid&&in.otherHandHoldsGun&&in.touchingThatGun&&
        in.trackedDistance>=0.f&&in.zone>0.f&&in.trackedDistance<=in.zone;
}
}
