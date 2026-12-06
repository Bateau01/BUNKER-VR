// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include "lifecycle.h"
#include "interaction_haptics.h"
#include "vr_math.h"
#include "entity_identity.h"

namespace bvr {
// R37 U1 row 2: called by renderNativeHands after the held render shifts (before the eyes).
void renderScriptAimReticle(uint64_t epoch);
// R37 U1 fixture probe: the aim reticle as placed this render (false when not placed).
bool scriptAimReticleDrawn(uint64_t epoch,uint64_t render,Vec3& point);
bool scriptMotionInputEnabled();
bool scriptWorldScaleSafe(uint64_t epoch);
// Value-only attachment refreshed by the accepted native SwingDoor script.
// Raw controller input still drives the hinge; this only targets the solid hand.
bool scriptDoorHandTarget(uint64_t epoch,unsigned side,Matrix& target);
// Address-only identity of the mechanism body the side's hand is anchored to
// (0 when none or stale). Safe from the Newton overlap callback; never deref.
uintptr_t scriptDoorHandWrapper(unsigned side);
// R28: the mechanism body (and latch frame) this hand released and has not
// left yet; still excluded from that hand's collision. Addresses only.
uintptr_t scriptDoorHandReleasedWrapper(unsigned side);
void setScriptHandReleased(unsigned side,uintptr_t wrapper);
uintptr_t scriptDoorHandReleasedFrame(unsigned side);
void clearScriptDoorHandReleased(unsigned side);
// H1: the anchored mechanism's own frame body a latch-tab grip may overlap
// (0 when none, stale, or no live anchor). Address-only; never deref.
uintptr_t scriptDoorHandFrameWrapper(unsigned side);
// R87e (C1): the script's player-capsule verdict for the anchored mechanism this
// update: 0 stale/unknown, 1 solid (closed, locked or blocked leaf), 2 operable
// open leaf, 3 drawer/lever/wheel. Only 3 is excluded from the player's capsule;
// 2 stays solid with its shallow contact left out of Henri's push-out
// (SoftDoorLeaves, user decision 2026-11-26); anything else is fully native.
unsigned scriptDoorHandCapsule(unsigned side);
bool scriptDesktopMirrorEnabled();
unsigned scriptVignetteMode();
unsigned scriptMovementHand();
bool scriptMovementRolesReady();
void publishScriptRoomscale(const XrRuntime& xr,const Matrix& head,const Matrix& basis,Vec3 reference);
bool consumeScriptRoomscaleRebase(uint64_t epoch,uint64_t generation,Vec3& local);
bool consumeScriptLadderCenter(uint64_t epoch);   // R88ac: once at the start of a ladder climb
bool scriptLadderActive(uint64_t epoch);           // R88ae: in the native ladder state (native turns follow Henri)
void noteRenderedHead(uint64_t epoch,const Matrix& worldHead);   // R88ac: stereo renderer's drawn head (test probe)
bool renderedHeadProbe(uint64_t epoch,Vec3* position);           // R88ac: gated read of it (VR_RenderedHeadProbe)
bool applyScriptCrouchCamera(uint64_t epoch,Matrix& camera);
bool scriptBodyAxis(uint64_t epoch,Vec3& at);
bool publishBodyAxis(uint64_t epoch,const Vec3* at);
bool refreshMeshBounds(uint64_t epoch,void* mesh);
bool scriptCameraBobCorrection(uint64_t epoch,Vec3& head,Vec3& hands);
bool scriptCameraCenterPending(uint64_t epoch,uint64_t input,bool& preserveHeight);
void scriptCameraCenterApplied(uint64_t epoch,uint64_t input);
bool scriptSmaaDesired();
bool scriptSmaaArmed();
void scriptSmaaReadiness(bool ready);
bool scriptSmoothTurning();
bool prepareScriptBridge(uintptr_t imageBase,LogFunction logger);
void stopScriptBridge();
// Private owner-thread observation at native desktop presentation boundary.
void observeScriptGunTriggerRender();
void reportScriptGunTriggerRender();
int consumeScriptGunTriggerImage();
int consumeShellLoadingImage();
unsigned consumeStereoImageRequest(unsigned& pairs);
void privateStereoEdgeGlow(unsigned eye,bool before);
void observeScriptGunTriggerCameraLease(bool restored);
// Called by the graphics owner after xrEndFrame. Cross-thread calls fail closed.
void finishScriptFrame(bool graphicsReady);
void sampleScriptMenuInput(const XrRuntime* xr);
// Explicit isolated synthetic-input session only. Never a headset/graphics
// success receipt; false during stale input, native blocking states or teardown.
bool privatePhysicalRoundSourceFrame();
bool privatePhysicalRoundSourcePresentation();
// R37 debug pass 1 (test harness): the synthetic source head (published position, VR_SetPhysical-
// SourceHeadLook rotation or identity) in its tracking space, fresh (<= 100 ms) or false.
bool privateSyntheticHeadPose(Vec3* position,Quat* rotation);
bool privateSyntheticTrigger(uint64_t epoch,unsigned side,float& trigger);
bool privateMovingShotStereoReady(uint64_t epoch);
// Explicit synthetic source only: outer physics owner before lease snapshots.
// Caller proves the current leased-hand world and an idle native boundary.
bool samplePrivatePhysicalSourceStep144(uint64_t epoch);
void publishHolsterGuideEyes(const BvrLifecycle& scene,const Matrix (&eyes)[2],const Matrix& trackingOrigin);
void sampleScriptControllers(const XrRuntime& xr,const Matrix& worldFromLocal,float nativeYaw);
const BvrLifecycle* scriptLifecycle();
// Explicit background-only fixture: synthetic XR readiness in a scoped copy,
// preserving native world, pause, inventory and cinematic authority.
bool beginInventoryProbeInput();
void endInventoryProbeInput();
void* scriptPlayerCamera();
uint64_t scriptExecutionScope();
void queueScriptHaptic(uint64_t epoch,uint64_t input,unsigned side,HapticCue cue,bool protect=false);
// Private read-only test observation (background synthetic sessions only).
unsigned privateHapticCount(unsigned side,unsigned cue);
bool privateZoneBuzz(unsigned side,unsigned route);
void flushScriptHaptics(XrRuntime* xr);
void requestTestVibration();
float scriptSubtitleDistance();
// Batch G2: the hand-held bag pose (fresh, bag open) for the bag-front panel.
bool scriptBagPose(Matrix& pose,unsigned& side);
Vec3 scriptBagDrawnPoint(Vec3 point);
bool scriptBagLaser(Vec3& from,Vec3& to);
bool scriptBagCraftRing(Vec3& anchor,float& progress);
bool scriptWorldRing(Vec3& anchor,float& progress);
bool scriptPourPreview(Vec3& anchor,Vec3& normal);
bool consumeScriptMenuImage();
bool scriptWeaponPreviewCamera(Matrix& camera);
int consumeScriptFuelImage();
// 0 = free, -1 = owned tool without fresh authority; positive = HandTool.
int scriptHandTool(uint64_t epoch,unsigned side);
// R23 sticky holding: this hand's grip as the item holds see it (closed while
// a sticky item is kept with the hand open), from the latest input sample.
float stickyGripSqueeze(unsigned side,float raw);
// R88i P1 #9 (user decision 2026-11-28 "Freeze holds"; hold_freeze.h): the headset input is lost (or
// waits for its neutral observation after the return) while holds it kept still exist. The presenter
// keeps the hand of such a hold (hidden); stepGameplayHolds keeps its authority (holdFreezeAuthority:
// pause, cinematics, inventory, authored body states, world changes and motion-off still end it).
bool holdFreezeActive(uint64_t epoch);
// R88u (user decision 2026-12-01): a gameplay render that leaves stereo in the same world (save-lamp fade, pause menu,
// item box/journal, flat cutscene frame) begins the freeze for the current holds before the hands are retired; the
// authority now also covers pause, inventory and cinematics (not death clips or hidden scene hands, never a world
// change). Returns whether a freeze is active (the presenter then keeps the hands of kept holds).
bool beginSuspensionHoldFreeze();
bool holdFreezeAuthority(uint64_t epoch);
// R88v: the hold step begins the render's suspension hold freeze when interaction drops for a gameplay suspension.
bool beginGameplaySuspensionHoldFreeze(uint64_t epoch);
// This hand's current hold is the one the freeze kept (under the freeze's native authority terms).
bool holdFreezeKeepsHold(uint64_t epoch,unsigned side);
// R88j: a hand-owned mechanism grip (door/lever/wheel/drawer/push/tear anchor, pump slide, plunger) kept by
// the freeze: Frozen during the loss (the presenter keeps that hand's lease, hidden); Settling = frozen or
// the bounded window after the return (the pump binding and contact proxy keep their identity meanwhile).
bool holdFreezeMechanismFrozen(uint64_t epoch,unsigned side);
bool holdFreezeMechanismSettling(uint64_t epoch,unsigned side);
// R23 ripcord: the cord is held by a hand that also holds an item; which
// authored pull (0 plain, 1 Henri's gun pull) its fingers display.
bool scriptItemHandCordPose(uint64_t epoch,unsigned side,unsigned& clip);
// SOMA H31 release velocity of the current accepted controller sample at a
// world point, with the H28 physical-release caps (throw_release.h).
struct ThrowReport;
bool physicalReleaseMotion(uint64_t epoch,unsigned side,Vec3 point,Vec3& velocity,Vec3& angular,ThrowReport* report);
// Fresh native held gun identity for display only, independent of neutral
// action rearm. Never creates an input/tool/fire ticket or engine reference.
bool scriptGunDisplayOwner(uint64_t epoch,unsigned& kind,EntityIdentity& item);
bool scriptShellTravelOwned(uint64_t epoch,unsigned shellSide,uint64_t shellTicket,const EntityIdentity& gun);
bool scriptRevolverSupportReady(uint64_t epoch,unsigned side,EntityIdentity& owner);
// Physical hand role is independent from the game's native logical right slot.
// Unknown/stale ownership returns2; this query grants no interaction.
unsigned scriptGunPhysicalHand(uint64_t epoch,unsigned kind);
// Owner-thread view-model publication from accepted physical display only.
// No callback, inventory/physics change, controller sample or action grant.
bool publishScriptGunDisplay(uint64_t epoch,unsigned kind);
void reportScriptShotgunPumpPresented(uint64_t epoch);
// R35: the engine's current screen-fade alpha (0..1), for the eye the engine does not fade.
float nativeScreenFadeAlpha();
bool readScriptPumpDrawnBone(uint64_t epoch,uint64_t render,Matrix& bone);
bool placeScriptPumpPin(uint64_t epoch,const Vec3& position);
bool beginScriptGunDisplayFrame();
void endScriptGunDisplayFrame();
// Private native-hand fixture: actual warm hand body, synthetic input and
// temporary lantern frame. Does not call charge or inventory callbacks.
bool probeScriptLanternGrip(uint64_t epoch);
}
