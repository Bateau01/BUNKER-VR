// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include "vr_math.h"
#include "hand_servo.h"
#include "hand_solver_guard.h"
#include "hand_idle.h"
#include "native_collision_query.h"
#include "entity_identity.h"
#include "hand_press_identity.h"
namespace bvr {
// Engine/script owner only, outside Newton update. Caller supplies a fresh
// permitted room request and must synchronously rebase the scripted body and
// tracking origin by accepted. Native active-camera/model routes fail closed.
bool moveNativeRoomscale(uint64_t epoch,void* player,void* world,const Vec3& request,Vec3& accepted);
// Exact contacted-shotgun mechanism lease. Native script eligibility is
// required for each sample; a requested pose alone cannot acquire or move it.
enum class PumpPoseCommit136 {None,Waiting,Partial,Complete,Ready,Blocked,Invalid};
bool sampleNativePumpGrip136(uint64_t epoch,const EntityIdentity& gun,const Matrix& parent,
                            float current,bool eligible,float& position);
bool nativePumpGripHeld136(uint64_t epoch,const EntityIdentity& gun);
unsigned nativePumpLiveBits136();
bool nativePumpGripInput136(uint64_t epoch,unsigned side,uint64_t hand);
// R35: the current slide grip is display-only (production physical shotgun).
bool nativePumpDisplayGrip353();
// R37 U2 row 3: the slide hand's side while a two-hand aim is armed (else 2), and this render's
// controller pose of that hand (published before the primary hand renders).
unsigned nativePumpDisplaySide();
void setNativeTwoHandAimSupport(uint64_t epoch,const Matrix& pose);
// R37 U2 row 12: this hand is the passive (second) hand on a body the other hand drives.
bool nativeHeldPassive(uint64_t epoch,unsigned side);
bool nativePumpDisplayCarrier353();
bool nativeDisplayForeEndHand353(uint64_t hand);
void releaseNativePumpDisplayGrip353(const char* reason);
bool readNativePumpDisplayHand353(Matrix& hand);
bool readNativePumpGrip136(uint64_t epoch,unsigned& phase,uint64_t& revision,bool& authoredWarm);
// Private read-only, current binding values in world axes; no engine handles.
bool readNativePumpWithdrawal148(uint64_t epoch,Vec3& normal,Vec3& travel);
bool nativePhysicalMechanismBusy139(uint64_t epoch,unsigned side);
// R88j (hold_freeze.h mechanism records): the hand ticket of this side's ACTIVE pump slide grip, 0 otherwise.
uint64_t nativePumpFreezeKey(uint64_t epoch,unsigned side);
void publishNativeHandClosing(uint64_t ticket,unsigned applied,unsigned requested);
bool beginNativeDirectGrabDispatch(uint64_t epoch,unsigned side);
void rememberReadySurfaceContact(unsigned side,uint64_t ticket,uint64_t step,uint64_t revision,void* body,bool loosePickup);
// R17 zone curl catch: the current press, claimable for 200 ms (0 = none).
int64_t readNativeGripCatch(uint64_t epoch,unsigned side);
bool consumeNativeGripCatch(uint64_t epoch,unsigned side,int64_t press);
PumpPoseCommit136 stageNativePumpPose136(uint64_t hand,unsigned fit,bool requestedPump,
                                       const Matrix (&desired)[19]);
void initializeNativePhysics(uintptr_t base,LogFunction logger);
// Ammo-only native cylinder contact for the current owned physical revolver
// round. No acquisition, inventory or insertion permission is granted.
bool updateNativeRevolverRoundContact126(uint64_t epoch,void* world,const EntityIdentity& gun,const Matrix& cylinderWorld);
bool updateNativeShotgunRoundContact157(uint64_t epoch,void* world,const EntityIdentity& gun,unsigned part,const Matrix& boneWorld);
void clearNativeShotgunRoundContact157(uint64_t epoch,const EntityIdentity& gun);
void clearAllNativeShotgunRoundContact157();
bool readNativeShotgunRoundContact157(uint64_t epoch,unsigned& active,uint64_t& created,uint64_t& destroyed,uint64_t& queries);
bool readNativeShotgunRoundTouch157(uint64_t epoch,unsigned& firstJointPoints,uint64_t& step);
// New contact-driven loading stroke. No inventory or insertion grant. The
// script composes this angle with the original carrier/guard pump poses.
bool updateNativeShotgunLoadingFlap164(uint64_t epoch,void* world,const EntityIdentity& gun,
                                     bool permitted,float current,float& next);
void clearNativeShotgunLoadingFlap164();
bool captureNativeGunContact160(uint64_t epoch,unsigned source);
void clearNativeRevolverRoundContact126(uint64_t epoch,const EntityIdentity& gun);
bool updateNativeRevolverChamberContact127(uint64_t epoch,const EntityIdentity& gun,unsigned chamber,
    bool occupied,const Matrix& boneWorld);
bool readNativeRevolverChamberContact127(uint64_t epoch,unsigned chamber,Matrix& bodyWorld,uint64_t& queries);
bool updateNativePumpContact129(uint64_t epoch,const EntityIdentity& gun,const Matrix& boneWorld);
void clearNativePumpContact129(uint64_t epoch,const EntityIdentity& gun);
void clearNativePumpContactScript129(uint64_t epoch,const EntityIdentity& gun);
void clearAllNativePumpContact129();
bool nativePumpContactReady129(uint64_t epoch,const EntityIdentity& gun,const Matrix& parent);
bool readNativePumpContact129(uint64_t epoch,Matrix& pose,uint64_t& queries,uint64_t& created,
    uint64_t& destroyed,uint64_t& invalid);
// Private actual-HPL contact research only. No acquisition or input grant.
bool updateNativeFineCylinderProbe118(uint64_t epoch,void* world,const EntityIdentity& gun,
    const Matrix& cylinderWorld,void* roundBody,void* roundOwner,
    const EntityIdentity& round,const EntityIdentity& bodyID);
void clearNativeFineCylinderProbe118();
bool nativeFineCylinderDiagnostic119(); // value-only private capture gate
unsigned readNativeFineCylinderProbe118(uint64_t epoch,Matrix& pose,uint64_t& queries,
    uint64_t& created,uint64_t& destroyed,uint64_t& invalid,uint64_t& bodyQueries);
// Private owner-thread diagnostic; invalid/unsupported input returns 999m.
float probeNativeCasingSurfaceGap(uint64_t epoch,void* world,void* body);
enum class GunIndexCommit {Invalid,Blocked,Waiting,Ready,Staged};
// Index-only authored gun articulation. Retains body/joint identity; a staged
// collider cannot be accepted until a subsequent successful native step.
GunIndexCommit stageNativeGunIndex(uint64_t ticket,unsigned kind,bool pressed);
void sampleSupportedShell(uint64_t epoch,unsigned side,bool eligible,const Matrix& mouth,const Matrix& actual);
void presentSupportedShell(uint64_t epoch,unsigned side,uint64_t hand);
bool nativeGunIndexPoseValidated(uint64_t ticket);
bool gunGripContinuesAfterGap(uint64_t epoch,unsigned side,uint64_t generation,uint64_t previous,uint64_t now);
bool prepareNativePhysicsHooks();
void publishNativeHeldSaveSnapshot();
void clearNativeHeldSaveSnapshot();
bool nativeHandHoldsEntity(uint64_t epoch,unsigned side,const EntityIdentity* entity);
bool nativeReseatHeld(uint64_t epoch,unsigned side,const Matrix& correction);
bool nativeAnalogRolesIdle(unsigned side);
bool nativeAnalogRolesIdleForEmptyGrip(unsigned side);   // R88ad: ignores a settled owner of the other hand
bool verifyNativeHandShapes(uint64_t epoch,unsigned fit,void* world);
// Explicit private-profile persistence diagnostic; no production replacement.
int probeNativeRoundShape(uint64_t epoch,void* world,void* body,void* owner,bool replace);
bool nativeRoundPhysicsAvailable();
// Prepared after accepted handoff and fresh full IDs. Reserve never debits.
uint64_t prepareNativeRoundResource100(uint64_t epoch,unsigned side,uint64_t source,uint64_t held,
    void* world,void* body,void* owner,const EntityIdentity& ownerID,const EntityIdentity& bodyID);
bool commitPreparedNativeRoundResource100(uint64_t epoch,uint64_t permit);
uint64_t prepareNativeEjectedRound113(uint64_t epoch,const EntityIdentity& weapon,unsigned profile,
    void* world,void* body,void* owner,const EntityIdentity& ownerID,const EntityIdentity& bodyID);
bool commitNativeEjectedRound113(uint64_t epoch,uint64_t permit,const EntityIdentity& weapon);
bool nativeHandPointMotion113(uint64_t epoch,unsigned side,Vec3 point,Vec3& velocity,Vec3& omega);
// Explicit private native-body perturbation; never a gameplay action grant.
bool consumeNativeRound113(uint64_t epoch,unsigned side,uint64_t held,void* world,void* body,void* owner,
    const EntityIdentity& ownerID,const EntityIdentity& bodyID,bool commit);
bool nativeWorldRoundCandidate397(uint64_t epoch,void* world,unsigned index,
    EntityIdentity& owner,EntityIdentity& body,Matrix& bodyPose);
uint64_t nativeLooseBoreGuideStep(uint64_t epoch,void* world,const EntityIdentity& gun,
    const EntityIdentity& owner,const Matrix& round,const Matrix& socket,unsigned chamber,
    uint64_t lastStep,bool sameRound,float& dt);
bool consumeNativeWorldRound397(uint64_t epoch,void* world,void* body,void* owner,
    const EntityIdentity& ownerID,const EntityIdentity& bodyID,bool commit);
void finishNativeRoundResourceScope100(uint64_t scope);
// Fresh full IDs + genuine native restoration + committed entity marker.
// This never debits inventory and never grants from a filename/saved flag alone.
bool refreshNativeRoundResource112(uint64_t epoch,void* world,void* body,void* owner,
    const EntityIdentity& ownerID,const EntityIdentity& bodyID);

// Private same-script-scope collision provenance; full value ID only.
bool readPrivateSourceBlocker(uint64_t epoch,unsigned index,EntityIdentity* body);
bool nativeRoundSaveProbeEnabled();
// Synchronous native creation/load configuration for exact mod-owned round only.
// No gameplay-input authorization, native pointer cache or resource mutation.
int configureNativeRoundShape(uint64_t epoch,void* world,void* body,void* owner);
// Synchronous construction for the exact mod-owned six-body revolver carrier.
// Caller keeps the complete assembly inactive until its separate commit.
bool configureNativeRevolverCarrierShapes(uint64_t epoch,void* world,void* owner);
bool configureNativeSoldierGunShapes(uint64_t epoch,void* world,void* owner);
bool configureNativeShotgunCarrierShapes(uint64_t epoch,void* world,void* owner);
// Fresh construction/activation gate. Held-body flags intentionally differ.
bool inspectNativeRevolverCarrier(uint64_t epoch,const EntityIdentity& owner,bool active);
bool inspectNativeShotgunCarrier(uint64_t epoch,const EntityIdentity& owner,bool active);
bool driveNativeShotgunCarrierBone(uint64_t epoch,const EntityIdentity& owner,unsigned part,const Matrix& local);
bool nativeShotgunCarrierBoneAtPose(uint64_t epoch,const EntityIdentity& owner,unsigned part,const Matrix& local);
bool readNativeShotgunPumpPosition(uint64_t epoch,const EntityIdentity& owner,float& progress);
unsigned shotgunForeEndMode(uint64_t epoch,const EntityIdentity& owner,bool permitted);
bool nativeForeEndGrip(uint64_t epoch,unsigned side,uint64_t hand);
// Model-origin body target relative to the physical frame, in metres.
bool driveNativeRevolverCarrierPart(uint64_t epoch,const EntityIdentity& owner,unsigned part,const Matrix& relative);
// Native local bone matrices retain skeleton scale. Conversion cancels it
// against the exact supported bind frames, not an assumed HPL unit factor.
bool driveNativeRevolverCarrierCylinder(uint64_t epoch,const EntityIdentity& owner,
    const Matrix& cylinder,const Matrix& release);
bool driveNativeRevolverCarrierBone(uint64_t epoch,const EntityIdentity& owner,
    unsigned part,const Matrix& local);
uint64_t beginNativeRevolverAux(uint64_t epoch,const EntityIdentity& owner,bool weights,bool layers);
bool addNativeRevolverAux(uint64_t epoch,const EntityIdentity& owner,uint64_t token,
    unsigned clip,float time,float weight,bool loop);
bool commitNativeRevolverAux(uint64_t epoch,const EntityIdentity& owner,uint64_t token);
uint64_t beginNativeShotgunAux(uint64_t epoch,const EntityIdentity& owner,bool weights,bool layers);
bool addNativeShotgunAux(uint64_t epoch,const EntityIdentity& owner,uint64_t token,
    unsigned clip,float time,float weight,bool loop);
bool commitNativeShotgunAux(uint64_t epoch,const EntityIdentity& owner,uint64_t token);
bool nativeRevolverCarrierCylinderAtPose(uint64_t epoch,const EntityIdentity& owner,
    const Matrix& cylinder,const Matrix& release);
bool readNativeRevolverCarrierPose(uint64_t epoch,const EntityIdentity& owner,Matrix& pose);
bool readNativeRevolverChamber(uint64_t epoch,const EntityIdentity& owner,unsigned chamber,Matrix& pose);
bool readNativeWeaponDisplayFrame(uint64_t epoch,unsigned side,uint64_t hand,const EntityIdentity& owner,unsigned kind,Matrix& pose);
bool readNativeShotgunCarrierPose(uint64_t epoch,const EntityIdentity& owner,Matrix& pose);
bool sampleShotgunPumpSurface(uint64_t epoch,const EntityIdentity& owner,Matrix& pose);
bool readShotgunPumpPresentation(uint64_t epoch,const EntityIdentity& owner,Matrix& expectedSurface,float& bodyErrorMm);
unsigned nativeRevolverCarrierHand(uint64_t epoch,const EntityIdentity& owner);
unsigned nativeShotgunCarrierHand(uint64_t epoch,const EntityIdentity& owner);
// Value-only final-hand release/ownership-cleanup receipt; no inventory mutation.
// The dispatcher must separately follow the native OnDrop/removal contract.
uint64_t readNativeWeaponRelease(uint64_t epoch,const EntityIdentity& owner,unsigned& side);
bool consumeNativeWeaponRelease(uint64_t epoch,const EntityIdentity& owner,uint64_t receipt);
// Returned compound owns all 24 children. Transfer it to one HPL body or
// release it through HPL DestroyShape while the same world is alive.
void* createNativeHandShape(uint64_t epoch,unsigned fit,void* world,const Matrix (&local)[19],Vec3& extent,float margin=0);
// Opaque generation ticket; native destruction invalidates it before callbacks.
// New bodies stay non-colliding until a complete outer physics step returns.
uint64_t createNativeHandBody(uint64_t epoch,unsigned fit,void* world,const Matrix (&local)[19],const Matrix& pose);
bool nativeHandWorldReady(uint64_t epoch,void* world);
// Private read-only native camera-space query attribution. Not permission.
int probeNativeGunAimSpace(uint64_t epoch,void* world,void* shape,const Matrix* pose);
// Native camera-space obstruction, excluding only current player hand leases.
int nativeGunAimSpace(uint64_t epoch,unsigned kind,void* world,void* shape,const Matrix* pose);
// Private synchronous native ray visibility measurement; never changes filters.
void probeNativeGunSelfRay(uint64_t epoch,unsigned kind,uint64_t hand);
bool probeNativeGunRaySegment(uint64_t epoch,unsigned kind,Vec3* start,Vec3* dir);
int probeNativeGunRayHand(uint64_t epoch,void* body);
int probeNativeRayCharacter(uint64_t epoch,void* world,void* body);
// BulletHandler-only synchronous ray; native fallback when no live hands.
void* nativeProjectileClosestBody(uint64_t epoch,void* world,const Vec3* start,const Vec3* dir,float length,float* distance,Vec3* normal);
// Owner-thread only. Source is an opaque full entity ID; the left-hand lease
// supplies the current physics world. Grip ownership disables self-contact.
bool updateNativeFlareContact(uint64_t epoch,const EntityIdentity& source,const Matrix& pose,bool enabled);
bool updateNativeFlareContactFor(uint64_t epoch,const EntityIdentity& source,const Matrix& pose,bool enabled,unsigned side);
void clearNativeFlareContact();
bool updateNativeHealthContact(uint64_t epoch,const EntityIdentity& source,unsigned part,const Matrix& pose,bool enabled);
bool updateNativeHealthContactFor(uint64_t epoch,const EntityIdentity& source,unsigned part,const Matrix& pose,bool enabled,unsigned side);
void clearNativeHealthContact();
bool probeNativeHealthContact(uint64_t epoch,const EntityIdentity& source,const Matrix& pose);
// R12 #1: refresh (or clear, door==nullptr) a hand-only door handle proxy slot 0..3.
// R13 #14: twelve hand-only handle proxy boxes (a pull handle is a bar and
// its posts, so several boxes per handle; scripts/handle_proxies.hps).
constexpr unsigned handleProxySlotCount=12;
// R14 remote grab (SOMA S26HD/HG; remote_grab.inc).
void setRemoteGrabMode(unsigned mode);
unsigned remoteGrabMode();
unsigned queryRemoteGrabCandidates(uint64_t epoch,unsigned side,Vec3 origin,Vec3 dir,void* keep);
// R15: the player's own character body, skipped by the remote sight rays.
bool setRemoteGrabSelf(uint64_t epoch,void* body);
void* readRemoteGrabCandidate(uint64_t epoch,unsigned side,unsigned index,Vec3& point);
bool beginRemotePull(uint64_t epoch,unsigned side,void* wrapper,bool readable);
void* remotePullWrapper(uint64_t epoch,unsigned side);
void stepRemotePulls(void* world,float delta);
void stepWorldSize(void* world);
bool remoteCatchActive(unsigned side,uint64_t ticket);
void retireRemoteGrabWorld(void* world);
bool updateNativeHandleProxy(uint64_t epoch,unsigned slot,void* door,const Matrix& pose,Vec3 size);
bool probeNativeFlareContact(uint64_t epoch,const EntityIdentity& source,const Matrix& pose);
uint64_t nativeHandPhysicsStep(uint64_t ticket);
float nativeHandStepSeconds(uint64_t epoch,uint64_t ticket);
uint64_t createClearNativeHandBody(uint64_t epoch,unsigned fit,void* world,const Matrix (&local)[19],const Matrix& pose);
// Owner-thread release request, flushed after an outer step if called in one.
void requestNativeHandRelease(uint64_t ticket);
// Retry deferred restoration even while the owning world's simulation is
// paused. Engine thread only, outside script acquisition and native traversal.
void flushNativeHandReleases();
void cancelNativeHandCandidate(uint64_t epoch,unsigned side);
bool setNativeHandBodyContacts(uint64_t ticket,bool enabled);
bool releaseNativeHandBody(uint64_t ticket);
// Only target/input fields are accepted; physical state is read by the owner
// immediately before the solver. Input must be refreshed at least every 100ms.
bool driveNativeHandBody(uint64_t ticket,const HandIdleInput& request,HandServoMode mode);
bool relocateNativePlayerGrips(uint64_t epoch,void* world,const Matrix& warp);
// Owner-thread only, no caller-supplied target. Capture a warmed current body
// once, retain its safe target with real collision but no grip/input authority.
// Refuses a hand that owns a world prop. Same lifecycle and 100ms freshness.
bool retainNativeHandBody(uint64_t ticket);
bool nativeHandBodyRetained(uint64_t ticket);
bool beginNativePlayerBodies(uint64_t epoch,void* world,unsigned count);
bool addNativePlayerBody(uint64_t epoch,void* body);
bool endNativePlayerBodies(uint64_t epoch);
// Clear is the only result permitting expansion; incomplete scans fail closed.
ShapeQuery queryNativeHandShape(uint64_t epoch,void* world,void* shape,const Matrix& pose,unsigned side=2);
// Private synthetic-source route query. Value output only: 0 planning,
// positive waypoint count ready; -1 invalid, -2 blocked, -3 starts in contact.
// Does not move bodies or issue inputs. Full native collision remains active.
// Private input driver: 0 planning, positive waypoint count, -1 invalid,
// -2 blocked, -3 starting contact, -4 unavailable fresh input (no query).
// Opt-in read-only228operations: index MAX-3 copies both current hand shapes;
// MAX-4 requires a real peer-hand contact. No route-cache mutation;1copied,
//0awaiting contact,-1invalid,-4fresh input unavailable. No pointers retained.
int readNativePrivateHandRoute214(uint64_t epoch,unsigned side,const Matrix& goal,unsigned index,Matrix& point);
int readNativePrivateHandClearance214(uint64_t epoch,unsigned side,const Matrix& pose);
bool readNativePrivateHandEscape214(uint64_t epoch,unsigned side,Matrix& goal);
// Cache the requested compound and its 3mm margin shell. Rechecks use the
// current physical root; a Clear result alone does not replace the body.
ShapeQuery prepareNativeHandPose(uint64_t ticket,unsigned fit,const Matrix (&local)[19]);
enum class HandPoseCommit {Deferred,Staged,Restored,Lost};
bool openReleasedPumpFingers(uint64_t hand,unsigned fit,const Matrix (&desired)[19]);
// Passive authored fingers only. No item/action ownership or root override.
bool nativeCylinderPalmRequested181(uint64_t epoch,uint64_t hand,bool active);
HandPoseCommit rebuildNativeCylinderPalm181(uint64_t& hand,unsigned fit,const Matrix (&local)[19]);
// Free-hand only. Ticket changes when a body is replaced; the visual pose must
// remain unchanged until readNativeHandBody reports warmed=true.
HandPoseCommit rebuildNativeHandPose(uint64_t& ticket,unsigned fit,const Matrix (&local)[19]);
bool readNativeHandBody(uint64_t ticket,HandBodyState& state,Matrix (&local)[19],bool& warmed);
// Owner-thread read-only copies; no target mutation or acquisition authority.
bool readNativeHandDrive151(uint64_t epoch,unsigned side,Matrix& physical,Matrix& target,Vec3& velocity,Vec3& omega);
struct NativeHandTouch {void* body=nullptr;Vec3 position{},normal{};};
// Separate exact cylinder/free-left-hand contact; never grants native item use.
bool updateNativeCylinderHandContact167(uint64_t epoch,const EntityIdentity& gun,const Matrix& parent,const Matrix& frame,bool active);
void clearNativeCylinderHandContact167();
bool nativeCylinderPressure167(uint64_t epoch,const EntityIdentity& gun);
bool nativeCylinderTurnContact(uint64_t epoch,const EntityIdentity& gun,Vec3* point=nullptr,bool turning=false,bool maintaining=false);
bool nativeCylinderTravel167(uint64_t epoch,const EntityIdentity& gun,bool closing,float current,
    float wanted,float angle,const Matrix& parent,float& accepted);
// Complete CURRENT-step manifold, not a proximity query or permission to grab.
// Zero-mass props remain eligible for later native CanInteract semantics.
// Borrowed bodies may only be consumed synchronously before any engine call
// which can update/destroy the world. Do not cache pointers across steps.
bool readNativeHandTouches(uint64_t ticket,uint64_t expectedStep,
                           NativeHandTouch (&out)[128],unsigned& count,bool includeSqueeze=false);
// Synchronous script reads must retain ticket + step + destruction revision.
// Any native body/world destruction invalidates the entire pending selection.
uint64_t nativeHandTouchRevision();
// -1 means invalid/incomplete; zero is a complete empty manifold.
int readNativeHandTouchCount(uint64_t ticket,uint64_t step,uint64_t revision);
// R87 (press_window_contact.h): the live count plus the squeeze-manifold static bodies kept for the
// dispatch step of the same press, listed after the live ones (indices >= the live count). Press selector only.
int readNativeHandPressTouchCount(uint64_t ticket,uint64_t step,uint64_t revision);
void* readNativeHandTouch(uint64_t ticket,uint64_t step,uint64_t revision,
                          unsigned index,Vec3* position);
// R37 debug 2d (row 19): the loose round a press on this step would be offered under Henri's
// authored pinch (floor pickup with the hand held up by the world); null when none (READY tick).
void* readNativeFloorRoundReady(uint64_t ticket,uint64_t step,uint64_t revision);
// R37 debug 2d (world-carried key ride, key_lock.hps): the script places the held body of `owner`
// held by `side` exactly at `bodyPose` on the next hand steps (fresh 100 ms); the held render shift
// leaves it at its physics pose while this is live. False when that hand does not hold `owner`.
bool setNativeHeldTargetOverride(uint64_t epoch,unsigned side,const EntityIdentity& owner,const Matrix& bodyPose);
// The warmed physical hand body wrapper of this epoch's side, for a native
// script shape check (tripwires). Null outside an interaction-ready world.
void* nativeHandPhysicsBody(uint64_t epoch,unsigned side);
void sampleNativeFlourish(unsigned side,const XrRuntime& xr,const Matrix& worldFromLocal);
bool updateRevolverBalancePermission(uint64_t epoch,const EntityIdentity& owner,bool permitted);
void noteRevolverHolsterReady(unsigned side,bool ready);
void sampleNativeHandGrip(uint64_t ticket,uint64_t inputEpoch,int64_t frame,bool active,float squeeze,float trigger=0);
// Separate continuity feed for an already-owned inventory tool. It cannot
// publish a world contact-grab edge.
void sampleNativeInventoryGrip(uint64_t ticket,uint64_t inputEpoch,int64_t frame,bool active,float squeeze);
// R87 S1: a grip opened while this hand's pose is missing (analog input live) releases its hold.
bool releaseNativeHeldGripWithoutPose(uint64_t ticket,uint64_t inputEpoch,int64_t frame,float squeeze);
// R87 C1 private fixture only (stallrollback): reject this hand's next completed step as a solver
// rollback does; its target stays cleared until the following step's held update.
bool requestPrivateHeldStepReject(unsigned side);
// R87 private fixture only (stallrollback ":stall:refused"): refuse the next `drives` hand drives.
bool requestPrivateHeldDriveRefusal(unsigned side,unsigned drives);
// R87: whether a refused drive keeps this holding hand (held_tool_gap.h heldDriveRefusalKeepsHand).
bool nativeHeldDriveRefusalKeepsHand(uint64_t epoch,unsigned side,uint64_t ticket);
// Caller must consume a source-specific authorized inventory handoff first.
uint64_t transferNativeInventoryBody(uint64_t epoch,uint64_t inputEpoch,unsigned side,void* world,void* body,void* owner);
// Source-specific internal left-round route. Caller must own authorization and
// exact inventory debit; no public script acquisition endpoint is supplied here.
uint64_t transferNativeRoundBody(uint64_t epoch,uint64_t inputEpoch,void* world,void* body,void* owner);
int64_t readNativeHandGripEdge(uint64_t ticket,uint64_t step);
bool consumeNativeHandGripEdge(uint64_t ticket,uint64_t step,int64_t edge);
bool nativeHandGripHolding(uint64_t ticket,uint64_t inputEpoch,int64_t acquisitionPress);
// R23: opaque key of a sticky (non-throwable item) physical hold, 0 = none.
uint64_t nativeStickyHoldKey(uint64_t epoch,unsigned side);
// R88g: the other hand holds the same gun; a kept gun may be handed over by a release.
bool nativeStickyHandOverReady(uint64_t epoch,unsigned side);
// R23b: draw an exactly seated one-hand hold at this render's tracked hand
// (visual only; restored from Newton by restoreNativeHeldRenderShifts at the
// end of the render frame). shifted = the hand root to display.
bool renderNativePumpPresentation(uint64_t epoch,unsigned side,const Matrix& controller,Matrix& hand,Vec3& slidePosition);
bool nativeShotgunForeEndTransferReady(uint64_t epoch,unsigned firingSide);
bool refreshNativeHingeBrace(uint64_t epoch,void* joint,void* body,void* parent);
void clearNativeHingeBrace(uint64_t epoch,const EntityIdentity& id);
bool applyNativeHeldRenderShift(uint64_t epoch,unsigned side,uint64_t hand,const Matrix& visual,const Matrix& tracked,Matrix& shifted,
                                const Matrix* previousHand,const Matrix* previousController,const Matrix* drawnPeer);
void beginRevolverVisualKick(uint64_t epoch,unsigned side,const Matrix* shot);
void noteFreePropContact(uint64_t epoch,const EntityIdentity* body);
void restoreNativeHeldRenderShifts();
// R36 fixture probe (read-only, weapon_carrier_assembly.inc): the drawn j_pump bone in the
// drawn j_trench_shotgun frame, sampled once per render after the hands.
void sampleNativeShotgunDrawnParts(uint64_t epoch);
bool markPrivateRevolverSprint(uint64_t epoch,int32_t update,bool running);
void samplePrivateRevolverDrawnParts(uint64_t epoch,bool fullProximity,const Matrix (&controllers)[2]);
// R36 fixture probe (read-only): the physically held item's body matrix as drawn this render.
bool readNativeHeldDrawnItem(uint64_t epoch,unsigned side,Matrix& item);
// R37 U1: the held body's Newton pose (never render-shifted); the corrections this /
// the last render applied to `side`'s hold (identity when none).
bool readNativeHeldNewton(uint64_t epoch,unsigned side,Matrix& item);
// R37 debug pass 1 (fixture probe, read-only): a mesh entity's bone world matrix (+0x7c) by name.
bool readNativeMeshBoneWorld(void* mesh,const char* name,Matrix& out);
Matrix nativeHeldDrawnCorrection(uint64_t epoch,unsigned side,bool* applied=nullptr);
Matrix nativeHeldLastCorrection(uint64_t epoch,unsigned side);
// R37 U1 row 2: the frame body's Newton pose of a live VR weapon assembly (no grip gates).
bool readNativeWeaponFrameNewton(uint64_t epoch,const EntityIdentity& owner,unsigned kind,Matrix& pose);
bool readNativeShotgunDrawnProbe(uint64_t epoch,bool reset,unsigned* renders,float* spreadMm,float* alongMm,float* frameMm);
// R27: the correction applied this render to `side`'s hold (false if none).
bool nativeHeldRenderCorrection(uint64_t epoch,unsigned side,Matrix& correction);
// R27: an empty, contact-free hand whose shape is clear at `tracked` (and on
// the way from `physical`) may be drawn there instead of at its physics pose.
bool nativeHandFreeAtPose(uint64_t epoch,unsigned side,uint64_t hand,const Matrix& physical,const Matrix& tracked,
                          bool carriedTool=false,const EntityIdentity* supportRevolver=nullptr,bool holdingFlarePlug=false,bool unoccupiedHand=false);
bool nativeAcceptedRevolverSupport(uint64_t epoch,unsigned side,uint64_t hand,EntityIdentity& owner);
// R37 U6 (L7) read-only cost counters of the free-hand static sweep in nativeHandFreeAtPose
// since the last reset: field 0 calls that ran the query, 1 total ms, 2 max ms, 3 pair tests,
// 4 shape queries (poses), 5 calls answered from the 25 ms result cache, 6 bodies scanned.
float readNativeFreeSweepStat(unsigned side,unsigned field);
void resetNativeFreeSweepStats();
// R37 U6 (L7) private bench: the same query at `pose` (mode 0 = 1446 full query, 1 = first hit +
// last blocker first); mean ms per query, number of blocked results, pair tests.
bool benchNativeFreeSweep(uint64_t epoch,unsigned side,const Matrix& pose,unsigned repeats,unsigned mode,float& ms,unsigned& hits,unsigned& pairs);
// The hand to render first (the driving hand of a two-hand item), else 0.
unsigned nativeHeldRenderFirstSide(uint64_t epoch);
// Current owner-thread continuity observation outside physics/destruction.
// This reads an existing physical press without consuming or publishing an
// acquisition edge. Native permission/source authorization remain separate.
bool readNativeHandPressIdentity(uint64_t ticket,NativeHandPressIdentity& out,bool sourceDiagnostic=false);
class InventoryPoseGrant;
struct InventoryPoseBinding;
enum class InventoryPoseCommit {Invalid,Waiting,Blocked,Staged,Restored,Ready};
// Internal source transaction; the caller must have bound native inventory
// permission to the exact source event and observe every subsequent input.
// This changes only the hand pose. It neither acquires nor debits an item.
InventoryPoseCommit stageNativeInventoryPose(InventoryPoseGrant& source,uint64_t token,
                                             uint64_t& hand,unsigned fit);
// One source-bound continuity adoption after the new native hand warms. No
// world-contact edge, item handoff, inventory debit or success haptic is issued.
bool adoptNativeInventoryPose(InventoryPoseGrant& source,uint64_t token,
                              const InventoryPoseBinding& binding,uint64_t hand);
// Validates actor/body identity and canonical live collider before consuming
// the source grant. One native handoff; never retries against another actor.
uint64_t transferNativeSourceRoundBody(InventoryPoseGrant& source,uint64_t token,
    const InventoryPoseBinding& binding,const EntityIdentity& expectedBody,
    uint64_t hand,void* world,void* body,void* owner);
// Synchronous callback fence; consumes the fresh press exactly once on success
// but never changes body properties. The caller must first establish native
// permission and must finish the returned token on every dispatcher exit.
uint64_t beginNativeGrabIntent(uint64_t ticket,uint64_t step,uint64_t revision,unsigned index,void* interactionBody);
// R24 #5: revolver support grip zone (native_physics.cpp). The target is the held
// revolver's frame body; the intent consumes the fresh 200 ms grip catch.
bool supportZoneTarget(uint64_t epoch,unsigned side,EntityIdentity* body);
uint64_t beginNativeSupportZoneIntent(uint64_t epoch,unsigned side,void* interactionBody);
uint64_t beginNativeWeaponPickup(uint64_t intent);
// R37 debug 2a item 8: the releasing hand ignores the thrown body for 100 ms (native ThrowProp window).
bool excludeThrownFromHand(uint64_t epoch,unsigned side,void* body);
// R87d: a body spawned at a releasing hand starts in the player-capsule release
// quarantine (player_capsule_exclusion.h); owner thread, outside NewtonUpdate.
bool excludeSpawnFromPlayerCapsule(uint64_t epoch,void* body);
uint64_t beginNativeWeaponDraw(uint64_t epoch,unsigned side,unsigned kind,const EntityIdentity& source,Matrix* placement);
uint64_t nativeGunRestoreSerial326();
uint64_t beginNativeRestoredWeaponDraw325(uint64_t epoch,unsigned side,unsigned kind,const EntityIdentity& source,
    uint64_t generation,int64_t frame,float squeeze,Matrix* placement);
bool bindNativeWeaponPickupCarrier(uint64_t token,const EntityIdentity& owner);
bool parkNativeWeaponDraw(uint64_t token,const EntityIdentity& owner);
bool parkNativeWeaponRecovery(uint64_t token,const EntityIdentity& owner);
int resumeNativeWeaponRecovery(uint64_t token,const EntityIdentity& owner);
int resumeNativeWeaponDraw(uint64_t token,const EntityIdentity& source,const EntityIdentity& owner);
bool authorizeNativeWeaponRecovery(uint64_t token,const EntityIdentity& owner);
bool completeNativeWeaponPickup(uint64_t token,const EntityIdentity& owner);
uint64_t commitNativeWeaponPickup(uint64_t token,const EntityIdentity& source,const EntityIdentity& owner);
void finishNativeWeaponPickup(uint64_t token);
bool nativeGrabIntentMatches(uint64_t token,void* interactionBody);
bool nativeGrabAllowsOnInteract(void* scriptOwner);
void nativeGrabPrepared(void* scriptOwner);
void nativeGrabInteractionReturned(uint64_t token,void* body,bool accepted);
uint64_t nativeGrabIntentForOwner(void* scriptOwner);
unsigned nativeGrabIntentSide(uint64_t token);   // R37 U2: the intent's hand side, 2 = none
void cancelNativeGrabIntent(uint64_t token);
bool startNativePhysicalGrab(uint64_t token,void* body);
bool acceptNativePhysicalGrab(uint64_t token,void* body);
bool prepareNativeDeferredPickup(uint64_t token,void* body);
bool nativeGrabAdditionalHand(uint64_t token);
bool prepareNativeAdditionalGrip(uint64_t token,void* body);
void flushNativeGrabCleanup();
bool nativePhysicsCleanupComplete();
bool probeNativeGrabOwnerCleanup(uint64_t epoch,void* world,void* body,void* owner);
int probeNativeInventoryHandoff(uint64_t epoch,void* world,void* body,void* owner);
int prepareNativeFlareProbeHand(uint64_t epoch,void* world,const Matrix& pose,unsigned phase);
// Physical ownership follows native OnInteract preparation and the caller's
// final authored-callback checkpoint. Failed acquisitions cannot retry the
// same press. These tickets do not authorize another OnInteract call.
uint64_t commitNativeGrabIntent(uint64_t token,void* interactionBody);
uint64_t nativeHeldGripTicket(uint64_t epoch,unsigned side);// Private read-only test aim: wrist-to-authored-grip-wrist gap on the gun the
// other hand holds (world:Gun:0:handover). Grants nothing.
bool readPrivateGunHandOverGap(uint64_t epoch,unsigned side,unsigned kind,Vec3& gap);
bool readPrivateWeaponGripState(uint64_t epoch,unsigned side,unsigned& phase,unsigned& flags);
bool readPrivateGunHandleGap(uint64_t epoch,unsigned side,unsigned kind,Vec3& gap);
bool readPrivateGunSupportGap(uint64_t epoch,unsigned side,Vec3& gap,Matrix* gripFrame=nullptr);
bool readPrivateGunHandleGapAt(uint64_t epoch,unsigned side,unsigned kind,const Matrix& frame,Vec3& gap);
bool nativePhysicallyHeldEntity(uint64_t epoch,const EntityIdentity* entity);
bool nativeHeldEntityIdentity(uint64_t epoch,unsigned side,EntityIdentity& entity);
unsigned nativeInventoryHandTool(uint64_t epoch,unsigned side,uint64_t inputGeneration);
// Presentation continuity only; never inventory or insertion authorization.
unsigned nativeRetainedAcquisitionTool(uint64_t epoch,unsigned side,uint64_t hand);
// Current round MODEL frame from its actual held physics body, not the raw
// controller or a separately displaced palm. This is a pose read, not a new
// collision/permission certificate; the canonical role is checked at acquire.
bool readNativeHeldRoundModelPose(uint64_t epoch,unsigned side,unsigned kind,Matrix& pose);
// Private read-only operator calibration. Nominal Tracked anchor evaluation,
// not an actual body pose or a previously committed motor output.
bool readPrivateRoundNominalTarget175(uint64_t epoch,unsigned side,unsigned kind,Matrix& handTarget,Matrix& modelTarget);
// Exact already-owned canonical round only. -1 rejects, 0 aligns/waits,
// 1 staged in-place collision, 2 validated authored grip. No inventory debit.
int stageNativeRecoveredRoundGrip(uint64_t epoch,unsigned side,uint64_t hand,
    uint64_t body,const EntityIdentity& owner,unsigned kind);
bool nativeRecoveredRoundGripInput(uint64_t epoch,unsigned side,uint64_t hand);
// Exact registered weapon frame and original world-acquisition press only.
// A false result never grants permission to replace another held object.
bool nativeRegisteredWeaponGrip(uint64_t epoch,unsigned side,uint64_t hand,
    const EntityIdentity& owner,unsigned kind,bool support=false);
bool nativeWeaponGripInput(uint64_t epoch,unsigned side,uint64_t hand);
// Physical frame ownership only; not authored-pose or weapon-action authority.
// Returns revolver0, shotgun1, or2 when no exact current frame hold exists.
unsigned nativeOwnedWeaponFrameKind(uint64_t epoch,unsigned side,uint64_t hand);
void observeNativeWeaponPause(uint64_t epoch,bool paused);
bool readNativeOwnedWeaponActionPose(uint64_t epoch,unsigned side,uint64_t hand,
    const EntityIdentity& owner,unsigned kind,Matrix& pose);
unsigned nativeOwnedWeaponActionPoseRefusal(uint64_t epoch,unsigned side,uint64_t hand,const EntityIdentity& owner,unsigned kind);
bool nativeWeaponSupportGripInput(uint64_t epoch,unsigned side,uint64_t hand);
uint64_t nativeWeaponRestorePending(uint64_t epoch,void* world,void* owner);
bool restoreNativeWeaponCarrierShapes(uint64_t epoch,void* world,void* owner);
bool nativeWeaponImpactPair(uint64_t epoch,const EntityIdentity* owner,
    const EntityIdentity* body,const EntityIdentity* other,unsigned kind);
bool nativeWeaponGripPresented(uint64_t epoch,unsigned side,uint64_t hand,
    const EntityIdentity& owner,unsigned kind);
int stageNativeWeaponGrip(uint64_t epoch,unsigned side,uint64_t hand,
    uint64_t body,const EntityIdentity& owner,unsigned kind);
bool nativeWeaponPromoted(uint64_t epoch,unsigned side,uint64_t hand);
int restageNativeWeaponHandle(uint64_t epoch,unsigned side,uint64_t hand,uint64_t body,const EntityIdentity& owner,unsigned kind);
bool nativeWeaponPromotedAligning(uint64_t epoch,unsigned side,uint64_t hand);
void finishNativeWeaponPromotion(unsigned side);
// Private native-engine transaction fixture. Synthetic input and diagnostic
// hold admission omit production selection/OnInteract and all rendering.
int probeNativeRoundRecovery(uint64_t epoch,void* world,void* body,void* owner,
    const Matrix* root,const Matrix* initialModel,unsigned kind,unsigned fit,unsigned initialFlags);
int probeNativeRoundRecoveryFlags(uint64_t epoch,void* world,void* body,void* owner);
enum class HeldHandPresentation {Free,Attached,Invalid};
bool seatNativeChairGrip(uint64_t epoch,unsigned side,uint64_t held,const Matrix* woodInBody);
HeldHandPresentation readNativeHeldHandPresentation(uint64_t epoch,unsigned side,uint64_t hand,Matrix& renderCopy,bool showChairSeat=false);
// After readNativeHeldHandPresentation: the hand is displayed locked onto a
// still-aligning gun's authored grip (R18d, Alyx pickup pose slerp).
bool nativeWeaponAligningDisplay(unsigned side);
bool nativeLooseRoundSettleDisplay(unsigned side,uint64_t& hold);
bool readPrivateWeaponAligningDisplay(uint64_t epoch,unsigned side,Matrix& root,bool& aligning);
bool readNativeHeldFingers(uint64_t epoch,unsigned side,uint64_t hand,int64_t displayTime,
    const float (&input)[5],Matrix (&local)[19],float* displayed=nullptr);
// Decision A-4: contact-limited live-curl fingers on an anchored mechanism hold.
bool readNativeMechanismFingers(uint64_t epoch,unsigned side,int64_t displayTime,const float (&input)[5],
    const float* displayed,Matrix (&local)[19]);
void clearMechanismFingers(unsigned side);
bool nativeHandClearAfterShift(uint64_t epoch,unsigned side,const Vec3& shift);
bool releaseNativeHeldGrip(uint64_t epoch,unsigned side);
// Cleanup targets a particular acquisition even after input eligibility ends.
// A stale resource cannot release the side's newer or unrelated held owner.
bool releaseNativeHeldEntity(uint64_t epoch,unsigned side,const EntityIdentity* owner,uint64_t body);
void finishNativeGrabIntent(uint64_t token);
void finishNativeGrabScriptScope(uint64_t scope);
// Diagnostic admission against a real script-created prop. Bit 0 is live
// world membership, bit 1 is an accepted held graph. No body writes.
unsigned probeNativeOwnerAdmission(uint64_t epoch,void* world,void* body,void* owner);
// Read-only callback fence, including zero-mass props. Membership and native
// owner identity must match before the owner's deferred-deletion flag is read.
bool nativeInteractionOwnerLive(uint64_t epoch,void* world,void* body,void* owner);
bool probeNativeDebrisPart(uint64_t epoch,void* world,void* body,void* owner,unsigned index,unsigned count,Matrix* offset,Vec3* size);
// Visual-only continuous articulation. Uses the current physical root, exact
// native phalanx contact queries, and a shared 48-pair budget per outer step.
bool readNativeHandFingers(uint64_t ticket,const float (&input)[5],const float (&seed)[5],float (&out)[5],unsigned* clearFingers=nullptr);
void setNativeHandDisplayTime(int64_t predictedTime);
bool shiftTouchingHandPair(uint64_t epoch,const Matrix (&tracked)[2],Matrix (&drawn)[2],int& verdict);
void applyNativeHandContactVisual(uint64_t ticket,int64_t predictedTime,Matrix& renderCopy);
void clearFreeHandPropOverlap(uint64_t epoch,unsigned side,uint64_t hand,uint64_t frame,const Matrix (&fingers)[19],Matrix& drawn);
}
