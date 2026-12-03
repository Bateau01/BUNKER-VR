// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R87 (r87o60/r87u60 radio, soldier_quarters RadioButton): the squeeze manifold held three contacts on the
// button (Fresh press642 contacts=3 usable=3), but by the dispatch step the solver had separated those
// fingers and only the neighbouring RadioLamp_1 (12.6 mm) was live. The squeeze contacts were only
// carried into the dispatch snapshot when NO live contact remained, so the lamp hid the button and the
// first press was refused ("grab refused: ... touched=RadioLamp_1").
//
// Rule: at the dispatch step of the same press (identity, step, edge and hand-motion guards are checked
// by the caller), a body touched in the squeeze manifold is kept beside the live contacts when it is a
// static (mass 0) body that has not moved since the squeeze, and it is not already live. Loose pickups
// and ready-surface (moving pickup) contacts keep their own dedicated handling. The selectors still judge
// every kept contact by its surface gap to the CURRENT hand (ResolvePress: <= 12 mm, or 24 mm for an
// authored actuator, and no other touched body closer), so a body the hand has left is not selected.
//
// Pure decision: the caller supplies the facts; nothing here reads the engine.
namespace bvr::press_window {
inline bool keepSqueezeContact(bool alreadyLive,float bodyMass,bool bodyMovedSinceSqueeze,bool loosePickup,bool readySurface){
    return !alreadyLive && bodyMass==0.f && !bodyMovedSinceSqueeze && !loosePickup && !readySurface;
}
}
