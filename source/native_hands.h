// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include "vr_math.h"
#include "entity_identity.h"
#include "hand_points.h"
namespace bvr {
enum class GunIndexCommit;
GunIndexCommit requestNativeGunIndex(uint64_t epoch,unsigned kind,bool pressed);
bool readNativeGunIndexState(uint64_t epoch,unsigned kind,bool& pressed);
// Display only; never an input/tool/action root or hand ticket.
bool readNativeRetainedGunRoot(uint64_t epoch,unsigned kind,Matrix& root);
// Display observation only: accepted articulation and physics step, no ticket.
bool readNativeRetainedGunDisplay(uint64_t epoch,unsigned kind,Matrix& root,bool& pressed,uint64_t& step);
struct NativeGunDisplay {
    Matrix root=identity();uint64_t step=0;
    unsigned side=2;
    bool pressed=false,retained=false,pending=false,positioned=false;
};
// Accepted hand presentation regardless of action rearm; no input ticket.
bool readNativeGunDisplay(uint64_t epoch,unsigned kind,NativeGunDisplay& display);
bool nativeGunLogicAligned(uint64_t epoch,unsigned kind);
bool acknowledgeNativeGunLogic(uint64_t epoch,unsigned kind,const EntityIdentity* item);
bool nativeGunIndexRequired(uint64_t epoch,unsigned kind);
uint64_t nativeGunIndexTicket(uint64_t epoch,unsigned kind);
// Private scoped presenter, actual HPL body, synthetic tracking; no XR claim.
int probeNativeGunIndexInput(uint64_t epoch,unsigned kind,void* world,const Matrix* grip,bool active,bool tracked,float trigger);
int probeNativeGunIndexRenderMesh(uint64_t epoch,unsigned kind,const EntityIdentity* meshID);
// Private observation: -1 unavailable, 0 no owned body, 1 current tracked
// native owner, 2 current retained owner, 3 body without matching owner.
int probeNativeGunDisplayPhysical(uint64_t epoch,unsigned kind);
int probeNativeGunOriginalBody(uint64_t epoch,unsigned kind,const EntityIdentity* body,unsigned arms,unsigned hand);
int readNativeGunVisibilityProbe(uint64_t epoch,unsigned kind);
bool beginNativeGunIndexRenderHand();
void endNativeGunIndexRenderHand();
void initializeNativeHands(uintptr_t imageBase,LogFunction log);
// Value-only: this hand currently presents a held or operated tool pose (not Free).
bool nativeHandToolActive(unsigned side);
unsigned nativeHandToolKind(unsigned side);
bool nativeHandsEnabled();
// Private read-only: bit1 passive palm active, bit2 restoring, bit4 actual
// applied open articulation, bit8 warmed. Tickets grant no action/ownership.
unsigned nativeCylinderPalmProbe181(uint64_t epoch,uint64_t& hand,uint64_t& step);
bool bindNativeHand(uint64_t epoch,int side,void* mesh);
bool poseNativeGuideHand(uint64_t epoch,unsigned side,unsigned pose,const EntityIdentity& mesh,
    const Matrix& grip,Matrix& socket);
bool bindNativeHandPhysics(uint64_t epoch,unsigned fit,void* world);
// Generation ticket only; never expose a body pointer as a durable handle.
uint64_t nativePhysicalHandTicket(uint64_t epoch,unsigned side);
int progressNativeRecoveredRoundGrip(uint64_t epoch,unsigned side,uint64_t body,
    const EntityIdentity& owner,unsigned kind);
int progressNativeWeaponGrip(uint64_t epoch,unsigned side,uint64_t body,
    const EntityIdentity& owner,unsigned kind);
struct InventoryPoseSource;
struct InventoryPoseBinding;
enum class InventoryPosePhase;
// Source-specific transaction owned by the actual presenter, never a copy of
// its hand ticket. These calls do not debit inventory or grant world pickup.
uint64_t offerNativeInventoryPoseSource(const InventoryPoseSource& source);
bool bindNativeInventoryPoseSource(unsigned side,uint64_t token,
    const InventoryPoseBinding& binding,const EntityIdentity& body);
void observeNativeInventoryPoseSource(unsigned side,uint64_t epoch,uint64_t logicalContext,
    uint64_t input,uint64_t publication,int64_t prediction,bool tracked,float squeeze);
InventoryPosePhase nativeInventoryPoseSourcePhase(unsigned side,uint64_t token);
bool cancelNativeInventoryPoseSource(unsigned side,uint64_t token);
void cancelNativeInventoryPoseSources();
bool nativePresenterAnalogRolesIdle(unsigned side);
// Ready pose -> one original-press adoption -> exact native round handoff.
// The script owner must still commit its exact inventory debit, or release and
// retire only this pending actor. No pickup callback or debit occurs here.
uint64_t acquireNativeInventoryPoseSource(uint64_t epoch,unsigned side,uint64_t token,
    void* world,void* body,void* owner);
bool readNativeDisplayedCurls(uint64_t epoch,unsigned side,uint64_t hand,float (&curls)[19]);
bool nativeReleasedRoundPinch(uint64_t epoch,unsigned side,uint64_t hand,unsigned kind);
bool nativePhysicalToolsEnabled();
// Current explicit controller-only synthetic source; values/drive/input only.
// No tool selection, collider/mesh transaction, acquisition or new ownership.
void refreshPrivateNativeHandInput145(const XrRuntime& frame,uint64_t epoch);
// Current collision-displaced metric root, including free hands at handoff.
bool readNativeHandRoot(uint64_t epoch,unsigned side,Matrix& root);
// Accepted pull anchors: a narrowly scoped pose replacement may expose its
// unchanged live body root during warm-up, never a stale pointer or new contact.
bool readNativePullRoot(uint64_t epoch,unsigned side,Matrix& root);
int probeNativeFlareGrip(uint64_t epoch,void* world,const Matrix* pose,const EntityIdentity* source);
bool readNativeToolRoot(uint64_t epoch,unsigned side,unsigned kind,Matrix& root);
// -1 selects the palm; 0..4 select authored fingertip endpoints. Uses the
// current physical root and displayed articulation, never camera proximity.
bool readNativeHandPoint(uint64_t epoch,unsigned side,int finger,Vec3& point);
// R37 U1: the same point in hand model space (put it on the root the hand is drawn on).
bool readNativeHandLocalPoint(uint64_t epoch,unsigned side,int finger,Vec3& local);
// R37 U1: the root this hand was drawn on at the last render (<= 100 ms, same epoch).
bool readNativeLatchRoot(uint64_t epoch,unsigned side,Matrix& root);
// R37 U1 row 17: a script-placed display (mesh entity) attached to the gun held by
// `side` (placed from the gun's unshifted bones in the update): every render it is
// recomposed on the gun as drawn (held render shift). Registered each update.
bool latchNativeHeldDisplay(uint64_t epoch,unsigned side,const EntityIdentity& id);
// R88j: the same latch on a named drawn bone of frameMesh (the revolver chamber a seating round enters).
bool latchNativeHeldBoneDisplay(uint64_t epoch,unsigned side,const EntityIdentity& id,const EntityIdentity& frameMesh,const char* bone,size_t length);
// R37 U1 row 17: the hand display root of `side`, published in the frame of the gun
// held by `gunSide`, recomposed every render on the gun as drawn.
void clearNativeHandDisplayRootOnMesh(uint64_t epoch,unsigned side,const EntityIdentity& mesh);
bool setNativeHandDisplayRootOnMesh(uint64_t epoch,unsigned side,const EntityIdentity& mesh,const Matrix& root);
bool setNativeHandDisplayPoseOnHeld(uint64_t epoch,unsigned side,unsigned gunSide,const Matrix& root,int pose,float weight);
bool endNativeHandDisplayRootAfterUpdate(uint64_t epoch,unsigned side);
void clearNativeHandDisplayRoot(uint64_t epoch,unsigned side);
// R37 U1 row 14: the zone mesh shown for grip zone ring entry `zone` (VR_GripZone index),
// positioned natively every render from the zone's owning frame (grip_tuning.h).
bool registerNativeGripZoneMesh(uint64_t epoch,unsigned slot,const EntityIdentity& mesh,unsigned zone,float unitRadius);
bool nativeGripZoneMeshFor(uint64_t epoch,unsigned key,unsigned part,EntityIdentity& mesh);
// R37 U1 row 14: publish a grip zone with its owning frame (GripZoneFrame).
void publishFramedGripZone(uint64_t epoch,unsigned key,Vec3 centre,float radius,unsigned frame,unsigned part=0);
// R37 U1 fixture probe (read-only): a drawn subject (mesh entity, or the aim reticle when
// `reticle`) in the drawn frame of a reference mesh (0 its matrix, 1 its skeleton root),
// split along/across a reference-local axis, plus a hand's drawn root in the subject frame.
bool configureNativeDrawnPairProbe(uint64_t epoch,unsigned slot,const EntityIdentity& subject,bool reticle,
    const EntityIdentity& reference,unsigned referenceMode,Vec3 axisOrigin,Vec3 axisDirection,unsigned handSide);
float readNativeDrawnPairProbe(uint64_t epoch,unsigned slot,unsigned field);
bool resetNativeDrawnPairProbe(uint64_t epoch,unsigned slot);
// R37 U4 (read-only fixture probe extension, after configure): subject / reference frames from
// a named DRAWN bone (empty = entity), the axis given in the reference's own (unit-axis) frame,
// and a subject-local point (measured instead of the subject origin) and axis (its angle to the
// reference axis: fields 8 max, 9 min, degrees). Reference mode 2 = the world.
bool setNativeDrawnPairLocal(uint64_t epoch,unsigned slot,const char* subjectBone,const char* referenceBone,
    bool axisLocal,Vec3 refOrigin,Vec3 refAxis,Vec3 subjectPoint,Vec3 subjectAxis);
// R37 U2 row 3 fixture probe (read-only): the drawn shotgun frame against this render's
// primary -> support controller line (fields: native_hands.cpp readNativeAimPairProbe).
// Two tracked grip origins in world metres, sampled together before either hand draws.
bool nativePumpControllerLine(uint64_t epoch,unsigned primary,Vec3& line);
bool configureNativeAimPairProbe(uint64_t epoch,const EntityIdentity& gun,unsigned primary,unsigned support);
float readNativeAimPairProbe(uint64_t epoch,unsigned field);
bool resetNativeAimPairProbe(uint64_t epoch);
// R37 U2 row 9 fixture probe (read-only): drawn finger links inside a body's authored boxes.
bool configureNativeInsideProbe(uint64_t epoch,void* body);
bool addNativeInsideProbeBox(uint64_t epoch,Vec3 centre,Vec3 half,Vec3 x,Vec3 y);
float readNativeInsideProbe(uint64_t epoch,unsigned side,unsigned field,bool reset);
bool readNativeDrawnHandPoint(uint64_t epoch,unsigned side,int finger,Vec3& point);
bool readNativeDrawnIndexPad(uint64_t epoch,unsigned side,Vec3& point);
bool setNativeRollerCase(uint64_t epoch,unsigned side,const Matrix& frame);
bool requestPrivateChairCapture(uint64_t epoch,unsigned phase,const EntityIdentity* mesh);
bool calculateChairSurfaceShift(uint64_t epoch,unsigned side,uint64_t hand,const Matrix& handInBody,
                               const Matrix& woodInBody,Vec3& shiftInHand);
bool readNativeHintTargetFrame(uint64_t epoch,const EntityIdentity& mesh,const char* bone,Matrix& out);
bool readNativeHintBonePoint(uint64_t epoch,const EntityIdentity& mesh,const char* bone,Vec3 local,Vec3& point);
bool placeNativeHintOverlay(uint64_t epoch,const EntityIdentity& overlay,const Matrix& pose,const float (&color)[4]);
bool placeNativeHintSkin(uint64_t epoch,const EntityIdentity& source,const EntityIdentity& overlay,const float (&color)[4]);
void hideNativeHintOverlay(uint64_t epoch,const EntityIdentity& overlay);
bool readNativeDrawnHandRoot(uint64_t epoch,unsigned side,Matrix& root);   // R36 fixture probe
bool readNativeHeldDrawnProbe(uint64_t epoch,unsigned side,bool reset,float* itemExtent,float* handExtent,unsigned* measured);   // R36
// R24 #15: visual-only display root for one hand this render (<= 50 ms, <= 30 cm).
bool setNativeHandDisplayRoot(uint64_t epoch,unsigned side,const Matrix& root);
bool setNativeHandDisplayOffset(uint64_t epoch,unsigned side,const Matrix& offset);
// The same, with the displayed fingers blended toward custom pose `pose` by `weight`.
bool setNativeHandDisplayPose(uint64_t epoch,unsigned side,const Matrix& root,int pose,float weight);
// 2026-11-13 authored grips: the custom pose (custom_hand_poses.generated.h,
// -1 clears) and handle/item frame this hand's display uses (<= 100 ms; a
// handle needs the live mechanism anchor, an item a held body). Visual only.
bool setNativeMechanismGrip(uint64_t epoch,unsigned side,int pose,const Matrix& frame,float lo,float hi,float roll,unsigned flags);
bool setCarriedThrowableGrip(uint64_t epoch,unsigned side,uint64_t ticket,bool gas,const Matrix* pickupLocal);
// R88: Henri's hold for a registered carry of item row `item` (carried_item_grip.h CarriedGripItem);
// pickupLocal = carried body^-1 * the row's pickup submesh world matrix. Visual/seat only.
bool setCarriedItemGrip(uint64_t epoch,unsigned side,uint64_t ticket,unsigned item,unsigned submeshCount,const Matrix* pickupLocal);
// R17: palm + five fingertips (hand_points.h), one body read; any valid -> true.
bool readNativeHandPoints(uint64_t epoch,unsigned side,HandPoints& points);
// Value-only current rig fit, available during bounded shape warmup. This is
// not a physical pose/contact/acquisition certificate.
bool nativeHandCollisionFit129(uint64_t epoch,unsigned side,unsigned& fit);
// Value-only private observer; tool/warmth never grant pose or interaction.
bool nativeHandToolObservation130(uint64_t epoch,unsigned side,unsigned& tool,bool& warming);
bool nativeFreeHandRecoveryReady(uint64_t epoch,unsigned side,uint64_t ticket);
bool nativeCarriedHandRunawayReady(uint64_t epoch,unsigned side,uint64_t ticket);
unsigned nativeCarriedHandRunawayBits(uint64_t epoch,unsigned side,uint64_t ticket);
// R38 A3c item 10 fixture probe (read-only): drawn finger bones of `side` vs the other hand's authored tool pose
// compared by mirror-invariant joint quantities (per tool: renders, ok renders, worst/best joint angle deg, axis deg).
bool configureNativeMirrorBones(uint64_t epoch,unsigned side);
float readNativeMirrorBones(uint64_t epoch,unsigned tool,unsigned field);
void resetNativeMirrorBones(uint64_t epoch);
bool readNativeFreeHandPoint(uint64_t epoch,unsigned side,int finger,Vec3& point);
// -1 means unavailable. Only a current exact manifold point is inspected;
// this never searches neighbouring objects or grants interaction permission.
float nativeHandTouchSurfaceGap(uint64_t ticket,uint64_t step,uint64_t revision,unsigned index);
void retireNativeHandWorld(void* world);
void suspendNativePhysicalHands();
// R88i P1 #9 ("Freeze holds"): as suspendNativePhysicalHands, except that during a headset input loss the
// hand of a native hold the freeze kept is not retired (script_bridge.h holdFreezeActive).
void suspendNativePhysicalHandsForInputGap();
// R37 debug 2a item 7 fixture probe: the gun frame bone as drawn by the latest render + the reticle.
bool armNativeShotProbeFrame(uint64_t epoch,const EntityIdentity& gun);
void startShotMotionProbe(uint64_t epoch,unsigned side);
float shotMotionProbeValue(uint64_t epoch,unsigned field);
bool readNativeShotProbeFrame(uint64_t epoch,Matrix& frame,Vec3& reticle,bool& reticleOk,uint64_t& age);
// R37 debug 2d row 17 fixture probe (read-only): the drawn round vs the gun mesh's chamber geometry.
bool configureNativeInsertionProbe(uint64_t epoch,unsigned gunSide,unsigned roundSide,unsigned kind,const EntityIdentity& gun,const char* bone);
bool addNativeInsertionProbeAxis(uint64_t epoch,Vec3 origin,Vec3 dir,Vec3 params);
bool setNativeInsertionProbeShape(uint64_t epoch,Vec3 cylCentre,Vec3 cylAxis,float cylOuter,Vec3 roundOrigin,Vec3 roundAxis);
bool addNativeInsertionProbeSample(uint64_t epoch,float s,float r);
float readNativeInsertionProbe(uint64_t epoch,unsigned field);
bool resetNativeInsertionProbe(uint64_t epoch);
bool nativeItemProbeEnabled();
bool bindNativeItemProbe(uint64_t epoch,void* mesh);
void clearNativeHands();
void hideNativeHands();
// R13: a script-placed display (mesh entity ID) follows its anchor's motion
// at the next render: 0/1 = that hand, 2 = the tracking origin (body slots).
bool latchNativeDisplay(uint64_t epoch,unsigned anchor,const EntityIdentity& id);
// R37 debug pass 1: put back the local matrices of the body-drawn display submeshes the latch moved
// for this render (call once the frame is drawn).
void restoreNativeLatchedSubmeshes();
// Read-only: extents (m) of the hand-latched item and the drawn hand relative
// to each render's tracked controller since the last reset.
uint64_t nativeHandRenderCount();
bool readNativeItemGripProbe(uint64_t epoch,unsigned side,bool reset,unsigned* renders,unsigned* curlRenders,float* maxDiff);
bool readNativePumpProbe(uint64_t epoch,bool reset,unsigned* renders,float* handOnSlideMm,float* slideTravelMm);
bool readNativePresentProbe(uint64_t epoch,unsigned side,bool reset,unsigned* renders,unsigned* hidden,unsigned* bodies,float* jumpMm,float* offsetMm);
bool readNativeCarriedProbe(uint64_t epoch,unsigned side,bool reset,float* itemExtent,float* handExtent,unsigned* measured);
// R37 U0 per-render trace probe (read-only, native_hands.cpp): reference 0 hand
// root, 1 thumb-index pinch, 2 palm; itemLocal in the drawn item's frame (m).
bool configureNativeRenderTrace(uint64_t epoch,unsigned side,Vec3 itemLocal,unsigned reference,const EntityIdentity* mesh=nullptr);
float readNativeRenderTrace(uint64_t epoch,unsigned side,unsigned field);
bool resetNativeRenderTrace(uint64_t epoch,unsigned side);
// R37 U3 row 8 fixture probe (read-only): the DRAWN index of a gun grip / trigger tool against
// its two authored endpoints and this render's trigger (fields: native_hands.cpp). Reset configures.
bool resetNativeIndexProbe(uint64_t epoch,unsigned side);
float readNativeIndexProbe(uint64_t epoch,unsigned side,unsigned field);
bool authoredScaleHand(uint64_t epoch,unsigned side);
float observedHandMeshScale(uint64_t epoch,unsigned side);
void renderNativeHands(const XrRuntime& xr,const Matrix& worldFromLocal,uint64_t epoch);
// R37 U5 row 18 fixture probe (read-only): a skinned display as drawn (palette) vs its bone states.
bool configureNativeSkinProbe(uint64_t epoch,const EntityIdentity& id,const char* tip,const char* farBone,const char* spool,
                              Vec3 spoolLocal={});
void sampleNativeSkinProbe();
float readNativeSkinProbe(uint64_t epoch,unsigned field);
bool resetNativeSkinProbe(uint64_t epoch);
// R37 U5 row 13: a grip zone fixed in the head frame (local: camera axes, x right, y up, z back).
void publishNativeHeadGripZone(uint64_t epoch,unsigned key,Vec3 centre,Vec3 local,float radius);
}
