// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace bvr {
// R87 (user on 1783: "sometimes, moving the shotgun two-handed feels like it's colliding with
// something"; log 30940). The shotgun carrier's exact seat (native_physics.cpp exactSeatHold)
// and the shell the OTHER hand holds for loading.
//
// R84-R87 policy: while the off-hand held a shell, the seat query returned Invalid whenever that
// shell was a scan candidate (within a part's bounds + 2 cm) and not proven separated, and a live
// shell/carrier manifold or script-owned shell travel forced the carrier onto the force servo.
// Log 30940: every shoulder draw ("Native ammunition resource prepared", lines 1158, 1224, 1346)
// logged "Held seat blocked ... parts=9 state=0 bodies=0" in the same step (state 0 = Invalid, no
// body touched), the hold ended "seated=6421 coupled=3414" (line 1947), the gun sat 8-30 mm off
// the hand at 0.03-0.4 m/s while the shell pressed on it, and one shell needed 8 alignments over
// 24 s (lines 1356-1720) with depth stuck at its start while the gun receded from the shell.
//
// Policy (R22 rule: the other VR hand is never a seat obstacle; the holding hand is the authority
// over its item): the loading shell is never an obstacle to the carrier's seat and never demotes
// the carrier to the servo. During the approach it is not tested at all. In contact and during
// script-owned travel Newton keeps the real shell/receiver contact (shotgun_round_contact_157
// proxies, loading flap torque, insertion travel): the seated carrier is the fixed side and the
// shell, which the other hand always drives on its force servo, yields.
enum class LoadingShellStage : unsigned { None, Approach, Contact, Travel };
inline LoadingShellStage loadingShellStage(bool heldLoadingShell,bool travelling,bool manifold){
    if(!heldLoadingShell)return LoadingShellStage::None;
    if(travelling)return LoadingShellStage::Travel;
    return manifold?LoadingShellStage::Contact:LoadingShellStage::Approach;
}
struct LoadingShellSeatPolicy {
    bool shellIsSeatObstacle=false;   // the carrier's seat query may test or report the shell
    bool invalidatesSeat=false;       // the carrier's seat query refuses (Invalid) because of the shell
    bool forcesCarrierServo=false;    // the carrier route is forced to the force servo
    bool newtonContactKept=false;     // the real shell/receiver contact stays in Newton (shell yields)
};
inline LoadingShellSeatPolicy loadingShellSeatPolicy(LoadingShellStage stage){
    LoadingShellSeatPolicy policy;
    policy.newtonContactKept=stage==LoadingShellStage::Contact||stage==LoadingShellStage::Travel;
    return policy;
}
}
