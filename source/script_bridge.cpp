// SPDX-License-Identifier: GPL-3.0-or-later
#include "bunker_native_addresses.h"
#include "script_bridge.h"
#include "foveation.h"
#include "render_state.h"
#include "roomscale_request.h"
#include "physical_height.h"
#include "perf_profile.h"
#include <climits>
#include <mutex>
#include "haptic_log_window.h"
#include "gui_hooks.h"
#include "bag_panel.h"
#include "native_hands.h"
#include "native_texture_budget.h"
#include "native_audio.h"
#include "private_gun_render_input.h"
#include "private_source_rotation.h"
#include "private_source_angular_200.h"
#include "private_render_cadence.h"
#include "private_round_calibration_175.h"
#include "private_input_timing_143.h"
#include "native_physics.h"
#include "health_tin_contact.generated.h"
#include "health_lid_pull.h"
#include "health_lid_permission.h"
#include "grab_intent.h"
#include "gun_restore_grant325.h"
#include "menu_press.h"
#include "digital_bindings.h"
#include "controller_recovery_hint.h"
#include "controller_model_session.h"
#include "camera_center.h"
#include "camera_pose.h"
#include "input_mode.h"
#include "camera_rig.generated.h"
#include "center_grip.h"
#include "hand_reset.h"
#include "held_tool_gap.h"
#include "panel_pointer.h"
#include "panel_controls.h"
#include "held_buttons.h"
#include "presentation_hold.h"
#include "weapon_button_context.h"
#include "finger_reset_menu.h"
#include "weapon_geometry.h"
#include "ui_distances.h"
#include "controller_frame.h"
#include "sticky_grip.h"
#include "hold_freeze.h"
#include "weapon_pose.h"
#include "weapon_trigger.h"
#include "gun_index_pose.h"
#include "gun_display_owner.h"
#include "pose_value_lease.h"
#include "gun_muzzle_reference.h"
#include "revolver_bore_168.generated.h"
#include "body_slots.h"
#include "head_pivot.h"
#include "inventory_pose_grant.h"
#include "round_creation_scope.h"
#include "ejection_creation_scope.h"
#include "round_source_worlds.h"
#include "ammunition_collision.generated.h"
#include "reload_grip.h"
#include "ammo_hip_gesture.h"
#include "round_insertion.h"
#include "grip_tuning.h"
#include "world_round_seating397.h"
#include "weapon_mechanism_pose.h"
#include "shoulder_buzz.h"
#include "shotgun_receiver_pose.h"
#include "shotgun_loading_port_164.generated.h"
#include "weapon_profiles.generated.h"
#include "cylinder_gesture.h"
#include "cylinder_flick_intent_199.h"
#include "pump_gesture.h"
#include "pump_grip_frame.h"
#include "lantern_cord.h"
#include "cord_gesture.h"
#include "body_slot_gesture.h"
#include "shoulder_gesture.h"
#include "hand_tool_pose.h"
#include "cutter_grip.generated.h"
#include "hand_pose.h"
#include "hand_collision.h"
#include "grenade_pin.h"
#include "flare_mechanism.h"
#include "flare_pull.h"
#include "flare_handoff.h"
#include "grenade_pin_mechanism.h"
#include "throwable_release.h"
#include "flare_release.h"
#include "pull_contact.h"
#include "fuel_pour.h"
#include "locomotion_move.h"
#include "movement_hand.h"
#include "sprint_gesture.h"
#include "movement_heading.h"
#include "locomotion_turn.h"
#include <MinHook.h>
#include <atomic>
#include <cstring>
#include <cstddef>
#include <algorithm>
#include "weapon_fire_permit.h"

namespace bvr {
namespace {
void suspendRoomscale();
void clearBackpackReach(bool invalidatePose=true);
InteractionHaptics interactionHaptics;
ShoulderBuzz shoulderBuzz;
// Bag laser source (sampleScriptControllers) and the bag visuals the bag UI
// publishes each GUI frame for the eye pass: the laser beam and the crafting
// progress ring above the holding hand (decisions B-10, B-11).
struct AimFrame {Matrix pose=identity();uint64_t stamp=0,epoch=0;bool valid=false;} aimFrames[2];
struct BagVisuals {Matrix placement{};Vec3 from{},to{},ring{};float progress=0;uint64_t laserStamp=0,ringStamp=0,epoch=0;} bagVisuals;
struct PrivateLaserRay {Vec3 origin{},dir{};unsigned side=2;uint64_t epoch=0,stamp=0;} privateLaserRay;
bool hapticSettingsChanged=false;
bool desktopMirrorPreference=true,fingerTrackingPreference=true;
unsigned visualComfortMask=0;
unsigned vignetteMode=0;
unsigned aaMode=1;bool smaaReady=false,smaaArmed=false;
bool visualComfortPresentation=false;
UiDistances uiDistances;
ControllerFrames controllers;
GunRestoreGrant325 gunRestore325;
uint64_t gunRestoreNative326=0;
BodySlots bodySlots;
AmmoHipGesture ammoHip;
struct WeaponTriggerState {
    WeaponTrigger input;
    EntityIdentity item{};
    uint64_t epoch=0,generation=0;
    unsigned kind=2,hand=2;bool indexDown=false;
} weaponTrigger;
WeaponFirePermit weaponFirePermit;
RoundInsertion roundInsertion;
CylinderGesture cylinderGesture;
// Value-only permission for the drawn support pose. The gun publishes this
// through its normal cylinder update after resolving the current action.
struct RevolverSupportPresentation {
    uint64_t epoch=0,generation=0,tick=0;
    EntityIdentity owner{};
    unsigned side=2;
};
RevolverSupportPresentation revolverSupportPresentation;
CylinderTurn cylinderTurn;
PumpGesture pumpGesture;
CordGesture cordGesture;
struct CordFrame {uint64_t epoch=0,stamp=0;EntityIdentity owner{};Matrix local[6]{},ringLocal{};PullContact contact;bool valid=false,held=false,ringValid=false;unsigned side=1;
    // R23: the cord hand also holds a sticky item; 1 = the revolver (Henri's gun pull).
    bool itemHand=false;unsigned itemClip=0;};
CordFrame cordFrame;
// R23 sticky holding (sticky_grip.h). Script-equipped items publish their
// owner each update; physical gun holds come from nativeStickyHoldKey.
StickyGrip stickyGrips[2];
// kept (R88g): a press never releases this owner (sticky_grip.h).
struct StickyOwner {uint64_t epoch=0,key=0,stamp=0;bool kept=false;} stickyOwners[2];
float stickyRaw[2]{};
// R88i P1 #9 (user decision 2026-11-28 "Freeze holds"; hold_freeze.h): holds kept through a headset
// focus/tracking loss or an inactive controller, and their resume after it.
HoldFreeze holdFreeze;
void clearStickyGrips();
struct PinInputState {
    GrenadePinMechanism mechanism;
    // As the lid and flare cord: once held, the pull follows the hand root and
    // the captured fingertip offset. Closing the grip rebuilds the free hand's
    // body, during which the fingertip point is briefly unavailable; that must
    // not read as tracking loss and drop a grip-held pin (pin history 1105).
    PullContact contact;
    uint64_t epoch=0;EntityIdentity owner{};float progress=0;unsigned kind=0;bool valid=false;
};
PinInputState pinInputState;
struct FlareInputState {
    FlarePull mechanism;
    FlareHandoff handoff;
    PullContact contact;
    uint64_t epoch=0,stamp=0;EntityIdentity owner{};float progress=0;bool valid=false,trackedAnchor=false;
    // R29 (user on 1327: the flare cap had "no hand anchoring"): the pulling hand's
    // root in the moving plug's frame, captured on the grip; drawn on the plug while held.
    Matrix handInPlug=identity();bool handLocked=false;
};
FlareInputState flareInputState;
struct HealthLidInputState {
    HealthLidPull mechanism;
    PullContact contact;
    uint64_t epoch=0,generation=0,stamp=0;EntityIdentity owner{};float progress=0;bool valid=false;
};
HealthLidInputState healthLidInputState;
HealthLidPermission healthLidPermission; // Preserve nonce serial across cancellation.
ThrowableRelease throwableReleaseGesture;
FlareRelease burningFlareRelease;
FuelPour fuelPour;
LocomotionMove locomotionMove;
SprintGesture sprintGesture;
bool doubleTapSprint=false,allDirectionSprint=false,revolverSprintContext=false;
SprintGesture sprintProbeGesture;
bool sprintProbeEnabled=false;
unsigned movementDirection=0;
MovementHand movementHand;
LocomotionTurn locomotionTurn;
MenuPress jumpPress; // Same released-first, fresh, single-consumption edge contract.
bool bagToggleRequest=false; // Batch G1: one native inventory toggle request.
MenuPress crouchPress;
HeldButtons heldButtons;
WeaponButtonContext weaponSecondary;
DigitalBindings digitalBindings;
StickChord stickChord;   // R88ad: both stick clicks = Pause (filters the stick sources before the bindings)
// One filtered sample of the controller sources for the bindings; the chord is bypassed while a
// remap capture listens (a stick click binds without the hold-back).
template<class XR> DigitalSources chordedSources(const XR& xr,int64_t prediction,bool focused){
    auto s=digitalSources(xr);
    stickChord.filter(prediction,!focused||digitalBindings.state()!=DigitalBindings::Idle,s);
    return s;
}
CameraCenter cameraCenter,menuCenter;
CenterGrip centeredGrips[2];
MenuPress centerCameraPress;
HandResetHold handResetHold;
void sampleHandReset(const XrRuntime& xr,bool eligible,bool leftRevolver);
bool digitalBindingProbeEnabled=false;int64_t digitalBindingProbeFrame=0;
unsigned digitalLabelFamilies[2]{};
unsigned digitalHintButtons[DigitalSources::Count]{};
// The routing the digital consumers used on the last input sample (the
// default Run/back follows a left-hand revolver). Lesson pulses and their
// labels read the same routed source as the press (1783 report).
bool hintLeftRevolver=false;
struct HeldProbeState {HeldButtons input;int64_t frame=0;bool enabled=false;} heldProbe;
bool snapTurnDispatch=false;
bool nativeTurnDispatch=false;
struct FuelGrant {uint64_t epoch=0,generation=0,stamp=0;EntityIdentity source{},target{};};
FuelGrant fuelGrant;
bool readPinInputPoint(Vec3& point);
bool privatePinHandFrame(const ControllerFrame& frame,Matrix& root);
void cancelHealthLidInput();
bool manualGrenadesEnabled();
BodySlotGesture chestGesture;
ShoulderGesture shoulderGestures[2];
ShoulderGesture gunHolsterGestures[2][2]; // Physical hand, then weapon kind.
bool gunHolsterReadyEdge[2][2]{}; // Feedback edge only; never grants a deposit or draw.
void clearGunHolsterGestures(){for(auto& hand:gunHolsterGestures)for(auto& gesture:hand)gesture.clear();}
bool readCordInputPoint(Vec3& point);
struct ToolFrame {unsigned kind=0;uint64_t epoch=0,generation=0,stamp=0,sample=0;};
ToolFrame toolFrames[2];
// One per controller sample (sampleScriptControllers). Unlike the input
// generation, which spans a whole session, this separates publications made
// for the same frame from those of the next frame.
uint64_t toolPublicationSample=0;
GunDisplayOwner gunDisplayOwner;
GunMuzzleReference gunMuzzleReference;
bool gunDisplayPresentation=false;
struct GunRenderPoseLease {
    bool active=false;uint64_t epoch=0;EntityIdentity item{};uintptr_t mesh=0;
    PoseValueLease model,trigger,pump;
} gunRenderPoseLease;
unsigned gunRenderDepth=0;bool gunObservedBeforeRestore=false;
struct RoundSourceEvent {
    uint64_t epoch=0,logicalContext=0,input=0,scope=0;
    ControllerFrame frame{};
    bool valid=false;
};
struct RoundSourceOffer {
    uint64_t token=0,epoch=0;
    RoundSourceWorlds worlds;
    uint64_t input=0,scope=0,reservation=0;
    unsigned kind=2;
    EntityIdentity owner{},body{};
};
RoundSourceEvent roundSourceEvents[2];
RoundSourceOffer roundSourceOffers[2];
RoundCreationScope roundCreation;
EjectionCreationScope ejectionCreation;
struct EjectionPrepared113 {uint64_t token=0,permit=0;EntityIdentity actor{},body{};} ejectionPrepared113;
struct RoundShoulderState {
    ShoulderGesture gesture;
    uint64_t epoch=0,world=0,input=0,held=0;
    EntityIdentity owner{};
};
RoundShoulderState roundShoulders[2];
RoundShoulderState pickupShoulders[2];
void restoreGunRenderPose();
void clearGunTriggerRenderCapture();
void clearBodySlotGestures();
// R88j (hold_freeze.h mechanism records; dev 1854 holdfreeze/holdfreezemech: every interaction-off clear wiped the door
// anchors and the pump contact proxy, so the kept lever/drawer/slide grip lost its key and was released): the door
// anchor of each hand (bits 0/1) and the pump contact proxy (bit 2) a headset input loss keeps, or is about to keep.
static unsigned mechanismClearKeep(bool lossSample);
void clearDoorHandAnchorsKeeping983(unsigned keep);
void clearControllerSnapshots(bool lossSample=false){const unsigned keep=mechanismClearKeep(lossSample);clearStickyGrips();clearDoorHandAnchorsKeeping983(keep);clearBodySlotGestures();clearBackpackReach();shoulderGestures[1].clear();for(auto& grip:centeredGrips)grip.clear();suspendRoomscale();cylinderTurn.clear();clearGunHolsterGestures();clearNativeCylinderHandContact167();clearNativeShotgunLoadingFlap164();clearNativeFineCylinderProbe118();if(!(keep&4))clearAllNativePumpContact129();clearAllNativeShotgunRoundContact157();weaponSecondary.clear();cancelNativeInventoryPoseSources();for(auto& source:roundSourceOffers)source={};clearGunTriggerRenderCapture();weaponFirePermit.cancel();weaponTrigger={};healthLidPermission.cancel();healthLidInputState={};clearNativeHealthContact();controllers.clear();bodySlots.clear();locomotionMove.clear();sprintGesture.clear();locomotionTurn.clear();jumpPress.reset();crouchPress.reset();heldButtons.clear();roundInsertion.clear();cylinderGesture.clear();pumpGesture.clear();cordGesture.clear();cordFrame={};pinInputState={};flareInputState={};throwableReleaseGesture.clear();burningFlareRelease.clear();fuelPour.clear();fuelGrant={};chestGesture.clear();toolFrames[0]={};toolFrames[1]={};}
uint64_t controllerGeneration=0;
unsigned ammoProbeCompletedMask=0;
bool menuImageRequested=false;
int fuelImageRequested=-1;
int shellImageRequested=-1;
Matrix shellInspectionCamera{};
uint64_t shellInspectionEpoch=0;
uint64_t shellInspectionStamp=0;
bool requestShellLoadingImage(unsigned stage,const Matrix* mouth){
    if(stage>6||!mouth||!rigidMatrix(*mouth)||!privatePhysicalRoundSourceFrame())return false;
    // Look up at the underside from the loading hand's side, in mouth space.
    constexpr Matrix sideView{{1,0,0,.025f,0,.8f,-.6f,-.144f,0,.6f,.8f,.192f,0,0,0,1}};
    shellInspectionCamera=multiply(*mouth,sideView);
    shellInspectionEpoch=scriptLifecycle()->epoch;
    shellInspectionStamp=GetTickCount64();
    if(stage<6)shellImageRequested=static_cast<int>(stage);
    return true;
}
// Borrowed, read-only MSVC release tString ABI. Native callees copy this value;
// neither side frees storage allocated by the other runtime.
struct NativeString {
    union {char inlineText[16];const char* pointer;} data{};
    uint64_t length=0,capacity=15;
    explicit NativeString(const char* text) {
        length=std::strlen(text);
        if(length<16) std::memcpy(data.inlineText,text,length+1);
        else {data.pointer=text;capacity=length;}
    }
};
struct NativeFunction {void* pointer=nullptr;unsigned char padding[24]{};unsigned char flag=2;unsigned char tail[7]{};};
static_assert(sizeof(NativeString)==32 && offsetof(NativeString,length)==16,"HPL string ABI");
static_assert(sizeof(NativeFunction)==40 && offsetof(NativeFunction,flag)==32,"AngelScript function ABI");
using Init=uint64_t (*)(void*);
using Register=void (*)(const NativeString*,const NativeFunction*);
using AddDefine=void (*)(void*,const NativeString*);
Init originalInit=nullptr;
using Execute=uint64_t (*)(void*);
Execute originalExecute=nullptr;
using Prepare=uint64_t (*)(void*,const NativeString*,int);
Prepare originalPrepare=nullptr;
using EntityInteract=uint64_t (*)(void*,int,void*,const void*,const void*);
EntityInteract originalEntityInteract=nullptr;
thread_local uint64_t executionSerial=0,currentExecution=0;
struct ExecutionFrame {uint64_t scope;const ExecutionFrame* parent;};
thread_local const ExecutionFrame* executionHead=nullptr;
bool executionContains(uint64_t scope) {
    if(!scope)return false;
    for(auto* frame=executionHead;frame;frame=frame->parent)if(frame->scope==scope)return true;
    return false;
}
void finishRoundSourceScope(uint64_t scope);
bool physicalRoundSourceProbe();
// Diagnostic nomination never enters the gameplay table. Cancelled probes
// have sentinel fields; live lifetime probes carry verified world/body/owner.
GrabIntent scopeProbe;
// Scope-unwind and authored-owner diagnostics can run in the same script
// invocation. Give each its own transaction, just as their fixtures are
// independent; a cancelled unwind probe remains occupied until return.
GrabIntent unwindProbe;
bool scopeProbeArmed=false;
uintptr_t base=0;
LogFunction log=nullptr;
std::atomic<DWORD> engineThread{0};
std::atomic<bool> stopped{false};
BvrLifecycle lifecycle{};
MenuPress menuPress;
MenuPress hintContinuePress;
uint64_t hintContinueReady=0;
MenuPress inventoryPress;
PresentationHold creditsHold;
uint64_t statsPanelEpoch=0;
uint64_t menuPauseEpoch=0,creditsPresentationEpoch=0,playerInactiveEpoch=0;
PanelPointer panelPointers[2],privatePanelPointer;
void resetPanelPointers(){for(auto& pointer:panelPointers)pointer.reset();}
bool privatePanelEnabled=false;
int64_t privatePanelFrame=0;
unsigned panelHand=1,panelPage=0,panelSurface=0;
PanelControls panelControls;
bool privatePanelCancelEnabled=false;
int64_t privatePanelCancelFrame=0;
struct InventoryEdgeProbe {MenuPress input;int64_t frame=0;bool enabled=false;} inventoryEdgeProbe;
FingerResetMenu fingerResetMenu;
void* playerCamera=nullptr;
bool owner() {return engineThread.load(std::memory_order_acquire)==GetCurrentThreadId();}
bool allowed() {return owner() && !stopped.load(std::memory_order_acquire);}
InputMode inputMode;
bool configureInputMode(unsigned mode){return allowed()&&inputMode.configure(mode);}
unsigned activeInputMode(){return inputMode.active();}
bool motionInputEnabled(){return allowed()&&inputMode.motion();}
// R37 debug 2a item 7 fixture probe (background test sessions only): one shot. Armed by the
// history; stamped when the native OnUse is permitted to fire (weaponFirePermitted: the drawn gun
// frame of the latest render and the reticle there are frozen); then every projectile ray cast in
// the first update that casts one (the BulletHandler's first segment of each bullet/pellet) is
// accumulated. The aim reticle's own ray uses VR_ReticleClosestBody and is never recorded.
struct ShotProbeRecord {
    uint64_t epoch=0,rayStep=0,age=0;bool armed=false,stamped=false,frameOk=false,reticleOk=false,rays=false;
    Matrix frame=identity();Vec3 reticle{},startSum{},dirSum{},firstHitPoint{};unsigned count=0,calls=0,hits=0;bool firstHit=false;float firstHitDistance=-1;
} shotProbeRecord;
bool physicalSourceSessionActive();
bool shotProbeAllowed(){return allowed()&&(physicalRoundSourceProbe()||physicalSourceSessionActive());}
void noteShotProbeRay(uint64_t epoch,const Vec3& start,const Vec3& dir,float distance,bool hit){
    auto& p=shotProbeRecord;
    if(!p.armed||!p.stamped||p.epoch!=epoch||!finite(start)||!finite(dir))return;
    ++p.calls;
    if(!p.rays){p.rays=true;p.rayStep=lifecycle.step;}
    Vec3 u=dir;if(!unit(u))return;
    if(lifecycle.step==p.rayStep){
        ++p.count;p.startSum={p.startSum.x+start.x,p.startSum.y+start.y,p.startSum.z+start.z};p.dirSum={p.dirSum.x+u.x,p.dirSum.y+u.y,p.dirSum.z+u.z};
    }
    // The first hit of the shot (a revolver bullet: its own later segments).
    if(hit&&!p.firstHit&&std::isfinite(distance)&&distance>=0){p.firstHit=true;p.firstHitDistance=distance;
        p.firstHitPoint={start.x+u.x*distance,start.y+u.y*distance,start.z+u.z*distance};}
    if(hit)++p.hits;
}
void* projectileClosestBody(uint64_t epoch,void* world,const Vec3* start,const Vec3* dir,float length,float* distance,Vec3* normal) {
    if(!allowed())return nullptr;
    float d=-1;Vec3 n{};float* dd=distance?distance:&d;
    void* body=nativeProjectileClosestBody(epoch,world,start,dir,length,dd,normal?normal:&n);
    if(start&&dir&&shotProbeRecord.armed)noteShotProbeRay(epoch,*start,*dir,*dd,body!=nullptr);
    return body;
}
void* reticleClosestBody(uint64_t epoch,void* world,const Vec3* start,const Vec3* dir,float length,float* distance,Vec3* normal) {
    return allowed()?nativeProjectileClosestBody(epoch,world,start,dir,length,distance,normal):nullptr;
}
bool shotProbeArm(uint64_t epoch,const EntityIdentity* gunMesh){
    if(!shotProbeAllowed()||!gunMesh||epoch!=lifecycle.epoch)return false;
    shotProbeRecord=ShotProbeRecord{};shotProbeRecord.epoch=epoch;shotProbeRecord.armed=true;
    return armNativeShotProbeFrame(epoch,*gunMesh);
}
void stampShotProbe(uint64_t epoch){
    auto& p=shotProbeRecord;if(!p.armed||p.stamped||p.epoch!=epoch)return;
    p.stamped=true;p.frameOk=readNativeShotProbeFrame(epoch,p.frame,p.reticle,p.reticleOk,p.age);
}
// Fields: 0 stamped, 1 rays in the shot's first casting update, 2-4 mean ray start in the drawn
// gun frame (mm), 5-7 mean ray direction in the drawn gun frame (unit), 8 renders between the
// frozen frame and the shot (0 = the render just before), 9 frame captured, 10 reticle captured,
// 11 reticle point's lateral distance from the mean ray (mm), 12 reticle along the mean ray (m),
// 13 first hit distance (m, -1 none), 14 first hit point to the reticle point (mm, -1 n/a),
// 15 projectile calls recorded, 16 hits.
float shotProbeValue(uint64_t epoch,unsigned field){
    const auto& p=shotProbeRecord;
    if(!shotProbeAllowed()||!p.armed||p.epoch!=epoch)return -1.f;
    if(field==0)return p.stamped?1.f:0.f;
    if(field==1)return float(p.count);
    if(field==15)return float(p.calls);
    if(field==16)return float(p.hits);
    if(field>=17 && field<=21)return shotMotionProbeValue(epoch,field);
    if(field==8)return float(p.age);
    if(field==9)return p.frameOk?1.f:0.f;
    if(field==10)return p.reticleOk?1.f:0.f;
    if(!p.count||!p.frameOk)return -1.f;
    const float k=1.f/float(p.count);
    const Vec3 start{p.startSum.x*k,p.startSum.y*k,p.startSum.z*k};
    Vec3 dir{p.dirSum.x*k,p.dirSum.y*k,p.dirSum.z*k};if(!unit(dir))return -1.f;
    const Matrix inv=inverseRigid(p.frame);
    const Vec3 o=transform(inv,start);
    Vec3 dl{inv.m[0]*dir.x+inv.m[1]*dir.y+inv.m[2]*dir.z,inv.m[4]*dir.x+inv.m[5]*dir.y+inv.m[6]*dir.z,inv.m[8]*dir.x+inv.m[9]*dir.y+inv.m[10]*dir.z};
    if(!unit(dl))return -1.f;
    const Vec3 rr=subtract(p.reticle,start);const float along=dot(rr,dir);
    const Vec3 lat{rr.x-dir.x*along,rr.y-dir.y*along,rr.z-dir.z*along};
    switch(field){
        case 2:return o.x*1000.f;case 3:return o.y*1000.f;case 4:return o.z*1000.f;
        case 5:return dl.x;case 6:return dl.y;case 7:return dl.z;
        case 11:return p.reticleOk?std::sqrt(dot(lat,lat))*1000.f:-1.f;
        case 12:return p.reticleOk?along:-1.f;
        case 13:return p.firstHit?p.firstHitDistance:-1.f;
        case 14:{if(!p.firstHit||!p.reticleOk)return -1.f;const Vec3 h=subtract(p.firstHitPoint,p.reticle);return std::sqrt(dot(h,h))*1000.f;}
        default:return -1.f;
    }
}
bool gunRaySegmentProbe(uint64_t epoch,unsigned kind,Vec3* start,Vec3* dir) {
    return allowed()&&probeNativeGunRaySegment(epoch,kind,start,dir);
}
int gunRayHandProbe(uint64_t epoch,void* body) {
    return allowed()?probeNativeGunRayHand(epoch,body):-1;
}
int rayCharacterProbe(uint64_t epoch,void* world,void* body) {
    return allowed()?probeNativeRayCharacter(epoch,world,body):-1;
}
int gunIndexRenderMeshProbe(uint64_t epoch,unsigned kind,const EntityIdentity* mesh) {
    return allowed()?probeNativeGunIndexRenderMesh(epoch,kind,mesh):-1;
}
#include "sound_event_probe.inc"
#include "casing_noise_probe.inc"
float privateFreeSweepStat(unsigned side,unsigned field){return physicalRoundSourceProbe()?readNativeFreeSweepStat(side,field):-1.f;}
bool privateFreeSweepReset(){if(!physicalRoundSourceProbe())return false;resetNativeFreeSweepStats();return true;}
bool privateFreeSweepBench(uint64_t epoch,unsigned side,const Matrix* pose,unsigned repeats,unsigned mode,float* ms,unsigned* hits,unsigned* pairs){
    if(!ms||!hits||!pairs||!pose)return false;
    *ms=-1;*hits=0;*pairs=0;
    return physicalRoundSourceProbe()&&allowed()&&epoch==lifecycle.epoch&&benchNativeFreeSweep(epoch,side,*pose,repeats,mode,*ms,*hits,*pairs);
}
bool configureHaptics(bool enabled,float strength) {
    if(!allowed())return false;
    const bool previousEnabled=interactionHaptics.enabled();
    const float previousStrength=interactionHaptics.strength();
    if(!interactionHaptics.configure(enabled,strength))return false;
    hapticSettingsChanged|=previousEnabled!=interactionHaptics.enabled()||previousStrength!=interactionHaptics.strength();
    return true;
}
bool hapticsEnabled(){return allowed()&&interactionHaptics.enabled();}
float hapticStrength(){return allowed()?interactionHaptics.strength():0;}
bool configureUiDistances(unsigned panel,unsigned subtitle){return allowed()&&uiDistances.configure(panel,subtitle);}
bool configurePresentationPreferences(bool mirror,bool fingers) {
    if(!allowed())return false;
    desktopMirrorPreference=mirror;fingerTrackingPreference=fingers;return true;
}
bool desktopMirrorPreferenceValue(){return allowed()&&desktopMirrorPreference;}
bool fingerTrackingPreferenceValue(){return allowed()&&fingerTrackingPreference;}
unsigned analogRolesRequested=0,analogRolesApplied=0;
bool configureAnalogRoles(unsigned mask){if(!allowed()||mask>3)return false;analogRolesRequested=mask;return true;}
unsigned analogRolesSetting(){return allowed()?analogRolesRequested:0;}
unsigned analogRolesActive(){return allowed()?analogRolesApplied:0;}
bool analogRolesIdle(unsigned side){
    if(!allowed()||side>1||currentExecution||lifecycle.phase==BVR_LOADING||lifecycle.handoff||
       !nativeAnalogRolesIdle(side)||!nativePresenterAnalogRolesIdle(side)||
       panelPointers[side].ownsGesture()||privatePanelPointer.ownsGesture())return false;
    if(roundSourceOffers[0].token||roundSourceOffers[1].token||cordFrame.held||cylinderTurn.holding()||
       pinInputState.valid||flareInputState.valid||healthLidInputState.valid)return false;
    return toolFrames[side].kind==0;
}
// R88t (user 2026-12-01: "If I hold grip and, say, open the inventory chest, save, go through a map change,
// etc, my hand gets stuck until I release grip. If I do the same actions, but not grip anything, it's fine."):
// every transition closes world interaction until the controls are observed neutral, and a closed grip was never
// neutral, so an EMPTY fist kept both hands frozen (no controller frame reaches the hands while the barrier is
// shut). A closed grip on a hand that owns nothing (no hold, grip, release, mechanism, grab transaction, tool,
// cord, pin, lid, round offer or panel gesture) is not an action in progress: it counts as neutral. It still
// cannot grab or press anything: HandGripEdge starts a press only from the armed state, which needs the grip
// observed open (< .28) first. Triggers and buttons keep blocking the barrier as before.
// User follow-up (2026-12-01: "what if I'm holding something? Why does it have to be an empty grip?"): a closed grip
// on an item the hand STILL holds after the transition is that continuing hold, not a new action (as the gun/tool
// exceptions above): no new grab can start while the barrier is shut, so a live hold now predates it. It also counts
// as neutral; letting go would otherwise be the only way to unfreeze, and letting go drops the item.
static bool emptyGripNeutral(unsigned side){
    if(side>1||currentExecution)return false;
    if(nativeHeldGripTicket(lifecycle.epoch,side))return true;
    if(!nativeAnalogRolesIdleForEmptyGrip(side)||!nativePresenterAnalogRolesIdle(side)||
       panelPointers[side].ownsGesture()||privatePanelPointer.ownsGesture())return false;
    if(roundSourceOffers[0].token||roundSourceOffers[1].token||cordFrame.held||cylinderTurn.holding()||
       pinInputState.valid||flareInputState.valid||healthLidInputState.valid)return false;
    return toolFrames[side].kind==0;
}
// R88ad (holdfreezesuspend :hf-box:emptyhand on 1928: after the item box closed, an empty left hand still squeezing
// kept world interaction off): which emptyGripNeutral term refuses, as a bit mask (bounded log in the barrier wait).
static unsigned emptyGripNeutralWhy(unsigned side){
    if(side>1)return 1u<<31;
    unsigned why=0;
    if(currentExecution)why|=1;
    if(!nativeAnalogRolesIdleForEmptyGrip(side))why|=2;
    if(!nativePresenterAnalogRolesIdle(side))why|=4;
    if(panelPointers[side].ownsGesture()||privatePanelPointer.ownsGesture())why|=8;
    if(roundSourceOffers[0].token||roundSourceOffers[1].token)why|=16;
    if(cordFrame.held||cylinderTurn.holding())why|=32;
    if(pinInputState.valid||flareInputState.valid||healthLidInputState.valid)why|=64;
    if(toolFrames[side].kind!=0)why|=128u|(toolFrames[side].kind<<8);
    return why;
}
bool configureVisualComfort(unsigned mask) {
    if(!allowed()||mask>0x3fffff)return false;
    visualComfortMask=mask;return true;
}
unsigned visualComfortValue(){return allowed()?visualComfortMask:0;}
bool configureVignette(unsigned mode){if(!allowed()||mode>3)return false;vignetteMode=mode;return true;}
bool configureFoveation(bool enabled,unsigned inner,unsigned outer,bool coarse,bool protection){return allowed()&&foveation::configure(enabled,inner,outer,coarse,protection);}
unsigned foveationConfig(){return allowed()?foveation::preference.load():0;}
bool foveationTiming(){return allowed()&&foveation::measure.load();}
bool configureFoveationTiming(bool enabled){if(!allowed())return false;foveation::measure=enabled;return true;}
unsigned vignetteValue(){return allowed()?vignetteMode:0;}
// R88 (user 2026-11-27) BunkerVR/CutsceneView: 0 2D flatscreen panel, 1 3D with
// comfort (default), 2 Full 3D. Lives in lifecycle (kept across departures).
bool configureCutsceneView(unsigned mode){
    if(!allowed())return false;
    const unsigned before=lifecycle.cutscene_view;
    if(!bvr_set_cutscene_view(&lifecycle,mode))return false;
    if(before!=mode)log("Cutscene view configured: %u",mode);
    return true;
}
unsigned cutsceneViewValue(){return allowed()?lifecycle.cutscene_view:unsigned(BVR_CUTSCENE_COMFORT);}
// R88b (user 2026-11-27, "only the trench opening plays in 2D"): the adapter marks the
// trench opening (its black intro and the enter_trenches clip) as a flat scene.
bool flatScene(bool active){
    if(!allowed())return false;
    const bool before=lifecycle.flat_scene!=0;
    bvr_flat_scene(&lifecycle,active);
    if(before!=active)log("Flat scene: %d epoch=%llu view=%u",int(active),static_cast<unsigned long long>(lifecycle.epoch),
        lifecycle.cutscene_view);
    return true;
}
// R88e: the developer's private announcement-trailer session (tools/trailer_patches.py). Set only by the
// launcher's --launch-trailer (which needs the private BunkerVR/trailer_init.xml, never installed by the
// setup) or the harness's --trailer-scene; read once.
// R88l (audit: an inherited BUNKER_VR_TRAILER enabled the trailer patches in any launch): the flag counts only
// with the trailer launch itself (the game's command line names BunkerVR/trailer_init.xml and that file exists
// beside the executable, as --launch-trailer requires) or in a private background test session (--trailer-scene).
bool trailerScene(){
    static const bool value=[]{
        wchar_t flag[4]{};
        if(GetEnvironmentVariableW(L"BUNKER_VR_TRAILER",flag,4)!=1||flag[0]!=L'1')return false;
        if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1')return true;
        const wchar_t* line=GetCommandLineW();bool named=false;
        static const wchar_t needle[]=L"bunkervr/trailer_init.xml";const size_t n=sizeof(needle)/sizeof(needle[0])-1;
        for(const wchar_t* p=line;p&&*p&&!named;++p){
            size_t i=0;
            for(;i<n&&p[i];++i){wchar_t c=p[i];if(c==L'\\')c=L'/';if(c>=L'A'&&c<=L'Z')c=wchar_t(c-L'A'+L'a');if(c!=needle[i])break;}
            named=i==n;
        }
        if(!named)return false;
        wchar_t exe[MAX_PATH]{};const DWORD length=GetModuleFileNameW(nullptr,exe,MAX_PATH);
        if(!length||length>=MAX_PATH)return false;
        std::wstring init(exe,length);const auto slash=init.find_last_of(L"\\/");
        if(slash==std::wstring::npos)return false;
        init.resize(slash);init+=L"\\BunkerVR\\trailer_init.xml";
        return GetFileAttributesW(init.c_str())!=INVALID_FILE_ATTRIBUTES;
    }();
    return allowed()&&value;
}
bool configureAA(unsigned mode){if(!allowed()||mode>2)return false;if(mode!=aaMode){aaMode=mode;smaaReady=smaaArmed=false;}return true;}
unsigned aaValue(){return allowed()?aaMode:1;}
bool aaReady(){return allowed()&&aaMode==2&&smaaReady;}
void armSmaa(bool value){smaaArmed=value&&aaReady();}
bool configureTextureBudget(bool enabled){
    if(!allowed()||(enabled&&!nativeTextureBudgetAvailable()))return false;
    requestNativeTextureBudget(enabled);return true;
}
bool textureBudgetEnabled(){return allowed()&&nativeTextureBudgetRequested();}
bool textureBudgetAvailable(){return allowed()&&nativeTextureBudgetAvailable();}
unsigned textureBudgetMiB(){return allowed()?nativeTextureBudgetMiB():0;}
bool hideVisualEffect(unsigned effect) {
    // R20 (user report: double vision when hurt): the image trail (2)
    // accumulates in one native buffer that both eye passes share
    // (stereo_renderer: one full native post traversal per eye), so in stereo
    // it blends the other eye's view into each eye. It cannot be shown
    // correctly in the headset and is hidden whenever the headset presents,
    // whatever the comfort mask. Native damage/low-health/stalker state and
    // callbacks are unchanged; only the final amount submitted is zero.
    if(effect==2)return allowed()&&visualComfortPresentation;
    return allowed()&&visualComfortPresentation&&effect<22&&(visualComfortMask&(1u<<effect));
}
bool screenEdgeCameraSuppressed() {
    // Desktop focus margins must not rotate a view presented in the headset.
    // Do not depend on hand ownership/tracking or optional effect preferences.
    return allowed()&&visualComfortPresentation;
}
unsigned panelDistanceIndex(){return allowed()?uiDistances.panelIndex():25;}
unsigned subtitleDistanceIndex(){return allowed()?uiDistances.subtitleIndex():0;}
// R37 U7: VR subtitle follow and width (gui_hooks).
bool configureSubtitles(unsigned follow,unsigned width){return allowed()&&guiConfigureSubtitles(follow,width);}
unsigned subtitleFollowSetting(){return allowed()?guiSubtitleFollow():0;}
unsigned subtitleWidthSetting(){return allowed()?guiSubtitleWidth():1;}
// Private (isolated background fixture only): the subtitle panel as last drawn.
bool privateSubtitlePanelPose(Vec3* anchor,Vec3* normal,Vec3* right,Vec3* head,Vec3* gaze,Vec3* info,Vec3* stats) {
    wchar_t background[4]{};
    for(Vec3* v:{anchor,normal,right,head,gaze,info,stats})if(v)*v=Vec3{};
    if(!allowed()||GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)!=1||background[0]!=L'1')return false;
    return guiSubtitlePanelPose(anchor,normal,right,head,gaze,info,stats);
}
bool requestFingerReset(bool cancel){return allowed()&&fingerResetMenu.request(cancel,GetTickCount64());}
unsigned fingerResetState(){return allowed()?fingerResetMenu.state():5;}
unsigned fingerResetCountdown(){return allowed()?fingerResetMenu.countdown():0;}
bool requestMenuImage() {
    wchar_t background[4]{};
    if(!allowed()||!lifecycle.pause||GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)!=1||background[0]!=L'1')return false;
    menuImageRequested=true;return true;
}
bool requestInventoryImage() {
    wchar_t background[4]{};
    if(!allowed()||!lifecycle.inventory||GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)!=1||background[0]!=L'1')return false;
    menuImageRequested=true;return true;
}
bool healthPreviewEnabled() {
    wchar_t background[4]{},preview[4]{};
    return allowed()&&GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)==1&&background[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_HEALTH_PREVIEW",preview,4)==1&&preview[0]==L'1';
}
uint64_t healthPreviewImageEpoch=0;
bool weaponPreviewEnabled() {
    wchar_t background[4]{},preview[4]{};
    return allowed()&&GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)==1&&background[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_WEAPON_PREVIEW",preview,4)==1&&preview[0]==L'1';
}
uint64_t weaponPreviewImageEpoch=0;
Matrix weaponPreviewCamera=identity();
bool requestWeaponPreviewImage(const Matrix* camera) {
    if(!weaponPreviewEnabled()||!bvr_world_ready(&lifecycle)||!camera||!rigidMatrix(*camera))return false;
    weaponPreviewCamera=*camera;
    weaponPreviewImageEpoch=lifecycle.epoch;return true;
}
bool weaponPreviewPose(unsigned kind,unsigned part,Matrix* output) {
    if(!output)return false;*output=identity();
    if(!weaponPreviewEnabled()||kind>2||part>21)return false;
    wchar_t triggerFlag[4]{};
    const bool trigger=kind<2&&GetEnvironmentVariableW(L"BUNKER_VR_WEAPON_TRIGGER_PREVIEW",triggerFlag,4)==1&&triggerFlag[0]==L'1';
    if(part==21)return trigger&&gunTriggerBonePose(kind,true,*output);
    Matrix item,hand,fingers[19];
    const unsigned side=kind==2?0:1;
    const int clip=kind==2?findAuthoredHandClip("tool_magnetlampe_idle_larm",0):weaponHandClip(kind);
    if(clip<0)return false;
    if(kind==2){if(!controllerLanternPose(identity(),item,hand))return false;}
    else if(!controllerWeaponPose(kind,identity(),item,hand))return false;
    if(part==0){*output=item;return true;}
    if(part==1){*output=hand;return true;}
    if(!(trigger?gunIndexPose(kind,true,fingers):authoredHandPose(static_cast<unsigned>(clip),side,0,fingers)))return false;
    *output=fingers[part-2];return true;
}
bool lanternPullPreviewPose(unsigned part,Matrix* output) {
    if(!output)return false;*output=identity();
    if(!weaponPreviewEnabled()||part>26)return false;
    Matrix item,left,local[6],world[6],fingers[19];
    if(!controllerLanternPose(identity(),item,left)||!authoredCordPose(0,0,local)||
       !cordWorldFrames(multiply(item,lanternCordParent),local,world)||
       !toolHandPose(1,HandTool::LanternCord,fingers))return false;
    if(part==0){*output=item;return true;}
    if(part>=2&&part<=20){*output=fingers[part-2];return true;}
    // Representative baseline acquisition: free right index at 72% curl
    // touches the resting ring, then authored fingers replace the free pose.
    // Keep the root fixed, matching the production contact-preserving change.
    Matrix free[19],joints[19],palm;
    const float curls[5]{.72f,.72f,0,0,0};
    const auto* points=nativeHandLandmarks[1];
    if(!freeHandPose(1,curls,free)||!palmFrame(points[0],points[1],points[2],points[3],palm))return false;
    Matrix root=multiply(controllerHandReference[1],inverseRigid(palm));
    const auto& fit=metricHandFits[1];
    for(unsigned i=0;i<19;++i) {
        const auto& link=fit.fingers[i];
        joints[i]=multiply(link.parent<0?fit.wrist:joints[link.parent],free[i]);
        if(handJointDefinitions[1][i].finger==1&&link.next<0) {
            const Vec3 tip=transform(root,transform(joints[i],link.tip));
            root.m[3]+=world[5].m[3]-tip.x;root.m[7]+=world[5].m[7]-tip.y;root.m[11]+=world[5].m[11]-tip.z;
            if(part==1){*output=root;return true;}
            Matrix ring,cord[6];
            if(!lanternPullRingPose(root,ring)||!tautCordPose(multiply(item,lanternCordParent),ring,cord))return false;
            *output=cord[part-21];return true;
        }
    }
    return false;
}
// Private (isolated background stereo fixture only): a scripted eye-pair
// capture now, e.g. of the open bag's front panel. Consumed by the runtime.
unsigned stereoImageRequested=0;
unsigned stereoImagePairCount=1;
bool privateStereoEnabled() {
    wchar_t background[4]{},stereoFlag[4]{};
    return allowed()&&bvr_world_ready(&lifecycle)&&
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)==1&&background[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_STEREO",stereoFlag,4)==1&&stereoFlag[0]==L'1';
}
bool requestStereoImageSeries(unsigned label,unsigned pairs) {
    if(!label||label>99||!pairs||pairs>4||!privateStereoEnabled())return false;
    stereoImageRequested=label;stereoImagePairCount=pairs;return true;
}
bool requestStereoImage(unsigned label){return requestStereoImageSeries(label,1);}
void privateMeasureEnvironmentFrames(uint64_t epoch){
    if(epoch!=lifecycle.epoch||!privateStereoEnabled()||!perfEnabled())return;
    profileShellEntry(16000);
    log("Private environment clock: tick=%llu",static_cast<unsigned long long>(GetTickCount64()));
}
struct PrivateEdgeGlow {
    uint64_t epoch=0,step=0;
    EntityIdentity part{},parent{};
    bool replay=false;
} edgeGlow;
void* privateResolveEdgePart(const EntityIdentity& id,const EntityIdentity& parent){
    // AngelScript cLux_ID_SubMeshEntity uses the type-5 world lookup
    // (FUN_1403748f0), which adjusts iRenderable to the submesh receiver.
    // The type-4 mesh resolver used by native_hands.cpp is a different API.
    using Resolve=void* (*)(const EntityIdentity*);
    auto* part=reinterpret_cast<Resolve>(base+bvr::retail::resolve_submesh)(&id);
    if(part&&nativeRead<EntityIdentity>(part,0xa8)==id)return part;
    // Named/held submeshes can be resolvable only through their current mesh.
    // The verified mesh child vector is also used by the native visibility
    // probe in native_hands.cpp. Retain neither the owner nor its children.
    auto* mesh=reinterpret_cast<Resolve>(base+bvr::retail::current_map_mesh_id_resolver)(&parent);
    if(!mesh)return nullptr;
    const auto begin=nativeRead<uintptr_t>(mesh,0x208),end=nativeRead<uintptr_t>(mesh,0x210);
    if(!begin||end<begin||(end-begin)%sizeof(void*)!=0||(end-begin)/sizeof(void*)>512)return nullptr;
    for(auto at=begin;at<end;at+=sizeof(void*)){
        auto* candidate=nativeRead<void*>(reinterpret_cast<void*>(at),0);
        if(candidate&&nativeRead<EntityIdentity>(candidate,0xa8)==id)return candidate;
    }
    return nullptr;
}
void* privateEdgeEffectHandler(){
    // AngelScript cLux_GetEffectHandler; same root+0xe8 as nativeScreenFadeAlpha.
    return reinterpret_cast<void* (*)()>(base+bvr::retail::get_effect_handler)();
}
bool publishPrivateEdgeGlow(uint64_t epoch,const EntityIdentity* part,const EntityIdentity* parent,void* livePart,void* liveEffect,bool replay) {
    if(!part||part->isInvalid()||!parent||parent->isInvalid()||!livePart||!liveEffect||epoch!=lifecycle.epoch||!privateStereoEnabled())return false;
    // Compare against typed native objects borrowed directly from script in
    // this call. Only the generation-backed ID is retained for the renderer.
    const bool resolved=privateResolveEdgePart(*part,*parent)==livePart;
    const bool sameID=nativeRead<EntityIdentity>(livePart,0xa8)==*part;
    const bool handler=privateEdgeEffectHandler()==liveEffect&&nativeRead<uintptr_t>(liveEffect,0)==base+bvr::retail::effect_handler_vtable;
    if(!resolved||!sameID||!handler){
        static unsigned rejections=0;
        if(rejections++<3)log("Private edge binding mismatch: resolved=%d identity=%d handler=%d",resolved,sameID,handler);
        return false;
    }
    edgeGlow={epoch,lifecycle.step,*part,*parent,replay};
    return true;
}
bool requestHealthPreviewImage() {
    if(!healthPreviewEnabled()||!bvr_world_ready(&lifecycle))return false;
    healthPreviewImageEpoch=lifecycle.epoch;return true;
}
bool healthPreviewPose(unsigned kind,unsigned part,Matrix* output) {
    if(!output)return false;*output=identity();
    if(!healthPreviewEnabled()||kind>1||part>20)return false;
    Matrix item,hand,fingers[19];
    if(!controllerHealthPose(kind,identity(),item,hand))return false;
    if(part==0){*output=item;return true;}
    if(part==1){*output=hand;return true;}
    if(!healthFingerPose(kind,1,fingers))return false;
    *output=fingers[part-2];return true;
}
bool healthApplicationPose(unsigned kind,unsigned side,float time,unsigned joint,Matrix* output) {
    if(!output)return false;*output=identity();
    if(!healthPreviewEnabled()||kind>1||side>1||joint>=19)return false;
    const int clip=healthApplicationHandClip(kind,side);
    Matrix fingers[19];
    if(clip<0||!authoredHandPose(static_cast<unsigned>(clip),side,time,fingers))return false;
    *output=fingers[joint];return true;
}
bool healthApplicationFrame(unsigned kind,unsigned side,float time,unsigned part,Matrix* output) {
    if(!output)return false;*output=identity();
    if(!healthPreviewEnabled()||part>2)return false;
    Matrix item,hand;
    if(!controllerHealthApplicationPose(kind,side,time,identity(),item,hand))return false;
    *output=part==0?item:part==1?hand:authoredSockets[side].wrist;return true;
}
bool healthLidPreviewFrame(unsigned part,Matrix* output) {
    if(!output)return false;*output=identity();
    if(!healthPreviewEnabled()||part>1)return false;
    Matrix lid,hand;
    if(!controllerHealthLidPose(identity(),lid,hand))return false;
    *output=part==0?lid:hand;return true;
}
bool healthLidPreviewPose(float progress,Matrix* output) {
    if(!output)return false;*output=identity();
    return healthPreviewEnabled()&&HealthLidPull::pose(progress,*output);
}
uint64_t execute(void* script) {
    if(!allowed())return originalExecute(script);
    const auto parent=currentExecution;
    const auto scope=executionSerial==UINT64_MAX?uint64_t{0}:++executionSerial;
    currentExecution=scope;
    const ExecutionFrame frame{scope,executionHead};executionHead=&frame;
    struct Unwind {
        uint64_t scope,parent;
        const ExecutionFrame* previous;
        ~Unwind(){
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
            static unsigned visits=0,samples=0;
            static long long clocks[3]{};
            const bool sample=privateInputTiming143() && !(++visits%32);
            LARGE_INTEGER a{},b{},c{},d{};
            if(sample)QueryPerformanceCounter(&a);
#endif
            roundCreation.finishScope(scope);
            finishRoundSourceScope(scope);
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
            if(sample)QueryPerformanceCounter(&b);
#endif
            finishNativeGrabScriptScope(scope);scopeProbe.finishScope(scope);unwindProbe.finishScope(scope);
            executionHead=previous;currentExecution=parent;
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
            if(sample)QueryPerformanceCounter(&c);
#endif
            if(!parent)publishNativeHeldSaveSnapshot();
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
            if(sample){
                QueryPerformanceCounter(&d);
                clocks[0]+=b.QuadPart-a.QuadPart;clocks[1]+=c.QuadPart-b.QuadPart;clocks[2]+=d.QuadPart-c.QuadPart;
                if(++samples==512){
                    LARGE_INTEGER frequency{};QueryPerformanceFrequency(&frequency);
                    const double us=1e6/(frequency.QuadPart*samples);
                    log("R77 script exits: visits=%u tick=%llu roundUs=%.3f grabUs=%.3f saveUs=%.3f",visits,GetTickCount64(),us*clocks[0],us*clocks[1],us*clocks[2]);
                    samples=0;clocks[0]=clocks[1]=clocks[2]=0;
                }
            }
#endif
        }
    } unwind{scope,parent,frame.parent};
    // HPL releases its prepared context after Execute, including AngelScript
    // exceptions. The same return boundary retires any abandoned nomination.
    return originalExecute(script);
}
bool armScopeProbe() {
    if(!allowed()||!currentExecution||scopeProbeArmed)return false;
    GrabIntentIdentity identity{1,1,1,1,1,currentExecution,1,1,1,1,1,1,1,{}};
    scopeProbeArmed=unwindProbe.begin(identity)!=0;
    // Exercise the cancelled-but-still-occupied case as well as normal scope
    // cleanup. Only the matching engine return can free this diagnostic scope.
    unwindProbe.cancel();
    return scopeProbeArmed&&unwindProbe.busy();
}
bool scopeProbeFinished(){return allowed()&&scopeProbeArmed&&!unwindProbe.busy();}
int version() {
    if(!allowed()) return 0;
    static bool reported=false;
    if(!reported) {reported=true;log("Script-to-native VR API call verified on engine thread");}
    return 1;
}
uint64_t epoch() {return allowed()?lifecycle.epoch:0;}
// Cleanup-only identity remains readable after input/render submission stops.
// It grants no poses, input, reservations or new interaction authority.
uint64_t cleanupEpoch() {return owner()?lifecycle.epoch:0;}
void cancelHolsterPlacementOnDepart();
uint64_t depart(int phase) {
    if(!allowed() || phase<BVR_TITLE || phase>BVR_CREDITS) return 0;
    cancelHolsterPlacementOnDepart();
    digitalBindings.invalidate();
    cameraCenter.cancel();
    stopCasingNoiseProbe();stopSoundProbe();restoreGunRenderPose();gunDisplayOwner.clear();gunMuzzleReference.clear();gunDisplayPresentation=false;
    interactionHaptics.clear();shoulderBuzz.clear();
    clearControllerSnapshots();
    playerCamera=nullptr; // Borrowed identity only; never destroy native objects.
    menuPress.reset();
    guiDepart();
    // Revoke acquisition before authored leave callbacks can reenter. Drain
    // ownership while the old map is still current, before advancing epoch.
    bvr_after_end_frame(&lifecycle,false);
    clearNativeFlareContact();
    clearNativeHands();
    flushNativeGrabCleanup();
    auto token=bvr_depart(&lifecycle,static_cast<BvrPhase>(phase));
    log("Script lifecycle depart phase=%d epoch=%llu",phase,static_cast<unsigned long long>(token));
    return token;
}
bool enter(uint64_t token,uint64_t world) {
    if(!allowed()) return false;
    bool accepted=bvr_enter(&lifecycle,token,world)!=0;
    log("Script map enter epoch=%llu world=%llu accepted=%d",static_cast<unsigned long long>(token),static_cast<unsigned long long>(world),accepted);
    return accepted;
}
bool ready(uint64_t token,uint64_t world,uint64_t step) {return allowed() && bvr_map_ready(&lifecycle,token,world,step);}
bool update(uint64_t token,uint64_t world,uint64_t step) {return allowed() && bvr_step(&lifecycle,token,world,step);}
bool handoff(uint64_t token) {
    if(!allowed()) return false;
    bool accepted=bvr_gameplay_handoff(&lifecycle,token)!=0;
    log("Script gameplay handoff epoch=%llu accepted=%d",static_cast<unsigned long long>(token),accepted);
    return accepted;
}
// R37 U3 L8 (1421: opening the menu while holding the shotgun released it and it was dropped
// at resume; natively the equipped weapon persists across the pause). Opening the menu tears
// the physical hands down (interaction off), so the gun cannot stay physically held through
// it. The hand that held a gun when the menu opened is recorded here; at resume the gun's
// release is turned into a holster stow plus the existing restore-into-hand transaction
// (gun_restoration325.hps) for that same hand, and a hand that held it sticky (grip open)
// reads as still gripping for that restore (stickyOwnerKey) so it comes back the same way.
// frozen: recorded for a gun the hold freeze kept (R88i P1 #9 gap (b), hold_freeze.h recordFrozenPauseGun).
struct PauseGunResume {uint64_t epoch=0,resumed=0;unsigned kind=2;bool sticky=false,drawing=false,frozen=false;};
PauseGunResume pauseGunResume[2];
bool interaction();
bool holdFreezeAuthorityImpl(uint64_t epoch);
static bool holdFreezeResuming(unsigned side);
// R88j (hold_freeze.h mechanism records): this hand's live mechanism-grip key (0 = none), defined beside
// the door hand anchors; the time the last freeze ended (its settling window).
static uint64_t mechanismFreezeKey(unsigned side,uint64_t now);
uint64_t holdFreezeEndStamp=0;
// R88i P1 #9 gap (b): which gun each hand physically held at the latest input sample with world interaction
// (scriptGunPhysicalHand; the headset path clears the display owner once its presentation is lost, before the
// sample that begins the freeze), and the gun kind of each hand the freeze kept (2 = none).
struct GunHandsSnapshot {uint64_t epoch=0,world=0,sample=0;unsigned side[2]{2,2};} gunHandsSnapshot;
struct FrozenGunOwner {uint64_t epoch=0,world=0;unsigned kind[2]{2,2};} frozenGunOwner;
uint64_t inputSampleSerial=0;
static unsigned frozenGunKind(unsigned side){
    const auto& f=frozenGunOwner;
    return side<2&&f.epoch&&f.epoch==lifecycle.epoch&&f.world==lifecycle.world?f.kind[side]:2;
}
// R37 debug 2a item 3 (L8; gunpause on 1437: the gun was never restored into the hand, 0/4). Two
// deadlocks, verified in code: (1) grip HELD through the menu: interaction returns only once the
// input is neutral (bvr_observe_neutral), the stow + restore that would make the held grip count
// as a continuing restore needs interaction, so neither happens until the player lets go; (2) grip
// OPEN (the gun was held sticky): the restore needs a continuing grip >= .28, the hand reads open.
// This hand (it held a gun when the menu opened) is pending for 4 s after the menu closed: its held
// grip does not block the neutral observation, and while its restore is armed a sticky-held gun
// reads as still held (a restore-scoped sticky owner), so the gun comes back into the same hand.
bool pauseGunResumePending(unsigned side,uint64_t now){
    if(side>1)return false;const auto& r=pauseGunResume[side];
    return r.epoch&&r.epoch==lifecycle.epoch&&r.kind<2&&r.resumed&&now>=r.resumed&&now-r.resumed<=4000;
}
void pause(bool active) {
    if(allowed()) {
        if(active&&interaction()){
            for(unsigned kind=0;kind<2;++kind){
                const unsigned side=scriptGunPhysicalHand(lifecycle.epoch,kind);
                if(side>1)continue;
                // A physically held gun is a sticky owner (R23): held whether or not the grip is closed.
                pauseGunResume[side]={lifecycle.epoch,0,kind,stickyGrips[side].holding()};
                static unsigned reports=0;
                if(reports<24){++reports;log("Menu pause with a held gun: side=%u kind=%u sticky=%d phase=%u",side,kind,
                    int(pauseGunResume[side].sticky),unsigned(stickyGrips[side].phase()));}
            }
        }
        // R88i P1 #9 gap (b) (hold_freeze.h recordFrozenPauseGun): a menu opened (keyboard) while a headset input
        // loss keeps a gun. World interaction is off, so the record above is not made and the gun the menu releases
        // was dropped at resume. The hand the freeze kept it in is recorded the same way; it counts as sticky (the
        // freeze reads the kept hold closed until the fresh close, so a returning open grip still restores it).
        else if(active){
            const bool authority=holdFreezeAuthorityImpl(lifecycle.epoch);
            for(unsigned side=0;side<2;++side){
                const unsigned kind=frozenGunKind(side);
                if(!recordFrozenPauseGun(interaction(),authority,holdFreezeResuming(side),kind))continue;
                pauseGunResume[side]={lifecycle.epoch,0,kind,true,false,true};
                static unsigned reports=0;
                if(reports<24){++reports;log("Menu pause with a frozen gun: side=%u kind=%u (headset input lost; restored at the return)",side,kind);}
            }
        }
        if(!active)for(auto& r:pauseGunResume)if(r.epoch==lifecycle.epoch&&r.kind<2&&!r.resumed)r.resumed=GetTickCount64();
        if(active){clearControllerSnapshots();gunDisplayOwner.clear();}
        else fingerResetMenu.request(true,GetTickCount64());
        menuPauseEpoch=active?lifecycle.epoch:0;
        bvr_pause(&lifecycle,active||(statsPanelEpoch&&statsPanelEpoch==lifecycle.epoch));
    }
}
void playerActive(bool active) {
    if(!allowed())return;
    const bool was=lifecycle.cinematic!=0;
    if(!active){clearControllerSnapshots();gunDisplayOwner.clear();}
    playerInactiveEpoch=active?0:lifecycle.epoch;
    const bool credits=creditsPresentationEpoch&&creditsPresentationEpoch==lifecycle.epoch;
    const bool blocked=!active||credits;
    bvr_cinematic(&lifecycle,blocked);
    // R88 cutscene view: an authored camera state may leave the panel; credits never do.
    bvr_camera_cinematic(&lifecycle,!active&&!credits);
    if(was!=blocked){
        log("Script camera control: cinematic=%d epoch=%llu",blocked,static_cast<unsigned long long>(lifecycle.epoch));
        if(blocked)log("Cutscene view: camera=%u view=%u stereo=%d",lifecycle.camera_cinematic,lifecycle.cutscene_view,
            bvr_scene_allows_stereo(&lifecycle));
    }
}
// Only the native DeathHandler brackets a playable death clip. Keep game input
// suspended while the renderer continues using the live player camera.
void deathAnimation(bool active) {
    if(!allowed())return;
    lifecycle.death_animation=active && bvr_world_ready(&lifecycle);
    if(lifecycle.death_animation)playerActive(false);
}
void wiringAnimation(bool active) {
    if(allowed())lifecycle.wiring_animation=active && bvr_world_ready(&lifecycle);
}
bool showingDeathAnimation() {return allowed() && lifecycle.death_animation;}
// The bag (Batch G1) opens the native inventory while its drawing hand keeps
// squeezing: clearing controller snapshots would require a released grip
// before that hand reads again, dropping the bag. Keep them for the bag.
void inventory(bool active,bool pauses) {if(allowed()){if(active&&!lifecycle.bag_open){clearControllerSnapshots();gunDisplayOwner.clear();}bvr_inventory(&lifecycle,active,pauses);}}
bool interaction() {return motionInputEnabled() && bvr_world_interaction_enabled(&lifecycle);}
// R88i P1 #9 (user decision 2026-11-28 "Freeze holds"; hold_freeze.h). The freeze: the headset input is
// unavailable (or waits for its neutral observation after the return) and the holds it kept still exist.
bool holdFreezeActiveImpl(uint64_t epoch){
    return allowed()&&epoch&&epoch==lifecycle.epoch&&holdFreeze.active(lifecycle.epoch,lifecycle.world);
}
// Native authority of a kept hold (stepGameplayHolds): every lifecycle term except input/presentation.
// R88u (user decision 2026-12-01, hold_freeze.h holdFreezeRetainsSuspended): also through a pause menu, the native
// inventory (item box/journal) and a cinematic of the same world; never through a death clip or hidden scene hands.
bool holdFreezeAuthorityImpl(uint64_t epoch){
    return holdFreezeActiveImpl(epoch)&&holdFreezeRetainsSuspended(true,motionInputEnabled(),lifecycle.phase==BVR_PLAYING,
        bvr_world_ready(&lifecycle)!=0,lifecycle.death_animation!=0,lifecycle.scene_hands!=0);
}
// R88u: the render that first leaves stereo during gameplay (runtime.cpp: save-lamp fade, pause menu, item box/journal,
// a flat cutscene frame) keeps the holds and mechanism grips that exist now, before the hands are retired. Same world
// only: a depart (map change, save load, death reload) changes the epoch and the freeze record is cleared with it.
bool beginSuspensionHoldFreezeImpl(){
    // R88v (holdfreezesuspend on 1916: the journal/item box retired the holds, no "Hold freeze: begin"): which gate
    // refused. Bounded (24), logged only when a refusal follows a frame that had a hold or the reason changes.
    static unsigned refusals=0;static int lastWhy=-1;
    auto refuse=[&](int why,uint64_t h0,uint64_t h1){
        if(refusals<24&&why!=lastWhy){++refusals;
            log("Hold freeze: not begun why=%d allowed=%d motion=%d world=%d phase=%d death=%d sceneHands=%d pause=%d inventory=%d cinematic=%d holds=(%llu,%llu) epoch=%llu",
                why,int(allowed()),int(motionInputEnabled()),int(bvr_world_ready(&lifecycle)!=0),int(lifecycle.phase),
                int(lifecycle.death_animation),int(lifecycle.scene_hands),int(lifecycle.pause),int(lifecycle.inventory),
                int(lifecycle.cinematic),static_cast<unsigned long long>(h0),static_cast<unsigned long long>(h1),
                static_cast<unsigned long long>(lifecycle.epoch));}
        lastWhy=why;
    };
    if(!allowed()||!motionInputEnabled()||!bvr_world_ready(&lifecycle)||lifecycle.phase!=BVR_PLAYING||
       lifecycle.death_animation||lifecycle.scene_hands){refuse(1,0,0);return false;}
    const uint64_t held[2]{nativeHeldGripTicket(lifecycle.epoch,0),nativeHeldGripTicket(lifecycle.epoch,1)};
    const auto stamp=GetTickCount64();
    const uint64_t mech[2]{mechanismFreezeKey(0,stamp),mechanismFreezeKey(1,stamp)};
    const bool begun=holdFreeze.beginSuspension(lifecycle.epoch,lifecycle.world,held,mech);
    if(!begun&&!holdFreeze.active(lifecycle.epoch,lifecycle.world))refuse(held[0]||held[1]||mech[0]||mech[1]?3:2,held[0],held[1]);
    else lastWhy=-1;
    if(begun){
        // As sampleHoldFreeze: the gun owner of each kept hand (the latest snapshot taken with interaction).
        frozenGunOwner={lifecycle.epoch,lifecycle.world,{2,2}};
        const auto& s=gunHandsSnapshot;
        if(s.epoch==lifecycle.epoch&&s.world==lifecycle.world)
            for(unsigned kind=0;kind<2;++kind)if(s.side[kind]<2&&holdFreeze.recorded(s.side[kind]))frozenGunOwner.kind[s.side[kind]]=kind;
        static unsigned reports=0;
        if(reports<48){++reports;
            log("Hold freeze: begin (gameplay suspended: pause=%d inventory=%d cinematic=%d stereo=%d; holds kept) holds=(%llu,%llu) mechanisms=(%llx,%llx) epoch=%llu",
                int(lifecycle.pause),int(lifecycle.inventory),int(lifecycle.cinematic),int(lifecycle.presentation==BVR_STEREO),
                static_cast<unsigned long long>(held[0]),static_cast<unsigned long long>(held[1]),
                static_cast<unsigned long long>(mech[0]),static_cast<unsigned long long>(mech[1]),static_cast<unsigned long long>(lifecycle.epoch));}
    }
    return holdFreeze.active(lifecycle.epoch,lifecycle.world);
}
// This hand still owns the hold the freeze kept (during the freeze or until its fresh close after it).
// R88j: or the mechanism grip the freeze kept (hold_freeze.h mechanism records).
static bool holdFreezeMechanismResuming(unsigned side){
    return holdFreeze.mechanismRecorded(side)&&
        holdFreeze.mechanismResuming(lifecycle.epoch,lifecycle.world,side,mechanismFreezeKey(side,GetTickCount64()));
}
static bool holdFreezeResuming(unsigned side){
    return (holdFreeze.recorded(side)&&holdFreeze.resuming(lifecycle.epoch,lifecycle.world,side,nativeHeldGripTicket(lifecycle.epoch,side)))||
        holdFreezeMechanismResuming(side);
}
// The grip that hand's hold reads after the freeze: closed until the fresh close (raw must be finite).
static float holdFreezeGrip(unsigned side,float raw){
    float value=holdFreeze.recorded(side)?holdFreeze.filter(lifecycle.epoch,lifecycle.world,side,nativeHeldGripTicket(lifecycle.epoch,side),raw):raw;
    if(value<1.f&&holdFreeze.mechanismRecorded(side))
        value=holdFreeze.mechanismFilter(lifecycle.epoch,lifecycle.world,side,mechanismFreezeKey(side,GetTickCount64()),value);
    return value;
}
// Script view (touch_selection.hps world carries): this hand's hold is kept by the freeze, so the
// disabled world interaction is not a native pause that ends it.
bool scriptHoldFrozen(uint64_t epoch,unsigned side){
    if(side>1||!holdFreezeAuthorityImpl(epoch))return false;
    const auto held=nativeHeldGripTicket(epoch,side);
    return held&&holdFreeze.resuming(lifecycle.epoch,lifecycle.world,side,held);
}
// Once per headset input sample, BEFORE its neutral observation (sampleScriptMenuInput).
static void sampleHoldFreeze(bool inputAvailable,bool interactionBefore){
    const uint64_t held[2]{nativeHeldGripTicket(lifecycle.epoch,0),nativeHeldGripTicket(lifecycle.epoch,1)};
    // R88j: the hand-owned mechanism grips beside the holds (door/lever/wheel/drawer/push/tear anchor, pump, plunger).
    const auto stamp0=GetTickCount64();
    const uint64_t mech[2]{mechanismFreezeKey(0,stamp0),mechanismFreezeKey(1,stamp0)};
    const bool was=holdFreeze.active(lifecycle.epoch,lifecycle.world);
    const bool now=holdFreeze.sample(lifecycle.epoch,lifecycle.world,inputAvailable,interactionBefore,held,mech);
    // R88i P1 #9 gap (b): the gun owner of each kept hand, from this sample's snapshot (taken with interaction).
    if(!was&&now){
        frozenGunOwner={lifecycle.epoch,lifecycle.world,{2,2}};
        const auto& s=gunHandsSnapshot;
        if(s.sample==inputSampleSerial&&s.epoch==lifecycle.epoch&&s.world==lifecycle.world)
            for(unsigned kind=0;kind<2;++kind)if(s.side[kind]<2&&holdFreeze.recorded(s.side[kind]))frozenGunOwner.kind[s.side[kind]]=kind;
    }
    // A gun the menu released during the freeze: its resume window opens once the input is back (hold_freeze.h).
    {const auto stamp=GetTickCount64();
     for(auto& r:pauseGunResume)if(r.epoch==lifecycle.epoch&&r.kind<2)r.resumed=frozenPauseResumeStamp(r.resumed,r.frozen,inputAvailable,stamp);}
    static unsigned reports=0;
    if(was!=now&&reports<48){++reports;
        log("Hold freeze: %s holds=(%llu,%llu) mechanisms=(%llx,%llx) input=%d interaction=%d epoch=%llu",now?"begin (headset input lost; holds kept)":"end (no kept hold left)",
            static_cast<unsigned long long>(held[0]),static_cast<unsigned long long>(held[1]),
            static_cast<unsigned long long>(now?mech[0]:0),static_cast<unsigned long long>(now?mech[1]:0),int(inputAvailable),int(interactionBefore),
            static_cast<unsigned long long>(lifecycle.epoch));}
}
// After the neutral observation: world interaction back ends the freeze (its holds then resume), and the
// first fresh close of each resumed hand ends its resume. raw: the hand's live grip (NaN = none).
static void observeHoldFreezeResume(const float (&raw)[2]){
    const bool was=holdFreeze.active(lifecycle.epoch,lifecycle.world);
    holdFreeze.observeInteraction(lifecycle.epoch,lifecycle.world,interaction());
    static unsigned reports=0;
    if(was&&!holdFreeze.active(lifecycle.epoch,lifecycle.world)){
        holdFreezeEndStamp=GetTickCount64();   // R88j: the mechanism settling window (hold_freeze.h mechanismFreezeSettling)
        if(reports<48){++reports;
            log("Hold freeze: end (input back, neutral observed) resuming=(%d,%d) mechanisms=(%d,%d)",int(holdFreezeResuming(0)),int(holdFreezeResuming(1)),
                int(holdFreezeMechanismResuming(0)),int(holdFreezeMechanismResuming(1)));}
    }
    for(unsigned side=0;side<2;++side){
        const bool before=holdFreezeResuming(side),mechBefore=holdFreezeMechanismResuming(side);
        holdFreeze.observeGrip(lifecycle.epoch,lifecycle.world,side,nativeHeldGripTicket(lifecycle.epoch,side),interaction()?raw[side]:NAN);
        if(holdFreeze.mechanismRecorded(side))
            holdFreeze.observeMechanismGrip(lifecycle.epoch,lifecycle.world,side,mechanismFreezeKey(side,GetTickCount64()),interaction()?raw[side]:NAN);
        if(mechBefore&&!holdFreezeMechanismResuming(side)&&reports<48){++reports;
            log("Hold freeze: side=%u mechanism resume ended (%s)",side,mechanismFreezeKey(side,GetTickCount64())?"fresh close; ordinary grip":"grip ended");}
        else if(before&&!holdFreezeResuming(side)&&reports<48){++reports;
            log("Hold freeze: side=%u resume ended (%s)",side,nativeHeldGripTicket(lifecycle.epoch,side)?"fresh close; ordinary hold":"hold ended");}
    }
}
bool rebaseAuthoredPlayerTeleport(uint64_t epoch,void* world,const Vec3* from,const Vec3* to,float yaw) {
    // R88i P1 #9: an authored teleport during a headset input loss carries the kept holds with the player.
    if(!allowed()||!(interaction()||holdFreezeAuthorityImpl(epoch))||epoch!=lifecycle.epoch||!from||!to||
       !finite(*from)||!finite(*to)||!std::isfinite(yaw))return false;
    const Vec3 distance{subtract(*to,*from)};
    if(dot(distance,distance)<.25f*.25f)return false;
    Matrix warp;
    if(!poseMatrix({0.f,std::sin(yaw*.5f),0.f,std::cos(yaw*.5f)},{},warp))return false;
    const auto rotated=transform(warp,*from);
    warp.m[3]=to->x-rotated.x;warp.m[7]=to->y-rotated.y;warp.m[11]=to->z-rotated.z;
    if(!relocateNativePlayerGrips(epoch,world,warp))return false;
    controllers.resetThrow(0);controllers.resetThrow(1);
    return true;
}
uint64_t stickyOwnerKey(unsigned side,uint64_t now,bool& kept){
    kept=false;
    if(side>1||!interaction())return 0;
    const auto& o=stickyOwners[side];
    if(o.epoch==lifecycle.epoch&&o.key&&now>=o.stamp&&now-o.stamp<=150){kept=o.kept;return o.key;}
    const auto held=nativeStickyHoldKey(lifecycle.epoch,side);
    auto& r=pauseGunResume[side];
    // R88g: the revolver and the shotgun are never released by a press, except to hand them over: while
    // the other hand also holds the same gun, this hand's release lets go (the gun stays in that hand).
    kept=true;
    // R88i (audit): or to hand the shotgun to the pump hand (transferShotgunForeEnd: the pump grip is not a
    // gameplay hold, so nativeStickyHandOverReady cannot see it).
    if(held){if(r.resumed)r={};kept=!(nativeStickyHandOverReady(lifecycle.epoch,side)||
        nativeShotgunForeEndTransferReady(lifecycle.epoch,side));return held;}
    // R37 U3 L8 found that a sticky owner from the menu's close on kept the filtered grip closed
    // while the controller frames waited for a neutral grip after the loss of authority. R37 debug
    // 2a item 3: the owner now exists only while this hand's restore is ARMED (interaction is back,
    // the neutral input was observed), and those frames are accepted as continuing (pending hand).
    if(r.sticky&&pauseGunResumePending(side,now)&&(r.drawing||gunRestore325.armedFor(lifecycle.epoch,lifecycle.world,side,now)))
        return 0x4256525245535545ull^(uint64_t(r.kind)+1);
    return 0;
}
unsigned pauseGunResumeSide(uint64_t epoch,unsigned kind){
    if(!allowed()||kind>1||epoch!=lifecycle.epoch)return 0;
    const auto now=GetTickCount64();
    for(unsigned side=0;side<2;++side){const auto& r=pauseGunResume[side];
        if(r.epoch==epoch&&r.kind==kind&&(!r.resumed||(now>=r.resumed&&now-r.resumed<=4000)))return side+1;}
    return 0;
}
// R88w (user decision 2026-12-02 "Return it to my hand"): native PlayerState_CheckHealth (the player journal, the
// health check) puts the held gun away on enter and re-equips it on leave (checkhealth_patches.py: the same gun).
// The put-away (gun_physical_drop.hps BunkerVRNativePutAwayGun) records the hand exactly as a menu pause does, so
// the re-equip's restore (gun_restoration325.hps) returns it into that hand, a sticky-held (grip open) gun too.
// resume=true (the re-equip, BunkerVRRedirectNativeGunTakeOut) opens the record's 4 s resume window.
bool checkHealthGunResume(uint64_t epoch,unsigned side,unsigned kind,bool resume){
    if(!allowed()||kind>1||epoch!=lifecycle.epoch)return false;
    if(resume){
        bool any=false;
        for(auto& r:pauseGunResume)if(r.epoch==epoch&&r.kind==kind&&!r.resumed){r.resumed=GetTickCount64();any=true;}
        return any;
    }
    if(side>1)return false;
    pauseGunResume[side]={epoch,0,kind,true};
    static unsigned reports=0;
    if(reports<24){++reports;log("CheckHealth put-away with a held gun: side=%u kind=%u (restored into this hand at the re-equip)",side,kind);}
    return true;
}
void finishPauseGunResume(uint64_t epoch,unsigned kind){
    if(!allowed()||kind>1)return;
    for(auto& r:pauseGunResume)if(r.epoch==epoch&&r.kind==kind){
        static unsigned reports=0;if(reports<24){++reports;log("Menu pause gun resume finished: kind=%u",kind);}
        r={};}
}
// R88l (audit: an XR session loss dropped a held gun out of the inventory). SteamVR quit/crash/restart,
// XR_ERROR_SESSION_LOST, EXITING/LOSS_PENDING or a launcher suspend shut the XR session down (runtime.cpp), and
// the next render retires every hand (suspendNativePhysicalHands). The gun's release receipt then reached
// gun_physical_drop.hps after interaction returned, the holster grant refused it (no readable open grip) and the
// gun was dropped into the world with RemoveFromInventory. Called by runtime.cpp just before that teardown: a hand
// that physically holds a gun gets the menu-pause record (same route as a pause: the release is stowed in the
// gun's holster, inventory entry unchanged, and the gun is restored into the same hand by gun_restoration325.hps).
// The record is "frozen" (hold_freeze.h frozenPauseResumeStamp): its 4 s resume window follows the clock while
// the headset input is unavailable and opens only once a new session's input is back, as a pause during a hold
// freeze. Sticky (true): the hold-freeze decision ("Freeze holds") keeps a held item in its hand across an input
// loss, so the gun comes back into the hand without a fresh grip, as a frozen gun after a menu does.
// The owning hand: the live display owner, else the gun the active freeze kept in that hand, else the last
// input sample's snapshot (an abrupt loss while focused), each only while that hand still has a native hold.
// An existing unresumed record of this epoch (menu open at the loss) is kept and only marked frozen.
// Other holds are unchanged: they are released by the teardown as before (a new session starts a new
// input generation, which ends kept holds; hold_freeze.h). Exported by recordScriptSessionLossGuns (below).
void recordSessionLossGunsImpl(){
    if(!allowed()||!lifecycle.epoch||!motionInputEnabled())return;
    const auto epoch=lifecycle.epoch;const auto now=GetTickCount64();
    const bool freeze=holdFreezeActiveImpl(epoch);
    const auto& s=gunHandsSnapshot;
    const bool snapshot=s.sample==inputSampleSerial&&s.epoch==epoch&&s.world==lifecycle.world;
    for(unsigned side=0;side<2;++side){
        if(!nativeHeldGripTicket(epoch,side))continue;
        unsigned kind=2;
        for(unsigned k=0;k<2&&kind>1;++k)if(scriptGunPhysicalHand(epoch,k)==side)kind=k;
        if(kind>1&&freeze&&holdFreezeResuming(side))kind=frozenGunKind(side);
        for(unsigned k=0;k<2&&kind>1&&snapshot;++k)if(s.side[k]==side)kind=k;
        if(kind>1)continue;
        auto& r=pauseGunResume[side];
        if(r.epoch==epoch&&r.kind==kind&&!r.resumed){r.frozen=true;continue;}
        r={epoch,now,kind,true,false,true};
        static unsigned reports=0;
        if(reports<24){++reports;log("XR session loss with a held gun: side=%u kind=%u (holstered at the release, restored at the return)",side,kind);}
    }
}
// R37 U3 row 20 (sticky_grip.h): per hand, whether a zone that would act on this hand's
// release (a gun holster with its deposit armed, a chest slot able to stow, the left shoulder
// or the open bag's mouth with the deposit ready) was ready at its LATEST sample, or the hand
// is inside a gun holster that waits only for the post-shot aim linger (pending). A source
// that stops sampling counts as not ready after 100 ms.
enum ZoneSource : unsigned {ZoneHolsterRevolver,ZoneHolsterShotgun,ZoneSlotLeftChest,ZoneSlotRightChest,ZoneReadiedShoulder,
    ZoneRoundShoulder,ZonePickupShoulder,ZoneSourceCount};
struct ZoneReadyState {uint64_t epoch=0,stamp=0;bool ready=false,pending=false;};
ZoneReadyState zoneReady[2][ZoneSourceCount];
void noteZoneReady(unsigned side,unsigned source,bool ready,bool pending=false){
    if(side>1||source>=ZoneSourceCount)return;
    zoneReady[side][source]={lifecycle.epoch,GetTickCount64(),ready,pending};
}
static bool zoneReadyNow(unsigned side,uint64_t now,bool& pending,unsigned& which){
    pending=false;which=ZoneSourceCount;bool ready=false;
    if(side>1)return false;
    for(unsigned s=0;s<ZoneSourceCount;++s){
        const auto& z=zoneReady[side][s];
        if(z.epoch!=lifecycle.epoch||now<z.stamp||now-z.stamp>100)continue;
        if(z.ready&&!ready){ready=true;which=s;}
        pending=pending||z.pending;
    }
    return ready;
}
// Once per input sample and hand (sampleScriptControllers).
float stickyFilter(unsigned side,float raw,uint64_t now){
    if(side>1)return raw;
    stickyRaw[side]=raw;
    bool pending=false;unsigned which=ZoneSourceCount;
    const bool ready=zoneReadyNow(side,now,pending,which);
    const auto before=stickyGrips[side].phase();
    const bool transfer=raw<GripDipFilter::release&&before==StickyGrip::Phase::Holding&&
        nativeShotgunForeEndTransferReady(lifecycle.epoch,side);
    bool kept=false;
    const uint64_t owner=stickyOwnerKey(side,now,kept);
    const float value=stickyGrips[side].update(owner,raw,ready,pending,now,transfer,kept);
    const auto after=stickyGrips[side].phase();
    if(const unsigned ignored=stickyGrips[side].takeKeptPresses()){static unsigned keptReports=0;if(keptReports<48){++keptReports;
        log("Sticky grip: side=%u kept item: release press ignored outside a deposit zone (%u) owner=%llx",side,ignored,
            static_cast<unsigned long long>(owner));}}
    static unsigned reports=0;
    if(before!=after&&reports<64){++reports;log("Sticky grip: side=%u phase %u->%u raw=%.2f owner=%llx zoneReady=%d zone=%u pending=%d",side,unsigned(before),unsigned(after),raw,
        static_cast<unsigned long long>(stickyGrips[side].owner()),int(ready),which,int(pending));}
    if(stickyGrips[side].takePassed()){static unsigned passed=0;if(passed<48){++passed;
        log("Sticky grip: side=%u release passed through deposit zone %u (one release stows)",side,which);}}
    if(transfer&&before==StickyGrip::Phase::Holding&&after==StickyGrip::Phase::Released){
        static unsigned transfers=0;
        if(transfers++<24)log("Sticky grip: firing hand %u released onto the held fore-end",side);
    }
    // R88i P1 #9 (hold_freeze.h): a hold kept through a headset input loss reads closed until its fresh close.
    if(value<1.f&&std::isfinite(raw))return holdFreezeGrip(side,raw);
    return value;
}
void clearStickyGrips(){for(auto& g:stickyGrips)g.clear();for(auto& o:stickyOwners)o={};stickyRaw[0]=stickyRaw[1]=0;
    for(auto& side:zoneReady)for(auto& z:side)z={};}
bool sourceStringView(const NativeString* value,size_t limit,const char*& text,size_t& length);
static bool publishStickyOwner(uint64_t token,unsigned side,const NativeString* owner,bool kept){
    const char* text=nullptr;size_t length=0;
    if(side>1||!allowed()||token!=lifecycle.epoch||!interaction()||!sourceStringView(owner,255,text,length)||!length)return false;
    uint64_t key=1469598103934665603ull;for(size_t i=0;i<length;++i){key^=static_cast<unsigned char>(text[i]);key*=1099511628211ull;}
    stickyOwners[side]={token,key?key:1,GetTickCount64(),kept};return true;
}
bool publishStickyHold(uint64_t token,unsigned side,const NativeString* owner){return publishStickyOwner(token,side,owner,false);}
// R88g: an owner a press never releases (pocket watch, lighter, temporary lighter).
bool publishStickyHoldKept(uint64_t token,unsigned side,const NativeString* owner){return publishStickyOwner(token,side,owner,true);}
bool stickyHolding(uint64_t token,unsigned side){
    return side<2&&allowed()&&token==lifecycle.epoch&&interaction()&&stickyGrips[side].holding();
}
// Batch G1: with the physical bag open the native inventory disables world
// interaction, but the tracked controllers must keep publishing for the bag
// hand and the off-hand (world grabs/touches stay gated by interaction()).
bool bagInputAllowed() {return motionInputEnabled()&&lifecycle.bag_open&&bvr_world_ready(&lifecycle)&&!lifecycle.pause&&!lifecycle.cinematic;}
// 1134 tripwires (tools/trap_patches.py): the live physical hand body for a
// native shape check. Null unless this epoch's warmed hand is in its world.
void* handPhysicsBody(uint64_t epoch,unsigned side) {
    return allowed()&&interaction()&&epoch==lifecycle.epoch?nativeHandPhysicsBody(epoch,side):nullptr;
}
void refreshGunRestore326(){
    const auto serial=nativeGunRestoreSerial326();
    if(serial!=gunRestoreNative326){gunRestore325.clear();gunRestoreNative326=serial;}
}
bool gunRestoreReady325(){return allowed()&&bvr_simulation_enabled(&lifecycle)&&!lifecycle.inventory;}
uint64_t armGunRestore325(uint64_t epoch,unsigned side,unsigned kind,const EntityIdentity* source){
    if(!source||!gunRestoreReady325()||epoch!=lifecycle.epoch)return 0;
    refreshGunRestore326();
    return gunRestore325.arm(epoch,lifecycle.world,side,kind,*source,GetTickCount64());
}
int gunRestoreStatus325(uint64_t token){if(!allowed())return -1;refreshGunRestore326();return gunRestore325.status(token,lifecycle.epoch,lifecycle.world,GetTickCount64());}
void finishGunRestore325(uint64_t token){if(allowed())gunRestore325.finish(token);}
uint64_t beginRestoredWeaponDraw325(uint64_t token,uint64_t epoch,unsigned side,unsigned kind,const EntityIdentity* source,Matrix* placement){
    ControllerFrame frame;const auto now=GetTickCount64();
    if(!allowed())return 0;refreshGunRestore326();
    if(!source||!placement||!interaction()||epoch!=lifecycle.epoch||
       !gunRestore325.matches(token,epoch,lifecycle.world,side,kind,*source,now)||
       !controllers.read(epoch,lifecycle.world,controllerGeneration,side,now,frame))return 0;
    const auto draw=beginNativeRestoredWeaponDraw325(epoch,side,kind,*source,controllerGeneration,frame.prediction,frame.squeeze,placement);
    if(draw)gunRestore325.finish(token);
    // R37 debug 2a item 3 (r37d2c: the sticky owner ended with the grant, the draw's hold then read an
    // open grip, 'Gun resume274: reject line=8471'): the owner stays until the draw's hold exists.
    if(draw&&side<2&&pauseGunResumePending(side,now))pauseGunResume[side].drawing=true;
    return draw;
}
bool nativeGamePaused116() {
    // Registered native GetGamePaused(), verified independently in evidence116.
    // Called only on the allowed owner during a live-world frame/script; no
    // callback, allocation, stored engine pointer or guessed field read.
    if(!allowed()||!bvr_world_ready(&lifecycle))return true;
    return reinterpret_cast<uint8_t (*)()>(base+bvr::retail::get_game_paused)()!=0;
}
struct DoorHandAnchor983 {
    uint64_t epoch=0,world=0,generation=0,stamp=0;
    EntityIdentity body{};
    Matrix local=identity(),target=identity();
    uint64_t serial=0;   // R88j: this grip's identity for the hold freeze (a new begin is a new grip)
};
DoorHandAnchor983 doorHandAnchors983[2];
uint64_t doorHandAnchorSerial=0;
// Anchored mechanism body wrapper for the per-pair hand collision exclusion.
// Compared as an address only (never dereferenced) by the Newton overlap
// callback; it expires 100 ms after the owning script stops refreshing it.
std::atomic<uintptr_t> doorHandWrapper991[2]{};
std::atomic<uint64_t> doorHandWrapperStamp991[2]{};
// H1 (user decision 2026-11-09): a latch tab that overhangs its own frame
// (locker_metal_half) may close Henri's fist into that one frame body. The
// script publishes it only for a tab grip, alongside the live anchor body.
std::atomic<uintptr_t> doorHandFrame1050[2]{};
std::atomic<uint64_t> doorHandFrameStamp1050[2]{};
// R28 (user's 1322 session: "my hands keep getting stuck inside drawers,
// doors, switches, levers, wheels ... when ... releasing grip"; log: `Hand
// pose change deferred ... clear=0 contact=1`, `Free hand recovery831 ...
// clear=0 accepted=0`). While a hand holds a mechanism it does not collide
// with it, and its closed fist may overlap the handle. At release that
// exclusion ended at once (or after 100 ms) with the fist still inside the
// part, leaving a free hand wedged in a solid body. The released body (and
// latch frame) stays excluded for THAT hand until the hand's shape has left it
// (native_physics maintainReleasedHandExclusion); addresses are compared only.
std::atomic<uintptr_t> doorHandReleased[2]{},doorHandReleasedFrame[2]{};
void clearDoorHandWrapper991(unsigned side,bool linger=true){
    const uintptr_t body=doorHandWrapper991[side].load(),frame=doorHandFrame1050[side].load();
    if(linger&&body){doorHandReleased[side]=body;doorHandReleasedFrame[side]=frame;}
    else if(!linger){doorHandReleased[side]=0;doorHandReleasedFrame[side]=0;}
    doorHandWrapper991[side]=0;doorHandWrapperStamp991[side]=0;
    doorHandFrame1050[side]=0;doorHandFrameStamp1050[side]=0;}
// R88j (clearControllerSnapshots, mechanismClearKeep): clears every door hand anchor (was clearDoorHandAnchors983, its
// only caller), except the hands in keep (bits 0/1).
void clearDoorHandAnchorsKeeping983(unsigned keep){
    for(unsigned s=0;s<2;++s)if(!(keep&(1u<<s))){doorHandAnchors983[s]={};clearDoorHandWrapper991(s,false);}
}
void clearDoorHand983(uint64_t epoch,unsigned side) {
    if(allowed()&&side<2&&doorHandAnchors983[side].epoch==epoch){doorHandAnchors983[side]={};clearDoorHandWrapper991(side);}
}
// R12 #1: refresh a hand-only door handle proxy (door==null clears the slot).
bool handleProxy(uint64_t epoch,unsigned slot,void* door,const Matrix* pose,const Vec3* size){
    if(!allowed()||slot>=handleProxySlotCount||epoch!=lifecycle.epoch||!pose||!size)return false;
    if(!interaction())door=nullptr;
    return updateNativeHandleProxy(epoch,slot,door,*pose,*size);
}
// R87e (C1): per-hand capsule verdict for the anchored body (see script_bridge.h).
std::atomic<unsigned> doorHandCapsule[2]{};std::atomic<uint64_t> doorHandCapsuleStamp[2]{};
bool publishDoorHandCapsule(uint64_t epoch,unsigned side,unsigned verdict){
    if(!allowed()||side>1||verdict>3||epoch!=lifecycle.epoch){if(side<2)doorHandCapsule[side]=0;return false;}
    doorHandCapsule[side]=verdict;doorHandCapsuleStamp[side]=GetTickCount64();return true;
}
bool publishDoorHandBody991(uint64_t epoch,unsigned side,void* body){
    if(!allowed()||side>1)return false;
    const auto& anchor=doorHandAnchors983[side];
    // Only the live anchor refreshed in this same script step may claim a body.
    if(!body||epoch!=lifecycle.epoch||anchor.epoch!=epoch||anchor.world!=lifecycle.world||
       !anchor.stamp||GetTickCount64()-anchor.stamp>100){clearDoorHandWrapper991(side);return false;}
    doorHandWrapper991[side]=reinterpret_cast<uintptr_t>(body);doorHandWrapperStamp991[side]=GetTickCount64();
    return true;
}
bool refreshHingeBrace(uint64_t epoch,void* joint,void* body,void* parent){
    return allowed()&&currentExecution&&interaction()&&lifecycle.epoch==epoch&&
        refreshNativeHingeBrace(epoch,joint,body,parent);
}
void clearHingeBrace(uint64_t epoch,const EntityIdentity* joint){
    if(joint&&allowed()&&currentExecution&&epoch==lifecycle.epoch)clearNativeHingeBrace(epoch,*joint);
}
bool publishDoorHandFrame1050(uint64_t epoch,unsigned side,void* frame){
    if(!allowed()||side>1)return false;
    const uint64_t stamp=doorHandWrapperStamp991[side].load(),now=GetTickCount64();
    // Only beside a live anchor body published this step, and never that body.
    if(!frame||epoch!=lifecycle.epoch||doorHandAnchors983[side].epoch!=epoch||!stamp||now<stamp||now-stamp>100||
       doorHandWrapper991[side].load()==reinterpret_cast<uintptr_t>(frame)){
        doorHandFrame1050[side]=0;doorHandFrameStamp1050[side]=0;return false;}
    doorHandFrame1050[side]=reinterpret_cast<uintptr_t>(frame);doorHandFrameStamp1050[side]=now;
    return true;
}
// A held mechanism (door, lever, wheel, drawer, tear, push) continues across a
// short host stall, like an uninterrupted gun grip (gunGripContinuesAfterGap):
// its own reads accept the last accepted sample up to this age, and the first
// sample after the stall needs no neutral release while the grip stays closed.
// A longer stall, or an opened grip, still ends the hold (hinge1051f: a
// 110-156 ms host hitch dropped a held lever). New grips are unaffected.
constexpr uint64_t mechanismHoldGrace=500;
bool mechanismHoldLive(uint64_t epoch,unsigned side,uint64_t now){
    if(side>1)return false;const auto& anchor=doorHandAnchors983[side];
    return anchor.epoch==epoch&&anchor.world==lifecycle.world&&anchor.generation==controllerGeneration&&
        anchor.stamp&&now>=anchor.stamp&&now-anchor.stamp<=mechanismHoldGrace;
}
// R88j (user decision 2026-11-28 "Freeze holds" extended to mechanism grips; hold_freeze.h mechanism records).
// A hand-owned mechanism grip is recorded by a key whose top two bits name its family:
//  1 the door hand anchor (door_motion SwingDoor/Lever/Wheel, slide_motion, push_motion, tear_motion: one
//    anchor per grip, refreshed by each update's VR_DoorHand, serial per begin);
//  2 the shotgun pump slide (native pump binding, pump_grip_native_136.inc nativePumpFreezeKey: Active only);
//  3 a script-published owner (detonator plunger, VR_PublishMechanismHold).
// During a headset input loss the owning script calls VR_MechanismFrozen each update instead of releasing:
// true = hold the mechanism still (no drive, no native release or callback); the call refreshes the anchor /
// owner so the record stays live. After the return the grip reads closed until the first fresh close (as a
// hold), so the ordinary release rule applies afterwards. Nothing changes without a loss.
struct MechanismOwner {uint64_t epoch=0,world=0,key=0,stamp=0;} mechanismOwners[2];
constexpr uint64_t mechanismKeyMask=(1ull<<62)-1;
static uint64_t mechanismFreezeKey(unsigned side,uint64_t now){
    if(side>1||!allowed())return 0;
    const auto& a=doorHandAnchors983[side];
    if(a.serial&&mechanismHoldLive(lifecycle.epoch,side,now))return (1ull<<62)|(a.serial&mechanismKeyMask);
    const auto& o=mechanismOwners[side];
    if(o.key&&o.epoch==lifecycle.epoch&&o.world==lifecycle.world&&now>=o.stamp&&now-o.stamp<=mechanismHoldGrace)
        return (3ull<<62)|(o.key&mechanismKeyMask);
    if(const uint64_t pump=nativePumpFreezeKey(lifecycle.epoch,side))return (2ull<<62)|(pump&mechanismKeyMask);
    return 0;
}
// Native view (native_hands input-gap retention): the freeze is active and keeps this hand's mechanism grip.
bool holdFreezeMechanismFrozenImpl(uint64_t epoch,unsigned side){
    if(!holdFreezeActiveImpl(epoch)||!holdFreeze.mechanismRecorded(side))return false;
    return holdFreeze.mechanismFrozen(lifecycle.epoch,lifecycle.world,side,mechanismFreezeKey(side,GetTickCount64()));
}
// Native view (pump binding/proxy): frozen, or the bounded settling window after the return while the grip
// is still the kept one (the display owner and proxy stamps are republished by the scripts then).
bool holdFreezeMechanismSettlingImpl(uint64_t epoch,unsigned side){
    if(!allowed()||side>1||epoch!=lifecycle.epoch||!holdFreeze.mechanismRecorded(side))return false;
    const auto now=GetTickCount64();const uint64_t key=mechanismFreezeKey(side,now);
    return mechanismFreezeSettling(holdFreezeAuthorityImpl(epoch),holdFreeze.mechanismResuming(lifecycle.epoch,lifecycle.world,side,key),
        interaction(),false,holdFreezeEndStamp,now,mechanismHoldGrace);
}
// Script: VR_MechanismFrozen (see above). Also true after the return until this hand's first controller
// frame is published (bounded by the grace): the script has nothing to drive with yet, and must not release.
bool scriptMechanismFrozen(uint64_t epoch,unsigned side){
    if(!allowed()||side>1||epoch!=lifecycle.epoch||!holdFreeze.mechanismRecorded(side))return false;
    const auto now=GetTickCount64();const uint64_t key=mechanismFreezeKey(side,now);
    ControllerFrame frame;
    const bool frameNow=interaction()&&controllers.read(epoch,lifecycle.world,controllerGeneration,side,now,frame);
    if(!mechanismFreezeSettling(holdFreezeAuthorityImpl(epoch),holdFreeze.mechanismResuming(lifecycle.epoch,lifecycle.world,side,key),
        interaction(),frameNow,holdFreezeEndStamp,now,mechanismHoldGrace))return false;
    if((key>>62)==1)doorHandAnchors983[side].stamp=now;   // keeps mechanismHoldLive / the anchor for the return
    else if((key>>62)==3)mechanismOwners[side].stamp=now;
    static unsigned reports=0;static uint64_t last[2]{};
    if(reports<24&&now-last[side]>=1000){++reports;last[side]=now;
        log("Mechanism grip frozen: side=%u key=%llx (headset input lost; grip kept, held still)",side,static_cast<unsigned long long>(key));}
    return true;
}
// Read-only probe (fixtures): 0 none, 1 frozen (the freeze keeps it), 2 resuming (after the freeze, until the fresh close).
unsigned scriptMechanismFreezeState(uint64_t epoch,unsigned side){
    if(!allowed()||side>1||epoch!=lifecycle.epoch||!holdFreeze.mechanismRecorded(side))return 0;
    const uint64_t key=mechanismFreezeKey(side,GetTickCount64());
    if(holdFreeze.mechanismFrozen(lifecycle.epoch,lifecycle.world,side,key))return 1;
    return holdFreeze.mechanismResuming(lifecycle.epoch,lifecycle.world,side,key)?2:0;
}
// R88j (dev 1854): what clearControllerSnapshots keeps. A hand's mechanism grip survives the clear on the loss sample
// itself (lossSample: the headset presentation was lost while world interaction is still on, before the freeze
// begins) and while the freeze keeps it with native authority. Every other clear (menu, inventory, cinematic,
// death, world change, stop) is unchanged: interaction is off there and the freeze has no authority.
static unsigned mechanismClearKeep(bool lossSample){
    if(!allowed())return 0;
    unsigned keep=0;const auto now=GetTickCount64();
    const bool authority=holdFreezeAuthorityImpl(lifecycle.epoch),beginning=lossSample&&interaction();
    for(unsigned s=0;s<2;++s){
        const uint64_t key=mechanismFreezeKey(s,now);
        if(!key||!(beginning||(authority&&holdFreeze.mechanismFrozen(lifecycle.epoch,lifecycle.world,s,key))))continue;
        if((key>>62)==1)keep|=1u<<s;
        else if((key>>62)==2)keep|=4u;
    }
    return keep;
}
// A script-owned mechanism grip without a door anchor (the detonator plunger) publishes its owner each update
// while it grips with world interaction; an empty owner clears it (release). Identity only: grants nothing.
bool publishMechanismHold(uint64_t token,unsigned side,const NativeString* owner){
    const char* text=nullptr;size_t length=0;
    if(side>1||!allowed()||token!=lifecycle.epoch)return false;
    if(!sourceStringView(owner,255,text,length)||!length){mechanismOwners[side]={};return true;}
    if(!interaction())return false;
    uint64_t key=1469598103934665603ull;for(size_t i=0;i<length;++i){key^=static_cast<unsigned char>(text[i]);key*=1099511628211ull;}
    key&=mechanismKeyMask;
    mechanismOwners[side]={token,lifecycle.world,key?key:1,GetTickCount64()};return true;
}
// The hand currently holds a health item in Henri's hold (native hand tool;
// value-only observation, grants nothing). Used only to let an already
// accepted, still-squeezed grip continue across an input gap (no new edge).
bool healthHoldContinues(uint64_t epoch,unsigned side){
    unsigned tool=0;bool warming=false;
    if(side>1||!nativeHandToolObservation130(epoch,side,tool,warming)||tool>handToolLast)return false;
    switch(static_cast<HandTool>(tool)){
    case HandTool::Bandage:case HandTool::Medkit:case HandTool::BandageLid:case HandTool::BandageRoll:
    case HandTool::BandageEnd:case HandTool::MedkitBottle:case HandTool::MedkitCork:case HandTool::GasMask:
    case HandTool::ClothPinch:return true;
    default:return false;
    }
}
bool readMechanismInput(uint64_t epoch,unsigned side,uint64_t now,bool holding,ControllerFrame& out){
    if(controllers.read(epoch,lifecycle.world,controllerGeneration,side,now,out))return true;
    return holding&&mechanismHoldLive(epoch,side,now)&&
        controllers.readWithin(epoch,lifecycle.world,controllerGeneration,side,now,mechanismHoldGrace,out);
}
bool updateDoorHand983(uint64_t epoch,unsigned side,const EntityIdentity* body,const Matrix* pose,bool begin) {
    if(!allowed()||!currentExecution||side>1||!body||!pose||!rigidMatrix(*pose)||
       !interaction()||epoch!=lifecycle.epoch||nativeHeldGripTicket(epoch,side)||
       nativePhysicalMechanismBusy139(epoch,side))return false;
    ControllerFrame input;
    const auto now=GetTickCount64();
    if(!readMechanismInput(epoch,side,now,!begin,input)||input.squeeze<.28f)return false;
    auto& anchor=doorHandAnchors983[side];
    if(begin){
        // R29 (1327: the light-switch lever "sometimes wouldn't play its authored
        // pose": 2 of 9 lookups had no anchor): the grab edge that entered the
        // native state already proved the grip; a second, higher squeeze bar
        // (.72) at begin dropped grips made with a partly closed hand.
        Matrix hand;if(!readNativeHandRoot(epoch,side,hand)||!rigidMatrix(hand))return false;
        anchor={};anchor.epoch=epoch;anchor.world=lifecycle.world;anchor.generation=controllerGeneration;
        anchor.body=*body;anchor.local=multiply(inverseRigid(*pose),hand);anchor.serial=++doorHandAnchorSerial;
    }
    if(anchor.epoch!=epoch||anchor.world!=lifecycle.world||anchor.generation!=controllerGeneration||anchor.body!=*body)return false;
    anchor.target=multiply(*pose,anchor.local);anchor.stamp=now;
    return rigidMatrix(anchor.target);
}
// Decision A-4 (SOMA s26n.c:20259 "snapped virtual hand onto contacted surface |
// JOINTED"): once, right after the anchor is captured, the pinned hand moves
// from its palm toward the contacted handle point by at most 3.5 cm. Only the
// hand anchor moves; the mechanism, its drive point and its limits do not.
bool snapDoorHand(uint64_t epoch,unsigned side,const Vec3* contact) {
    if(!allowed()||side>1||!contact||!finite(*contact)||epoch!=lifecycle.epoch)return false;
    auto& anchor=doorHandAnchors983[side];
    if(anchor.epoch!=epoch||anchor.world!=lifecycle.world||!anchor.stamp||!rigidMatrix(anchor.target))return false;
    Vec3 palm;if(!readNativeHandPoint(epoch,side,-1,palm))return false;
    Vec3 d=subtract(*contact,palm);const float length=std::sqrt(dot(d,d));
    if(!std::isfinite(length))return false;
    // Bunker contacts are real physical touches, so the palm centre is already
    // about one palm radius from the touched surface. Bring the palm SKIN, not
    // its centre, to the surface: keep 2.5 cm clearance (a centre snap embedded
    // the hand: the lever was shoved at release and a latch pose could not fit,
    // hinge/stall/gripm 1101). Then cap at SOMA's 3.5 cm.
    const float move=std::clamp(length-.025f,0.f,.035f);
    if(move<=.0005f||length<=.000001f)return true;
    {const float q=move/length;d={d.x*q,d.y*q,d.z*q};}
    // The touch may be a fingertip several cm from the palm, so the straight
    // shift can carry the hand into neighbouring geometry, where it stays in
    // contact and Henri's grip pose can never be applied (gripm 1103/1104).
    // Shorten the shift until the hand shape is clear; the anchored body and
    // an authorised latch frame are already excluded from that query.
    // A zero-margin pass still left the hand resting in contact (1105: 8.8 mm),
    // and the grip pose only changes after eight contact-free steps, so each
    // shift must also be clear 1 cm further along the same direction.
    float scale=0;
    for(const float f:{1.f,.5f,.25f}) {
        const float reach=(move*f+.01f)/move;
        if(nativeHandClearAfterShift(epoch,side,{d.x*reach,d.y*reach,d.z*reach})){scale=f;break;}
    }
    if(scale<=0) {
        static unsigned blocked=0;
        if(blocked++<24)log("Mechanism grip snap: side=%u skipped (every shift of %.4f m collides)",side,move);
        return true;
    }
    d={d.x*scale,d.y*scale,d.z*scale};
    const Matrix pose=multiply(anchor.target,inverseRigid(anchor.local));
    Matrix moved=anchor.target;moved.m[3]+=d.x;moved.m[7]+=d.y;moved.m[11]+=d.z;
    if(!rigidMatrix(pose)||!rigidMatrix(moved))return false;
    anchor.local=multiply(inverseRigid(pose),moved);anchor.target=moved;
    static unsigned reports=0;
    if(reports++<24)log("Mechanism grip snap: side=%u moved=%.4f m (of %.4f to the contact) scale=%.2f",side,std::sqrt(dot(d,d)),length,scale);
    return true;
}
uint64_t controllerFrame(uint64_t token,unsigned side,Matrix* grip,float* trigger,float* squeeze) {
    if(!grip||!trigger||!squeeze)return 0;
    *grip=identity();*trigger=*squeeze=0;
    ControllerFrame frame;
    // The hold grace applies only while this side is pinned to a mechanism.
    if(!interaction()||token!=lifecycle.epoch||!readMechanismInput(token,side,GetTickCount64(),true,frame))return 0;
    *grip=frame.grip;*trigger=frame.trigger;*squeeze=frame.squeeze;return frame.ticket;
}
bool controllerMotion(uint64_t token,unsigned side,uint64_t ticket,Vec3* velocity,Vec3* angular) {
    if(!velocity||!angular)return false;
    *velocity={};*angular={};ControllerFrame frame;
    if(!interaction()||token!=lifecycle.epoch||!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       ticket!=frame.ticket||!frame.motionValid)return false;
    *velocity=frame.velocity;*angular=frame.angularVelocity;return true;
}
bool weaponFireSessionProbe(){
    static const bool requested=[]{
        wchar_t flag[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_WEAPON_FIRE_PROBE",flag,4)==1&&flag[0]==L'1';
    }();
    return allowed()&&requested;
}
struct WeaponTriggerProbeInput {
    Matrix grip=identity();float trigger=0;bool active=false,valid=false;
    uint64_t epoch=0,stamp=0;int64_t prediction=1000000000;
} weaponTriggerProbeInput;
bool weaponTriggerProbeEnabled(){
    wchar_t flag[4]{};
    return weaponFireSessionProbe()&&
        GetEnvironmentVariableW(L"BUNKER_VR_WEAPON_TRIGGER_PROBE",flag,4)==1&&flag[0]==L'1';
}
bool publishWeaponTriggerProbe(bool active,bool valid,float trigger,const Matrix* grip){
    if(!weaponTriggerProbeEnabled()||!grip||!rigidMatrix(*grip)||
       !std::isfinite(trigger)||trigger<0||trigger>1)return false;
    weaponTriggerProbeInput.active=active;weaponTriggerProbeInput.valid=valid;
    weaponTriggerProbeInput.trigger=trigger;weaponTriggerProbeInput.grip=*grip;
    weaponTriggerProbeInput.epoch=lifecycle.epoch;weaponTriggerProbeInput.stamp=GetTickCount64();return true;
}
bool sampleWeaponTriggerProbe(){
    if(!weaponTriggerProbeEnabled()||!weaponTriggerProbeInput.active||
       weaponTriggerProbeInput.epoch!=lifecycle.epoch)return false;
    const auto now=GetTickCount64();
    const bool valid=weaponTriggerProbeInput.valid&&now>=weaponTriggerProbeInput.stamp&&now-weaponTriggerProbeInput.stamp<=100;
    // Explicit synthetic lifecycle/tracking fixture. This is never an XR or
    // graphics-success report; the runner labels its evidence accordingly.
    bvr_after_end_frame(&lifecycle,true);
    bvr_observe_neutral(&lifecycle,valid,weaponTriggerProbeInput.trigger<.28f);
    if(!valid||!interaction()){clearControllerSnapshots();return true;}
    controllerGeneration=UINT64_MAX;
    controllers.context(lifecycle.epoch,lifecycle.world,controllerGeneration);
    const Vec3 zero{};
    controllers.publish(1,now,++weaponTriggerProbeInput.prediction,identity(),weaponTriggerProbeInput.grip,
        weaponTriggerProbeInput.trigger,0,&zero,&zero);
    return true;
}
// Separate never-initialized input value; no live OpenXR runtime/handles or
// renderer-owned body is borrowed. Only the explicit isolated source fixture
// may publish this. Production permissions and acquisition remain unchanged.
struct PhysicalRoundSourceInput {
    Vec3 head{},left{},right{};float squeeze[2]{},trigger[2]{};
    Vec3 stereoStageOffset{};
    uint64_t stereoStageEpoch=0;
    Quat rotation[2]{};bool rotationSet[2]{},rotationReported=false;
    float curls[2][5]{};bool curlsSet[2]{};   // R30: synthetic per-finger curls (VR_SetPhysicalSourceFingerCurls)
    PrivateSourceAngular200 angularInput200[2];
    uint64_t epoch=0,stamp=0;int64_t prediction=2000000000;
    bool active=false,secondary=false,resetHands=false,tracked[2]{true,true};
    bool skeleton[2]{};   // R87 S2: synthetic palm joints (VR_SetPhysicalSourceSkeleton)
    bool locomotionSet=false,crouch=false;
    float forward=0.f;
} physicalSourceInput;
// R24: private synthetic head orientation (VR_SetPhysicalSourceHeadLook).
Quat syntheticHeadRotation{0,0,0,1};bool syntheticHeadSet=false;uint64_t syntheticHeadEpoch=0;
// R37 U0 (TEST HARNESS ONLY, private_render_cadence.h): the cadence mode's
// continuous synthetic controller. The history still publishes one target per
// update; each paced render evaluates the trajectory at its own predicted display
// time, and gets its own prediction identity, as a headset frame does.
struct CadenceSource {
    SyntheticPoseTrack track;uint64_t epoch=0,publications=0,completed=0;double published=0,displayTime=0,origin=-1;
    bool rendering=false,renderSampled=false;int64_t lastPrediction=0;
    uint64_t renders=0,updates=0,multiStepRenders=0,lastStep=0,reportTick=0;double maxLead=0;bool announced=false;
} cadenceSource;
unsigned cadenceReports=0;
bool physicalSourceSessionActive() {
    return physicalSourceInput.active&&lifecycle.entered&&lifecycle.world&&
        physicalSourceInput.epoch==lifecycle.epoch&&physicalRoundSourceProbe();
}
bool injectPhysicalSourceGap140(uint64_t epoch,unsigned milliseconds){
    // Private probe only: a real game-thread stall. 112 ms just exceeds the
    // 100 ms input-gap rule; 546 ms is the stall observed on 1120 (health).
    // At most three per epoch (one per health history in a set).
    wchar_t flag[4]{};static uint64_t injectedEpoch=0;static unsigned injected=0;
    if(epoch!=injectedEpoch)injected=0;
    if(!physicalRoundSourceProbe()||!physicalSourceSessionActive()||epoch!=lifecycle.epoch||injected>=3||
       GetEnvironmentVariableW(L"BUNKER_VR_INPUT_GAP_PROBE140",flag,4)!=1||flag[0]!=L'1'||(milliseconds!=112&&milliseconds!=546))return false;
    injectedEpoch=epoch;++injected;const auto before=GetTickCount64();Sleep(milliseconds);
    log("Private source input gap140: requested=%u elapsed=%llu epoch=%llu",milliseconds,
        static_cast<unsigned long long>(GetTickCount64()-before),static_cast<unsigned long long>(epoch));return true;
}
// R20 private probe: a slow game frame (game-thread sleep) in private test
// sessions only, to reproduce low-framerate play on demand (the shotgunshell
// failures were all at 18-36 fps). Unlimited per epoch; 5-60 ms per call.
bool injectPrivateSlowFrame(uint64_t epoch,unsigned milliseconds){
    if(!physicalRoundSourceProbe()||!physicalSourceSessionActive()||epoch!=lifecycle.epoch||
       milliseconds<5||milliseconds>60)return false;
    Sleep(milliseconds);return true;
}
// R37 debug pass 1 (test harness): see privateSyntheticHeadPose.
bool syntheticHeadPoseImpl(Vec3* position,Quat* rotation){
    if(!position||!rotation)return false;
    const auto now=GetTickCount64();const auto& source=physicalSourceInput;
    // A stationary physical headset keeps its tracking-space position while
    // the native camera travels. Synthetic controller input uses world metres.
    static const bool stationary=[]{
        wchar_t flag[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_PRIVATE_STATIONARY_HEAD",flag,4)==1 && flag[0]==L'1';
    }();
    if(stationary){
        if(!physicalRoundSourceProbe())return false;
    }else if(!physicalSourceSessionActive()||now<source.stamp||now-source.stamp>100||!finite(source.head))return false;
    *position=stationary?Vec3{}:source.head;
    if(!stationary && source.stereoStageEpoch==lifecycle.epoch){
        position->x+=source.stereoStageOffset.x;
        position->y+=source.stereoStageOffset.y;
        position->z+=source.stereoStageOffset.z;
    }
    *rotation=syntheticHeadSet&&syntheticHeadEpoch==lifecycle.epoch?syntheticHeadRotation:Quat{0,0,0,1};
    return true;
}
bool readPrivateSourceHandPoint(uint64_t epoch,unsigned side,int finger,Vec3* point) {
    if(!point)return false;
    *point={};
    const auto now=GetTickCount64();
    return physicalSourceSessionActive()&&epoch==lifecycle.epoch&&side<2&&finger>=-1&&finger<5&&
        now>=physicalSourceInput.stamp&&now-physicalSourceInput.stamp<=100&&
        readNativeHandPoint(epoch,side,finger,*point);
}
bool readPrivateSourceFreeHandPoint(uint64_t epoch,unsigned side,int finger,Vec3* point) {
    if(!point)return false;
    *point={};
    const auto now=GetTickCount64();
    return physicalSourceSessionActive()&&epoch==lifecycle.epoch&&side<2&&finger>=-1&&finger<5&&
        now>=physicalSourceInput.stamp&&now-physicalSourceInput.stamp<=100&&
        readNativeFreeHandPoint(epoch,side,finger,*point);
}
// R30: synthetic per-finger curls for one hand (all negative = clear: squeeze only again).
bool setPrivateSourceFingerCurls(uint64_t epoch,unsigned side,float thumb,float index,float middle,float ring,float little){
    if(side>=2||epoch!=lifecycle.epoch||!physicalSourceSessionActive())return false;
    const float c[5]{thumb,index,middle,ring,little};
    if(c[0]<0&&c[1]<0&&c[2]<0&&c[3]<0&&c[4]<0){physicalSourceInput.curlsSet[side]=false;return true;}
    for(unsigned i=0;i<5;++i){if(!std::isfinite(c[i]))return false;physicalSourceInput.curls[side][i]=std::clamp(c[i],0.f,1.f);}
    physicalSourceInput.curlsSet[side]=true;return true;
}
bool setPrivateSourceRotation(uint64_t epoch,unsigned side,const Vec3* axis,float angle) {
    const auto now=GetTickCount64();Quat rotation;
    if(!axis||side>=2||epoch!=lifecycle.epoch||!physicalSourceSessionActive()||
       now<physicalSourceInput.stamp||now-physicalSourceInput.stamp>100||
       !sourceAxisRotation(*axis,angle,rotation))return false;
    physicalSourceInput.rotation[side]=rotation;physicalSourceInput.rotationSet[side]=true;
    if(angle!=0&&!physicalSourceInput.rotationReported) {
        log("Native private source rotation: side=%u axisAngleRadians=1 quaternionXYZW=1 synthetic=1 noXRSession=1",side);
        physicalSourceInput.rotationReported=true;
    }
    return true;
}
bool setPrivateSourceSecondary116(uint64_t epoch,bool down) {
    const auto now=GetTickCount64();
    if(epoch!=lifecycle.epoch||!physicalSourceSessionActive()||
       now<physicalSourceInput.stamp||now-physicalSourceInput.stamp>100)return false;
    physicalSourceInput.secondary=down;return true; // Raw test input, no action grant.
}
bool setPrivateSourceTracking116(uint64_t epoch,unsigned side,bool tracked) {
    const auto now=GetTickCount64();
    if(side>=2||epoch!=lifecycle.epoch||!physicalSourceSessionActive()||
       now<physicalSourceInput.stamp||now-physicalSourceInput.stamp>100)return false;
    physicalSourceInput.tracked[side]=tracked;return true;
}
// R87 S2 private fixture (stallskeleton): synthetic palm joints on this hand's source grip, so the
// presenter's root source switches skeletal (1) <-> controller grip (4). Private source sessions only.
bool setPrivateSourceSkeleton(uint64_t epoch,unsigned side,bool skeleton) {
    const auto now=GetTickCount64();
    if(side>=2||epoch!=lifecycle.epoch||!physicalSourceSessionActive()||
       now<physicalSourceInput.stamp||now-physicalSourceInput.stamp>100)return false;
    physicalSourceInput.skeleton[side]=skeleton;return true;
}
// R88i P1 #9 private fixture (TEST HARNESS ONLY; holdfreeze set): a synthetic headset input loss of the private
// physical-source session. While set, samplePhysicalSourceInput takes the headset sample's input-loss path
// (sampleScriptMenuInput) instead of its ordinary sample: lost = session focus lost (SteamVR dashboard, headset
// off: no world input, no controller frame); inactiveLeft/Right = that controller's actions inactive. Gated as
// every VR_SetPhysicalSource* setter (isolated background test with the physical-source probe and a live
// private session); epoch-scoped, so a map change, reload or death clears it. Nothing outside that session
// reads it. Cleared, the next fresh publication is the return and runs the resume path with the source squeeze.
struct PrivateSourceFocus {uint64_t epoch=0;bool lost=false,inactive[2]{};
    bool active(uint64_t e)const{return epoch&&epoch==e&&(lost||inactive[0]||inactive[1]);}} privateSourceFocus;
bool setPrivateSourceFocus(uint64_t epoch,bool lost,bool inactiveLeft,bool inactiveRight) {
    if(epoch!=lifecycle.epoch||!physicalSourceSessionActive())return false;
    const bool was=privateSourceFocus.active(epoch),now=lost||inactiveLeft||inactiveRight;
    privateSourceFocus={now?epoch:0,lost,{inactiveLeft,inactiveRight}};
    static unsigned reports=0;
    if(was!=now&&reports<64){++reports;
        log("Private source focus: lost=%d inactive=(%d,%d) epoch=%llu synthetic=1 noXRSession=1",int(lost),int(inactiveLeft),int(inactiveRight),
            static_cast<unsigned long long>(epoch));}
    return true;
}
// R87 C1 private fixture (stallrollback): reject this hand's next completed physics step as a solver
// rollback does and keep its hand target cleared until the following step's held update (no render in
// between). Private source sessions only; native_physics.cpp requestPrivateHeldStepReject.
bool privateHeldStepReject(uint64_t epoch,unsigned side) {
    const auto now=GetTickCount64();
    return side<2&&epoch==lifecycle.epoch&&physicalSourceSessionActive()&&now>=physicalSourceInput.stamp&&
        now-physicalSourceInput.stamp<=100&&requestPrivateHeldStepReject(side);
}
// R87 private fixture (stallrollback ":stall:refused"): refuse this hand's next `drives` drives for real.
bool privateHeldDriveRefuse(uint64_t epoch,unsigned side,unsigned drives) {
    const auto now=GetTickCount64();
    return side<2&&epoch==lifecycle.epoch&&physicalSourceSessionActive()&&now>=physicalSourceInput.stamp&&
        now-physicalSourceInput.stamp<=100&&requestPrivateHeldDriveRefusal(side,drives);
}
bool setPrivateSourceLocomotion(uint64_t epoch,float forward,bool crouch){
    const auto now=GetTickCount64();
    if(epoch!=lifecycle.epoch||!physicalSourceSessionActive()||
       now<physicalSourceInput.stamp||now-physicalSourceInput.stamp>100||
       !std::isfinite(forward)||std::fabs(forward)>1.f)return false;
    physicalSourceInput.locomotionSet=true;
    physicalSourceInput.forward=forward;
    physicalSourceInput.crouch=crouch;
    return true;
}
bool setPrivateSourceResetHands(uint64_t epoch,bool down){
    const auto now=GetTickCount64();
    if(epoch!=lifecycle.epoch||!physicalSourceSessionActive()||
       now<physicalSourceInput.stamp||now-physicalSourceInput.stamp>100)return false;
    physicalSourceInput.resetHands=down;return true; // Raw button only.
}
bool setPrivateSourceTrigger178(uint64_t epoch,unsigned side,float trigger){
    if(side>=2||!physicalSourceSessionActive()||epoch!=lifecycle.epoch||
       !std::isfinite(trigger)||trigger<0||trigger>1)return false;
    physicalSourceInput.trigger[side]=trigger;return true; // Raw value only; normal native input/permission chain consumes it.
}
bool publishPhysicalSourceInput(bool active,const Vec3* head,const Vec3* left,const Vec3* right,
                                float leftSqueeze,float rightSqueeze) {
    if(!physicalRoundSourceProbe()||!head||!left||!right||!finite(*head)||!finite(*left)||!finite(*right)||
       !std::isfinite(leftSqueeze)||!std::isfinite(rightSqueeze)||leftSqueeze<0||leftSqueeze>1||
       rightSqueeze<0||rightSqueeze>1||!lifecycle.entered)return false;
    if(!active) {
        if(privateRenderCadence()){cadenceSource.track.reset();cadenceSource.publications=cadenceSource.completed=0;}
        physicalSourceInput={};privateSourceFocus={};clearControllerSnapshots();gunDisplayOwner.clear();suspendNativePhysicalHands();
        bvr_after_end_frame(&lifecycle,false);bvr_observe_neutral(&lifecycle,false,false);
        return true;
    }
    // One prediction identity belongs to one completed synthetic publication,
    // including its following rotation/tracking setters. A redraw or another
    // presentation of that same value must not invent a new input sample.
    if(physicalSourceInput.prediction>INT64_MAX-16666667)return false;
    physicalSourceInput.prediction+=16666667;
    if(!physicalSourceInput.active)log("Native physical source input: active=1 synthetic=1 noXRSession=1 productionSampler=1 productionPresenter=1");
    physicalSourceInput.head=*head;physicalSourceInput.left=*left;physicalSourceInput.right=*right;
    physicalSourceInput.squeeze[0]=leftSqueeze;physicalSourceInput.squeeze[1]=rightSqueeze;
    physicalSourceInput.epoch=lifecycle.epoch;physicalSourceInput.stamp=GetTickCount64();
    recordInput143(lifecycle.epoch,InputInterval143::Publication,physicalSourceInput.stamp,static_cast<uint64_t>(physicalSourceInput.prediction));
    // R37 U0: the cadence mode stamps the publication on its clock; the sample
    // (with the rotations the history sets after this call) is completed at the
    // next render.
    if(privateRenderCadence()){
        if(cadenceSource.epoch!=lifecycle.epoch){cadenceSource.track.reset();cadenceSource.epoch=lifecycle.epoch;cadenceSource.completed=cadenceSource.publications;}
        cadenceSource.published=privateCadenceClock();++cadenceSource.publications;
    }
    physicalSourceInput.active=true;return true;
}
// R23 test-driver translation (see samplePhysicalSourceInput). Synthetic only.
bool stickyNativeFixtureMode=false;
struct StickyFixturePulse {int64_t prediction=0;float previous=0;unsigned step=0;} stickyFixturePulses[2];
float stickyFixtureSqueeze(unsigned side,float scripted,int64_t prediction){
    if(side>1||stickyNativeFixtureMode){if(side<2)stickyFixturePulses[side]={};return scripted;}
    auto& p=stickyFixturePulses[side];
    // Advance the pulse once per input sample (the source is sampled twice per
    // update). Never return a cached grip: a new scripted value on the same
    // prediction stamp passes through unchanged (1261 equipdrop/world: a cached
    // value delayed timing-sensitive grab presses).
    if(prediction!=p.prediction){
        p.prediction=prediction;
        if(p.step==1)p.step=2;
        else if(p.step==2)p.step=0;
        else if(scripted<.28f&&p.previous>=.28f&&stickyGrips[side].phase()==StickyGrip::Phase::Holding){
            // R37 U3 row 20: inside a deposit-ready zone the user's one release already acts
            // (sticky_grip.h); the driver adds no second press there.
            bool pending=false;unsigned which=ZoneSourceCount;
            if(!zoneReadyNow(side,GetTickCount64(),pending,which)&&
               !nativeShotgunForeEndTransferReady(lifecycle.epoch,side))p.step=1;
        }
        p.previous=scripted;
    }
    return p.step==2?1.f:scripted;
}
bool stickyNativeFixture(bool enabled){
    if(!physicalSourceSessionActive())return false;
    stickyNativeFixtureMode=enabled;stickyFixturePulses[0]=stickyFixturePulses[1]={};
    log("Sticky fixture mode: native=%d",enabled);return true;
}
void samplePrivateSourceHeight(const XrRuntime& frame);
bool scriptToolRequested(unsigned side);
bool samplePhysicalSourceInput(bool beforePhysics=false) {
    if(!physicalSourceSessionActive())return false;
    // R37 U0 (test harness, cadence mode): one input sample per paced render, taken
    // just before it (runtime.cpp renderAll). The desktop swap's later call in the
    // same frame is not another headset sample.
    const unsigned cadenceRenders=beforePhysics?0u:privateRenderCadence();
    if(cadenceRenders&&!cadenceSource.rendering&&cadenceSource.renderSampled){cadenceSource.renderSampled=false;return true;}
    InputIntervalScope143 traceSample143(lifecycle.epoch,InputInterval143::Sampling);
    auto& source=physicalSourceInput;const auto now=GetTickCount64();
    const bool valid=now>=source.stamp&&now-source.stamp<=100;
    // The synthetic controller of this sample: the latest publication, or (cadence
    // mode) its continuous trajectory at this render's predicted display time.
    Vec3 sourceHead=source.head,sourceHands[2]{source.left,source.right},sourceLinear[2]{};
    Quat sourceRotation[2]{source.rotation[0],source.rotation[1]};
    const bool headRotated=syntheticHeadSet&&syntheticHeadEpoch==lifecycle.epoch;
    Quat sourceHeadRotation=syntheticHeadRotation;
    int64_t prediction=source.prediction;bool cadencePose=false;
    if(cadenceRenders){
        const auto rates=privateCadenceRates();
        auto& c=cadenceSource;const double period=1.0/rates.displayHz;
        const double clock=privateCadenceClock();
        const double displayTime=c.rendering?c.displayTime:clock+period;
        if(c.rendering)c.renderSampled=true;
        if(c.origin<0)c.origin=clock;
        if(c.epoch!=lifecycle.epoch){c.track.reset();c.epoch=lifecycle.epoch;c.completed=c.publications;c.lastStep=0;}
        if(valid&&c.completed!=c.publications){
            SyntheticPoseSample sample;sample.time=c.published;
            sample.position[0]=source.head;sample.position[1]=source.left;sample.position[2]=source.right;
            sample.rotation[0]=syntheticHeadRotation;sample.rotation[1]=source.rotation[0];sample.rotation[2]=source.rotation[1];
            sample.rotationSet[0]=headRotated;sample.rotationSet[1]=source.rotationSet[0];sample.rotationSet[2]=source.rotationSet[1];
            // Publications since the last sample: two updates between two renders still move the hand
            // over two update intervals (r37e wrench jerk: 60 mm in one render without this).
            const uint64_t updates=c.publications-c.completed;
            c.track.push(sample,displayTime,period,updates>3?3u:unsigned(updates),1.0/rates.operatorHz);
            c.completed=c.publications;
        }
        // Debug pass 1: the newest segment is played on the render display clock from the pose
        // last shown to the target (no extrapolation; private_render_cadence.h).
        SyntheticPoseState pose;
        if(valid&&c.track.count()&&c.track.evaluate(displayTime,pose,c.rendering)){
            cadencePose=true;sourceHead=pose.position[0];sourceHands[0]=pose.position[1];sourceHands[1]=pose.position[2];
            sourceLinear[0]=pose.linear[1];sourceLinear[1]=pose.linear[2];
            if(headRotated)sourceHeadRotation=pose.rotation[0];
            for(unsigned side=0;side<2;++side)if(source.rotationSet[side])sourceRotation[side]=pose.rotation[side+1];
            c.maxLead=std::max(c.maxLead,pose.behind);
        }
        // One prediction identity per render: its display time on a monotonic scale.
        const double since=std::max(0.0,displayTime-c.origin);
        prediction=std::max<int64_t>(c.lastPrediction+1,3000000000LL+static_cast<int64_t>(since*1e9));
        c.lastPrediction=prediction;
        if(c.rendering){
            ++c.renders;
            if(lifecycle.step!=c.lastStep){
                if(c.lastStep && lifecycle.step>c.lastStep && lifecycle.step-c.lastStep>1)++c.multiStepRenders;
                ++c.updates;c.lastStep=lifecycle.step;
            }
            const auto tick=GetTickCount64();
            if(!c.announced){c.announced=true;c.reportTick=tick;
                if(rates.displayHz==rates.physics*cadenceRenders)
                    log("Private render cadence: active rendersPerUpdate=%u slotMs=%.3f synthetic=1 noXRSession=1 (controller evaluated per render at its display time)",cadenceRenders,period*1000);
                else
                    log("Private render cadence: active displayHz=%u slotMs=%.3f synthetic=1 noXRSession=1 (controller evaluated per render at its display time)",rates.displayHz,period*1000);}
            else if(tick-c.reportTick>=(rates.displayHz==rates.physics*cadenceRenders?10000u:3000u)&&cadenceReports<60){++cadenceReports;
                log("Private render cadence: renders=%llu updates=%llu rendersPerUpdate=%.2f maxBehindMs=%.1f multiStepRenders=%llu",static_cast<unsigned long long>(c.renders),
                    static_cast<unsigned long long>(c.updates),c.updates?double(c.renders)/double(c.updates):0.0,c.maxLead*1000,static_cast<unsigned long long>(c.multiStepRenders));
                c.reportTick=tick;c.renders=c.updates=c.multiStepRenders=0;c.maxLead=0;}
        }
    }
    bvr_after_end_frame(&lifecycle,true);
    refreshGunRestore326();
    // R88i P1 #9 (TEST HARNESS ONLY, VR_PrivateSourceFocus): a synthetic input loss takes the headset sample's
    // loss path (sampleScriptMenuInput): no runtime frame (lost) or a frame whose controller is inactive. The freeze
    // samples it before the neutral observation, the barrier goes up, no controller frame is published, and the
    // presenter's input-gap branch keeps the hands of kept holds (renderNativeHands -> suspendNativePhysicalHands-
    // ForInputGap, as runtime.cpp does for a frame that is not rendered). The pre-physics sample takes no input.
    if(privateSourceFocus.active(lifecycle.epoch)){
        if(beforePhysics)return true;
        const auto& focus=privateSourceFocus;
        const bool interactionBefore=interaction();
        float raw[2]{NAN,NAN};
        if(!focus.lost)for(unsigned side=0;side<2;++side){
            const bool live=valid&&!focus.inactive[side];
            // As the headset sample with a frame: the restore transaction sees this hand's (in)active grip.
            const bool pauseSticky=pauseGunResume[side].sticky&&pauseGunResumePending(side,now);
            gunRestore325.sample(lifecycle.epoch,lifecycle.world,side,UINT64_MAX,prediction,now,live&&source.tracked[side],
                pauseSticky?1.f:stickyGripSqueeze(side,source.squeeze[side]));
            if(live)raw[side]=source.squeeze[side];
        }
        sampleHoldFreeze(false,interactionBefore);
        clearControllerSnapshots();
        bvr_observe_neutral(&lifecycle,false,false);
        if(!focus.lost)observeHoldFreezeResume(raw);
        source.angularInput200[0].clear();source.angularInput200[1].clear();
        XrRuntime frame;
        XrInputFixture::populateSourceFrame(frame,sourceHead,sourceHands[0],sourceHands[1],source.squeeze[0],source.squeeze[1],
            prediction,sourceRotation[0],sourceRotation[1],!source.rotationSet[0],!source.rotationSet[1],false,
            source.tracked[0],source.tracked[1],source.trigger[0],source.trigger[1]);
        if(focus.lost)XrInputFixture::sourceUnfocused(frame);
        for(unsigned side=0;side<2;++side)if(focus.inactive[side])XrInputFixture::sourceInactive(frame,side);
        Matrix replayOrigin=identity();
        const float offset=1.f-gameplayMetric.unitsPerMetre;
        replayOrigin.m[3]=sourceHead.x*offset;replayOrigin.m[7]=sourceHead.y*offset;replayOrigin.m[11]=sourceHead.z*offset;
        sampleScriptControllers(frame,replayOrigin,0);   // interaction is off: snapshots cleared, nothing sampled
        if(beginScriptGunDisplayFrame()){renderNativeHands(frame,replayOrigin,lifecycle.epoch);endScriptGunDisplayFrame();}
        static unsigned reports=0;static uint64_t lastReport=0;
        if(reports<32&&now-lastReport>=1000){++reports;lastReport=now;
            log("Private source focus sample: lost=%d inactive=(%d,%d) interaction=%d frozen=%d held=(%llu,%llu)",int(focus.lost),
                int(focus.inactive[0]),int(focus.inactive[1]),int(interaction()),int(holdFreeze.active(lifecycle.epoch,lifecycle.world)),
                static_cast<unsigned long long>(nativeHeldGripTicket(lifecycle.epoch,0)),static_cast<unsigned long long>(nativeHeldGripTicket(lifecycle.epoch,1)));}
        return true;
    }
    const bool interactionBefore946=interaction();   // R88i P1 #9: before this sample's neutral observation
    bool restoreNeutral325=true;
    for(unsigned side=0;side<2;++side){
        // R37 debug 2a item 3 (as the headset path): the menu-pause hand.
        const bool pauseSticky=pauseGunResume[side].sticky&&pauseGunResumePending(side,now);
        gunRestore325.sample(lifecycle.epoch,lifecycle.world,side,UINT64_MAX,prediction,now,valid&&source.tracked[side],
            pauseSticky?1.f:stickyGripSqueeze(side,source.squeeze[side]));
        // R87 (r87p60 mapsideheld, 1799): as the headset path, a closed grip on a hand whose equipped item tool
        // is published is a continuing hold, not a new action. This private path had not been updated, so
        // the synthetic arrival stayed behind the neutral barrier (interaction=0 for 120 s, never settled).
        restoreNeutral325=restoreNeutral325&&(source.squeeze[side]<.28f||gunRestore325.continuing(lifecycle.epoch,lifecycle.world,side,UINT64_MAX,now)||
            pauseGunResumePending(side,now)||scriptToolRequested(side)||holdFreezeResuming(side)||
            emptyGripNeutral(side));   // R88i P1 #9 / R88t: as the headset path
    }
    // An old publication is not a newly observed invalid controller sample.
    // Keep actions suspended below, without requiring an invented grip release.
    // R88i P1 #9: as the headset sample, the freeze is sampled before the neutral observation and its resume
    // observed after it with the source squeeze. Input is available here, so no freeze can begin on this path:
    // without a VR_PrivateSourceFocus loss earlier in the session there is no record and both calls do nothing.
    if(valid){
        sampleHoldFreeze(true,interactionBefore946);
        bvr_observe_neutral(&lifecycle,true,restoreNeutral325);
        // R88ad: as the headset path's "Neutral barrier waiting" (bounded: from 1 s, one line per 2 s, 16 lines).
        {static uint64_t since=0,last=0;static unsigned reports=0;
         if(lifecycle.input_neutral_required&&bvr_simulation_enabled(&lifecycle)&&!lifecycle.inventory){
             if(!since)since=now;
             if(now-since>=1000&&now-last>=2000&&reports<16&&log){++reports;last=now;
                 for(unsigned side=0;side<2;++side)
                     log("Neutral barrier waiting (private): side=%u ms=%llu squeeze=%.2f held=%llu resuming=%d why=0x%x retained/presenter see bit 4",
                         side,static_cast<unsigned long long>(now-since),source.squeeze[side],
                         static_cast<unsigned long long>(nativeHeldGripTicket(lifecycle.epoch,side)),int(holdFreezeResuming(side)),emptyGripNeutralWhy(side));}
         } else since=0;}
        const float resumeRaw[2]{source.tracked[0]?source.squeeze[0]:NAN,source.tracked[1]?source.squeeze[1]:NAN};
        observeHoldFreezeResume(resumeRaw);
    }
    if(privateInputTiming143()){
        static uint64_t observedEpoch186=0;static unsigned reports186=0;static bool wasEnabled186=false;
        if(observedEpoch186!=lifecycle.epoch){observedEpoch186=lifecycle.epoch;reports186=0;wasEnabled186=false;}
        const bool enabled186=interaction();
        if(!enabled186&&(wasEnabled186||!valid)&&reports186<8){
            ++reports186;
            log("Private input boundary186: epoch=%llu age=%llu valid=%d neutralRequired=%u simulation=%d entered=%u ready=%u handoff=%u phase=%u presentation=%u pause=%u cinematic=%u inventory=%u squeeze=(%g,%g)",
                static_cast<unsigned long long>(lifecycle.epoch),static_cast<unsigned long long>(now>=source.stamp?now-source.stamp:UINT64_MAX),
                valid,lifecycle.input_neutral_required,bvr_simulation_enabled(&lifecycle),lifecycle.entered,lifecycle.ready,lifecycle.handoff,
                static_cast<unsigned>(lifecycle.phase),static_cast<unsigned>(lifecycle.presentation),lifecycle.pause,lifecycle.cinematic,lifecycle.inventory,
                source.squeeze[0],source.squeeze[1]);
            inputTiming143().visitGap(lifecycle.epoch,[](unsigned group,unsigned index,const InputEvent143& event){
                log("Private input interval143: group=%u index=%u stage=%u start=%llu end=%llu detail=%llu",group,index,event.stage,
                    static_cast<unsigned long long>(event.start),static_cast<unsigned long long>(event.end),static_cast<unsigned long long>(event.detail));
            });
        }
        wasEnabled186=enabled186;
    }
    if(!valid||!(interaction()||bagInputAllowed())){
        source.angularInput200[0].clear();source.angularInput200[1].clear();
        const auto previousControllers=controllers;
        clearControllerSnapshots();
        // Retain history only across a processing gap, not a lifecycle loss.
        // Its original timestamp still makes every stale read fail.
        if(!valid&&interaction())controllers=previousControllers;
        return true;
    }
    XrRuntime frame;
    // R23 test driver: older synthetic histories release a held item by opening
    // the grip. For a sticky item the driver turns that scripted let-go into
    // let-go, press, let-go (the user's release), one input sample each, so
    // those histories keep exercising their release paths. Histories that opt
    // in (VR_StickyNativeFixture) feed the scripted grip unchanged.
    const float fixtureSqueeze[2]{stickyFixtureSqueeze(0,source.squeeze[0],prediction),
        stickyFixtureSqueeze(1,source.squeeze[1],prediction)};
    XrInputFixture::populateSourceFrame(frame,sourceHead,sourceHands[0],sourceHands[1],
        fixtureSqueeze[0],fixtureSqueeze[1],prediction,sourceRotation[0],sourceRotation[1],
        !source.rotationSet[0],!source.rotationSet[1],source.secondary,source.tracked[0],source.tracked[1],source.trigger[0],source.trigger[1]);
    // R37 U0: a moving cadence-mode controller reports its trajectory's velocity, as a runtime does.
    if(cadencePose)for(unsigned side=0;side<2;++side)XrInputFixture::sourceLinearVelocity(frame,side,sourceLinear[side]);
    // Private raw button input follows the current physical gun side, as the
    // production secondary-button selector does. Legacy no-gun tests use right.
    const unsigned secondarySide255=scriptGunPhysicalHand(lifecycle.epoch,0);
    if(headRotated)XrInputFixture::sourceHeadOrientation(frame,sourceHeadRotation);
    // R31 test driver: the private source head feeds the same physical-height
    // sampler a headset feeds (sampleScriptMenuInput), so a synthetic history
    // that lowers its head exercises the production crouch path (mode, standing
    // calibration, hysteresis, native SetCrouching). Input source only.
    samplePrivateSourceHeight(frame);
    XrInputFixture::sourceSecondary255(frame,secondarySide255<2?secondarySide255:1,source.secondary);
    XrInputFixture::sourceResetHands(frame,source.resetHands);
    if(source.locomotionSet)XrInputFixture::sourceLocomotion(frame,movementHand.movement(),source.forward,source.crouch);
    for(unsigned side=0;side<2;++side)if(source.curlsSet[side])XrInputFixture::sourceFingerCurls(frame,side,source.curls[side]);
    for(unsigned side=0;side<2;++side)if(source.skeleton[side]&&source.tracked[side])XrInputFixture::sourceSkeleton(frame,side);   // R87 S2
    for(unsigned side200=0;side200<2;++side200){
        if(!source.tracked[side200]){source.angularInput200[side200].clear();continue;}
        // Seed constant-pose publications too, so the first later rotational
        // input has a real preceding sample rather than an invented zero.
        Vec3 angular200{};const bool available200=source.angularInput200[side200].sample(
            source.epoch,prediction,sourceRotation[side200],angular200);
        if(source.rotationSet[side200]){
            XrInputFixture::sourceAngularMotion200(frame,side200,available200?&angular200:nullptr);
        }
    }
    const auto sourceStart131=GetTickCount64();
    const auto fineSampleStart120=nativeFineCylinderDiagnostic119()?sourceStart131:0;
    // R88ag (pausechord at 120 Hz: this private frame re-sampled the bindings on the update between two fixture calls,
    // overwriting the sources the gated panel probe owns): the probe, when enabled, is the only digital source.
    if(!digitalBindingProbeEnabled)
        digitalBindings.sample(lifecycle.epoch,frame.inputGeneration(),frame.displayTime(),GetTickCount64(),
            true,0,chordedSources(frame,frame.displayTime(),true)); // Explicit private frame, not physical-controller evidence.
    sampleHandReset(frame,interaction(),secondarySide255==0);
    // The private replay supplies positions in map coordinates. Its simulated
    // tracking origin is at the current head, so scale a hand's displacement
    // from that head while retaining the replay's native map placement.
    Matrix replayOrigin=identity();
    const float offset=1.f-gameplayMetric.unitsPerMetre;
    replayOrigin.m[3]=sourceHead.x*offset;replayOrigin.m[7]=sourceHead.y*offset;replayOrigin.m[11]=sourceHead.z*offset;
    sampleScriptControllers(frame,replayOrigin,0);
    if(beforePhysics){refreshPrivateNativeHandInput145(frame,lifecycle.epoch);return true;}
    const auto sourceControllers131=GetTickCount64();
    const auto fineSampleDone120=fineSampleStart120?GetTickCount64():0;
    const bool displayFrame120=beginScriptGunDisplayFrame();
    const auto fineDisplayStart120=fineSampleStart120?GetTickCount64():0;
    const auto sourceDisplay131=GetTickCount64();
    if(displayFrame120) {
        renderNativeHands(frame,replayOrigin,lifecycle.epoch);
        endScriptGunDisplayFrame();
    }
    const auto sourceEnd131=GetTickCount64();
    if(sourceEnd131-sourceStart131>20) {
        static unsigned reports131=0;
        if(reports131++<24)log("Native physical source timing131: start=%llu end=%llu controllers=%llu displayBegin=%llu hands=%llu sourceAge=%llu",
            static_cast<unsigned long long>(sourceStart131),static_cast<unsigned long long>(sourceEnd131),
            static_cast<unsigned long long>(sourceControllers131-sourceStart131),static_cast<unsigned long long>(sourceDisplay131-sourceControllers131),
            static_cast<unsigned long long>(sourceEnd131-sourceDisplay131),static_cast<unsigned long long>(sourceEnd131-source.stamp));
    }
    if(fineSampleStart120) {
        const auto end=GetTickCount64();static unsigned reports=0;
        if(reports++<96)log("Fine source timing120: prediction=%lld start=%llu end=%llu sample=%llu beginDisplay=%llu handsRestore=%llu sourceAge=%llu display=%d",
            static_cast<long long>(source.prediction),static_cast<unsigned long long>(fineSampleStart120),
            static_cast<unsigned long long>(end),static_cast<unsigned long long>(fineSampleDone120-fineSampleStart120),
            static_cast<unsigned long long>(fineDisplayStart120-fineSampleDone120),
            static_cast<unsigned long long>(end-fineDisplayStart120),static_cast<unsigned long long>(end-source.stamp),displayFrame120);
    }
    return true;
}
bool motionControlsActive(){return motionInputEnabled()&&(controllerGeneration!=0||weaponFireSessionProbe());}
// Release velocity of a thrown item (SOMA H31/H32/H5755DZ, throw_release.h;
// user decision F-11: the real release velocity, no boost). The cap guards
// tracking spikes only: the native throw's largest velocity change,
// PlayerState_UsingThrowable |(15 forward, 6 up)| m/s (Newton AddImpulse is
// a point velocity change, verified in Newton.dll NewtonBodyAddImpulse), so
// a strong throw can reach the native range and never exceed it.
constexpr float nativeThrowLinearCap=16.155f,releaseAngularCap=24.f;
// R18 (1189b bag-route cutters): scriptHandTool() needs a current frame, but the
// post-stall frame is released only for a hand that owns a hold, so a hand
// gripping a readied tool could never prove it and stayed quarantined until
// fully opened (cutters frozen: no second-hand take, no spread). The script's
// own fresh tool request (published every update, with or without a frame) is
// the frame-independent proof.
bool scriptToolRequested(unsigned side){
    if(side>1)return false;
    const auto& t=toolFrames[side];const auto now=GetTickCount64();
    return t.kind!=0&&t.epoch==lifecycle.epoch&&now>=t.stamp&&now-t.stamp<=250;
}
bool throwHeldQuery(unsigned side){
    return side<2&&(nativeHeldGripTicket(lifecycle.epoch,side)!=0||scriptToolRequested(side)||scriptHandTool(lifecycle.epoch,side)>0);
}
// R18 (1188c bag-route cutters): after a native stall (closing the bag) the
// action frame stays quarantined until the trigger reads neutral; a finger
// resting on the trigger while gripping a readied tool kept the tool frozen (no
// display update, no second-hand take, no spread). A hand that owns a hold (a
// native held grip or an authored hand tool) continues through the owned pose,
// as held guns do since R15, with the trigger reported neutral. New actions,
// buttons and fire keep the strict frame (controllers.read).
bool readHeldHandFrame(uint64_t token,unsigned side,uint64_t now,ControllerFrame& out){
    if(controllers.read(token,lifecycle.world,controllerGeneration,side,now,out))return true;
    if(side>1||!throwHeldQuery(side))return false;
    OwnedControllerPose owned;
    if(!controllers.readOwnedPose(token,lifecycle.world,controllerGeneration,side,now,owned)||!rigidMatrix(owned.grip))return false;
    out={};out.grip=owned.grip;out.squeeze=owned.squeeze;out.trigger=0;out.ticket=owned.ticket;out.prediction=owned.prediction;
    return true;
}
uint64_t heldControllerFrame(uint64_t token,unsigned side,Matrix* grip,float* trigger,float* squeeze){
    if(!grip||!trigger||!squeeze)return 0;
    *grip=identity();*trigger=*squeeze=0;
    ControllerFrame frame;
    if(!interaction()||token!=lifecycle.epoch||!readHeldHandFrame(token,side,GetTickCount64(),frame))return 0;
    *grip=frame.grip;*trigger=frame.trigger;*squeeze=frame.squeeze;return frame.ticket;
}
bool privateWeaponGripState(uint64_t epoch,unsigned side,unsigned* phase,unsigned* flags) {
    if(!phase||!flags)return false;*phase=0;*flags=0;
    return physicalRoundSourceProbe()&&interaction()&&epoch==lifecycle.epoch&&readPrivateWeaponGripState(epoch,side,*phase,*flags);
}
// R18d private observer: where the hand is DISPLAYED while its gun aligns.
bool privateWeaponAligningDisplay(uint64_t epoch,unsigned side,Vec3* at,bool* aligning) {
    if(!at||!aligning)return false;*at={};*aligning=false;Matrix root;bool locked=false;
    if(!physicalRoundSourceProbe()||!interaction()||epoch!=lifecycle.epoch||!readPrivateWeaponAligningDisplay(epoch,side,root,locked))return false;
    *at={root.m[3],root.m[7],root.m[11]};*aligning=locked;return true;
}
bool privateGunHandleGap(uint64_t epoch,unsigned side,unsigned kind,Vec3* gap) {
    if(!gap)return false;*gap={};
    return physicalRoundSourceProbe()&&interaction()&&epoch==lifecycle.epoch&&readPrivateGunHandleGap(epoch,side,kind,*gap);
}
bool privateGunSupportGap(uint64_t epoch,unsigned side,Vec3* gap) {
    if(!gap)return false;*gap={};
    return physicalRoundSourceProbe()&&interaction()&&epoch==lifecycle.epoch&&readPrivateGunSupportGap(epoch,side,*gap);
}
bool privateGunSupportFrame(uint64_t epoch,unsigned side,Matrix* frame) {
    if(!frame)return false;
    *frame=identity();
    Vec3 gap;
    return physicalRoundSourceProbe()&&interaction()&&epoch==lifecycle.epoch&&readPrivateGunSupportGap(epoch,side,gap,frame);
}
bool privateGunHandleGapAt(uint64_t epoch,unsigned side,unsigned kind,const Matrix* frame,Vec3* gap) {
    if(!gap)return false;*gap={};
    return frame&&physicalRoundSourceProbe()&&interaction()&&epoch==lifecycle.epoch&&readPrivateGunHandleGapAt(epoch,side,kind,*frame,*gap);
}
bool privateGunHandOverGap(uint64_t epoch,unsigned side,unsigned kind,Vec3* gap) {
    if(!gap)return false;*gap={};
    return physicalRoundSourceProbe()&&interaction()&&epoch==lifecycle.epoch&&readPrivateGunHandOverGap(epoch,side,kind,*gap);
}
// Private read-only probe (healthstall, decision H-1): whether this hand's
// controller frame is currently accepted, i.e. not blocked by the SOMA
// neutral-after-input-gap rule, and its accepted squeeze.
bool privateControllerReadable(uint64_t epoch,unsigned side,float* squeeze) {
    if(!squeeze)return false;*squeeze=0;ControllerFrame frame;
    if(!physicalRoundSourceProbe()||side>1||epoch!=lifecycle.epoch||
       !controllers.read(epoch,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame))return false;
    *squeeze=frame.squeeze;return true;
}
// SOMA H28 release caps for a physically held loose body (was 7.5 m/s, 24 rad/s).
// R88l (audit: ordinary VR throws of world props could not reach the native grab-throw range). The 7.5 m/s was
// SOMA's H28 parity cap, not a Bunker measurement. Native Bunker (Utility_Throw.hps): Grab_ThrowImpulse x throw
// power 1.2-1.6, x1.5 for props under 3 kg; bricks/debris (impulse 5) reach 6-8 m/s, light ones 9-12 m/s. The
// prop's own impulse and mass are not available on this path (native_physics.cpp passes only the point), so the
// cap is the native maximum, 12 m/s. Spike handling is unchanged (throw_release.h: per-sample 50.8 m/s
// difference clamp, zeroed-sample rejection, the Alyx 1.6 scale), as is the 24 rad/s angular cap.
constexpr float physicalReleaseLinearCap=12.f;
bool physicalReleaseMotionForHand(uint64_t epoch,unsigned side,Vec3 point,Vec3& velocity,Vec3& angular,ThrowReport* report) {
    velocity={};angular={};ControllerFrame frame;
    if(side>=2||epoch!=lifecycle.epoch||!controllers.read(epoch,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame))return false;
    return controllers.releaseMotion(epoch,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame.ticket,point,
        physicalReleaseLinearCap,releaseAngularCap,velocity,angular,report);
}
bool handThrowableMotion(uint64_t token,unsigned side,uint64_t ticket,const Vec3* point,Vec3* velocity,Vec3* angular) {
    if(!velocity||!angular)return false;
    *velocity={};*angular={};
    if(side>=2||!point||!interaction()||token!=lifecycle.epoch)return false;
    ThrowReport report;
    const bool ok=controllers.releaseMotion(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),ticket,*point,
        nativeThrowLinearCap,releaseAngularCap,*velocity,*angular,&report);
    // R37 U6 (L14: "Throw release" twice per meat/bottle throw): the bottle/meat release reads
    // the motion once to choose drop or throw (fire_items.hps BunkerVRBottleStep) and again when
    // the created thrown entity gets it (round_ejection.hps BunkerVR_ApplyThrowableMotion, the
    // only SetLinearVelocity/SetAngularVelocity: velocity is SET once, never added). The same
    // release ticket is logged once; a re-read is logged only when it differs (another point).
    static unsigned reports=0;static uint64_t lastTicket[2]{};static Vec3 lastVelocity[2]{};
    if(ok&&reports<48){
        const Vec3 d{velocity->x-lastVelocity[side].x,velocity->y-lastVelocity[side].y,velocity->z-lastVelocity[side].z};
        const bool repeat=ticket&&ticket==lastTicket[side];
        if(!repeat||dot(d,d)>.0025f){
            ++reports;
            log("Throw release%s: side=%u speed=%.3f omega=%.3f runtime=%d finiteDifference=%d handSpeed=%.3f fd=%.3f (Alyx x1.6)",
                repeat?" (re-read, differs)":"",side,
                std::sqrt(velocity->x*velocity->x+velocity->y*velocity->y+velocity->z*velocity->z),
                std::sqrt(angular->x*angular->x+angular->y*angular->y+angular->z*angular->z),
                report.runtimeLinear,report.finiteDifference,report.before,report.finiteSpeed);
        }
        lastTicket[side]=ticket;lastVelocity[side]=*velocity;
    }
    return ok;
}
unsigned itemSide(uint64_t token);
// R38 A1: the release motion of the hand that holds the native right-slot item.
bool throwableMotion(uint64_t token,uint64_t ticket,const Vec3* point,Vec3* velocity,Vec3* angular) {
    return handThrowableMotion(token,itemSide(token),ticket,point,velocity,angular);
}
// R37 debug 2a item 8: called by every throw commit right after the release motion is applied.
bool throwReleaseExclude(uint64_t token,unsigned side,void* body) {
    return allowed()&&interaction()&&token==lifecycle.epoch&&side<2&&body&&excludeThrownFromHand(token,side,body);
}
// User decision 2026-11-28 ("Count as throw", throw_release.h): the script drop routes of natively
// throwable items ask the same native minimum throw speed as the physical release (pure; no state).
bool releaseCountsAsThrowQuery(const Vec3* velocity){return velocity&&releaseCountsAsThrow(*velocity);}
// R87d: a pickup/thrown body spawned at a releasing hand ignores the player's capsule until clear.
bool excludeSpawnPlayerCapsule(uint64_t token,void* body) {
    return allowed()&&token==lifecycle.epoch&&body&&excludeSpawnFromPlayerCapsule(token,body);
}
uint64_t flareReleaseEvent(uint64_t token,const EntityIdentity* entity,unsigned* side) {
    if(!side)return 0;*side=0;
    if(!entity||!interaction()||token!=lifecycle.epoch){burningFlareRelease.clear();return 0;}
    FlareReleaseInput input[2]{};unsigned mask=0;const auto now=GetTickCount64();
    for(unsigned hand=0;hand<2;++hand) {
        if(nativeHandHoldsEntity(token,hand,entity))mask|=1u<<hand;
        ControllerFrame frame;
        if(!controllers.read(token,lifecycle.world,controllerGeneration,hand,now,frame))continue;
        const int tool=scriptHandTool(token,hand);
        input[hand]={frame.ticket,true,frame.motionValid,tool==0||tool==8,frame.squeeze};
    }
    const auto event=burningFlareRelease.sample(token,controllerGeneration,*entity,mask,now,input);
    *side=event.side;return event.frame;
}
// Batch D-b: the physical hand holding the native (left-slot) lantern. The
// item handler publishes it; the cord is pulled by the other hand.
struct LanternSideState {uint64_t epoch=0;unsigned side=0;} lanternSideState;
bool setLanternSide(uint64_t token,unsigned side){
    if(!allowed()||side>1||token!=lifecycle.epoch)return false;
    lanternSideState={token,side};return true;
}
unsigned lanternSide(uint64_t token){
    return allowed()&&lanternSideState.epoch==token?lanternSideState.side:0;
}
// R38 A1 (left-handed parity; user decision 2026-11-17: every right-hand-only item
// also works with the LEFT hand as the main hand, roles mirrored): the VR hand that
// holds the native right-slot item (grenades, flare, fuel, bottles, petrol bomb,
// meat, bandage, medkit, pocket watch; the item handler publishes it each update and
// whenever it changes, from the hand that took, drew or was handed the item). Its
// work hand (pin, flare cap, fuel cap/support, bandage lid/roll, medkit flap/bottle)
// is the other one. Native slot, permission and callbacks are unchanged. Unpublished
// or from another epoch it is the right hand, so right-hand play is unchanged.
struct ItemSideState {uint64_t epoch=0;unsigned side=1;} itemSideState;
bool setItemSide(uint64_t token,unsigned side){
    if(!allowed()||side>1||token!=lifecycle.epoch)return false;
    itemSideState={token,side};return true;
}
unsigned itemSide(uint64_t token){
    return allowed()&&itemSideState.epoch==token&&itemSideState.side<2?itemSideState.side:1u;
}
static unsigned itemWorkSide(uint64_t token){return 1u-itemSide(token);}
uint64_t lanternPoseForHand(uint64_t token,unsigned side,Matrix* pose) {
    if(!pose)return 0;*pose=identity();ControllerFrame frame;Matrix hand;
    if(side>1||!interaction()||token!=lifecycle.epoch||!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !controllerLanternPoseForHand(side,frame.grip,*pose,hand))return 0;
    if(nativePhysicalToolsEnabled()) {
        Matrix socket;
        if(!readNativeToolRoot(token,side,6,hand)||!lanternItemSocketForHand(side,socket)) {*pose=identity();return 0;}
        *pose=multiply(hand,socket);
    }
    return frame.ticket;
}
uint64_t lanternPose(uint64_t token,Matrix* pose) {
    return lanternPoseForHand(token,lanternSide(token),pose);
}
// Read-only fixture/diagnostic: a physical hand point (-1 palm, 0-4 fingertip).
bool handPointProbe(uint64_t token,unsigned side,int finger,Vec3* point){
    if(!point)return false;*point={};
    return allowed()&&token==lifecycle.epoch&&side<2&&readNativeHandPoint(token,side,finger,*point);
}
bool fuelPourAction(uint64_t token,const EntityIdentity* source,const EntityIdentity* target,bool permitted,
    const Vec3* spout,const Vec3* outward,const Vec3* mouth,const Vec3* up,float radius,float* progress) {
    if(progress)*progress=0;
    ControllerFrame frame;const auto now=GetTickCount64();
    if(!progress||!source||!target||!spout||!outward||!mouth||!up||!interaction()||
       token!=lifecycle.epoch||!manualGrenadesEnabled()||
       !controllers.read(token,lifecycle.world,controllerGeneration,itemSide(token),now,frame)) {
        fuelPour.clear();fuelGrant={};return false;
    }
    const bool ready=fuelPour.sample(token,controllerGeneration,*source,*target,frame.ticket,now,
        permitted,*spout,*outward,*mouth,*up,radius);
    *progress=fuelPour.progress();
    if(ready)fuelGrant={token,controllerGeneration,now,*source,*target};
    return ready;
}
bool consumeFuelGrant(uint64_t token,const EntityIdentity* source,const EntityIdentity* target) {
    const auto now=GetTickCount64();
    if(!interaction()||token!=lifecycle.epoch||fuelGrant.epoch!=token||
       fuelGrant.generation!=controllerGeneration||now<fuelGrant.stamp||now-fuelGrant.stamp>100) {
        fuelGrant={};return false;
    }
    if(!source||!target||*source!=fuelGrant.source||*target!=fuelGrant.target)return false;
    fuelGrant={};return true;
}
void clearFuelPour(){fuelPour.clear();fuelGrant={};}
// R38 A1: in the hand that holds the item (itemSide).
uint64_t healthPose(uint64_t token,unsigned kind,Matrix* pose) {
    if(!pose)return 0;*pose=identity();ControllerFrame frame;Matrix hand;
    const unsigned side=itemSide(token);
    if(!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !controllerHealthPoseForHand(kind,side,frame.grip,*pose,hand))return 0;
    if(nativePhysicalToolsEnabled()) {
        Matrix socket;
        if(!readNativeToolRoot(token,side,kind+15,hand)||!healthItemSocketForHand(kind,side,socket)) {*pose=identity();return 0;}
        *pose=multiply(hand,socket);
    }
    return frame.ticket;
}
unsigned healthLidVisualFrame(uint64_t token,const EntityIdentity* source,Matrix* local) {
    if(!local)return 0;*local=identity();
    const auto now=GetTickCount64();
    if(!interaction()||token!=lifecycle.epoch||!source||!healthLidInputState.valid||
       healthLidInputState.epoch!=token||healthLidInputState.owner!=*source)return 0;
    // R38 A2: `left` is the work hand (the lid hand), `right` the tin hand.
    const unsigned work=itemWorkSide(token);
    ControllerFrame left,right;
    if(!healthLidInputState.stamp||healthLidInputState.generation!=controllerGeneration||
       now<healthLidInputState.stamp||now-healthLidInputState.stamp>100||
       !controllers.read(token,lifecycle.world,controllerGeneration,work,now,left)||
       !controllers.read(token,lifecycle.world,controllerGeneration,1-work,now,right)){
        cancelHealthLidInput();return 0;
    }
    if(!HealthLidPull::pose(healthLidInputState.progress,*local))return 0;
    const auto state=healthLidInputState.mechanism.snapshot();
    // R24 #7 (user on 1269: "the lid wasn't in the hand that gripped it, and the
    // bandage lid was 'levitating' above the bandage capsule"): the pull path is
    // tin-relative only. Once the lid is off and still pinched, it is in Henri's
    // left hand at the measured native relation (healthLidHandSocket, assets/
    // health-lid-grip.json), in the same hand frame the lid pose is drawn in.
    // R28 (1322 headset: "the same issue with the bandage lid occurred ... it
    // stayed hovering [over] the capsule and there was an air gap"): this
    // branch never ran. PinGesture clears `held` at the extraction event
    // (pin_gesture.h: `extracted_=true;cancel()`) and never sets it again, so
    // `extracted && held` was always false and the lid stayed at the end of
    // its pull path, 1.07 cm off the tin. An extracted lid is in the hand
    // while the pulling (left) hand keeps its grip closed.
    // R35 (1395: the lid debris appeared over the tin mouth, "hangs mid-air"): bit 8 tells the
    // script that local is the lid IN THE HAND this frame, so a frame without it never
    // replaces the remembered in-hand pose with the tin-relative pull-path pose.
    bool inHandApplied=false;
    if(state.extracted&&left.squeeze>=.28f){
        Matrix tin,lid,hand;
        Matrix lidSocket;
        if(healthPose(token,0,&tin)&&controllerHealthLidPoseForHand(work,left.grip,lid,hand)&&healthLidHandSocketForHand(work,lidSocket)){
            Matrix root;
            if(nativePhysicalToolsEnabled()&&readNativeToolRoot(token,work,static_cast<unsigned>(HandTool::BandageLid),root)){
                const Vec3 d{root.m[3]-hand.m[3],root.m[7]-hand.m[7],root.m[11]-hand.m[11]};
                if(dot(d,d)<=.35f*.35f)lid=multiply(root,lidSocket);
            }
            const Matrix inHand=multiply(inverseRigid(tin),lid);
            if(rigidMatrix(inHand)){*local=inHand;inHandApplied=true;}
        }
    }
    return 1u|(state.held?2u:0u)|(state.extracted?4u:0u)|(inHandApplied?8u:0u);
}
bool healthTinContactLid(uint64_t token,const EntityIdentity* source,const Matrix* pose,bool enabled,bool lidOn);
bool healthTinContact(uint64_t token,const EntityIdentity* source,const Matrix* pose,bool enabled){return healthTinContactLid(token,source,pose,enabled,true);}
// R35 (1395: "Native physical hand spawn blocked" at the roll take): once the lid is off the
// tin (script BunkerVR_LidOff) no lid proxy is placed at the seated lid: the open mouth
// stays open for the hand taking the roll. The hollow tin proxy is unchanged.
bool healthTinContactLid(uint64_t token,const EntityIdentity* source,const Matrix* pose,bool enabled,bool lidOn) {
    // R38 A2: the tin/lid proxies block (and only block) the work hand.
    const unsigned work=itemWorkSide(token);
    ControllerFrame left;Matrix expected;
    if(!enabled||!source||!pose||!nativePhysicalToolsEnabled()||
       !healthPose(token,0,&expected)||
       !controllers.read(token,lifecycle.world,controllerGeneration,work,GetTickCount64(),left)) {
        clearNativeHealthContact();return false;
    }
    // The caller supplies the just-written native attachment. Reject a stale
    // or differently owned pose instead of leaving an invisible offset body.
    for(unsigned i=0;i<16;++i)if(!std::isfinite(pose->m[i])||std::fabs(pose->m[i]-expected.m[i])>.0001f) {
        clearNativeHealthContact();return false;
    }
    Matrix local;const unsigned lidState=healthLidVisualFrame(token,source,&local);
    if(!lidState)local=healthTinLidBind;
    const Matrix lid=multiply(*pose,local);
    // Only the accepted cap grip owns this contact. The hollow tin continues
    // to block the left hand; unrelated health/flare/prop filters are unchanged.
    const bool lidContact=lidOn&&(lidState&(2u|4u))==0;
    if(!updateNativeHealthContactFor(token,*source,0,*pose,true,work)||
       !updateNativeHealthContactFor(token,*source,1,lid,lidContact,work)) {
        clearNativeHealthContact();return false;
    }
    return true;
}
static uint64_t fuelBasePose(uint64_t token,unsigned kind,Matrix* pose,Vec3* pivot=nullptr);
// 1134 user decision (canister pour): the free left hand may grip the canister
// anywhere as a support. The canister then turns about the right-hand grip so
// the point the left hand took follows the left controller (shortest-arc turn
// of the pivot->point direction; roll about that line stays with the right
// hand). Grip release ends it. Display, spout and pour tests all read
// VR_FuelPose, so the tilt the player makes with both hands is what pours.
struct FuelSupport {uint64_t epoch=0,generation=0;unsigned kind=0;Vec3 local{};bool active=false;} fuelSupport;
static Matrix fuelAxisAngle(Vec3 axis,float angle){
    Matrix r=identity();const float c=std::cos(angle),s=std::sin(angle),t=1-c;
    r.m[0]=t*axis.x*axis.x+c;r.m[1]=t*axis.x*axis.y-s*axis.z;r.m[2]=t*axis.x*axis.z+s*axis.y;
    r.m[4]=t*axis.x*axis.y+s*axis.z;r.m[5]=t*axis.y*axis.y+c;r.m[6]=t*axis.y*axis.z-s*axis.x;
    r.m[8]=t*axis.x*axis.z-s*axis.y;r.m[9]=t*axis.y*axis.z+s*axis.x;r.m[10]=t*axis.z*axis.z+c;
    return r;
}
bool fuelSupportGrip(uint64_t token,unsigned kind,bool active) {
    if(!active||kind>1||!interaction()||token!=lifecycle.epoch){fuelSupport={};return !active;}
    // R38 A2: the support hand is the work hand (the other hand than the canister's).
    Matrix base;Vec3 pivot;ControllerFrame left;
    if(!fuelBasePose(token,kind,&base,&pivot)||
       !controllers.read(token,lifecycle.world,controllerGeneration,itemWorkSide(token),GetTickCount64(),left)){fuelSupport={};return false;}
    const Vec3 at{left.grip.m[3],left.grip.m[7],left.grip.m[11]};
    const Vec3 arm=subtract(at,pivot);
    if(dot(arm,arm)<.06f*.06f){fuelSupport={};return false;}   // too close to the pivot to steer
    fuelSupport={token,controllerGeneration,kind,transform(inverseRigid(base),at),true};
    return true;
}
uint64_t fuelPose(uint64_t token,unsigned kind,Matrix* pose) {
    Vec3 pivot;const auto ticket=fuelBasePose(token,kind,pose,&pivot);
    if(!ticket||!fuelSupport.active)return ticket;
    ControllerFrame left;
    if(fuelSupport.epoch!=token||fuelSupport.generation!=controllerGeneration||fuelSupport.kind!=kind||
       !controllers.read(token,lifecycle.world,controllerGeneration,itemWorkSide(token),GetTickCount64(),left)||left.squeeze<.28f){
        fuelSupport={};return ticket;
    }
    Vec3 a=subtract(transform(*pose,fuelSupport.local),pivot),b=subtract({left.grip.m[3],left.grip.m[7],left.grip.m[11]},pivot);
    if(!unit(a)||!unit(b))return ticket;
    Vec3 axis=cross(a,b);const float sine=std::sqrt(dot(axis,axis)),cosine=dot(a,b);
    if(sine<1e-5f||!unit(axis))return ticket;
    const Matrix turn=fuelAxisAngle(axis,std::atan2(sine,cosine));
    Matrix moved=multiply(turn,*pose);
    const Vec3 origin=subtract({pose->m[3],pose->m[7],pose->m[11]},pivot);
    const Vec3 rotated=rotateVector(turn,origin);
    moved.m[3]=pivot.x+rotated.x;moved.m[7]=pivot.y+rotated.y;moved.m[11]=pivot.z+rotated.z;
    if(rigidMatrix(moved))*pose=moved;
    return ticket;
}
static uint64_t fuelBasePose(uint64_t token,unsigned kind,Matrix* pose,Vec3* pivot) {
    if(!pose)return 0;*pose=identity();ControllerFrame frame;Matrix hand;
    const unsigned side=itemSide(token);   // R38 A1
    if(!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !controllerFuelPoseForHand(kind,side,frame.grip,*pose,hand))return 0;
    if(nativePhysicalToolsEnabled()) {
        Matrix socket;
        if(!readNativeToolRoot(token,side,kind+13,hand)||!fuelItemSocketForHand(kind,side,socket)) {*pose=identity();return 0;}
        *pose=multiply(hand,socket);
    }
    if(pivot)*pivot={hand.m[3],hand.m[7],hand.m[11]};
    return frame.ticket;
}
// Batch K3b: a readied key item's display pose in the VR hand, from Henri's
// authored item socket of the native hold clip (tool_*_idle), on the same hand
// root the authored finger pose uses (physical tool root when available).
// Native in-hand entities are view-model scaled: keys 0.65 and dynamite 0.8
// of their world pickup (SubMesh scales in *_hand.ent vs *_pickup.ent). Those
// displays are the world-size pickup entity, scaled about the grip (palm)
// point: P = item * T((1-k) g) * M, with M = S(k) * T_hand * T_pickup^-1 rigid.
// The wheel, detonator handle and fuse hand entities are world scale; their
// display is the hand entity itself (k = 1, M = I).
// Batch F (fire family): the native held item's pose in the VR hand from
// Henri's authored item socket of the family's hold clip (rarm, or larm for
// the lighter at the rag), transferred to the other rig when needed; on the
// physical tool root when it is near the controller-derived hand.
uint64_t fireItemPoseHand(uint64_t token,unsigned side,unsigned tool,Matrix* pose,Matrix* handOut);
uint64_t fireItemPose(uint64_t token,unsigned side,unsigned tool,Matrix* pose){return fireItemPoseHand(token,side,tool,pose,nullptr);}
// R35 (user on 1395: hands "don't anchor properly" on the bandage lid, medkit cork, fuel cap):
// the hand root that holds 	ool's item at item (item x socket^-1), for a script that draws
// the hand ON a part (VR_HandDisplayRoot) instead of moving the part to the hand.
bool handRootForItem(uint64_t token,unsigned side,unsigned tool,const Matrix* item,Matrix* root){
    if(!item||!root)return false;*root=identity();Matrix pose,hand;
    if(!rigidMatrix(*item)||!fireItemPoseHand(token,side,tool,&pose,&hand))return false;
    const Matrix socket=multiply(inverseRigid(hand),pose);
    *root=multiply(*item,inverseRigid(socket));return rigidMatrix(*root);
}
uint64_t fireItemPoseHand(uint64_t token,unsigned side,unsigned tool,Matrix* pose,Matrix* handOut) {
    if(!pose)return 0;*pose=identity();
    ControllerFrame frame;unsigned clipSide=1;float time=0;
    // 2026-11-13: a tool drawn with a custom authored pose uses its authored
    // socket (hand model -> item) instead of a native clip's item socket.
    const int custom=tool<=handToolLast?customToolPose(static_cast<HandTool>(tool)):-1;
    const char* name=custom>=0?"":fireToolClip(static_cast<HandTool>(tool),clipSide,time);
    if(side>1||!name||!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !rigidMatrix(frame.grip))return 0;
    const int clip=custom>=0?-1:findAuthoredHandClip(name,clipSide);
    const auto* points=nativeHandLandmarks[side];Matrix palm,source,socket;
    // R18g (1180 report #5 "lighter sometimes upside down until I gripped it
    // with my other hand or stowed and retrieved it"; lighterpose r18h3: in the
    // left hand its local up axis pointed opposite to the mirrored right-hand
    // hold, dot -0.94). The axial transfer reflects the item through its local
    // Y, which is the lighter's up axis; the lighter is mirrored through its
    // front/back (local X) instead, keeping its up and forward axes. The torch
    // (long axis local Y: its pickup box is 0.58 m along Y) and the gas mask
    // (height Y, depth Z, left-right symmetric about X) follow the same rule.
    // R38 A1: the reflected axis per hold (fireToolMirrorAxis: lighter/torch/mask and the
    // empty bottle X, petrol bombs and meat Z, the rest Y as before).
    const auto hold=static_cast<HandTool>(tool);
    if(!palmFrame(points[0],points[1],points[2],points[3],palm))return 0;
    if(custom>=0){Matrix unused[19];if(!customHandPose(static_cast<unsigned>(custom),side,unused,socket))return 0;}
    else if(hold==HandTool::WrenchHead){
        // R88 (user on 1817: the two-hand wrench head hand "goes through the wrench instead of gripping the
        // top"): a left-arm clip's item socket is the LEFT hand socket bone, not the wrench (the wrench hangs
        // from the right hand), so the old socket put the head hand 13 cm down at the bolt end. Measured from
        // Henri's native player_wrench_unscrew_x2_bolt + wrench_unscrew_x2_bolt at frame 20 (both arms and
        // the wrench rig registered by their joints, 0.01 mm RMS; audit/claude-soma111-full/r88/wrench-compare.png):
        // left hand model -> wrench item (j_wrench_root frame, metres).
        static const float measured[16]{-0.433538f,0.373876f,-0.819915f,0.115512f, 0.858239f,-0.106073f,-0.502171f,-0.128624f,
                                        -0.27472f,-0.921393f,-0.274888f,0.033771f, 0.f,0.f,0.f,1.f};
        std::memcpy(source.m,measured,sizeof(measured));
        if(!rigidifyNearRigid(source)||!transferReflectedItemFrame(fireToolMirrorAxis(hold),0,side,source,socket))return 0;
    }
    else if(clip<0||!authoredItemSocket(static_cast<unsigned>(clip),clipSide,time,true,source)||
       !transferReflectedItemFrame(fireToolMirrorAxis(hold),clipSide,side,source,socket))return 0;
    Matrix hand=multiply(frame.grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    Matrix root;
    if(nativePhysicalToolsEnabled()&&readNativeToolRoot(token,side,tool,root)) {
        const Vec3 d{root.m[3]-hand.m[3],root.m[7]-hand.m[7],root.m[11]-hand.m[11]};
        if(dot(d,d)<=.35f*.35f)hand=root;
    }
    *pose=multiply(hand,socket);
    if(!rigidMatrix(*pose)){*pose=identity();return 0;}
    if(handOut)*handOut=hand;
    return frame.ticket;
}
// R24 #7 (user on 1269: "fingers not on the part, part not in the gripping
// hand"): the medkit bottle display root in Henri's LEFT hand, from the
// measured native relation (tools/build_health_part_grip.py,
// assets/health-part-grip.json). Same hand frame as fireItemPose (the frame the
// hand mesh is drawn in, the physical tool root when it is within 35 cm), so
// the bottle sits where Henri's tool 45 fingers hold it. Geometry only: no
// native permission, inventory or healing is touched here.
// Parts: 0 medkit bottle display root (left, tool 45); 1 bandage spool bone
// j_Bandage_Roll (left, tool 43); 2 bandage free end j_Bandage_01 (right,
// tool 44). The medkit cork has no native hold (flicked off): script pinch.
uint64_t healthPartPose(uint64_t token,unsigned part,Matrix* pose) {
    if(!pose)return 0;*pose=identity();
    if(part>2)return 0;
    // R38 A2: the bottle and the spool are in the work hand, the free end in the item
    // hand. Mirror the frozen bottle around its own longitudinal plane in kit
    // space. The spool and cloth end use their measured bone frames directly.
    const unsigned item=itemSide(token);
    const unsigned side=part==2?item:1u-item;
    const auto tool=static_cast<unsigned>(part==0?HandTool::MedkitBottle:part==1?HandTool::BandageRoll:HandTool::BandageEnd);
    const Matrix& measured=part==0?healthMedkitBottleRoot:part==1?healthBandageSpool:healthBandageEnd;
    const unsigned measuredSide=part==2?1u:0u;
    Matrix relation;
    if(part==0 && side!=measuredSide){
        relation=multiply(inverseRigid(reloadRightToLeftModel),multiply(measured,healthMedkitBottleReflection));
        if(!rigidMatrix(relation))return 0;
    }else if(!transferReflectedItemFrame(part==0?2u:1u,measuredSide,side,measured,relation))return 0;
    ControllerFrame frame;
    if(!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !rigidMatrix(frame.grip))return 0;
    const auto* points=nativeHandLandmarks[side];Matrix palm;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm))return 0;
    Matrix hand=multiply(frame.grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    Matrix root;
    if(nativePhysicalToolsEnabled()&&readNativeToolRoot(token,side,tool,root)) {
        const Vec3 d{root.m[3]-hand.m[3],root.m[7]-hand.m[7],root.m[11]-hand.m[11]};
        if(dot(d,d)<=.35f*.35f)hand=root;
    }
    *pose=multiply(hand,relation);
    if(!rigidMatrix(*pose)){*pose=identity();return 0;}
    return frame.ticket;
}
float healthPartFrozenTime(unsigned part){return part==0?healthMedkitBottleFrozenTime:-1.f;}
// R24 #15 (user on 1269: "My hands never gripped the handles like Henri does
// in his native hand animation"): the measured native two-hand cutter hold
// (assets/health-part-grip.json cutters; PlayerState_UsingCutters focus).
// role 0: the cutter entity root for the primary hand on `side`, in its tool 34
// (tool_cutter_focus_idle) hand frame, the frame the hand mesh is drawn in.
// role 1: the second hand's relation hand model -> j_handle_2 on `side` (the
// script places that hand on the live handle). Mirrored for the other rig like
// the authored item sockets. Geometry only; native cut permission unchanged.
uint64_t cutterPose(uint64_t token,unsigned side,unsigned role,Matrix* pose) {
    if(!pose)return 0;*pose=identity();
    if(side>1||role>4||!interaction()||token!=lifecycle.epoch)return 0;
    Matrix relation;
    // role 4 (R38 A3, left primary): j_handle_2 as Henri's LEFT hand holds it in the native
    // focus (cutterLeftToHandle2, his own left rig; transferred only for a right hand). The
    // left-primary counterpart of role 3: the script places the display from its LIVE
    // j_handle_2 so that handle is in the left hand (the R35 placement fix per side).
    if(role==4){
        if(!transferAxialItemFrame(0u,side,cutterLeftToHandle2,relation))return 0;
    }
    // role 3 (R35, user on 1395: the right hand on the cutters "grabs air instead"; the
    // "cutter second hand" log read primaryPalmToHandleAxis 0.187 m constant): j_handle_1 as
    // Henri's primary hand holds it in the native focus (entity root x root->handle1). The
    // VR display is drawn in its bind pose, whose handle bones are not at the native root
    // offset, so the script places the model from its LIVE j_handle_1 on this frame.
    if(role==3){
        if(!transferAxialItemFrame(1u,side,multiply(cutterRightToRoot,cutterRootToHandle1),relation))return 0;
    }
    // Right support on handle 1 uses Henri's measured right hand relation.
    // Mirroring his left hand into this handle's asymmetric frame left the
    // drawn palm 115 mm outside it in the 1507 headset run.
    if(role==2){
        if(side!=1)return 0;
        relation=multiply(cutterRightToRoot,cutterRootToHandle1);
        *pose=relation;return 1;
    }
    if(role!=3&&role!=4&&!transferAxialItemFrame(role==0?1u:0u,side,role==0?cutterRightToRoot:cutterLeftToHandle2,relation))return 0;
    if(role==1){*pose=relation;return 1;}
    ControllerFrame frame;
    if(!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||!rigidMatrix(frame.grip))return 0;
    const auto* points=nativeHandLandmarks[side];Matrix palm;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm))return 0;
    Matrix hand=multiply(frame.grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    Matrix root;
    if(nativePhysicalToolsEnabled() && (readNativeToolRoot(token,side,static_cast<unsigned>(HandTool::CuttersPrimary),root) ||
        readNativeToolRoot(token,side,static_cast<unsigned>(HandTool::PuzzleCutters),root))) {
        const Vec3 d{root.m[3]-hand.m[3],root.m[7]-hand.m[7],root.m[11]-hand.m[11]};
        if(dot(d,d)<=.35f*.35f)hand=root;
    }
    *pose=multiply(hand,relation);
    if(!rigidMatrix(*pose)){*pose=identity();return 0;}
    return frame.ticket;
}
// R30: the hand MODEL frame this controller implies (the frame the hand mesh is
// drawn in for an empty hand; as cutterPose's `hand`), for scripts that place a
// second hand on a tool part at the player's own grip (no physics, read only).
uint64_t handModelFrame(uint64_t token,unsigned side,Matrix* out){
    if(!out)return 0;*out=identity();
    ControllerFrame frame;
    if(side>1||!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||!rigidMatrix(frame.grip))return 0;
    const auto* points=nativeHandLandmarks[side];Matrix palm;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm))return 0;
    *out=multiply(frame.grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    if(!rigidMatrix(*out)){*out=identity();return 0;}
    return frame.ticket;
}
// R30: the palm frame (from the hand mesh's palm landmarks) in the hand MODEL
// frame: palm world = drawn hand root x this. Read only (fixture/diagnostics).
bool handPalmFrame(unsigned side,Matrix* out){
    if(!out||side>1)return false;
    const auto* points=nativeHandLandmarks[side];
    return palmFrame(points[0],points[1],points[2],points[3],*out);
}
// R37 debug 2d (world-carried key ride): the script places the held key's body on the lock axis.
bool heldTargetOverride(uint64_t token,unsigned side,const EntityIdentity* owner,const Matrix* pose){
    return owner&&pose&&interaction()&&token==lifecycle.epoch&&setNativeHeldTargetOverride(token,side,*owner,*pose);
}
bool handDisplayRoot(uint64_t token,unsigned side,const Matrix* root){
    return root&&interaction()&&token==lifecycle.epoch&&setNativeHandDisplayRoot(token,side,*root);
}
// R38 A3b (keyleftwobble r38a3m: the hand drawn on the riding WORLD-carried key moved 29 mm in the
// key frame): the root is given on the body this hand holds (its Newton pose now); each render draws
// it on that body as drawn (setNativeHandDisplayPoseOnHeld, the R37 U1 loading-hand rule), so the
// hand stays rigid on a held body that trails its servo target. Falls back to the plain root when
// this hand holds no body. Visual only.
bool handDisplayRootOnHeld(uint64_t token,unsigned side,const Matrix* root){
    return root&&side<2&&interaction()&&token==lifecycle.epoch&&setNativeHandDisplayPoseOnHeld(token,side,side,*root,-1,0.f);
}
// R38 A3b (r38b2: the on-held root still moved 44 mm on the drawn key: the key is drawn by its body-drawn
// submesh, not its Newton pose): the root on a mesh entity as drawn, relation fixed at its first publication.
bool handDisplayRootOnMesh(uint64_t token,unsigned side,const EntityIdentity* mesh,const Matrix* root){
    return mesh&&root&&side<2&&interaction()&&token==lifecycle.epoch&&setNativeHandDisplayRootOnMesh(token,side,*mesh,*root);
}
void clearHandDisplayRootOnMesh(uint64_t token,unsigned side,const EntityIdentity* mesh){
    if(mesh&&allowed()&&token==lifecycle.epoch)clearNativeHandDisplayRootOnMesh(token,side,*mesh);
}
bool handDisplayOffset(uint64_t token,unsigned side,const Matrix* offset){
    return offset&&interaction()&&token==lifecycle.epoch&&setNativeHandDisplayOffset(token,side,*offset);
}
// R35: the left hand root holding the bandage lid at lid (Henri's measured relation,
// healthLidHandSocket), for drawing the pulling hand ON the lid.
bool healthLidHandRoot(uint64_t token,const Matrix* lid,Matrix* root){
    if(!lid||!root)return false;*root=identity();
    if(!interaction()||token!=lifecycle.epoch||!rigidMatrix(*lid))return false;
    // R38 A2: the lid hand is the work hand.
    Matrix socket;if(!healthLidHandSocketForHand(itemWorkSide(token),socket))return false;
    *root=multiply(*lid,inverseRigid(socket));return rigidMatrix(*root);
}
// 2026-11-13 authored grips (src/mechanism_grip.h): the part frame (world
// centre, axis, outward), span = (lo, hi along the axis, roll limit rad) and
// placement flags of the custom pose this hand's display uses; pose -1 clears.
bool mechanismGrip(uint64_t token,unsigned side,int pose,const Vec3* centre,const Vec3* axis,const Vec3* outward,
                   const Vec3* span,int flags){
    if(side>1||token!=lifecycle.epoch||!allowed())return false;
    if(pose<0)return setNativeMechanismGrip(token,side,-1,identity(),0,0,0,0);
    if(!centre||!axis||!outward||!span||!finite(*centre)||!finite(*span)||flags<0||!interaction())return false;
    Vec3 x=*axis,y=*outward;
    if(!unit(x))return false;
    y=subtract(y,scaled(x,dot(y,x)));
    if(!unit(y))return false;
    return setNativeMechanismGrip(token,side,pose,matrixFromAxes(x,y,cross(x,y),*centre),span->x,span->y,span->z,
                                  static_cast<unsigned>(flags));
}
// R37 U2 (dog tag; debug pass 1: the once-per-hold seat pulled the tag 97-115 mm into the authored
// pinch because the open fingertips touched it ~10 cm before the pinch arrived): the distance from
// an item's grip point to where the authored pinch `pose` would hold it on the hand of the grab
// intent `token`, as that hand was last drawn = how far the seat would move the item. -1 unknown.
float authoredPinchReach(unsigned side,int pose,const Vec3& centre,Vec3* pinch){
    if(side>1||pose<0||!finite(centre))return -1.f;
    Matrix root;if(!readNativeLatchRoot(lifecycle.epoch,side,root)&&!readNativeHandRoot(lifecycle.epoch,side,root))return -1.f;
    Matrix fingers[19],socket;if(!customHandPose(static_cast<unsigned>(pose),side,fingers,socket))return -1.f;
    const Matrix grip=multiply(root,socket);if(!rigidMatrix(grip))return -1.f;
    const Vec3 at{grip.m[3],grip.m[7],grip.m[11]};if(pinch)*pinch=at;
    const Vec3 d=subtract(at,centre);return std::sqrt(dot(d,d));
}
float pinchItemReach(uint64_t token,int pose,const Vec3* centre){
    if(!centre||!allowed()||!interaction())return -1.f;
    return authoredPinchReach(nativeGrabIntentSide(token),pose,*centre,nullptr);
}
// Private (background fixture): the authored pinch point of `pose` on `side`'s hand as last drawn.
bool privateAuthoredPinchPoint(uint64_t token,unsigned side,int pose,Vec3* point){
    wchar_t background[4]{};if(point)*point=Vec3{};
    if(!point||!allowed()||token!=lifecycle.epoch||GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)!=1||background[0]!=L'1')return false;
    return authoredPinchReach(side,pose,Vec3{0,0,0},point)>=0.f;
}
// R15 private test observer, read-only: the rotation (deg) between the
// controller-derived hand frame fireItemPose starts from and the physical
// root it may use instead. route 2 = tool root (what fireItemPose uses when
// within 35 cm), 1 = free/pull root only, 0 = no physical root readable.
bool privateFireRootProbe(uint64_t token,unsigned side,unsigned tool,float* degrees,unsigned* route,float* distance) {
    if(!degrees||!route||!distance)return false;*degrees=-1;*route=0;*distance=-1;
    ControllerFrame frame;
    if(side>1||!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !rigidMatrix(frame.grip))return false;
    const auto* points=nativeHandLandmarks[side];Matrix palm;
    if(!palmFrame(points[0],points[1],points[2],points[3],palm))return false;
    const Matrix hand=multiply(frame.grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    Matrix root;
    if(tool&&nativePhysicalToolsEnabled()&&readNativeToolRoot(token,side,tool,root))*route=2;
    else if(readNativePullRoot(token,side,root))*route=1;
    else return true;
    const Matrix d=multiply(inverseRigid(hand),root);
    const float c=std::clamp((d.m[0]+d.m[5]+d.m[10]-1.f)*.5f,-1.f,1.f);
    *degrees=std::acos(c)*57.29578f;
    const Vec3 t{root.m[3]-hand.m[3],root.m[7]-hand.m[7],root.m[11]-hand.m[11]};
    *distance=std::sqrt(dot(t,t));
    return true;
}
// R37 U4 row 11: `physicalRoot` false = the CONTROLLER-derived hand only (where the player's hand
// really is), for gates that must not be held back by a physical hand stopped on geometry.
uint64_t puzzleItemPoseImpl(uint64_t token,unsigned side,unsigned kind,Matrix* pose,bool physicalRoot);
uint64_t puzzleItemPose(uint64_t token,unsigned side,unsigned kind,Matrix* pose){return puzzleItemPoseImpl(token,side,kind,pose,true);}
uint64_t puzzleItemPoseController(uint64_t token,unsigned side,unsigned kind,Matrix* pose){return puzzleItemPoseImpl(token,side,kind,pose,false);}
uint64_t puzzleItemPoseImpl(uint64_t token,unsigned side,unsigned kind,Matrix* pose,bool physicalRoot) {
    if(!pose)return 0;*pose=identity();
    ControllerFrame frame;
    // R18: the readied item's own hand continues through a stall quarantine.
    if(side>1||kind>6||!interaction()||token!=lifecycle.epoch||
       !readHeldHandFrame(token,side,GetTickCount64(),frame)||
       !rigidMatrix(frame.grip))return 0;
    const int clip=findAuthoredHandClip(puzzleHandClipName(kind),1);
    const auto* points=nativeHandLandmarks[side];Matrix palm,source,socket;
    if(clip<0||!palmFrame(points[0],points[1],points[2],points[3],palm)||
       !authoredItemSocket(static_cast<unsigned>(clip),1,0,true,source)||
       !transferAxialItemFrame(1,side,source,socket))return 0;
    Matrix hand=multiply(frame.grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    Matrix root;bool onRoot=false;
    // The physical tool root carries the item, unless it is far from the
    // controller-derived hand (snagged on geometry or left behind by a
    // relocation: key1036 trace, the key 40 m from the hand).
    if(physicalRoot&&nativePhysicalToolsEnabled()&&readNativeToolRoot(token,side,puzzleToolForKind(kind),root)) {
        const Vec3 d{root.m[3]-hand.m[3],root.m[7]-hand.m[7],root.m[11]-hand.m[11]};
        if(dot(d,d)<=.35f*.35f){hand=root;onRoot=true;}
    }
    const Matrix item=multiply(hand,socket);
    Matrix display=item;
    if(kind==0||kind==2) {
        const float k=kind==0?1.f/.65f:1.25f;
        // Grip point: the palm-frame origin, in item space.
        const Vec3 g=transform(inverseRigid(socket),Vec3{palm.m[3],palm.m[7],palm.m[11]});
        Matrix shift=identity();shift.m[3]=(1.f-k)*g.x;shift.m[7]=(1.f-k)*g.y;shift.m[11]=(1.f-k)*g.z;
        Matrix m=identity();
        if(kind==0){m.m[3]=-.001f/.65f;m.m[11]=-.066f/.65f;}      // key: T(-0.001,0,-0.066), S 0.65 -> pickup I
        else{m.m[5]=0;m.m[6]=-1;m.m[9]=1;m.m[10]=0;}              // dynamite: S .008 -> Rx(-90) S .01: M = Rx(+90)
        display=multiply(item,multiply(shift,m));
    }
    // R18 (user: Henri's key grip "gripping air"; 1191c: the thumb-index pinch
    // at key-local (0.02..0.05, 0, 0.143), past the bow end and off its plane).
    // The pickup-size key is shown on Henri's socket of the 0.65 hand key; the
    // scale pivot (the palm-frame origin) is far from the fingers, so the bow
    // misses them. On the physical hand in the authored key pose the bow grip
    // point (key-local z 0.10, the ring's middle; collision box 0.268 m) is put
    // at the pinch. The fingers are fixed to the root there (no feedback).
    // R37 U1 row 1 (user on 1421: "Held keys still lerp when moving my hand"): the pinch
    // was read on the PHYSICAL hand body (readNativeHandPoint), which trails the
    // controller, while the key and the hand are drawn on `hand` (the anchored tool
    // root, the display latch's reference): the bow sat off the drawn fingers by the
    // servo lag. The pinch is now taken in hand space and put on `hand` itself.
    if(kind==0&&onRoot) {
        unsigned tool=0;bool warming=false;Vec3 thumbLocal,indexLocal;
        if(nativeHandToolObservation130(token,side,tool,warming)&&!warming&&tool==puzzleToolForKind(0)&&
           readNativeHandLocalPoint(token,side,0,thumbLocal)&&readNativeHandLocalPoint(token,side,1,indexLocal)) {
            const Vec3 thumb=transform(hand,thumbLocal),index=transform(hand,indexLocal);
            const Vec3 pinch{(thumb.x+index.x)*.5f,(thumb.y+index.y)*.5f,(thumb.z+index.z)*.5f};
            const Vec3 bow=transform(display,Vec3{0,0,.10f});
            const Vec3 d=subtract(pinch,bow);
            if(finite(d)&&dot(d,d)<.12f*.12f){display.m[3]+=d.x;display.m[7]+=d.y;display.m[11]+=d.z;}
        }
    }
    if(!rigidMatrix(display))return 0;
    *pose=display;return frame.ticket;
}
// Batch D: the equipped native pocket watch (right item hand) on Henri's
// authored item socket of tool_stopwatch_idle, on the physical tool root when
// it is near the controller-derived hand (the K3b rule above).
uint64_t pocketWatchPose(uint64_t token,Matrix* pose) {
    if(!pose)return 0;*pose=identity();
    // R38 A1: in the hand that holds the watch. The watch is symmetric about its local
    // X (0.2%: crown, ring and button lie on x = 0), so X is reflected on the left.
    ControllerFrame frame;const unsigned side=itemSide(token);
    if(!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !rigidMatrix(frame.grip))return 0;
    const int clip=findAuthoredHandClip("tool_stopwatch_idle",1);
    const auto* points=nativeHandLandmarks[side];Matrix palm,socket,source;
    if(clip<0||!palmFrame(points[0],points[1],points[2],points[3],palm)||
       !authoredItemSocket(static_cast<unsigned>(clip),1,0,true,source)||
       !transferReflectedItemFrame(0,1,side,source,socket))return 0;
    Matrix hand=multiply(frame.grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    Matrix root;
    if(nativePhysicalToolsEnabled()&&readNativeToolRoot(token,side,static_cast<unsigned>(HandTool::PocketWatch),root)) {
        const Vec3 d{root.m[3]-hand.m[3],root.m[7]-hand.m[7],root.m[11]-hand.m[11]};
        if(dot(d,d)<=.35f*.35f)hand=root;
    }
    const Matrix item=multiply(hand,socket);
    if(!rigidMatrix(item))return 0;
    *pose=item;return frame.ticket;
}
// Batch D: generic body-slot draw/stow for slot 5 (left chest), 6 (right
// chest) and either hand. Bit 1 stow, 2 draw (BodySlotAction), 4 the hand
// able to act here has just entered (one Ready haptic is queued).
BodySlotGesture bodySlotGestures[bodySlotCount][2];
unsigned bodySlotReadyCount[bodySlotCount][2]{};
void clearBodySlotGestures(){for(auto& slot:bodySlotGestures)for(auto& g:slot)g.clear();}
unsigned bodySlotReason[bodySlotCount][2]{};float bodySlotDistance[bodySlotCount][2]{};Vec3 bodySlotPalm[bodySlotCount][2]{};
// R88l (audit: a palm inside ANY of the 7 body zones suppressed the lantern cord's grab volume, including the
// unused legacy zones 2 (left hip) and 3 (centre chest) and zones with nothing to draw): per zone and hand, the
// last script sample at which a draw or a stow there was eligible for that hand (the zone samplers below:
// body slots, gun holsters, the left shoulder's bag/stow/round/pickup/readied routes). The cord yields only to
// a zone eligible within the last 250 ms (several script updates at both rates).
struct ZoneEligible {uint64_t epoch=0,stamp=0;};
ZoneEligible zoneEligible[bodySlotCount][2];
static void noteZoneEligible(unsigned index,unsigned side,bool eligible){
    if(eligible&&index<bodySlotCount&&side<2&&lifecycle.epoch)zoneEligible[index][side]={lifecycle.epoch,GetTickCount64()};
}
static bool zoneEligibleRecently(unsigned index,unsigned side,uint64_t now){
    if(index>=bodySlotCount||side>1)return false;
    const auto& z=zoneEligible[index][side];
    return z.epoch&&z.epoch==lifecycle.epoch&&now>=z.stamp&&now-z.stamp<=250;
}
unsigned bodySlotAction(uint64_t token,unsigned index,unsigned side,bool holding,bool occupied,bool handFree) {
    if(index>=bodySlotCount||side>1)return 0;
    noteZoneEligible(index,side,token==lifecycle.epoch&&((holding&&!occupied)||(!holding&&occupied&&handFree)));   // R88l
    auto& gesture=bodySlotGestures[index][side];auto& reason=bodySlotReason[index][side];
    // Zone buzz route (shoulder_buzz.h): left chest 8, right chest 9.
    const unsigned route=index==5?8u:(index==6?9u:3u);
    ControllerFrame frame;Matrix slot;float radius=0;Vec3 palm;
    if(!interaction()||token!=lifecycle.epoch||!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame))
        {reason=1;gesture.clear();shoulderBuzz.publish(token,controllerGeneration,GetTickCount64(),side,route,0,false);return 0;}
    if(!bodySlots.read(token,lifecycle.world,controllerGeneration,index,GetTickCount64(),slot,radius))
        {reason=2;gesture.clear();shoulderBuzz.publish(token,controllerGeneration,GetTickCount64(),side,route,0,false);return 0;}
    palm={frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]};
    const unsigned zone=index==5?ZoneSlotLeftChest:(index==6?ZoneSlotRightChest:ZoneSourceCount);
    if(nativePhysicalToolsEnabled()&&!readNativeHandPoint(token,side,-1,palm))
        {reason=3;gesture.clear();noteZoneReady(side,zone,false);shoulderBuzz.publish(token,controllerGeneration,GetTickCount64(),side,route,0,false);return 0;}
    reason=4;bodySlotPalm[index][side]=palm;{const Vec3 d=subtract(palm,{slot.m[3],slot.m[7],slot.m[11]});bodySlotDistance[index][side]=std::sqrt(dot(d,d));}
    bool ready=false;
    BodySlotAction result;
    if(index==0) {
        const Vec3 wrist{frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]};
        radius/=gameplayMetric.unitsPerMetre;
        const Vec3 local=gameplayMetric.toPhysical(transform(inverseRigid(slot),wrist));
        const float score=holding?shoulderScore(local,radius,true):backpackRetrievalScore(local,radius);
        result=gesture.sampleInside(token,frame.ticket,GetTickCount64(),true,holding,occupied,handFree,
            frame.squeeze,std::isfinite(score),score<=1.f,&ready);
    } else {
        result=gesture.sample(token,frame.ticket,GetTickCount64(),true,holding,occupied,handFree,
            frame.squeeze,gameplayMetric.toPhysical(subtract(palm,{slot.m[3],slot.m[7],slot.m[11]})),{},radius/gameplayMetric.unitsPerMetre,&ready);
    }
    const auto action=static_cast<unsigned>(result);
    // R37 U3 row 20: a held item over its free chest slot is a deposit-ready zone (one release stows).
    noteZoneReady(side,zone,holding&&gesture.ready());
    if(ready)++bodySlotReadyCount[index][side];
    // SOMA FP (s26n.c 22155-22159): the faint continuous buzz while a release
    // (holding) or a squeeze (empty, item there) in this zone would act.
    shoulderBuzz.publish(token,controllerGeneration,GetTickCount64(),side,route,frame.ticket,gesture.ready());
    return action|(ready?4u:0u);
}
unsigned bodySlotReadyProbe(unsigned index,unsigned side){
    return allowed()&&index<bodySlotCount&&side<2?bodySlotReadyCount[index][side]:0;
}
// Read-only: last gesture outcome (1 no controller frame, 2 no slot, 3 no
// physical palm point, 4 sampled) and the palm-to-slot distance in metres.
unsigned bodySlotDiagnostic(unsigned index,unsigned side,float* distance,Vec3* palm){
    if(distance)*distance=-1;if(palm)*palm={};
    if(!allowed()||index>=bodySlotCount||side>1)return 0;
    if(distance)*distance=bodySlotDistance[index][side];
    if(palm)*palm=bodySlotPalm[index][side];
    return bodySlotReason[index][side];
}
// Batch H1: read-only observation of the hand's adopted tool (diagnostics and
// fixtures). It grants nothing and changes no hand state.
bool handToolProbe(uint64_t token,unsigned side,unsigned* tool,bool* warming){
    if(!tool||!warming)return false;*tool=0;*warming=false;
    return allowed()&&token==lifecycle.epoch&&side<2&&nativeHandToolObservation130(token,side,*tool,*warming);
}
// R38 A1: in the hand that holds the item (itemSide); Henri's hold mirrored on the left.
uint64_t throwablePose(uint64_t token,unsigned kind,Matrix* pose) {
    if(!pose)return 0;*pose=identity();ControllerFrame frame;Matrix hand;
    const unsigned side=itemSide(token);
    if(!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !controllerThrowablePoseForHand(kind,side,frame.grip,*pose,hand))return 0;
    if(nativePhysicalToolsEnabled()) {
        Matrix socket;
        if(!readNativeToolRoot(token,side,kind==2?10:kind+7,hand)||!throwableItemSocketForHand(kind,side,socket)) {*pose=identity();return 0;}
        *pose=multiply(hand,socket);
    }
    return frame.ticket;
}
bool grenadePinPose(uint64_t token,unsigned clip,float time,Matrix* pin,Matrix* ring) {
    if(!pin||!ring)return false;*pin=identity();*ring=identity();Matrix local[2];
    if(!allowed()||token!=lifecycle.epoch||!authoredGrenadePinPose(clip,time,local))return false;
    *pin=local[0];*ring=local[1];return true;
}
bool gasGrenadePinPose(uint64_t token,unsigned clip,float time,Matrix* pin,Matrix* ring) {
    if(!pin||!ring)return false;*pin=identity();*ring=identity();Matrix local[2];
    if(!allowed()||token!=lifecycle.epoch||!authoredGasGrenadePinPose(clip,time,local))return false;
    *pin=local[0];*ring=local[1];return true;
}
bool flareBonePose(uint64_t token,unsigned clip,float time,unsigned bone,Matrix* output) {
    if(!output)return false;*output=identity();
    return allowed()&&token==lifecycle.epoch&&authoredFlareBone(clip,time,bone,*output);
}
bool pinProgressPoseFor(unsigned kind,uint64_t token,float progress,Matrix* pin,Matrix* ring) {
    if(!pin||!ring)return false;*pin=identity();*ring=identity();Matrix local[2];
    if(!allowed()||token!=lifecycle.epoch||!GrenadePinMechanism::pose(progress,local,kind))return false;
    *pin=local[0];*ring=local[1];return true;
}
bool grenadePinProgressPose(uint64_t token,float progress,Matrix* pin,Matrix* ring){return pinProgressPoseFor(0,token,progress,pin,ring);}
bool gasGrenadePinProgressPose(uint64_t token,float progress,Matrix* pin,Matrix* ring){return pinProgressPoseFor(1,token,progress,pin,ring);}
bool pinDetachedFrameFor(unsigned kind,uint64_t token,const Matrix* parent,Matrix* output) {
    if(!output)return false;*output=identity();Matrix local[2],pin,ring;
    if(!interaction()||token!=lifecycle.epoch||!parent||!GrenadePinMechanism::pose(1.f,local,kind)||
       !grenadePinFrames(*parent,local,pin,ring))return false;
    *output=pin;return true;
}
bool grenadeDetachedFrame(uint64_t token,const Matrix* parent,Matrix* output){return pinDetachedFrameFor(0,token,parent,output);}
bool gasGrenadeDetachedFrame(uint64_t token,const Matrix* parent,Matrix* output){return pinDetachedFrameFor(1,token,parent,output);}
bool flareDetachedFrame(uint64_t token,const Matrix* parent,Matrix* output) {
    if(!output)return false;*output=identity();Matrix local[9];
    if(!interaction()||token!=lifecycle.epoch||!parent||!FlarePull::pose(1.f,local))return false;
    Matrix chain=*parent;
    for(unsigned i=0;i<9;++i)chain=multiply(chain,local[i]);
    return weaponSocketFrame(chain,*output);
}
// R37 U1 row 1: pins, the flare cord and their release frames are placed from the
// root the off hand was DRAWN on at the last render (the display latch's own
// reference), so the latched pin/cord display stays rigid with the drawn hand on
// every render. Before, the root was the physical hand body (trailing the
// controller) while the latch moved the display from the drawn root. The physical
// root remains the fallback when no drawn root is current.
// R37 U1 row 14: a pin ring / flare cap / bandage lid zone is on the item the right hand
// carries as a script display (placed from that hand's served root, latched to it): its
// zone is drawn with that hand. A physically held item (no script tool) stays a world zone.
// R38 A2: framed on the hand that carries the item (itemSide), as drawn.
static unsigned carriedItemZoneFrame(uint64_t token){
    const unsigned item=itemSide(token);
    return nativePhysicalToolsEnabled()&&scriptCarriedHandTool(static_cast<HandTool>(nativeHandToolKind(item)))&&
        !nativeHeldGripTicket(token,item)?GripZoneHandLeft+item:GripZoneWorld;
}
// R38 A2: the pin/cord hand is the work hand (the other hand than the item's).
static bool pinDisplayRoot(uint64_t token,bool cord,Matrix& hand){
    const unsigned work=itemWorkSide(token);
    if(readNativeLatchRoot(token,work,hand))return true;
    return cord?readNativePullRoot(token,work,hand):readNativeHandRoot(token,work,hand);
}
uint64_t flareCordHandFrame(uint64_t token,Matrix* output) {
    if(!output)return 0;*output=identity();ControllerFrame frame;Matrix hand;
    if(!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,itemWorkSide(token),GetTickCount64(),frame)||
       frame.squeeze<.28f||!(pinDisplayRoot(token,true,hand)||privatePinHandFrame(frame,hand)))return 0;
    *output=hand;return frame.ticket;
}
// Batch H3 (user, 2026-11-09): pins, the flare cord and caps are held with the
// grip (squeeze); the trigger is kept for using a held tool (lighter, guns).
uint64_t pinHandFrame(uint64_t token,Matrix* output) {
    if(!output)return 0;*output=identity();ControllerFrame frame;Matrix hand;
    if(!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,itemWorkSide(token),GetTickCount64(),frame)||
       frame.squeeze<.28f||!(pinDisplayRoot(token,false,hand)||privatePinHandFrame(frame,hand)))return 0;
    *output=hand;return frame.ticket;
}
uint64_t pinReleaseFrameFor(bool cord,uint64_t token,const Matrix* relative,Matrix* output) {
    if(!output)return 0;*output=identity();ControllerFrame frame;Matrix hand;
    if(!interaction()||token!=lifecycle.epoch||!relative||!rigidMatrix(*relative)||
       !controllers.read(token,lifecycle.world,controllerGeneration,itemWorkSide(token),GetTickCount64(),frame)||
       frame.squeeze>=.28f||!frame.motionValid||
       !(pinDisplayRoot(token,cord,hand)||privatePinHandFrame(frame,hand)))return 0;
    *output=multiply(hand,*relative);return frame.ticket;
}
uint64_t pinReleaseFrame(uint64_t token,const Matrix* relative,Matrix* output){return pinReleaseFrameFor(false,token,relative,output);}
uint64_t flareCordReleaseFrame(uint64_t token,const Matrix* relative,Matrix* output){return pinReleaseFrameFor(true,token,relative,output);}
bool pinReleaseMotion(uint64_t token,uint64_t ticket,const Vec3* point,Vec3* velocity,Vec3* angular) {
    if(!velocity||!angular)return false;*velocity={};*angular={};ControllerFrame frame;
    return point&&interaction()&&token==lifecycle.epoch&&
        controllers.read(token,lifecycle.world,controllerGeneration,itemWorkSide(token),GetTickCount64(),frame)&&
        frame.squeeze<.28f&&controllerPointMotion(frame,ticket,*point,*velocity,*angular);
}
// R38 A1: the release of the hand that holds the item.
uint64_t throwableRelease(uint64_t token,const EntityIdentity* owner,bool eligible,bool ready) {
    ControllerFrame frame;
    if(!interaction()||token!=lifecycle.epoch||!owner||
       !controllers.read(token,lifecycle.world,controllerGeneration,itemSide(token),GetTickCount64(),frame)) {
        throwableReleaseGesture.cancel();return 0;
    }
    return throwableReleaseGesture.sample(token,*owner,frame.ticket,GetTickCount64(),eligible,ready,frame.motionValid,frame.squeeze);
}
// R12 #10: the grip opened on a held throwable that was not ready (unpinned
// grenade). Reported once; the native owner decides on a drop. No action here.
bool throwableUnreadyRelease(uint64_t token) {
    return interaction()&&token==lifecycle.epoch&&throwableReleaseGesture.takeUnreadyRelease();
}
// Read-only troubleshooting of the last pin sample: 1 called, 2 input read,
// 4 eligible, 8 sample valid, 16 held; ring wire distance and grip value.
struct PinDiag {unsigned bits=0;float distance=-1,squeeze=-1;} pinDiag;
unsigned readPinDiag(float* distance,float* squeeze){
    if(distance)*distance=pinDiag.distance;if(squeeze)*squeeze=pinDiag.squeeze;return allowed()?pinDiag.bits:0;
}
unsigned pinActionFor(unsigned kind,uint64_t token,const EntityIdentity* owner,bool eligible,
    const Matrix* parent,float progress,float* updated) {
    if(!updated)return 0;*updated=progress;
    pinDiag={1,-1,-1};
    ControllerFrame left,right;Vec3 point;Matrix root;
    const auto now=GetTickCount64();
    // A pin already held keeps the mechanism hold grace across a host stall
    // (pin history 1106: one stale 119th-frame read dropped the grip); a new
    // grip still needs a current sample.
    const bool holding=pinInputState.valid&&pinInputState.mechanism.held();
    const auto readSide=[&](unsigned side,ControllerFrame& out){
        return controllers.read(token,lifecycle.world,controllerGeneration,side,now,out)||
            (holding&&controllers.readWithin(token,lifecycle.world,controllerGeneration,side,now,mechanismHoldGrace,out));};
    // R38 A2: `left` is the work (pin) hand, `right` the grenade hand.
    const unsigned work=itemWorkSide(token);
    if(kind>1||!interaction()||token!=lifecycle.epoch||!owner||!parent||
       !std::isfinite(progress)||progress<0||progress>1||
       !readSide(work,left)||!readSide(1-work,right)) {
        pinInputState.mechanism.cancelInput();pinInputState.contact.clear();return 0;
    }
    const bool rootOK=readNativePullRoot(token,work,root)||privatePinHandFrame(left,root);
    // R17: the palm and all five fingertips; the nearest inside the zone takes the pin.
    HandPoints hand;
    bool live=readNativeHandPoints(token,work,hand),bridged=false;
    const int latched=pinInputState.valid?pinInputState.mechanism.latched():-1;
    // A held pin follows the point that took it; while that point is missing
    // the live set cannot stand in for it.
    if(live&&latched>=0&&!hand.valid[latched])live=false;
    // Only while held and only while the live point is unavailable (the
    // hand body rebuild after the grip closes): root + captured offset.
    if(!live&&pinInputState.contact.active()&&rootOK&&
       pinInputState.contact.sample(token,controllerGeneration,*owner,now,root,point)){
        hand=HandPoints::single(latched>=0?latched:HandPoints::indexTip,point);bridged=true;
    }
    if(!live&&!bridged&&readPinInputPoint(point))hand=HandPoints::single(HandPoints::indexTip,point);
    else if(!live&&!bridged) {
        // The rebuild leaves neither fingertip nor root for a frame (pin 1107).
        // A held pin keeps its state without advancing; the gesture's own held
        // gap (500 ms) still ends it if the hand does not come back.
        if(holding&&pinInputState.epoch==token&&pinInputState.owner==*owner&&pinInputState.kind==kind&&
           std::fabs(pinInputState.progress-progress)<=.00001f){pinDiag.bits|=64;return 1;}
        pinInputState.mechanism.cancelInput();pinInputState.contact.clear();return 0;
    }
    pinDiag.bits|=2|(eligible?4u:0u)|(bridged?32u:0u);pinDiag.squeeze=left.squeeze;
    if(!pinInputState.valid||pinInputState.kind!=kind||pinInputState.epoch!=token||pinInputState.owner!=*owner||
       std::fabs(pinInputState.progress-progress)>.00001f) {
        pinInputState.contact.clear();
        if(!pinInputState.mechanism.restore(token,*owner,progress,kind))return 0;
        pinInputState.epoch=token;pinInputState.owner=*owner;pinInputState.progress=progress;pinInputState.kind=kind;pinInputState.valid=true;
    }
    pinInputState.mechanism.zoneFrame=carriedItemZoneFrame(token);   // R37 U1 row 14
    const auto result=pinInputState.mechanism.sample(token,*owner,left.ticket,now,eligible,left.squeeze,hand,*parent);
    pinDiag.distance=pinInputState.mechanism.lastContact;
    if(result.valid)pinDiag.bits|=8|(result.gesture.held?16u:0u);
    if(!result.valid||!result.gesture.held)pinInputState.contact.clear();
    // Refresh the offset of the holding point from every live sample so a
    // bridge starts current.
    else if(live&&rootOK)pinInputState.contact.acquire(token,controllerGeneration,*owner,now,root,result.point);
    if(!result.valid)return 0;
    *updated=result.gesture.distance/(pinShaftLength(kind)+.002f);
    pinInputState.progress=*updated;
    return (result.gesture.held?1u:0u)|(result.gesture.event?2u:0u);
}
unsigned grenadePinAction(uint64_t token,const EntityIdentity* owner,bool eligible,const Matrix* parent,float progress,float* updated){
    return pinActionFor(0,token,owner,eligible,parent,progress,updated);
}
unsigned gasGrenadePinAction(uint64_t token,const EntityIdentity* owner,bool eligible,const Matrix* parent,float progress,float* updated){
    return pinActionFor(1,token,owner,eligible,parent,progress,updated);
}
// Read-only troubleshooting of the last flare cord sample: 1 called, 2 input
// read, 4 eligible, 8 physical root, 16 anchored, 32 anchored to the tracked
// grip, 64 held without a point (not advanced), 128 held.
unsigned flareDiagBits=0;
unsigned readFlareDiag(){return allowed()?flareDiagBits:0;}
// R88l: the flare hand's hold threshold for the ignition handoff (equipment_release.hps holds at >= 0.28).
constexpr float flareHoldSqueeze=.28f;
unsigned flarePullAction(uint64_t token,const EntityIdentity* owner,bool eligible,const Matrix* placement,float progress,float* updated){
    // A handoff belongs to this invocation's event, never a previous update.
    flareInputState.handoff.cancel();
    if(!updated)return 0;*updated=progress;
    flareDiagBits=1;
    ControllerFrame left,right;Vec3 point;const auto now=GetTickCount64();
    // As the grenade pin (1107): a cord already held keeps the mechanism hold
    // grace across a stale sample (the grip closing rebuilds the hand body);
    // a new grip still needs a current sample.
    const bool holding=flareInputState.valid&&flareInputState.mechanism.snapshot().held;
    const auto readSide=[&](unsigned side,ControllerFrame& out){
        return controllers.read(token,lifecycle.world,controllerGeneration,side,now,out)||
            (holding&&controllers.readWithin(token,lifecycle.world,controllerGeneration,side,now,mechanismHoldGrace,out));};
    // R38 A2: `left` is the work (cap) hand, `right` the flare hand.
    const unsigned work=itemWorkSide(token);
    if(!interaction()||token!=lifecycle.epoch||!owner||!placement||!rigidMatrix(*placement)||
       !std::isfinite(progress)||progress<0||progress>1||!readSide(work,left)||!readSide(1-work,right)){
          flareInputState.mechanism.cancelInput();flareInputState.contact.clear();flareInputState.trackedAnchor=false;clearNativeFlareContact();return 0;
    }
    flareDiagBits|=2|(eligible?4u:0u);
    if(!flareInputState.valid||flareInputState.epoch!=token||flareInputState.owner!=*owner||
       std::fabs(flareInputState.progress-progress)>.00001f){
        if(!flareInputState.mechanism.restore(token,*owner,progress))return 0;
        flareInputState.mechanism.setHeldGap(mechanismHoldGrace);
        flareInputState.contact.clear();flareInputState.trackedAnchor=false;flareInputState.handLocked=false;
        flareInputState.epoch=token;flareInputState.owner=*owner;flareInputState.valid=true;
    }
    Matrix root;const bool physical=readNativePullRoot(token,work,root);
    if(physical)flareDiagBits|=8;
    const bool anchored=flareInputState.contact.active();
    // Once held, the cord follows the tracked grip plus the fingertip offset
    // captured at the grip. Not the physical hand root: before the grip the
    // plug's contact proxy holds the physical hand off the plug while the
    // controller is further in; the accepted grip removes the proxy and the
    // physical hand settles back onto the controller (flare history 1113a:
    // the anchored root moved ~11 cm with the controller still, read as a
    // sideways pull and cancelled). The pull is the player's hand motion.
    Matrix anchorRoot=left.grip;const bool rootOK=rigidMatrix(anchorRoot);
    bool located=false;
    // R17: before the grip, the palm and all five fingertips; the nearest inside
    // the zone takes the cap. Once held, the anchored point that took it.
    HandPoints hand;
    if(anchored){
        if(rootOK&&flareInputState.contact.sample(token,controllerGeneration,*owner,now,anchorRoot,point)){
            const int latched=flareInputState.mechanism.latched();
            hand=HandPoints::single(latched>=0?latched:HandPoints::indexTip,point);located=true;
        }
        flareDiagBits|=16|(flareInputState.trackedAnchor?32u:0u);
        if(!located&&holding&&flareInputState.mechanism.snapshot().held){
            // The rebuild can leave no root for a frame: keep the hold without
            // advancing; the gesture's own held gap still ends a lost hand.
            if(!rootOK&&flareInputState.contact.active()){flareDiagBits|=64|128;flareInputState.stamp=now;return 1;}
        }
    }
    else if(readNativeHandPoints(token,work,hand))located=true;
    else if(readPinInputPoint(point)){hand=HandPoints::single(HandPoints::indexTip,point);located=true;}
      if(!located){flareInputState.mechanism.cancelInput();flareInputState.contact.clear();flareInputState.trackedAnchor=false;clearNativeFlareContact();return 0;}
    flareInputState.mechanism.zoneFrame=carriedItemZoneFrame(token);   // R37 U1 row 14
    const auto result=flareInputState.mechanism.sample(token,*owner,left.ticket,now,eligible,left.squeeze,hand,*placement);
      if(!result.valid){clearNativeFlareContact();return 0;}
    flareInputState.stamp=now;
    if(result.gesture.held)flareDiagBits|=128;
    if(result.gesture.held&&!anchored&&rigidMatrix(left.grip)){
        flareInputState.trackedAnchor=true;
        flareInputState.contact.acquire(token,controllerGeneration,*owner,now,left.grip,result.point);
    }
    // R88u troubleshooting (log 11320: the flare cord stopped mid-pull, no line said why): a held cord that ends
    // without extraction, with the gesture's reason (1 per-sample jump, 3 back past the exit plane; 2 sideways is the
    // rigid grenade rule, no longer used by the flexible cord) and the cord hand's grip. Bounded.
    if(anchored&&!result.gesture.held&&!result.gesture.extracted){
        static unsigned reports=0;
        if(reports<24&&log){++reports;
            log("BunkerVR flare cord lost: side=%u reason=%u progress=%.3f squeeze=%.2f eligible=%d",
                work,flareInputState.mechanism.lastCancel(),result.gesture.distance/flareExtractionTravel(),left.squeeze,int(eligible));}
    }
    if(!result.gesture.held){flareInputState.contact.clear();flareInputState.trackedAnchor=false;flareInputState.handLocked=false;}
    *updated=result.gesture.distance/flareExtractionTravel();flareInputState.progress=*updated;
      Matrix idle[9],world[9];
      if(flareIdleFrames(*placement,idle,world)) {
          Matrix plug=world[8];
          for(unsigned row=0;row<3;++row)plug.m[row*4+3]-=world[0].m[row*4+1]*result.gesture.distance;
          // R29: the hand that holds the cap is drawn on the moving cap (its relation at
          // the grip kept), so hand and cap travel together along the pull axis.
          if(result.gesture.held&&rigidMatrix(plug)){
              if(!flareInputState.handLocked&&physical&&rigidMatrix(root)){
                  flareInputState.handInPlug=multiply(inverseRigid(plug),root);flareInputState.handLocked=true;
              }
              if(flareInputState.handLocked){
                  const Matrix shown=multiply(plug,flareInputState.handInPlug);
                  if(rigidMatrix(shown))setNativeHandDisplayRoot(token,work,shown);
              }
          }
          // The accepted grip owns the moving plug. As with held props, it
          // must not fight its own hand or prevent the authored pose handoff.
          updateNativeFlareContactFor(token,*owner,plug,eligible&&!result.gesture.held&&!result.gesture.event,work);
      } else clearNativeFlareContact();
    // R88l (audit: a full cord pull with the flare held at a partial squeeze (0.28-0.55) was refused and the pull
    // lost): the flare hand only has to still HOLD the flare, the equipped-item hold threshold
    // (equipment_release.hps: released below 0.28), not a 0.55 press.
    if(result.gesture.event&&eligible&&right.squeeze>=flareHoldSqueeze)
        flareInputState.handoff.issue(token,controllerGeneration,*owner,left.ticket,right.ticket,GetTickCount64());
    return (result.gesture.held?1u:0u)|(result.gesture.event?2u:0u);
}
bool readHealthLidInput(uint64_t token,const EntityIdentity* owner,const Matrix* placement,
    float progress,ControllerFrame& left,ControllerFrame& right,Matrix& root,HandPoints& hand) {
    // R38 A2: `left` is the work (lid) hand, `right` the tin hand.
    Matrix expected;const auto now=GetTickCount64();hand={};
    const unsigned work=itemWorkSide(token);
    if(!interaction()||token!=lifecycle.epoch||!owner||!placement||!rigidMatrix(*placement)||
       !std::isfinite(progress)||progress<0||progress>1||nativeHeldGripTicket(token,work)||
       !healthPose(token,0,&expected)||
       !controllers.read(token,lifecycle.world,controllerGeneration,work,now,left)||
       !controllers.read(token,lifecycle.world,controllerGeneration,1-work,now,right))return false;
    for(unsigned i=0;i<16;++i)if(std::fabs(expected.m[i]-placement->m[i])>.0001f)return false;
    if(!healthLidInputState.valid||healthLidInputState.epoch!=token||healthLidInputState.owner!=*owner||
       healthLidInputState.progress!=progress) {
        healthLidPermission.cancel();healthLidInputState.contact.clear();
        if(!healthLidInputState.mechanism.restore(token,*owner,progress))return false;
        healthLidInputState.epoch=token;healthLidInputState.owner=*owner;
        healthLidInputState.progress=progress;healthLidInputState.valid=true;
    }
    if(!(readNativePullRoot(token,work,root)||privatePinHandFrame(left,root)))return false;
    // R17: once held, the anchored point that took the lid; before, the palm
    // and all five fingertips (the nearest inside the zone takes it).
    Vec3 point;
    if(healthLidInputState.contact.active()){
        if(!healthLidInputState.contact.sample(token,controllerGeneration,*owner,now,root,point))return false;
        const int latched=healthLidInputState.mechanism.latched();
        hand=HandPoints::single(latched>=0?latched:HandPoints::indexTip,point);return true;
    }
    if(readNativeHandPoints(token,work,hand))return true;
    if(!readPinInputPoint(point))return false;
    hand=HandPoints::single(HandPoints::indexTip,point);return true;
}
void cancelHealthLidInput() {
    healthLidPermission.cancel();healthLidInputState.mechanism.cancelInput();healthLidInputState.contact.clear();
    healthLidInputState.stamp=0;
}
uint64_t prepareHealthLid(uint64_t token,const EntityIdentity* owner,bool eligible,const Matrix* placement,float progress) {
    healthLidPermission.cancel();
    ControllerFrame left,right;Matrix root;HandPoints hand;
    if(!eligible||!readHealthLidInput(token,owner,placement,progress,left,right,root,hand)){
        cancelHealthLidInput();return 0;
    }
    auto preview=healthLidInputState.mechanism;
    const auto now=GetTickCount64();
    // Batch H3 (user, 2026-11-09): the cap is taken with the grip (squeeze), as
    // the brief says, not the grenade-pin trigger pinch this mechanism started from.
    const auto proposed=preview.sample(token,controllerGeneration,*owner,left.ticket,now,true,left.squeeze,hand,*placement);
    if(!proposed.valid||healthLidInputState.mechanism.snapshot().held||!proposed.gesture.held)return 0;
    return healthLidPermission.issue(token,controllerGeneration,*owner,left.ticket,right.ticket,now,progress);
}
// Read-only (automated histories): the idle pin ring centre and the pull axis
// in world space from the live pin parent frame, as GrenadePinMechanism uses.
bool grenadeRingProbe(uint64_t token,const Matrix* parent,unsigned kind,Vec3* centre,Vec3* axis,Vec3* hook) {
    if(!centre||!axis||!hook)return false;*centre={};*axis={};*hook={};
    Matrix idle[2],pin,ring;
    if(!allowed()||token!=lifecycle.epoch||!parent||kind>1||
       // The bone parent carries the native .01 mesh scale; grenadePinFrames
       // normalises it exactly as the live mechanism and detach paths do.
       !pinProfilePose(kind,0,0,idle)||!grenadePinFrames(*parent,idle,pin,ring))return false;
    *centre=transform(ring,pinRingCentre(kind));*axis={pin.m[0],pin.m[4],pin.m[8]};
    if(hook) {
        // The ring wire point furthest along the pull, where a hooked finger
        // bears (the hole centre itself is ~13 mm from the wire).
        const Vec3* v=kind==1?gasGrenadeRingVertices:grenadeRingVertices;
        const size_t n=kind==1?std::size(gasGrenadeRingVertices):std::size(grenadeRingVertices);
        float best=-1e9f;
        for(size_t i=0;i<n;++i){const Vec3 w=transform(ring,v[i]);const float along=dot(subtract(w,*centre),*axis);
            if(along>best){best=along;*hook=w;}}
        if(!finite(*hook))return false;
    }
    return finite(*centre)&&finite(*axis);
}
// Batch H3 diagnostics (read-only): the last lid sample: 1 input read, 2 touching,
// 4 gesture held; the nearest lid-surface distance and the pinch value.
struct HealthLidDiag {unsigned bits=0;float distance=-1,pinch=-1;} healthLidDiag;
unsigned readHealthLidDiag(float* distance,float* pinch){
    if(distance)*distance=healthLidDiag.distance;if(pinch)*pinch=healthLidDiag.pinch;return allowed()?healthLidDiag.bits:0;
}
unsigned healthLidAction(uint64_t token,const EntityIdentity* owner,bool eligible,
    const Matrix* placement,float progress,uint64_t grant,bool permitted,float* updated) {
    if(!updated)return 0;*updated=progress;
    ControllerFrame left,right;Matrix root;HandPoints hand;
    if(!readHealthLidInput(token,owner,placement,progress,left,right,root,hand)){
        healthLidDiag={0,-1,-1};cancelHealthLidInput();return 0;
    }
    const auto now=GetTickCount64();
    auto preview=healthLidInputState.mechanism;
    const auto proposed=preview.sample(token,controllerGeneration,*owner,left.ticket,now,eligible,left.squeeze,hand,*placement);
    const bool begins=proposed.valid&&!healthLidInputState.mechanism.snapshot().held&&proposed.gesture.held;
    const bool authorized=!begins||healthLidPermission.consume(grant,token,controllerGeneration,*owner,
        left.ticket,right.ticket,now,progress,permitted);
    healthLidPermission.cancel();
    const bool anchored=healthLidInputState.contact.active();
    healthLidInputState.mechanism.zoneFrame=carriedItemZoneFrame(token);   // R37 U1 row 14
    const auto result=healthLidInputState.mechanism.sample(token,controllerGeneration,*owner,left.ticket,now,
        eligible&&authorized,left.squeeze,hand,*placement);
    healthLidDiag={1u|(result.touching?2u:0u)|(result.gesture.held?4u:0u),result.distance,left.squeeze};
    if(!result.valid){cancelHealthLidInput();return 0;}
    if(result.gesture.held&&!anchored)
        healthLidInputState.contact.acquire(token,controllerGeneration,*owner,now,root,result.point);
    if(!result.gesture.held)healthLidInputState.contact.clear();
    healthLidInputState.stamp=now;
    healthLidInputState.generation=controllerGeneration;
    *updated=result.gesture.distance/healthLidExtractionTravel;healthLidInputState.progress=*updated;
    return (result.gesture.held?1u:0u)|(result.gesture.event?2u:0u)|(result.gesture.extracted?4u:0u);
}
uint64_t transferFlareBody(uint64_t token,const EntityIdentity* source,bool permitted,void* world,void* body,void* owner){
    // R38 A2: the burning flare goes to the hand that held the unlit flare (`right`);
    // `left` is the cap hand.
    const unsigned item=itemSide(token);
    ControllerFrame left,right;
    if(!interaction()||token!=lifecycle.epoch||!source||!permitted||
       !controllers.read(token,lifecycle.world,controllerGeneration,1-item,GetTickCount64(),left)||
       !controllers.read(token,lifecycle.world,controllerGeneration,item,GetTickCount64(),right)){
        flareInputState.handoff.cancel();return 0;
    }
    // Consume before touching native ownership: a failed physical acquisition
    // must not turn the completed pull into a reusable creation permission.
    // Bounded troubleshooting (R13 #9: a world-grabbed flare's completed pull
    // did not ignite): which acquisition step refused.
    static unsigned refusals=0;
    const auto refuse=[&](const char* step){
        if(refusals<12){++refusals;log("Flare transfer refused: step=%s rightSqueeze=%.2f valid=%d progress=%.4f heldRight=%llu",
            step,right.squeeze,flareInputState.valid,flareInputState.progress,
            static_cast<unsigned long long>(nativeHeldGripTicket(token,item)));}
        return uint64_t{0};
    };
    if(!flareInputState.handoff.consume(token,controllerGeneration,*source,right.ticket,GetTickCount64(),
        right.squeeze>=flareHoldSqueeze&&flareInputState.valid&&flareInputState.epoch==token&&   // R88l: hold threshold
        flareInputState.owner==*source&&flareInputState.progress==1.f))return refuse("handoff");
    const auto acquired=transferNativeInventoryBody(token,controllerGeneration,item,world,body,owner);
    if(!acquired)return refuse("transfer");
    EntityIdentity burning;
    if(!nativeHeldEntityIdentity(token,item,burning)||
       !throwableReleaseGesture.adoptHeld(token,burning,right.ticket,GetTickCount64())||
       !burningFlareRelease.adopt(token,controllerGeneration,burning,item,right.ticket,GetTickCount64())){
        releaseNativeHeldGrip(token,item);return refuse("adopt");
    }
    return acquired;
}
bool flarePullHeld(uint64_t token,const EntityIdentity* owner) {
    ControllerFrame left;const auto now=GetTickCount64();
    return owner&&interaction()&&token==lifecycle.epoch&&flareInputState.valid&&
        flareInputState.epoch==token&&flareInputState.owner==*owner&&
        now>=flareInputState.stamp&&now-flareInputState.stamp<=100&&
        flareInputState.mechanism.snapshot().held&&
        controllers.read(token,lifecycle.world,controllerGeneration,itemWorkSide(token),now,left)&&left.squeeze>=.28f;
}
bool flareProgressBonePose(uint64_t token,float progress,unsigned bone,Matrix* output){
    if(!output)return false;*output=identity();Matrix local[9];
    if(!allowed()||token!=lifecycle.epoch||bone>=9||!FlarePull::pose(progress,local))return false;
    *output=local[bone];return true;
}
void weaponFeedback(uint64_t token,unsigned side,unsigned cue) {
    ControllerFrame frame;
    if(!allowed()||token!=lifecycle.epoch||side>=2||cue<1||cue>3)return;
    // Script callers issue Confirm/Strong after native acceptance. A callback
    // can open a pausing hint and retire controller snapshots synchronously.
    if(cue==1&&(!interaction()||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)))return;
    queueScriptHaptic(token,controllerGeneration,side,static_cast<HapticCue>(cue));
}
bool bodySlot(uint64_t token,unsigned index,Matrix* pose,float* radius) {
    if(!pose||!radius)return false;
    *pose=identity();*radius=0;
    return interaction()&&token==lifecycle.epoch&&bodySlots.read(token,lifecycle.world,controllerGeneration,index,GetTickCount64(),*pose,*radius);
}
bool configureBodySlot(unsigned index,const Vec3* position,float radius) {
    return allowed()&&position&&bodySlots.configure(index,*position,radius);
}
// R38 A3 "Left-handed" VR setting (vr_settings_menu BunkerVRApplyPreferences): every body
// zone mirrored left/right (body_slots.h). Logged once per change.
bool configureLeftHanded(bool on){
    if(!allowed())return false;
    if(bodySlots.mirrored()!=on){
        bodySlots.setMirrored(on);
        clearBackpackReach(false);
        static unsigned reports=0;if(reports++<16)log("Left-handed body zones: %d",on);
    }
    return true;
}
bool leftHandedZones(){return allowed()&&bodySlots.mirrored();}
struct MenuHipSample {uint64_t request=0,stamp=0;bool left=false;Vec3 offset{};} menuHip;
HolsterConfirm setupConfirm;
uint64_t setupPulseAt=0;
bool setupPulseSent=false;
unsigned setupPulseSide=0;
bool confirmSetupHip(bool tracked,int signal,const Vec3* at){
    const auto now=GetTickCount64();
    if(!setupConfirm.update(now,signal,tracked&&allowed()&&inputMode.motion()?at:nullptr))return false;
    setupPulseAt=now;setupPulseSent=false;setupPulseSide=bodySlots.mirrored()?0:1;
    return true;
}
bool readSetupHip(Vec3* offset,int* signal){
    if(!signal)return false;
    *signal=-1;
    if(!allowed()||!offset||!inputMode.motion())return false;
    const auto now=GetTickCount64();
    menuHip.request=now;
    if(!menuHip.stamp||now-menuHip.stamp>100||menuHip.left!=bodySlots.mirrored())return false;
    *signal=digitalBindings.signal(DigitalBindings::Primary);
    *offset=menuHip.offset;return true;
}
// R18 (user 2026-11-12): revolver holster presets for seated and standing play,
// set by positioning the holster-side hand and pressing Jump / Confirm. The menu
// starts a placement; in game the hip slot (4) follows the right controller (the
// point a held gun's holster test uses), so the holster hologram and the stored
// revolver visual move with it. Confirm saves; Back restores the previous spot. A map
// change or 30 s without a choice cancels. The script persists a saved offset.
struct HolsterPlacement {
    bool active=false,cancelArmed=false,positioned=false;
    HolsterConfirm confirm;
    uint64_t epoch=0,started=0;
    Vec3 previous{},current{};
    unsigned outcome=0;   // 0 none, 1 saved, 2 cancelled (B), 3 cancelled (map change/timeout)
} holsterPlacement;
bool beginHolsterPlacement(uint64_t token) {
    if(!allowed()||token!=lifecycle.epoch)return false;
    holsterPlacement={};
    holsterPlacement.active=true;holsterPlacement.epoch=token;holsterPlacement.started=GetTickCount64();
    holsterPlacement.previous=holsterPlacement.current=bodySlots.offset(4);
    return true;
}
bool holsterPlacementActive(){return allowed()&&holsterPlacement.active;}
// The tracked hand is where a press would save (HolsterConfirm::eligible).
// Drives the placement prompt's "lower your hand" text; never the outcome.
bool holsterPlacementEligible(){
    return allowed()&&holsterPlacement.active&&holsterPlacement.positioned&&
        HolsterConfirm::eligible(&holsterPlacement.current);
}
// R87: the prompt state the drawn text uses (0 none, 1 save, 2 away, 3 untracked).
unsigned holsterPlacementPrompt(){
    if(!allowed())return 0;
    return static_cast<unsigned>(holsterPrompt(holsterPlacement.active,holsterPlacement.positioned,holsterPlacement.current));
}
// Restores the previous spot unless saved; reports the outcome once.
void finishHolsterPlacement(unsigned outcome){
    auto& p=holsterPlacement;
    if(!p.active)return;
    if(outcome!=1){bodySlots.adjust(4,p.previous);p.current=p.previous;}
    p.active=false;p.outcome=outcome;
}
// R87 (bug hunt #3): a depart (map leave, death, title) ends a running placement at
// once, as a map change (outcome 3), instead of leaving it active until a later map's
// first step; the title and dead states never show a live placement.
void cancelHolsterPlacementOnDepart(){
    if(!holsterPlacement.active)return;
    finishHolsterPlacement(3);
    static unsigned reports=0;
    if(reports<16){++reports;log("Holster placement cancelled by lifecycle depart (previous spot restored)");}
}
// Read-only: a body slot's current head-frame offset (placement histories, troubleshooting).
bool bodySlotOffset(unsigned index,Vec3* offset){
    if(!offset||index>=bodySlotCount)return false;*offset=bodySlots.offset(index);return allowed();
}
// Reports a finished placement once (1 saved, 2/3 cancelled); 0 otherwise.
unsigned holsterPlacementOutcome(Vec3* offset) {
    if(!offset)return 0;*offset={};
    if(!allowed()||holsterPlacement.active||!holsterPlacement.outcome)return 0;
    const unsigned outcome=holsterPlacement.outcome;holsterPlacement.outcome=0;
    *offset=holsterPlacement.current;return outcome;
}
bool privatePlacementCancel=false;
bool privatePlacementConfirm=false;
int placementConfirmSignal=-1;
bool placementCancelDown=false;
bool physicalSourceSessionActive();
bool privateHolsterPlacementButton(unsigned button,bool down){
    if(button>1||!physicalSourceSessionActive())return false;
    if(button==0)privatePlacementConfirm=down;else privatePlacementCancel=down;
    return true;
}
bool stepHolsterPlacement(uint64_t now,int confirmSignal,bool cancelDown,const Matrix* rightGrip) {
    auto& p=holsterPlacement;
    if(!p.active)return false;
    const auto finish=[](unsigned outcome){finishHolsterPlacement(outcome);};
    if(p.epoch!=lifecycle.epoch){finish(3);return false;}
    // Started from the pause menu: it waits for gameplay. Menu presses never
    // count (the buttons re-arm on release), and the 30 s run from the resume.
    // R87 (bug hunt #1): likewise without world interaction (cinematic, before the
    // gameplay handoff, non-stereo), where neither the prompt nor the ghost can show.
    if(holsterPlacementWaits(lifecycle.pause!=0,lifecycle.inventory!=0,interaction())){
        p.confirm.reset();p.cancelArmed=false;p.started=now;p.positioned=false;return false;}
    if(now<p.started||now-p.started>30000){finish(3);return false;}
    if(!cancelDown)p.cancelArmed=true;else if(p.cancelArmed){finish(2);return true;}
    bool positioned=false;
    if(rightGrip&&rigidMatrix(*rightGrip)){
        Vec3 local;
        // R38 A3 Left-handed: the hip hand's controller (the caller passes it) places the
        // mirrored hip; the offset is stored in the logical right-handed layout.
        if(bodySlots.toLocal(lifecycle.epoch,lifecycle.world,controllerGeneration,now,
               {rightGrip->m[3],rightGrip->m[7],rightGrip->m[11]},local)){
            local=bodySlots.logicalOffset(local);
            if(bodySlots.adjust(4,local)){p.current=local;positioned=true;}
        }
    }
    p.positioned=positioned;
    if(p.confirm.update(now,confirmSignal,positioned?&p.current:nullptr))finish(1);
    return true;
}
// Called once per script update (vr_settings_menu BunkerVRUpdateHolsterPlacement).
// The right controller through the ordinary controller read; A/B from the
// sampler's real buttons or, in private histories only, the synthetic ones.
bool stepHolsterPlacementScript(uint64_t token){
    if(!allowed()||token!=lifecycle.epoch)return false;
    const bool fixture=physicalSourceSessionActive();
    if(!fixture)privatePlacementCancel=privatePlacementConfirm=false;
    ControllerFrame right;
    // R38 A3: the revolver hip's hand (left with the Left-handed setting).
    const bool tracked=controllers.read(token,lifecycle.world,controllerGeneration,bodySlots.mirrored()?0:1,GetTickCount64(),right);
    return stepHolsterPlacement(GetTickCount64(),fixture?int(privatePlacementConfirm):placementConfirmSignal,
        placementCancelDown||privatePlacementCancel,tracked?&right.grip:nullptr);
}
bool adoptRoundShoulder(uint64_t epoch,unsigned side,const EntityIdentity* owner) {
    if(side>=2||!owner||!interaction()||epoch!=lifecycle.epoch)return false;
    const unsigned tool=nativeInventoryHandTool(epoch,side,controllerGeneration);
    EntityIdentity actual;OwnedControllerPose frame;
    const auto held=nativeHeldGripTicket(epoch,side);
    // R29 (user on 1327: a picked-up ejected round could not be stored back): a world
    // round adopted by this hand is stowable while its authored pinch still forms (the
    // native recovery hold of this owner), not only once the pinch is complete.
    const bool recovering=!tool&&nativeRecoveredRoundGripInput(epoch,side,nativePhysicalHandTicket(epoch,side));
    if((tool!=3&&tool!=4&&!recovering)||!held||!nativeHeldEntityIdentity(epoch,side,actual)||actual!=*owner||
       !controllers.readOwnedPose(epoch,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame))return false;
    auto& state=roundShoulders[side];
    if(state.epoch!=epoch||state.world!=lifecycle.world||state.input!=controllerGeneration||
       state.held!=held||state.owner!=*owner)state={};
    if(!state.gesture.adoptHeld(epoch,frame.ticket,GetTickCount64(),side,
        {owner->bucket(),owner->words[1],owner->words[2]},frame.squeeze))return false;
    state.epoch=epoch;state.world=lifecycle.world;state.input=controllerGeneration;
    state.held=held;state.owner=*owner;return true;
}
bool bagMouthHand(unsigned side,const Vec3& point);
unsigned roundShoulderAction(uint64_t epoch,unsigned side,uint64_t held,const EntityIdentity* owner,
    bool permitted,const Matrix* actualRound) {
    if(side>=2)return 0;
    noteZoneEligible(0,side,permitted&&epoch==lifecycle.epoch);   // R88l: left shoulder
    auto& state=roundShoulders[side];OwnedControllerPose frame;Matrix slot;float radius=0;
    const auto currentHeld=nativeHeldGripTicket(epoch,side);
    if(held&&currentHeld==held&&owner&&actualRound&&rigidMatrix(*actualRound)&&interaction()&&epoch==lifecycle.epoch)
        adoptRoundShoulder(epoch,side,owner); // Revalidate the actual owned source, never a new acquisition.
    if(!held||held!=state.held||(currentHeld&&currentHeld!=held)||
       !owner||!actualRound||!rigidMatrix(*actualRound)||!interaction()||epoch!=lifecycle.epoch||
       state.epoch!=epoch||state.world!=lifecycle.world||state.input!=controllerGeneration||
       state.owner!=*owner||!controllers.readReleasePose(epoch,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !bodySlots.read(epoch,lifecycle.world,controllerGeneration,0,GetTickCount64(),slot,radius)) {
        state={};shoulderBuzz.publish(epoch,controllerGeneration,GetTickCount64(),side,1,0,false);return 0;
    }
    // SOMA FW: every deposit test samples the tracked wrist/grip root, never
    // the held item's origin (which depends on where the item was gripped;
    // 1078 headset defect #4). The actual round frame above still proves the
    // owned source.
    const Vec3 wrist{frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]};
    radius/=gameplayMetric.unitsPerMetre;
    const Vec3 local=bagMouthHand(side,wrist)?Vec3{}:gameplayMetric.toPhysical(transform(inverseRigid(slot),wrist));
    const auto action=state.gesture.sample(epoch,frame.ticket,GetTickCount64(),side,
        {owner->bucket(),owner->words[1],owner->words[2]},true,permitted,false,frame.squeeze,local,radius);
    shoulderBuzz.publish(epoch,controllerGeneration,GetTickCount64(),side,1,frame.ticket,state.gesture.depositReady());
    noteZoneReady(side,ZoneRoundShoulder,state.gesture.depositReady());   // R37 U3 row 20
    if(frame.squeeze<.28f)state={}; // Any release ends this source continuity.
    return action;
}
unsigned worldPickupShoulder(uint64_t epoch,unsigned side,uint64_t held,const EntityIdentity* owner,
    bool permitted,const Matrix* actual) {
    if(side>=2)return 0;
    noteZoneEligible(0,side,permitted&&epoch==lifecycle.epoch);   // R88l: left shoulder
    auto& state=pickupShoulders[side];OwnedControllerPose frame;Matrix slot;float radius=0;
    const auto currentHeld=nativeHeldGripTicket(epoch,side);EntityIdentity currentOwner;
    const auto now=GetTickCount64();
    if(!owner||!held||!actual||!rigidMatrix(*actual)||!interaction()||epoch!=lifecycle.epoch||
       !controllers.readReleasePose(epoch,lifecycle.world,controllerGeneration,side,now,frame)||   // R87 S1
       !bodySlots.read(epoch,lifecycle.world,controllerGeneration,0,now,slot,radius)||
       (currentHeld&&currentHeld!=held)) {
        state={};shoulderBuzz.publish(epoch,controllerGeneration,now,side,4,0,false);return 0;
    }
    if(currentHeld==held&&nativeHeldEntityIdentity(epoch,side,currentOwner)&&currentOwner==*owner) {
        if(state.epoch!=epoch||state.world!=lifecycle.world||state.input!=controllerGeneration||
           state.held!=held||state.owner!=*owner)state={};
        // Adoption never creates readiness on release; it requires the actual
        // existing held identity and a still-squeezed controller.
        state.gesture.adoptHeld(epoch,frame.ticket,now,side,
            {owner->bucket(),owner->words[1],owner->words[2]},frame.squeeze);
        state.epoch=epoch;state.world=lifecycle.world;state.input=controllerGeneration;
        state.held=held;state.owner=*owner;
    }
    if(state.epoch!=epoch||state.world!=lifecycle.world||state.input!=controllerGeneration||
       state.held!=held||state.owner!=*owner){state={};return 0;}
    // SOMA FW: the tracked wrist/grip root, not the carried body's origin.
    const Vec3 wrist{frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]};
    radius/=gameplayMetric.unitsPerMetre;
    const auto local=bagMouthHand(side,wrist)?Vec3{}:gameplayMetric.toPhysical(transform(inverseRigid(slot),wrist));
    const auto action=state.gesture.sample(epoch,frame.ticket,now,side,
        {owner->bucket(),owner->words[1],owner->words[2]},true,permitted,false,frame.squeeze,local,radius);
    shoulderBuzz.publish(epoch,controllerGeneration,now,side,4,frame.ticket,state.gesture.depositReady());
    noteZoneReady(side,ZonePickupShoulder,state.gesture.depositReady());   // R37 U3 row 20
    if(frame.squeeze<.28f)state={};
    return action;
}
// Readied (K3/K3b) key items and other in-hand inventory displays: the SOMA
// left-shoulder deposit (FY core + FZ lobe, 2 cm exit, 4 cm/120 ms grace) on
// the tracked grip root. Replaces the 12.5 cm sphere around the mesh centre,
// whose release just outside dropped the item (1078 headset defect #4).
// Returns Stow=1, readiness=4; 8 = the release happened inside the deposit
// tolerance (never a drop) even if it did not stow (permission refused).
bool bagPoseRead(Matrix& pose,unsigned& side);
// G4 (brief: the off-hand stows items into the open bag): the held hand at the
// open bag's mouth is treated as inside the left-shoulder deposit volume, so
// every stow route (readied items, equipped items, rounds, carried pickups)
// stores through its own native permission and callback, exactly as at the
// shoulder. The bag hand itself never deposits into its own bag.
bool bagMouthHand(unsigned side,const Vec3& point){
    Matrix pose;unsigned bagSide=2;BagPanelFrame frame;
    return side<2&&bagPoseRead(pose,bagSide)&&bagSide<2&&bagSide!=side&&
        bagPanelFrame(pose,bagPanelAspect,frame)&&bagMouthPoint(frame,point);
}
// R88u diagnostic (flare stored at 303.45 s in log 11320 while the player meant to pull its cord): the wrist's time in
// the deposit tolerance and its speed at each stow, for evidence before any dwell/speed rule (value-only, read-only).
struct ReadiedShoulderState{uint64_t epoch=0,input=0,world=0;EntityIdentity id{};ShoulderGesture gesture;
    Vec3 lastWrist{};uint64_t lastMs=0,nearSinceMs=0;float speed=0;};
ReadiedShoulderState readiedShoulders[2];
unsigned readiedShoulderAction(uint64_t epoch,unsigned side,const EntityIdentity* id,bool permitted) {
    if(side>=2)return 0;
    noteZoneEligible(0,side,permitted&&epoch==lifecycle.epoch);   // R88l: left shoulder
    // The ordinary tracked controller frame: a readied/equipped item is not a
    // native physics hold, so no owned pose is captured for it (1080 place,
    // key, keyb, keyc and guidekey regressions: readOwnedPose always failed,
    // so the deposit never armed and a release dropped the item).
    auto& state=readiedShoulders[side];ControllerFrame frame;Matrix slot;float radius=0;const auto now=GetTickCount64();
    const bool live=id&&interaction()&&epoch==lifecycle.epoch;
    const bool read=live&&controllers.read(epoch,lifecycle.world,controllerGeneration,side,now,frame);
    const bool slotted=read&&bodySlots.read(epoch,lifecycle.world,controllerGeneration,0,now,slot,radius);
    if(!slotted) {
        // Bounded troubleshooting: which gate refused the readied deposit test.
        static unsigned reports=0;static uint64_t last=0;
        if(reports<24&&now-last>200){++reports;last=now;
            log("Readied shoulder unavailable: side=%u id=%d interaction=%d epoch=%d read=%d slot=%d",
                side,id!=nullptr,interaction(),epoch==lifecycle.epoch,read,slotted);}
        state={};shoulderBuzz.publish(epoch,controllerGeneration,now,side,2,0,false);return 0;
    }
    if(state.epoch!=epoch||state.world!=lifecycle.world||state.input!=controllerGeneration||state.id!=*id)state={};
    state.epoch=epoch;state.world=lifecycle.world;state.input=controllerGeneration;state.id=*id;
    if(frame.squeeze>=.28f)state.gesture.adoptHeld(epoch,frame.ticket,now,side,{id->bucket(),id->words[1],id->words[2]},frame.squeeze);
    const Vec3 wrist{frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]};
    const bool atBag=bagMouthHand(side,wrist);
    radius/=gameplayMetric.unitsPerMetre;
    const Vec3 local=atBag?Vec3{}:gameplayMetric.toPhysical(transform(inverseRigid(slot),wrist));
    // Release tolerance used for the drop decision: the deposit lobe with the
    // SOMA exit margin. A release here is never a world drop.
    const bool nearNow=shoulderScore(local,radius+.04f,true)<=1.f;
    const auto action=state.gesture.sample(epoch,frame.ticket,now,side,{id->bucket(),id->words[1],id->words[2]},
        true,permitted,false,frame.squeeze,local,radius);
    // Route 2 (gun holsters now use an entry tick, not the buzz).
    shoulderBuzz.publish(epoch,controllerGeneration,now,side,2,frame.ticket,state.gesture.depositReady());
    noteZoneReady(side,ZoneReadiedShoulder,state.gesture.depositReady());   // R37 U3 row 20
    // 16: the hand is at the open bag's mouth (lets the script keep an item
    // just taken out of the bag from being stored straight back).
    const unsigned result=action|(nearNow&&frame.squeeze<.28f?8u:0u)|(atBag?16u:0u);
    // R88u diagnostic: wrist speed (m/s, physical) between samples <= 100 ms apart, and time in the tolerance.
    if(state.lastMs&&now>state.lastMs&&now-state.lastMs<=100){
        const Vec3 moved=gameplayMetric.toPhysical(subtract(wrist,state.lastWrist));
        const float d=std::sqrt(dot(moved,moved));
        if(std::isfinite(d))state.speed=d/(float(now-state.lastMs)*.001f);
    }
    state.lastWrist=wrist;state.lastMs=now;
    if(!nearNow)state.nearSinceMs=0;else if(!state.nearSinceMs)state.nearSinceMs=now;
    {
        static unsigned reports=0;static unsigned previous=~0u;
        if(reports<40&&result!=previous){++reports;previous=result;
            log("Readied shoulder: side=%u result=%u squeeze=%.2f atBag=%d local=(%.3f,%.3f,%.3f) radius=%.3f ticket=%llu",
                side,result,frame.squeeze,atBag,local.x,local.y,local.z,radius,static_cast<unsigned long long>(frame.ticket));}
        static unsigned stows=0;
        if((result&1u)&&stows<64){++stows;
            log("Readied shoulder stow: side=%u dwellMs=%llu wristSpeed=%.2f atBag=%d",side,
                static_cast<unsigned long long>(state.nearSinceMs&&now>=state.nearSinceMs?now-state.nearSinceMs:0),state.speed,atBag);}
    }
    return result;
}
bool roundModelFrame(unsigned kind,const Matrix* body,Matrix* model) {
    if(!model)return false;*model=identity();
    if(!allowed()||kind>=2||!body||!rigidMatrix(*body))return false;
    const auto& profile=authoredAmmunition::profiles[kind*2];
    Matrix offset=identity();offset.m[3]=-profile.center[0];offset.m[7]=-profile.center[1];offset.m[11]=-profile.center[2];
    *model=multiply(*body,offset);return rigidMatrix(*model);
}
bool worldRoundCandidate397(uint64_t epoch,void* world,unsigned index,EntityIdentity* owner,
    EntityIdentity* body,Matrix* model) {
    if(owner)*owner={};if(body)*body={};if(model)*model=identity();Matrix pose;
    return owner&&body&&model&&allowed()&&currentExecution&&interaction()&&epoch==lifecycle.epoch&&
        nativeWorldRoundCandidate397(epoch,world,index,*owner,*body,pose)&&roundModelFrame(0,&pose,model);
}
bool worldRoundSeated397(const Matrix* round,const Matrix* target,unsigned chamber) {
    return allowed()&&currentExecution&&round&&target&&worldRevolverRoundSeated397(*round,*target,chamber);
}
uint64_t looseBoreGuideStep(uint64_t epoch,void* world,const EntityIdentity* gun,const EntityIdentity* actor,
    const Matrix* round,const Matrix* target,unsigned chamber,uint64_t last,bool same,float* dt){
    if(!dt)return 0;*dt=0;
    return allowed()&&interaction()&&currentExecution&&gun&&actor&&round&&target?
        nativeLooseBoreGuideStep(epoch,world,*gun,*actor,*round,*target,chamber,last,same,*dt):0;
}
bool consumeWorldRound397(uint64_t epoch,void* world,void* body,void* owner,
    const EntityIdentity* ownerID,const EntityIdentity* bodyID,bool commit) {
    return allowed()&&currentExecution&&interaction()&&epoch==lifecycle.epoch&&ownerID&&bodyID&&
        consumeNativeWorldRound397(epoch,world,body,owner,*ownerID,*bodyID,commit);
}
bool roundBodyFrame211(unsigned kind,const Matrix* model,Matrix* body) {
    if(!body)return false;*body=identity();
    if(!allowed()||kind>=2||!model||!rigidMatrix(*model))return false;
    const auto& profile=authoredAmmunition::profiles[kind*2];
    Matrix offset=identity();offset.m[3]=profile.center[0];offset.m[7]=profile.center[1];offset.m[11]=profile.center[2];
    // CreateEntity consumes a MODEL matrix; Prop.SetMatrix instead rebases
    // every body from its current MAIN BODY matrix (native27c910). Convert
    // only that setter's argument. This is not the Newton mass centre.
    *body=multiply(*model,offset);return rigidMatrix(*body);
}
unsigned shoulderAction(uint64_t token,unsigned side,const EntityIdentity* id,bool holding,bool depositAllowed,bool drawAllowed) {
    if(side>1)return 0;
    noteZoneEligible(0,side,token==lifecycle.epoch&&((holding&&depositAllowed)||(!holding&&drawAllowed)));   // R88l
    ControllerFrame hand;Matrix slot;float radius=0;const auto now=GetTickCount64();
    if(!id||!interaction()||token!=lifecycle.epoch||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,now,hand)||
       !bodySlots.read(token,lifecycle.world,controllerGeneration,side,now,slot,radius)) {shoulderGestures[side].clear();shoulderBuzz.publish(token,controllerGeneration,now,side,0,0,false);return 0;}
    // Current tracking origin is rigid, one game unit per metre. Use the
    // tracked grip, independent of collision-displaced rendered fingertips.
    radius/=gameplayMetric.unitsPerMetre;
    const Vec3 local=gameplayMetric.toPhysical(transform(inverseRigid(slot),{hand.grip.m[3],hand.grip.m[7],hand.grip.m[11]}));
    // The generic gesture identity receives native significant fields, not
    // opaque tID bytes 1..3; copies back into the engine still retain all bytes.
    const unsigned action=shoulderGestures[side].sample(token,hand.ticket,now,side,{id->bucket(),id->words[1],id->words[2]},
        holding,depositAllowed,drawAllowed,hand.squeeze,local,radius,side==0);
    shoulderBuzz.publish(token,controllerGeneration,now,side,0,hand.ticket,shoulderGestures[side].ready());
    return action;
}
struct GunHolsterArmed {uint64_t epoch=0;EntityIdentity id{};uint64_t stamp=0;};
GunHolsterArmed gunHolsterArmed[2][2];
// One grant per release: deposit was ready on this hand within 250 ms and the
// grip is open now (a tracking-loss cleanup without a readable open grip never stows).
bool gunHolsterReleaseGrant(uint64_t token,unsigned kind,unsigned side,const EntityIdentity* id){
    if(kind>1||side>1||!id||!interaction()||token!=lifecycle.epoch)return false;
    auto& armed=gunHolsterArmed[side][kind];const auto now=GetTickCount64();
    const bool recent=armed.epoch==token&&armed.id==*id&&now>=armed.stamp&&now-armed.stamp<=250;
    ControllerFrame hand;OwnedControllerPose owned;
    // R15: the open grip read through the owned-pose channel too (a resting
    // trigger finger after a stall keeps the action frame quarantined).
    const bool open=(controllers.readWithin(token,lifecycle.world,controllerGeneration,side,now,250,hand)&&hand.squeeze<.28f)||
        (nativePhysicalToolsEnabled()&&controllers.readOwnedPose(token,lifecycle.world,controllerGeneration,side,now,owned)&&owned.squeeze<.28f);
    if(recent)armed={};
    static unsigned reports=0;
    if(reports<32){++reports;log("Gun holster release grant: side=%u kind=%u recent=%d open=%d",side,kind,recent,open);}
    return recent&&open;
}
unsigned gunHolsterAction(uint64_t token,unsigned side,unsigned kind,const EntityIdentity* id,
                          bool holding,bool depositAllowed,bool drawAllowed) {
    if(side>1||kind>1)return 0;
    noteZoneEligible(kind==0?4:1,side,token==lifecycle.epoch&&((holding&&depositAllowed)||(!holding&&drawAllowed)));   // R88l
    auto& gesture=gunHolsterGestures[side][kind];
    ControllerFrame hand;Matrix slot;float radius=0;const auto now=GetTickCount64();
    const unsigned route=6+kind; // shoulder_buzz.h: revolver hip 6, shotgun shoulder 7
    // R12 #7: holstering showed the guide but no buzz/deposit and nothing in
    // the log. Report the first refusing gate whenever it changes (bounded).
    static unsigned lastGate[2][2]{};static unsigned gateReports=0;
    const auto gate=[&](unsigned why){
        if(holding&&why!=lastGate[side][kind]&&gateReports<64){++gateReports;
            log("Gun holster gate: side=%u kind=%u holding=%d deposit=%d draw=%d gate=%u",side,kind,holding,depositAllowed,drawAllowed,why);}
        lastGate[side][kind]=why;};
    // R15 (1173 headset log: gate 1 "controller unreadable" alternating with
    // 0 every 16 ms while holding a gun; no buzz, no deposit): after any frame
    // stall the ACTION frame stays quarantined until the trigger is neutral,
    // and a finger resting on a gun's trigger keeps it there. A held gun's
    // zone needs only its pose and grip: the owned-pose channel (171), as the
    // held-round shoulders use, with ownership proven below before any use.
    bool readable=false;
    if(holding&&nativePhysicalToolsEnabled()){
        OwnedControllerPose owned;
        readable=id&&interaction()&&token==lifecycle.epoch&&
            controllers.readOwnedPose(token,lifecycle.world,controllerGeneration,side,now,owned);
        if(readable){hand={};hand.grip=owned.grip;hand.squeeze=owned.squeeze;hand.ticket=owned.ticket;hand.prediction=owned.prediction;}
    } else readable=id&&interaction()&&token==lifecycle.epoch&&
        controllers.read(token,lifecycle.world,controllerGeneration,side,now,hand);
    const unsigned zone=kind==0?ZoneHolsterRevolver:ZoneHolsterShotgun;
    if(holding)noteZoneReady(side,zone,false);   // R37 U3 row 20: re-noted below when the deposit is armed
    if(!readable||!bodySlots.read(token,lifecycle.world,controllerGeneration,kind==0?4:1,now,slot,radius)){
        gate(readable?2:1);
        gesture.clear();gunHolsterReadyEdge[side][kind]=false;shoulderBuzz.publish(token,controllerGeneration,now,side,route,0,false);return 0;
    }
    Vec3 point{hand.grip.m[3],hand.grip.m[7],hand.grip.m[11]};
    if(nativePhysicalToolsEnabled()){
        if(holding){
            unsigned actualKind=2;EntityIdentity actual;Matrix root;
            const bool owner=scriptGunDisplayOwner(token,actualKind,actual);
            // R18 (1180 headset log "gate=7" while holstering the shotgun): a gun
            // held but not (yet) in Henri's authored pose was refused. The
            // owner and holding-hand checks prove the deposit; the authored
            // pose is no longer required (it was gate 7).
            const unsigned refused=!owner?3:actualKind!=kind?4:actual!=*id?5:
                scriptGunPhysicalHand(token,kind)!=side?6:0;
            (void)root;
            if(refused){
                gate(refused);
                gesture.clear();gunHolsterReadyEdge[side][kind]=false;shoulderBuzz.publish(token,controllerGeneration,now,side,route,0,false);return 0;
            }
            // 1134 headset report: holstering missed and the shotgun zone felt
            // smaller than the bag's. The SOMA S26HQ volume is defined for the
            // tracked wrist (shoulder_admission.h), as the bag/left shoulder
            // uses; the gun model root sits up to 30 cm from the hand. The
            // owner/root checks above still gate the deposit.
            point={hand.grip.m[3],hand.grip.m[7],hand.grip.m[11]};
        }else{
            // R88 (user on 1817: after placing the revolver holster the revolver could not be drawn): the
            // draw tested the PHYSICAL palm point, while placement (holster save) and the deposit use the
            // tracked wrist, the frame the SOMA volume is defined for (above); the palm sits several cm off
            // the wrist and trails the controller (headset log physicalLagMm=63.5), so the 7.8 cm deep zone
            // was missed. The draw now samples the same tracked wrist; a readable free physical hand
            // remains the eligibility gate.
            Vec3 palm{};
            if(!readNativeFreeHandPoint(token,side,-1,palm)){
                gesture.clear();gunHolsterReadyEdge[side][kind]=false;shoulderBuzz.publish(token,controllerGeneration,now,side,route,0,false);return 0;
            }
            point={hand.grip.m[3],hand.grip.m[7],hand.grip.m[11]};
        }
    }
    radius/=gameplayMetric.unitsPerMetre;
    Vec3 local=gameplayMetric.toPhysical(transform(inverseRigid(slot),point));
    // R88ac (user on 1922: "only a small portion of the revolver's holster is grabbable to draw … only its handle …
    // it sometimes fails" on a quick draw): the holstered revolver (shoulder_inventory.hps BunkerVRUpdateHipVisual:
    // grip at the slot, barrel along the slot's -Y, revolver_bunker.msh ~0.24 m long) is drawable anywhere along it.
    // For the DRAW only, the zone is stretched down the barrel by 0.22 m with the same cross-section (the deposit,
    // judged on the holding wrist, is unchanged).
    if(kind==0&&!holding&&local.y<0.f)local.y=std::fmin(0.f,local.y+.22f);
    // R88: bounded record of empty-hand draw attempts (a grip edge with no gun held), which left no
    // trace before: whether the draw was allowed, the wrist in the slot frame and the zone score.
    if(!holding){
        static bool squeezed[2][2]{};static unsigned drawReports=0;
        const bool edge=hand.squeeze>=.55f&&!squeezed[side][kind];
        squeezed[side][kind]=hand.squeeze>=.55f;
        if(edge&&drawReports<48){++drawReports;
            log("Gun holster draw attempt: side=%u kind=%u drawAllowed=%d local=(%.3f,%.3f,%.3f) radius=%.3f score=%.2f",
                side,kind,drawAllowed,local.x,local.y,local.z,radius,shoulderScore(local,radius,false));}
    }
    // 1134 headset report (holstering never worked): a gun already held by its
    // original grip never shows the gesture a fresh neutral->press edge, so its
    // deposit was never armed. Seed that owned grip, as the readied/world-pickup
    // and round shoulders do (SOMA FW). No readiness or deposit is emitted here.
    if(holding&&hand.squeeze>=.28f)
        gesture.adoptHeld(token,hand.ticket,now,side,{id->bucket(),id->words[1],id->words[2]},hand.squeeze);
    const unsigned action=gesture.sample(token,hand.ticket,now,side,
        {id->bucket(),id->words[1],id->words[2]},holding,depositAllowed,drawAllowed,hand.squeeze,local,radius);
    // 2026-11-10 (user): the holster zones buzz like the left shoulder (SOMA FP
    // continuous buzz while a release or grip there would act), replacing the
    // single S21631 entry tick. Same gesture readiness as the action.
    auto& wasReady=gunHolsterReadyEdge[side][kind];const bool readyNow=gesture.ready();
    wasReady=readyNow;
    // 8 = native gates passed but the script refused the deposit (hand not
    // ready / state / mechanism); 9 = deposit allowed and armed; 0 = no deposit in zone yet.
    if(holding)gate(!depositAllowed?8:gesture.depositReady()?9:0);
    // R12 #7 (reproduced by the world-holster DEPOSIT history): opening the
    // grip releases the gun physically BEFORE the script's next holster
    // sample, which then sees no holding hand, so an armed deposit was lost
    // and the gun dropped. SOMA decides the stow inside the release
    // (h14_release). Remember the last deposit-ready sample; the gun release
    // reconciliation asks for it (gunHolsterReleaseGrant).
    if(holding&&depositAllowed&&gesture.depositReady())gunHolsterArmed[side][kind]={token,*id,now};
    if(kind==0&&holding)noteRevolverHolsterReady(side,gesture.depositReady());
    if(holding){
        // R37 U3 row 20 (decisions 2026-11-16): one release inside the armed holster stows (the
        // sticky latch passes it through), and holstering during the post-shot aim linger ends
        // the aim: inside the deposit volume with the deposit refused, the linger of THIS gun
        // (released trigger, aim kept only by the 1.2 s linger) is ended so the native state
        // returns to Normal; a release latched there meanwhile is passed through once the
        // deposit arms (pending, <= 1 s, hand still open in the zone).
        const bool armed=depositAllowed&&gesture.depositReady();
        const bool inside=shoulderScore(local,radius,true)<=1.f;
        bool endedAim=false;
        if(inside&&!depositAllowed&&weaponTrigger.epoch==token&&weaponTrigger.item==*id&&weaponTrigger.kind==kind&&
           weaponTrigger.hand==side&&weaponTrigger.input.endLinger()){
            endedAim=true;static unsigned reports=0;
            if(reports<24){++reports;log("Gun holster ends the aim linger: side=%u kind=%u",side,kind);}
        }
        noteZoneReady(side,zone,armed,inside&&!armed);
        // Revolver hip fitting (1421: the hip zone never armed; default .22,-.55,.02 from the head,
        // r .12): the hand relative to the slot on every grip release while holding (bounded).
        static float lastRaw[2][2]{};const float raw=stickyRaw[side];
        if(raw<.28f&&lastRaw[side][kind]>=.28f){static unsigned releases=0;
            if(releases<48){++releases;
                log("Gun holster release position: side=%u kind=%u local=(%.3f,%.3f,%.3f) dist=%.3f radius=%.3f score=%.2f deposit=%d armed=%d endedAim=%d",
                    side,kind,local.x,local.y,local.z,std::sqrt(dot(local,local)),radius,shoulderScore(local,radius,true),
                    int(depositAllowed),int(armed),int(endedAim));}}
        lastRaw[side][kind]=raw;
    }
    shoulderBuzz.publish(token,controllerGeneration,now,side,route,hand.ticket,readyNow);
    return action;
}
// R12 #7: the script's reasons for refusing a held gun's deposit, logged
// whenever they change (bounded). Bits: 1 hand not ready, 2 no held prop,
// 4 held state not Held, 8 holster occupied, 16 mechanism not closed,
// 32 player state not Normal, 64 cannot equip, 128 next/use item pending,
// 256 held round ticket, 512 held-grip ownership check failed.
void reportHolsterRefusal(unsigned kind,unsigned side,unsigned mask) {
    if(!allowed()||kind>1||side>1)return;
    static unsigned last[2][2]{};static unsigned reports=0;
    if(mask!=last[kind][side]&&reports<64){++reports;log("Gun holster script: kind=%u side=%u refused=0x%x",kind,side,mask);}
    last[kind][side]=mask;
}
// R87: the unreferenced left-hand-only VR_ChestAction (legacy centre-chest slot 3) is removed;
// no script, fixture or test called it. Chest holsters use VR_BodySlotAction for either hand.
unsigned gunControllerSide(uint64_t token,unsigned kind){
    const unsigned side=scriptGunPhysicalHand(token,kind);
    // Preserve the pre-existing logical-right controls when physical tools
    // are off. A missing physical owner must never acquire that fallback.
    return side<2?side:(kind<2&&!nativeGunIndexRequired(token,kind)?1:2);
}
uint64_t weaponPose(uint64_t token,unsigned kind,Matrix* pose) {
    if(!pose)return 0;
    *pose=identity();ControllerFrame frame;Matrix hand;
    const unsigned side=gunControllerSide(token,kind);
    const auto reject285=[&](unsigned reason){
        if(physicalSourceSessionActive()&&kind<2){
            static uint64_t last[2][8]{};static unsigned count=0;const auto now=GetTickCount64();
            if(reason<8&&count<48&&now-last[kind][reason]>=1000){last[kind][reason]=now;++count;
                log("Weapon action285: kind=%u side=%u reason=%u",kind,side,reason);
                if(reason==3&&side<2){const auto observed=controllers.observe(token,lifecycle.world,controllerGeneration,side);
                    log("Weapon action302: context=%d neutral=%d ticket=%llu age=%llu prediction=%lld",
                        observed.context,observed.neutralRequired,static_cast<unsigned long long>(observed.ticket),
                        static_cast<unsigned long long>(now>=observed.milliseconds?now-observed.milliseconds:UINT64_MAX),
                        static_cast<long long>(observed.prediction));}}
        }
        return uint64_t{0};
    };
    if(side>1)return reject285(1);
    if(!interaction()||token!=lifecycle.epoch)return reject285(2);
    if(!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame))return reject285(3);
    if(!controllerWeaponPoseForHand(kind,side,frame.grip,*pose,hand))return reject285(4);
    if(nativeGunIndexRequired(token,kind)) {
        Matrix socket;
        EntityIdentity heldOwner;const auto handTicket=nativePhysicalHandTicket(token,side);
        if(nativeOwnedWeaponFrameKind(token,side,handTicket)==kind){
            if(!nativeHeldEntityIdentity(token,side,heldOwner))return reject285(6);
            if(!readNativeOwnedWeaponActionPose(token,side,handTicket,heldOwner,kind,*pose))return reject285(7);
            return frame.ticket;
        }
        if(!nativeGunLogicAligned(token,kind)||!readNativeToolRoot(token,side,kind+1,hand)||
           !weaponItemSocketForHand(kind,side,socket)){*pose=identity();return 0;}
        *pose=multiply(hand,socket);
    }
    return frame.ticket;
}
unsigned retainedWeaponDisplaySamples=0;
bool gunDisplayContext(uint64_t token,unsigned kind) {
    return allowed()&&token==lifecycle.epoch&&bvr_world_ready(&lifecycle)&&
        !lifecycle.pause&&!lifecycle.inventory&&!lifecycle.cinematic&&kind<2;
}
bool gunDisplayOwnershipAvailable(uint64_t token){
    return gunDisplayContext(token,0)&&
        ((gunDisplayPresentation&&lifecycle.presentation==BVR_STEREO)||weaponFireSessionProbe()||physicalSourceSessionActive());
}
bool publishGunDisplayOwner(uint64_t token,unsigned kind,const EntityIdentity* item){
    return item&&kind<2&&gunDisplayOwnershipAvailable(token)&&
        gunDisplayOwner.publish(token,lifecycle.world,controllerGeneration,GetTickCount64(),kind,*item);
}
bool publishPhysicalRevolverOwner(uint64_t token,const EntityIdentity* item){
    if(!item||!gunDisplayOwnershipAvailable(token))return false;
    const auto side=nativeRevolverCarrierHand(token,*item);
    return side<2&&gunDisplayOwner.publish(token,lifecycle.world,controllerGeneration,GetTickCount64(),0,*item,side);
}
bool publishPhysicalShotgunOwner(uint64_t token,const EntityIdentity* item){
    if(!item||!gunDisplayOwnershipAvailable(token))return false;
    const auto side=nativeShotgunCarrierHand(token,*item);
    return side<2&&gunDisplayOwner.publish(token,lifecycle.world,controllerGeneration,GetTickCount64(),1,*item,side);
}
void clearGunDisplayOwner(uint64_t token,const EntityIdentity* item){
    if(owner()&&item){
        if(gunDisplayOwner.retire(token,*item)) {
            clearNativeFineCylinderProbe118();clearNativePumpContact129(token,*item);clearNativeShotgunRoundContact157(token,*item);
        }
        gunMuzzleReference.retire(token,*item);
    }
}
bool publishGunMuzzleReference(uint64_t token,unsigned kind,const EntityIdentity* item,const EntityIdentity* body,const Matrix* local){
    unsigned actualKind=2;EntityIdentity actual;
    return item&&body&&local&&gunDisplayContext(token,kind)&&
        scriptGunDisplayOwner(token,actualKind,actual)&&actualKind==kind&&actual==*item&&
        gunMuzzleReference.publish(token,kind,*item,*body,*local);
}
// R37 U1 row 2 (user on 1421: "The crosshair when holding the guns kept flickering"; decision:
// shots leave from the drawn gun). Since R36 a held gun is DRAWN on its controller every render
// (held render shift) while its Newton frame body trails it; the muzzle/bore used by the VR fire
// path and the aim reticle came from the Newton frame. Both now take the gun as drawn by the
// last render: the physics pose times the correction that render applied to the holding hand
// (identity when it drew the physics pose, e.g. a gun blocked by the world). Native damage,
// destructibles and the projectile ray itself are unchanged (BulletHandler).
struct MuzzleRecord {uint64_t epoch=0,step=0;unsigned side=2;EntityIdentity owner{};Matrix frame=identity(),correction=identity(),drawn=identity();bool valid=false;};
static MuzzleRecord muzzleRecords[2];
bool weaponMuzzlePose(uint64_t token,unsigned kind,const EntityIdentity* item,const EntityIdentity* body,Matrix* output){
    if(!output)return false;*output=identity();
    unsigned actualKind=2;EntityIdentity actual;Matrix weapon,local;
    if(!item||!body||!nativeGunIndexRequired(token,kind)||!scriptGunDisplayOwner(token,actualKind,actual)||
       actualKind!=kind||actual!=*item||!weaponPose(token,kind,&weapon)||
       !gunMuzzleReference.read(token,kind,*item,*body,local))return false;
    *output=multiply(weapon,local);
    if(!rigidMatrix(*output))return false;
    // Owned (handle-gripped) gun: weaponPose read its Newton frame body.
    const unsigned side=gunControllerSide(token,kind);EntityIdentity owner;
    if(kind<2&&side<2&&nativeOwnedWeaponFrameKind(token,side,nativePhysicalHandTicket(token,side))==kind&&
       nativeHeldEntityIdentity(token,side,owner)){
        const Matrix correction=nativeHeldLastCorrection(token,side);
        Matrix drawn=multiply(correction,*output);
        if(rigidifyNearRigid(drawn)){
            *output=drawn;
            muzzleRecords[kind]={token,lifecycle.step,side,owner,weapon,correction,drawn,true};
        }
    } else muzzleRecords[kind].valid=false;
    return true;
}
bool revolverProjectilePose168(uint64_t token,const EntityIdentity* item,const EntityIdentity* body,
    const Matrix* geometryRoot,Matrix* output){
    if(!output)return false;*output=identity();Matrix authenticatedEmitter;
    // Native owner/body/reference and accepted physical action remain the
    // authority. Geometry is a value snapshot, not another input/use grant.
    if(!geometryRoot||!rigidMatrix(*geometryRoot)||!weaponMuzzlePose(token,0,item,body,&authenticatedEmitter))return false;
    *output=multiply(*geometryRoot,revolverBoreFromRoot168);
    // R37 U1 row 2: the bone was read unshifted (physics); the bore as drawn.
    auto& record=muzzleRecords[0];
    if(record.valid&&record.epoch==token&&record.step==lifecycle.step){
        Matrix drawn=multiply(record.correction,*output);
        if(rigidifyNearRigid(drawn)){*output=drawn;record.drawn=drawn;}
    }
    return rigidMatrix(*output);
}
// R37 U1 row 2: the aim reticle (a world point billboard the script places from the shot
// frame's ray once per update) is re-placed on every render on the gun as drawn THAT render:
// the hit point keeps its place on the muzzle ray, the ray follows the drawn muzzle. The
// script still decides eligibility, visibility and the hit distance; a registration lives
// for the update that made it (renders of that update), resolved from the retained
// billboard pointer only while the same epoch and lifecycle step hold (a world change is a
// new epoch; the script clears it with the reticle).
struct AimReticle {uint64_t epoch=0,step=0,placedRender=0;void* billboard=nullptr;unsigned kind=2,side=2;EntityIdentity owner{};
    Matrix relation=identity();Vec3 local{},placed{};bool live=false;unsigned placedRenders=0,heldRenders=0;
    float heldSeconds=0;};
static AimReticle aimReticle;
// R37 debug pass 1 (r37a: every registration refused, "billboard matrix not at the placed point (33.6 m)"):
// cBillboard is not an iEntity3D at offset 0. Ghidra FUN_1406d05d0 (the cBillboard script type
// registration) binds its iEntity3D methods (GetLocalPosition FUN_1403635a0 reads +0x54/+0x64/+0x74,
// SetMatrix FUN_1403639a0) with a this-adjustment of 0x78: the iEntity3D subobject (local matrix
// at its +0x48, world at +0x88) starts at cBillboard+0x78. The layout check below stays.
static unsigned char* billboardEntity3D(void* billboard){return static_cast<unsigned char*>(billboard)+0x78;}
bool aimReticleRender(uint64_t token,unsigned kind,void* billboard,const Vec3* point){
    aimReticle.live=false;
    if(!billboard||!point||kind>1||!allowed()||token!=lifecycle.epoch||!finite(*point))return false;
    const auto& r=muzzleRecords[kind];
    if(!r.valid||r.epoch!=token||r.step!=lifecycle.step)return false;
    // Layout check (iEntity3D local matrix at +0x48, as cMeshEntity): the script has just
    // placed the billboard at `point` (SetPosition); anything else refuses the latch.
    Matrix m;std::memcpy(&m,billboardEntity3D(billboard)+0x48,sizeof(m));
    const Vec3 at{m.m[3],m.m[7],m.m[11]};const Vec3 d=subtract(at,*point);
    if(!finite(at)||dot(d,d)>.001f*.001f){
        static unsigned reports=0;if(reports++<4)log("Aim reticle latch refused: billboard matrix not at the placed point (%.3f m)",std::sqrt(dot(d,d)));
        return false;
    }
    Matrix physical=multiply(inverseRigid(r.correction),r.drawn);
    aimReticle={token,lifecycle.step,0,billboard,kind,r.side,r.owner,multiply(inverseRigid(r.frame),physical),
        transform(inverseRigid(r.drawn),*point),{},true,aimReticle.placedRenders,0};
    return true;
}
// R37 U1 row 2 (H2b, research r37-guns.md: the reticle hidden for single updates when the
// shot frame was refused for one update, e.g. a stale controller sample or a gun-index
// warm-up): the script keeps the last update's registration for up to 100 ms
// while the gun stays aimed; it is still placed on the drawn muzzle every render.
bool aimReticleHoldForStep(uint64_t token,unsigned kind,float seconds){
    auto& a=aimReticle;
    if(!allowed()||token!=lifecycle.epoch||a.epoch!=token||a.kind!=kind||!a.billboard||
       !std::isfinite(seconds)||seconds<=0.f||a.heldSeconds+seconds>.100001f||
       a.step+1!=lifecycle.step)return false;
    a.step=lifecycle.step;++a.heldRenders;a.heldSeconds+=seconds;a.live=true;
    static unsigned reports=0;if(reports++<24)log("Aim reticle held: kind=%u update=%u (shot frame refused this update)",kind,a.heldRenders);
    return true;
}
// The script hid the reticle. Production log (bounded) of each hide after a shown reticle with
// the script's reason (1 not eligible / no gun, 2 crosshair setting, 3 hands hidden, 4 not aimed,
// 5 shot frame refused beyond the hold, 6 cleared), so a headset log can tell a flicker's cause.
void aimReticleClear(uint64_t token,unsigned reason){
    const bool was=aimReticle.live&&aimReticle.epoch==token;
    if(token==aimReticle.epoch||!token)aimReticle.live=false;
    static unsigned reports=0;
    if(log&&was&&reason&&reports<48){++reports;
        log("Aim reticle hidden: reason=%u kind=%u heldUpdates=%u placedRenders=%u",reason,aimReticle.kind,aimReticle.heldRenders,aimReticle.placedRenders);}
}
void renderAimReticleImpl(uint64_t epoch){
    auto& a=aimReticle;
    if(!a.live)return;
    if(a.epoch!=epoch||epoch!=lifecycle.epoch||a.step!=lifecycle.step||!a.billboard){a.live=false;return;}
    Matrix frame;if(!readNativeWeaponFrameNewton(epoch,a.owner,a.kind,frame))return;
    const Matrix drawn=multiply(nativeHeldDrawnCorrection(epoch,a.side),multiply(frame,a.relation));
    const Vec3 point=transform(drawn,a.local);if(!finite(point))return;
    Matrix m;std::memcpy(&m,billboardEntity3D(a.billboard)+0x48,sizeof(m));
    m.m[3]=point.x;m.m[7]=point.y;m.m[11]=point.z;
    if(!base)return;
    reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_matrix)(billboardEntity3D(a.billboard),&m);   // iEntity3D::SetMatrix (decompiled: writes +0x48..+0x84, then the transform-updated flag)
    a.placed=point;a.placedRender=nativeHandRenderCount();++a.placedRenders;
}
// Fixture probe: where the registered (live, this update's) reticle billboard IS this render,
// read from its own matrix (whoever placed it). `render` unused: the read is this render's.
bool aimReticleDrawnImpl(uint64_t epoch,uint64_t,Vec3& point){
    const auto& a=aimReticle;
    if(!a.live||a.epoch!=epoch||epoch!=lifecycle.epoch||a.step!=lifecycle.step||!a.billboard)return false;
    Matrix m;std::memcpy(&m,billboardEntity3D(a.billboard)+0x48,sizeof(m));
    point={m.m[3],m.m[7],m.m[11]};return finite(point);
}
bool weaponDisplayPose(uint64_t token,unsigned kind,Matrix* pose) {
    if(!pose)return false;*pose=identity();Matrix socket;NativeGunDisplay display;
    if(!gunDisplayContext(token,kind))return false;
    if(!readNativeGunDisplay(token,kind,display)||!display.positioned||
       !weaponItemSocketForHand(kind,display.side,socket))return false;
    *pose=multiply(display.root,socket);
    const bool valid=rigidMatrix(*pose);
    if(valid&&display.retained&&weaponFireSessionProbe())++retainedWeaponDisplaySamples;
    return valid;
}
unsigned roundControllerSide(uint64_t token,unsigned kind) {
    if(kind>=2)return 2;
    unsigned found=2;
    for(unsigned side=0;side<2;++side) {
        if(nativeInventoryHandTool(token,side,controllerGeneration)!=kind+3)continue;
        if(found<2)return 2; // Ambiguous publication is not acquisition authority.
        found=side;
    }
    if(found<2)return found;
    const unsigned gun=gunControllerSide(token,kind);
    return gun<2?1-gun:2;
}
uint64_t roundPose(uint64_t token,unsigned kind,Matrix* pose) {
    if(!pose)return 0;
    *pose=identity();ControllerFrame frame;Matrix local,palm,fingers[19];
    const unsigned side=roundControllerSide(token,kind);
    const auto traceRead368=[&](const char* reason){
        if(!privateInputTiming143()||!allowed())return;
        static unsigned reports368=0;if(reports368++>=4)return;
        const auto now=GetTickCount64();
        log("Private round read368: reason=%s side=%u kind=%u epoch=%llu current=%llu enabled=%d sourceAge=%llu generation=%llu",
            reason,side,kind,static_cast<unsigned long long>(token),static_cast<unsigned long long>(lifecycle.epoch),interaction(),
            static_cast<unsigned long long>(now>=physicalSourceInput.stamp?now-physicalSourceInput.stamp:UINT64_MAX),
            static_cast<unsigned long long>(controllerGeneration));
        inputTiming143().visitGap(lifecycle.epoch,[](unsigned group,unsigned index,const InputEvent143& event){
            log("Private round interval368: group=%u index=%u stage=%u start=%llu end=%llu detail=%llu",group,index,event.stage,
                static_cast<unsigned long long>(event.start),static_cast<unsigned long long>(event.end),static_cast<unsigned long long>(event.detail));
        });
    };
    if(side>1){traceRead368("controller-side");return 0;}
    const auto reject119=[&](const char* reason){
        traceRead368(reason);
        static unsigned reports=0;
        if(nativeFineCylinderDiagnostic119()&&allowed()&&reports++<24) {
            const auto snapshot=controllers.observe(token,lifecycle.world,controllerGeneration,side);const auto now=GetTickCount64();
            log("Fine round pose boundary119: reason=%s kind=%u epoch=%llu current=%llu interaction=%d context=%d neutral=%d frame=%llu prediction=%lld age=%llu sourceAge=%llu",
                reason,kind,static_cast<unsigned long long>(token),static_cast<unsigned long long>(lifecycle.epoch),interaction(),
                snapshot.context,snapshot.neutralRequired,static_cast<unsigned long long>(snapshot.ticket),
                static_cast<long long>(snapshot.prediction),static_cast<unsigned long long>(now>=snapshot.milliseconds?now-snapshot.milliseconds:UINT64_MAX),
                static_cast<unsigned long long>(now>=physicalSourceInput.stamp?now-physicalSourceInput.stamp:UINT64_MAX));
        }
        return uint64_t{0};
    };
    const auto* p=nativeHandLandmarks[side];
    if(!interaction()||token!=lifecycle.epoch)return reject119("lifecycle");
    const unsigned heldTool=nativeInventoryHandTool(token,side,controllerGeneration);
    if(heldTool==3||heldTool==4) {
        OwnedControllerPose owned;
        uint64_t publication=0;
        if(nativePhysicalToolsEnabled()){
            if(!controllers.readOwnedPose(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),owned))return reject119("owned-pose");
            publication=owned.ticket;
        } else {
            if(!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame))return reject119("controller");
            publication=frame.ticket;
        }
        if(heldTool!=kind+3||!readNativeHeldRoundModelPose(token,side,kind,*pose))return reject119("held-model");
        return publication;
    }
    if(!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame))return reject119("controller");
    if(!reloadGripForHand(kind,side,local,fingers)||!palmFrame(p[0],p[1],p[2],p[3],palm))return reject119("authored-grip");
    Matrix hand=multiply(frame.grip,multiply(controllerHandReference[side],inverseRigid(palm)));
    if(nativePhysicalToolsEnabled()&&!readNativeToolRoot(token,side,kind+3,hand))return reject119("tool-root");
    *pose=multiply(hand,local);
    return rigidMatrix(*pose)?frame.ticket:reject119("model-rigid");
}
unsigned ammoSupplyActionForHand(uint64_t token,unsigned side,bool eligible,bool holding) {
    static unsigned previousSide=2;
    if(side!=previousSide){
        ammoHip.clear();
        for(unsigned hand=0;hand<2;++hand)shoulderBuzz.publish(token,controllerGeneration,GetTickCount64(),hand,5,0,false);
        for(auto& event:roundSourceEvents)event={};
        previousSide=side;
    }
    ControllerFrame frame;Matrix hip;float radius=0;
    if(side>=2||!interaction()||token!=lifecycle.epoch||!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       !bodySlots.read(token,lifecycle.world,controllerGeneration,0,GetTickCount64(),hip,radius)) {
        ammoHip.clear();
        if(side<2)shoulderBuzz.publish(token,controllerGeneration,GetTickCount64(),side,5,0,false);
        return 0;
    }
    const auto action=static_cast<unsigned>(ammoHip.sample(token,controllerGeneration,frame.ticket,eligible,holding,frame.squeeze,frame.grip,hip,radius));
    shoulderBuzz.publish(token,controllerGeneration,GetTickCount64(),side,5,frame.ticket,ammoHip.ready());
    static unsigned supplyReports990=0;static bool supplyDown990=false;
    const bool pressed990=frame.squeeze>=.72f;
    if(supplyReports990<32&&pressed990&&!supplyDown990){
        ++supplyReports990;
        const Vec3 local=transform(inverseRigid(hip),{frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]});
        log("Ammo shoulder press: side=%u eligible=%d holding=%d action=%u local=(%g,%g,%g) score=%g",side,eligible,holding,action,local.x,local.y,local.z,backpackRetrievalScore(local,radius));
    }
    supplyDown990=pressed990;
    if(physicalSourceSessionActive()) {
        static unsigned neutralReports=0,pressedReports=0;
        if(action||(frame.squeeze<.28f?(eligible&&neutralReports++<8):pressedReports++<12)) {
            const auto hand=nativePhysicalHandTicket(token,side);NativeHandPressIdentity press;
            const bool read=hand&&readNativeHandPressIdentity(hand,press);
            const Vec3 gap{frame.grip.m[3]-hip.m[3],frame.grip.m[7]-hip.m[7],frame.grip.m[11]-hip.m[11]};
            log("Native production supply: eligible=%d holding=%d action=%u squeeze=%g gap=%g radius=%g publication=%llu prediction=%lld hand=%llu pressRead=%d step=%llu press=%lld processed=%lld consumed=%d",
                eligible,holding,action,frame.squeeze,std::sqrt(dot(gap,gap)),radius,
                static_cast<unsigned long long>(frame.ticket),static_cast<long long>(frame.prediction),
                static_cast<unsigned long long>(hand),read,static_cast<unsigned long long>(press.step),
                static_cast<long long>(press.press),static_cast<long long>(press.processedPrediction),press.consumed);
        }
    }
    // Record only the accepted source event. Legacy private mesh fixtures keep
    // their existing path; the physical producer must explicitly consume this
    // event in the same native script execution before it can offer a pose.
    if(action==1)roundSourceEvents[side]={token,lifecycle.world,controllerGeneration,currentExecution,frame,true};
    else if(action==2)roundSourceEvents[side]={};
    return action;
}
unsigned ammoHipAction(uint64_t token,bool eligible,bool holding) {
    return ammoSupplyActionForHand(token,0,eligible,holding);
}
bool sourceStringView(const NativeString* value,size_t maximum,const char*& text,size_t& length) {
    text=nullptr;length=0;
    if(!value||value->length>maximum||value->capacity<value->length||value->capacity>1048576)return false;
    text=value->capacity<16?value->data.inlineText:value->data.pointer;
    length=size_t(value->length);return text!=nullptr;
}
uint64_t beginRoundSourcePose(uint64_t epoch,unsigned side) {
    if(side>=2||!interaction()||epoch!=lifecycle.epoch||!currentExecution)return 0;
    auto& pending=roundSourceEvents[side];
    if(physicalSourceSessionActive())log("Native production source begin: side=%u valid=%d epoch=%d world=%d input=%d scope=%d",
        side,pending.valid,pending.epoch==epoch,pending.logicalContext==lifecycle.world,pending.input==controllerGeneration,pending.scope==currentExecution);
    if(!pending.valid||pending.epoch!=epoch||pending.logicalContext!=lifecycle.world||
       pending.input!=controllerGeneration||pending.scope!=currentExecution)return 0;
    const auto event=pending;pending={}; // A failed offer cannot replay this event.
    ControllerFrame frame;
    if(!controllers.read(epoch,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||
       frame.ticket!=event.frame.ticket||frame.prediction!=event.frame.prediction)return 0;
    const auto hand=nativePhysicalHandTicket(epoch,side);NativeHandPressIdentity press;
    if(!hand||!readNativeHandPressIdentity(hand,press,true))return 0;
    InventoryPoseSource source{press,frame.ticket,currentExecution,frame.prediction,frame.squeeze,side};
    const auto offered=offerNativeInventoryPoseSource(source);
    if(physicalSourceSessionActive())log("Native production source offer: token=%llu hand=%llu step=%llu input=%llu press=%lld processed=%lld consumed=%d",
        static_cast<unsigned long long>(offered),static_cast<unsigned long long>(hand),
        static_cast<unsigned long long>(press.step),static_cast<unsigned long long>(press.inputGeneration),
        static_cast<long long>(press.press),static_cast<long long>(press.processedPrediction),press.consumed);
    if(offered)roundSourceOffers[side]={offered,epoch,{lifecycle.world,press.world},controllerGeneration,currentExecution,0,2,{},{}};
    return offered;
}
bool beginRoundSourceCreation(uint64_t epoch,unsigned side,uint64_t source,uint64_t reservation,
    unsigned kind,const NativeString* name) {
    if(side>=2||kind>=2||!interaction()||epoch!=lifecycle.epoch||!currentExecution)return false;
    auto& offer=roundSourceOffers[side];const char* text=nullptr;size_t length=0;
    if(physicalSourceSessionActive())log("Native production source creation: source=%llu offered=%llu epoch=%d world=%d input=%d scope=%d reservation=%llu existing=%llu kind=%u nameLength=%llu nameCapacity=%llu",
        static_cast<unsigned long long>(source),static_cast<unsigned long long>(offer.token),offer.epoch==epoch,
        offer.worlds.matchesContext(lifecycle.world),offer.input==controllerGeneration,offer.scope==currentExecution,
        static_cast<unsigned long long>(reservation),static_cast<unsigned long long>(offer.reservation),kind,
        static_cast<unsigned long long>(name?name->length:0),static_cast<unsigned long long>(name?name->capacity:0));
    if(!source||offer.token!=source||offer.epoch!=epoch||!offer.worlds.matchesContext(lifecycle.world)||
       offer.input!=controllerGeneration||offer.scope!=currentExecution||offer.reservation||
       nativeInventoryPoseSourcePhase(side,source)!=InventoryPosePhase::Offered||
       !sourceStringView(name,127,text,length))return false;
    const RoundCreationSpec spec{epoch,offer.worlds.physicsForContext(lifecycle.world),currentExecution,source,reservation,side,kind};
    const bool created=roundCreation.begin(spec,text,length);
    if(physicalSourceSessionActive())log("Native production source creation fence: accepted=%d name=%.*s",created,static_cast<int>(length),text);
    if(!created)return false;
    offer.reservation=reservation;offer.kind=kind;return true;
}
bool roundConstructionPending(uint64_t epoch,void* world,const NativeString* name,const NativeString* file) {
    // Quarantine remains in force even if source tracking expires during the
    // synchronous native load. It grants no acquisition and retains no object.
    if(physicalSourceSessionActive())log("Native production source quarantine: epoch=%d worldMatches=%d scopeContains=%d specScope=%llu currentScope=%llu source=%llu nameLength=%llu fileLength=%llu",
        epoch==lifecycle.epoch,reinterpret_cast<uintptr_t>(world)==roundCreation.spec().physicsWorld,
        executionContains(roundCreation.spec().scope),static_cast<unsigned long long>(roundCreation.spec().scope),
        static_cast<unsigned long long>(currentExecution),static_cast<unsigned long long>(roundCreation.spec().source),
        static_cast<unsigned long long>(name?name->length:0),static_cast<unsigned long long>(file?file->length:0));
    if(!allowed()||epoch!=lifecycle.epoch||!world)return false;
    const char *n=nullptr,*f=nullptr;size_t nl=0,fl=0;
    const bool decoded=sourceStringView(name,127,n,nl)&&sourceStringView(file,127,f,fl);
    const bool matches=decoded&&((executionContains(roundCreation.spec().scope)&&roundCreation.matches(epoch,reinterpret_cast<uintptr_t>(world),n,nl,f,fl))||
        (executionContains(ejectionCreation.spec().scope)&&ejectionCreation.matches(epoch,reinterpret_cast<uintptr_t>(world),n,nl,f,fl)));
    if(physicalSourceSessionActive())log("Native production source quarantine match: decoded=%d matches=%d name=%.*s file=%.*s",
        decoded,matches,static_cast<int>(nl),n?n:"",static_cast<int>(fl),f?f:"");
    return matches;
}
bool endRoundSourceCreation(uint64_t epoch,uint64_t source) {
    return allowed()&&epoch==lifecycle.epoch&&currentExecution&&roundCreation.end(currentExecution,source);
}
bool bindRoundSourcePose(uint64_t epoch,unsigned side,uint64_t source,uint64_t reservation,
    unsigned kind,const EntityIdentity* actor,const EntityIdentity* body) {
    if(side>=2||!actor||!body||!interaction()||epoch!=lifecycle.epoch||!currentExecution)return false;
    auto& offer=roundSourceOffers[side];
    if(offer.token!=source||offer.epoch!=epoch||offer.scope!=currentExecution||
       !offer.worlds.matchesContext(lifecycle.world)||offer.input!=controllerGeneration||
       !reservation||offer.reservation!=reservation||offer.kind!=kind)return false;
    const InventoryPoseBinding binding{reservation,*actor,kind+3};
    if(!bindNativeInventoryPoseSource(side,source,binding,*body))return false;
    offer.owner=*actor;offer.body=*body;return true;
}
unsigned roundSourcePosePhase(uint64_t epoch,unsigned side,uint64_t source) {
    if(side>=2||!allowed()||epoch!=lifecycle.epoch||!currentExecution)return 0;
    const auto& offer=roundSourceOffers[side];
    if(offer.token!=source||offer.epoch!=epoch||!offer.worlds.matchesContext(lifecycle.world)||offer.input!=controllerGeneration)return 0;
    return static_cast<unsigned>(nativeInventoryPoseSourcePhase(side,source));
}
bool pendingRoundSourceActor(uint64_t epoch,const EntityIdentity* owner,const EntityIdentity* body) {
    if(!allowed()||epoch!=lifecycle.epoch||!owner||!body)return false;
    for(unsigned side=0;side<2;++side) {
        const auto& offer=roundSourceOffers[side];
        if(offer.token&&offer.epoch==epoch&&offer.worlds.matchesContext(lifecycle.world)&&offer.input==controllerGeneration&&
           offer.owner==*owner&&offer.body==*body&&
           nativeInventoryPoseSourcePhase(side,offer.token)!=InventoryPosePhase::Empty)return true;
    }
    return false;
}
bool cancelRoundSourcePose(uint64_t epoch,unsigned side,uint64_t source) {
    if(side>=2||!allowed()||epoch!=lifecycle.epoch||!source)return false;
    auto& offer=roundSourceOffers[side];
    if(offer.token!=source||offer.epoch!=epoch)return false;
    cancelNativeInventoryPoseSource(side,source);offer={};return true;
}
bool roundSourcePlacement(uint64_t epoch,unsigned side,uint64_t source,unsigned kind,Matrix* pose) {
    if(!pose)return false;*pose=identity();
    if(side>=2||kind>=2||!roundSourcePosePhase(epoch,side,source))return false;
    const auto& offer=roundSourceOffers[side];
    Matrix root,local,fingers[19];
    if(offer.kind!=kind||!readNativeHandRoot(epoch,side,root)||!reloadGripForHand(kind,side,local,fingers))return false;
    *pose=multiply(root,local);return rigidMatrix(*pose);
}
uint64_t acquireRoundSourceActor(uint64_t epoch,unsigned side,uint64_t source,
    void* world,void* body,void* owner) {
    if(side>=2||!interaction()||epoch!=lifecycle.epoch||!currentExecution)return 0;
    const auto& offer=roundSourceOffers[side];
    if(offer.token!=source||offer.epoch!=epoch||!offer.worlds.matches(lifecycle.world,reinterpret_cast<uintptr_t>(world))||
       offer.input!=controllerGeneration)return 0;
    return acquireNativeInventoryPoseSource(epoch,side,source,world,body,owner);
}
uint64_t prepareRoundSourceResource100(uint64_t epoch,unsigned side,uint64_t source,uint64_t held,
    void* world,void* body,void* owner) {
    if(side>=2||!interaction()||epoch!=lifecycle.epoch||!currentExecution||!held)return 0;
    const auto offer=roundSourceOffers[side];
    if(offer.token!=source||offer.epoch!=epoch||
       !offer.worlds.matches(lifecycle.world,reinterpret_cast<uintptr_t>(world))||
       offer.input!=controllerGeneration||nativeHeldGripTicket(epoch,side)!=held||
       !nativeHandHoldsEntity(epoch,side,&offer.owner))return 0;
    return prepareNativeRoundResource100(epoch,side,source,held,world,body,owner,offer.owner,offer.body);
}
bool refreshRoundResource112(uint64_t epoch,void* world,void* body,void* owner,
    const EntityIdentity* ownerID,const EntityIdentity* bodyID) {
    if(!allowed()||epoch!=lifecycle.epoch||!currentExecution||!ownerID||!bodyID)return false;
    return refreshNativeRoundResource112(epoch,world,body,owner,*ownerID,*bodyID);
}
bool updateFineCylinderProbe118(uint64_t epoch,void* world,const EntityIdentity* gun,const Matrix* cylinder,
    void* body,void* actor,const EntityIdentity* round,const EntityIdentity* bodyID) {
    return gun&&cylinder&&round&&bodyID&&physicalSourceSessionActive()&&currentExecution&&interaction()&&
        epoch==lifecycle.epoch&&updateNativeFineCylinderProbe118(epoch,world,*gun,*cylinder,body,actor,*round,*bodyID);
}
bool updateRevolverRoundContact126(uint64_t epoch,void* world,const EntityIdentity* gun,const Matrix* cylinder) {
    return gun&&cylinder&&allowed()&&currentExecution&&interaction()&&epoch==lifecycle.epoch&&
        updateNativeRevolverRoundContact126(epoch,world,*gun,*cylinder);
}
void clearRevolverRoundContact126(uint64_t epoch,const EntityIdentity* gun) {
    if(gun&&allowed()&&currentExecution&&epoch==lifecycle.epoch)clearNativeRevolverRoundContact126(epoch,*gun);
}
bool updateShotgunRoundContact157(uint64_t epoch,void* world,const EntityIdentity* gun,unsigned part,const Matrix* bone){
    return gun&&bone&&allowed()&&currentExecution&&interaction()&&epoch==lifecycle.epoch&&
        updateNativeShotgunRoundContact157(epoch,world,*gun,part,*bone);
}
void clearShotgunRoundContact157(uint64_t epoch,const EntityIdentity* gun){
    if(gun&&allowed()&&currentExecution&&epoch==lifecycle.epoch)clearNativeShotgunRoundContact157(epoch,*gun);
}
bool readShotgunRoundContactProbe157(uint64_t epoch,unsigned* active,uint64_t* created,uint64_t* destroyed,uint64_t* queries){
    if(!active||!created||!destroyed||!queries)return false;*active=0;*created=*destroyed=*queries=0;
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch&&
        readNativeShotgunRoundContact157(epoch,*active,*created,*destroyed,*queries);
}
bool readShotgunRoundTouchProbe157(uint64_t epoch,unsigned* points,uint64_t* step){
    if(!points||!step)return false;*points=0;*step=0;
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch&&readNativeShotgunRoundTouch157(epoch,*points,*step);
}
bool captureGunContactProbe160(uint64_t epoch,unsigned source){
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch&&captureNativeGunContact160(epoch,source);
}
unsigned cylinderPalmProbe181(uint64_t epoch,uint64_t* hand,uint64_t* step){
    if(!hand||!step)return 0;*hand=*step=0;
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch?
        nativeCylinderPalmProbe181(epoch,*hand,*step):0;
}
bool updateRevolverChamberContact127(uint64_t epoch,const EntityIdentity* gun,unsigned chamber,bool occupied,const Matrix* bone) {
    return gun&&bone&&allowed()&&currentExecution&&interaction()&&epoch==lifecycle.epoch&&
        updateNativeRevolverChamberContact127(epoch,*gun,chamber,occupied,*bone);
}
bool readRevolverChamberContact127(uint64_t epoch,unsigned chamber,Matrix* body,uint64_t* queries) {
    return body&&queries&&allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch&&
        readNativeRevolverChamberContact127(epoch,chamber,*body,*queries);
}
unsigned readFineCylinderProbe118(uint64_t epoch,Matrix* pose,uint64_t* queries,uint64_t* created,uint64_t* destroyed,uint64_t* invalid,uint64_t* bodyQueries) {
    if(!pose||!queries||!created||!destroyed||!invalid||!bodyQueries||!allowed()||!physicalRoundSourceProbe())return 0;
    return readNativeFineCylinderProbe118(epoch,*pose,*queries,*created,*destroyed,*invalid,*bodyQueries);
}
bool readPumpContactProbe129(uint64_t epoch,Matrix* pose,uint64_t* queries,uint64_t* created,uint64_t* destroyed,uint64_t* invalid) {
    return pose&&queries&&created&&destroyed&&invalid&&allowed()&&currentExecution&&physicalRoundSourceProbe()&&
        epoch==lifecycle.epoch&&readNativePumpContact129(epoch,*pose,*queries,*created,*destroyed,*invalid);
}
bool readPumpHandProbe130(uint64_t epoch,Matrix* root,unsigned* tool,bool* warming) {
    if(!root||!tool||!warming)return false;*root=identity();*tool=0;*warming=false;
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch&&
        nativeHandToolObservation130(epoch,0,*tool,*warming)&&readNativeHandRoot(epoch,0,*root);
}
bool readPrivateHandDrive151(uint64_t epoch,unsigned side,Matrix* physical,Matrix* target,Vec3* velocity,Vec3* omega){
    if(!physical||!target||!velocity||!omega)return false;
    *physical=*target=identity();*velocity=*omega={};
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch&&
        readNativeHandDrive151(epoch,side,*physical,*target,*velocity,*omega);
}
int readPrivateHandRoute214(uint64_t epoch,unsigned side,const Matrix* goal,unsigned index,Matrix* point){
    if(!point)return -1;*point=identity();
    if(!goal||!allowed()||!currentExecution||!physicalRoundSourceProbe()||epoch!=lifecycle.epoch)return -1;
    return readNativePrivateHandRoute214(epoch,side,*goal,index,*point);
}
int readPrivateHandClearance214(uint64_t epoch,unsigned side,const Matrix* pose){
    return pose&&allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch?
        readNativePrivateHandClearance214(epoch,side,*pose):0;
}
bool readPrivateHandEscape214(uint64_t epoch,unsigned side,Matrix* goal){
    if(!goal)return false;*goal=identity();
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch&&
        readNativePrivateHandEscape214(epoch,side,*goal);
}
bool resetPrivateHandRoute214(uint64_t epoch,unsigned side){
    Matrix unused;
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch&&
        readNativePrivateHandRoute214(epoch,side,identity(),UINT_MAX-2,unused)==1;
}
bool readPrivateRoundCalibration175(uint64_t epoch,unsigned kind,Matrix* offset){
    if(!offset)return false;*offset=identity();
    if(kind>=2||!allowed()||!currentExecution||!interaction()||!physicalSourceSessionActive()||
       controllerGeneration!=UINT64_MAX||epoch!=lifecycle.epoch||
       nativeInventoryHandTool(epoch,0,controllerGeneration)!=kind+3)return false;
    OwnedControllerPose controller;Matrix handTarget,modelTarget,palm;
    const auto* p=nativeHandLandmarks[0];
    if(!controllers.readOwnedPose(epoch,lifecycle.world,controllerGeneration,0,GetTickCount64(),controller)||
       !palmFrame(p[0],p[1],p[2],p[3],palm)||
       !readPrivateRoundNominalTarget175(epoch,0,kind,handTarget,modelTarget))return false;
    return privateRoundCalibration175(controller.grip,multiply(controllerHandReference[0],inverseRigid(palm)),
        handTarget,modelTarget,*offset);
}
bool readPumpGripProbe136(uint64_t epoch,unsigned* phase,uint64_t* revision,bool* authoredWarm) {
    if(!phase||!revision||!authoredWarm)return false;*phase=0;*revision=0;*authoredWarm=false;
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&epoch==lifecycle.epoch&&
        readNativePumpGrip136(epoch,*phase,*revision,*authoredWarm);
}
bool readGlobalArgCountProbe137(uint64_t epoch,unsigned* count) {
    if(!count)return false;*count=0;
    if(!allowed()||!currentExecution||!physicalRoundSourceProbe()||epoch!=lifecycle.epoch||!lifecycle.entered)return false;
    // Fresh live engine singleton inside its native script callback. No
    // pointer is cached, resized or carried through a callback/world teardown.
    const auto pointer=[](uintptr_t address){uintptr_t value=0;std::memcpy(&value,reinterpret_cast<const void*>(address),sizeof(value));return value;};
    const auto manager=pointer(base+bvr::retail::script_manager);if(!manager)return false;
    const auto begin=pointer(manager+0xd0),end=pointer(manager+0xd8),capacity=pointer(manager+0xe0);
    if(!begin||end<begin||capacity<end||(end-begin)%32||(capacity-begin)%32||(capacity-begin)/32>4096)return false;
    *count=static_cast<unsigned>((end-begin)/32);
    static unsigned reports=0;if(reports++<8)log("Native global argument extent137: count=%u",*count);
    return true;
}
void clearFineCylinderProbe118(){if(allowed()&&physicalRoundSourceProbe())clearNativeFineCylinderProbe118();}
void finishRoundSourceScope(uint64_t scope) {
    if(ejectionCreation.spec().scope==scope){ejectionCreation.finishScope(scope);ejectionPrepared113={};}
    finishNativeRoundResourceScope100(scope);
    for(auto& event:roundSourceEvents)if(event.scope==scope)event={};
    for(unsigned side=0;side<2;++side) {
        auto& offer=roundSourceOffers[side];
        if(offer.token&&offer.scope==scope&&
           nativeInventoryPoseSourcePhase(side,offer.token)==InventoryPosePhase::Offered) {
            cancelNativeInventoryPoseSource(side,offer.token);offer={};
        }
    }
}
int progressRecoveredRoundGrip(uint64_t epoch,unsigned side,uint64_t body,
    const EntityIdentity* owner,unsigned kind) {
    EntityIdentity held;
    if(!owner||side>=2||kind>=2||!interaction()||epoch!=lifecycle.epoch||!currentExecution||
       !nativeHeldEntityIdentity(epoch,side,held)||held!=*owner)return -1;
    return progressNativeRecoveredRoundGrip(epoch,side,body,*owner,kind);
}
int progressWeaponGrip(uint64_t epoch,unsigned side,uint64_t body,
    const EntityIdentity* owner,unsigned kind) {
    EntityIdentity held;
    if(!owner||side>=2||kind>=2||!interaction()||epoch!=lifecycle.epoch||!currentExecution||
       !nativeHeldEntityIdentity(epoch,side,held)||held!=*owner)return -1;
    return progressNativeWeaponGrip(epoch,side,body,*owner,kind);
}
bool setHandTool(uint64_t token,unsigned side,unsigned kind) {
    // Support articulation is adopted only by the same-frame physical grip
    // transaction. A script tool hint cannot manufacture that handoff.
    if(!allowed()||token!=lifecycle.epoch||!validHandTool(side,kind)||
       kind==static_cast<unsigned>(HandTool::RevolverSupport))return false;
    // H1: the item handler publishes 0 for an empty hand on every update, and
    // a held mechanism publishes its grip from the player-state update; their
    // order within a frame is not fixed. Within one controller sample a later
    // generic 0 must not clear a deliberate non-zero publication. When that
    // owner stops publishing, the next sample's 0 clears it. (The input
    // generation is session-long and must not be used here: 1047f.)
    const auto& current=toolFrames[side];
    if(kind==0&&current.kind!=0&&current.epoch==token&&current.generation==controllerGeneration&&
       current.sample==toolPublicationSample)return true;
    // R88ad (ladderphysical 1932: the rail hold read back 0 on 6 of 14 climbing samples): the ladder state and the item
    // handler publish in different controller samples, so the item handler's generic 0 for an empty hand cleared the rail
    // hold between the ladder's own publications. A rail hold younger than 50 ms is kept against a generic 0; the ladder
    // ends it with VR_ReleaseHandTool (releaseHandTool below); a stopped publisher still expires (toolFrameLive).
    const bool rail=current.kind==static_cast<unsigned>(HandTool::LadderRailLeft)||current.kind==static_cast<unsigned>(HandTool::LadderRailRight);
    if(kind==0&&rail&&current.epoch==token&&current.generation==controllerGeneration){
        const auto now=GetTickCount64();
        if(now>=current.stamp&&now-current.stamp<=50)return true;
    }
    toolFrames[side]={kind,token,controllerGeneration,GetTickCount64(),toolPublicationSample};return true;
}
// R88ad: the publisher of `kind` ends it on that hand (other tools on the hand are left alone).
bool releaseHandTool(uint64_t token,unsigned side,unsigned kind) {
    if(!allowed()||token!=lifecycle.epoch||side>1||!kind)return false;
    auto& current=toolFrames[side];
    if(current.kind!=kind||current.epoch!=token)return false;
    current={0,token,controllerGeneration,GetTickCount64(),toolPublicationSample};return true;
}
bool roundInsertionReady(uint64_t token,uint64_t ticket,unsigned kind,unsigned chamber,bool eligible,const Matrix* target) {
    if(!target||!interaction()||token!=lifecycle.epoch||!ticket)return false;
    Matrix pose;const uint64_t frame=roundPose(token,kind,&pose);
    if(!frame)return false;
    if(kind==1&&nativePhysicalToolsEnabled())sampleSupportedShell(token,roundControllerSide(token,kind),eligible,*target,pose);
    {const unsigned gun=kind<2?gunControllerSide(token,kind):2;roundInsertion.zoneFrame=gun<2?GripZoneHeldLeft+gun:GripZoneWorld;}
    return roundInsertion.sample(token,ticket,kind,chamber,frame,GetTickCount64(),eligible,pose,*target);
}
// R13 aligned shotgun travel (round_insertion.h): the shell hand's tracked
// controller point drives the shell along the live port axis.
static bool roundTravelController(uint64_t token,Vec3& point) {
    ControllerFrame frame;
    const unsigned side=roundControllerSide(token,roundInsertion.kind());
    if(side>1||!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||!rigidMatrix(frame.grip))return false;
    point={frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]};
    // R37 U1 row 17: the socket comes from the gun's UNSHIFTED bones while the gun is drawn on
    // its controller (held render shift). The controller point is taken into that physics frame
    // (inverse of the last render's correction), so the travel depth is measured against the
    // socket the player sees.
    const unsigned gun=gunControllerSide(token,roundInsertion.kind());
    if(gun<2){const Vec3 moved=transform(inverseRigid(nativeHeldLastCorrection(token,gun)),point);if(finite(moved))point=moved;}
    return finite(point);
}
// R24 #17 (user on 1269: "I was hoping to see my hands animate/push the shell
// into the loading port when it does the manual shell insertion"): during the
// aligned travel the loading hand is drawn holding the cartridge where it now
// is on the socket axis, keeping the hand-to-cartridge relation it had when the
// cartridge aligned. Visual only (VR_HandDisplayRoot rules): no collision or
// input change, so the hand is never blocked by the port or the cylinder.
// 2026-11-13 (user: authored hand poses for inserting shells and bullets): as
// the cartridge travels in, the drawn hand changes from the carry pinch to the
// authored thumb push (Henri's own loading-clip push frame, thumb pad on the
// cartridge base; assets/custom-hand-poses.json round_push/shell_push), over the
// first 40 % of the travel to the commit depth, keeping the hand's roll about
// the cartridge. Visual only, like the rest of the travel display.
struct RoundTravelHand {uint64_t epoch=0;unsigned side=2;Matrix relation=identity(),push=identity();
    float startDepth=0;int pose=-1;bool valid=false;uint64_t began=0;} roundTravelHand;
// R88o (user on 1874, with photos: "when I rotate my hand before inserting the shell, the rotation of my hand
// also affects the hand pose. I like hand pose/rotation when I insert the shell when the shotgun is inverted.
// Same thing with the revolver"): the authored thumb push was turned about the cartridge to keep the carry
// pinch's roll (rollAlignAboutX), so the wrist's roll before the alignment chose the pose. The push is now
// locked to the gun: the hand (its wrist, 9-12 cm off the cartridge axis in round_push/shell_push) is turned
// to the gun's loading side: the side the cartridge itself lies off the bore line (the target's position minus
// the bore line through the model's muzzle marker, weapon_profiles.generated.h, along the live gun's barrel
// axis): outside the swung-out cylinder for the revolver, below the receiver for the shotgun's port. The live
// gun frame comes from cylinderAction / shotgunPumpSample. Without a fresh frame the R24 roll-keeping remains.
// (1877: the cylinder-centre swing used first pointed ~90 deg from where the chamber goes; tr-insertround.)
struct RoundPushSide {uint64_t epoch=0,stamp=0;Matrix weapon=identity();bool valid=false;} roundPushSide[2];
static bool roundPushAway(uint64_t token,unsigned kind,const Matrix& target,Vec3& away){
    if(kind>1)return false;
    const Vec3 axis{target.m[0],target.m[4],target.m[8]};
    const auto now=GetTickCount64();const auto& ref=roundPushSide[kind];
    if(!ref.valid||ref.epoch!=token||now<ref.stamp||now-ref.stamp>250||!rigidMatrix(ref.weapon))return false;
    const Matrix& muzzle=kind==0?revolverMuzzle:shotgunMuzzle;
    const Vec3 bore=transform(ref.weapon,{muzzle.m[3],muzzle.m[7],muzzle.m[11]});
    Vec3 barrel{ref.weapon.m[0],ref.weapon.m[4],ref.weapon.m[8]};
    if(!unit(barrel))return false;
    Vec3 raw=subtract({target.m[3],target.m[7],target.m[11]},bore);
    raw=subtract(raw,scaled(barrel,dot(raw,barrel)));
    const float along=dot(raw,axis);
    away=subtract(raw,scaled(axis,along));
    // A swing or offset under 5 mm off the axis does not name a side.
    if(!(dot(away,away)>.005f*.005f))return false;
    return unit(away);
}
// Tickets only. A begin attempt replaces them, and cancellation, completion
// or world replacement stops the underlying travel before they can be used.
struct ShellTravelOwner {uint64_t epoch=0,ticket=0;unsigned side=2;EntityIdentity gun{};} shellTravelOwner;
// R28 (1322 headset: "when the shell teleported to the 'push into loading
// port' phase, it took a second for the authored hand pose with the thumb
// push to be applied"; log: push=0.00, 0.22, 0.65, 1.00 over 1.5 s): the pose
// was blended in by travel progress, so a hand that had not pushed yet still
// showed the carry pinch. The thumb push belongs to the aligned state itself:
// it is eased in over 80 ms from the moment the round aligns.
static float roundTravelPushWeight(float){
    if(roundTravelHand.pose<0)return 0;
    const auto now=GetTickCount64();
    return roundTravelHand.began&&now>roundTravelHand.began?std::min(1.f,float(now-roundTravelHand.began)/80.f):0.f;
}
static Matrix roundTravelPose(const Matrix& target,float depth){
    Matrix pose=target;const Vec3 at=transform(target,{depth,0,0});
    pose.m[3]=at.x;pose.m[7]=at.y;pose.m[11]=at.z;return pose;
}
bool roundInsertionBeginTravel(uint64_t token,const Matrix* target) {
    Vec3 point;
    const bool begun=target&&interaction()&&token==lifecycle.epoch&&roundTravelController(token,point)&&
        roundInsertion.beginTravel(GetTickCount64(),*target,point);
    roundTravelHand={};shellTravelOwner={};
    if(begun){
        const unsigned kind=roundInsertion.kind(),side=roundControllerSide(token,kind);Matrix hand;
        if(kind==1){
            profileShellEntry();
            unsigned heldKind=2;EntityIdentity gun;
            if(side<2&&scriptGunDisplayOwner(token,heldKind,gun)&&heldKind==1)
                shellTravelOwner={token,nativeHeldGripTicket(token,side),side,gun};
        }
        if(side<2&&readNativeToolRoot(token,side,static_cast<unsigned>(kind==0?HandTool::RevolverRound:HandTool::ShotgunRound),hand)){
            // R37 U1 row 17: the relation is the hand AS DRAWN to the socket as drawn (both taken
            // into the gun's physics frame), not the trailing physical hand to the unshifted socket.
            Matrix drawnHand;
            if(readNativeLatchRoot(token,side,drawnHand)){
                const unsigned gun=gunControllerSide(token,kind);
                hand=gun<2?multiply(inverseRigid(nativeHeldLastCorrection(token,gun)),drawnHand):drawnHand;
            }
            Matrix relation=multiply(inverseRigid(roundTravelPose(*target,roundInsertion.travelDepth())),hand);
            if(rigidifyNearRigid(relation)){
                roundTravelHand={token,side,relation,relation,roundInsertion.travelDepth(),-1,true,GetTickCount64()};
                const unsigned pose=kind==0?customPose_round_push:customPose_shell_push;
                Matrix fingers[19],socket,push;Vec3 away{};
                const bool locked=customHandPose(pose,side,fingers,socket)&&roundPushAway(token,kind,*target,away)&&
                    lockRollAboutX(inverseRigid(socket),rotateVector(inverseRigid(*target),away),push);
                if(locked||(customHandPose(pose,side,fingers,socket)&&rollAlignAboutX(relation,inverseRigid(socket),push))){
                    roundTravelHand.push=push;roundTravelHand.pose=static_cast<int>(pose);
                }
                static unsigned lockReports=0;
                if(lockReports<24){++lockReports;log("Round push side: kind=%u side=%u locked=%d away=(%.3f,%.3f,%.3f)",kind,side,locked,away.x,away.y,away.z);}
            }
        }
    }
    static unsigned reports=0;
    if(reports<16){++reports;log("Round socket aligned: kind=%u begun=%d startDepth=%.4f handFollows=%d pushPose=%d",roundInsertion.kind(),begun,
        roundInsertion.travelDepth(),roundTravelHand.valid,roundTravelHand.pose);}
    return begun;
}
unsigned roundInsertionTravel(uint64_t token,uint64_t ticket,const Matrix* target,float* depth) {
    if(!depth)return 0;*depth=roundInsertion.travelDepth();
    if(!target||!interaction()||token!=lifecycle.epoch||!ticket){roundInsertion.cancelTravel();return 0;}
    Vec3 point;
    // A missed controller sample holds the shell (the grip owner still holds it).
    if(!roundTravelController(token,point))return roundInsertion.travelling()?1u:0u;
    const unsigned state=roundInsertion.travelSample(token,ticket,GetTickCount64(),*target,point,*depth);
    if(state&&roundTravelHand.valid&&roundTravelHand.epoch==token){
        const float weight=roundTravelPushWeight(*depth);
        Matrix relation=roundTravelHand.relation;
        if(weight>0&&!blendRigid(roundTravelHand.relation,roundTravelHand.push,weight,relation))relation=roundTravelHand.relation;
        // R37 U1 row 17: published on the gun (its holding hand's Newton body) and recomposed on the
        // gun as drawn every render (native_hands.cpp heldDisplayRoot).
        const Matrix root=multiply(roundTravelPose(*target,*depth),relation);
        const unsigned gun=gunControllerSide(token,roundInsertion.kind());
        if(gun>1||!setNativeHandDisplayPoseOnHeld(token,roundTravelHand.side,gun,root,roundTravelHand.pose,weight))
            setNativeHandDisplayPose(token,roundTravelHand.side,root,roundTravelHand.pose,weight);
        // R37 debug 2c row 17: the committing sample is the travel's last; its root ends with this update.
        if(state==2)endNativeHandDisplayRootAfterUpdate(token,roundTravelHand.side);
    }
    if(!state){
        if(roundTravelHand.valid&&roundTravelHand.epoch==token)clearNativeHandDisplayRoot(token,roundTravelHand.side);   // cancelled
        roundTravelHand={};
    }
    // Bounded troubleshooting (R13 #13): state changes and every 30th sample.
    static unsigned previous=99,samples=0,reports=0;
    if(reports<48&&(state!=previous||++samples%30==0)){
        ++reports;log("Round socket travel: kind=%u state=%u depth=%.4f along=%.4f lateral=%.4f commitDepth=%.4f push=%.2f",roundInsertion.kind(),
            state,*depth,roundInsertion.lastAlong,roundInsertion.lastLateral,RoundInsertion::travelCommitDepthFor(roundInsertion.kind()),
            roundTravelHand.valid?roundTravelPushWeight(*depth):-1.f);
    }
    previous=state;
    return state;
}
// R24 #17: the aligned travel's current depth (the start depth right after
// VR_RoundInsertionBeginTravel), so a script shows the round where it begins.
float roundInsertionTravelDepth(){return roundInsertion.travelling()?roundInsertion.travelDepth():0.f;}
// R13 display latch (native_hands.cpp): the display's mesh entity follows its
// anchor (0/1 hand, 2 tracking origin) at the next render.
bool latchDisplay(uint64_t token,unsigned anchor,const EntityIdentity* mesh) {
    return mesh&&allowed()&&token==lifecycle.epoch&&latchNativeDisplay(token,anchor,*mesh);
}
// R29 row 5 fixture probe (read-only): see readNativeCarriedProbe.
bool carriedDisplayProbe(uint64_t token,unsigned side,bool reset,float* item,float* hand,unsigned* measured) {
    if(item)*item=0;if(hand)*hand=0;if(measured)*measured=0;
    return allowed()&&token==lifecycle.epoch&&readNativeCarriedProbe(token,side,reset,item,hand,measured);
}
// R36 fixture probe (read-only): a physically held item and its hand as drawn vs the controller.
bool heldDrawnProbe(uint64_t token,unsigned side,bool reset,float* item,float* hand,unsigned* measured) {
    if(item)*item=0;if(hand)*hand=0;if(measured)*measured=0;
    return allowed()&&token==lifecycle.epoch&&readNativeHeldDrawnProbe(token,side,reset,item,hand,measured);
}
// R37 U0 fixture probe (read-only, test harness): see readNativeRenderTrace.
bool renderTraceConfigure(uint64_t token,unsigned side,const Vec3* itemLocal,unsigned reference) {
    return itemLocal&&allowed()&&token==lifecycle.epoch&&configureNativeRenderTrace(token,side,*itemLocal,reference);
}
bool renderTraceMesh(uint64_t token,unsigned side,const EntityIdentity* mesh,const Vec3* itemLocal){
    return mesh&&itemLocal&&physicalSourceSessionActive()&&token==lifecycle.epoch&&
        configureNativeRenderTrace(token,side,*itemLocal,1,mesh);
}
float renderTraceValue(uint64_t token,unsigned side,unsigned field) {
    return allowed()&&token==lifecycle.epoch?readNativeRenderTrace(token,side,field):-1.f;
}
bool renderTraceReset(uint64_t token,unsigned side) {
    return allowed()&&token==lifecycle.epoch&&resetNativeRenderTrace(token,side);
}
// R38 A3c item 10 fixture probe (read-only, private sessions only): see measureMirrorBones (native_hands.cpp).
bool mirrorBonesConfigure(uint64_t token,unsigned side){
    return allowed()&&physicalSourceSessionActive()&&token==lifecycle.epoch&&configureNativeMirrorBones(token,side);
}
float mirrorBonesValue(uint64_t token,unsigned tool,unsigned field){
    return allowed()&&token==lifecycle.epoch?readNativeMirrorBones(token,tool,field):-1.f;
}
bool mirrorBonesReset(uint64_t token){
    if(!allowed()||token!=lifecycle.epoch)return false;resetNativeMirrorBones(token);return true;
}
// R37 U5 row 18 fixture probe (read-only, background test only): a skinned display AS DRAWN.
bool skinProbeConfigurePoint(uint64_t token,const EntityIdentity* mesh,const NativeString* tip,
                             const NativeString* farBone,const NativeString* spool,const Vec3* spoolLocal) {
    wchar_t flag[4]{};
    if(!mesh||!tip||!farBone||!spool||!allowed()||token!=lifecycle.epoch||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    char names[3][64]{};const NativeString* in[3]{tip,farBone,spool};
    for(unsigned i=0;i<3;++i){const char* text=nullptr;size_t length=0;
        if(!sourceStringView(in[i],63,text,length)||!length)return false;std::memcpy(names[i],text,length);}
    return configureNativeSkinProbe(token,*mesh,names[0],names[1],names[2],spoolLocal?*spoolLocal:Vec3{});
}
bool skinProbeConfigure(uint64_t token,const EntityIdentity* mesh,const NativeString* tip,const NativeString* farBone,const NativeString* spool){
    return skinProbeConfigurePoint(token,mesh,tip,farBone,spool,nullptr);
}
float skinProbeValue(uint64_t token,unsigned field){return allowed()&&token==lifecycle.epoch?readNativeSkinProbe(token,field):-1.f;}
bool skinProbeReset(uint64_t token){return allowed()&&token==lifecycle.epoch&&resetNativeSkinProbe(token);}
// R37 U3 row 8 fixture probe (read-only): the drawn trigger index (native_hands.cpp fields).
float indexProbeValue(uint64_t token,unsigned side,unsigned field) {
    return allowed()&&token==lifecycle.epoch?readNativeIndexProbe(token,side,field):-1.f;
}
bool indexProbeReset(uint64_t token,unsigned side) {
    return allowed()&&token==lifecycle.epoch&&resetNativeIndexProbe(token,side);
}
unsigned privateRenderCadenceProbe(){return allowed()&&physicalRoundSourceProbe()?privateRenderCadence():0u;}
bool markRevolverSprintProbe(uint64_t token,int32_t update,bool running){
    return allowed()&&physicalRoundSourceProbe()&&markPrivateRevolverSprint(token,update,running);
}
// R36 fixture probe (read-only): the drawn hand model matrix (readNativeDrawnHandRoot).
bool drawnHandRootProbe(uint64_t token,unsigned side,Matrix* root) {
    if(!root)return false;*root=identity();
    return allowed()&&token==lifecycle.epoch&&readNativeDrawnHandRoot(token,side,*root);
}
// R36 fixture probe (read-only): see readNativeShotgunDrawnProbe.
bool shotgunDrawnProbe(uint64_t token,bool reset,unsigned* renders,float* spread,float* along,float* frame) {
    if(renders)*renders=0;if(spread)*spread=0;if(along)*along=0;if(frame)*frame=0;
    return allowed()&&token==lifecycle.epoch&&readNativeShotgunDrawnProbe(token,reset,renders,spread,along,frame);
}
bool handPresentProbe(uint64_t token,unsigned side,bool reset,unsigned* renders,unsigned* hidden,unsigned* bodies,float* jump,float* offset) {
    if(renders)*renders=0;if(hidden)*hidden=0;if(bodies)*bodies=0;if(jump)*jump=0;if(offset)*offset=0;
    return allowed()&&token==lifecycle.epoch&&readNativePresentProbe(token,side,reset,renders,hidden,bodies,jump,offset);
}
bool itemGripFingerProbe(uint64_t token,unsigned side,bool reset,unsigned* renders,unsigned* curlRenders,float* maxDiff) {
    if(renders)*renders=0;if(curlRenders)*curlRenders=0;if(maxDiff)*maxDiff=0;
    return allowed()&&token==lifecycle.epoch&&readNativeItemGripProbe(token,side,reset,renders,curlRenders,maxDiff);
}
bool pumpPresentProbe(uint64_t token,bool reset,unsigned* renders,float* hand,float* travel) {
    if(renders)*renders=0;if(hand)*hand=0;if(travel)*travel=0;
    return allowed()&&token==lifecycle.epoch&&readNativePumpProbe(token,reset,renders,hand,travel);
}
void roundInsertionEndTravel(uint64_t token,bool committed) {
    if(!allowed()||token!=lifecycle.epoch)return;
    if(committed)roundInsertion.finishTravel();else roundInsertion.cancelTravel();
    roundTravelHand={};
}
bool cylinderOpen(const Matrix* local) {
    if(!allowed()||!local||!rigidMatrix(*local))return false;
    Matrix open;if(!mechanismPose(4,0,open))return false;
    const Vec3 delta{local->m[3]-open.m[3],local->m[7]-open.m[7],local->m[11]-open.m[11]};
    // Bone locals are centimetres. The admission window is three millimetres.
    return dot(delta,delta)<.3f*.3f;
}
bool shotgunLoadingPose(Matrix* local) {
    if(!local)return false;*local=identity();
    if(!allowed())return false;*local=shotgunLoadingMouth164;return true;
}
bool shotgunLoadingFlap164(uint64_t epoch,void* world,const EntityIdentity* gun,bool permitted,float current,float* next){
    if(!next)return false;*next=current;
    return gun&&allowed()&&currentExecution&&epoch==lifecycle.epoch&&
        updateNativeShotgunLoadingFlap164(epoch,world,*gun,permitted,current,*next);
}
bool shotgunLinkedCheckPose(unsigned part,Matrix* local) {
    if(!local)return false;*local=identity();
    return allowed()&&part<4&&mechanismPose(12+2*part,0,*local);
}
bool shotgunReceiverLocal(unsigned part,float progress,Matrix* local) {
    if(!local)return false;*local=identity();
    return allowed()&&shotgunReceiverPose(part,progress,*local);
}
bool shotgunReturnLocal(unsigned part,float progress,Matrix* local) {
    if(!local)return false;*local=identity();
    return allowed()&&shotgunReturnPose(part,progress,*local);
}
bool shotgunHammerLocal(float progress,Matrix* local) {
    if(!local)return false;*local=identity();
    return allowed()&&shotgunHammerPose(progress,*local);
}
bool revolverPose(bool closing,float progress,float angle,Matrix* cylinder,Matrix* release) {
    if(!cylinder||!release)return false;*cylinder=*release=identity();
    return allowed()&&revolverMechanismPose(closing,progress,angle,*cylinder,*release);
}
bool cylinderContact167(uint64_t epoch,const EntityIdentity* gun,const Matrix* parent,const Matrix* frame,bool active){
    return allowed()&&currentExecution&&epoch==lifecycle.epoch&&gun&&parent&&frame&&
        updateNativeCylinderHandContact167(epoch,*gun,*parent,*frame,active&&interaction());
}
bool cylinderTravel167(uint64_t epoch,const EntityIdentity* gun,bool closing,float current,float wanted,
    float angle,const Matrix* parent,float* accepted){
    if(!accepted)return false;*accepted=current;
    return interaction()&&currentExecution&&epoch==lifecycle.epoch&&gun&&parent&&
        nativeCylinderTravel167(epoch,*gun,closing,current,wanted,angle,*parent,*accepted);
}
float revolverDuration(bool closing){return allowed()?revolverManualSeconds168[closing?1:0]:0;}
int cylinderTurnInput(uint64_t epoch,const EntityIdentity* gun,bool eligible,const Matrix* weapon,const Matrix* cylinder,float* partial,unsigned* audio){
    if(!partial||!audio)return 0;
    *partial=0;*audio=0;
    unsigned kind=2;EntityIdentity owner{};
    const unsigned primary=gunControllerSide(epoch,0);
    if(!currentExecution||!interaction()||epoch!=lifecycle.epoch||!eligible||primary>1||!gun||
       !weapon||!rigidMatrix(*weapon)||!cylinder||!rigidMatrix(*cylinder)||
       !scriptGunDisplayOwner(epoch,kind,owner)||kind!=0||owner!=*gun){cylinderTurn.clear();return 0;}
    const unsigned side=1-primary;
    const auto now=GetTickCount64();
    ControllerFrame input;Vec3 palm;
    if(!controllers.read(epoch,lifecycle.world,controllerGeneration,side,now,input)||
       !readNativeHandPoint(epoch,side,-1,palm)){cylinderTurn.clear();return 0;}
    const auto inverse=inverseRigid(*weapon);
    const Vec3 centre{cylinder->m[3],cylinder->m[7],cylinder->m[11]};
    const Vec3 axis{cylinder->m[0],cylinder->m[4],cylinder->m[8]};
    Vec3 hit{};const bool contact=nativeCylinderTurnContact(epoch,*gun,&hit,true,cylinderTurn.holding()&&input.squeeze>=.28f);
    const Vec3 contactRadius=rotateVector(inverse,subtract(hit,centre));
    const auto tracked=multiply(inverse,input.grip);
    const bool wasHeld=cylinderTurn.holding(),wasArmed=cylinderTurn.armed();
    const int turn=cylinderTurn.sample(epoch,*gun,side,input.ticket,now,input.squeeze,contact,
        rotateVector(inverse,subtract(palm,centre)),rotateVector(inverse,axis),*partial,&tracked,input.prediction,&contactRadius);
    *audio=static_cast<unsigned>(cylinderTurn.audio());
    if(privatePhysicalRoundSourceFrame()&&(contact||input.squeeze>=.72f||turn)){
        static unsigned samples=0;
        if(++samples<=1000 && (samples%10==1||turn||wasHeld!=cylinderTurn.holding()||wasArmed!=cylinderTurn.armed()))
            log("Cylinder turn sample: contact=%d travel=%g detent=%d armed=%d held=%d strike=%d squeeze=%g frame=%llu wristAxis=(%g,%g,%g)",
                contact,*partial,turn,cylinderTurn.armed(),cylinderTurn.holding(),cylinderTurn.slapContact(epoch,*gun),input.squeeze,
                (unsigned long long)input.ticket,tracked.m[4],tracked.m[5],tracked.m[6]);
    }
    return turn;
}
bool cylinderTurnReady(uint64_t epoch,const EntityIdentity* gun){
    return currentExecution&&interaction()&&epoch==lifecycle.epoch&&gun&&nativeCylinderTurnContact(epoch,*gun);
}
unsigned cylinderAction(uint64_t token,const EntityIdentity* owner,bool open,bool moving,bool leftFree,
    const Matrix* weapon,const Matrix* release,const Matrix* cylinder,bool permitted) {
    ControllerFrame right,left;
    const unsigned holdingSide=gunControllerSide(token,0);
    if(holdingSide>1||!interaction()||token!=lifecycle.epoch||!owner||!weapon||!release||!cylinder||
       !rigidMatrix(*weapon)||!rigidMatrix(*release)||!rigidMatrix(*cylinder)||
       !controllers.read(token,lifecycle.world,controllerGeneration,holdingSide,GetTickCount64(),right)) {
        cylinderGesture.clear();return 0;
    }
    unsigned ownerKind=2;EntityIdentity actualOwner;
    if(!scriptGunDisplayOwner(token,ownerKind,actualOwner)||ownerKind!=0||actualOwner!=*owner)return 0;
    // R88o: the live revolver frame for the push pose's loading side (roundInsertionBeginTravel).
    roundPushSide[0]={token,GetTickCount64(),*weapon,true};
    if(!permitted){revolverSupportPresentation={};cylinderGesture.clear();weaponSecondary.deny(token,*owner);return 0;}
    // R28 (user 2026-11-14: "I'd like the 'press B to reload' controller bind
    // to be removed. Reloading the revolver should be made using the gesture
    // only, as it keeps interfering with my sprint controller bind."): B no
    // longer opens the cylinder. The flick (open/close) and the off-hand push
    // (close) are the cylinder controls; B is Run in every context.
    const bool button=false;
    const unsigned operatingSide=1-holdingSide;
    Vec3 tip{},palm{};const bool leftValid=controllers.read(token,lifecycle.world,controllerGeneration,operatingSide,GetTickCount64(),left)&&
        readNativeHandPoint(token,operatingSide,1,tip)&&readNativeHandPoint(token,operatingSide,-1,palm);
    const Matrix inverse=inverseRigid(*weapon);
    const Vec3 closed{revolverCylinderRest.m[3],revolverCylinderRest.m[7],revolverCylinderRest.m[11]};
    const Vec3 opened=transform(inverse,{cylinder->m[3],cylinder->m[7],cylinder->m[11]});
    const Vec3 lever=transform(inverse,{release->m[3],release->m[7],release->m[11]});
    const bool physical199=nativePhysicalToolsEnabled();Vec3 velocity{},physicalOmega199{},localOmega199{};
    const bool physicalCurrent199=!physical199||(nativePhysicalHandTicket(token,holdingSide)&&
        nativeHandPointMotion113(token,holdingSide,{weapon->m[3],weapon->m[7],weapon->m[11]},velocity,physicalOmega199));
    // R88d (user on 1828: the flick stopped responding in a new game; it worked in the 120 Hz test
    // range): the mean angular velocity of the tracked grip over this update interval (the rotation
    // between consecutive controller samples over their display-time gap), so a 20-40 ms wrist snap
    // is measured whole at 60 Hz updates too (cylinder_gesture.h). The runtime's instantaneous value
    // remains the fallback when no adjacent sample exists (first sample, gap > 40 ms, new owner).
    struct FlickPrevious {uint64_t epoch=0,ticket=0;int64_t prediction=0;unsigned side=2;Matrix grip{};bool valid=false;};
    static FlickPrevious flickPrevious;
    Vec3 flickOmega=right.angularVelocity;bool intervalMean=false;float gripSpeed=-1.f;   // R88u: stroke diagnostics
    if(right.ticket!=flickPrevious.ticket||!flickPrevious.valid){
        if(flickPrevious.valid&&flickPrevious.epoch==token&&flickPrevious.side==holdingSide&&
           right.prediction>flickPrevious.prediction&&right.prediction-flickPrevious.prediction<=40000000&&
           rigidMatrix(right.grip)&&rigidMatrix(flickPrevious.grip)){
            const float dt=static_cast<float>(right.prediction-flickPrevious.prediction)*1e-9f;
            const Vec3 r=worldRotationVector(flickPrevious.grip,right.grip);
            flickOmega={r.x/dt,r.y/dt,r.z/dt};intervalMean=finite(flickOmega);
            if(!intervalMean)flickOmega=right.angularVelocity;
            const Vec3 moved{right.grip.m[3]-flickPrevious.grip.m[3],right.grip.m[7]-flickPrevious.grip.m[7],right.grip.m[11]-flickPrevious.grip.m[11]};
            gripSpeed=std::sqrt(dot(moved,moved))/dt;if(!std::isfinite(gripSpeed))gripSpeed=-1.f;
        }
        flickPrevious={token,right.ticket,right.prediction,holdingSide,right.grip,rigidMatrix(right.grip)&&right.prediction>0};
    }
    // R88o (user on 1874: "I can't open nor close my revolver cylinder when near the holster
    // position. I should be able to"): the R88d hip-zone flick block is removed. A flick opening the
    // cylinder on the way to the holster is closed by the holster itself (BunkerVRCloseForHolster,
    // revolver_mechanism.hps: the native close indexing and sound before the deposit).
    // R38 A3: the holding hand's frame and roll sense (mirrored wrist motion on the left).
    const bool angularValid=cylinderFlickIntent199(physical199,physicalCurrent199,right.motionValid,
        right.grip,*weapon,flickOmega,localOmega199,holdingSide);
    // A value-only copy observes the former selector at the same input/owner
    // boundary. It never publishes an action or retains any engine address.
    CylinderAction shadow199=CylinderAction::None;const auto now199=GetTickCount64();
    const bool witness199=physicalSourceSessionActive()&&physical199&&physicalCurrent199;
    if(witness199){
        auto shadow=cylinderGesture;
        Vec3 shadowOmega=rotateVector(inverse,physicalOmega199);if(holdingSide==0)shadowOmega.x=-shadowOmega.x;   // R38 A3 roll sense
        shadow199=shadow.sample(token,*owner,right.ticket,now199,open,moving,leftFree&&leftValid,
            leftValid?left.trigger:0,transform(inverse,tip),transform(inverse,palm),lever,closed,opened,
            true,shadowOmega,true,false,holdingSide,right.trigger);
    }
    const Vec3 pushSource=physical199?Vec3{left.grip.m[3],left.grip.m[7],left.grip.m[11]}:palm;
    const auto action=cylinderGesture.sample(token,*owner,right.ticket,now199,open,moving,leftFree&&leftValid,
        leftValid?left.trigger:0,transform(inverse,tip),transform(inverse,pushSource),lever,closed,opened,
        angularValid,localOmega199,physical199,
        nativePhysicalToolsEnabled()&&open&&!moving&&leftFree&&leftValid&&left.squeeze<.28f&&left.trigger<.28f&&
            !cylinderTurn.slapContact(token,*owner)&&nativeCylinderPressure167(token,*owner),holdingSide,right.trigger,
        right.prediction,intervalMean,
        // R88u (cylinder_gesture.h): no flick in the first 0.5 s of a hold (draw/pickup; the gesture is cleared while
        // the revolver is not in a hand, and the hold key changes with a new hold), none opposite within 0.9 s.
        true,nativeHeldGripTicket(token,holdingSide),gripSpeed);
    // R87: every completed or accepted roll stroke that reached half the flick peak is
    // logged (bounded), so a headset session shows which flick gate refused an attempt.
    {
        static uint64_t loggedStroke=0;static unsigned strokeLogs=0;
        const auto serial=cylinderGesture.strokeSerial();const auto& stroke=cylinderGesture.lastStroke();
        if(serial!=loggedStroke){
            loggedStroke=serial;
            // R88u: 160 (the 1906 finished-game log reached the 80 bound) and the lockout diagnostics.
            if(stroke.peak>=.5f*cylinderFlickPeak&&strokeLogs<160){
                ++strokeLogs;
                log("BunkerVR cylinder stroke: open=%d sign=%d peak=%.2f swept=%.3f samples=%u accepted=%d side=%u mean=%d lock=%u linMean=%.2f offAxisMean=%.2f msSinceAcquire=%d msSinceAccept=%d msSinceTrigger=%d",
                    open,stroke.sign,stroke.peak,stroke.swept,stroke.samples,stroke.accepted,holdingSide,int(intervalMean),
                    stroke.lock,stroke.linMean,stroke.offAxisMean,stroke.msSinceAcquire,stroke.msSinceAccept,stroke.msSinceTrigger);
            }
        }
    }
    const auto accepted=button&&!open&&!moving?CylinderAction::ButtonOpen:action;
    revolverSupportPresentation=(!open&&!moving&&leftFree&&leftValid&&accepted==CylinderAction::None)?
        RevolverSupportPresentation{token,controllerGeneration,now199,*owner,operatingSide}:RevolverSupportPresentation{};
    if(witness199&&angularValid&&!button&&accepted==CylinderAction::None&&
       (shadow199==CylinderAction::FlickOpen||shadow199==CylinderAction::FlickClosed)){
        static unsigned reports199=0;if(reports199++<32)log("Private cylinder intent199: oldAction=%u accepted=0 trackedLocalX=%g physicalLocalX=%g",
            static_cast<unsigned>(shadow199),localOmega199.x,rotateVector(inverse,physicalOmega199).x);
    }
    static unsigned reports=0;
    if(accepted!=CylinderAction::None&&physicalSourceSessionActive()&&reports++<32)
        log("Native cylinder input116: action=%u physical=%d angularValid=%d localOmegaX=%g",
            static_cast<unsigned>(accepted),physical199,angularValid,localOmega199.x);
    return static_cast<unsigned>(accepted);
}
bool shotgunPumpLocal(float position,Matrix* out) {
    if(!out)return false;*out=identity();return allowed()&&shotgunPumpPose(position,*out);
}
bool shotgunEjectLocal(float progress,Matrix* out,Vec3* kick) {
    if(!out||!kick)return false;*out=identity();*kick={};return allowed()&&shotgunEjectPose(progress,*out,*kick);
}
bool shotgunPumpHeld(uint64_t token,const EntityIdentity* owner) {
    ControllerFrame left;
    const unsigned holdingSide=gunControllerSide(token,1);
    const bool side=holdingSide<2,live=interaction()&&token==lifecycle.epoch&&owner;
    const bool input=side&&live&&controllers.read(token,lifecycle.world,controllerGeneration,1-holdingSide,GetTickCount64(),left);
    const bool held=input&&nativePumpGripHeld136(token,*owner);
    // R24 r24h: the slide was held 24 updates and then reported not held with no
    // native release or clear logged. Record each change with its parts (bounded).
    static bool last=false;static unsigned changes=0;
    if(held!=last&&changes<24){
        ++changes;unsigned phase=0;uint64_t revision=0;bool warm=false;
        const bool read=readNativePumpGrip136(token,phase,revision,warm);
        log("Pump held change: held=%d side=%u interaction=%d input=%d nativeRead=%d phase=%u revision=%llu authoredWarm=%d liveBits=0x%x",
            held,holdingSide,live,input,read,phase,static_cast<unsigned long long>(revision),warm,nativePumpLiveBits136());
    }
    last=held;
    return held;
}
bool physicalMechanismBusy139(uint64_t token,unsigned side){return interaction()&&token==lifecycle.epoch&&side<2&&nativePhysicalMechanismBusy139(token,side);}
bool pumpWithdrawalProbe148(uint64_t token,Vec3* normal,Vec3* travel){
    if(!normal||!travel)return false;*normal=*travel={};
    return allowed()&&currentExecution&&physicalRoundSourceProbe()&&token==lifecycle.epoch&&readNativePumpWithdrawal148(token,*normal,*travel);
}
bool shotgunPumpSample(uint64_t token,const EntityIdentity* owner,bool eligible,const Matrix* weapon,
    const Matrix* parent,float current,float* position) {
    if(!position)return false;*position=current;ControllerFrame left;
    const unsigned holdingSide=gunControllerSide(token,1);
    if(holdingSide>1||!interaction()||token!=lifecycle.epoch||!owner||!weapon||!parent||!rigidMatrix(*weapon))return false;
    // R88o: the live shotgun frame for the push pose's loading side (roundInsertionBeginTravel).
    roundPushSide[1]={token,GetTickCount64(),*weapon,true};
    if(!controllers.read(token,lifecycle.world,controllerGeneration,1-holdingSide,GetTickCount64(),left))return false;
    // The native backend claims the original physical press, adopts/warms the
    // actual authored collider, and reads collision-displaced motion. No raw
    // controller point or requested hand-tool value can complete a stroke.
    return sampleNativePumpGrip136(token,*owner,*parent,current,eligible,*position);
}
bool updatePumpContact129(uint64_t epoch,const EntityIdentity* gun,const Matrix* bone) {
    return gun&&bone&&allowed()&&currentExecution&&epoch==lifecycle.epoch&&
        updateNativePumpContact129(epoch,*gun,*bone);
}
void clearPumpContact129(uint64_t epoch,const EntityIdentity* gun) {
    if(gun&&allowed()&&currentExecution&&epoch==lifecycle.epoch)clearNativePumpContactScript129(epoch,*gun);
}
bool pumpContactReady129(uint64_t epoch,const EntityIdentity* gun,const Matrix* parent,float current) {
    if(!gun||!parent||!interaction()||!currentExecution||epoch!=lifecycle.epoch||
       !std::isfinite(current)||current<0||current>1)return false;
    if(nativePumpGripHeld136(epoch,*gun))return true;
    return nativePumpContactReady129(epoch,*gun,*parent);
}
bool roundEjection(uint64_t token,const Matrix* weapon,const Matrix* socket,const Vec3* kick,Vec3* velocity,Vec3* angular) {
    if(!velocity||!angular)return false;*velocity=*angular={};ControllerFrame right;
    unsigned kind=2;EntityIdentity item;
    if(!scriptGunDisplayOwner(token,kind,item))return false;
    const unsigned side=gunControllerSide(token,kind);
    if(side>1||!interaction()||token!=lifecycle.epoch||!weapon||!socket||!kick||!rigidMatrix(*weapon)||!rigidMatrix(*socket)||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),right)||!right.motionValid)return false;
    const Vec3 offset{weapon->m[3]-right.grip.m[3],weapon->m[7]-right.grip.m[7],weapon->m[11]-right.grip.m[11]};
    const Vec3 spin=cross(right.angularVelocity,offset);
    const Vec3 moving{right.velocity.x+spin.x,right.velocity.y+spin.y,right.velocity.z+spin.z};
    EjectionMotion motion;
    if(!weaponEjection(*weapon,multiply(inverseRigid(*weapon),*socket),moving,right.angularVelocity,*kick,motion))return false;
    *velocity=motion.velocity;*angular=right.angularVelocity;return true;
}
bool roundEjectionAtPoint(uint64_t token,const Matrix* weapon,const Matrix* socket,const Vec3* kick,
                          const Vec3* point,Vec3* velocity,Vec3* angular) {
    if(velocity)*velocity={};if(angular)*angular={};
    if(!point||!socket||!finite(*point))return false;
    // Newton's linear velocity belongs to the body's actual mass centre.
    // Preserve the native socket's orientation/kick, changing only the point
    // at which the existing rigid-motion translation is evaluated.
    Matrix centre=*socket;centre.m[3]=point->x;centre.m[7]=point->y;centre.m[11]=point->z;
    return roundEjection(token,weapon,&centre,kick,velocity,angular);
}
#include "round_ejection_bridge.inc"
// The holding hand occupies one side of the lantern: an off-hand resting
// against it measures ~15 cm palm-to-lantern-centre (hand bodies collide).
constexpr float lanternCordRingRadius=.05f; // lantern zone: GripTune::LanternCordZone
// R87 (user on R26HJ 1783: the ripcord is hard to pull with the LEFT hand while the flashlight
// is in the right hand; the native side is fine). Always-on record, 80 lines per session at
// most: per pull attempt, why it ended or a press was refused, tracked/physical/anchored at
// that step, pull-root holds during a hand-tool switch, the stroke length and jump at a drop,
// the largest controller-grip-to-physical-palm gap while held (a blocked hand grows it; the
// unblocked baseline is the fixed grip-to-palm offset of a few cm) and the charge count.
struct CordAttempt {bool active=false;unsigned side=2,charges=0,steps=0,rootHolds=0,rootLost=0;
    float maxLength=0,maxGap=0;uint64_t start=0;} cordAttempt;
unsigned cordAttemptLines=0;
// An anchored pull keeps the pulling hand's last valid physical root for at most 50 ms
// (6 updates) while the native root is unavailable (hand-tool rebuild) instead of dropping
// the cord. Values only: same epoch, input generation, lantern owner and hand.
struct CordRootHold {uint64_t epoch=0,generation=0,stamp=0;EntityIdentity owner{};unsigned side=2,uses=0;Matrix root=identity();} cordRootHold;
static const char* cordEndName(CordEnd end){
    switch(end){case CordEnd::Ineligible:return "ineligible";case CordEnd::Released:return "released";
        case CordEnd::Jump:return "jump";case CordEnd::Short:return "short";case CordEnd::Stale:return "stale";
        case CordEnd::Missed:return "missed";default:return "cleared";}
}
static void endCordAttempt(const char* reason,bool tracked,bool physical,bool anchored,bool rootHeld,
    float length,float jump,float threshold){
    if(!cordAttempt.active)return;
    if(cordAttemptLines<80){++cordAttemptLines;
        log("BunkerVR cord attempt end: side=%u reason=%s tracked=%d physical=%d anchored=%d rootHeld=%d length=%.3f jump=%.3f "
            "threshold=%.3f maxLength=%.3f charges=%u steps=%u rootHolds=%u rootLost=%u maxGripToPalm=%.3f ms=%llu",
            cordAttempt.side,reason,tracked,physical,anchored,rootHeld,length,jump,threshold,cordAttempt.maxLength,
            cordAttempt.charges,cordAttempt.steps,cordAttempt.rootHolds,cordAttempt.rootLost,cordAttempt.maxGap,
            static_cast<unsigned long long>(GetTickCount64()-cordAttempt.start));}
    cordAttempt={};
}
unsigned updateLanternCord(uint64_t token,const EntityIdentity* owner,bool eligible,const Matrix* lantern,const Matrix* parent) {
    // Batch D-b: the lantern hand is lanternSide; the other hand pulls the cord.
    const unsigned lanternHand=lanternSide(token),cordHand=1-lanternHand;
    static const auto range=authoredCordTravel(true);
    ControllerFrame left,right;Matrix idle[6],world[6];
    if(!allowed()||token!=lifecycle.epoch||!owner||!lantern||!parent||!rigidMatrix(*lantern)||!range.valid||
       !authoredCordPose(0,0,idle)||!cordWorldFrames(*parent,idle,world)){cordGesture.clear();cordFrame={};return 0;}
    if(cordFrame.epoch!=token||cordFrame.owner!=*owner)cordFrame={};
    const bool wasHeld=cordFrame.held;
    cordFrame.epoch=token;cordFrame.owner=*owner;cordFrame.stamp=GetTickCount64();cordFrame.valid=true;
    cordFrame.held=false;
    for(unsigned i=0;i<6;++i)cordFrame.local[i]=idle[i];
    if(!interaction()||!controllers.read(token,lifecycle.world,controllerGeneration,lanternHand,GetTickCount64(),left)) {
        if(wasHeld)endCordAttempt("lantern-input",false,false,cordFrame.contact.active(),false,0,0,0);
        cordGesture.clear();cordFrame.contact.clear();cordFrame.ringValid=false;return 0;
    }
    Vec3 finger;Matrix physicalRoot;
    bool physical=readNativePullRoot(token,cordHand,physicalRoot),rootHeld=false;
    const bool anchored=cordFrame.contact.active();
    {const auto now=GetTickCount64();
     if(physical)cordRootHold={token,controllerGeneration,now,*owner,cordHand,0,physicalRoot};
     else if(anchored){
         if(cordRootHold.epoch==token&&cordRootHold.generation==controllerGeneration&&cordRootHold.owner==*owner&&
            cordRootHold.side==cordHand&&now>=cordRootHold.stamp&&now-cordRootHold.stamp<=50&&cordRootHold.uses<6){
             physicalRoot=cordRootHold.root;physical=rootHeld=true;++cordRootHold.uses;
             if(cordAttempt.active)++cordAttempt.rootHolds;
         }else if(cordAttempt.active)++cordAttempt.rootLost;
     }}
    const bool tracked=controllers.read(token,lifecycle.world,controllerGeneration,cordHand,GetTickCount64(),right)&&
        (anchored?(physical&&cordFrame.contact.sample(token,controllerGeneration,*owner,GetTickCount64(),physicalRoot,finger)):
        (readNativeHandPoint(token,cordHand,1,finger)||readCordInputPoint(finger)));
    const Matrix inverse=inverseRigid(*lantern);
    const Vec3 origin=transform(inverse,{world[0].m[3],world[0].m[7],world[0].m[11]});
    const Vec3 rest=transform(inverse,transform(world[5],lanternRingCenter));
    // Gripping anywhere on the lantern with the free hand takes
    // the ring. The lantern body is centred on the entity origin (mesh bounds
    // about 8.6 cm across), so "on the lantern" is the palm within 18 cm of the
    // origin (including against the holding hand) or the fingertip within 5 cm
    // of the ring.
    bool reach=false;
    if(tracked&&!anchored) {
        // R17: the palm and all five fingertips; any inside the zone takes the
        // ring. The pull itself still follows the index fingertip (the cord's
        // authored grip then puts the ring in the hand).
        HandPoints hand;readNativeHandPoints(token,cordHand,hand);
        if(!hand.valid[HandPoints::palm]){hand.point[HandPoints::palm]={right.grip.m[3],right.grip.m[7],right.grip.m[11]};hand.valid[HandPoints::palm]=true;}
        if(!hand.valid[HandPoints::indexTip]){hand.point[HandPoints::indexTip]=finger;hand.valid[HandPoints::indexTip]=true;}
        const Vec3 palm=hand.point[HandPoints::palm];
        // A body holster owns its zone: the wide lantern volume never takes a
        // press made inside one (e.g. drawing the watch beside the lantern).
        // R88l: only a zone with an eligible draw/stow for this hand (zoneEligibleRecently) owns its press.
        bool holster=false;const auto zoneNow=GetTickCount64();
        for(unsigned i=0;i<bodySlotCount&&!holster;++i) {
            Matrix slot;float radius=0;
            if(!zoneEligibleRecently(i,cordHand,zoneNow))continue;
            if(!bodySlots.read(token,lifecycle.world,controllerGeneration,i,GetTickCount64(),slot,radius))continue;
            const Vec3 d=subtract(palm,{slot.m[3],slot.m[7],slot.m[11]});holster=dot(d,d)<radius*radius;
        }
        // R16/R17: the lantern zone from the tuning registry (default 18 cm
        // around the lantern), or any hand point within 5 cm of the ring.
        const float grab=gripTune(GripTune::LanternCordZone);
        const Vec3 centre{lantern->m[3],lantern->m[7],lantern->m[11]};
        // R37 U1 row 14: drawn with the hand carrying the lantern (its script display's hand).
        {const unsigned lanternHand=cordHand<2?1-cordHand:2;
         const bool carried=lanternHand<2&&nativePhysicalToolsEnabled()&&scriptCarriedHandTool(static_cast<HandTool>(nativeHandToolKind(lanternHand)));
         publishFramedGripZone(token,static_cast<unsigned>(GripTune::LanternCordZone),centre,grab,
             carried?GripZoneHandLeft+lanternHand:GripZoneWorld);}
        float nearest=-1.f,nearestRing=-1.f;
        hand.select(centre,-1,nearest);
        hand.select(transform(*lantern,rest),-1,nearestRing);
        reach=(!holster&&nearest>=0&&nearest<grab)||(nearestRing>=0&&nearestRing<lanternCordRingRadius);
    }
    // R23: a hand keeping a sticky item reports a closed grip to the item; the
    // cord reads that hand's actual grip, and a press it catches is claimed so
    // letting it go never releases the item.
    const bool itemHand=stickyGrips[cordHand].holding();
    const float pinch=!tracked?0.f:itemHand?stickyRaw[cordHand]:right.squeeze;
    auto result=cordGesture.sample(token,*owner,left.ticket,GetTickCount64(),eligible&&tracked,
        // User 2026-11-09: the ripcord is taken with the grip only (the trigger is
        // for using a held tool); earlier the stronger of grip and trigger.
        pinch,tracked?transform(inverse,finger):rest,origin,rest,range.maximum,reach);
    // R87 bounded attempt record (see CordAttempt). Reporting only.
    const Vec3 restSpan=subtract(rest,origin);const float resting=std::sqrt(dot(restSpan,restSpan));
    const float threshold=resting+(range.maximum-resting)*.8f;
    if(result.held&&!wasHeld){
        cordAttempt={true,cordHand,0,0,0,0,0,0,GetTickCount64()};
        if(cordAttemptLines<80){++cordAttemptLines;
            log("BunkerVR cord attempt begin: side=%u lanternSide=%u anchored=%d physical=%d reach=%d itemHand=%d pinch=%.2f",
                cordHand,lanternHand,anchored,physical,reach,itemHand,pinch);}
    }
    if(result.held&&cordAttempt.active){
        ++cordAttempt.steps;if(result.charge)++cordAttempt.charges;
        cordAttempt.maxLength=std::fmax(cordAttempt.maxLength,result.length);
        Vec3 palm;
        if(tracked&&readNativeHandPoint(token,cordHand,-1,palm)){
            const Vec3 gap=subtract(palm,{right.grip.m[3],right.grip.m[7],right.grip.m[11]});
            cordAttempt.maxGap=std::fmax(cordAttempt.maxGap,std::sqrt(dot(gap,gap)));
        }
    }
    if(wasHeld&&!result.held)
        endCordAttempt(cordEndName(result.ended),tracked,physical,anchored,rootHeld,result.length,result.jump,threshold);
    if(result.ended==CordEnd::Missed&&eligible&&tracked&&cordAttemptLines<80){++cordAttemptLines;
        log("BunkerVR cord press refused: side=%u reason=missed ringDistance=%.3f reach=%d physical=%d",
            cordHand,result.miss,reach,physical);}
    if(result.held&&itemHand)stickyGrips[cordHand].claim();
    cordFrame.itemHand=result.held&&itemHand;
    cordFrame.itemClip=cordFrame.itemHand&&nativeOwnedWeaponFrameKind(token,cordHand,nativePhysicalHandTicket(token,cordHand))==0?1u:0u;
    if(cordFrame.itemHand&&!wasHeld){
        static unsigned reports=0;
        if(reports<24){++reports;log("Lantern cord item hand: side=%u clip=%u",cordHand,cordFrame.itemClip);}
    }
    if(wasHeld&&!result.held&&cordFrame.ringValid) {
        const Vec3 visible=transform(cordFrame.ringLocal,lanternRingCenter);
        if(cordGesture.releaseAt(visible))result.point=visible;
    }
    if(result.held&&!anchored&&physical)
        cordFrame.contact.acquire(token,controllerGeneration,*owner,GetTickCount64(),physicalRoot,finger);
    if(!result.held)cordFrame.contact.clear();
    cordFrame.held=result.held;cordFrame.side=cordHand;
    const Vec3 offset=subtract(result.point,rest);
    if(result.held||dot(offset,offset)>.000001f) {
        Matrix gripRoot,ring;
        // R23: an item hand keeps its item's tool; the ring follows its physical
        // root through Henri's pull grip (the gun pull when it holds the revolver).
        const bool authored=result.held&&(cordFrame.itemHand?
            readNativeHandRoot(token,cordHand,gripRoot)&&lanternItemPullRingPoseForHand(cordHand,cordFrame.itemClip==1,gripRoot,ring):
            readNativeToolRoot(token,cordHand,static_cast<unsigned>(HandTool::LanternCord),gripRoot)&&
            lanternPullRingPoseForHand(cordHand,gripRoot,ring));
        bool posed=authored?tautCordPose(*parent,ring,cordFrame.local):
            tautCordCenterPose(*parent,transform(*lantern,result.point),cordFrame.local);
        // R87 (lanternpull r87a60, lantern right, left pull toward the player): 313 ms into the stroke the
        // hand-held ring bone came within tautCordPose's 2.5 cm of the cord exit (stroke length 4.9 cm) and
        // this display failure cleared a valid grip ("cord attempt end: reason=pose-authored"). Drawing is
        // not permission: a held stroke falls back to the stroke-point pose, then to the retracted cord,
        // and keeps its grip; the gesture's own drop rules (jump, < 2.5 cm, release, loss) still apply.
        if(!posed&&result.held){
            for(unsigned i=0;i<6;++i)cordFrame.local[i]=idle[i];
            posed=authored&&tautCordCenterPose(*parent,transform(*lantern,result.point),cordFrame.local);
            if(!posed)for(unsigned i=0;i<6;++i)cordFrame.local[i]=idle[i];
            posed=true;
            static unsigned fallbacks=0;
            if(fallbacks++<8&&cordAttemptLines<80){++cordAttemptLines;
                log("BunkerVR cord pose fallback: side=%u authored=%d length=%.3f",cordHand,authored,result.length);}
        }
        if(!posed) {
            if(result.held)endCordAttempt(authored?"pose-authored":"pose-centre",tracked,physical,anchored,rootHeld,
                result.length,result.jump,threshold);
            cordGesture.clear();cordFrame.contact.clear();cordFrame.held=false;
            cordFrame.ringValid=false;
            for(unsigned i=0;i<6;++i)cordFrame.local[i]=idle[i];return 0;
        }
    }
    Matrix rendered[6];cordFrame.ringValid=cordWorldFrames(*parent,cordFrame.local,rendered);
    if(cordFrame.ringValid)cordFrame.ringLocal=multiply(inverse,rendered[5]);
    return (result.held?1u:0u)|(result.charge?2u:0u);
}
bool lanternCordBone(uint64_t token,const EntityIdentity* owner,unsigned index,Matrix* out) {
    if(!out)return false;*out=identity();const auto now=GetTickCount64();
    if(!allowed()||!owner||token!=lifecycle.epoch||index>=6||!cordFrame.valid||cordFrame.epoch!=token||
       cordFrame.owner!=*owner||now<cordFrame.stamp||now-cordFrame.stamp>100)return false;
    *out=cordFrame.local[index];return true;
}
// R88ag: any accepted controller Pause (the routed button, slot 0, or the both-stick chord, slot 1) retires the pause
// lesson (pause_button / pause_chord); chordPause notes which (logged).
uint64_t pauseLessonEpoch=0;bool chordPause=false;
bool consumeMenuPress(){
    if(!allowed())return false;
    unsigned slots=0;
    const bool accepted=menuPress.consume(lifecycle.epoch,GetTickCount64(),&slots);
    if(accepted){pauseLessonEpoch=lifecycle.epoch;chordPause=(slots&2u)!=0;}
    return accepted;
}
bool pauseLessonAccepted(){return allowed()&&pauseLessonEpoch&&pauseLessonEpoch==lifecycle.epoch;}
bool pauseLessonByChord(){return allowed()&&chordPause;}
void consumePauseLesson(){pauseLessonEpoch=0;}
// R88ag (user decision "Bound check only"): the routed Pause role has a physical source on this controller (OpenXR
// reports the bound action active). False: no usable pause button, so the pause_chord lesson is offered.
bool pauseButtonBound(){
    if(!allowed()||!digitalBindings.ready())return true;   // unknown: never offer
    const unsigned source=digitalBindings.routedSource(DigitalBindings::Pause,false);
    return source<DigitalSources::Count&&digitalBindings.available(source);
}
bool pauseBindingKnown(){return allowed()&&digitalBindings.ready();}
// Private background-test press for prompts that wait for a VR Confirm while
// no map script runs (the post-load "last time on" screen). Injected at the
// consume boundary, as the C1 item-box jump press; background tests only.
uint64_t privateHintPressStamp=0;
bool privateHintPressEnabled(){
    wchar_t flag[4]{};
    return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1';
}
bool hintContinueProbe(bool down){
    if(!allowed()||!privateHintPressEnabled())return false;
    if(down)privateHintPressStamp=GetTickCount64();
    return true;
}
// Investigation 2026-11-09 (death and save reloads): the engine load screen
// with continue text (GameOverHandler death text, menu LoadingHint) waits for
// a native button: FUN_140072ac0 continues when FUN_140071f40 (load jobs done)
// and either +0x212 && CheckIfButtonPressed (input handler latest-key string,
// never set by VR controllers), or +0x213 (the screen's own auto-continue,
// set by FUN_140075b50 when it has no text). Loader handle: root(+0x9928f8)
// +0x150 (FUN_1401cc0e0). commit=false only reports that the screen waits;
// commit=true sets +0x213 so the native continue branch runs. Supported
// executable only (the runtime's verified layout, as dispatchNativeAction).
bool loadScreenContinue(bool commit){
    if(!allowed())return false;
    auto root=*reinterpret_cast<unsigned char**>(base+bvr::retail::game_root);
    if(!root)return false;
    auto* screen=*reinterpret_cast<unsigned char**>(root+0x150);
    if(!screen)return false;
    const int state=*reinterpret_cast<int*>(screen+0x180);
    if(state<1||state>2||screen[0x212]!=1||screen[0x213]!=0)return false;
    using Ready=char(*)(void*);
    if(!reinterpret_cast<Ready>(base+bvr::retail::screen_ready)(screen))return false;
    if(!commit)return true;
    screen[0x213]=1;
    static unsigned reports=0;
    if(reports++<8)log("Load screen continue: VR Confirm accepted (state=%d)",state);
    return true;
}
bool consumeHintContinue(bool ready){
    if(!allowed()||!ready){hintContinueReady=0;hintContinuePress.reset();privateHintPressStamp=0;return false;}
    const auto now=GetTickCount64();
    if(!hintContinueReady||now<hintContinueReady||now-hintContinueReady>100)hintContinuePress.reset();
    hintContinueReady=now;
    const bool privatePress=privateHintPressStamp&&now>=privateHintPressStamp&&now-privateHintPressStamp<=100;
    if(privatePress)privateHintPressStamp=0;
    return hintContinuePress.consume(lifecycle.epoch,now)||privatePress;
}
bool consumeInventoryPress(){if(allowed()&&bagToggleRequest){bagToggleRequest=false;return true;}return allowed()&&(inventoryEdgeProbe.enabled?inventoryEdgeProbe.input:inventoryPress).consume(lifecycle.epoch,GetTickCount64());}
bool readCreditsHold(bool ready){
    return allowed()&&creditsHold.permission(lifecycle.epoch,lifecycle.world,ready,GetTickCount64(),controllerGeneration);
}
void creditsPresentation(bool active){
    if(!allowed())return;
    const uint64_t next=active?lifecycle.epoch:0;
    if(creditsPresentationEpoch==next)return;
    creditsPresentationEpoch=next;
    if(active){clearControllerSnapshots();gunDisplayOwner.clear();}
    bvr_cinematic(&lifecycle,active||(playerInactiveEpoch&&playerInactiveEpoch==lifecycle.epoch));
    // R88: credits stay on the panel whatever the cutscene view.
    bvr_camera_cinematic(&lifecycle,!active&&playerInactiveEpoch&&playerInactiveEpoch==lifecycle.epoch);
}
void statsPanel(bool active){
    if(!allowed())return;
    const uint64_t next=active?lifecycle.epoch:0;
    if(statsPanelEpoch==next)return;
    statsPanelEpoch=next;
    if(active){clearControllerSnapshots();gunDisplayOwner.clear();}
    bvr_pause(&lifecycle,active||(menuPauseEpoch&&menuPauseEpoch==lifecycle.epoch));
}
// Native CombinationLock state: stick/Primary/Secondary become panel controls
// for the authored rollers. No pause, no controller-snapshot clear, no pointer.
uint64_t lockPanelEpoch=0;
void lockPanel(bool active){
    if(!allowed())return;
    const uint64_t next=active?lifecycle.epoch:0;
    if(lockPanelEpoch==next)return;
    lockPanelEpoch=next;panelControls.reset();
    if(active){panelSurface=4;panelPage=1;}
    else if(panelSurface==4){panelSurface=0;panelPage=0;}
}
// Selective hand hiding (SOMA H104 VRSCENE). The adapter publishes the native
// player state every update; only a change acts. Entering releases each held
// grip through the same path as an opened hand (native drop/holster rules),
// then the hands stay parked and hidden until the authored state ends. Head
// tracking, stereo and stick locomotion continue (climbing uses the stick).
void sceneHands(uint64_t token,bool hidden){
    if(!allowed()||token!=lifecycle.epoch||!bvr_world_ready(&lifecycle))return;
    const bool was=lifecycle.scene_hands!=0;
    if(was==hidden)return;
    if(hidden){
        for(unsigned side=0;side<2;++side)releaseNativeHeldGrip(token,side);
        handResetHold.clear();
    }
    bvr_scene_hands(&lifecycle,hidden);
    log("Scene hands: hidden=%d epoch=%llu",hidden,static_cast<unsigned long long>(token));
}
bool sceneHandsHidden(){return allowed()&&lifecycle.scene_hands!=0;}
// Batch G1 physical bag (user design 2026-11-08). The left-shoulder body slot
// is slot 0 (shoulderAction uses slot==side; 1 is the right/shotgun shoulder).
// A fresh squeeze (released below .28, then above .72) with the tracked grip
// inside that slot draws the bag. The bag is a display mesh at a static grip
// on its top edge, front (+Y flap) facing the palm side. No physics body.
struct BagGrip {bool armed=false;uint64_t epoch=0;};
BagGrip bagGrips[2];
struct BagPoseStore {Matrix pose{};unsigned side=2;uint64_t stamp=0,epoch=0,input=0;} bagPoseStore;
struct BagDisplay {uint64_t epoch=0;EntityIdentity mesh{};} bagDisplay;
bool latchBagDisplay(uint64_t epoch,unsigned side,const EntityIdentity* mesh){
    if(!mesh||!allowed()||!lifecycle.bag_open||epoch!=lifecycle.epoch||side!=bagPoseStore.side||
       !latchNativeDisplay(epoch,side,*mesh))return false;
    bagDisplay={epoch,*mesh};
    return true;
}
bool carriesBag(uint64_t epoch,unsigned side){
    return lifecycle.bag_open&&bagPoseStore.side==side&&bagPoseStore.epoch==epoch&&
        bagPoseStore.input==controllerGeneration;
}
void clearBackpackReach(bool invalidatePose){
    if(invalidatePose)bodySlots.invalidateBackpackPose();
    ammoHip.clear();
    shoulderGestures[0].clear();
    for(unsigned side=0;side<2;++side) {
        bagGrips[side]={};
        roundShoulders[side]={};
        pickupShoulders[side]={};
        readiedShoulders[side]={};
        bodySlotGestures[0][side].clear();
        roundSourceEvents[side]={};
        noteZoneReady(side,ZoneRoundShoulder,false);
        noteZoneReady(side,ZonePickupShoulder,false);
        noteZoneReady(side,ZoneReadiedShoulder,false);
        for(unsigned route:{0u,1u,2u,3u,4u,5u})shoulderBuzz.publish(0,0,0,side,route,0,false);
    }
}
bool bagSlot(uint64_t token,unsigned side,ControllerFrame& hand,bool& inside,bool deposit){
    Matrix slot;float radius=0;const auto now=GetTickCount64();inside=false;
    if(side>1||token!=lifecycle.epoch)return false;
    bool tracked=controllers.read(token,lifecycle.world,controllerGeneration,side,now,hand);
    if(!tracked&&deposit&&carriesBag(token,side)&&bagInputAllowed()){
        // The bag has a script-owned grip and no native body. It can resume
        // its pose after a stall without re-enabling any general action input.
        OwnedControllerPose owned;
        tracked=controllers.readOwnedPose(token,lifecycle.world,controllerGeneration,side,now,owned);
        if(tracked){hand={};hand.grip=owned.grip;hand.squeeze=owned.squeeze;hand.ticket=owned.ticket;hand.prediction=owned.prediction;}
    }
    if(!tracked){
        static unsigned reports=0;static uint64_t last=0;
        if(reports<12&&now-last>250){
            ++reports;last=now;const auto snap=controllers.observe(token,lifecycle.world,controllerGeneration,side);
            log("Bag input gap: side=%u age=%llu context=%d neutral=%d ticket=%llu generation=%llu interaction=%d bagInput=%d pause=%u cinematic=%u inventory=%u bag=%u source=%d",
                side,static_cast<unsigned long long>(snap.milliseconds&&now>=snap.milliseconds?now-snap.milliseconds:UINT64_MAX),
                snap.context,snap.neutralRequired,static_cast<unsigned long long>(snap.ticket),static_cast<unsigned long long>(controllerGeneration),
                interaction(),bagInputAllowed(),lifecycle.pause,lifecycle.cinematic,lifecycle.inventory,lifecycle.bag_open,physicalSourceSessionActive());
        }
        return false;
    }
    if(!bodySlots.read(token,lifecycle.world,controllerGeneration,0,now,slot,radius))return false;
    radius/=gameplayMetric.unitsPerMetre;
    const Vec3 local=gameplayMetric.toPhysical(transform(inverseRigid(slot),{hand.grip.m[3],hand.grip.m[7],hand.grip.m[11]}));
    inside=(deposit?shoulderScore(local,radius+.02f,true):backpackRetrievalScore(local,radius))<=1.f;
    return true;
}
unsigned bagShoulder(uint64_t token,unsigned side,bool eligible){
    if(!allowed()||side>1)return 0;
    noteZoneEligible(0,side,eligible&&token==lifecycle.epoch);   // R88l: the bag draw at the left shoulder
    ControllerFrame hand;bool inside=false;
    if(!eligible||!interaction()||!bagSlot(token,side,hand,inside,false)){bagGrips[side]={};
        shoulderBuzz.publish(token,controllerGeneration,GetTickCount64(),side,0,0,false);return 0;}
    // SOMA S22159 retrieval readiness: the faint shoulder buzz while an
    // eligible, open hand is inside the retrieval volume (feedback only).
    shoulderBuzz.publish(token,controllerGeneration,GetTickCount64(),side,0,hand.ticket,inside&&hand.squeeze<.28f);
    auto& grip=bagGrips[side];
    if(grip.epoch!=token){grip={};grip.epoch=token;}
    if(hand.squeeze<.28f){grip.armed=true;return 0;}
    if(hand.squeeze>.72f&&grip.armed){grip.armed=false;return inside?1u:0u;}
    return 0;
}
// 1 held (pose valid), 2 released inside the shoulder slot, 3 released
// elsewhere, 0 no fresh tracking (the caller keeps the last pose).
unsigned bagHold(uint64_t token,unsigned side,Matrix* pose){
    if(pose)*pose=identity();
    if(!allowed()||side>1||!pose)return 0;
    ControllerFrame hand;bool inside=false;
    if(!bagSlot(token,side,hand,inside,true))return 0;
    if(hand.squeeze<.28f){bagGrips[side]={};bagGrips[side].epoch=token;return inside?2u:3u;}
    // Bag local: X width, Y thickness (+Y flap/front), Z height (+Z top).
    // Grip local (OpenXR): -Z along the fist, +Y up, +X right. The top edge
    // lies along the fist; the front faces the palm side of either hand.
    // Columns are the bag axes in grip space: X=(0,0,s), Y=(s,0,0), Z=(0,1,0);
    // s=+1 left, -1 right. det = s*s = 1 (a proper rotation; bag1015 used a
    // reflection here, which rigidMatrix rejected, so the bag never followed).
    const float s=side==0?1.f:-1.f;
    Matrix offset=identity();
    offset.m[0]=0;   offset.m[1]=s;  offset.m[2]=0;
    offset.m[4]=0;   offset.m[5]=0;  offset.m[6]=1;
    offset.m[8]=s;   offset.m[9]=0;  offset.m[10]=0;
    const Vec3 top{0.f,-.02f,.21f};
    const Vec3 moved=transform(offset,top);
    offset.m[3]=-moved.x;offset.m[7]=-moved.y;offset.m[11]=-moved.z;
    *pose=multiply(hand.grip,offset);
    if(!rigidMatrix(*pose))return 0;
    bagPoseStore={*pose,side,GetTickCount64(),token,controllerGeneration};
    return 1;
}
bool bagPoseRead(Matrix& pose,unsigned& side){
    const auto now=GetTickCount64();
    if(!allowed()||!lifecycle.bag_open||bagPoseStore.epoch!=lifecycle.epoch||
       bagPoseStore.input!=controllerGeneration||!bagPoseStore.stamp||
       now<bagPoseStore.stamp||now-bagPoseStore.stamp>150)return false;
    pose=bagPoseStore.pose;side=bagPoseStore.side;return true;
}
void bagOpen(uint64_t token,bool open){
    if(!allowed()||token!=lifecycle.epoch)return;
    if((lifecycle.bag_open!=0)!=open){
        bagPoseStore={};bagDisplay={};bagVisuals={};
        log("Bag inventory: open=%d epoch=%llu",open,static_cast<unsigned long long>(token));
    }
    bvr_bag_open(&lifecycle,open);
}
bool bagIsOpen(){return allowed()&&lifecycle.bag_open!=0;}
// Tracked grip while the bag is open (world interaction is natively off then;
// the bag hand and the off-hand selection read through this, not the world
// ControllerFrame API).
bool bagHandFrame(uint64_t token,unsigned side,Matrix* grip){
    if(grip)*grip=identity();
    if(!grip||!allowed()||!bagInputAllowed()||side>1||token!=lifecycle.epoch)return false;
    ControllerFrame hand;
    if(!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),hand))return false;
    *grip=hand.grip;return true;
}
// One native inventory toggle through the VR inventory-press consumer, so the
// native permission checks (OnAction eAction_OpenInventory release) apply.
void requestBagToggle(){if(allowed())bagToggleRequest=true;}
bool hintPanel(bool visible){return allowed()&&motionInputEnabled()&&guiHintPanel(visible);}

ButtonTriangles lessonTriangles[2];
unsigned controllerLessonRole(unsigned id){
    using Id=interaction_hint::Id;
    switch(static_cast<Id>(id)){
    case Id::JournalButton:return DigitalBindings::Inventory;
    case Id::ResetButton:return DigitalBindings::ResetHands;
    case Id::StorageButton:case Id::JumpButton:return DigitalBindings::Primary;
    case Id::CrouchButton:return DigitalBindings::Crouch;
    case Id::RunButton:case Id::RunToggleButton:return DigitalBindings::Secondary;
    case Id::HolsterPlace:return DigitalBindings::Primary;
    case Id::CenterButton:return DigitalBindings::CenterCamera;   // R88s
    case Id::PauseChord:return DigitalBindings::Pause;             // R88ag (the source is the left stick, see below)
    case Id::PauseButton:return DigitalBindings::Pause;            // R88ag: the routed Pause button itself
    default:return DigitalBindings::Roles;
    }
}
// The source whose press performs the lesson's action. Holster placement
// confirms on the unrouted Primary (stepHolsterPlacement's confirm signal);
// every other lesson uses the routing of its consumer.
unsigned controllerLessonSource(unsigned id){
    // R88ag: the chord has no role; the lesson sits on the left thumbstick (DigitalSources::handSources[0][0]).
    if(static_cast<interaction_hint::Id>(id)==interaction_hint::Id::PauseChord)return DigitalSources::handSources[0][0];
    const bool placement=static_cast<interaction_hint::Id>(id)==interaction_hint::Id::HolsterPlace;
    return digitalBindings.routedSource(controllerLessonRole(id),hintLeftRevolver&&!placement);
}
// Script view of the routed lesson button (side<<8|part), 0 when none.
unsigned controllerLessonButton(unsigned id){
    if(!allowed()||id>=static_cast<unsigned>(interaction_hint::Id::Count)||
       !interaction_hint::controllerLesson(static_cast<interaction_hint::Id>(id)))return 0;
    const unsigned source=controllerLessonSource(id);
    return source<DigitalSources::Count&&digitalBindings.available(source)?digitalHintButtons[source]:0;
}
// Script view of the routed lesson source (role routing only; no runtime
// button needed). Histories without an OpenXR session check this.
unsigned controllerLessonSourceScript(unsigned id){
    if(!allowed()||id>=static_cast<unsigned>(interaction_hint::Id::Count)||
       !interaction_hint::controllerLesson(static_cast<interaction_hint::Id>(id)))return 15u;
    return controllerLessonSource(id);
}
unsigned routedBindingSource(unsigned role){return allowed()?digitalBindings.routedSource(role,hintLeftRevolver):15u;}
bool publishInteractionHint(uint64_t epoch,unsigned slot,unsigned id,const EntityIdentity* mesh,const NativeString* bone,const Vec3* point,
    bool available,bool engaged,bool success,float dt,unsigned savedDisplays,unsigned savedSuccesses,unsigned* displays,unsigned* successes) {
    if(!allowed()||!motionInputEnabled()||!mesh||!bone||!point||!displays||!successes||
       !interaction()||epoch!=lifecycle.epoch||id>=static_cast<unsigned>(interaction_hint::Id::Count))return false;
    const char* text=nullptr;
    size_t length=0;
    InteractionHintTarget target{};
    if(!sourceStringView(bone,sizeof(target.bone)-1,text,length))return false;
    if(length)std::memcpy(target.bone,text,length);
    target.mesh=*mesh;
    if(interaction_hint::controllerLesson(static_cast<interaction_hint::Id>(id))){
        const unsigned source=controllerLessonSource(id);
        if(source>=DigitalSources::Count||!digitalBindings.available(source))return false;
        target.button=digitalHintButtons[source];
        if(!target.button||slot!=(target.button>>8))return false;
        if(static_cast<interaction_hint::Id>(id)==interaction_hint::Id::HolsterPlace){
            // Cancel is the routed Run/back press (placementCancelDown).
            const unsigned cancel=digitalBindings.routedSource(DigitalBindings::Secondary,hintLeftRevolver);
            target.secondButton=cancel<DigitalSources::Count&&digitalBindings.available(cancel)?digitalHintButtons[cancel]:0;
            // Engaged here means the hand is outside the saveable region.
            target.alternate=engaged;
            // R87 (bug hunt #4): no usable hip-hand pose is not "lower your hand".
            target.untracked=engaged&&holsterPlacementPrompt()==static_cast<unsigned>(HolsterPrompt::Untracked);
        }
        if(!mesh->isInvalid()&&(lessonTriangles[slot].key&255)==(target.button&255)){
            target.triangles=&lessonTriangles[slot];
            target.geometryKey=lessonTriangles[slot].key;
        }
    } else if(mesh->isInvalid())return false;
    target.local=*point;
    *displays=savedDisplays;
    *successes=savedSuccesses;
    return guiPublishInteractionHint(epoch,slot,static_cast<interaction_hint::Id>(id),target,available,engaged,success,
        leftHandedZones(),dt,*displays,*successes);
}
void clearInteractionHints(uint64_t epoch){if(allowed())guiClearInteractionHints(epoch);}
void ammoInspection(uint64_t epoch,unsigned side,const EntityIdentity* mesh,bool shotgun,int loaded,int reserve){
    if(allowed()&&motionInputEnabled()&&interaction()&&mesh)guiAmmoInspection(epoch,side,*mesh,shotgun,loaded,reserve);
}
bool interactionHintResourcesNeeded(){return allowed()&&motionInputEnabled()&&guiInteractionHintResourcesNeeded();}
void interactionHintResources(void* font,void* white){
    if(allowed()&&motionInputEnabled())guiBorrowInteractionHintResources(font,white);
}
bool interactionHintPulse(uint64_t epoch,unsigned slot,unsigned id) {
    return allowed()&&motionInputEnabled()&&guiInteractionHintPulse(epoch,slot,static_cast<interaction_hint::Id>(id));
}
// R88o: a native text hint teaching the same action yields to this interaction hint while it is shown.
bool interactionHintShown(uint64_t epoch,unsigned id) {
    return allowed()&&motionInputEnabled()&&id<static_cast<unsigned>(interaction_hint::Id::Count)&&
        guiInteractionHintShown(epoch,static_cast<interaction_hint::Id>(id));
}
void interactionHintSecondAnchor(uint64_t epoch,unsigned slot,unsigned id,const NativeString* bone,const Vec3* point) {
    const char* text=nullptr;
    size_t size=0;
    if(allowed()&&motionInputEnabled()&&point&&sourceStringView(bone,31,text,size))
        guiInteractionHintSecondAnchor(epoch,slot,static_cast<interaction_hint::Id>(id),text,size,*point);
}
void interactionHintPartMesh(uint64_t epoch,unsigned slot,unsigned id,unsigned part,const EntityIdentity* mesh,const NativeString* bone,bool skinned) {
    const char* text=nullptr;
    size_t size=0;
    if(allowed()&&motionInputEnabled()&&mesh&&sourceStringView(bone,31,text,size))
        guiInteractionHintPartMesh(epoch,slot,static_cast<interaction_hint::Id>(id),part,*mesh,text,size,skinned);
}
unsigned interactionHintCount(){return static_cast<unsigned>(interaction_hint::Id::Count);}
unsigned interactionHintProfileDay(unsigned lastActiveDay,bool* refresh) {
    if(!refresh)return 0;
    *refresh=false;
    if(!allowed()||!interaction())return 0;
    FILETIME now{};
    GetSystemTimeAsFileTime(&now);
    const uint64_t ticks=(uint64_t(now.dwHighDateTime)<<32)|now.dwLowDateTime;
    const unsigned day=static_cast<unsigned>(ticks/864000000000ull);
    if(day<=lastActiveDay)return 0;
    *refresh=interaction_hint::refreshAfterAbsence(day,lastActiveDay);
    return day;
}
unsigned interactionHintId(const NativeString* key) {
    const char* text=nullptr;
    size_t size=0;
    if(!allowed()||!sourceStringView(key,31,text,size)||size==0)return interactionHintCount();
    const auto& definitions=interaction_hint::definitions;
    for(unsigned id=0;id<std::size(definitions);++id)
        if(definitions[id].key==std::string_view(text,size))return id;
    return interactionHintCount();
}

bool dispatchNativeAnalog(void* player,int id,const Vec3* amount);
// Ladder climbing: the authored state reads only the stick's up/down (and a
// sideways exit). Use the raw stick so up climbs up wherever the head looks.
// R88ac: the first ladder update of a climb (no ladder update for 300 ms, or a new world) asks the stereo renderer
// to absorb the player's horizontal room-scale offset once (TrackingOrigin::centerHorizontal).
struct LadderCenter {uint64_t epoch=0,last=0;bool pending=false;} ladderCenter;
bool consumeLadderCenterImpl(uint64_t epoch){
    if(!allowed()||!ladderCenter.pending||ladderCenter.epoch!=epoch||epoch!=lifecycle.epoch)return false;
    ladderCenter.pending=false;
    static unsigned reports=0;if(reports<24){++reports;log("Ladder climb: room-scale offset re-centred horizontally");}
    return true;
}
// R88ae: ladder updates arrived within the last 300 ms (the player is in the native ladder state).
bool ladderActiveImpl(uint64_t epoch){
    if(!allowed()||ladderCenter.epoch!=epoch||epoch!=lifecycle.epoch||!ladderCenter.last)return false;
    const auto now=GetTickCount64();
    return now>=ladderCenter.last&&now-ladderCenter.last<=300;
}
bool ladderStep(uint64_t token,uint64_t step,void* player,bool permitted){
    if(allowed()&&token==lifecycle.epoch){
        const auto now=GetTickCount64();
        if(ladderCenter.epoch!=token||!ladderCenter.last||now<ladderCenter.last||now-ladderCenter.last>300)
            ladderCenter={token,now,true};
        else ladderCenter.last=now;
    }
    if(!permitted||!interaction()||token!=lifecycle.epoch||step!=lifecycle.step){locomotionMove.clear();sprintGesture.clear();return false;}
    Vec3 amount;
    if(!locomotionMove.readRaw(token,lifecycle.world,controllerGeneration,GetTickCount64(),step,amount))return false;
    return dispatchNativeAnalog(player,3,&amount);
}
unsigned currentPanelSurface(){return statsPanelEpoch&&statsPanelEpoch==lifecycle.epoch?3u:(lifecycle.pause?1u:(lifecycle.inventory?2u:(!bvr_world_ready(&lifecycle)?1u:
    (lockPanelEpoch&&lockPanelEpoch==lifecycle.epoch?4u:0u))));}
void resetDigitalConsumers(){
    handResetHold.clear();
    hintContinueReady=0;hintContinuePress.reset();
    menuPress.reset();inventoryPress.reset();jumpPress.reset();crouchPress.reset();
    heldButtons.clear();weaponSecondary.clear();panelControls.reset();resetPanelPointers();
    centerCameraPress.reset();
}
bool configureDigitalBindings(unsigned value){
    if(!allowed()||!DigitalBindings::valid(value))return false;
    const auto before=digitalBindings.value();
    digitalBindings.configure(value);
    if(before!=value)resetDigitalConsumers();
    return true;
}
bool importDigitalBindings(unsigned schema,unsigned value){
    unsigned mapped=0;return DigitalBindings::import(schema,value,mapped)&&configureDigitalBindings(mapped);
}
unsigned defaultDigitalBindings(){return DigitalBindings::Default;}
unsigned digitalBindingValue(){return digitalBindings.value();}
unsigned digitalBindingSource(unsigned role){return DigitalBindings::source(digitalBindings.value(),role);}
bool digitalBindingAvailable(unsigned source){return allowed()&&digitalBindings.available(source);}
unsigned digitalBindingState(){return allowed()?digitalBindings.state():0;}
unsigned digitalBindingProposal(){return allowed()?digitalBindings.proposedSource():15;}
unsigned digitalBindingLabelFamily(unsigned side){return allowed()&&side<2?digitalLabelFamilies[side]:0;}
unsigned digitalHintButton(unsigned source){
    return digitalBindingAvailable(source)?digitalHintButtons[source]:0;
}
bool controllerModelsFromSteamVR=false;
unsigned controllerLessonModel(unsigned side,unsigned part){
    if(!controllerModelsFromSteamVR||side>1||part>=unsigned(HintButton::Count)||!allowed())return 0;
    static ControllerModelSession session;
    const unsigned model=session.open(GetCurrentProcessId(),true)?session.model(side,part):0;
    auto& cached=lessonTriangles[side];
    const auto key=model?(uint64_t(model)<<16)|(side<<8)|part:0;
    if(cached.key!=key) {
        cached={key,{}};
        if(model) {
            using GetPersonal=HRESULT(WINAPI*)(HWND,int,HANDLE,DWORD,LPWSTR);
            static const auto personal=[]{
                auto dll=LoadLibraryExW(L"shell32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
                auto address=dll?GetProcAddress(dll,"SHGetFolderPathW"):nullptr;
                GetPersonal function=nullptr;
                static_assert(sizeof(function)==sizeof(address));
                std::memcpy(&function,&address,sizeof(function));
                return function;
            }();
            wchar_t path[MAX_PATH]{};
            if(personal&&SUCCEEDED(personal(nullptr,5,nullptr,0,path))){
                auto name=std::to_wstring(model)+L"_"+std::to_wstring(side);
                auto file=std::filesystem::path(path)/L"BunkerVR"/L"ControllerHints"/name/
                    (L"bvr_ctrl_"+name+L"_"+std::to_wstring(part)+L".msh");
                cached.positions=readButtonTriangles(file);
            }
        }
    }
    return cached.positions.empty()?0:model;
}
uint64_t journalOpportunityEpoch=0,acceptedHandResetEpoch=0,acceptedCameraCenterEpoch=0;
void recordJournalOpportunity(){
    // The native sketchbook can accept an entry during the transition to
    // stereo. Remember the event in this world; offer it only when playable.
    if(allowed()&&lifecycle.entered&&lifecycle.world&&!lifecycle.exhausted)
        journalOpportunityEpoch=lifecycle.epoch;
}
void learnJournal(){journalOpportunityEpoch=0;}
bool journalOpportunity(){return interaction()&&journalOpportunityEpoch==lifecycle.epoch;}
bool handResetAccepted(){return interaction()&&acceptedHandResetEpoch==lifecycle.epoch;}
void consumeHandResetLesson(){acceptedHandResetEpoch=0;}
bool offerHandRecovery(){
    static RecoveryHint observation[2];
    static uint64_t epoch=0,last=0,generation=0;
    static bool result=false;
    const auto now=GetTickCount64();
    if(epoch!=lifecycle.epoch||generation!=controllerGeneration||now-last>350){
        observation[0]={};observation[1]={};result=false;last=0;
        epoch=lifecycle.epoch;generation=controllerGeneration;
    }
    if(!interaction()||!epoch)return false;
    if(last&&now-last<100)return result;
    last=now;result=false;
    for(unsigned side=0;side<2;++side){
        ControllerFrame input;Matrix wrist,palm;
        const auto* p=nativeHandLandmarks[side];
        if(!nativePresenterAnalogRolesIdle(side)||nativeHeldGripTicket(epoch,side)||
           !controllers.read(epoch,lifecycle.world,generation,side,now,input)||
           input.squeeze>.15f||input.trigger>.15f||!readNativeHandRoot(epoch,side,wrist)||
           !palmFrame(p[0],p[1],p[2],p[3],palm)){
            observation[side]={};continue;
        }
        const Matrix target=multiply(input.grip,multiply(controllerHandReference[side],inverseRigid(palm)));
        result|=observation[side].sample({wrist.m[3],wrist.m[7],wrist.m[11]},
            {target.m[3],target.m[7],target.m[11]},true);
    }
    return result;
}
bool digitalBindingReleased(){return allowed()&&digitalBindings.proposalReleased();}
bool beginDigitalBinding(unsigned role,unsigned page){
    if(!allowed()||currentPanelSurface()!=1||!digitalBindings.begin(role,page))return false;
    resetDigitalConsumers();return true;
}
bool clearDigitalBinding(unsigned role,unsigned page){
    if(!allowed()||currentPanelSurface()!=1||!digitalBindings.proposeClear(role,page))return false;
    resetDigitalConsumers();return true;
}
void cancelDigitalBinding(){if(allowed()){digitalBindings.cancel();resetDigitalConsumers();}}
bool confirmDigitalBinding(){
    if(!allowed()||currentPanelSurface()!=1||!digitalBindings.confirm())return false;
    resetDigitalConsumers();return true;
}
bool digitalBindingProbe(bool enabled,unsigned active,unsigned down,bool neutral,unsigned page){
    wchar_t flag[4]{};
    if(!allowed()||active>=8192||down>=8192||
        GetEnvironmentVariableW(L"BUNKER_VR_PANEL_PROBE",flag,4)!=1||flag[0]!=L'1'||
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    digitalBindingProbeEnabled=enabled;
    if(!enabled){digitalBindings.invalidate();resetDigitalConsumers();return true;}
    DigitalSources input;input.analogNeutral=neutral;
    for(unsigned i=0;i<13;++i){input.active[i]=(active&(1u<<i))!=0;input.down[i]=(down&(1u<<i))!=0;}
    const auto before=digitalBindings.state();const auto released=digitalBindings.proposalReleased();
    digitalBindings.sample(lifecycle.epoch,UINT64_MAX,++digitalBindingProbeFrame,GetTickCount64(),true,page,input);
    if(before!=digitalBindings.state()||released!=digitalBindings.proposalReleased())resetDigitalConsumers();
    return true;
}
void cancelPanelPointer(unsigned surface) {
    if(!allowed()||surface!=currentPanelSurface())return;
    panelControls.reset();
    resetPanelPointers();privatePanelPointer.reset();panelSurface=0;
}
unsigned readPanelControl(unsigned surface,unsigned page,unsigned action){
    if(!allowed()){panelControls.reset();return 0;}
    // Other HUD modules still draw while closed. Their query cannot revoke
    // the active panel's release observation or queued press.
    if(surface!=currentPanelSurface())return 0;
    return panelControls.consume(lifecycle.epoch,surface,page,action,GetTickCount64());
}
bool consumePanelCancel(unsigned surface,unsigned page){return (readPanelControl(surface,page,PanelControls::Cancel)&1u)!=0;}
bool publishPanelControlsProbe(bool enabled,unsigned surface,unsigned page,unsigned active,unsigned down){
    wchar_t flag[4]{};
    if(!allowed()||active>63||down>63||GetEnvironmentVariableW(L"BUNKER_VR_PANEL_PROBE",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    if(enabled!=privatePanelCancelEnabled)panelControls.reset();
    privatePanelCancelEnabled=enabled;
    int signals[PanelControls::Count];
    for(unsigned i=0;i<PanelControls::Count;++i)signals[i]=(active&(1u<<i))?((down&(1u<<i))?1:0):-1;
    if(enabled)panelControls.sample(lifecycle.epoch,UINT64_MAX,++privatePanelCancelFrame,GetTickCount64(),surface,page,true,signals);
    return true;
}
bool publishPanelCancelProbe(bool enabled,unsigned surface,unsigned page,bool active,bool down){
    return publishPanelControlsProbe(enabled,surface,page,active?32u:0u,down?32u:0u);
}
// Batch G2: the off-hand palm on the bag-front panel is the inventory pointer
// while the bag is open (hover within 5 cm of the panel; squeeze = press).
PanelPointer bagPointer;
unsigned readBagPointer(Vec3* out){
    Matrix pose;unsigned bagSide=2;
    if(!bagPoseRead(pose,bagSide)||bagSide>1){bagPointer.reset();return 0;}
    const unsigned off=1-bagSide;ControllerFrame hand;BagPanelFrame frame;const auto now=GetTickCount64();
    if(!controllers.read(lifecycle.epoch,lifecycle.world,controllerGeneration,off,now,hand)||
       !bagPanelFrame(pose,guiBagAspect(),frame)){bagPointer.reset();return 0;}
    float u=0,v=0,depth=0;
    const bool valid=bagPanelPoint(frame,{hand.grip.m[3],hand.grip.m[7],hand.grip.m[11]},.05f,u,v,depth);
    PanelPoint point;point.x=u;point.y=v;
    bagPointer.sample(lifecycle.epoch,controllerGeneration?controllerGeneration:1,2,off,hand.prediction,now,valid,point,hand.squeeze);
    const auto kind=bagPointer.consume(lifecycle.epoch,2,now,point);
    *out={point.x,point.y,0};return static_cast<unsigned>(kind);
}
// Batch G5: the bag UI script's own pointer source. The palm (tracked grip) of
// `side` projected on the bag panel, valid within 5 cm of the panel plane and
// inside its bounds, in bag-set virtual units (1000x660, y down). The script
// owns the press/release logic from the same controller frame's squeeze.
// Bag take-out and crafting target (decisions B-10, B-11; user 2026-11-10).
// mode 0 Touch: the index fingertip, else the palm, physically on the panel
// (within 1.5 cm of its plane); a hand holding an item (crafting) reaches the
// slot with its palm within 8 cm. mode 1 Laser: the hand's OpenXR aim ray
// (grip -Z without aim) hits the panel within 2.5 m; from/to are the beam.
// uv in bag-set virtual units (1000x660, y down), z = depth or distance.
bool bagPanelTarget(uint64_t epoch,unsigned side,unsigned mode,bool holding,Vec3* uv,Vec3* from,Vec3* to){
    if(uv)*uv={};if(from)*from={};if(to)*to={};
    Matrix pose;unsigned bagSide=2;BagPanelFrame frame;ControllerFrame hand;const auto now=GetTickCount64();
    if(!uv||!from||!to||!allowed()||epoch!=lifecycle.epoch||side>1||mode>1||!bagPoseRead(pose,bagSide)||bagSide==side||
       !bagPanelFrame(pose,bagPanelAspect,frame)||
       !controllers.read(epoch,lifecycle.world,controllerGeneration,side,now,hand))return false;
    float u=0,v=0,depth=0;
    if(mode==0){
        // The index fingertip, the palm point or the hand centre (tracked grip)
        // touching the panel; a hand holding an item reaches with its palm.
        // A hand holding an item uses its centre only (the palm can lie a
        // slot's width aside of it).
        Vec3 point{};bool hit=false;const float reach=holding?.08f:.015f;
        // R35: the fingertip/palm as DRAWN (the physical body trails the drawn hand by
        // 25-60 mm while moving, 1395 log), touching from 2.5 cm in front of the panel to
        // 6 cm through it (the panel has no collision; was +-1.5 cm). Of the fingertip,
        // palm and hand centre inside that volume, the one nearest the panel plane is the
        // touch (r35a bag: a hand held flat on the panel pierced it with the fingertip).
        if(!holding){
            float best=1e9f;
            const auto consider=[&](const Vec3& candidate){
                float cu=0,cv=0,cd=0;
                if(bagPanelTouch(frame,candidate,.025f,.06f,cu,cv,cd)&&std::fabs(cd)<best){best=std::fabs(cd);u=cu;v=cv;depth=cd;point=candidate;hit=true;}
            };
            // Drawn and physical points both compete (r35d: with no recent render the drawn
            // pose is stale and must not hide the physical fingertip).
            Vec3 candidate{};
            if(readNativeDrawnHandPoint(epoch,side,1,candidate))consider(candidate);
            if(readNativeHandPoint(epoch,side,1,candidate))consider(candidate);
            if(readNativeDrawnHandPoint(epoch,side,-1,candidate))consider(candidate);
            if(readNativeHandPoint(epoch,side,-1,candidate))consider(candidate);
            consider({hand.grip.m[3],hand.grip.m[7],hand.grip.m[11]});
        }
        if(!hit){point={hand.grip.m[3],hand.grip.m[7],hand.grip.m[11]};hit=bagPanelPoint(frame,point,reach,u,v,depth);}
        if(!hit)return false;
        *uv={u*bagPanelVirtualWidth,v*bagPanelVirtualHeight,depth};*from=point;*to=point;return true;
    }
    Matrix ray=hand.grip;
    const auto& aim=aimFrames[side];
    if(aim.valid&&aim.epoch==epoch&&now>=aim.stamp&&now-aim.stamp<=100)ray=aim.pose;
    Vec3 origin{ray.m[3],ray.m[7],ray.m[11]},dir{-ray.m[2],-ray.m[6],-ray.m[10]};
    // Private (synthetic sessions have no aim pose): an injected test ray.
    if(physicalRoundSourceProbe()&&privateLaserRay.side==side&&privateLaserRay.epoch==epoch&&
       now>=privateLaserRay.stamp&&now-privateLaserRay.stamp<=100){origin=privateLaserRay.origin;dir=privateLaserRay.dir;}
    const float denom=dir.x*frame.normal.x+dir.y*frame.normal.y+dir.z*frame.normal.z;
    if(!(std::fabs(denom)>1e-4f))return false;
    const Vec3 d{frame.centre.x-origin.x,frame.centre.y-origin.y,frame.centre.z-origin.z};
    const float t=(d.x*frame.normal.x+d.y*frame.normal.y+d.z*frame.normal.z)/denom;
    if(!(t>0.f&&t<=2.5f))return false;
    const Vec3 hitPoint{origin.x+dir.x*t,origin.y+dir.y*t,origin.z+dir.z*t};
    if(!bagPanelPoint(frame,hitPoint,.01f,u,v,depth))return false;
    *uv={u*bagPanelVirtualWidth,v*bagPanelVirtualHeight,t};*from=origin;*to=hitPoint;return true;
}
bool privateBagLaserRay(uint64_t epoch,unsigned side,const Vec3* origin,const Vec3* dir){
    if(!physicalRoundSourceProbe()||epoch!=lifecycle.epoch||side>1||!origin||!dir||!finite(*origin)||!finite(*dir))return false;
    const float l=std::sqrt(dir->x*dir->x+dir->y*dir->y+dir->z*dir->z);if(!(l>1e-4f))return false;
    privateLaserRay={*origin,{dir->x/l,dir->y/l,dir->z/l},side,epoch,GetTickCount64()};return true;
}
// R14 remote grab (SOMA S26HD/HG). The world aim ray as the bag laser uses
// it (aim pose, else grip; synthetic sessions may inject the private ray).
static bool remoteAimRay(uint64_t epoch,unsigned side,Vec3& origin,Vec3& dir){
    ControllerFrame hand;const auto now=GetTickCount64();
    if(side>1||!controllers.read(epoch,lifecycle.world,controllerGeneration,side,now,hand)||!rigidMatrix(hand.grip))return false;
    Matrix ray=hand.grip;const auto& aim=aimFrames[side];
    if(aim.valid&&aim.epoch==epoch&&now>=aim.stamp&&now-aim.stamp<=100)ray=aim.pose;
    origin={ray.m[3],ray.m[7],ray.m[11]};dir={-ray.m[2],-ray.m[6],-ray.m[10]};
    if(physicalRoundSourceProbe()&&privateLaserRay.side==side&&privateLaserRay.epoch==epoch&&
       now>=privateLaserRay.stamp&&now-privateLaserRay.stamp<=100){origin=privateLaserRay.origin;dir=privateLaserRay.dir;}
    const float l=std::sqrt(dir.x*dir.x+dir.y*dir.y+dir.z*dir.z);if(!(l>1e-4f)||!finite(origin))return false;
    dir={dir.x/l,dir.y/l,dir.z/l};return true;
}
unsigned remoteGrabQuery(uint64_t token,unsigned side,void* keep){
    Vec3 origin,dir;
    if(!interaction()||token!=lifecycle.epoch||side>1||!remoteAimRay(token,side,origin,dir))return 0;
    return queryRemoteGrabCandidates(token,side,origin,dir,keep);
}
// R16 live grip-zone tuning (grip_tuning.h). The menu keeps its own labels
// (no string returns across the script ABI); each key is verified by name.
unsigned gripTuneCount(){return static_cast<unsigned>(GripTune::Count);}
bool gripTuneKey(unsigned index,const NativeString* key){
    const char* text=nullptr;size_t length=0;
    if(index>=static_cast<unsigned>(GripTune::Count)||!sourceStringView(key,63,text,length))return false;
    const char* expected=gripTuneInfo[index].key;
    return std::strlen(expected)==length&&std::memcmp(expected,text,length)==0;
}
float gripTuneValue(unsigned index){
    return index<static_cast<unsigned>(GripTune::Count)?gripTuneState().value[index]:0.f;
}
bool gripTuneRange(unsigned index,float* def,float* low,float* high,float* step){
    if(index>=static_cast<unsigned>(GripTune::Count)||!def||!low||!high||!step)return false;
    const auto& info=gripTuneInfo[index];*def=info.def;*low=info.min;*high=info.max;*step=info.step;return true;
}
bool setGripTuneValue(unsigned index,float value){return allowed()&&setGripTune(index,value);}
void showGripZones(bool show){if(!allowed())return;gripTuneState().show=show;if(!show)gripZones().clear();}
bool gripZonesShown(){return allowed()&&gripTuneState().show;}
// The user's tuned values, one line each, into the run log (collected with the
// logs) so they can be baked in as the new defaults.
void exportGripTuning(){
    if(!allowed())return;
    for(unsigned i=0;i<static_cast<unsigned>(GripTune::Count);++i)
        log("Grip tuning export: %s=%.4f default=%.4f%s",gripTuneInfo[i].key,gripTuneState().value[i],gripTuneInfo[i].def,
            gripTuneState().value[i]!=gripTuneInfo[i].def?" CHANGED":"");
}
// R17 script grip zones. A key names a registry entry; -1 if unknown.
int gripTuneIndexOf(const NativeString* key){
    const char* text=nullptr;size_t length=0;
    if(!sourceStringView(key,63,text,length))return -1;
    for(unsigned i=0;i<static_cast<unsigned>(GripTune::Count);++i)
        if(std::strlen(gripTuneInfo[i].key)==length&&std::memcmp(gripTuneInfo[i].key,text,length)==0)return static_cast<int>(i);
    return -1;
}
float gripZoneRadius(const NativeString* key){
    const int index=gripTuneIndexOf(key);
    return allowed()&&index>=0?gripTuneState().value[index]:-1.f;
}
// R38 A3: the work-part zone (pin ring, flare cap, health lid) evaluated within the last 150 ms.
bool workPartZoneRead(Vec3* centre,float* radius){
    if(!centre||!radius)return false;*centre={};*radius=0;
    const auto& z=workPartZone();const auto now=GetTickCount64();
    if(!allowed()||!z.stamp||now<z.stamp||now-z.stamp>150)return false;
    *centre=z.centre;*radius=z.radius;return true;
}
void publishGripZone(const NativeString* key,const Vec3* centre,float radius){
    const int index=gripTuneIndexOf(key);
    if(allowed()&&index>=0&&centre)gripZones().publish(static_cast<GripTune>(index),*centre,radius,GetTickCount64());
}
// R37 U1 row 14: a script zone on an item carried by `hand` (0/1; 2 = world): drawn with that
// hand each render when the item is that hand's script display (no physics hold).
void publishGripZoneOn(const NativeString* key,const Vec3* centre,float radius,unsigned hand){
    const int index=gripTuneIndexOf(key);
    if(!allowed()||index<0||!centre)return;
    const bool carried=hand<2&&nativePhysicalToolsEnabled()&&scriptCarriedHandTool(static_cast<HandTool>(nativeHandToolKind(hand)))&&
        !nativeHeldGripTicket(lifecycle.epoch,hand);
    publishFramedGripZone(lifecycle.epoch,static_cast<unsigned>(index),*centre,radius,carried?GripZoneHandLeft+hand:GripZoneWorld);
}
// R37 U5 row 13: a zone on the head (the worn gas mask's filter), drawn on the headset each render;
// `centre` (world, what decisions use) and `headLocal` (camera axes: x right, y up, z back).
void publishGripZoneHead(const NativeString* key,const Vec3* centre,const Vec3* headLocal,float radius){
    const int index=gripTuneIndexOf(key);
    if(!allowed()||index<0||!centre||!headLocal)return;
    publishNativeHeadGripZone(lifecycle.epoch,static_cast<unsigned>(index),*centre,*headLocal,radius);
}
// R37 U4 row 7 (user on 1421: the bolt cutters show ONE zone that does not follow the handles): a
// zone shown as several parts of one key (part >= 1 keeps its own entry, never merged by
// distance, grip_tuning.h GripZones::publish), framed on the carrying hand as above.
void publishGripZonePartOn(const NativeString* key,const Vec3* centre,float radius,unsigned hand,unsigned part){
    const int index=gripTuneIndexOf(key);
    if(!allowed()||index<0||!centre||part<1||part>8)return;
    const bool carried=hand<2&&nativePhysicalToolsEnabled()&&scriptCarriedHandTool(static_cast<HandTool>(nativeHandToolKind(hand)))&&
        !nativeHeldGripTicket(lifecycle.epoch,hand);
    publishFramedGripZone(lifecycle.epoch,static_cast<unsigned>(index),*centre,radius,carried?GripZoneHandLeft+hand:GripZoneWorld,part);
}
// R37 U1 row 14: the script's zone mesh for ring entry `zone`, placed natively every render.
bool gripZoneMesh(uint64_t token,unsigned slot,const EntityIdentity* mesh,unsigned zone,float unit){
    return mesh&&allowed()&&token==lifecycle.epoch&&registerNativeGripZoneMesh(token,slot,*mesh,zone,unit);
}
// R37 U1 fixture probe (read-only): the zone mesh showing (key, part).
bool gripZoneMeshFor(uint64_t token,const NativeString* key,unsigned part,EntityIdentity* mesh){
    if(!mesh)return false;*mesh=EntityIdentity{};
    const int index=gripTuneIndexOf(key);
    return allowed()&&token==lifecycle.epoch&&index>=0&&nativeGripZoneMeshFor(token,static_cast<unsigned>(index),part,*mesh);
}
// R37 U1 row 17: a round/shell display placed on the gun of `kind` this update.
bool latchHeldDisplay(uint64_t token,unsigned kind,const EntityIdentity* mesh){
    if(!mesh||!allowed()||token!=lifecycle.epoch||kind>1)return false;
    const unsigned side=gunControllerSide(token,kind);
    return side<2&&latchNativeHeldDisplay(token,side,*mesh);
}
// R88l: a display riding the world prop `side`'s hand physically holds (the dog tag's native open copy showing
// its code), latched on that held body as drawn every render. Unlike VR_LatchDisplay (a hand anchor), it never
// promotes the hand to the update's served root, so the hand keeps following its controller.
bool latchHeldHandDisplay(uint64_t token,unsigned side,const EntityIdentity* mesh){
    return mesh&&allowed()&&token==lifecycle.epoch&&side<2&&latchNativeHeldDisplay(token,side,*mesh);
}
// R88j: a round display seating into a revolver chamber, latched on that chamber bone of the gun mesh as drawn.
bool latchHeldBoneDisplay(uint64_t token,unsigned kind,const EntityIdentity* mesh,const EntityIdentity* gunMesh,const NativeString* bone){
    const char* text=nullptr;size_t length=0;
    if(!mesh||!gunMesh||!allowed()||token!=lifecycle.epoch||kind>1||!sourceStringView(bone,31,text,length)||!text||!length)return false;
    const unsigned side=gunControllerSide(token,kind);
    return side<2&&latchNativeHeldBoneDisplay(token,side,*mesh,*gunMesh,text,length);
}
// R37 U1 fixture probe (read-only, native_hands.cpp DrawnPairProbe).
bool drawnPairConfigure(uint64_t token,unsigned slot,const EntityIdentity* subject,bool reticle,const EntityIdentity* reference,
    unsigned mode,const Vec3* origin,const Vec3* axis,unsigned hand){
    return subject&&reference&&origin&&axis&&allowed()&&token==lifecycle.epoch&&
        configureNativeDrawnPairProbe(token,slot,*subject,reticle,*reference,mode,*origin,*axis,hand);
}
float drawnPairValue(uint64_t token,unsigned slot,unsigned field){
    return allowed()&&token==lifecycle.epoch?readNativeDrawnPairProbe(token,slot,field):-1.f;
}
bool drawnPairReset(uint64_t token,unsigned slot){return allowed()&&token==lifecycle.epoch&&resetNativeDrawnPairProbe(token,slot);}
// R37 U4 fixture probe extension (read-only; native_hands.cpp setNativeDrawnPairLocal).
bool drawnPairLocal(uint64_t token,unsigned slot,const NativeString* subjectBone,const NativeString* referenceBone,bool axisLocal,
    const Vec3* refOrigin,const Vec3* refAxis,const Vec3* subjectPoint,const Vec3* subjectAxis){
    if(!refOrigin||!refAxis||!subjectPoint||!subjectAxis||!allowed()||token!=lifecycle.epoch)return false;
    char names[2][32]{};const NativeString* sources[2]{subjectBone,referenceBone};
    for(unsigned i=0;i<2;++i){
        const char* text=nullptr;size_t length=0;
        if(sources[i]&&sourceStringView(sources[i],31,text,length)&&text&&length){std::memcpy(names[i],text,length);names[i][length]=0;}
    }
    return setNativeDrawnPairLocal(token,slot,names[0],names[1],axisLocal,*refOrigin,*refAxis,*subjectPoint,*subjectAxis);
}
// R37 debug 2d row 17 fixture probe (read-only, native_hands.cpp InsertionProbe): the drawn round
// against the gun mesh's own chamber axes, hole radii and cylinder solid, given by the fixture.
bool insertionProbeConfigure(uint64_t token,unsigned gunSide,unsigned roundSide,unsigned kind,const EntityIdentity* gunMesh,const NativeString* bone){
    if(!gunMesh||!allowed()||token!=lifecycle.epoch)return false;
    char name[32]{};const char* text=nullptr;size_t length=0;
    if(!bone||!sourceStringView(bone,31,text,length)||!text||!length)return false;
    std::memcpy(name,text,length);name[length]=0;
    const bool configured=configureNativeInsertionProbe(token,gunSide,roundSide,kind,*gunMesh,name);
    if(configured && kind==1 && perfEnabled()){
        profileShellEntry(16000);
        log("Private near-port profile started: tick=%llu",static_cast<unsigned long long>(GetTickCount64()));
    }
    return configured;
}
bool insertionProbeAxis(uint64_t token,const Vec3* origin,const Vec3* dir,const Vec3* params){
    return origin&&dir&&params&&allowed()&&token==lifecycle.epoch&&addNativeInsertionProbeAxis(token,*origin,*dir,*params);
}
bool insertionProbeShape(uint64_t token,const Vec3* cylCentre,const Vec3* cylAxis,float outer,const Vec3* roundOrigin,const Vec3* roundAxis){
    return cylCentre&&cylAxis&&roundOrigin&&roundAxis&&allowed()&&token==lifecycle.epoch&&
        setNativeInsertionProbeShape(token,*cylCentre,*cylAxis,outer,*roundOrigin,*roundAxis);
}
bool insertionProbeSample(uint64_t token,float s,float r){return allowed()&&token==lifecycle.epoch&&addNativeInsertionProbeSample(token,s,r);}
float insertionProbeValue(uint64_t token,unsigned field){return allowed()&&token==lifecycle.epoch?readNativeInsertionProbe(token,field):-1.f;}
bool insertionProbeReset(uint64_t token){return allowed()&&token==lifecycle.epoch&&resetNativeInsertionProbe(token);}
// R37 U2 row 3 fixture probe (read-only, native_hands.cpp AimPairProbe).
bool aimPairConfigure(uint64_t token,const EntityIdentity* gun,unsigned primary,unsigned support){
    return gun&&allowed()&&token==lifecycle.epoch&&configureNativeAimPairProbe(token,*gun,primary,support);
}
float aimPairValue(uint64_t token,unsigned field){return allowed()&&token==lifecycle.epoch?readNativeAimPairProbe(token,field):-1.f;}
bool aimPairReset(uint64_t token){return allowed()&&token==lifecycle.epoch&&resetNativeAimPairProbe(token);}
// R37 U2 row 9 fixture probe (read-only; background test only). A null body clears it (the
// fixture clears it before destroying the body; the probe never outlives the world epoch).
bool insideProbeConfigure(uint64_t token,void* body){
    wchar_t background[4]{};
    if(!allowed()||token!=lifecycle.epoch||GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)!=1||background[0]!=L'1')return false;
    return configureNativeInsideProbe(token,body);
}
bool insideProbeBox(uint64_t token,const Vec3* centre,const Vec3* half,const Vec3* x,const Vec3* y){
    return centre&&half&&x&&y&&allowed()&&token==lifecycle.epoch&&addNativeInsideProbeBox(token,*centre,*half,*x,*y);
}
float insideProbeValue(uint64_t token,unsigned side,unsigned field,bool reset){return allowed()&&token==lifecycle.epoch?readNativeInsideProbe(token,side,field,reset):-1.f;}
// R37 U1 fixture probe (read-only): reticle renders placed natively / updates held.
unsigned aimReticleProbe(uint64_t token,unsigned field){
    if(!allowed()||token!=lifecycle.epoch||aimReticle.epoch!=token)return 0;
    return field==0?aimReticle.placedRenders:(field==1?aimReticle.heldRenders:(aimReticle.live?1u:0u));
}
// The points of one hand a script zone tests: 0 the tracked controller grip (the
// point these zones measured before R17, so none gets stricter), 1 the palm,
// 2..6 the fingertips of fingers 0..4.
bool indexPad(uint64_t token,unsigned side,Vec3* point){
    if(!point)return false;
    *point={};
    return allowed() && token==lifecycle.epoch && readNativeDrawnIndexPad(token,side,*point);
}
bool rollerCase(uint64_t token,unsigned side,const Matrix* frame){
    return frame && interaction() && token==lifecycle.epoch && setNativeRollerCase(token,side,*frame);
}
bool handZonePoint(uint64_t token,unsigned side,unsigned index,Vec3* point){
    if(!point)return false;*point={};
    if(!allowed()||token!=lifecycle.epoch||side>1||index>6)return false;
    if(index==0){
        ControllerFrame frame;
        if(!controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame))return false;
        *point={frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]};return finite(*point);
    }
    return readNativeHandPoint(token,side,static_cast<int>(index)-2,*point);
}
// Nearest of those points to a centre; -1 when the hand has none.
float handZoneDistance(uint64_t token,unsigned side,const Vec3* centre){
    if(!centre||!finite(*centre))return -1.f;
    float best=-1.f;
    ControllerFrame frame;
    if(allowed()&&token==lifecycle.epoch&&side<2&&
       controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)){
        const Vec3 d=subtract({frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]},*centre);best=std::sqrt(dot(d,d));
    }
    HandPoints hand;float nearest=-1.f;
    if(allowed()&&token==lifecycle.epoch&&side<2&&readNativeHandPoints(token,side,hand)&&hand.select(*centre,-1,nearest)>=0&&
       (best<0||nearest<best))best=nearest;
    return best;
}
int64_t gripCatchEdge(uint64_t token,unsigned side){
    return interaction()&&token==lifecycle.epoch?readNativeGripCatch(token,side):0;
}
bool consumeGripCatch(uint64_t token,unsigned side,int64_t press){
    return interaction()&&token==lifecycle.epoch&&consumeNativeGripCatch(token,side,press);
}
bool gripZoneRead(unsigned index,unsigned* id,Vec3* centre,float* radius){
    if(!id||!centre||!radius)return false;*id=0;*centre={};*radius=0;
    GripZone zone;
    if(!allowed()||!gripTuneState().show||!gripZones().read(index,GetTickCount64(),zone))return false;
    *id=zone.id;*centre=zone.centre;*radius=zone.radius;return true;
}
bool remoteGrabSelf(uint64_t token,void* body){
    return interaction()&&token==lifecycle.epoch&&setRemoteGrabSelf(token,body);
}
void* remoteGrabCandidate(uint64_t token,unsigned side,unsigned index,Vec3* point){
    if(!point)return nullptr;*point={};
    return interaction()&&token==lifecycle.epoch?readRemoteGrabCandidate(token,side,index,*point):nullptr;
}
bool remotePullBegin(uint64_t token,unsigned side,void* body,bool readable){
    return body&&interaction()&&token==lifecycle.epoch&&beginRemotePull(token,side,body,readable);
}
void* remotePullBody(uint64_t token,unsigned side){
    return allowed()&&token==lifecycle.epoch?remotePullWrapper(token,side):nullptr;
}
bool configureRemoteGrab(unsigned mode){if(!allowed()||mode>5)return false;setRemoteGrabMode(mode);return true;}
unsigned remoteGrabSetting(){return allowed()?remoteGrabMode():0;}
// Read-only (tests): the published bag visuals while fresh.
bool privateBagVisuals(uint64_t epoch,bool* laser,bool* ring,float* progress){
    if(!laser||!ring||!progress)return false;*laser=*ring=false;*progress=0;
    if(!physicalRoundSourceProbe()||epoch!=lifecycle.epoch)return false;
    Vec3 a,b;*laser=scriptBagLaser(a,b);*ring=scriptBagCraftRing(a,*progress);return true;
}
// R86 (user: "bringing an unused gas canister to the save lamp, where there'd
// be a 3-second circle progress bar until it's used, like the progress circle
// used for crafting"). The same BVR_Craft ring, anchored at a world point while
// the bag is closed. Fresh for 100 ms; the publisher redraws it every update.
struct WorldRing {Vec3 anchor{};float progress=0;uint64_t stamp=0,epoch=0;} worldRing;
// R86 ground-pour landing preview: drawn in the late eye pass (BVR_Pour) like
// the ring, because the in-scene additive billboard came out colourless in
// the 1770/1771 eye captures (the scene pass greys a dim orange on a dark
// floor). The script hides it while the view of the landing point is blocked.
struct PourPreview {Vec3 anchor{},normal{};uint64_t stamp=0,epoch=0;} pourPreview;
bool publishPourPreview(uint64_t epoch,const Vec3* anchor,const Vec3* normal,bool show){
    if(!allowed()||epoch!=lifecycle.epoch||!anchor||!normal)return false;
    if(!show||!finite(*anchor)||!finite(*normal)){pourPreview={};return true;}
    pourPreview={*anchor,*normal,GetTickCount64(),epoch};return true;
}
// Read-only: the preview the native hook would draw now (tests and logs).
// scriptPourPreview is declared in script_bridge.h.
bool pourPreviewPose(Vec3* anchor,Vec3* normal){
    if(!anchor||!normal)return false;
    *anchor={};*normal={};return scriptPourPreview(*anchor,*normal);
}
bool publishWorldRing(uint64_t epoch,const Vec3* anchor,float progress){
    if(!allowed()||epoch!=lifecycle.epoch||!anchor)return false;
    if(!finite(*anchor)||!std::isfinite(progress)||progress<=0.f){worldRing={};return true;}
    worldRing={*anchor,std::clamp(progress,0.f,1.f),GetTickCount64(),epoch};return true;
}
// Published by the bag UI each GUI frame it wants them drawn (fresh 100 ms).
bool publishBagVisuals(uint64_t epoch,bool laser,const Vec3* from,const Vec3* to,bool ring,const Vec3* anchor,float progress){
    if(!allowed()||epoch!=lifecycle.epoch||!from||!to||!anchor)return false;
    const auto now=GetTickCount64();bagVisuals.epoch=epoch;bagVisuals.placement=bagPoseStore.pose;
    if(laser&&finite(*from)&&finite(*to)){bagVisuals.from=*from;bagVisuals.to=*to;bagVisuals.laserStamp=now;}else bagVisuals.laserStamp=0;
    if(ring&&finite(*anchor)&&std::isfinite(progress)){bagVisuals.ring=*anchor;bagVisuals.progress=std::clamp(progress,0.f,1.f);bagVisuals.ringStamp=now;}
    else bagVisuals.ringStamp=0;
    return true;
}
bool bagPanelPointer(uint64_t epoch,unsigned side,Vec3* uv){
    if(uv)*uv={};
    Matrix pose;unsigned bagSide=2;BagPanelFrame frame;ControllerFrame hand;
    if(!uv||!allowed()||epoch!=lifecycle.epoch||side>1||!bagPoseRead(pose,bagSide)||bagSide==side||
       !bagPanelFrame(pose,bagPanelAspect,frame)||
       !controllers.read(epoch,lifecycle.world,controllerGeneration,side,GetTickCount64(),hand))return false;
    float u=0,v=0,depth=0;
    if(!bagPanelPoint(frame,{hand.grip.m[3],hand.grip.m[7],hand.grip.m[11]},.05f,u,v,depth))return false;
    *uv={u*bagPanelVirtualWidth,v*bagPanelVirtualHeight,depth};return true;
}
bool bagPanelReady(){return allowed()&&motionInputEnabled()&&lifecycle.bag_open&&guiBagPanel();}
// World point of a bag-panel coordinate (u,v in 0..1, y down), offset along
// the panel normal. Read-only; used by guides and tests to target the panel.
bool bagPanelWorldPoint(uint64_t token,float u,float v,float lift,Vec3* out){
    Matrix pose;unsigned side=2;BagPanelFrame frame;
    if(!out||token!=lifecycle.epoch||!bagPoseRead(pose,side)||!bagPanelFrame(pose,guiBagAspect(),frame)||
       !std::isfinite(u)||!std::isfinite(v)||!std::isfinite(lift))return false;
    const float x=(u-.5f)*frame.width,y=(.5f-v)*frame.height;
    *out={frame.centre.x+frame.right.x*x+frame.up.x*y+frame.normal.x*lift,
          frame.centre.y+frame.right.y*x+frame.up.y*y+frame.normal.y*lift,
          frame.centre.z+frame.right.z*x+frame.up.z*y+frame.normal.z*lift};
    return true;
}
unsigned readPanelPointer(unsigned surface,unsigned page,Vec3* out) {
    if(!out)return 0;*out={};
    if(!allowed()||surface!=currentPanelSurface())return 0;
    if(surface==2&&lifecycle.bag_open){
        if(panelSurface!=surface||panelPage!=page){resetPanelPointers();bagPointer.reset();panelSurface=surface;panelPage=page;}
        return readBagPointer(out);
    }
    auto& pointer=privatePanelEnabled?privatePanelPointer:panelPointers[panelHand];
    if(panelSurface!=surface||panelPage!=page){resetPanelPointers();privatePanelPointer.reset();panelSurface=surface;panelPage=page;return 0;}
    PanelPoint point;const auto kind=pointer.consume(lifecycle.epoch,surface,GetTickCount64(),point);
    *out={point.x,point.y,0};return static_cast<unsigned>(kind);
}
bool publishPanelProbe(bool enabled,unsigned surface,float x,float y,float trigger,bool valid) {
    wchar_t flag[4]{};
    if(!allowed()||GetEnvironmentVariableW(L"BUNKER_VR_PANEL_PROBE",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    privatePanelEnabled=enabled;
    if(!enabled){privatePanelPointer.reset();return true;}
    privatePanelPointer.sample(lifecycle.epoch,UINT64_MAX,surface,1,++privatePanelFrame,GetTickCount64(),valid,{x,y},trigger);
    return true;
}
bool publishInventoryProbe(bool enabled,bool down) {
    wchar_t flag[4]{};
    if(!allowed()||GetEnvironmentVariableW(L"BUNKER_VR_INVENTORY_PROBE",flag,4)!=1||flag[0]!=L'1'||
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    if(!enabled){inventoryEdgeProbe={};return true;}
    const bool active[3]{true,false,false},buttons[3]{down,false,false};
    inventoryEdgeProbe.enabled=true;
    inventoryEdgeProbe.input.sample(lifecycle.epoch,UINT64_MAX,++inventoryEdgeProbe.frame,GetTickCount64(),true,active,buttons);
    return true;
}
void bindCamera(uint64_t token,void* camera) {
    if(!allowed() || token!=lifecycle.epoch || !lifecycle.entered) return;
    if(playerCamera!=camera) log("Script player camera bound epoch=%llu camera=%p",static_cast<unsigned long long>(token),camera);
    playerCamera=camera;
}
// R24 (user 2026-11-13: in no_mans_land "it was supposed to play a cutscene"
// at Lambert's crater, "nothing happened"). Native look-at triggers and
// CheckIsOnScreen test the engine's player camera, which in VR keeps the flat
// game's body yaw and level pitch between renders (the eyes are built from it
// at render time only). Trigger_SeeFriend needs the centre of the view on a
// cube ~33 deg below the crater rim, so a level native camera never fires it.
// Under VR motion controls these two native tests run with the player camera
// leased to the player's actual head (world pose and headset field of view
// published each input sample) and restored right after (camera_lease.h).
struct HeadViewPublication {uint64_t epoch=0,stamp=0;Matrix world=identity();float fovY=0,aspect=0;bool valid=false;} headView;
struct HeadLookStats {uint64_t lookAt=0,onScreen=0,refused=0,why[7]{};unsigned reports=0;uint64_t since=0;} headLookStats;
struct HolsterGuideEyes {
    Vec3 eye[2]{};
    float clearance=0;
    uint64_t epoch=0,world=0,stamp=0;
} holsterGuideEyes;
bool observeWorldSize(uint64_t epoch,unsigned side,Vec3* result){
    if(!result||side>1||!physicalSourceSessionActive()||!epoch||epoch!=holsterGuideEyes.epoch||
       epoch!=lifecycle.epoch||holsterGuideEyes.world!=lifecycle.world)return false;
    const Vec3 separation=subtract(holsterGuideEyes.eye[0],holsterGuideEyes.eye[1]);
    *result={std::sqrt(dot(separation,separation)),observedHandMeshScale(epoch,side),0.f};
    return finite(*result)&&result->y>0;
}
bool gunHolsterDepositReady(uint64_t epoch,unsigned side,unsigned kind){
    return side<2 && kind<2 && interaction() && epoch==lifecycle.epoch &&
        gunHolsterGestures[side][kind].depositReady();
}
bool holsterGuideEyesClear(uint64_t epoch,const Matrix* model,const Vec3* lo,const Vec3* hi){
    const auto now=GetTickCount64();
    if(!model || !lo || !hi || !interaction() || epoch!=lifecycle.epoch ||
       epoch!=holsterGuideEyes.epoch || lifecycle.world!=holsterGuideEyes.world ||
       now<holsterGuideEyes.stamp || now-holsterGuideEyes.stamp>100 || !rigidMatrix(*model))return false;
    const auto local=inverseRigid(*model);
    for(const auto& eye:holsterGuideEyes.eye)
        if(!holsterGuideEyeClear(transform(local,eye),*lo,*hi,holsterGuideEyes.clearance))return false;
    return true;
}
void publishHeadView(const XrRuntime& xr,const Matrix& worldFromHead) {
    float fovY=1.75f,aspect=.9f;
    const auto& f=xr.view(0).fov;
    if(f.angleUp>f.angleDown&&f.angleRight>f.angleLeft&&f.angleUp<1.5f&&f.angleDown>-1.5f&&f.angleRight<1.5f&&f.angleLeft>-1.5f){
        fovY=f.angleUp-f.angleDown;
        const float h=std::tan(f.angleUp)-std::tan(f.angleDown),w=std::tan(f.angleRight)-std::tan(f.angleLeft);
        if(h>.01f&&w>.01f)aspect=w/h;
    }
    // r24f: 62 of 64 look-at polls refused as "no head": the published pose is
    // tracking -> world, which carries the VR world scale, so it is not rigid.
    // The look-at needs only the head's world position and direction: rebuild
    // an orthonormal frame (Gram-Schmidt on the forward and up axes).
    Matrix rigid=worldFromHead;
    Vec3 z{rigid.m[2],rigid.m[6],rigid.m[10]},y{rigid.m[1],rigid.m[5],rigid.m[9]};
    bool valid=unit(z);
    if(valid){const float d=dot(y,z);y={y.x-z.x*d,y.y-z.y*d,y.z-z.z*d};valid=unit(y);}
    if(valid){
        const Vec3 x=cross(y,z);
        rigid.m[0]=x.x;rigid.m[4]=x.y;rigid.m[8]=x.z;rigid.m[1]=y.x;rigid.m[5]=y.y;rigid.m[9]=y.z;
        rigid.m[2]=z.x;rigid.m[6]=z.y;rigid.m[10]=z.z;rigid.m[12]=rigid.m[13]=rigid.m[14]=0;rigid.m[15]=1;
        valid=rigidMatrix(rigid);
    }
    headView={lifecycle.epoch,GetTickCount64(),valid?rigid:worldFromHead,fovY,aspect,valid};
}
bool trackedHeadFrame(uint64_t epoch,Matrix* out) {
    const auto now=GetTickCount64();
    if(!out||!interaction()||!headView.valid||epoch!=lifecycle.epoch||headView.epoch!=epoch||
       now<headView.stamp||now-headView.stamp>100)return false;
    *out=headView.world;
    return true;
}
CameraAccess headCameraAccess() {
    // Same native getters as the stereo renderer (runtime.cpp cameraAccess).
    return {reinterpret_cast<CameraAccess::Getter>(base+bvr::retail::camera_get_view),reinterpret_cast<CameraAccess::Getter>(base+bvr::retail::camera_get_projection),
            reinterpret_cast<CameraAccess::Getter>(base+bvr::retail::camera_get_frustum),reinterpret_cast<CameraAccess::Getter>(base+bvr::retail::camera_get_extended_frustum)};
}
// Leases `camera` to the head only when it is the bound player camera, VR
// motion controls are active and the head sample is fresh.
// r24c: the player look-at camera (root+0x170 -> +0x130) is the bound player
// camera, but CheckIsOnScreen's viewport camera (map handler +0x430 -> +0x18)
// was a different object every call (onScreen=0, refused=50). It is accepted
// as the player's view only when it is a perspective camera at the player
// camera's position (within 0.5 m); identities are logged once per epoch.
bool viewportShowsPlayerView(void* camera) {
    if(!camera||!playerCamera)return false;
    if(camera==playerCamera)return true;
    Vec3 a{},b{};int type=1;
    std::memcpy(&a,static_cast<unsigned char*>(camera)+0x10,sizeof(a));
    std::memcpy(&b,static_cast<unsigned char*>(playerCamera)+0x10,sizeof(b));
    std::memcpy(&type,static_cast<unsigned char*>(camera)+0x40,sizeof(type));
    const Vec3 d=subtract(a,b);
    const bool same=type==0&&finite(a)&&finite(b)&&dot(d,d)<.25f;
    static uint64_t reported=0;
    if(reported!=lifecycle.epoch){reported=lifecycle.epoch;
        log("Head look-at viewport camera: viewport=%p player=%p perspective=%d separation=%g accepted=%d",
            camera,playerCamera,type==0,std::sqrt(dot(d,d)),same);}
    return same;
}
struct HeadCameraScope {
    CameraLease lease;bool active=false;
    explicit HeadCameraScope(void* camera,bool viewport=false) {
        const auto now=GetTickCount64();
        // r24e: 64 of 65 look-at polls refused; count each reason separately.
        const unsigned reason=!camera?0:!allowed()?1:!motionInputEnabled()?2:
            (viewport?!viewportShowsPlayerView(camera):camera!=playerCamera)?3:
            (!headView.valid||headView.epoch!=lifecycle.epoch)?4:(now<headView.stamp||now-headView.stamp>150)?5:6;
        if(reason==4){
            static uint64_t reported=0;
            if(log&&reported!=lifecycle.epoch){reported=lifecycle.epoch;
                const auto& m=headView.world;
                log("Head look-at no head: valid=%d headEpoch=%llu epoch=%llu x=(%g,%g,%g) y=(%g,%g,%g) z=(%g,%g,%g) t=(%g,%g,%g) w=(%g,%g,%g,%g)",
                    headView.valid,static_cast<unsigned long long>(headView.epoch),static_cast<unsigned long long>(lifecycle.epoch),
                    m.m[0],m.m[4],m.m[8],m.m[1],m.m[5],m.m[9],m.m[2],m.m[6],m.m[10],m.m[3],m.m[7],m.m[11],m.m[12],m.m[13],m.m[14],m.m[15]);}
        }
        if(reason<6){++headLookStats.refused;++headLookStats.why[reason];return;}
        active=lease.acquire(camera,headCameraAccess())&&lease.apply(headView.world,headView.fovY,headView.aspect);
        if(!active){lease.restore();++headLookStats.refused;++headLookStats.why[6];}
    }
};
using LookAtUpdate=void (*)(void*,float);LookAtUpdate originalLookAtUpdate=nullptr;
using OnScreenCheck=uint64_t (*)(void*,char);OnScreenCheck originalOnScreenCheck=nullptr;
void* nativePlayerCameraForLookAt(){
    auto* root=*reinterpret_cast<unsigned char**>(base+bvr::retail::game_root);
    auto* player=root?*reinterpret_cast<unsigned char**>(root+0x170):nullptr;
    return player?*reinterpret_cast<void**>(player+0x130):nullptr;
}
void* nativeViewportCameraForOnScreen(){
    auto* root=*reinterpret_cast<unsigned char**>(base+bvr::retail::game_root);
    auto* graphics=root?*reinterpret_cast<unsigned char**>(root+0x178):nullptr;
    auto* viewport=graphics?*reinterpret_cast<unsigned char**>(graphics+0x430):nullptr;
    return viewport?*reinterpret_cast<void**>(viewport+0x18):nullptr;
}
void reportHeadLook(){
    const auto now=GetTickCount64();
    if(!headLookStats.since)headLookStats.since=now;
    if(now-headLookStats.since<10000||headLookStats.reports>=30)return;
    ++headLookStats.reports;headLookStats.since=now;
    const auto& w=headLookStats.why;
    log("Head look-at view: lookAt=%llu onScreen=%llu refused=%llu (noCamera=%llu notAllowed=%llu noMotion=%llu otherCamera=%llu noHead=%llu staleHead=%llu lease=%llu) headAge=%llu",static_cast<unsigned long long>(headLookStats.lookAt),
        static_cast<unsigned long long>(headLookStats.onScreen),static_cast<unsigned long long>(headLookStats.refused),
        (unsigned long long)w[0],(unsigned long long)w[1],(unsigned long long)w[2],(unsigned long long)w[3],(unsigned long long)w[4],(unsigned long long)w[5],(unsigned long long)w[6],
        (unsigned long long)(headView.stamp&&now>=headView.stamp?now-headView.stamp:0));
}
// 1401a1740: cLuxEntity player look-at update (entity, dt). Fields per
// 14019d730: +0x568 callback name (+0x578 length), +0x594 0.3 s poll timer,
// +0x59f pending flag. Early outs are mirrored so idle entities never lease.
void hookedLookAtUpdate(void* entity,float dt) {
    auto* e=static_cast<unsigned char*>(entity);
    const bool polls=e&&(*reinterpret_cast<uint64_t*>(e+0x578)!=0||e[0x59f])&&!(*reinterpret_cast<float*>(e+0x594)>0.f);
    if(!polls){originalLookAtUpdate(entity,dt);return;}
    HeadCameraScope scope(nativePlayerCameraForLookAt());
    if(scope.active)++headLookStats.lookAt;
    originalLookAtUpdate(entity,dt);
    reportHeadLook();
}
// 140187590: cLuxEntity::CheckIsOnScreen(abUseRayCast) on the viewport camera.
uint64_t hookedOnScreenCheck(void* entity,char rayCast) {
    void* viewport=nativeViewportCameraForOnScreen();
    {
        // r24d: onScreen=0 refused=64 with no viewport-camera report, so the
        // viewport chain gave no camera. Record the chain once per epoch.
        static uint64_t reported=0;
        if(log&&reported!=lifecycle.epoch){reported=lifecycle.epoch;
            auto* root=*reinterpret_cast<unsigned char**>(base+bvr::retail::game_root);
            auto* handler=root?*reinterpret_cast<unsigned char**>(root+0x178):nullptr;
            auto* view=handler?*reinterpret_cast<unsigned char**>(handler+0x430):nullptr;
            log("Head look-at on-screen chain: root=%p handler=%p viewport=%p camera=%p player=%p lookAtCamera=%p motion=%d",
                root,handler,view,viewport,playerCamera,nativePlayerCameraForLookAt(),motionInputEnabled());}
    }
    // Without a viewport camera the player camera is the only view to lease;
    // the lease is restored right after the native check either way.
    HeadCameraScope scope(viewport?viewport:nativePlayerCameraForLookAt(),viewport!=nullptr);
    if(scope.active)++headLookStats.onScreen;
    return originalOnScreenCheck(entity,rayCast);
}
// World-mechanism fixtures publish the physical hands in native world metres.
// The private stereo renderer consumes tracking space. A scripted teleport
// between rooms moves the native camera without moving the physical stage.
bool setPrivateStereoStageOffset(uint64_t epoch,const Vec3* offset){
    if(!offset||!finite(*offset)||!physicalSourceSessionActive()||epoch!=lifecycle.epoch)return false;
    physicalSourceInput.stereoStageOffset=*offset;
    physicalSourceInput.stereoStageEpoch=epoch;
    return true;
}
// Private synthetic sessions: the head looks along a world direction.
bool setPrivateSourceHeadLook(uint64_t epoch,const Vec3* direction) {
    if(!direction||epoch!=lifecycle.epoch||(!physicalSourceSessionActive() &&
       !(lifecycle.wiring_animation && physicalRoundSourceProbe())))return false;
    const Vec3 d=*direction;const float horizontal=std::sqrt(d.x*d.x+d.z*d.z);
    if(!finite(d)||horizontal+std::fabs(d.y)<1e-4f){syntheticHeadSet=false;return false;}
    // OpenXR head: -Z forward, +Y up. Yaw about +Y, then pitch about local +X.
    const float yaw=std::atan2(-d.x,-d.z),pitch=std::atan2(d.y,horizontal);
    const Quat qy{0,std::sin(yaw*.5f),0,std::cos(yaw*.5f)},qx{std::sin(pitch*.5f),0,0,std::cos(pitch*.5f)};
    syntheticHeadRotation={qy.w*qx.x+qy.x*qx.w+qy.y*qx.z-qy.z*qx.y,qy.w*qx.y-qy.x*qx.z+qy.y*qx.w+qy.z*qx.x,
        qy.w*qx.z+qy.x*qx.y-qy.y*qx.x+qy.z*qx.w,qy.w*qx.w-qy.x*qx.x-qy.y*qx.y-qy.z*qx.z};
    syntheticHeadSet=true;syntheticHeadEpoch=epoch;return true;
}
bool handDiagnostic() {return allowed()&&nativeHandsEnabled();}
bool bindHand(uint64_t token,int side,void* mesh) {return allowed()&&bindNativeHand(token,side,mesh);}
bool poseGuideHand(uint64_t token,unsigned side,unsigned pose,const EntityIdentity* mesh,const Matrix* grip,Matrix* socket){
    return allowed()&&mesh&&grip&&socket&&poseNativeGuideHand(token,side,pose,*mesh,*grip,*socket);
}
void clearHands() {if(allowed())clearNativeHands();}
bool itemProbe() {return allowed()&&nativeItemProbeEnabled();}
bool bindItemProbe(uint64_t token,void* mesh) {return allowed()&&bindNativeItemProbe(token,mesh);}
bool handShapeProbe(uint64_t token,unsigned fit,void* world) {return allowed()&&verifyNativeHandShapes(token,fit,world);}
bool validateWeaponMuzzle(const Matrix* pose) {
    if(!allowed()||!pose)return false;
    const bool accepted=rigidMatrix(*pose);
    static unsigned samples=0;
    if(samples++<2)log("Script muzzle matrix validation: diagonal=(%g,%g,%g,%g) accepted=%d",pose->m[0],pose->m[5],pose->m[10],pose->m[15],accepted);
    return accepted;
}
bool normalizeWeaponSocket(const Matrix* source,Matrix* output) {
    return allowed()&&source&&output&&weaponSocketFrame(*source,*output);
}
bool weaponStateProbe();
void reportAmmunitionLoad(unsigned index,bool loaded) {
    if(allowed()&&(nativeHandsEnabled()||weaponStateProbe())&&index<4)
        log("Native ammunition resource load: index=%u loaded=%d",index,loaded);
}
void reportHandTouchProbe(unsigned index,bool passed) {
    if(allowed()&&nativeHandsEnabled()&&index<8)
        log("Native script hand touch bridge: index=%u passed=%d",index,passed);
}
bool weaponStateProbe() {
    wchar_t option[4]{};
    return allowed() && GetEnvironmentVariableW(L"BUNKER_VR_WEAPON_STATE_PROBE",option,4)==1 && option[0]==L'1';
}
bool roundSaveProbe() {
    wchar_t option[4]{};
    const bool fire=weaponFireSessionProbe();
    return (weaponStateProbe()||fire)&&GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)==1&&option[0]==L'1';
}
bool physicalRoundSourceProbe() {
    wchar_t option[4]{};
    return allowed()&&GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)==1&&option[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_PHYSICAL_ROUND_SOURCE_PROBE",option,4)==1&&option[0]==L'1';
}
bool roundRecoveryProbeEnabled() {
    wchar_t option[4]{};
    return allowed()&&GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)==1&&option[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_ROUND_RECOVERY_PROBE",option,4)==1&&option[0]==L'1';
}
bool roundRecoveryProbePlacement(uint64_t epoch,unsigned kind,unsigned axis,float angle,const Matrix* root,Matrix* model) {
    if(!model)return false;*model=identity();
    if(!roundRecoveryProbeEnabled()||epoch!=lifecycle.epoch||kind>=2||axis>=3||!std::isfinite(angle)||
       angle<0||angle>3.1415927f||!root||!rigidMatrix(*root))return false;
    Matrix local,fingers[19];if(!leftReloadGrip(kind,local,fingers))return false;
    // Deliberately MISALIGNED initial state for the native motor fixture.
    // This is not a production pickup position or a desired end-state write.
    Matrix initial=identity();const unsigned j=(axis+1)%3,k=(axis+2)%3;
    initial.m[j*4+j]=initial.m[k*4+k]=std::cos(angle);
    initial.m[j*4+k]=-std::sin(angle);initial.m[k*4+j]=std::sin(angle);
    initial.m[3]=.025f;initial.m[7]=.01f;initial.m[11]=.012f;
    *model=multiply(*root,multiply(local,initial));return rigidMatrix(*model);
}
bool dispatchNativeAnalog(void* player,int id,const Vec3* amount) {
    if(!allowed()||!owner()||!player||!amount||!finite(*amount)||(id!=0&&id!=3))return false;
    auto root=*reinterpret_cast<unsigned char**>(base+bvr::retail::game_root);
    if(!root||player!=*reinterpret_cast<void**>(root+0x170))return false;
    using Dispatch=void(*)(void*,int,const Vec3*);
    reinterpret_cast<Dispatch>(base+bvr::retail::player_secondary_analog_dispatch)(static_cast<unsigned char*>(player)+0xe0,id,amount);
    return true; // Attempt only; native permission callbacks remain authoritative.
}
bool dispatchingOmniMove=false;
bool isDispatchingOmniMove(){return dispatchingOmniMove;}
bool locomotionStep(uint64_t token,uint64_t step,void* player,float yaw,bool permitted) {
    if(!permitted||!interaction()||token!=lifecycle.epoch||step!=lifecycle.step){locomotionMove.clear();sprintGesture.clear();return false;}
    Vec3 amount;
    if(!locomotionMove.read(token,lifecycle.world,controllerGeneration,GetTickCount64(),step,yaw,amount))return false;
    const bool saved=dispatchingOmniMove;
    dispatchingOmniMove=allDirectionSprint;
    const bool dispatched=dispatchNativeAnalog(player,3,&amount);
    dispatchingOmniMove=saved;
    return dispatched;
}
#include "roomscale_bridge.inc"
#include "physical_crouch_bridge.inc"
bool configureTurn(unsigned mode){return allowed()&&locomotionTurn.configure(mode);}
bool configureMovementDirection(unsigned mode){
    if(!allowed()||mode>4)return false;
    if(mode!=movementDirection){movementDirection=mode;locomotionMove.clear();sprintGesture.clear();}
    return true;
}
unsigned movementDirectionSetting(){return allowed()?movementDirection:0;}
uint64_t waistCalibrationRequested=0;
bool calibrateWaistHeading(){if(!allowed())return false;waistCalibrationRequested=GetTickCount64();return true;}
bool probeCameraCenterOwnership();
bool resetTrackedHands(){
    if(!allowed()||!interaction()||!bvr_world_ready(&lifecycle))return false;
    // Destroy old motion/edges before retiring ownership. The existing native
    // cleanup restores each owner's flags and lets script detachment reconcile
    // inventory. No throw velocity, button event or camera transform is injected.
    clearControllerSnapshots();resetDigitalConsumers();
    suspendNativePhysicalHands();
    flushNativeGrabCleanup();
    acceptedHandResetEpoch=lifecycle.epoch;
    log("Explicit hand reset requested: epoch=%llu; native release/clearance/warmup path, no synthesized throw",lifecycle.epoch);
    return true;
}
bool probeHandReset(){
    wchar_t flag[4]{};
    return allowed()&&currentExecution&&physicalSourceSessionActive()&&
        GetEnvironmentVariableW(L"BUNKER_VR_HAND_RESET_PROBE",flag,4)==1&&flag[0]==L'1'&&resetTrackedHands();
}
void sampleHandReset(const XrRuntime& xr,bool eligible,bool leftRevolver){
    const auto& right=xr.hand(1);
    bool ready=eligible&&xr.focused()&&xr.shouldRender()&&xr.headValid()&&
        xr.hand(0).gripValid&&right.gripValid&&right.stickActive&&nativePhysicalToolsEnabled();
    for(unsigned side=0;side<2;++side){
        const auto& h=xr.hand(side);
        ready=ready&&h.squeezeActive&&h.triggerActive&&std::isfinite(h.squeeze)&&std::isfinite(h.trigger)&&
            h.squeeze>=0&&h.squeeze<=1&&h.trigger>=0&&h.trigger<=1;
    }
    if(handResetHold.sample(lifecycle.epoch,xr.inputGeneration(),xr.displayTime(),GetTickCount64(),ready,
        digitalBindings.signal(DigitalBindings::ResetHands,leftRevolver),right.stick.x,right.stick.y))resetTrackedHands();
}
bool requestCameraCenter(){
    if(allowed()&&!bvr_world_ready(&lifecycle)&&currentPanelSurface()==1)
        return menuCenter.request(lifecycle.epoch,heightGeneration,physicalHeight.available(heightGeneration,GetTickCount64()));
    const bool available=allowed()&&bvr_world_ready(&lifecycle)&&!lifecycle.cinematic&&
        playerCamera&&physicalHeight.available(heightGeneration,GetTickCount64());
    const bool requested=cameraCenter.request(lifecycle.epoch,heightGeneration,available);
    // R88s: the re-center lesson (center_button) counts an accepted in-game re-center as its success.
    if(requested&&available)acceptedCameraCenterEpoch=lifecycle.epoch;
    return requested;
}
bool cameraCenterAccepted(){return interaction()&&acceptedCameraCenterEpoch==lifecycle.epoch;}
void consumeCameraCenterLesson(){acceptedCameraCenterEpoch=0;}
unsigned cameraCenterState(){return allowed()?(bvr_world_ready(&lifecycle)?cameraCenter.state():menuCenter.state()):0;}
bool configureMovementHand(unsigned hand){
    if(!allowed()||hand>1)return false;
    if(hand!=movementHand.movement()){
        movementHand.configure(hand);locomotionMove.clear();locomotionTurn.clear();sprintGesture.clear();
    }
    return true;
}
unsigned movementHandSetting(){return allowed()?movementHand.movement():0;}
unsigned turnMode(){return allowed()?locomotionTurn.setting():0;}
bool snapTurnActive(){return allowed()&&owner()&&snapTurnDispatch;}
bool turnDispatchActive(){return allowed()&&owner()&&nativeTurnDispatch;}
bool turnStep(uint64_t token,uint64_t step,void* player,float dt,bool permitted) {
    if(!permitted||!interaction()||token!=lifecycle.epoch||step!=lifecycle.step){locomotionTurn.clear();return false;}
    float radians=0;bool snap=false;
    if(!locomotionTurn.take(token,lifecycle.world,controllerGeneration,GetTickCount64(),step,dt,radians,snap))return false;
    struct SnapScope {bool saved,turn;explicit SnapScope(bool value):saved(snapTurnDispatch),turn(nativeTurnDispatch){snapTurnDispatch=value;nativeTurnDispatch=true;}~SnapScope(){snapTurnDispatch=saved;nativeTurnDispatch=turn;}} scope(snap);
    const Vec3 amount{radians,0,0};const bool dispatched=dispatchNativeAnalog(player,0,&amount);
    // R37 U7: an Alyx caption panel resets to the new view on a snap turn.
    if(dispatched&&snap)guiSubtitleSnapTurn();
    return dispatched;
}
struct TurnProbeState {LocomotionTurn input;uint64_t epoch=0,stamp=0;int64_t prediction=0;} turnProbeState;
int turnProbe(void* player,unsigned mode,float axis,float dt) {
    wchar_t flag[4]{};
    if(!allowed()||!owner()||mode>3||!bvr_world_ready(&lifecycle)||
        GetEnvironmentVariableW(L"BUNKER_VR_TURN_PROBE",flag,4)!=1||flag[0]!=L'1'||
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return -1;
    if(turnProbeState.epoch!=lifecycle.epoch){turnProbeState={};turnProbeState.epoch=lifecycle.epoch;}
    const auto savedInput=locomotionTurn;const auto savedLifecycle=lifecycle;const auto savedGeneration=controllerGeneration;
    controllerGeneration=UINT64_MAX;
    bvr_after_end_frame(&lifecycle,true);bvr_observe_neutral(&lifecycle,true,true);
    locomotionTurn=turnProbeState.input;locomotionTurn.configure(mode);
    locomotionTurn.context(lifecycle.epoch,lifecycle.world,controllerGeneration);
    const auto now=GetTickCount64();
    const bool published=locomotionTurn.publish(now,++turnProbeState.prediction,true,axis);
    if(turnProbeState.prediction<=10)log("Private turn sample frame=%lld gap=%llu axis=%g published=%d interaction=%d step=%llu",
        static_cast<long long>(turnProbeState.prediction),static_cast<unsigned long long>(turnProbeState.stamp?now-turnProbeState.stamp:0),
        axis,published,interaction(),static_cast<unsigned long long>(lifecycle.step));
    turnProbeState.stamp=now;
    const bool eligible=interaction();
    const bool dispatched=turnStep(lifecycle.epoch,lifecycle.step,player,dt,true);
    const bool duplicate=turnStep(lifecycle.epoch,lifecycle.step,player,dt,true);
    turnProbeState.input=locomotionTurn;
    locomotionTurn=savedInput;lifecycle=savedLifecycle;controllerGeneration=savedGeneration;
    return duplicate||snapTurnDispatch||nativeTurnDispatch?-2:!eligible?-3:dispatched?1:0;
}
struct LocomotionProbeState {LocomotionMove input;uint64_t epoch=0;int64_t prediction=0;unsigned mode=UINT_MAX;} locomotionProbeState;
bool locomotionProbe(void* player,float x,float y,float yaw) {
    wchar_t flag[4]{};
    if(!allowed()||!owner()||!bvr_world_ready(&lifecycle)||
        GetEnvironmentVariableW(L"BUNKER_VR_LOCOMOTION_PROBE",flag,4)!=1||flag[0]!=L'1'||
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    if(locomotionProbeState.epoch!=lifecycle.epoch){locomotionProbeState={};locomotionProbeState.epoch=lifecycle.epoch;}
    float selectedYaw=yaw;
    if(GetEnvironmentVariableW(L"BUNKER_VR_MOVEMENT_DIRECTION_PROBE",flag,4)==1&&flag[0]==L'1'){
        if(locomotionProbeState.mode!=movementDirection){
            locomotionProbeState.input.clear();locomotionProbeState.mode=movementDirection;
        }
        // Explicit synthetic source frames, not reported as tracked poses.
        const auto heading=[](float a){Matrix m=identity();m.m[0]=m.m[10]=std::cos(a);m.m[2]=std::sin(a);m.m[8]=-m.m[2];return m;};
        const Matrix body=heading(yaw),head=heading(yaw+3.14159265f),
            left=heading(yaw+1.57079633f),right=heading(yaw-1.57079633f);
        if(!movementHeading(movementDirection,&body,&head,&left,&right,selectedYaw))return false;
    }
    const auto savedInput=locomotionMove;const auto savedLifecycle=lifecycle;const auto savedGeneration=controllerGeneration;
    // Same explicit synchronous simulation used by other private fixtures.
    // It never reports an XR session or survives into rendering.
    controllerGeneration=UINT64_MAX;
    bvr_after_end_frame(&lifecycle,true);bvr_observe_neutral(&lifecycle,true,true);
    locomotionMove=locomotionProbeState.input;
    locomotionMove.context(lifecycle.epoch,lifecycle.world,controllerGeneration);
    locomotionMove.publish(GetTickCount64(),++locomotionProbeState.prediction,true,x,y,selectedYaw,yaw);
    const bool accepted=locomotionStep(lifecycle.epoch,lifecycle.step,player,yaw,true);
    const bool duplicate=locomotionStep(lifecycle.epoch,lifecycle.step,player,yaw,true);
    locomotionProbeState.input=locomotionMove;
    locomotionMove=savedInput;lifecycle=savedLifecycle;controllerGeneration=savedGeneration;
    return accepted&&!duplicate;
}
// Private ladder probe: the production LadderStep read with a synthetic stick.
// The published heading is a quarter turn, so a rotated read would turn
// stick-up into sideways input; the raw read must still climb.
bool ladderProbe(void* player,float x,float y,bool permitted){
    wchar_t flag[4]{};
    if(!allowed()||!owner()||!bvr_world_ready(&lifecycle)||
       GetEnvironmentVariableW(L"BUNKER_VR_ANALOG_WALK_PROBE",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    static LocomotionMove input;static uint64_t epoch=0;static int64_t prediction=0;
    if(epoch!=lifecycle.epoch){input.clear();epoch=lifecycle.epoch;prediction=0;}
    const auto savedInput=locomotionMove;const auto savedLifecycle=lifecycle;const auto savedGeneration=controllerGeneration;
    controllerGeneration=UINT64_MAX;
    bvr_after_end_frame(&lifecycle,true);bvr_observe_neutral(&lifecycle,true,true);
    locomotionMove=input;
    locomotionMove.context(lifecycle.epoch,lifecycle.world,controllerGeneration);
    locomotionMove.publish(GetTickCount64(),++prediction,true,x,y,1.57079633f,0.f);
    const bool accepted=ladderStep(lifecycle.epoch,lifecycle.step,player,permitted);
    const bool duplicate=ladderStep(lifecycle.epoch,lifecycle.step,player,permitted);
    input=locomotionMove;
    locomotionMove=savedInput;lifecycle=savedLifecycle;controllerGeneration=savedGeneration;
    return accepted&&!duplicate;
}
bool locomotionHandsProbe(void* player,float lx,float ly,float rx,float ry,float yaw){
    wchar_t flag[4]{};
    if(!allowed()||!owner()||GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_MOVEMENT_HAND_PROBE",flag,4)!=1||flag[0]!=L'1')return false;
    static MovementHand roles;static uint64_t epoch=0;static int64_t frame=0;
    if(epoch!=lifecycle.epoch){roles={};frame=0;epoch=lifecycle.epoch;}
    if(roles.movement()!=movementHand.movement()){roles.configure(movementHand.movement());locomotionProbeState.input.clear();}
    const bool ready=roles.admit(++frame,true,lx,ly,true,rx,ry);
    const float x[2]{lx,rx},y[2]{ly,ry};
    return locomotionProbe(player,ready?x[roles.movement()]:0.f,ready?y[roles.movement()]:0.f,yaw);
}
bool dispatchNativeAction(void* player,int id,bool pressed) {
    if(!allowed()||!owner()||!player||((id<4||id>6)&&id!=16&&id!=19))return false;
    auto root=*reinterpret_cast<unsigned char**>(base+bvr::retail::game_root);
    if(!root||player!=*reinterpret_cast<void**>(root+0x170))return false;
    using Dispatch=void(*)(void*,int,bool);
    reinterpret_cast<Dispatch>(base+bvr::retail::player_secondary_action_dispatch)(static_cast<unsigned char*>(player)+0xe0,id,pressed);
    return true; // Native callback acceptance and effects are separate.
}
bool pendingOwnedGunAim950(uint64_t token,unsigned side,uint64_t now) {
    if(side>1||token!=lifecycle.epoch||!interaction()||weaponTrigger.epoch!=token||
       weaponTrigger.generation!=controllerGeneration||weaponTrigger.hand!=side||weaponTrigger.kind>1||
       !weaponTrigger.input.pendingNativeAim(token,controllerGeneration,uint64_t(side)+1,now))return false;
    const auto previous=controllers.observe(token,lifecycle.world,controllerGeneration,side);
    EntityIdentity owner;
    const auto hand=nativePhysicalHandTicket(token,side);
    return previous.context&&previous.ticket&&!previous.neutralRequired&&
        nativeOwnedWeaponFrameKind(token,side,hand)==weaponTrigger.kind&&
        nativeHeldEntityIdentity(token,side,owner)&&owner==weaponTrigger.item&&
        gunGripContinuesAfterGap(token,side,controllerGeneration,previous.milliseconds,now);
}
bool weaponAimHeld(uint64_t token,const EntityIdentity* item) {
    ControllerFrame frame;
    return item&&interaction()&&token==lifecycle.epoch&&weaponTrigger.epoch==token&&
        weaponTrigger.generation==controllerGeneration&&weaponTrigger.item==*item&&
        weaponTrigger.hand<2&&gunControllerSide(token,weaponTrigger.kind)==weaponTrigger.hand&&
        (controllers.read(token,lifecycle.world,controllerGeneration,weaponTrigger.hand,GetTickCount64(),frame)||
         pendingOwnedGunAim950(token,weaponTrigger.hand,GetTickCount64()))&&
        weaponTrigger.input.holdsAim();
}
#include "private_gun_trigger_render.inc"
void restoreGunRenderPose(){
    const auto lease=gunRenderPoseLease;gunRenderPoseLease={};
    if(!lease.active||!allowed()||lease.epoch!=lifecycle.epoch||!bvr_world_ready(&lifecycle))return;
    auto* entity=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(&lease.item);
    if(!entity||triggerValue<uint8_t>(entity,0x610))return;
    auto* mesh=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::entity_mesh_accessor_thunk)(entity);
    if(!mesh||reinterpret_cast<uintptr_t>(mesh)!=lease.mesh)return;
    NativeString name("j_trigger");auto* trigger=reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&name);
    auto* root=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root)(mesh);
    if(!trigger||!root)return;
    Matrix local,bone,pumpLocal;
    NativeString pumpName("j_pump");
    auto* pump=lease.pump.hasValue()?reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&pumpName):nullptr;
    const bool slide=pump&&lease.pump.restore(triggerValue<Matrix>(pump,0x3c),pumpLocal);
    const bool model=lease.model.restore(triggerValue<Matrix>(mesh,0x48),local);
    const bool finger=lease.trigger.restore(triggerValue<Matrix>(trigger,0x3c),bone);
    if(model)reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_matrix)(mesh,&local);
    if(finger)reinterpret_cast<void (*)(void*,const Matrix*,bool)>(base+bvr::retail::node_set_matrix)(trigger,&bone,true);
    if(slide)reinterpret_cast<void (*)(void*,const Matrix*,bool)>(base+bvr::retail::node_set_matrix)(pump,&pumpLocal,true);
    if(model||finger||slide){
        reinterpret_cast<void (*)(void*)>(base+bvr::retail::node_force_world_refresh)(root);
        reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(mesh);
    }
}
bool acknowledgeGunBodyPose(uint64_t epoch,unsigned kind,const EntityIdentity* item,const Matrix* actual){
    if(!item||!actual||kind>1||!gunDisplayContext(epoch,kind))return false;
    if(!nativeGunIndexRequired(epoch,kind))return true;
    unsigned ownerKind=2;EntityIdentity ownerItem;NativeGunDisplay display;Matrix socket,native;
    if(!scriptGunDisplayOwner(epoch,ownerKind,ownerItem)||ownerKind!=kind||ownerItem!=*item||
       !readNativeGunDisplay(epoch,kind,display)||!display.positioned)return false;
    const auto hand=nativePhysicalHandTicket(epoch,display.side);
    if(nativeOwnedWeaponFrameKind(epoch,display.side,hand)==kind){
        if(!readNativeOwnedWeaponActionPose(epoch,display.side,hand,*item,kind,native)||
           triggerMatrixError(native,*actual)>.0002f)return false;
        // This is the actual registered frame, not the entity's first moving
        // child or a controller-derived target. Physics remains its sole writer.
        return acknowledgeNativeGunLogic(epoch,kind,item);
    }
    if(!authoredItemSocket(static_cast<unsigned>(weaponHandClip(kind)),1,0,true,socket))return false;
    auto* entity=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(item);
    if(!entity||triggerValue<uint8_t>(entity,0x610))return false;
    // Registered GetMatrix thunk54828 dispatches virtual+a8. Native271690
    // writes the main/first body's local matrix to RDX and returns RDX.
    const auto table=triggerValue<uintptr_t>(entity,0);
    const auto getter=triggerValue<uintptr_t>(reinterpret_cast<void*>(table),0xa8);
    reinterpret_cast<Matrix* (*)(void*,Matrix*)>(getter)(entity,&native);
    if(triggerMatrixError(native,*actual)>.0002f||triggerMatrixError(native,multiply(display.root,socket))>.0002f)return false;
    const bool accepted=acknowledgeNativeGunLogic(epoch,kind,item);
    if(accepted&&gunRenderPoseLease.active&&gunRenderPoseLease.item==*item)publishScriptGunDisplay(epoch,kind);
    return accepted;
}
bool weaponTriggerPose(uint64_t token,unsigned kind,Matrix* output) {
    if(!output)return false;*output=identity();
    bool pressed=false;
    const bool live=interaction()&&token==lifecycle.epoch&&readNativeGunIndexState(token,kind,pressed)&&
        gunTriggerBonePose(kind,pressed,*output);
    if(live){captureGunTriggerRender(token,kind,pressed,*output);return true;}
    // This bone is presentation only. Actual applied articulation remains
    // visible during tracking loss and release-to-rearm; it grants no input.
    // The script caller still verifies its native held item identity.
    NativeGunDisplay display;
    return gunDisplayContext(token,kind)&&readNativeGunDisplay(token,kind,display)&&
        gunTriggerBonePose(kind,display.pressed,*output);
}
bool gunDisplayOwnerProbe(uint64_t token,unsigned kind,const EntityIdentity* item){
    unsigned actualKind=2;EntityIdentity actual;
    return gunTriggerRenderProbe()&&item&&scriptGunDisplayOwner(token,actualKind,actual)&&
        actualKind==kind&&actual==*item;
}
// Firing belongs to the held trigger grip, not to its cosmetic index pose.
// The physical frame supplies the shot origin; hand-shape warmup cannot move it.
static uint64_t weaponFiringHand(uint64_t token,const EntityIdentity& item,unsigned kind) {
    const unsigned side=gunControllerSide(token,kind);
    if(side>1)return 0;
    const auto hand=nativePhysicalHandTicket(token,side);
    if(nativeOwnedWeaponFrameKind(token,side,hand)==kind){
        Matrix actual;
        return readNativeOwnedWeaponActionPose(token,side,hand,item,kind,actual)?hand:0;
    }
    // The isolated legacy input probe has no real hand/carrier. Never let
    // this fallback replace a rejected or released production physical grip.
    if(hand||!weaponTriggerProbeEnabled())return 0;
    EntityIdentity owner;unsigned ownerKind=2;
    if(!scriptGunDisplayOwner(token,ownerKind,owner)||ownerKind!=kind||owner!=item||
       !nativeGunLogicAligned(token,kind))return 0;
    return nativeGunIndexTicket(token,kind);
}
bool weaponFirePermitted(uint64_t token,const EntityIdentity* item,unsigned kind) {
    if(!allowed()||token!=lifecycle.epoch||!item||kind>1)return false;
    if(!nativeGunIndexRequired(token,kind))return true; // Physical-tools OFF.
    ControllerFrame frame;
    const auto hand=weaponFiringHand(token,*item,kind);const unsigned side=gunControllerSide(token,kind);
    if(side>1||!interaction()||!hand||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame))return false;
    const bool permitted=weaponFirePermit.consume({token,controllerGeneration,lifecycle.step,hand,*item,kind});
    if(permitted&&shotProbeRecord.armed){stampShotProbe(token);startShotMotionProbe(token,side);}
    return permitted;
}
unsigned weaponTriggerStep(uint64_t token,void* player,const EntityIdentity* item,unsigned kind,
    bool normal,bool aiming,bool ready,bool permitted) {
    ControllerFrame frame;
    const unsigned side=gunControllerSide(token,kind);
    if(side>1||!interaction()||token!=lifecycle.epoch||!item||!player||kind>1||
       !controllers.read(token,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)) {
        if(physicalSourceInput.active){
            const unsigned failure=side>1?1:!interaction()?2:token!=lifecycle.epoch?3:!item?4:!player?5:kind>1?6:7;
            static unsigned previous=0;
            const unsigned key=failure*4+unsigned(kind<2?kind:2)*2+unsigned(physicalSourceInput.trigger[1]>=.72f);
            if(key!=previous){
                previous=key;
                log("Gun trigger source 422: step=%llu failure=%u kind=%u physicalSide=%u raw=%g",
                    static_cast<unsigned long long>(lifecycle.step),failure,kind,side,physicalSourceInput.trigger[1]);
            }
        }
        // A stale-only sample cannot fire. Keep the original unfired aim
        // request while its exact physical owner remains valid; a new tracked
        // sample must separately resume it. All other invalidation still clears.
        if(side<2&&item&&player&&kind<2&&permitted&&(normal||aiming)&&
           weaponTrigger.item==*item&&weaponTrigger.kind==kind&&
           pendingOwnedGunAim950(token,side,GetTickCount64()))return 0;
        if(weaponTrigger.input.shotPending()){
            // R88e: a pending press lost with the controller sample (bounded production log).
            static unsigned reports=0;
            if(reports<48){++reports;
                log("Gun trigger shot dropped: kind=%u side=%u reason=sample interaction=%d epoch=%d item=%d player=%d normal=%d aiming=%d permitted=%d",
                    kind,side,int(interaction()),int(token==lifecycle.epoch),int(item!=nullptr),int(player!=nullptr),int(normal),int(aiming),int(permitted));}
        }
        weaponTrigger={};return 0;
    }
    if(weaponTrigger.epoch!=token||weaponTrigger.generation!=controllerGeneration||weaponTrigger.item!=*item||weaponTrigger.kind!=kind||weaponTrigger.hand!=side){
        weaponTrigger={};weaponTrigger.epoch=token;
        weaponTrigger.generation=controllerGeneration;weaponTrigger.item=*item;weaponTrigger.kind=kind;weaponTrigger.hand=side;
    }
    weaponTrigger.indexDown=frame.trigger>=.72f||(weaponTrigger.indexDown&&frame.trigger>.28f);
    WeaponFireGate gate=WeaponFireGate::Ready;
    int indexResult=-1;
    bool logicAligned=true;
    if(nativeGunIndexRequired(token,kind)) {
        const auto physical=requestNativeGunIndex(token,kind,weaponTrigger.indexDown);
        indexResult=static_cast<int>(physical);
        // Articulation still follows the trigger, but cannot defer/reject an
        // owned shot. Native weapon state and the current grip remain gates.
        logicAligned=weaponFiringHand(token,*item,kind)!=0;
        // R37 debug 2a item 4 (tr-dryfire on 1437: the empty revolver's first full pull, 0.13 s after
        // the grab, never clicked natively in 2 of 4 runs; log: press at step 624 in Normal, the grip
        // STAGED at 625 with aligned=0 for that one step, aim ready at 630 with the trigger still
        // held, no shot). The staging step reads no action pose for one update; a Denied gate there
        // withdrew the committed press (WeaponTrigger: "a denied one ... is withdrawn"), so the shot
        // depended on whether staging landed between the press and the native aim. While the SAME
        // hand still physically holds this gun, an unreadable action pose is a physical change
        // (Waiting: the press survives a 150 ms validation window and fires only once the gun is
        // Ready again in the native aim state); a gun not held by that hand stays Denied.
        gate=logicAligned?WeaponFireGate::Ready:
            (scriptGunPhysicalHand(token,kind)==side?WeaponFireGate::Waiting:WeaponFireGate::Denied);
    }
    // Native permission governs firing/aim ownership. Physical finger release
    // remains usable while a held gun is temporarily denied by native rules.
    if(physicalSourceInput.active&&physicalSourceSessionActive()){
        static int previous=-1;
        const int flags=(indexResult+1)*128+int(logicAligned)*64+int(permitted)*32+
            int(ready)*16+int(aiming)*8+int(normal)*4+int(weaponTrigger.indexDown);
        if(flags!=previous){
            previous=flags;
            log("Gun trigger 421: step=%llu index=%d aligned=%d permitted=%d ready=%d aiming=%d normal=%d pressed=%d",
                static_cast<unsigned long long>(lifecycle.step),indexResult,logicAligned,permitted,ready,aiming,normal,weaponTrigger.indexDown);
        }
    }
    // R88e (user on 1830: presses that neither fired nor dry-fired; nothing was logged): every
    // accepted press that ends without its shot, with the gate terms and, for an unreadable
    // firing grip, the refusing term of readNativeOwnedWeaponActionPose (bounded).
    const auto reportDrop=[&](WeaponShotDrop drop){
        if(drop==WeaponShotDrop::None)return;
        static unsigned reports=0;if(reports>=48)return;++reports;
        const auto hand=nativePhysicalHandTicket(token,side);
        log("Gun trigger shot dropped: kind=%u side=%u reason=%u gate=%u aligned=%d index=%d normal=%d aiming=%d ready=%d permitted=%d trigger=%.2f "
            "frameKind=%u poseRefusal=0x%x physicalHand=%u step=%llu",
            kind,side,unsigned(drop),unsigned(gate),int(logicAligned),indexResult,int(normal),int(aiming),int(ready),int(permitted),frame.trigger,
            nativeOwnedWeaponFrameKind(token,side,hand),nativeOwnedWeaponActionPoseRefusal(token,side,hand,*item,kind),
            scriptGunPhysicalHand(token,kind),static_cast<unsigned long long>(lifecycle.step));
    };
    if(!permitted){
        if(weaponTrigger.input.shotPending())reportDrop(WeaponShotDrop::Withdrawn);
        weaponTrigger.input.clear();weaponTrigger.input.takeDrop();return 0;}
    // R12 #5: keep the owned native aim 1.2 s after a release so the next
    // press fires at once (no outro/intro between shots). One shot per edge.
    weaponTrigger.input.setLinger(1200);
    // WeaponTrigger reserves zero for an absent owner. Physical left is side0.
    const auto action=weaponTrigger.input.step(token,controllerGeneration,uint64_t(side)+1,lifecycle.step,
        GetTickCount64(),true,frame.trigger,normal,aiming,ready,gate);
    reportDrop(weaponTrigger.input.takeDrop());
    if(action!=WeaponTriggerAction::None){static unsigned actions=0;
        if(actions<64){++actions;log("Gun trigger action: kind=%u side=%u action=%u gate=%u normal=%d aiming=%d ready=%d trigger=%.2f step=%llu",
            kind,side,unsigned(action),unsigned(gate),int(normal),int(aiming),int(ready),frame.trigger,static_cast<unsigned long long>(lifecycle.step));}}
    if((weaponTriggerProbeInput.active||physicalSourceInput.active)&&action!=WeaponTriggerAction::None)
        log("Native gun trigger action: action=%u trigger=%g gate=%u normal=%d aiming=%d ready=%d holdsAim=%d epoch=%llu generation=%llu step=%llu",
            static_cast<unsigned>(action),frame.trigger,static_cast<unsigned>(gate),normal,aiming,ready,weaponTrigger.input.holdsAim(),
            static_cast<unsigned long long>(token),static_cast<unsigned long long>(controllerGeneration),static_cast<unsigned long long>(lifecycle.step));
    // Aim travels through the native action dispatcher. Hold-mode entry polls
    // this same owned aim in Normal; no settings or player-state flags change.
    const int nativeAction=action==WeaponTriggerAction::Aim?19:action==WeaponTriggerAction::Fire?16:0;
    struct FireScope {
        uint64_t serial=0;
        ~FireScope(){weaponFirePermit.end(serial);}
    } fireScope;
    if(action==WeaponTriggerAction::Fire&&nativeGunIndexRequired(token,kind)) {
        const auto hand=weaponFiringHand(token,*item,kind);
        if(!hand)return 0;
        fireScope.serial=weaponFirePermit.begin({token,controllerGeneration,lifecycle.step,hand,*item,kind});
        if(!fireScope.serial)return 0;
    }
    if(nativeAction){
        if(!dispatchNativeAction(player,nativeAction,true)) {weaponTrigger={};return 0;}
        if(token==lifecycle.epoch)dispatchNativeAction(player,nativeAction,false);
    }
    return static_cast<unsigned>(action);
}
bool actionDispatchProbe(void* player,bool pressed) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_ACTION_PROBE",flag,4)!=1||flag[0]!=L'1'||
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    return dispatchNativeAction(player,4,pressed);
}
bool gunIndexForeignAction(uint64_t token,void* player,unsigned kind,int action) {
    wchar_t flag[4]{};
    if(!weaponTriggerProbeEnabled()||!interaction()||token!=lifecycle.epoch||kind>1||
       !nativeGunIndexRequired(token,kind)||
       GetEnvironmentVariableW(L"BUNKER_VR_GUN_INDEX_INPUT_PROBE",flag,4)!=1||flag[0]!=L'1'||
       (action!=16&&action!=19))return false;
    // Deliberately no VR trigger permit. Exercise an independent native caller
    // without mutating readiness, inventory, ammunition or the expected result.
    const bool down=dispatchNativeAction(player,action,true);
    return token==lifecycle.epoch&&dispatchNativeAction(player,action,false)&&down;
}
// User requirement M-1 (2026-11-09): walking, turning, crouching, sprinting and
// jumping stay available while items are held. Normal, Push, and the native
// UsingItem_Base item states whose OnAnalogInput passes movement (verified in
// diag-movement-revolver 3.1). Excluded: CheckHealth (79), cutters (74), locks
// (81), wrench (82), dog-tag reading (83), dynamite (84), key use (85), wheel
// (86), torch lighting (89), detonator (90), communications key (95), and every
// cutscene, ladder, sit and inventory state. Values are the native
// ePlayerState_Custom_* identifiers; ePlayerState_Normal/Push are passed by the
// script as 0/1 via the flag argument.
bool heldLocomotionState(int state,bool normalOrPush) {
    if(normalOrPush)return true;
    switch(state){
    case 67:case 68:case 69:case 70:case 71:case 72:case 73:case 75:case 76:case 77:case 78:
    case 80:case 87:case 88:case 91:case 92:case 93:case 94:case 96:return true;
    // R16 user decision (2026-11-11): gripping doors, levers, wheels, slides,
    // buttons, grabbed props, key items, reading, the inventory: free movement,
    // sprint, jump and crouch. Native states still decide: RotateBase (doors,
    // levers, wheels) passes Move/Jump/Crouch to the move state (its OnAnalogInput
    // returns true), and the VR door patch ignores its desktop move-to-door input.
    // Native: 3 Grab, 5 Wheel, 6 Slide, 7 SwingDoor, 8 Lever, 11 Read, 14 MovingButton.
    // Custom: 51 Inventory, 65 Slide, 79 CheckHealth, 83 ReadDogTag, 84 Dynamite,
    // 85 Key, 89 LightingTorch, 90 DetonatorHandle, 95 CommunicationsKey.
    // Not listed: 74 Cutters, 82 Wrench (snapped to a bolt/chain: walking away
    // mid-use needs its own cancel rule first).
    case 3:case 5:case 6:case 7:case 8:case 11:case 14:
    case 51:case 65:case 79:case 83:case 84:case 85:case 89:case 90:case 95:return true;
    default:return false;
    }
}
bool consumePrivateJumpPress();
bool jumpStep(uint64_t token,void* player,bool permitted) {
    if(!permitted||!interaction()||token!=lifecycle.epoch){jumpPress.reset();return false;}
    if(!jumpPress.consume(token,GetTickCount64())&&!consumePrivateJumpPress())return false;
    const bool down=dispatchNativeAction(player,4,true);
    // Native action callbacks may request a transition. Never carry a release
    // into another world or retain a player pointer for a later frame.
    return token==lifecycle.epoch && dispatchNativeAction(player,4,false) && down;
}
struct JumpProbeState {MenuPress input;uint64_t epoch=0;int64_t frame=0;} jumpProbeState;
int jumpProbe(void* player,bool down) {
    wchar_t flag[4]{};
    if(!allowed()||!owner()||!bvr_world_ready(&lifecycle)||
        GetEnvironmentVariableW(L"BUNKER_VR_JUMP_PROBE",flag,4)!=1||flag[0]!=L'1'||
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return -1;
    if(jumpProbeState.epoch!=lifecycle.epoch){jumpProbeState={};jumpProbeState.epoch=lifecycle.epoch;}
    const auto saved=jumpPress;const auto state=lifecycle;
    bvr_after_end_frame(&lifecycle,true);bvr_observe_neutral(&lifecycle,true,true);
    const bool eligible=interaction(),active[3]{true,false,false},buttons[3]{down,false,false};
    jumpPress=jumpProbeState.input;
    jumpPress.sample(lifecycle.epoch,UINT64_MAX,++jumpProbeState.frame,GetTickCount64(),eligible,active,buttons);
    const bool attempted=jumpStep(lifecycle.epoch,player,true);
    const bool duplicate=jumpStep(lifecycle.epoch,player,true);
    jumpProbeState.input=jumpPress;jumpPress=saved;lifecycle=state;
    return duplicate?-2:!eligible?-3:attempted?1:0;
}
// Batch C1 item box: the Jump/confirm press (A by default) opens an
// AuxiliaryInventory while the hand is at the box (context-sensitive binding).
// Consumed before JumpStep in the same update, so the press never also jumps.
// Private test press (background panel probe only). The no-XR synthetic input
// path clears controller snapshots (and with them jumpPress) whenever a
// synthetic frame is not accepted, so an edge sampled into MenuPress cannot
// survive there. The test therefore injects at the consume boundary: one
// fresh press (100 ms) that the production consumers below may each take.
uint64_t privateJumpPressStamp=0;
bool privateJumpPressEnabled(){
    wchar_t flag[4]{};
    return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_PANEL_PROBE",flag,4)==1&&flag[0]==L'1';
}
bool consumePrivateJumpPress(){
    const auto now=GetTickCount64();
    const bool fresh=privateJumpPressStamp&&now>=privateJumpPressStamp&&now-privateJumpPressStamp<=100;
    privateJumpPressStamp=0;return fresh;
}
bool consumeJumpPress(uint64_t token){
    if(!allowed()||!interaction()||token!=lifecycle.epoch)return false;
    return jumpPress.consume(token,GetTickCount64())||consumePrivateJumpPress();
}
bool jumpPressProbe(bool down){
    if(!allowed()||!bvr_world_ready(&lifecycle)||!privateJumpPressEnabled())return false;
    if(down)privateJumpPressStamp=GetTickCount64();
    return true;
}
bool crouchStep(uint64_t token,void* player,bool permitted) {
    if(!permitted||!interaction()||token!=lifecycle.epoch){crouchPress.reset();return false;}
    if(!crouchPress.consume(token,GetTickCount64()))return false;
    const bool down=dispatchNativeAction(player,5,true);
    return token==lifecycle.epoch && dispatchNativeAction(player,5,false) && down;
}
struct CrouchProbeState {MenuPress input;uint64_t epoch=0;int64_t frame=0;} crouchProbeState;
// Read-only native-layout qualification, reachable only through the existing
// explicit background crouch fixture. Never retained across world replacement.
void observeCrouchCharacter838(void* player) {
    static unsigned rejected=0;
    auto root=nativeRead<void*>(reinterpret_cast<void*>(base+bvr::retail::game_root),0);
    if(!root||player!=nativeRead<void*>(root,0x170)){
        if(rejected++<2)log("Character layout838 rejected: current-player root=%d matches=%d",root!=nullptr,root&&player==nativeRead<void*>(root,0x170));
        return;
    }
    // cLuxPlayer registration140259500: GetCharacterBody258290 ->+138.
    // The folded getter258180 is GetCameraCollideShape ->+140 here; its
    // similarly named registration on another type is not player evidence.
    void* body=nativeRead<void*>(player,0x138);
    if(!body||nativeRead<uintptr_t>(body,0)!=base+bvr::retail::character_body_vtable){
        if(rejected++<2)log("Character layout838 rejected: body=%d vtableRVA=%llx",body!=nullptr,
            static_cast<unsigned long long>(body?nativeRead<uintptr_t>(body,0)-base:0));
        return;
    }
    static uint64_t epoch=0,stamp=0;static unsigned count=0;
    if(epoch!=lifecycle.epoch){epoch=lifecycle.epoch;stamp=0;count=0;}
    const auto now=GetTickCount64();if(count>=64||now-stamp<100)return;
    stamp=now;++count;
    const auto position=nativeRead<Vec3>(body,0x68),previous=nativeRead<Vec3>(body,0x74);
    const auto velocity=nativeRead<Vec3>(body,0x13c);
    log("Character layout838: sample=%u size=%d camera=%d cameraActive=%u cameraSmooth=%u cameraHistory=%llu modelID=%08x/%08x/%08x modelSmooth=%u modelHistory=%llu ySmooth=%u yHistory=%llu secondary=%d position=%g,%g,%g previous=%g,%g,%g lastVelocity=%g,%g,%g",
        count,nativeRead<int>(body,0x778),nativeRead<void*>(body,0x1c8)!=nullptr,
        unsigned(nativeRead<unsigned char>(body,0x1f8)),unsigned(nativeRead<unsigned char>(body,0x1d0)),
        static_cast<unsigned long long>(nativeRead<uint64_t>(body,0x1f0)),
        nativeRead<unsigned>(body,0x208),nativeRead<unsigned>(body,0x20c),nativeRead<unsigned>(body,0x210),
        unsigned(nativeRead<unsigned char>(body,0x218)),static_cast<unsigned long long>(nativeRead<uint64_t>(body,0x2b0)),
        unsigned(nativeRead<unsigned char>(body,0x2b8)),static_cast<unsigned long long>(nativeRead<uint64_t>(body,0x2c8)),
        nativeRead<void*>(body,0x200)!=nullptr,position.x,position.y,position.z,previous.x,previous.y,previous.z,
        velocity.x,velocity.y,velocity.z);
}
int crouchProbe(void* player,bool down) {
    wchar_t flag[4]{};
    if(!allowed()||!owner()||!bvr_world_ready(&lifecycle)||
        GetEnvironmentVariableW(L"BUNKER_VR_CROUCH_PROBE",flag,4)!=1||flag[0]!=L'1'||
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return -1;
    if(crouchProbeState.epoch!=lifecycle.epoch){crouchProbeState={};crouchProbeState.epoch=lifecycle.epoch;}
    observeCrouchCharacter838(player);
    const auto saved=crouchPress;const auto state=lifecycle;
    bvr_after_end_frame(&lifecycle,true);bvr_observe_neutral(&lifecycle,true,true);
    const bool eligible=interaction(),active[3]{true,false,false},buttons[3]{down,false,false};
    crouchPress=crouchProbeState.input;
    crouchPress.sample(lifecycle.epoch,UINT64_MAX,++crouchProbeState.frame,GetTickCount64(),eligible,active,buttons);
    const bool attempted=crouchStep(lifecycle.epoch,player,true);
    const bool duplicate=crouchStep(lifecycle.epoch,player,true);
    crouchProbeState.input=crouchPress;crouchPress=saved;lifecycle=state;
    return duplicate?-2:!eligible?-3:attempted?1:0;
}
bool publishHeldProbe(bool enabled,bool run,bool crouch) {
    wchar_t flag[4]{};
    if(!allowed()||GetEnvironmentVariableW(L"BUNKER_VR_RUN_PROBE",flag,4)!=1||flag[0]!=L'1'||
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    if(!enabled){heldProbe={};return true;}
    if(!bvr_world_ready(&lifecycle))return false;
    const bool active[2]{true,true},down[2]{run,crouch};
    heldProbe.enabled=true;
    heldProbe.input.sample(lifecycle.epoch,lifecycle.world,UINT64_MAX,GetTickCount64(),++heldProbe.frame,active,down);
    return true;
}
bool heldGameplayButton(unsigned index) {
    if(!allowed())return false;
    if(heldProbe.enabled) {
        // Isolated fixture only: use a value-copy readiness scope while the
        // actual native MoveState update remains unmodified and runs normally.
        auto scope=lifecycle;bvr_after_end_frame(&scope,true);bvr_observe_neutral(&scope,true,true);
        if(!bvr_world_interaction_enabled(&scope))return false;
        return heldProbe.input.read(scope.epoch,scope.world,UINT64_MAX,GetTickCount64(),index);
    }
    return interaction()&&heldButtons.read(lifecycle.epoch,lifecycle.world,controllerGeneration,GetTickCount64(),index);
}
bool runHeld(){return heldProbe.enabled?(heldGameplayButton(0)||(sprintProbeEnabled&&doubleTapSprint&&
    sprintProbeGesture.read(lifecycle.epoch,lifecycle.world,UINT64_MAX,GetTickCount64()))):interaction()&&
    !nativeGamePaused116()&&(weaponSecondary.run(lifecycle.epoch,lifecycle.world,controllerGeneration,GetTickCount64())||
    ((doubleTapSprint||revolverSprintContext)&&sprintGesture.read(lifecycle.epoch,lifecycle.world,controllerGeneration,GetTickCount64())));}
bool configureSprint(bool tap,bool allDirections){
    if(!allowed())return false;
    if(doubleTapSprint!=tap||allDirectionSprint!=allDirections){sprintGesture.clear();sprintProbeGesture.clear();}
    doubleTapSprint=tap;allDirectionSprint=allDirections;return true;
}
bool doubleTapSprintSetting(){return allowed()&&doubleTapSprint;}
bool allDirectionSprintSetting(){return allowed()&&allDirectionSprint;}
bool publishSprintProbe(bool enabled,int64_t frame,bool eligible,float x,float y){
    wchar_t flag[4]{};
    if(!allowed()||!owner()||!bvr_world_ready(&lifecycle)||
        GetEnvironmentVariableW(L"BUNKER_VR_RUN_PROBE",flag,4)!=1||flag[0]!=L'1'||
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    sprintProbeEnabled=enabled;
    if(!enabled){sprintProbeGesture.clear();return true;}
    sprintProbeGesture.sample(lifecycle.epoch,lifecycle.world,UINT64_MAX,frame,GetTickCount64(),doubleTapSprint&&eligible,x,y);
    return true;
}
bool crouchHeld(){return heldGameplayButton(1);}
bool analogDispatchProbe(void* player,int id,const Vec3* amount) {
    wchar_t flag[4]{};
    // R36 (fixture: "lerping while moving my characters and using hand movements" includes
    // turning): analog 0 is the turn, dispatched exactly as turnStep does for a smooth turn
    // (radians in x, the native turn dispatch flag set for the call); background tests only.
    if(id==0){
        if(!allowed()||!owner()||!player||!amount||!finite(*amount)||std::fabs(amount->x)>.2f||amount->y!=0||amount->z!=0||
           GetEnvironmentVariableW(L"BUNKER_VR_ANALOG_DISPATCH_PROBE",flag,4)!=1||flag[0]!=L'1'||
           GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
        struct TurnScope {bool saved;TurnScope():saved(nativeTurnDispatch){nativeTurnDispatch=true;}~TurnScope(){nativeTurnDispatch=saved;}} scope;
        return dispatchNativeAnalog(player,0,amount);
    }
    if(!allowed()||!owner()||!player||!amount||!finite(*amount)||id!=3||
        std::fabs(amount->x)>1||std::fabs(amount->y)>1||amount->z!=0||
        GetEnvironmentVariableW(L"BUNKER_VR_ANALOG_DISPATCH_PROBE",flag,4)!=1||flag[0]!=L'1')return false;
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    if((amount->x!=0||amount->y!=0)&&
        (GetEnvironmentVariableW(L"BUNKER_VR_ANALOG_WALK_PROBE",flag,4)!=1||flag[0]!=L'1'))return false;
    // Verified secondary interface, not the primary cLuxPlayer address.
    // Native dispatch retains state, movement-state and global permission gates.
    return dispatchNativeAnalog(player,id,amount);
}
bool grenadeFuseProbe() {
    wchar_t option[4]{};
    return roundSaveProbe()&&GetEnvironmentVariableW(L"BUNKER_VR_GRENADE_FUSE_PROBE",option,4)==1&&option[0]==L'1';
}
struct RoundInputProbe {
    ControllerFrames controllers;BodySlots slots;AmmoHipGesture gesture;
    LocomotionMove movement;
    LocomotionTurn turning;
    MenuPress jump;
    MenuPress crouch;
    HeldButtons held;
    RoundInsertion insertion;
    CylinderGesture cylinder;
    PumpGesture pump;
    CordGesture cord;
    CordFrame cordPose;
    PinInputState pin;
    FlareInputState flare;
    HealthLidInputState healthLid;
    ThrowableRelease release;
    FlareRelease burningRelease;
    FuelPour fuel;FuelGrant fuelGrant;
    BodySlotGesture chest;
    ShoulderGesture shoulders[2];
    ShoulderGesture gunHolsters[2][2];
    InteractionHaptics haptics;
    ToolFrame tools[2];
    BvrLifecycle lifecycle{};
    uint64_t generation=0;int64_t prediction=0;bool active=false;
    Vec3 cordPoint{};bool cordPointValid=false;
    Vec3 pinPoint{};bool pinPointValid=false;
    Matrix pinGrip=identity();bool pinGripValid=false;
    bool manualGrenadeSimulation=false;
} roundInput;
bool manualGrenadesEnabled() {
    return motionInputEnabled()&&controllerGeneration!=0&&(nativePhysicalToolsEnabled()||
        (roundSaveProbe()&&roundInput.active&&roundInput.manualGrenadeSimulation));
}
bool grenadeDispatchProbe(bool active) {
    if(!roundSaveProbe()||!roundInput.active)return false;
    roundInput.manualGrenadeSimulation=active;return true;
}
bool readCordInputPoint(Vec3& point) {
    if(!roundSaveProbe()||!roundInput.active||!roundInput.cordPointValid)return false;
    point=roundInput.cordPoint;return true;
}
bool readPinInputPoint(Vec3& point) {
    if(!roundSaveProbe()||!roundInput.active||!roundInput.pinPointValid)return false;
    point=roundInput.pinPoint;return true;
}
bool privatePinHandFrame(const ControllerFrame& frame,Matrix& root) {
    if(!roundSaveProbe()||!roundInput.active||!roundInput.manualGrenadeSimulation||!roundInput.pinPointValid)return false;
    root=frame.grip;return rigidMatrix(root);
}
bool roundInputReady() {
    return roundSaveProbe()&&!roundInput.active&&bvr_world_ready(&lifecycle)&&
        !lifecycle.pause&&!lifecycle.cinematic&&!lifecycle.inventory;
}
bool roundInputProbe(bool begin) {
    if(!roundSaveProbe())return false;
    if(!begin) {
        if(!roundInput.active)return false;
        controllers=roundInput.controllers;bodySlots=roundInput.slots;ammoHip=roundInput.gesture;
        locomotionMove=roundInput.movement;
        locomotionTurn=roundInput.turning;
        jumpPress=roundInput.jump;
        crouchPress=roundInput.crouch;
        heldButtons=roundInput.held;
        roundInsertion=roundInput.insertion;
        cylinderGesture=roundInput.cylinder;
        pumpGesture=roundInput.pump;
        cordGesture=roundInput.cord;cordFrame=roundInput.cordPose;
        pinInputState=roundInput.pin;
        flareInputState=roundInput.flare;
        healthLidInputState=roundInput.healthLid;healthLidPermission.cancel();
        throwableReleaseGesture=roundInput.release;
        burningFlareRelease=roundInput.burningRelease;
        fuelPour=roundInput.fuel;fuelGrant=roundInput.fuelGrant;
        chestGesture=roundInput.chest;
        shoulderGestures[0]=roundInput.shoulders[0];shoulderGestures[1]=roundInput.shoulders[1];
        for(unsigned side=0;side<2;++side)for(unsigned kind=0;kind<2;++kind)
            gunHolsterGestures[side][kind]=roundInput.gunHolsters[side][kind];
        interactionHaptics=roundInput.haptics;
        controllerGeneration=roundInput.generation;
        toolFrames[0]=roundInput.tools[0];toolFrames[1]=roundInput.tools[1];
        lifecycle=roundInput.lifecycle;
        roundInput.active=false;return true;
    }
    if(!roundInputReady())return false;
    roundInput.controllers=controllers;roundInput.slots=bodySlots;roundInput.gesture=ammoHip;
    roundInput.movement=locomotionMove;
    roundInput.turning=locomotionTurn;
    roundInput.jump=jumpPress;
    roundInput.crouch=crouchPress;
    roundInput.held=heldButtons;
    roundInput.insertion=roundInsertion;
    roundInput.cylinder=cylinderGesture;
    roundInput.pump=pumpGesture;
    roundInput.cord=cordGesture;roundInput.cordPose=cordFrame;
    roundInput.pin=pinInputState;
    roundInput.flare=flareInputState;
    roundInput.healthLid=healthLidInputState;
    roundInput.release=throwableReleaseGesture;
    roundInput.burningRelease=burningFlareRelease;
    roundInput.fuel=fuelPour;roundInput.fuelGrant=fuelGrant;
    roundInput.chest=chestGesture;
    roundInput.shoulders[0]=shoulderGestures[0];roundInput.shoulders[1]=shoulderGestures[1];
    for(unsigned side=0;side<2;++side)for(unsigned kind=0;kind<2;++kind)
        roundInput.gunHolsters[side][kind]=gunHolsterGestures[side][kind];
    roundInput.haptics=interactionHaptics;
    roundInput.tools[0]=toolFrames[0];roundInput.tools[1]=toolFrames[1];
    roundInput.lifecycle=lifecycle;
    roundInput.generation=controllerGeneration;roundInput.prediction=1000000000;roundInput.active=true;
    roundInput.cordPointValid=false;
    roundInput.pinPointValid=false;
    roundInput.pinGripValid=false;
    roundInput.manualGrenadeSimulation=false;
    clearControllerSnapshots();controllerGeneration=UINT64_MAX;
    // A synchronous background-only lifecycle simulation; restore before
    // returning to rendering. This does not report an actual XR session.
    bvr_after_end_frame(&lifecycle,true);bvr_observe_neutral(&lifecycle,true,true);
    controllers.context(lifecycle.epoch,lifecycle.world,controllerGeneration);return true;
}
bool publishRoundInput(const Matrix& left,float squeeze,float rightTrigger=0,float leftTrigger=0,const Matrix* rightOverride=nullptr) {
    if(!roundSaveProbe()||!roundInput.active||!interaction()||!std::isfinite(squeeze)||squeeze<0||squeeze>1)return false;
    Matrix head=identity(),right=identity();head.m[7]=1.6f;
    right.m[3]=.2f;right.m[7]=1.2f;right.m[11]=-.3f;
    if(rightOverride){if(!rigidMatrix(*rightOverride))return false;right=*rightOverride;}
    roundInput.prediction+=11111111;
    const auto now=GetTickCount64();
    const Vec3 stationary{};
    const bool l=controllers.publish(0,now,roundInput.prediction,identity(),left,leftTrigger,squeeze,&stationary,&stationary);
    const bool r=controllers.publish(1,now,roundInput.prediction,identity(),right,rightTrigger,0,&stationary,&stationary);
    return bodySlots.sample(lifecycle.epoch,lifecycle.world,controllerGeneration,roundInput.prediction,now,
        identity(),head,&left,&right)&&l&&r;
}
bool probeRoundEjectionPoint(uint64_t epoch,const Vec3* point) {
    if(!roundSaveProbe()||epoch!=lifecycle.epoch||!point||!finite(*point))return false;
    const bool ownsInput=!roundInput.active;
    if(ownsInput&&!roundInputProbe(true))return false;
    struct Restore {
        bool owns;ControllerFrames frames=controllers;uint64_t generation=controllerGeneration;
        ~Restore(){controllers=frames;controllerGeneration=generation;if(owns)roundInputProbe(false);}
    } restore{ownsInput};
    controllerGeneration=UINT64_MAX-19;controllers.clear();controllers.context(epoch,lifecycle.world,controllerGeneration);
    Matrix grip=identity();grip.m[3]=point->x-.3f;grip.m[7]=point->y+.2f;grip.m[11]=point->z-.1f;
    const Vec3 moving{.4f,-.3f,.2f},turning{1,2,-3};const auto now=GetTickCount64();
    if(!controllers.publish(1,now,1000000000ll,identity(),grip,0,0,&moving,&turning))return false;
    Matrix weapon=identity();weapon.m[0]=weapon.m[10]=0;weapon.m[2]=1;weapon.m[8]=-1;
    weapon.m[3]=point->x-.15f;weapon.m[7]=point->y+.2f;weapon.m[11]=point->z-.05f;
    Matrix socket=identity();socket.m[0]=socket.m[5]=0;socket.m[1]=-1;socket.m[4]=1;
    socket.m[3]=point->x-.02f;socket.m[7]=point->y+.01f;socket.m[11]=point->z-.03f;
    const Vec3 kick{.12f,-.07f,.04f};Vec3 velocity,angular,oldVelocity,oldAngular;
    if(!roundEjectionAtPoint(epoch,&weapon,&socket,&kick,point,&velocity,&angular)||
       !roundEjection(epoch,&weapon,&socket,&kick,&oldVelocity,&oldAngular))return false;
    const Vec3 d{point->x-grip.m[3],point->y-grip.m[7],point->z-grip.m[11]};
    const Vec3 expected{moving.x+turning.y*d.z-turning.z*d.y+.07f,
        moving.y+turning.z*d.x-turning.x*d.z+.12f,moving.z+turning.x*d.y-turning.y*d.x+.04f};
    const Vec3 offset{point->x-socket.m[3],point->y-socket.m[7],point->z-socket.m[11]};
    const Vec3 difference{turning.y*offset.z-turning.z*offset.y,turning.z*offset.x-turning.x*offset.z,turning.x*offset.y-turning.y*offset.x};
    const auto sameVector=[](Vec3 a,Vec3 b){return std::fabs(a.x-b.x)<1e-5f&&std::fabs(a.y-b.y)<1e-5f&&std::fabs(a.z-b.z)<1e-5f;};
    const bool passed=sameVector(velocity,expected)&&sameVector(angular,turning)&&sameVector(oldAngular,turning)&&
        sameVector({velocity.x-oldVelocity.x,velocity.y-oldVelocity.y,velocity.z-oldVelocity.z},difference)&&dot(difference,difference)>.001f;
    log("Native round ejection centre probe: passed=%d actualPoint=1 nonzeroAngular=1 transformedSocket=1 translatedOnce=1 noBodyMutation=1",passed);
    return passed;
}
bool weaponFireProbe(void* player,const Matrix* grip,int action,bool tracked) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_WEAPON_FIRE_PROBE",flag,4)!=1||flag[0]!=L'1'||
       !roundSaveProbe()||!roundInput.active||!grip||!rigidMatrix(*grip)||
       (action!=0&&action!=16&&action!=19))return false;
    Matrix left=*grip;left.m[3]-=.4f;
    // Native-input tests exercise the same native dispatcher without creating
    // motion input. Production motion publication intentionally rejects them.
    if(motionInputEnabled()) {
        if(!publishRoundInput(left,0,0,0,grip))return false;
        if(!tracked)controllers.discard(1);
    }
    if(!action)return true;
    const bool down=dispatchNativeAction(player,action,true);
    return dispatchNativeAction(player,action,false)&&down;
}
bool healthLidProbeInput(float pinch,const Vec3* point) {
    if(!roundSaveProbe()||!roundInput.active||!point||!finite(*point)||
       !std::isfinite(pinch)||pinch<0||pinch>1)return false;
    Matrix grip=identity();grip.m[3]=point->x;grip.m[7]=point->y;grip.m[11]=point->z;
    if(!publishRoundInput(grip,0,0,pinch))return false;
    roundInput.pinPoint=*point;roundInput.pinPointValid=true;
    roundInput.manualGrenadeSimulation=true;return true;
}
bool fuelProbeEnabled() {
    wchar_t option[4]{};
    return roundSaveProbe()&&GetEnvironmentVariableW(L"BUNKER_VR_FUEL_PROBE",option,4)==1&&option[0]==L'1';
}
struct FuelProbeInput {ControllerFrames controllers;FuelPour pour;uint64_t epoch=0;int64_t prediction=1000000000;} fuelProbeInput;
void resetFuelProbeInput(){if(fuelProbeEnabled())fuelProbeInput={};}
bool fuelVisualEnabled(){wchar_t flag[4]{};return fuelProbeEnabled()&&
    GetEnvironmentVariableW(L"BUNKER_VR_FUEL_VISUAL",flag,4)==1&&flag[0]==L'1';}
bool requestFuelImage(unsigned kind){if(!fuelVisualEnabled()||kind>1)return false;fuelImageRequested=int(kind);return true;}
bool fuelProbePose(unsigned kind,const Matrix* item,bool store) {
    if(!fuelProbeEnabled()||!roundInput.active)return false;
    if(store){fuelProbeInput.pour=fuelPour;fuelProbeInput.controllers=controllers;return true;}
    if(!item||!rigidMatrix(*item))return false;
    if(fuelProbeInput.epoch!=lifecycle.epoch){fuelProbeInput={};fuelProbeInput.epoch=lifecycle.epoch;}
    Matrix rest,hand;if(!controllerFuelPose(kind,identity(),rest,hand))return false;
    const Matrix grip=multiply(*item,inverseRigid(rest));
    controllers=fuelProbeInput.controllers;fuelPour=fuelProbeInput.pour;
    controllers.context(lifecycle.epoch,lifecycle.world,controllerGeneration);
    const Vec3 zero{};const auto now=GetTickCount64();
    roundInput.prediction=(fuelProbeInput.prediction+=16666667);
    roundInput.manualGrenadeSimulation=true;
    return controllers.publish(1,now,roundInput.prediction,identity(),grip,0,0,&zero,&zero);
}
struct FlareIgnitionInput {ControllerFrames controllers;FlareRelease release;int64_t prediction=1000000000;} flareIgnitionInput;
bool flareIgnitionProbeStore() {
    wchar_t option[4]{};
    if(!roundSaveProbe()||!roundInput.active||GetEnvironmentVariableW(L"BUNKER_VR_FLARE_IGNITION_PROBE",option,4)!=1||option[0]!=L'1')return false;
    flareIgnitionInput.controllers=controllers;flareIgnitionInput.release=burningFlareRelease;
    flareIgnitionInput.prediction=roundInput.prediction;return true;
}
int flareIgnitionProbeHand(uint64_t epoch,void* world,const Matrix* right,unsigned phase) {
    wchar_t option[4]{};
    if(!roundSaveProbe()||!roundInput.active||!right||!rigidMatrix(*right)||phase>3||
       GetEnvironmentVariableW(L"BUNKER_VR_FLARE_IGNITION_PROBE",option,4)!=1||option[0]!=L'1')return -10;
    Matrix item,hand;if(!controllerThrowablePose(1,*right,item,hand))return -11;
    Matrix left=*right;left.m[3]-=1.f;
    // RoundInputProbe restores the real input stream at every return. Keep
    // this private multi-update fixture's neutral/pressed history separately.
    controllers=flareIgnitionInput.controllers;burningFlareRelease=flareIgnitionInput.release;
    controllers.context(epoch,lifecycle.world,controllerGeneration);
    const Vec3 zero{},velocity{1,2,3},angular{0,0,2};const auto now=GetTickCount64();
    roundInput.prediction=(flareIgnitionInput.prediction+=16666667);
    if(!controllers.publish(0,now,roundInput.prediction,identity(),left,0,0,&zero,&zero)||
       !controllers.publish(1,now,roundInput.prediction,identity(),*right,0,phase==1?1.f:0.f,
          phase==2?&velocity:&zero,phase==2?&angular:&zero))return -12;
    flareIgnitionInput.controllers=controllers;
    if(phase==3){flareIgnitionInput.controllers.clear();flareIgnitionInput.release.clear();}
    return prepareNativeFlareProbeHand(epoch,world,hand,phase);
}
bool cordInputPoint(float pinch,const Vec3* point) {
    ControllerFrame left;
    if(!roundSaveProbe()||!roundInput.active||!point||!finite(*point)||
       !controllers.read(lifecycle.epoch,lifecycle.world,controllerGeneration,0,GetTickCount64(),left))return false;
    roundInput.cordPoint=*point;roundInput.cordPointValid=true;
    return publishRoundInput(left.grip,0,pinch);
}
bool pinInputPoint(float pinch,const Vec3* point) {
    ControllerFrame left,right;
    if(!roundSaveProbe()||!roundInput.active||!point||!finite(*point)||!std::isfinite(pinch)||pinch<0||pinch>1)return false;
    if(controllers.read(lifecycle.epoch,lifecycle.world,controllerGeneration,0,GetTickCount64(),left)) {
        roundInput.pinGrip=left.grip;roundInput.pinGripValid=true;
    }
    if(!roundInput.pinGripValid||!controllers.read(lifecycle.epoch,lifecycle.world,controllerGeneration,1,GetTickCount64(),right))return false;
    roundInput.pinPoint=*point;roundInput.pinPointValid=true;
    // Independent hands: a left pin input must not release or reposition the
    // right-held grenade. Only this private injector uses identity world space.
    const auto now=GetTickCount64();roundInput.prediction+=11111111;const Vec3 zero{};
    const bool l=controllers.publish(0,now,roundInput.prediction,identity(),roundInput.pinGrip,pinch,0,&zero,&zero);
    const bool r=controllers.publish(1,now,roundInput.prediction,identity(),right.grip,right.trigger,right.squeeze,
        right.motionValid?&right.velocity:nullptr,right.motionValid?&right.angularVelocity:nullptr);
    Matrix head=identity();head.m[7]=1.6f;
    return bodySlots.sample(lifecycle.epoch,lifecycle.world,controllerGeneration,roundInput.prediction,now,
        identity(),head,&roundInput.pinGrip,&right.grip)&&l&&r;
}
bool pinInputTrackingLoss() {
    if(!roundSaveProbe()||!roundInput.active)return false;
    controllers.discard(0);roundInput.pinPointValid=false;return true;
}
bool roundInputSample(float squeeze,bool atHip) {
    // Legacy fixture argument name retained; true now samples the specified
    // left-shoulder ammunition supply. Negative old-hip input is separate.
    Matrix left=identity();left.m[3]=atHip?-.215f:-.8f;
    left.m[7]=atHip?1.53f:1.05f;left.m[11]=atHip?.085f:.02f;
    return publishRoundInput(left,squeeze);
}
bool roundInputLegacyHip(float squeeze) {
    // Private negative-control position, kept independent of the supply zone.
    Matrix left=identity();left.m[3]=-.22f;left.m[7]=1.05f;left.m[11]=.02f;
    return publishRoundInput(left,squeeze);
}
bool publishHolsterInput(unsigned kind,float squeeze,bool atShoulder,unsigned reachMask) {
    if(kind>1||!roundSaveProbe()||!roundInput.active||!interaction())return false;
    Matrix head=identity(),left=identity(),right=identity();head.m[7]=1.6f;
    left.m[3]=-.8f;left.m[7]=1.f;
    right.m[3]=atShoulder?(kind==0?.22f:.215f):.8f;
    right.m[7]=atShoulder?(kind==0?1.05f:1.53f):1.f;
    right.m[11]=atShoulder?(kind==0?.02f:.085f):-.3f;
    const auto now=GetTickCount64();roundInput.prediction+=11111111;
    const Vec3 stationary{};
    const bool l=controllers.publish(0,now,roundInput.prediction,identity(),left,0,0,&stationary,&stationary);
    const bool r=controllers.publish(1,now,roundInput.prediction,identity(),right,0,squeeze,&stationary,&stationary);
    return bodySlots.sample(lifecycle.epoch,lifecycle.world,controllerGeneration,roundInput.prediction,now,identity(),head,&left,&right,reachMask)&&l&&r;
}
bool gunHolsterInputSample(unsigned kind,float squeeze,bool inZone){return publishHolsterInput(kind,squeeze,inZone,19u);}
bool shoulderInputSample(float squeeze,bool inZone){return publishHolsterInput(1,squeeze,inZone,3u);}
bool throwableInputMotion(const Vec3* velocity,const Vec3* angular) {
    ControllerFrame right;
    if(!roundSaveProbe()||!roundInput.active||!interaction()||!velocity||!angular||!finite(*velocity)||!finite(*angular)||
       !controllers.read(lifecycle.epoch,lifecycle.world,controllerGeneration,1,GetTickCount64(),right))return false;
    roundInput.prediction+=11111111;
    return controllers.publish(1,GetTickCount64(),roundInput.prediction,identity(),right.grip,
        right.trigger,right.squeeze,velocity,angular);
}
bool pinInputMotion(const Vec3* velocity,const Vec3* angular) {
    ControllerFrame left;
    if(!roundSaveProbe()||!roundInput.active||!interaction()||!velocity||!angular||!finite(*velocity)||!finite(*angular)||
       !controllers.read(lifecycle.epoch,lifecycle.world,controllerGeneration,0,GetTickCount64(),left))return false;
    roundInput.prediction+=11111111;
    return controllers.publish(0,GetTickCount64(),roundInput.prediction,identity(),left.grip,
        left.trigger,left.squeeze,velocity,angular);
}
bool roundInputPlace(unsigned kind,const Matrix* target,float depth) {
    if(!roundSaveProbe()||!roundInput.active||!target||!rigidMatrix(*target)||!std::isfinite(depth)||std::fabs(depth)>.2f)return false;
    Matrix round,palm,fingers[19];const auto* p=nativeHandLandmarks[0];
    if(!leftReloadGrip(kind,round,fingers)||!palmFrame(p[0],p[1],p[2],p[3],palm))return false;
    const Matrix attachment=multiply(controllerHandReference[0],multiply(inverseRigid(palm),round));
    Matrix offset=identity();offset.m[3]=depth;
    return publishRoundInput(multiply(*target,multiply(offset,inverseRigid(attachment))),1.f);
}
void reportRoundHipProbe(unsigned kind,bool passed) {
    if(roundSaveProbe()&&kind<2)log("Native held round hip probe: kind=%u passed=%d",kind,passed);
}
void reportRoundInsertionProbe(unsigned kind,bool passed) {
    if(roundSaveProbe()&&kind<2)log("Native held round insertion probe: kind=%u passed=%d",kind,passed);
}
bool claimAmmoProbe() {
    static bool claimed=false;
    if(claimed||!roundSaveProbe()||!bvr_world_ready(&lifecycle))return false;
    claimed=true;return true;
}
bool ammoProbeComplete(){return roundSaveProbe()&&ammoProbeCompletedMask==127;}
bool requestDiagnosticStop() {
    wchar_t background[4]{},probe[4]{};
    if(!allowed()||GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)!=1||background[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_STOP_PROBE",probe,4)!=1||probe[0]!=L'1')return false;
    HMODULE module=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&requestDiagnosticStop),&module))return false;
    DWORD (WINAPI *stop)(void*)=nullptr;
    const auto address=GetProcAddress(module,"BvrStop");
    static_assert(sizeof(stop)==sizeof(address),"Windows export pointer ABI");
    std::memcpy(&stop,&address,sizeof(stop));
    if(!stop)return false;
    log("Private runtime stop requested on engine thread");
    return stop(nullptr)!=0;
}
void reportWeaponStateProbe(unsigned index,bool passed) {
    if(weaponStateProbe()&&index<76) {
        log("Native shotgun state probe: index=%u passed=%d",index,passed);
        if(passed) {
            if(index==62)ammoProbeCompletedMask|=1;
            if(index==63)ammoProbeCompletedMask|=2;
            if(index==65)ammoProbeCompletedMask|=4;
            if(index==66)ammoProbeCompletedMask|=8;
            if(index==73)ammoProbeCompletedMask|=16;
            if(index==74)ammoProbeCompletedMask|=32;
            if(index==75)ammoProbeCompletedMask|=64;
        }
    }
}
void reportThrowableDetails(unsigned kind,unsigned mask,float error) {
    if(weaponStateProbe()&&kind<2)log("Native throwable motion details: kind=%u mask=%u error=%g",kind,mask,error);
}
void reportLanternDetails(unsigned mask,float error) {
    if(roundSaveProbe())log("Native lantern details: mask=%u error=%g",mask,error);
}
bool weaponTransformProbe() {
    wchar_t option[4]{};
    return allowed()&&GetEnvironmentVariableW(L"BUNKER_VR_WEAPON_TRANSFORM_PROBE",option,4)==1&&option[0]==L'1';
}
bool weaponPoseProbe(unsigned kind,const Matrix* grip,Matrix* pose) {
    if(!weaponTransformProbe()||!grip||!pose)return false;
    Matrix hand;return controllerWeaponPose(kind,*grip,*pose,hand);
}
bool deferredOwnerProbe() {
    wchar_t option[4]{};
    return allowed()&&bvr_world_ready(&lifecycle)&&!lifecycle.pause&&!lifecycle.cinematic&&!lifecycle.inventory&&
        GetEnvironmentVariableW(L"BUNKER_VR_DEFERRED_OWNER_PROBE",option,4)==1&&option[0]==L'1';
}
void reportDeferredOwnerProbe(unsigned index,unsigned state) {
    const unsigned expected[]{3,1,1,0,0,0,0,1,1,1,1};
    if(deferredOwnerProbe()&&index<11)
        log("Native script deferred owner: index=%u state=%u passed=%d",index,state,state==expected[index]);
}
void reportGrabTypeProbe(unsigned index,bool passed) {
    if(deferredOwnerProbe()&&index<4)log("Native script physical grab class: index=%u passed=%d",index,passed);
}
bool armOwnerPreparationProbe(void* scriptOwner) {
    if(!deferredOwnerProbe()||!currentExecution||!scriptOwner||scopeProbe.busy())return false;
    GrabIntentIdentity identity{1,1,1,1,1,currentExecution,1,1,1,1,1,1,
        reinterpret_cast<uintptr_t>(scriptOwner),{}};
    const auto token=scopeProbe.begin(identity);
    scopeProbe.cancel();
    return token&&scopeProbe.tokenForOwner(reinterpret_cast<uintptr_t>(scriptOwner))==token;
}
bool armOwnerLifetimeProbe(uint64_t epoch,void* world,void* body,void* scriptOwner) {
    if(!deferredOwnerProbe()||!currentExecution||scopeProbe.busy()||
       !nativeInteractionOwnerLive(epoch,world,body,scriptOwner))return false;
    // Only the world, interaction and owner fields are engine identities here.
    // No synthetic contact/input field is admitted to the gameplay table.
    GrabIntentIdentity identity{epoch,1,1,1,1,currentExecution,1,
        reinterpret_cast<uintptr_t>(world),1,1,reinterpret_cast<uintptr_t>(body),1,
        reinterpret_cast<uintptr_t>(scriptOwner),{}};
    return scopeProbe.begin(identity)!=0;
}
uint64_t prepare(void* script,const NativeString* declaration,int method) {
    // Entity::OnInteract uses method slot 1 after its optional map callback.
    // Fence only the exact nominated owner. Unrelated script methods and
    // ordinary native interactions keep the original preparation path.
    if(allowed()&&method==1) {
        const auto probeToken=scopeProbe.tokenForOwner(reinterpret_cast<uintptr_t>(script));
        if(probeToken) {
            const auto* selected=scopeProbe.read(probeToken);
            if(!selected||!nativeInteractionOwnerLive(selected->epoch,
                reinterpret_cast<void*>(selected->world),reinterpret_cast<void*>(selected->interaction),script)) {
                reportDeferredOwnerProbe(9,1);
                return 0;
            }
        }
        if(!nativeGrabAllowsOnInteract(script))return 0;
    }
    const auto result=originalPrepare(script,declaration,method);
    // Native callers consume AL as a bool; upper RAX bits are unspecified.
    if(allowed()&&method==1&&(result&0xffu))nativeGrabPrepared(script);
    return result;
}
uint64_t entityInteract(void* entity,int type,void* body,const void* position,const void* data) {
    const auto token=allowed()?nativeGrabIntentForOwner(entity):0;
    // The native function runs its map callback before Prepare. Reject an
    // accidental replay here, before either authored callback can execute.
    if(token&&(!nativeGrabIntentMatches(token,body)||nativeGrabAdditionalHand(token))) {
        cancelNativeGrabIntent(token);return 0;
    }
    const auto result=originalEntityInteract(entity,type,body,position,data);
    if(token)nativeGrabInteractionReturned(token,body,(result&0xffu)!=0);
    return result;
}
void reportWeaponTransformProbe(unsigned kind,unsigned index,float error) {
    if(weaponTransformProbe()&&kind<2&&index<50)
        log("Native weapon transform probe: kind=%u index=%u error=%g passed=%d",kind,index,error,
            std::isfinite(error)&&error>=0&&error<.001f);
}
void reportWeaponSocketProbe(unsigned kind,unsigned index,float error) {
    if(weaponTransformProbe()&&kind<2&&index<(kind==0?392u:147u))
        log("Native weapon socket probe: kind=%u index=%u error=%g passed=%d",kind,index,error,
            std::isfinite(error)&&error>=0&&error<.001f);
}
#include "camera_animation_probe.inc"
#include "camera_bob_bridge.inc"
template<class Function> void bind(const char* declaration,Function function) {
    NativeString text(declaration);
    NativeFunction descriptor{};descriptor.pointer=reinterpret_cast<void*>(function);
    reinterpret_cast<Register>(base+bvr::retail::script_register_global)(&text,&descriptor);
}
uint64_t initialize(void* object) {
    auto result=originalInit(object);
    if(!result) return result;
    ControllerFrames::heldQuery=throwHeldQuery;
    // Init's assembly dereferences the global slot twice before +0x148.
    // Do not reuse GetPlayer's shorter wrapper expression at this boundary.
    auto rootSlot=*reinterpret_cast<unsigned char***>(base+bvr::retail::game_root);
    auto root=rootSlot?*rootSlot:nullptr;
    auto manager=root?*reinterpret_cast<unsigned char**>(root+0x148):nullptr;
    auto preprocessor=manager?*reinterpret_cast<void**>(manager+0x30):nullptr;
    if(!preprocessor) {log("VR script bridge unavailable: script preprocessor absent");return result;}
    bvr_lifecycle_init(&lifecycle);
    engineThread.store(GetCurrentThreadId(),std::memory_order_release);
    // The game's helper prefixes the function name with cLux_. Value arguments
    // are scalars; the camera handle is a borrowed engine identity, invalidated
    // before map teardown. No cross-compiler class return values are used.
    bind("int VR_GetVersion()",version);
    bind("bool VR_AnalogDispatchProbe(cLuxPlayer@ player, int analogId, const cVector3f &in amount)",analogDispatchProbe);
    bind("bool VR_LocomotionStep(uint64 epoch, uint64 step, cLuxPlayer@ player, float yaw, bool permitted)",locomotionStep);
    bind("bool VR_LocomotionProbe(cLuxPlayer@ player, float x, float y, float yaw)",locomotionProbe);
    bind("bool VR_LocomotionHandsProbe(cLuxPlayer@ player, float lx, float ly, float rx, float ry, float yaw)",locomotionHandsProbe);
    bind("bool VR_ConfigureTurn(uint mode)",configureTurn);
    bind("bool VR_ConfigureMovementDirection(uint mode)",configureMovementDirection);
    bind("uint VR_MovementDirection()",movementDirectionSetting);
    bind("bool VR_TrackedHeadFrame(uint64 epoch, cMatrixf &out frame)",trackedHeadFrame);
    bind("bool VR_CalibrateWaistHeading()",calibrateWaistHeading);
    bind("bool VR_ConfigureMovementHand(uint hand)",configureMovementHand);
    bind("bool VR_ConfigureDigitalBindings(uint value)",configureDigitalBindings);
    bind("bool VR_ImportDigitalBindings(uint schema, uint value)",importDigitalBindings);
    bind("uint VR_DefaultDigitalBindings()",defaultDigitalBindings);
    bind("bool VR_RequestCameraCenter()",requestCameraCenter);
    bind("bool VR_CameraCenterOwnershipProbe()",probeCameraCenterOwnership);
    bind("bool VR_HandResetProbe()",probeHandReset);
    bind("uint VR_CameraCenterState()",cameraCenterState);
    bind("uint VR_DigitalBindings()",digitalBindingValue);
    bind("uint VR_DigitalBindingSource(uint role)",digitalBindingSource);
    bind("bool VR_DigitalBindingAvailable(uint source)",digitalBindingAvailable);
    bind("uint VR_DigitalBindingState()",digitalBindingState);
    bind("uint VR_DigitalBindingProposal()",digitalBindingProposal);
    bind("bool VR_DigitalBindingReleased()",digitalBindingReleased);
    bind("bool VR_BeginDigitalBinding(uint role, uint page)",beginDigitalBinding);
    bind("void VR_CancelDigitalBinding()",cancelDigitalBinding);
    bind("bool VR_ConfirmDigitalBinding()",confirmDigitalBinding);
    bind("bool VR_ClearDigitalBinding(uint role, uint page)",clearDigitalBinding);
    bind("uint VR_DigitalBindingLabelFamily(uint side)",digitalBindingLabelFamily);
    bind("uint VR_DigitalHintButton(uint source)",digitalHintButton);
    bind("uint VR_ControllerLessonButton(uint id)",controllerLessonButton);
    bind("uint VR_ControllerLessonSource(uint id)",controllerLessonSourceScript);
    bind("uint VR_RoutedBindingSource(uint role)",routedBindingSource);
    bind("uint VR_ControllerLessonModel(uint side, uint part)",controllerLessonModel);
    bind("uint VR_ControllerLessonRole(uint id)",controllerLessonRole);
    bind("uint VR_ControllerOpportunity(uint64 epoch)",guiControllerOpportunity);
    bind("bool VR_ControllerPrompt(uint64 epoch, uint kind)",guiControllerPrompt);
    bind("void VR_StorageOpportunity(uint64 epoch, bool available)",guiStorageOpportunity);
    bind("void VR_RecordJournalOpportunity()",recordJournalOpportunity);
    bind("void VR_LearnJournal()",learnJournal);
    bind("bool VR_JournalOpportunity()",journalOpportunity);
    bind("bool VR_OfferHandRecovery()",offerHandRecovery);
    bind("bool VR_HandResetAccepted()",handResetAccepted);
    bind("void VR_ConsumeHandResetLesson()",consumeHandResetLesson);
    bind("bool VR_CameraCenterAccepted()",cameraCenterAccepted);
    bind("void VR_ConsumeCameraCenterLesson()",consumeCameraCenterLesson);
    bind("bool VR_PauseLessonAccepted()",pauseLessonAccepted);       // R88ag pause lesson (pause_button / pause_chord)
    bind("bool VR_PauseLessonByChord()",pauseLessonByChord);
    bind("void VR_ConsumePauseLesson()",consumePauseLesson);
    bind("bool VR_PauseButtonBound()",pauseButtonBound);
    bind("bool VR_PauseBindingKnown()",pauseBindingKnown);
    bind("bool VR_DigitalBindingProbe(bool enabled, uint active, uint down, bool neutral, uint page)",digitalBindingProbe);
    bind("uint VR_MovementHand()",movementHandSetting);
    bind("bool VR_ConfigureWorldSize(uint percent)",configureWorldSize);
    bind("bool VR_PrivateObserveWorldSize(uint64 epoch, uint side, cVector3f &out measured)",observeWorldSize);
    bind("bool VR_ConfigureRoomscale(bool enabled)",configureRoomscale);
    bind("bool VR_RoomscaleEnabled()",roomscaleEnabled);
    bind("bool VR_RoomscaleStep(uint64 epoch, cLuxPlayer@ player, iPhysicsWorld@ world, bool permitted, cVector3f &out accepted)",roomscaleStep);
    bind("bool VR_RebaseAuthoredPlayerTeleport(uint64 epoch, iPhysicsWorld@ world, const cVector3f &in from, const cVector3f &in to, float yaw)",rebaseAuthoredPlayerTeleport);
    bind("void VR_RoomscaleVelocity(cVector3f &out velocity)",readRoomscaleVelocity);
    bind("bool VR_RoomscaleProbeBegin(const cVector3f &in head, bool enabled, bool repeat)",beginRoomscaleProbe);
    bind("bool VR_RoomscaleProbeEnd(cVector3f &out rebase)",endRoomscaleProbe);
    bind("bool VR_ConfigureCrouch(uint mode)",configureCrouch);
    bind("uint VR_CrouchMode()",crouchMode);
    bind("bool VR_CalibrateStandingHeight()",calibrateStandingHeight);
    bind("void VR_ConfigureStandingMetres(float metres)",configureStandingMetres);
    bind("float VR_StandingMetres()",standingMetres);
    bind("bool VR_PhysicalCrouchIntent(bool &out lowered)",readPhysicalCrouch);
    bind("void VR_PhysicalCrouchState(uint64 epoch, bool owned, bool manual)",publishPhysicalCrouch);
    bind("bool VR_PhysicalCrouchOwned()",physicalCrouchOwned);
    bind("bool VR_PhysicalCrouchManual()",physicalCrouchManual);
    bind("void VR_CameraAnimationSampleProbe(cAnimationState@ state, int bone, uint sample, cMeshEntity@ mesh)",cameraAnimationSampleProbe);
    bind("bool VR_CrouchCameraReady()",crouchCameraReady);
    bind("uint VR_CameraBobMask()",cameraBobMask);
    bind("uint64 VR_CameraBobPrivateClock()",cameraBobPrivateClock);
    bind("bool VR_ConfigureCameraBob(uint mask)",configureCameraBob);
    bind("bool VR_CameraBobBegin(uint64 epoch, bool eligible)",beginCameraBob);
    bind("bool VR_CameraBobLayer(cAnimationState@ source, cAnimationState@ neutral, uint posture)",cameraBobLayer);
    bind("bool VR_CameraBobLayerAffectsRig(cAnimationState@ source)",cameraBobLayerAffectsRig);
    bind("bool VR_CameraBobBone(uint index, const cMatrixf &in pre, const cMatrixf &in post, const cMatrixf &in actual)",cameraBobBone);
    bind("bool VR_CameraBobFinish(const cMatrixf &in mesh, const cMatrixf &in socket, const cMatrixf &in observed)",finishCameraBob);
    bind("bool VR_CameraBobDelta(cVector3f &out delta)",readCameraBob);
    bind("void VR_CrouchCamera(uint64 epoch, bool active, float targetY, bool ready)",publishCrouchCamera);
    bind("bool VR_PhysicalHeightProbeBegin(float height)",beginHeightProbe);
    bind("bool VR_PhysicalHeightProbeEnd()",endHeightProbe);
    bind("bool VR_CrouchCameraProbe(float sourceY, float &out finalY)",crouchCameraProbe);
    bind("uint VR_TurnMode()",turnMode);
    bind("bool VR_SnapTurnActive()",snapTurnActive);
    bind("bool VR_PublishBodyAxis(uint64 epoch, const cVector3f &in position)",publishBodyAxis);
    bind("bool VR_RefreshMeshBounds(uint64 epoch, cMeshEntity@ mesh)",refreshMeshBounds);
    bind("bool VR_TurnDispatchActive()",turnDispatchActive);
    bind("int VR_TurnProbe(cLuxPlayer@ player, uint mode, float axis, float dt)",turnProbe);
    bind("bool VR_ActionDispatchProbe(cLuxPlayer@ player, bool pressed)",actionDispatchProbe);
    bind("bool VR_GunIndexForeignAction(uint64 epoch, cLuxPlayer@ player, uint kind, int action)",gunIndexForeignAction);
    bind("int VR_GunAimSpaceProbe(uint64 epoch, iPhysicsWorld@ world, iCollideShape@ shape, const cMatrixf &in pose)",probeNativeGunAimSpace);
    bind("bool VR_GunRaySegmentProbe(uint64 epoch, uint kind, cVector3f &out start, cVector3f &out dir)",gunRaySegmentProbe);
    bind("int VR_GunRayHandProbe(uint64 epoch, iPhysicsBody@ body)",gunRayHandProbe);
    bind("int VR_RayCharacterProbe(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body)",rayCharacterProbe);
    bind("int VR_GunIndexRenderMeshProbe(uint64 epoch, uint kind, const tID &in mesh)",gunIndexRenderMeshProbe);
    bind("iPhysicsBody@ VR_HandPhysicsBody(uint64 epoch, uint side)",handPhysicsBody);
    bind("iPhysicsBody@ VR_ProjectileClosestBody(uint64 epoch, iPhysicsWorld@ world, const cVector3f &in start, const cVector3f &in dir, float length, float &out distance, cVector3f &out normal)",projectileClosestBody);
    // R37 debug 2a item 7: the aim reticle's ray (same native query, never recorded as a shot).
    bind("iPhysicsBody@ VR_ReticleClosestBody(uint64 epoch, iPhysicsWorld@ world, const cVector3f &in start, const cVector3f &in dir, float length, float &out distance, cVector3f &out normal)",reticleClosestBody);
    bind("bool VR_ShotProbeArm(uint64 epoch, const tID &in gunMesh)",shotProbeArm);
    bind("float VR_ShotProbeValue(uint64 epoch, uint field)",shotProbeValue);
    bind("bool VR_GunIndexRequired(uint64 epoch, uint kind)",nativeGunIndexRequired);
    bind("int VR_GunAimSpace(uint64 epoch, uint kind, iPhysicsWorld@ world, iCollideShape@ shape, const cMatrixf &in pose)",nativeGunAimSpace);
    bind("bool VR_JumpStep(uint64 epoch, cLuxPlayer@ player, bool permitted)",jumpStep);
    bind("bool VR_HeldLocomotionState(int state, bool normalOrPush)",heldLocomotionState);
    bind("int VR_JumpProbe(cLuxPlayer@ player, bool down)",jumpProbe);
    bind("bool VR_ConsumeJumpPress(uint64 epoch)",consumeJumpPress);
    bind("bool VR_JumpPressProbe(bool down)",jumpPressProbe);
    bind("bool VR_CrouchStep(uint64 epoch, cLuxPlayer@ player, bool permitted)",crouchStep);
    bind("int VR_CrouchProbe(cLuxPlayer@ player, bool down)",crouchProbe);
    bind("bool VR_RunHeld()",runHeld);
    bind("bool VR_ConfigureSprint(bool doubleTap, bool allDirections)",configureSprint);
    bind("bool VR_DoubleTapSprint()",doubleTapSprintSetting);
    bind("bool VR_DispatchingOmniMove()",isDispatchingOmniMove);
    bind("bool VR_AllDirectionSprint()",allDirectionSprintSetting);
    bind("bool VR_PublishSprintProbe(bool enabled, int64 frame, bool eligible, float x, float y)",publishSprintProbe);
    bind("bool VR_CrouchHeld()",crouchHeld);
    bind("bool VR_PublishHeldProbe(bool enabled, bool run, bool crouch)",publishHeldProbe);
    bind("bool VR_TurnStep(uint64 epoch, uint64 step, cLuxPlayer@ player, float dt, bool permitted)",turnStep);
    bind("uint64 VR_GetEpoch()",epoch);
    bind("bool VR_CasingLandingProbe()",casingNoiseProbeEnabled);
    bind("bool VR_ResetCasingNoiseProbe(uint64 epoch, cLuxMap@ map)",resetCasingNoiseProbe);
    bind("uint64 VR_CasingNoiseProbeCount(uint64 epoch)",readCasingNoiseProbe);
    bind("void VR_StopCasingNoiseProbe()",stopCasingNoiseProbe);
    // R37 U6 private sound/AI event probe (sound_event_probe.inc).
    bind("bool VR_SoundProbeEnabled()",soundEventProbeEnabled);
    bind("bool VR_SoundProbeReset(uint64 epoch)",resetSoundProbe);
    bind("uint VR_SoundProbeStarts(uint64 epoch, const tString &in substring, const cVector3f &in near, float radius)",soundProbeStarts);
    bind("uint VR_SoundProbeBroadcasts(uint64 epoch, const tString &in substring, const cVector3f &in near, float radius)",soundProbeBroadcasts);
    bind("void VR_StopSoundProbe()",stopSoundProbe);
    // R37 U6 (L7) free-hand static sweep cost counters (native_physics.h).
    bind("float VR_PrivateFreeSweepStat(uint side, uint field)",privateFreeSweepStat);
    bind("bool VR_PrivateFreeSweepReset()",privateFreeSweepReset);
    bind("bool VR_PrivateFreeSweepBench(uint64 epoch, uint side, const cMatrixf &in pose, uint repeats, uint mode, float &out ms, uint &out hits, uint &out pairs)",privateFreeSweepBench);
    bind("float VR_CasingSurfaceGap(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body)",casingSurfaceGap);
    bind("uint64 VR_CleanupEpoch()",cleanupEpoch);
    bind("uint64 VR_Depart(int phase)",depart);
    bind("bool VR_MapEnter(uint64 epoch, uint64 world)",enter);
    bind("bool VR_MapReady(uint64 epoch, uint64 world, uint64 step)",ready);
    bind("bool VR_Update(uint64 epoch, uint64 world, uint64 step)",update);
    bind("bool VR_GameplayHandoff(uint64 epoch)",handoff);
    bind("void VR_Pause(bool active)",pause);
    bind("void VR_PlayerActive(bool active)",playerActive);
    bind("void VR_WiringAnimation(bool active)",wiringAnimation);
    bind("void VR_DeathAnimation(bool active)",deathAnimation);
    bind("bool VR_ShowingDeathAnimation()",showingDeathAnimation);
    bind("void VR_Inventory(bool active, bool pauses)",inventory);
    bind("bool VR_InteractionEnabled()",interaction);
    // R88i P1 #9: this hand's hold is kept through a headset input loss (hold_freeze.h).
    bind("bool VR_HoldFrozen(uint64 epoch, uint side)",scriptHoldFrozen);
    // R88j: this hand's mechanism grip is kept through a headset input loss (hold_freeze.h mechanism records).
    bind("bool VR_MechanismFrozen(uint64 epoch, uint side)",scriptMechanismFrozen);
    bind("bool VR_PublishMechanismHold(uint64 epoch, uint side, const tString &in owner)",publishMechanismHold);
    bind("uint VR_MechanismFreezeState(uint64 epoch, uint side)",scriptMechanismFreezeState);
    bind("bool VR_DoorHand(uint64 epoch, uint side, const tID &in body, const cMatrixf &in pose, bool begin)",updateDoorHand983);
    bind("void VR_ClearDoorHand(uint64 epoch, uint side)",clearDoorHand983);
    bind("bool VR_DoorHandSnap(uint64 epoch, uint side, const cVector3f &in contact)",snapDoorHand);
    bind("bool VR_DoorHandBody(uint64 epoch, uint side, iPhysicsBody@ body)",publishDoorHandBody991);
    bind("bool VR_DoorHandCapsule(uint64 epoch, uint side, uint verdict)",publishDoorHandCapsule);
    bind("bool VR_RefreshHingeBrace(uint64 epoch, iPhysicsJoint@ joint, iPhysicsBody@ body, iPhysicsBody@ parent)",refreshHingeBrace);
    bind("void VR_ClearHingeBrace(uint64 epoch, const tID &in joint)",clearHingeBrace);
    bind("bool VR_HandleProxy(uint64 epoch, uint slot, iPhysicsBody@ door, const cMatrixf &in pose, const cVector3f &in size)",handleProxy);
    bind("bool VR_DoorHandFrame(uint64 epoch, uint side, iPhysicsBody@ frame)",publishDoorHandFrame1050);
    bind("void VR_LockPanel(bool active)",lockPanel);
    bind("void VR_SceneHands(uint64 epoch, bool hidden)",sceneHands);
    bind("bool VR_SceneHandsHidden()",sceneHandsHidden);
    bind("bool VR_HintPanel(bool visible)",hintPanel);
    bind("bool VR_PublishInteractionHint(uint64 epoch, uint slot, uint id, const tID &in target, const tString &in bone, const cVector3f &in point, bool eligible, bool engaged, bool success, float dt, uint savedDisplays, uint savedSuccesses, uint &out displays, uint &out successes)",publishInteractionHint);
    bind("void VR_ClearInteractionHints(uint64 epoch)",clearInteractionHints);
    bind("bool VR_InteractionHintResourcesNeeded()",interactionHintResourcesNeeded);
    bind("void VR_InteractionHintResources(iFontData@+ font, cGuiGfxElement@+ white)",interactionHintResources);
    bind("bool VR_InteractionHintPulse(uint64 epoch, uint slot, uint id)",interactionHintPulse);
    bind("bool VR_InteractionHintShown(uint64 epoch, uint id)",interactionHintShown);
    bind("void VR_InteractionHintPartMesh(uint64 epoch, uint slot, uint id, uint part, const tID &in mesh, const tString &in bone, bool skinned)",interactionHintPartMesh);
    bind("void VR_InteractionHintSecondAnchor(uint64 epoch, uint slot, uint id, const tString &in bone, const cVector3f &in point)",interactionHintSecondAnchor);
    bind("uint VR_InteractionHintId(const tString &in key)",interactionHintId);
    bind("uint VR_InteractionHintCount()",interactionHintCount);
    bind("uint VR_InteractionHintProfileDay(uint lastActiveDay, bool &out refresh)",interactionHintProfileDay);
    bind("uint VR_BagShoulder(uint64 epoch, uint side, bool eligible)",bagShoulder);
    bind("bool VR_LatchBagDisplay(uint64 epoch, uint side, const tID &in mesh)",latchBagDisplay);
    bind("uint VR_BagHold(uint64 epoch, uint side, cMatrixf &out pose)",bagHold);
    bind("void VR_BagOpen(uint64 epoch, bool open)",bagOpen);
    bind("bool VR_BagPanel()",bagPanelReady);
    bind("bool VR_BagPanelPointer(uint64 epoch, uint side, cVector3f &out uv)",bagPanelPointer);
    bind("bool VR_BagPanelTarget(uint64 epoch, uint side, uint mode, bool holding, cVector3f &out uv, cVector3f &out from, cVector3f &out to)",bagPanelTarget);
    bind("bool VR_PrivateBagLaserRay(uint64 epoch, uint side, const cVector3f &in origin, const cVector3f &in dir)",privateBagLaserRay);
    bind("bool VR_PrivateBagVisuals(uint64 epoch, bool &out laser, bool &out ring, float &out progress)",privateBagVisuals);
    bind("bool VR_PublishBagVisuals(uint64 epoch, bool laser, const cVector3f &in from, const cVector3f &in to, bool ring, const cVector3f &in anchor, float progress)",publishBagVisuals);
    bind("bool VR_PublishWorldRing(uint64 epoch, const cVector3f &in anchor, float progress)",publishWorldRing);
    bind("bool VR_PublishPourPreview(uint64 epoch, const cVector3f &in anchor, const cVector3f &in normal, bool show)",publishPourPreview);
    bind("bool VR_PourPreviewPose(cVector3f &out anchor, cVector3f &out normal)",pourPreviewPose);
    bind("bool VR_BagIsOpen()",bagIsOpen);
    bind("bool VR_BagHandFrame(uint64 epoch, uint side, cMatrixf &out grip)",bagHandFrame);
    bind("bool VR_BagPanelPoint(uint64 epoch, float u, float v, float lift, cVector3f &out point)",bagPanelWorldPoint);
    bind("void VR_RequestBagToggle()",requestBagToggle);
    bind("bool VR_LadderStep(uint64 epoch, uint64 step, cLuxPlayer@ player, bool permitted)",ladderStep);
    bind("bool VR_LadderProbe(cLuxPlayer@ player, float x, float y, bool permitted)",ladderProbe);
    bind("bool VR_ConsumeMenuPress()",consumeMenuPress);
    bind("bool VR_ConsumeHintContinue(bool ready)",consumeHintContinue);
    bind("bool VR_HintContinueProbe(bool down)",hintContinueProbe);
    bind("bool VR_LoadScreenContinue(bool commit)",loadScreenContinue);
    bind("bool VR_ReadCreditsHold(bool ready)",readCreditsHold);
    bind("void VR_CreditsPresentation(bool active)",creditsPresentation);
    bind("void VR_StatsPanel(bool active)",statsPanel);
    bind("bool VR_ConsumeInventoryPress()",consumeInventoryPress);
    bind("uint VR_ReadPanelPointer(uint surface, uint page, cVector3f &out uv)",readPanelPointer);
    bind("void VR_CancelPanelPointer(uint surface)",cancelPanelPointer);
    bind("bool VR_ConsumePanelCancel(uint surface, uint page)",consumePanelCancel);
    bind("uint VR_ReadPanelControl(uint surface, uint page, uint action)",readPanelControl);
    bind("bool VR_PublishPanelControlsProbe(bool enabled, uint surface, uint page, uint active, uint down)",publishPanelControlsProbe);
    bind("bool VR_PublishPanelCancelProbe(bool enabled, uint surface, uint page, bool active, bool down)",publishPanelCancelProbe);
    bind("bool VR_PublishPanelProbe(bool enabled, uint surface, float x, float y, float trigger, bool valid)",publishPanelProbe);
    bind("bool VR_PublishInventoryProbe(bool enabled, bool down)",publishInventoryProbe);
    bind("bool VR_RequestInventoryImage()",requestInventoryImage);
    bind("bool VR_RequestHealthPreviewImage()",requestHealthPreviewImage);
    bind("bool VR_PrivateRequestStereoImage(uint label)",requestStereoImage);
    bind("void VR_PrivateMeasureFrames71(uint64 epoch)",privateMeasureEnvironmentFrames);
    bind("uint VR_PrivateInspectionDraws71(uint64 epoch, bool shotgun)",guiAmmoInspectionDraws);
    bind("bool VR_PrivateRequestStereoImageSeries(uint label, uint pairs)",requestStereoImageSeries);
    bind("bool VR_PrivateEdgeGlow(uint64 epoch, const tID &in part, const tID &in parent, cSubMeshEntity@ livePart, cLuxEffectHandler@ liveEffect, bool replay)",publishPrivateEdgeGlow);
    bind("bool VR_RequestWeaponPreviewImage(const cMatrixf &in camera)",requestWeaponPreviewImage);
    bind("bool VR_WeaponPreviewPose(uint kind, uint part, cMatrixf &out pose)",weaponPreviewPose);
    bind("bool VR_LanternPullPreviewPose(uint part, cMatrixf &out pose)",lanternPullPreviewPose);
    bind("bool VR_HealthPreviewPose(uint kind, uint part, cMatrixf &out pose)",healthPreviewPose);
    bind("bool VR_HealthApplicationPose(uint kind, uint side, float time, uint joint, cMatrixf &out pose)",healthApplicationPose);
    bind("bool VR_HealthApplicationFrame(uint kind, uint side, float time, uint part, cMatrixf &out pose)",healthApplicationFrame);
    bind("bool VR_HealthLidPreviewFrame(uint part, cMatrixf &out pose)",healthLidPreviewFrame);
    bind("bool VR_HealthLidPreviewPose(float progress, cMatrixf &out pose)",healthLidPreviewPose);
    bind("uint64 VR_ControllerFrame(uint64 epoch, uint side, cMatrixf &out grip, float &out trigger, float &out squeeze)",controllerFrame);
    bind("uint64 VR_HeldControllerFrame(uint64 epoch, uint side, cMatrixf &out grip, float &out trigger, float &out squeeze)",heldControllerFrame);
    bind("bool VR_MotionControlsActive()",motionControlsActive);
    bind("bool VR_MotionInputEnabled()",motionInputEnabled);
    bind("bool VR_ConfigureInputMode(uint mode)",configureInputMode);
    bind("uint VR_ActiveInputMode()",activeInputMode);
    bind("bool VR_BodySlot(uint64 epoch, uint index, cMatrixf &out pose, float &out radius)",bodySlot);
    bind("bool VR_ConfigureBodySlot(uint index, const cVector3f &in position, float radius)",configureBodySlot);
    bind("bool VR_ConfigureLeftHanded(bool enabled)",configureLeftHanded);
    bind("bool VR_LeftHanded()",leftHandedZones);
    bind("bool VR_SetupHip(cVector3f &out offset, int &out signal)",readSetupHip);
    bind("bool VR_ConfirmSetupHip(bool tracked, int signal, const cVector3f &in offset)",confirmSetupHip);
    bind("bool VR_BeginHolsterPlacement(uint64 epoch)",beginHolsterPlacement);
    bind("bool VR_HolsterPlacementActive()",holsterPlacementActive);
    bind("bool VR_HolsterPlacementEligible()",holsterPlacementEligible);
    bind("uint VR_HolsterPlacementPrompt()",holsterPlacementPrompt);
    bind("uint VR_HolsterPlacementOutcome(cVector3f &out offset)",holsterPlacementOutcome);
    bind("bool VR_PrivateHolsterPlacementButton(uint button, bool down)",privateHolsterPlacementButton);
    bind("bool VR_StepHolsterPlacement(uint64 epoch)",stepHolsterPlacementScript);
    bind("bool VR_BodySlotOffset(uint index, cVector3f &out offset)",bodySlotOffset);
    bind("uint64 VR_WeaponPose(uint64 epoch, uint kind, cMatrixf &out pose)",weaponPose);
    bind("bool VR_WeaponDisplayPose(uint64 epoch, uint kind, cMatrixf &out pose)",weaponDisplayPose);
    bind("bool VR_GunDisplayOwnershipAvailable(uint64 epoch)",gunDisplayOwnershipAvailable);
    bind("uint VR_GunPhysicalHand(uint64 epoch, uint kind)",scriptGunPhysicalHand);
    bind("bool VR_PublishGunDisplayOwner(uint64 epoch, uint kind, const tID &in item)",publishGunDisplayOwner);
    bind("bool VR_PublishPhysicalRevolverOwner(uint64 epoch, const tID &in item)",publishPhysicalRevolverOwner);
    bind("bool VR_PublishPhysicalShotgunOwner(uint64 epoch, const tID &in item)",publishPhysicalShotgunOwner);
    bind("void VR_ClearGunDisplayOwner(uint64 epoch, const tID &in item)",clearGunDisplayOwner);
    bind("bool VR_GunDisplayOwnerProbe(uint64 epoch, uint kind, const tID &in item)",gunDisplayOwnerProbe);
    bind("bool VR_AcknowledgeGunBodyPose(uint64 epoch, uint kind, const tID &in item, const cMatrixf &in actual)",acknowledgeGunBodyPose);
    bind("bool VR_PublishGunMuzzleReference(uint64 epoch, uint kind, const tID &in item, const tID &in body, const cMatrixf &in local)",publishGunMuzzleReference);
    bind("bool VR_WeaponMuzzlePose(uint64 epoch, uint kind, const tID &in item, const tID &in body, cMatrixf &out pose)",weaponMuzzlePose);
    bind("bool VR_RevolverProjectilePose168(uint64 epoch, const tID &in item, const tID &in body, const cMatrixf &in geometryRoot, cMatrixf &out pose)",revolverProjectilePose168);
    bind("int VR_GunDisplayPhysicalProbe(uint64 epoch, uint kind)",probeNativeGunDisplayPhysical);
    bind("int VR_GunOriginalBodyProbe(uint64 epoch, uint kind, const tID &in body, uint arms, uint hand)",probeNativeGunOriginalBody);
    bind("void VR_GunAttachmentProbe(uint64 epoch, uint kind, const tID &in item, uint64 poseTicket, const cMatrixf &in actual)",captureGunAttachment);
    bind("void VR_GunRenderRetirementProbe(uint64 epoch, const tID &in item)",expectGunTriggerRetirement);
    bind("bool VR_PublishWeaponTriggerProbe(bool active, bool valid, float trigger, const cMatrixf &in grip)",publishWeaponTriggerProbe);
    bind("bool VR_WeaponAimHeld(uint64 epoch, const tID &in item)",weaponAimHeld);
    bind("bool VR_WeaponFirePermitted(uint64 epoch, const tID &in item, uint kind)",weaponFirePermitted);
    bind("bool VR_WeaponTriggerPose(uint64 epoch, uint kind, cMatrixf &out pose)",weaponTriggerPose);
    bind("int VR_GunIndexInputProbe(uint64 epoch, uint kind, iPhysicsWorld@ world, const cMatrixf &in grip, bool active, bool tracked, float trigger)",probeNativeGunIndexInput);
    bind("uint VR_WeaponTriggerStep(uint64 epoch, cLuxPlayer@ player, const tID &in item, uint kind, bool normal, bool aiming, bool ready, bool permitted)",weaponTriggerStep);
    bind("uint64 VR_RoundPose(uint64 epoch, uint kind, cMatrixf &out pose)",roundPose);
    bind("int VR_ProbeRoundShape(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner, bool replace)",probeNativeRoundShape);
    bind("int VR_ConfigureRoundShape(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",configureNativeRoundShape);
    bind("bool VR_ConfigureRevolverCarrierShapes(uint64 epoch, iPhysicsWorld@ world, iLuxEntity@ owner)",configureNativeRevolverCarrierShapes);
    bind("bool VR_ConfigureSoldierGunShapes(uint64 epoch, iPhysicsWorld@ world, iLuxEntity@ owner)",configureNativeSoldierGunShapes);
    bind("bool VR_ConfigureShotgunCarrierShapes(uint64 epoch, iPhysicsWorld@ world, iLuxEntity@ owner)",configureNativeShotgunCarrierShapes);
    bind("uint64 VR_WeaponRestorePending(uint64 epoch, iPhysicsWorld@ world, iLuxEntity@ owner)",nativeWeaponRestorePending);
    bind("bool VR_RestoreWeaponCarrierShapes(uint64 epoch, iPhysicsWorld@ world, iLuxEntity@ owner)",restoreNativeWeaponCarrierShapes);
    bind("bool VR_WeaponImpactPair(uint64 epoch, const tID &in owner, const tID &in body, const tID &in other, uint kind)",nativeWeaponImpactPair);
    bind("bool VR_InspectShotgunCarrier(uint64 epoch, const tID &in owner, bool active)",inspectNativeShotgunCarrier);
    bind("bool VR_DriveShotgunCarrierBone(uint64 epoch, const tID &in owner, uint part, const cMatrixf &in local)",driveNativeShotgunCarrierBone);
    bind("bool VR_ShotgunCarrierBoneAtPose(uint64 epoch, const tID &in owner, uint part, const cMatrixf &in local)",nativeShotgunCarrierBoneAtPose);
    bind("bool VR_ReadShotgunCarrierPose(uint64 epoch, const tID &in owner, cMatrixf &out pose)",readNativeShotgunCarrierPose);
    bind("uint VR_ShotgunCarrierHand(uint64 epoch, const tID &in owner)",nativeShotgunCarrierHand);
    bind("bool VR_ReadShotgunPumpPosition(uint64 epoch, const tID &in owner, float &out progress)",readNativeShotgunPumpPosition);
    bind("bool VR_RevolverBalance(uint64 epoch, const tID &in owner, bool permitted)",updateRevolverBalancePermission);
    bind("uint VR_ShotgunForeEndMode(uint64 epoch, const tID &in owner, bool permitted)",shotgunForeEndMode);
    bind("uint64 VR_BeginShotgunAux(uint64 epoch, const tID &in owner, bool weights, bool layers)",beginNativeShotgunAux);
    bind("bool VR_AddShotgunAux(uint64 epoch, const tID &in owner, uint64 token, uint clip, float time, float weight, bool loop)",addNativeShotgunAux);
    bind("bool VR_CommitShotgunAux(uint64 epoch, const tID &in owner, uint64 token)",commitNativeShotgunAux);
    bind("bool VR_InspectRevolverCarrier(uint64 epoch, const tID &in owner, bool active)",inspectNativeRevolverCarrier);
    bind("uint VR_RevolverCarrierHand(uint64 epoch, const tID &in owner)",nativeRevolverCarrierHand);
    bind("uint64 VR_BeginWeaponPickup(uint64 intent)",beginNativeWeaponPickup);
    bind("uint64 VR_GunRestoreSerial326()",nativeGunRestoreSerial326);
    bind("bool VR_GunRestoreReady325()",gunRestoreReady325);
    bind("uint64 VR_ArmGunRestore325(uint64 epoch, uint side, uint kind, const tID &in source)",armGunRestore325);
    bind("int VR_GunRestoreStatus325(uint64 token)",gunRestoreStatus325);
    bind("void VR_FinishGunRestore325(uint64 token)",finishGunRestore325);
    bind("uint64 VR_BeginRestoredWeaponDraw325(uint64 token, uint64 epoch, uint side, uint kind, const tID &in source, cMatrixf &out placement)",beginRestoredWeaponDraw325);
    bind("uint64 VR_BeginWeaponDraw(uint64 epoch, uint side, uint kind, const tID &in source, cMatrixf &out placement)",beginNativeWeaponDraw);
    bind("bool VR_BindWeaponPickupCarrier(uint64 token, const tID &in owner)",bindNativeWeaponPickupCarrier);
    bind("bool VR_ParkWeaponDraw(uint64 token, const tID &in owner)",parkNativeWeaponDraw);
    bind("bool VR_ParkWeaponRecovery(uint64 token, const tID &in owner)",parkNativeWeaponRecovery);
    bind("int VR_ResumeWeaponRecovery(uint64 token, const tID &in owner)",resumeNativeWeaponRecovery);
    bind("int VR_ResumeWeaponDraw(uint64 token, const tID &in source, const tID &in owner)",resumeNativeWeaponDraw);
    bind("bool VR_AuthorizeWeaponRecovery(uint64 token, const tID &in owner)",authorizeNativeWeaponRecovery);
    bind("bool VR_CompleteWeaponPickup(uint64 token, const tID &in owner)",completeNativeWeaponPickup);
    bind("uint64 VR_CommitWeaponPickup(uint64 token, const tID &in source, const tID &in owner)",commitNativeWeaponPickup);
    bind("void VR_FinishWeaponPickup(uint64 token)",finishNativeWeaponPickup);
    bind("bool VR_DriveRevolverCarrierCylinder(uint64 epoch, const tID &in owner, const cMatrixf &in cylinder, const cMatrixf &in release)",driveNativeRevolverCarrierCylinder);
    bind("bool VR_DriveRevolverCarrierBone(uint64 epoch, const tID &in owner, uint part, const cMatrixf &in local)",driveNativeRevolverCarrierBone);
    bind("uint64 VR_BeginRevolverAux(uint64 epoch, const tID &in owner, bool weights, bool layers)",beginNativeRevolverAux);
    bind("bool VR_AddRevolverAux(uint64 epoch, const tID &in owner, uint64 token, uint clip, float time, float weight, bool loop)",addNativeRevolverAux);
    bind("bool VR_CommitRevolverAux(uint64 epoch, const tID &in owner, uint64 token)",commitNativeRevolverAux);
    bind("bool VR_RevolverCarrierCylinderAtPose(uint64 epoch, const tID &in owner, const cMatrixf &in cylinder, const cMatrixf &in release)",nativeRevolverCarrierCylinderAtPose);
    bind("uint64 VR_ReadWeaponRelease(uint64 epoch, const tID &in owner, uint &out side)",readNativeWeaponRelease);
    bind("bool VR_ConsumeWeaponRelease(uint64 epoch, const tID &in owner, uint64 receipt)",consumeNativeWeaponRelease);
    bind("bool VR_ReadRevolverCarrierPose(uint64 epoch, const tID &in owner, cMatrixf &out pose)",readNativeRevolverCarrierPose);
    bind("bool VR_ReadRevolverChamber(uint64 epoch, const tID &in owner, uint chamber, cMatrixf &out pose)",readNativeRevolverChamber);
    bind("bool VR_RoundPhysicsAvailable()",nativeRoundPhysicsAvailable);
    bind("bool VR_NativeRoundSaveProbe()",nativeRoundSaveProbeEnabled);
    bind("uint VR_AmmoSupplyAction(uint64 epoch, bool eligible, bool holding)",ammoHipAction);
    bind("uint VR_AmmoSupplyActionForHand(uint64 epoch, uint side, bool eligible, bool holding)",ammoSupplyActionForHand);
    bind("uint64 VR_BeginRoundSourcePose(uint64 epoch, uint side)",beginRoundSourcePose);
    bind("bool VR_BeginRoundSourceCreation(uint64 epoch, uint side, uint64 source, uint64 reservation, uint kind, const tString &in name)",beginRoundSourceCreation);
    bind("bool VR_RoundConstructionPending(uint64 epoch, iPhysicsWorld@ world, const tString &in name, const tString &in file)",roundConstructionPending);
    bind("bool VR_EndRoundSourceCreation(uint64 epoch, uint64 source)",endRoundSourceCreation);
    bind("bool VR_BindRoundSourcePose(uint64 epoch, uint side, uint64 source, uint64 reservation, uint kind, const tID &in actor, const tID &in body)",bindRoundSourcePose);
    bind("uint VR_RoundSourcePosePhase(uint64 epoch, uint side, uint64 source)",roundSourcePosePhase);
    bind("bool VR_PendingRoundSourceActor(uint64 epoch, const tID &in owner, const tID &in body)",pendingRoundSourceActor);
    bind("bool VR_CancelRoundSourcePose(uint64 epoch, uint side, uint64 source)",cancelRoundSourcePose);
    bind("bool VR_RoundSourcePlacement(uint64 epoch, uint side, uint64 source, uint kind, cMatrixf &out pose)",roundSourcePlacement);
    bind("uint64 VR_AcquireRoundSourceActor(uint64 epoch, uint side, uint64 source, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",acquireRoundSourceActor);
    bind("uint64 VR_PrepareRoundSourceResource(uint64 epoch, uint side, uint64 source, uint64 held, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",prepareRoundSourceResource100);
    bind("bool VR_CommitPreparedRoundResource(uint64 epoch, uint64 permit)",commitPreparedNativeRoundResource100);
    bind("bool VR_RefreshRoundResource(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner, const tID &in ownerID, const tID &in bodyID)",refreshRoundResource112);
    bind("uint64 VR_BeginRoundEjection(uint64 epoch, uint kind, bool spent, const tID &in weapon, iPhysicsWorld@ world, const tString &in name, const cMatrixf &in weaponPose, const cMatrixf &in socket, const cVector3f &in kick)",beginRoundEjection113);
    bind("bool VR_RoundEjectionConstructionPending(uint64 epoch, iPhysicsWorld@ world, const tString &in name, const tString &in file)",roundEjectionConstruction113);
    bind("uint64 VR_PrepareRoundEjection(uint64 epoch, uint64 token, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner, const tID &in ownerID, const tID &in bodyID)",prepareRoundEjection113);
    bind("bool VR_CapturedRoundEjectionMotion(uint64 epoch, uint64 token, const cVector3f &in centre, cVector3f &out velocity, cVector3f &out omega)",ejectionMotion113);
    bind("bool VR_CommitRoundEjection(uint64 epoch, uint64 token, uint64 permit, const tID &in weapon, const tID &in actor, const tID &in body)",commitRoundEjection113);
    bind("bool VR_CancelRoundEjection(uint64 epoch, uint64 token)",cancelRoundEjection113);
    bind("bool VR_ConsumeRoundResource(uint64 epoch, uint side, uint64 held, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner, const tID &in ownerID, const tID &in bodyID, bool commit)",consumeRound113);
    bind("int VR_ProgressRecoveredRoundGrip(uint64 epoch, uint side, uint64 body, const tID &in owner, uint kind)",progressRecoveredRoundGrip);
    bind("int VR_ProgressWeaponGrip(uint64 epoch, uint side, uint64 body, const tID &in owner, uint kind)",progressWeaponGrip);
    bind("bool VR_RoundRecoveryProbe()",roundRecoveryProbeEnabled);
    bind("bool VR_RoundRecoveryProbePlacement(uint64 epoch, uint kind, uint axis, float angle, const cMatrixf &in root, cMatrixf &out model)",roundRecoveryProbePlacement);
    bind("int VR_ProbeRoundRecovery(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner, const cMatrixf &in root, const cMatrixf &in initialModel, uint kind, uint fit, uint initialFlags)",probeNativeRoundRecovery);
    bind("int VR_ProbeRoundRecoveryFlags(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",probeNativeRoundRecoveryFlags);
    bind("bool VR_SetHandTool(uint64 epoch, uint side, uint kind)",setHandTool);
    bind("bool VR_ReleaseHandTool(uint64 epoch, uint side, uint kind)",releaseHandTool);   // R88ad ladder rail
    bind("uint64 VR_LanternPose(uint64 epoch, cMatrixf &out pose)",lanternPose);
    bind("uint64 VR_ThrowablePose(uint64 epoch, uint kind, cMatrixf &out pose)",throwablePose);
    bind("uint64 VR_FuelPose(uint64 epoch, uint kind, cMatrixf &out pose)",fuelPose);
    bind("uint64 VR_FireItemPose(uint64 epoch, uint side, uint tool, cMatrixf &out pose)",fireItemPose);
    bind("bool VR_HandRootForItem(uint64 epoch, uint side, uint tool, const cMatrixf &in item, cMatrixf &out root)",handRootForItem);
    bind("bool VR_PrivateFireRootProbe(uint64 epoch, uint side, uint tool, float &out degrees, uint &out route, float &out distance)",privateFireRootProbe);
    bind("bool VR_FuelSupport(uint64 epoch, uint kind, bool active)",fuelSupportGrip);
    bind("uint64 VR_PuzzleItemPose(uint64 epoch, uint side, uint kind, cMatrixf &out pose)",puzzleItemPose);
    bind("uint64 VR_PuzzleItemPoseController(uint64 epoch, uint side, uint kind, cMatrixf &out pose)",puzzleItemPoseController);
    bind("uint64 VR_PocketWatchPose(uint64 epoch, cMatrixf &out pose)",pocketWatchPose);
    bind("bool VR_SetLanternSide(uint64 epoch, uint side)",setLanternSide);
    bind("uint VR_LanternSide(uint64 epoch)",lanternSide);
    bind("bool VR_SetItemSide(uint64 epoch, uint side)",setItemSide);
    bind("uint VR_ItemSide(uint64 epoch)",itemSide);
    bind("bool VR_HandPointProbe(uint64 epoch, uint side, int finger, cVector3f &out point)",handPointProbe);
    bind("uint VR_BodySlotAction(uint64 epoch, uint index, uint side, bool holding, bool occupied, bool handFree)",bodySlotAction);
    bind("uint VR_BodySlotReadyProbe(uint index, uint side)",bodySlotReadyProbe);
    bind("uint VR_BodySlotDiagnostic(uint index, uint side, float &out distance, cVector3f &out palm)",bodySlotDiagnostic);
    bind("bool VR_HandToolProbe(uint64 epoch, uint side, uint &out tool, bool &out warming)",handToolProbe);
    bind("uint64 VR_HealthPose(uint64 epoch, uint kind, cMatrixf &out pose)",healthPose);
    bind("uint64 VR_HealthPartPose(uint64 epoch, uint part, cMatrixf &out pose)",healthPartPose);
    bind("float VR_HealthPartFrozenTime(uint part)",healthPartFrozenTime);
    bind("uint64 VR_CutterPose(uint64 epoch, uint side, uint role, cMatrixf &out pose)",cutterPose);
    bind("uint64 VR_HandModelFrame(uint64 epoch, uint side, cMatrixf &out model)",handModelFrame);
    bind("bool VR_HandPalmFrame(uint side, cMatrixf &out palm)",handPalmFrame);
    bind("void VR_ClearHandDisplayRootOnMesh(uint64 epoch, uint side, const tID &in mesh)",clearHandDisplayRootOnMesh);
    bind("bool VR_HandDisplayRoot(uint64 epoch, uint side, const cMatrixf &in root)",handDisplayRoot);
    bind("bool VR_HandDisplayRootOnHeld(uint64 epoch, uint side, const cMatrixf &in root)",handDisplayRootOnHeld);
    bind("bool VR_HandDisplayRootOnMesh(uint64 epoch, uint side, const tID &in mesh, const cMatrixf &in root)",handDisplayRootOnMesh);
    bind("bool VR_HeldTargetOverride(uint64 epoch, uint side, const tID &in owner, const cMatrixf &in bodyPose)",heldTargetOverride);
    bind("bool VR_HandDisplayOffset(uint64 epoch, uint side, const cMatrixf &in offset)",handDisplayOffset);
    bind("bool VR_HealthLidHandRoot(uint64 epoch, const cMatrixf &in lid, cMatrixf &out root)",healthLidHandRoot);
    bind("bool VR_MechGrip(uint64 epoch, uint side, int pose, const cVector3f &in centre, const cVector3f &in axis, const cVector3f &in outward, const cVector3f &in span, int flags)",mechanismGrip);
    bind("bool VR_CarriedThrowableGrip(uint64 epoch, uint side, uint64 ticket, bool gas, const cMatrixf &in pickupLocal)",setCarriedThrowableGrip);
    // R88 second-hand authored grips (carried_item_grip.h rows).
    bind("bool VR_CarriedItemGrip(uint64 epoch, uint side, uint64 ticket, uint item, uint submeshCount, const cMatrixf &in pickupLocal)",setCarriedItemGrip);
    bind("bool VR_HealthTinContact(uint64 epoch, const tID &in source, const cMatrixf &in pose, bool enabled)",healthTinContact);
    bind("bool VR_HealthTinContactLid(uint64 epoch, const tID &in source, const cMatrixf &in pose, bool enabled, bool lidOn)",healthTinContactLid);
    bind("uint64 VR_PrepareHealthLid(uint64 epoch, const tID &in source, bool eligible, const cMatrixf &in pose, float progress)",prepareHealthLid);
    bind("uint VR_HealthLidVisualFrame(uint64 epoch, const tID &in source, cMatrixf &out local)",healthLidVisualFrame);
    bind("uint VR_HealthLidAction(uint64 epoch, const tID &in source, bool eligible, const cMatrixf &in pose, float progress, uint64 grant, bool permitted, float &out updated)",healthLidAction);
    bind("bool VR_HealthLidProbeInput(float pinch, const cVector3f &in point)",healthLidProbeInput);
    bind("void VR_ClearHealthContact()",clearNativeHealthContact);
    bind("uint VR_HealthLidDiag(float &out distance, float &out pinch)",readHealthLidDiag);
    bind("uint VR_PinDiag(float &out distance, float &out squeeze)",readPinDiag);
    bind("bool VR_GrenadeRingProbe(uint64 epoch, const cMatrixf &in parent, uint kind, cVector3f &out centre, cVector3f &out axis, cVector3f &out hook)",grenadeRingProbe);
    bind("bool VR_FuelPourAction(uint64 epoch, const tID &in source, const tID &in target, bool permitted, const cVector3f &in spout, const cVector3f &in outward, const cVector3f &in mouth, const cVector3f &in up, float radius, float &out progress)",fuelPourAction);
    bind("bool VR_ConsumeFuelGrant(uint64 epoch, const tID &in source, const tID &in target)",consumeFuelGrant);
    bind("void VR_ClearFuelPour()",clearFuelPour);
    bind("void VR_ResetFuelProbeInput()",resetFuelProbeInput);
    bind("bool VR_FuelVisualEnabled()",fuelVisualEnabled);
    bind("bool VR_RequestFuelImage(uint kind)",requestFuelImage);
    bind("bool VR_RequestShellLoadingImage(uint stage, const cMatrixf &in mouth)",requestShellLoadingImage);
    bind("bool VR_ManualFuelEnabled()",manualGrenadesEnabled);
    bind("bool VR_FuelProbeEnabled()",fuelProbeEnabled);
    bind("bool VR_FuelProbePose(uint kind, const cMatrixf &in item, bool store)",fuelProbePose);
    bind("bool VR_GrenadePinPose(uint64 epoch, uint clip, float time, cMatrixf &out pin, cMatrixf &out ring)",grenadePinPose);
    bind("bool VR_GasGrenadePinPose(uint64 epoch, uint clip, float time, cMatrixf &out pin, cMatrixf &out ring)",gasGrenadePinPose);
    bind("bool VR_FlareBonePose(uint64 epoch, uint clip, float time, uint bone, cMatrixf &out pose)",flareBonePose);
    bind("uint VR_FlarePullAction(uint64 epoch, const tID &in owner, bool eligible, const cMatrixf &in placement, float progress, float &out updated)",flarePullAction);
    bind("uint64 VR_TransferFlareBody(uint64 epoch, const tID &in source, bool permitted, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",transferFlareBody);
    bind("int VR_ProbeInventoryHandoff(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",probeNativeInventoryHandoff);
    bind("bool VR_FlareProgressBonePose(uint64 epoch, float progress, uint bone, cMatrixf &out pose)",flareProgressBonePose);
    bind("bool VR_GrenadePinProgressPose(uint64 epoch, float progress, cMatrixf &out pin, cMatrixf &out ring)",grenadePinProgressPose);
    bind("bool VR_GasGrenadePinProgressPose(uint64 epoch, float progress, cMatrixf &out pin, cMatrixf &out ring)",gasGrenadePinProgressPose);
    bind("bool VR_GrenadeDetachedFrame(uint64 epoch, const cMatrixf &in parent, cMatrixf &out pose)",grenadeDetachedFrame);
    bind("bool VR_GasGrenadeDetachedFrame(uint64 epoch, const cMatrixf &in parent, cMatrixf &out pose)",gasGrenadeDetachedFrame);
    bind("bool VR_FlareDetachedFrame(uint64 epoch, const cMatrixf &in parent, cMatrixf &out pose)",flareDetachedFrame);
    bind("uint64 VR_FlareCordHandFrame(uint64 epoch, cMatrixf &out pose)",flareCordHandFrame);
    bind("uint64 VR_PinHandFrame(uint64 epoch, cMatrixf &out pose)",pinHandFrame);
    bind("uint64 VR_PinReleaseFrame(uint64 epoch, const cMatrixf &in relative, cMatrixf &out pose)",pinReleaseFrame);
    bind("uint64 VR_FlareCordReleaseFrame(uint64 epoch, const cMatrixf &in relative, cMatrixf &out pose)",flareCordReleaseFrame);
    bind("bool VR_PinReleaseMotion(uint64 epoch, uint64 frame, const cVector3f &in point, cVector3f &out velocity, cVector3f &out angular)",pinReleaseMotion);
    bind("uint VR_GrenadePinAction(uint64 epoch, const tID &in owner, bool eligible, const cMatrixf &in parent, float progress, float &out updated)",grenadePinAction);
    bind("uint VR_GasGrenadePinAction(uint64 epoch, const tID &in owner, bool eligible, const cMatrixf &in parent, float progress, float &out updated)",gasGrenadePinAction);
    bind("bool VR_PinInputPoint(float pinch, const cVector3f &in point)",pinInputPoint);
    bind("bool VR_PinInputMotion(const cVector3f &in velocity, const cVector3f &in angular)",pinInputMotion);
    bind("bool VR_PinInputTrackingLoss()",pinInputTrackingLoss);
    bind("bool VR_WeaponFireProbe(cLuxPlayer@ player, const cMatrixf &in grip, int action, bool tracked)",weaponFireProbe);
    bind("bool VR_ManualGrenadesEnabled()",manualGrenadesEnabled);
    bind("bool VR_GrenadeDispatchProbe(bool active)",grenadeDispatchProbe);
    bind("bool VR_GrenadeFuseProbe()",grenadeFuseProbe);
    bind("uint64 VR_ThrowableRelease(uint64 epoch, const tID &in owner, bool eligible, bool ready)",throwableRelease);
    bind("bool VR_ThrowableUnreadyRelease(uint64 epoch)",throwableUnreadyRelease);
    bind("bool VR_ThrowableMotion(uint64 epoch, uint64 frame, const cVector3f &in point, cVector3f &out velocity, cVector3f &out angular)",throwableMotion);
    bind("bool VR_PrivateGunHandOverGap(uint64 epoch, uint side, uint kind, cVector3f &out gap)",privateGunHandOverGap);
    bind("bool VR_PrivateControllerReadable(uint64 epoch, uint side, float &out squeeze)",privateControllerReadable);
    bind("bool VR_PrivateWeaponGripState(uint64 epoch, uint side, uint &out phase, uint &out flags)",privateWeaponGripState);
    bind("bool VR_PrivateWeaponAligningDisplay(uint64 epoch, uint side, cVector3f &out root, bool &out aligning)",privateWeaponAligningDisplay);
    bind("uint VR_PrivateHapticCount(uint side, uint cue)",privateHapticCount);
    bind("bool VR_PrivateZoneBuzz(uint side, uint route)",privateZoneBuzz);
    bind("bool VR_PrivateGunHandleGap(uint64 epoch, uint side, uint kind, cVector3f &out gap)",privateGunHandleGap);
    bind("bool VR_PrivateGunHandleGapAt(uint64 epoch, uint side, uint kind, const cMatrixf &in frame, cVector3f &out gap)",privateGunHandleGapAt);
    bind("bool VR_PrivateGunSupportGap(uint64 epoch, uint side, cVector3f &out gap)",privateGunSupportGap);
    bind("bool VR_PrivateGunSupportFrame(uint64 epoch, uint side, cMatrixf &out frame)",privateGunSupportFrame);
    bind("bool VR_HandThrowableMotion(uint64 epoch, uint side, uint64 frame, const cVector3f &in point, cVector3f &out velocity, cVector3f &out angular)",handThrowableMotion);
    bind("bool VR_ThrowReleaseExclude(uint64 epoch, uint side, iPhysicsBody@ body)",throwReleaseExclude);
    bind("bool VR_ReleaseCountsAsThrow(const cVector3f &in velocity)",releaseCountsAsThrowQuery);
    bind("bool VR_ExcludeSpawnFromPlayerCapsule(uint64 epoch, iPhysicsBody@ body)",excludeSpawnPlayerCapsule);
    bind("uint64 VR_FlareReleaseEvent(uint64 epoch, const tID &in entity, uint &out side)",flareReleaseEvent);
    bind("uint VR_ShoulderAction(uint64 epoch, uint side, const tID &in id, bool holding, bool depositAllowed, bool drawAllowed)",shoulderAction);
    bind("uint VR_GunHolsterAction(uint64 epoch, uint side, uint kind, const tID &in id, bool holding, bool depositAllowed, bool drawAllowed)",gunHolsterAction);
    bind("bool VR_GunHolsterDepositReady(uint64 epoch, uint side, uint kind)",gunHolsterDepositReady);
    bind("bool VR_HolsterGuideEyeClear(uint64 epoch, const cMatrixf &in model, const cVector3f &in lo, const cVector3f &in hi)",holsterGuideEyesClear);
    bind("bool VR_AdoptRoundShoulder(uint64 epoch, uint side, const tID &in owner)",adoptRoundShoulder);
    bind("uint VR_RoundShoulderAction(uint64 epoch, uint side, uint64 held, const tID &in owner, bool permitted, const cMatrixf &in actualRound)",roundShoulderAction);
    bind("bool VR_RoundModelFrame(uint kind, const cMatrixf &in body, cMatrixf &out model)",roundModelFrame);
    bind("bool VR_WorldRoundCandidate397(uint64 epoch, iPhysicsWorld@ world, uint index, tID &out owner, tID &out body, cMatrixf &out model)",worldRoundCandidate397);
    bind("bool VR_WorldRoundSeated397(const cMatrixf &in round, const cMatrixf &in target, uint chamber)",worldRoundSeated397);
    bind("uint64 VR_LooseBoreGuideStep(uint64 epoch, iPhysicsWorld@ world, const tID &in gun, const tID &in actor, const cMatrixf &in round, const cMatrixf &in socket, uint chamber, uint64 last, bool same, float &out dt)",looseBoreGuideStep);
    bind("bool VR_ConsumeWorldRound397(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner, const tID &in ownerID, const tID &in bodyID, bool commit)",consumeWorldRound397);
    bind("bool VR_RoundBodyFrame211(uint kind, const cMatrixf &in model, cMatrixf &out body)",roundBodyFrame211);
    bind("bool VR_ShoulderInputSample(float squeeze, bool near)",shoulderInputSample);
    bind("bool VR_GunHolsterInputSample(uint kind, float squeeze, bool near)",gunHolsterInputSample);
    bind("uint VR_UpdateLanternCord(uint64 epoch, const tID &in owner, bool eligible, const cMatrixf &in lantern, const cMatrixf &in parent)",updateLanternCord);
    bind("bool VR_LanternCordBone(uint64 epoch, const tID &in owner, uint index, cMatrixf &out local)",lanternCordBone);
    // R23 sticky holding: an equipped non-throwable item keeps its hand closed.
    bind("bool VR_PublishStickyHold(uint64 epoch, uint side, const tString &in owner)",publishStickyHold);
    bind("bool VR_PublishStickyHoldKept(uint64 epoch, uint side, const tString &in owner)",publishStickyHoldKept);
    bind("bool VR_StickyHolding(uint64 epoch, uint side)",stickyHolding);
    bind("bool VR_StickyNativeFixture(bool enabled)",stickyNativeFixture);
    bind("bool VR_SetPhysicalSourceHeadLook(uint64 epoch, const cVector3f &in direction)",setPrivateSourceHeadLook);
    bind("bool VR_PrivateStereoStageOffset(uint64 epoch, const cVector3f &in offset)",setPrivateStereoStageOffset);
    bind("bool VR_RoundInsertion(uint64 epoch, uint64 ticket, uint kind, uint chamber, bool eligible, const cMatrixf &in target)",roundInsertionReady);
    bind("bool VR_RoundInsertionBeginTravel(uint64 epoch, const cMatrixf &in target)",roundInsertionBeginTravel);
    bind("bool VR_LatchDisplay(uint64 epoch, uint anchor, const tID &in mesh)",latchDisplay);
    bind("bool VR_SkinProbeConfigure(uint64 epoch, const tID &in mesh, const tString &in tip, const tString &in farBone, const tString &in spool)",skinProbeConfigure);
    bind("bool VR_SkinProbeConfigurePoint(uint64 epoch, const tID &in mesh, const tString &in tip, const tString &in farBone, const tString &in spool, const cVector3f &in local)",skinProbeConfigurePoint);
    bind("float VR_SkinProbeValue(uint64 epoch, uint field)",skinProbeValue);
    bind("bool VR_SkinProbeReset(uint64 epoch)",skinProbeReset);
    bind("bool VR_CarriedDisplayProbe(uint64 epoch, uint side, bool reset, float &out item, float &out hand, uint &out measured)",carriedDisplayProbe);
    bind("bool VR_ItemGripFingerProbe(uint64 epoch, uint side, bool reset, uint &out renders, uint &out curlRenders, float &out maxDiff)",itemGripFingerProbe);
    bind("bool VR_PumpPresentProbe(uint64 epoch, bool reset, uint &out renders, float &out handOnSlide, float &out slideTravel)",pumpPresentProbe);
    bind("bool VR_HandPresentProbe(uint64 epoch, uint side, bool reset, uint &out renders, uint &out hidden, uint &out bodies, float &out jump, float &out offset)",handPresentProbe);
    bind("bool VR_ShotgunDrawnProbe(uint64 epoch, bool reset, uint &out renders, float &out spread, float &out along, float &out frame)",shotgunDrawnProbe);
    bind("bool VR_DrawnHandRootProbe(uint64 epoch, uint side, cMatrixf &out root)",drawnHandRootProbe);
    bind("bool VR_HeldDrawnProbe(uint64 epoch, uint side, bool reset, float &out item, float &out hand, uint &out measured)",heldDrawnProbe);
    // R37 U0 (test harness): per-render trace and the requested render cadence.
    bind("bool VR_RenderTraceMesh(uint64 epoch, uint side, const tID &in mesh, const cVector3f &in point)",renderTraceMesh);
    bind("bool VR_PrivateChairCapture(uint64 epoch, uint phase, const tID &in mesh)",requestPrivateChairCapture);
    bind("bool VR_RenderTraceConfigure(uint64 epoch, uint side, const cVector3f &in itemLocal, uint reference)",renderTraceConfigure);
    bind("bool VR_MirrorBonesConfigure(uint64 epoch, uint side)",mirrorBonesConfigure);
    bind("float VR_MirrorBonesValue(uint64 epoch, uint tool, uint field)",mirrorBonesValue);
    bind("bool VR_MirrorBonesReset(uint64 epoch)",mirrorBonesReset);
    bind("float VR_RenderTraceValue(uint64 epoch, uint side, uint field)",renderTraceValue);
    bind("bool VR_RenderTraceReset(uint64 epoch, uint side)",renderTraceReset);
    bind("uint VR_PauseGunResume(uint64 epoch, uint kind)",pauseGunResumeSide);
    bind("void VR_FinishPauseGunResume(uint64 epoch, uint kind)",finishPauseGunResume);
    bind("bool VR_CheckHealthGunResume(uint64 epoch, uint side, uint kind, bool resume)",checkHealthGunResume);
    bind("bool VR_RenderedHeadProbe(uint64 epoch, cVector3f &out position)",renderedHeadProbe);
    bind("float VR_IndexProbeValue(uint64 epoch, uint side, uint field)",indexProbeValue);
    bind("bool VR_IndexProbeReset(uint64 epoch, uint side)",indexProbeReset);
    bind("uint VR_PrivateRenderCadence()",privateRenderCadenceProbe);
    bind("bool VR_PrivateRevolverSprint(uint64 epoch, int update, bool running)",markRevolverSprintProbe);
    bind("bool VR_PrivateMovingShotStereoReady(uint64 epoch)",privateMovingShotStereoReady);
    // R37 U1 render coherence: per-render placement of gun-attached displays, the reticle and
    // grip zones; read-only fixture probes.
    bind("bool VR_LatchHeldHandDisplay(uint64 epoch, uint side, const tID &in mesh)",latchHeldHandDisplay);
    bind("bool VR_LatchHeldDisplay(uint64 epoch, uint kind, const tID &in mesh)",latchHeldDisplay);
    bind("bool VR_LatchHeldBoneDisplay(uint64 epoch, uint kind, const tID &in mesh, const tID &in gunMesh, const tString &in bone)",latchHeldBoneDisplay);
    bind("bool VR_AimReticleRender(uint64 epoch, uint kind, cBillboard@ reticle, const cVector3f &in point)",aimReticleRender);
    bind("bool VR_AimReticleHold(uint64 epoch, uint kind, float step = 0.016666667)",aimReticleHoldForStep);
    bind("void VR_AimReticleClear(uint64 epoch, uint reason)",aimReticleClear);
    bind("uint VR_AimReticleProbe(uint64 epoch, uint field)",aimReticleProbe);
    bind("void VR_PublishGripZoneOn(const tString &in key, const cVector3f &in centre, float radius, uint hand)",publishGripZoneOn);
    bind("void VR_PublishGripZoneHead(const tString &in key, const cVector3f &in centre, const cVector3f &in headLocal, float radius)",publishGripZoneHead);
    bind("bool VR_GripZoneMesh(uint64 epoch, uint slot, const tID &in mesh, uint zone, float unit)",gripZoneMesh);
    bind("bool VR_GripZoneMeshFor(uint64 epoch, const tString &in key, uint part, tID &out mesh)",gripZoneMeshFor);
    bind("bool VR_DrawnPairConfigure(uint64 epoch, uint slot, const tID &in subject, bool reticle, const tID &in reference, uint mode, const cVector3f &in origin, const cVector3f &in axis, uint hand)",drawnPairConfigure);
    bind("float VR_DrawnPairValue(uint64 epoch, uint slot, uint field)",drawnPairValue);
    bind("bool VR_DrawnPairReset(uint64 epoch, uint slot)",drawnPairReset);
    // R37 U4: bone frames, local axis, subject point/axis for the drawn pair probe; per-handle zones.
    bind("bool VR_DrawnPairLocal(uint64 epoch, uint slot, const tString &in subjectBone, const tString &in referenceBone, bool axisLocal, const cVector3f &in refOrigin, const cVector3f &in refAxis, const cVector3f &in subjectPoint, const cVector3f &in subjectAxis)",drawnPairLocal);
    bind("bool VR_InsertionProbeConfigure(uint64 epoch, uint gunSide, uint roundSide, uint kind, const tID &in gunMesh, const tString &in bone)",insertionProbeConfigure);
    bind("bool VR_InsertionProbeAxis(uint64 epoch, const cVector3f &in origin, const cVector3f &in dir, const cVector3f &in holeFaces)",insertionProbeAxis);
    bind("bool VR_InsertionProbeShape(uint64 epoch, const cVector3f &in cylCentre, const cVector3f &in cylAxis, float cylOuter, const cVector3f &in roundOrigin, const cVector3f &in roundAxis)",insertionProbeShape);
    bind("bool VR_InsertionProbeSample(uint64 epoch, float s, float r)",insertionProbeSample);
    bind("float VR_InsertionProbeValue(uint64 epoch, uint field)",insertionProbeValue);
    bind("bool VR_InsertionProbeReset(uint64 epoch)",insertionProbeReset);
    bind("void VR_PublishGripZonePartOn(const tString &in key, const cVector3f &in centre, float radius, uint hand, uint part)",publishGripZonePartOn);
    bind("bool VR_AimPairConfigure(uint64 epoch, const tID &in gun, uint primary, uint support)",aimPairConfigure);
    bind("float VR_AimPairValue(uint64 epoch, uint field)",aimPairValue);
    bind("bool VR_AimPairReset(uint64 epoch)",aimPairReset);
    bind("bool VR_InsideProbeConfigure(uint64 epoch, iPhysicsBody@ body)",insideProbeConfigure);
    bind("bool VR_InsideProbeBox(uint64 epoch, const cVector3f &in centre, const cVector3f &in half, const cVector3f &in x, const cVector3f &in y)",insideProbeBox);
    bind("float VR_InsideProbeValue(uint64 epoch, uint side, uint field, bool reset)",insideProbeValue);
    bind("bool VR_PrivateAuthoredPinchPoint(uint64 epoch, uint side, int pose, cVector3f &out point)",privateAuthoredPinchPoint);
    bind("uint VR_RoundInsertionTravel(uint64 epoch, uint64 ticket, const cMatrixf &in target, float &out depth)",roundInsertionTravel);
    bind("float VR_RoundInsertionTravelDepth()",roundInsertionTravelDepth);
    bind("void VR_RoundInsertionEndTravel(uint64 epoch, bool committed)",roundInsertionEndTravel);
    bind("bool VR_CylinderOpen(const cMatrixf &in local)",cylinderOpen);
    bind("bool VR_ShotgunLoadingPose(cMatrixf &out local)",shotgunLoadingPose);
    bind("bool VR_ShotgunLoadingFlap164(uint64 epoch, iPhysicsWorld@ world, const tID &in gun, bool permitted, float current, float &out next)",shotgunLoadingFlap164);
    bind("bool VR_ShotgunLinkedCheckPose(uint part, cMatrixf &out local)",shotgunLinkedCheckPose);
    bind("float VR_ShotgunCheckProgress()",shotgunCheckProgress);
    bind("void VR_AmmoInspection(uint64 epoch, uint side, const tID &in mesh, bool shotgun, int loaded, int reserve)",ammoInspection);
    bind("bool VR_ShotgunHammerPose(float progress, cMatrixf &out local)",shotgunHammerLocal);
    bind("float VR_ShotgunHammerTravel()",shotgunHammerTravel);
    bind("bool VR_ShotgunReceiverPose(uint part, float progress, cMatrixf &out local)",shotgunReceiverLocal);
    bind("bool VR_ShotgunReturnPose(uint part, float progress, cMatrixf &out local)",shotgunReturnLocal);
    bind("bool VR_RevolverPose(bool closing, float progress, float angle, cMatrixf &out cylinder, cMatrixf &out release)",revolverPose);
    bind("float VR_RevolverDuration(bool closing)",revolverDuration);
    bind("uint VR_CylinderAction(uint64 epoch, const tID &in owner, bool open, bool moving, bool leftFree, const cMatrixf &in weapon, const cMatrixf &in release, const cMatrixf &in cylinder, bool permitted)",cylinderAction);
    bind("bool VR_CylinderContact167(uint64 epoch, const tID &in gun, const cMatrixf &in parent, const cMatrixf &in frame, bool active)",cylinderContact167);
    bind("int VR_CylinderTurn(uint64 epoch, const tID &in gun, bool eligible, const cMatrixf &in weapon, const cMatrixf &in cylinder, float &out partial, uint &out audio)",cylinderTurnInput);
    bind("bool VR_CylinderTurnReady(uint64 epoch, const tID &in gun)",cylinderTurnReady);
    bind("bool VR_CylinderTravel167(uint64 epoch, const tID &in gun, bool closing, float current, float wanted, float angle, const cMatrixf &in parent, float &out accepted)",cylinderTravel167);
    bind("bool VR_ShotgunPumpPose(float position, cMatrixf &out local)",shotgunPumpLocal);
    bind("bool VR_ShotgunEjectPose(float progress, cMatrixf &out local, cVector3f &out kick)",shotgunEjectLocal);
    bind("bool VR_ShotgunPumpHeld(uint64 epoch, const tID &in owner)",shotgunPumpHeld);
    bind("bool VR_ShotgunPumpSample(uint64 epoch, const tID &in owner, bool eligible, const cMatrixf &in weapon, const cMatrixf &in parent, float current, float &out position)",shotgunPumpSample);
    bind("bool VR_PhysicalMechanismBusy(uint64 epoch, uint side)",physicalMechanismBusy139);
    bind("bool VR_PumpWithdrawalProbe148(uint64 epoch, cVector3f &out normal, cVector3f &out travel)",pumpWithdrawalProbe148);
    bind("bool VR_UpdatePumpContact(uint64 epoch, const tID &in gun, const cMatrixf &in boneWorld)",updatePumpContact129);    bind("void VR_ClearPumpContact(uint64 epoch, const tID &in gun)",clearPumpContact129);
    bind("bool VR_PumpContactReady(uint64 epoch, const tID &in gun, const cMatrixf &in parent, float current)",pumpContactReady129);
    bind("bool VR_PumpContactProbe129(uint64 epoch, cMatrixf &out pose, uint64 &out queries, uint64 &out created, uint64 &out destroyed, uint64 &out invalid)",readPumpContactProbe129);
    bind("bool VR_PumpHandProbe130(uint64 epoch, cMatrixf &out root, uint &out tool, bool &out warming)",readPumpHandProbe130);
    bind("bool VR_PrivateHandDrive151(uint64 epoch, uint side, cMatrixf &out physical, cMatrixf &out target, cVector3f &out velocity, cVector3f &out omega)",readPrivateHandDrive151);
    bind("int VR_PrivateHandRoute214(uint64 epoch, uint side, const cMatrixf &in goal, uint index, cMatrixf &out point)",readPrivateHandRoute214);
    bind("int VR_PrivateHandClearance214(uint64 epoch, uint side, const cMatrixf &in pose)",readPrivateHandClearance214);
    bind("bool VR_PrivateHandEscape214(uint64 epoch, uint side, cMatrixf &out goal)",readPrivateHandEscape214);
    bind("bool VR_PrivateResetHandRoute214(uint64 epoch, uint side)",resetPrivateHandRoute214);
    bind("bool VR_PrivateRoundCalibration175(uint64 epoch, uint kind, cMatrixf &out controllerToModel)",readPrivateRoundCalibration175);
    bind("bool VR_PumpGripProbe136(uint64 epoch, uint &out phase, uint64 &out revision, bool &out authoredWarm)",readPumpGripProbe136);
    bind("bool VR_GlobalArgCountProbe137(uint64 epoch, uint &out count)",readGlobalArgCountProbe137);
    bind("bool VR_RoundEjection(uint64 epoch, const cMatrixf &in weapon, const cMatrixf &in socket, const cVector3f &in kick, cVector3f &out velocity, cVector3f &out angular)",roundEjection);
    bind("bool VR_ProbeRoundEjectionPoint(uint64 epoch, const cVector3f &in centre)",probeRoundEjectionPoint);
    bind("bool VR_RoundInputProbe(bool begin)",roundInputProbe);
    bind("bool VR_PhysicalRoundSourceProbe()",physicalRoundSourceProbe);
    bind("bool VR_PhysicalSourceBlocker(uint64 epoch, uint index, tID &out body)",readPrivateSourceBlocker);
    bind("bool VR_PhysicalSourceHandPoint(uint64 epoch, uint side, int finger, cVector3f &out point)",readPrivateSourceHandPoint);
    bind("bool VR_InjectPhysicalSourceGap140(uint64 epoch, uint milliseconds)",injectPhysicalSourceGap140);
    bind("bool VR_PrivateSlowFrame(uint64 epoch, uint milliseconds)",injectPrivateSlowFrame);
    bind("bool VR_PhysicalSourceFreeHandPoint(uint64 epoch, uint side, int finger, cVector3f &out point)",readPrivateSourceFreeHandPoint);
    bind("bool VR_SetPhysicalSourceRotation(uint64 epoch, uint side, const cVector3f &in axis, float angle)",setPrivateSourceRotation);
    bind("bool VR_SetPhysicalSourceFingerCurls(uint64 epoch, uint side, float thumb, float index, float middle, float ring, float little)",setPrivateSourceFingerCurls);
    bind("bool VR_SetPhysicalSourceSecondary(uint64 epoch, bool down)",setPrivateSourceSecondary116);
    bind("bool VR_SetPhysicalSourceLocomotion(uint64 epoch, float forward, bool crouch)",setPrivateSourceLocomotion);
    bind("bool VR_SetPhysicalSourceResetHands(uint64 epoch, bool down)",setPrivateSourceResetHands);
    bind("bool VR_SetPhysicalSourceTrigger178(uint64 epoch, uint side, float trigger)",setPrivateSourceTrigger178);
    bind("bool VR_SetPhysicalSourceTracking(uint64 epoch, uint side, bool tracked)",setPrivateSourceTracking116);
    bind("bool VR_SetPhysicalSourceSkeleton(uint64 epoch, uint side, bool skeleton)",setPrivateSourceSkeleton);   // R87 S2 fixture
    bind("bool VR_PrivateSourceFocus(uint64 epoch, bool lost, bool inactiveLeft, bool inactiveRight)",setPrivateSourceFocus);   // R88i P1 #9 fixture
    bind("bool VR_PrivateHeldStepReject(uint64 epoch, uint side)",privateHeldStepReject);   // R87 C1 fixture
    bind("bool VR_PrivateHeldDriveRefuse(uint64 epoch, uint side, uint drives)",privateHeldDriveRefuse);   // R87 fixture
    bind("bool VR_NativeGamePaused()",nativeGamePaused116);
    bind("bool VR_UpdateFineCylinderProbe(uint64 epoch, iPhysicsWorld@ world, const tID &in gun, const cMatrixf &in cylinderWorld, iPhysicsBody@ roundBody, iLuxEntity@ roundOwner, const tID &in round, const tID &in body)",updateFineCylinderProbe118);
    bind("uint VR_ReadFineCylinderProbe(uint64 epoch, cMatrixf &out pose, uint64 &out queries, uint64 &out created, uint64 &out destroyed, uint64 &out invalid, uint64 &out bodyQueries)",readFineCylinderProbe118);
    bind("void VR_ClearFineCylinderProbe()",clearFineCylinderProbe118);
    bind("bool VR_UpdateShotgunRoundContact157(uint64 epoch, iPhysicsWorld@ world, const tID &in gun, uint part, const cMatrixf &in boneWorld)",updateShotgunRoundContact157);
    bind("void VR_ClearShotgunRoundContact157(uint64 epoch, const tID &in gun)",clearShotgunRoundContact157);
    bind("bool VR_ShotgunRoundContactProbe157(uint64 epoch, uint &out active, uint64 &out created, uint64 &out destroyed, uint64 &out queries)",readShotgunRoundContactProbe157);
    bind("bool VR_ShotgunRoundTouchProbe157(uint64 epoch, uint &out firstJointPoints, uint64 &out step)",readShotgunRoundTouchProbe157);
    bind("bool VR_CaptureGunContact160(uint64 epoch, uint source)",captureGunContactProbe160);
    bind("uint VR_PrivateCylinderPalm181(uint64 epoch, uint64 &out hand, uint64 &out step)",cylinderPalmProbe181);
    bind("bool VR_UpdateRevolverRoundContact(uint64 epoch, iPhysicsWorld@ world, const tID &in gun, const cMatrixf &in cylinderWorld)",updateRevolverRoundContact126);
    bind("void VR_ClearRevolverRoundContact(uint64 epoch, const tID &in gun)",clearRevolverRoundContact126);
    bind("bool VR_UpdateRevolverChamberContact(uint64 epoch, const tID &in gun, uint chamber, bool occupied, const cMatrixf &in boneWorld)",updateRevolverChamberContact127);
    bind("bool VR_ReadRevolverChamberContact(uint64 epoch, uint chamber, cMatrixf &out bodyWorld, uint64 &out queries)",readRevolverChamberContact127);
    bind("bool VR_PublishPhysicalRoundSourceInput(bool active, const cVector3f &in head, const cVector3f &in left, const cVector3f &in right, float leftSqueeze, float rightSqueeze)",publishPhysicalSourceInput);
    bind("int VR_FlareIgnitionProbeHand(uint64 epoch, iPhysicsWorld@ world, const cMatrixf &in right, uint phase)",flareIgnitionProbeHand);
    bind("bool VR_FlareIgnitionProbeStore()",flareIgnitionProbeStore);
    bind("bool VR_FlarePullHeld(uint64 epoch, const tID &in owner)",flarePullHeld);
    bind("uint VR_FlareDiag()",readFlareDiag);
      bind("void VR_ClearFlareContact()",clearNativeFlareContact);
      bind("int VR_ProbeFlareGrip(uint64 epoch, iPhysicsWorld@ world, const cMatrixf &in pose, const tID &in source)",probeNativeFlareGrip);
      bind("bool VR_ProbeHealthContact(uint64 epoch, const tID &in source, const cMatrixf &in pose)",probeNativeHealthContact);
    bind("bool VR_RoundInputReady()",roundInputReady);
    bind("bool VR_RoundInputSample(float squeeze, bool atHip)",roundInputSample);
    bind("bool VR_RoundInputLegacyHip(float squeeze)",roundInputLegacyHip);
    bind("bool VR_ThrowableInputMotion(const cVector3f &in velocity, const cVector3f &in angular)",throwableInputMotion);
    bind("bool VR_RoundInputPlace(uint kind, const cMatrixf &in target, float depth)",roundInputPlace);
    bind("void VR_ReportHolsterRefusal(uint kind, uint side, uint mask)",reportHolsterRefusal);
    bind("bool VR_GunHolsterReleaseGrant(uint64 epoch, uint kind, uint side, const tID &in id)",gunHolsterReleaseGrant);
    bind("void VR_ReportRoundHipProbe(uint kind, bool passed)",reportRoundHipProbe);
    bind("void VR_ReportRoundInsertionProbe(uint kind, bool passed)",reportRoundInsertionProbe);
    bind("bool VR_WeaponPoseProbe(uint kind, const cMatrixf &in grip, cMatrixf &out pose)",weaponPoseProbe);
    bind("bool VR_ControllerMotion(uint64 epoch, uint side, uint64 ticket, cVector3f &out velocity, cVector3f &out angular)",controllerMotion);
    bind("bool VR_ValidateWeaponMuzzle(const cMatrixf &in pose)",validateWeaponMuzzle);
    bind("bool VR_WeaponSocketFrame(const cMatrixf &in source, cMatrixf &out frame)",normalizeWeaponSocket);
    bind("void VR_ReportAmmunitionLoad(uint index, bool loaded)",reportAmmunitionLoad);
    bind("void VR_ReportHandTouchProbe(uint index, bool passed)",reportHandTouchProbe);
    bind("bool VR_WeaponStateProbe()",weaponStateProbe);
    bind("bool VR_ClaimAmmoProbe()",claimAmmoProbe);
    bind("bool VR_RoundSaveProbe()",roundSaveProbe);
    // R18: private world-mechanism histories (the synthetic physical source
    // session); false in normal play. Gates script-side test hooks only.
    bind("bool VR_PhysicalSourceSessionActive()",physicalSourceSessionActive);
    bind("bool VR_AmmoProbeComplete()",ammoProbeComplete);
    bind("bool VR_ConfigureHaptics(bool enabled, float strength)",configureHaptics);
    bind("bool VR_ConfigureRemoteGrab(uint mode)",configureRemoteGrab);
    bind("uint VR_RemoteGrabMode()",remoteGrabSetting);
    bind("uint VR_RemoteGrabQuery(uint64 epoch, uint side, iPhysicsBody@ keep)",remoteGrabQuery);
    bind("bool VR_RemoteGrabSelf(uint64 epoch, iPhysicsBody@ body)",remoteGrabSelf);
    bind("uint VR_GripTuneCount()",gripTuneCount);
    bind("bool VR_GripTuneKey(uint index, const tString &in key)",gripTuneKey);
    bind("float VR_GripTuneValue(uint index)",gripTuneValue);
    bind("bool VR_GripTuneRange(uint index, float &out def, float &out low, float &out high, float &out step)",gripTuneRange);
    bind("bool VR_SetGripTune(uint index, float value)",setGripTuneValue);
    bind("void VR_ShowGripZones(bool show)",showGripZones);
    bind("bool VR_GripZonesShown()",gripZonesShown);
    bind("bool VR_GripZone(uint index, uint &out id, cVector3f &out centre, float &out radius)",gripZoneRead);
    bind("void VR_ExportGripTuning()",exportGripTuning);
    bind("float VR_GripZoneRadius(const tString &in key)",gripZoneRadius);
    bind("bool VR_WorkPartZone(cVector3f &out centre, float &out radius)",workPartZoneRead);
    bind("void VR_PublishGripZone(const tString &in key, const cVector3f &in centre, float radius)",publishGripZone);
    bind("bool VR_HandZonePoint(uint64 epoch, uint side, uint index, cVector3f &out point)",handZonePoint);
    bind("bool VR_IndexPad(uint64 epoch, uint side, cVector3f &out point)",indexPad);
    bind("bool VR_RollerCase(uint64 epoch, uint side, const cMatrixf &in frame)",rollerCase);
    bind("float VR_HandZoneDistance(uint64 epoch, uint side, const cVector3f &in centre)",handZoneDistance);
    bind("int64 VR_GripCatchEdge(uint64 epoch, uint side)",gripCatchEdge);
    bind("bool VR_ConsumeGripCatch(uint64 epoch, uint side, int64 press)",consumeGripCatch);
    bind("iPhysicsBody@ VR_RemoteGrabCandidate(uint64 epoch, uint side, uint index, cVector3f &out point)",remoteGrabCandidate);
    bind("bool VR_RemotePullBegin(uint64 epoch, uint side, iPhysicsBody@ body, bool readable=false)",remotePullBegin);
    bind("iPhysicsBody@ VR_RemotePullBody(uint64 epoch, uint side)",remotePullBody);
    bind("void VR_TestVibration()",requestTestVibration);
    bind("bool VR_RequestFingerReset(bool cancel)",requestFingerReset);
    bind("uint VR_FingerResetState()",fingerResetState);
    bind("uint VR_FingerResetCountdown()",fingerResetCountdown);
    bind("bool VR_HapticsEnabled()",hapticsEnabled);
    bind("bool VR_ConfigurePresentationPreferences(bool mirror, bool fingers)",configurePresentationPreferences);
    bind("bool VR_DesktopMirrorEnabled()",desktopMirrorPreferenceValue);
    bind("bool VR_FingerTrackingEnabled()",fingerTrackingPreferenceValue);
    bind("bool VR_ConfigureAnalogRoles(uint mask)",configureAnalogRoles);
    bind("uint VR_AnalogRoles()",analogRolesSetting);
    bind("uint VR_ActiveAnalogRoles()",analogRolesActive);
    bind("void VR_PlayRevolverKick(uint64 epoch, uint side, const cMatrixf &in shot)",beginRevolverVisualKick);
    bind("bool VR_ConfigureVisualComfort(uint mask)",configureVisualComfort);
    bind("uint VR_VisualComfortMask()",visualComfortValue);
    bind("bool VR_ConfigureVignette(uint mode)",configureVignette);
    bind("bool VR_ConfigureCutsceneView(uint mode)",configureCutsceneView);
    bind("uint VR_CutsceneView()",cutsceneViewValue);
    bind("bool VR_FlatScene(bool active)",flatScene);
    bind("bool VR_TrailerScene()",trailerScene);
    bind("bool VR_ConfigureFoveation(bool enabled, uint inner, uint outer, bool coarse, bool protection)",configureFoveation);
    bind("uint VR_FoveationConfig()",foveationConfig);
    bind("bool VR_FoveationTiming()",foveationTiming);
    bind("bool VR_ConfigureFoveationTiming(bool enabled)",configureFoveationTiming);
    bind("uint VR_VignetteMode()",vignetteValue);
    bind("bool VR_ConfigureAA(uint mode)",configureAA);
    bind("uint VR_AAMode()",aaValue);
    bind("bool VR_SmaaReady()",aaReady);
    bind("void VR_ArmSmaa(bool armed)",armSmaa);
    bind("bool VR_ConfigureTextureBudget(bool enabled)",configureTextureBudget);
    bind("bool VR_TextureBudgetEnabled()",textureBudgetEnabled);
    bind("bool VR_TextureBudgetAvailable()",textureBudgetAvailable);
    bind("uint VR_TextureBudgetMiB()",textureBudgetMiB);
    bind("bool VR_ConfigureAudio(uint mode)",configureNativeAudio);
    bind("uint VR_AudioMode()",nativeAudioMode);
    bind("bool VR_HideVisualEffect(uint effect)",hideVisualEffect);
    bind("bool VR_ScreenEdgeCameraSuppressed()",screenEdgeCameraSuppressed);
    bind("void VR_WeaponFeedback(uint64 epoch, uint side, uint cue)",weaponFeedback);
    bind("float VR_HapticStrength()",hapticStrength);
    bind("bool VR_ConfigureUIDistances(uint panel, uint subtitle)",configureUiDistances);
    bind("uint VR_PanelDistanceIndex()",panelDistanceIndex);
    bind("uint VR_SubtitleDistanceIndex()",subtitleDistanceIndex);
    bind("bool VR_ConfigureSubtitles(uint follow, uint width)",configureSubtitles);
    bind("uint VR_SubtitleFollow()",subtitleFollowSetting);
    bind("uint VR_SubtitleWidth()",subtitleWidthSetting);
    bind("bool VR_PrivateSubtitlePanelPose(cVector3f &out anchor, cVector3f &out normal, cVector3f &out right, cVector3f &out head, cVector3f &out gaze, cVector3f &out info, cVector3f &out stats)",privateSubtitlePanelPose);
    bind("bool VR_RequestMenuImage()",requestMenuImage);
    bind("void VR_ReportWeaponStateProbe(uint index, bool passed)",reportWeaponStateProbe);
    bind("void VR_ReportLanternDetails(uint mask, float error)",reportLanternDetails);
    bind("void VR_ReportThrowableDetails(uint kind, uint mask, float error)",reportThrowableDetails);
    bind("bool VR_CordInputPoint(float pinch, const cVector3f &in point)",cordInputPoint);
    bind("bool VR_WeaponTransformProbe()",weaponTransformProbe);
    bind("bool VR_DeferredOwnerProbe()",deferredOwnerProbe);
    bind("bool VR_ArmOwnerPreparationProbe(iLuxEntity@ owner)",armOwnerPreparationProbe);
    bind("bool VR_ArmOwnerLifetimeProbe(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",armOwnerLifetimeProbe);
    bind("uint VR_ProbeOwnerAdmission(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",probeNativeOwnerAdmission);
    bind("bool VR_ProbeDebrisPart(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner, uint index, uint count, cMatrixf &out offset, cVector3f &out size)",probeNativeDebrisPart);
    bind("bool VR_InteractionOwnerLive(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",nativeInteractionOwnerLive);
    bind("void VR_ReportDeferredOwnerProbe(uint index, uint state)",reportDeferredOwnerProbe);
    bind("void VR_ReportWeaponTransformProbe(uint kind, uint index, float error)",reportWeaponTransformProbe);
    bind("void VR_ReportWeaponSocketProbe(uint kind, uint index, float error)",reportWeaponSocketProbe);
    bind("void VR_BindCamera(uint64 epoch, cCamera@ camera)",bindCamera);
    bind("bool VR_HandDiagnostic()",handDiagnostic);
    bind("bool VR_BindHandMesh(uint64 epoch, int side, cMeshEntity@ mesh)",bindHand);
    bind("bool VR_PoseGuideHand(uint64 epoch, uint side, uint pose, const tID &in mesh, const cMatrixf &in grip, cMatrixf &out socket)",poseGuideHand);
    bind("bool VR_BindHandPhysics(uint64 epoch, uint fit, iPhysicsWorld@ world)",bindNativeHandPhysics);
    bind("void VR_ClearHandMeshes()",clearHands);
    bind("void VR_NoteFreePropContact(uint64 epoch, const tID &in body)",noteFreePropContact);
    bind("uint64 VR_HandTouchTicket(uint64 epoch, uint side)",nativePhysicalHandTicket);
    bind("uint64 VR_HandTouchStep(uint64 ticket)",nativeHandPhysicsStep);
    bind("uint64 VR_HandTouchRevision()",nativeHandTouchRevision);
    bind("int VR_HandTouchCount(uint64 ticket, uint64 step, uint64 revision)",readNativeHandTouchCount);
    bind("int VR_HandPressTouchCount(uint64 ticket, uint64 step, uint64 revision)",readNativeHandPressTouchCount);
    bind("float VR_HandTouchSurfaceGap(uint64 ticket, uint64 step, uint64 revision, uint index)",nativeHandTouchSurfaceGap);
    bind("int64 VR_HandGripEdge(uint64 ticket, uint64 step)",readNativeHandGripEdge);
    bind("bool VR_BeginDirectGrabDispatch(uint64 epoch, uint side)",beginNativeDirectGrabDispatch);
    bind("void VR_RememberReadySurfaceContact(uint side, uint64 ticket, uint64 step, uint64 revision, iPhysicsBody@ body, bool loosePickup = false)",rememberReadySurfaceContact);
    bind("bool VR_ConsumeHandGripEdge(uint64 ticket, uint64 step, int64 edge)",consumeNativeHandGripEdge);
    bind("uint64 VR_BeginGrabIntent(uint64 ticket, uint64 step, uint64 revision, uint index, iPhysicsBody@ body)",beginNativeGrabIntent);
    bind("bool VR_SupportZoneTarget(uint64 epoch, uint side, tID &out body)",supportZoneTarget);
    bind("uint64 VR_BeginSupportZoneIntent(uint64 epoch, uint side, iPhysicsBody@ body)",beginNativeSupportZoneIntent);
    bind("bool VR_GrabIntentMatches(uint64 token, iPhysicsBody@ body)",nativeGrabIntentMatches);
    bind("uint64 VR_GrabIntentForOwner(iLuxEntity@ owner)",nativeGrabIntentForOwner);
    bind("float VR_PinchItemReach(uint64 token, int pose, const cVector3f &in centre)",pinchItemReach);
    bind("void VR_CancelGrabIntent(uint64 token)",cancelNativeGrabIntent);
    bind("bool VR_StartPhysicalGrab(uint64 token, iPhysicsBody@ body)",startNativePhysicalGrab);
    bind("bool VR_AcceptPhysicalGrab(uint64 token, iPhysicsBody@ body)",acceptNativePhysicalGrab);
    bind("bool VR_PrepareDeferredPickup(uint64 token, iPhysicsBody@ body)",prepareNativeDeferredPickup);
    bind("uint VR_WorldPickupShoulder(uint64 epoch, uint side, uint64 held, const tID &in owner, bool permitted, const cMatrixf &in actual)",worldPickupShoulder);
    bind("uint VR_ReadiedShoulder(uint64 epoch, uint side, const tID &in item, bool permitted)",readiedShoulderAction);
    bind("bool VR_GrabAdditionalHand(uint64 token)",nativeGrabAdditionalHand);
    bind("bool VR_PrepareAdditionalGrip(uint64 token, iPhysicsBody@ body)",prepareNativeAdditionalGrip);
    bind("void VR_FlushGrabCleanup()",flushNativeGrabCleanup);
    bind("bool VR_RequestDiagnosticStop()",requestDiagnosticStop);
    bind("void VR_ReportGrabTypeProbe(uint index, bool passed)",reportGrabTypeProbe);
    bind("bool VR_ProbeGrabOwnerCleanup(uint64 epoch, iPhysicsWorld@ world, iPhysicsBody@ body, iLuxEntity@ owner)",probeNativeGrabOwnerCleanup);
    bind("uint64 VR_CommitGrabIntent(uint64 token, iPhysicsBody@ body)",commitNativeGrabIntent);
    bind("bool VR_SeatMessHallChairGrip(uint64 epoch, uint side, uint64 held, const cMatrixf &in woodInBody)",seatNativeChairGrip);
    bind("uint64 VR_HeldGripTicket(uint64 epoch, uint side)",nativeHeldGripTicket);
    bind("bool VR_PhysicallyHeldEntity(uint64 epoch, const tID &in entity)",nativePhysicallyHeldEntity);
    bind("bool VR_HandHoldsEntity(uint64 epoch, uint side, const tID &in entity)",nativeHandHoldsEntity);
    bind("bool VR_ReleaseHeldGrip(uint64 epoch, uint side)",releaseNativeHeldGrip);
    bind("bool VR_ReleaseHeldEntity(uint64 epoch, uint side, const tID &in owner, uint64 body)",releaseNativeHeldEntity);
    bind("void VR_FinishGrabIntent(uint64 token)",finishNativeGrabIntent);
    bind("uint64 VR_ScriptExecutionScope()",scriptExecutionScope);
    bind("bool VR_ArmScriptScopeProbe()",armScopeProbe);
    bind("bool VR_ScriptScopeProbeFinished()",scopeProbeFinished);
    bind("iPhysicsBody@ VR_HandTouchBody(uint64 ticket, uint64 step, uint64 revision, uint index, cVector3f &out position)",readNativeHandTouch);
    bind("iPhysicsBody@ VR_HandFloorRoundReady(uint64 ticket, uint64 step, uint64 revision)",readNativeFloorRoundReady);
    bind("bool VR_ItemPoseProbe()",itemProbe);
    bind("bool VR_BindItemPoseProbe(uint64 epoch, cMeshEntity@ mesh)",bindItemProbe);
    bind("bool VR_VerifyHandShapes(uint64 epoch, uint fit, iPhysicsWorld@ world)",handShapeProbe);
    bind("bool VR_BeginPlayerBodies(uint64 epoch, iPhysicsWorld@ world, uint count)",beginNativePlayerBodies);
    bind("bool VR_AddPlayerBody(uint64 epoch, iPhysicsBody@ body)",addNativePlayerBody);
    bind("bool VR_EndPlayerBodies(uint64 epoch)",endNativePlayerBodies);
    NativeString define("BUNKER_VR");
    reinterpret_cast<AddDefine>(base+bvr::retail::script_add_define)(preprocessor,&define);
    log("VR native script functions registered; BUNKER_VR compiler define added");
    return result;
}
}
bool prepareScriptBridge(uintptr_t imageBase,LogFunction logger) {
    base=imageBase;log=logger;
    if(!prepareCasingNoiseProbe())return false;
    if(!prepareSoundEventProbe())return false;
    if(!prepareCameraAnimationProbe())return false;
    initializeNativePhysics(imageBase,logger);
    if(!prepareNativePhysicsHooks())return false;
    void* address=reinterpret_cast<void*>(base+bvr::retail::script_initialize_bindings);
    void* execution=reinterpret_cast<void*>(base+bvr::retail::script_execute);
    void* preparation=reinterpret_cast<void*>(base+bvr::retail::script_prepare);
    void* interaction=reinterpret_cast<void*>(base+bvr::retail::entity_on_interact);
    // R24: native look-at and CheckIsOnScreen read the head under VR controls.
    void* lookAt=reinterpret_cast<void*>(base+bvr::retail::player_look_at);void* onScreen=reinterpret_cast<void*>(base+bvr::retail::player_on_screen);
    if(MH_CreateHook(lookAt,reinterpret_cast<void*>(hookedLookAtUpdate),reinterpret_cast<void**>(&originalLookAtUpdate))!=MH_OK||MH_QueueEnableHook(lookAt)!=MH_OK||
       MH_CreateHook(onScreen,reinterpret_cast<void*>(hookedOnScreenCheck),reinterpret_cast<void**>(&originalOnScreenCheck))!=MH_OK||MH_QueueEnableHook(onScreen)!=MH_OK)return false;
    return MH_CreateHook(address,reinterpret_cast<void*>(initialize),reinterpret_cast<void**>(&originalInit))==MH_OK && MH_QueueEnableHook(address)==MH_OK &&
        MH_CreateHook(execution,reinterpret_cast<void*>(execute),reinterpret_cast<void**>(&originalExecute))==MH_OK && MH_QueueEnableHook(execution)==MH_OK &&
        MH_CreateHook(preparation,reinterpret_cast<void*>(prepare),reinterpret_cast<void**>(&originalPrepare))==MH_OK && MH_QueueEnableHook(preparation)==MH_OK &&
        MH_CreateHook(interaction,reinterpret_cast<void*>(entityInteract),reinterpret_cast<void**>(&originalEntityInteract))==MH_OK && MH_QueueEnableHook(interaction)==MH_OK;
}
// Body inputs (roomscale, physical height) measure the head about a neck
// pivot, not the eye centroid (1078 headset defect #8). Looking down moves the
// eyes ~5-11 cm forward and ~9-13 cm down about the cervical pivot; that is not
// a body step or a crouch. The pivot is 10 cm below and 9 cm behind the eyes in
// VIEW axes (+Y up, -Z forward). The returned point equals the eye position
// whenever the head is level (no pitch or roll), so the tracking-origin
// reference (taken from the eyes) stays consistent. Rendered eyes, hands and
// holster zones keep the real tracked poses.
// R87: the math lives in head_pivot.h (shared with the body-slot frame).
Vec3 headPivotCorrected(const Matrix& head){return levelHeadPosition(head);}
float headPivotCorrectedHeight(const XrPosef& pose){
    const auto& q=pose.orientation;
    // Unit-quaternion rotation, column-vector convention (columns are axes).
    Matrix head=identity();
    head.m[0]=1-2*(q.y*q.y+q.z*q.z);head.m[1]=2*(q.x*q.y-q.w*q.z);head.m[2]=2*(q.x*q.z+q.w*q.y);
    head.m[4]=2*(q.x*q.y+q.w*q.z);head.m[5]=1-2*(q.x*q.x+q.z*q.z);head.m[6]=2*(q.y*q.z-q.w*q.x);
    head.m[8]=2*(q.x*q.z-q.w*q.y);head.m[9]=2*(q.y*q.z+q.w*q.x);head.m[10]=1-2*(q.x*q.x+q.y*q.y);
    head.m[3]=pose.position.x;head.m[7]=pose.position.y;head.m[11]=pose.position.z;
    return headPivotCorrected(head).y;
}
namespace { // same unnamed namespace as samplePhysicalSourceInput's declaration
void samplePrivateSourceHeight(const XrRuntime& frame){
    if(!allowed())return;
    heightGeneration=frame.inputGeneration();
    physicalHeight.sample(heightGeneration,frame.displayTime(),GetTickCount64(),headPivotCorrectedHeight(frame.headPose()),true);
}
}
bool scriptWorldScaleSafe(uint64_t epoch){
    if(!interaction()||epoch!=lifecycle.epoch||lifecycle.phase!=BVR_PLAYING||lifecycle.scene_hands||
       lifecycle.death_animation||lifecycle.wiring_animation||lifecycle.bag_open||roomscaleRebase.pending)return false;
    const auto now=GetTickCount64();
    for(unsigned side=0;side<2;++side)if(toolFrames[side].kind||nativeHandToolActive(side)||
       mechanismHoldLive(epoch,side,now)||healthHoldContinues(epoch,side)||nativeHeldGripTicket(epoch,side))return false;
    return true;
}
void publishScriptRoomscale(const XrRuntime& xr,const Matrix& head,const Matrix& basis,Vec3 reference){
    if(!allowed())return;
    if(!roomscalePreference||!xr.focused()||!xr.headValid()||!rigidMatrix(head)||!rigidMatrix(basis)||!finite(reference)){
        suspendRoomscale();return;
    }
    Matrix rotation=basis;rotation.m[3]=rotation.m[7]=rotation.m[11]=0;
    roomscaleFrame={lifecycle.epoch,xr.inputGeneration(),GetTickCount64(),xr.displayTime(),
        headPivotCorrected(head),reference,rotation};
}
// A dropped physical gun carrier: native cMeshEntity stops refreshing the
// skinned bounds and its render-octree registration three updates after the
// last reset (FUN_14032ee10: +0x3c4 >= 3), although its physics-driven bones
// keep following the falling bodies. The held-gun display resets every frame;
// a dropped one was left registered where it was released, so the eyes culled
// it whenever that point was out of view (user report 2026-11-10: the dropped
// revolver vanished as the player walked up to it). FUN_14032fb90 is the same
// reset the display uses: it marks the bounds dirty, re-registers the mesh in
// its render container and clears the settle counter. Script, engine thread.
bool refreshMeshBounds(uint64_t epoch,void* mesh){
    if(!allowed()||!mesh||epoch!=lifecycle.epoch||!bvr_world_ready(&lifecycle))return false;
    reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(mesh);return true;
}
// The character body's position, the axis native yaw turns the body and its
// camera socket about (0.20 m off it, turn1108-diag2). Published by the
// lifecycle adapter each active update; only the current or previous step's
// value is used, so an animated camera or a stalled publish falls back.
struct BodyAxisPublish {uint64_t epoch=0,step=0;Vec3 at{};bool valid=false;} bodyAxisPublish;
bool publishBodyAxis(uint64_t epoch,const Vec3* at){
    if(!allowed()||!at||!finite(*at)||epoch!=lifecycle.epoch){bodyAxisPublish={};return false;}
    bodyAxisPublish={epoch,lifecycle.step,*at,true};return true;
}
bool scriptBodyAxis(uint64_t epoch,Vec3& at){
    const auto& p=bodyAxisPublish;
    if(!allowed()||!p.valid||p.epoch!=epoch||epoch!=lifecycle.epoch||lifecycle.cinematic||
       lifecycle.step<p.step||lifecycle.step-p.step>1)return false;
    at=p.at;return true;
}
bool applyScriptCrouchCamera(uint64_t epoch,Matrix& camera){
    if(!allowed()||epoch!=lifecycle.epoch||!bvr_world_ready(&lifecycle)||lifecycle.cinematic||
       !crouchCameraReady()||!crouchCamera.active||!rigidMatrix(camera))return false;
    camera.m[7]=crouchCamera.targetY;return true;
}
bool scriptCameraBobCorrection(uint64_t epoch,Vec3& head,Vec3& hands){
    head={};hands={};Vec3 delta{};
    if(epoch!=lifecycle.epoch||!readCameraBob(delta))return false;
    if(cameraBobPreference&1u)head={-delta.x,-delta.y,-delta.z};
    if(cameraBobPreference&2u)hands={-delta.x,-delta.y,-delta.z};
    return true;
}
bool scriptCameraCenterPending(uint64_t epoch,uint64_t input,bool& preserveHeight){
    preserveHeight=false;
    if(!allowed())return false;
    const bool eligible=epoch==lifecycle.epoch&&bvr_world_ready(&lifecycle)&&!lifecycle.cinematic&&
        !lifecycle.pause&&!lifecycle.inventory&&(physicalCrouchMode!=2||crouchCameraReady());
    preserveHeight=physicalCrouchMode==2&&crouchCamera.active&&crouchCameraReady();
    return cameraCenter.ready(epoch,input,eligible);
}
void scriptCameraCenterApplied(uint64_t epoch,uint64_t input){
    if(!allowed()||!cameraCenter.applied(epoch,input))return;
    // Same transient cleanup used at pause; it does not release hand bodies or
    // held ownership. Coordinate discontinuity is not a new gesture/throw.
    uint64_t bodies[2]{};EntityIdentity owners[2];
    for(unsigned side=0;side<2;++side)
        if(nativeHeldEntityIdentity(epoch,side,owners[side]))bodies[side]=nativeHeldGripTicket(epoch,side);
    clearControllerSnapshots();resetDigitalConsumers();
    const auto now=GetTickCount64();
    for(unsigned side=0;side<2;++side)
        centeredGrips[side].arm(epoch,lifecycle.world,input,bodies[side],owners[side],now);
    roomscaleFrame={};roomscaleRebase={};
    waistCalibrationRequested=GetTickCount64();
    if(cameraCenter.count()<=32)log("Explicit camera center applied: epoch=%llu input=%llu count=%llu; presentation reference only",epoch,input,cameraCenter.count());
}
namespace {
bool probeCameraCenterOwnership(){
    wchar_t flag[4]{};static uint64_t testedEpoch=0;
    if(!allowed()||!currentExecution||!physicalSourceSessionActive()||testedEpoch==lifecycle.epoch||
       GetEnvironmentVariableW(L"BUNKER_VR_CENTER_OWNED_PROBE",flag,4)!=1||flag[0]!=L'1')return false;
    EntityIdentity before[2];uint64_t bodies[2]{};
    for(unsigned side=0;side<2;++side)
        if(nativeHeldEntityIdentity(lifecycle.epoch,side,before[side]))bodies[side]=nativeHeldGripTicket(lifecycle.epoch,side);
    if(!bodies[0]&&!bodies[1])return false;
    testedEpoch=lifecycle.epoch;
    // Explicit synthetic request only: actual renderer/pose application is
    // independently covered by the real OpenXR892 history, not this probe.
    if(!cameraCenter.request(lifecycle.epoch,controllerGeneration,true))return false;
    scriptCameraCenterApplied(lifecycle.epoch,controllerGeneration);
    bool preserved=true;
    for(unsigned side=0;side<2;++side)if(bodies[side]){
        EntityIdentity after;
        preserved&=nativeHeldEntityIdentity(lifecycle.epoch,side,after)&&after==before[side]&&
            nativeHeldGripTicket(lifecycle.epoch,side)==bodies[side];
    }
    log("Private camera center cleanup: owned=%d/%d preserved=%d syntheticRequest=1 poseShift=0",bodies[0]!=0,bodies[1]!=0,preserved);
    return preserved;
}
}
bool consumeScriptLadderCenter(uint64_t epoch){return consumeLadderCenterImpl(epoch);}
bool scriptLadderActive(uint64_t epoch){return ladderActiveImpl(epoch);}
// R88ac private test probe (ladderoffset): the head as the stereo renderer DRAWS it (tracking origin applied). The
// synthetic sessions' tracked head frame is the published source head (identity replay origin), so it cannot show a
// re-centre. Read-only; physical-round-source probe sessions only.
struct RenderedHeadRecord {uint64_t epoch=0,stamp=0;Vec3 position{};} renderedHeadRecord;
void noteRenderedHead(uint64_t epoch,const Matrix& worldHead){
    if(rigidMatrix(worldHead))renderedHeadRecord={epoch,GetTickCount64(),{worldHead.m[3],worldHead.m[7],worldHead.m[11]}};
}
bool renderedHeadProbe(uint64_t epoch,Vec3* position){
    if(!position||!allowed()||!physicalRoundSourceProbe()||epoch!=lifecycle.epoch)return false;
    const auto& r=renderedHeadRecord;const auto now=GetTickCount64();
    if(r.epoch!=epoch||now<r.stamp||now-r.stamp>250)return false;
    *position=r.position;return true;
}
bool consumeScriptRoomscaleRebase(uint64_t epoch,uint64_t generation,Vec3& local){
    local={};if(!allowed()||!roomscaleRebase.pending)return false;
    const auto pending=roomscaleRebase;roomscaleRebase={};
    if(pending.epoch!=epoch||pending.generation!=generation)return false;
    local=pending.local;return true;
}
void stopScriptBridge() {cameraCenter.cancel();digitalBindings.invalidate();stopCasingNoiseProbe();stopSoundProbe();restoreGunRenderPose();gunDisplayOwner.clear();gunMuzzleReference.clear();gunDisplayPresentation=false;menuPress.reset();inventoryPress.reset();resetPanelPointers();privatePanelPointer.reset();clearControllerSnapshots();stopped.store(true,std::memory_order_release);}
void observeScriptGunTriggerRender(){if(gunObservedBeforeRestore){gunObservedBeforeRestore=false;return;}observeGunTriggerRender();}
void reportScriptGunTriggerRender(){reportGunTriggerRender();}
void observeScriptGunTriggerCameraLease(bool restored){
    if(!allowed()||!gunTriggerInspectView())return;
    ++gunTriggerViewLeases;if(!restored)++gunTriggerViewFailures;
    if(restored){gunTriggerLastLeasedCamera=gunTriggerInspectCamera;gunTriggerLastLeaseEpoch=gunTriggerInspectEpoch;gunTriggerLastLeaseStep=lifecycle.step;}
    if(restored&&gunTriggerInspectRetained)gunTriggerInspectRenderedSerial=gunTriggerInspectSerial;
}
int consumeScriptGunTriggerImage(){
    if(!allowed()||!gunTriggerRenderProbe())return -1;
    const int result=gunTriggerImagePending;gunTriggerImagePending=-1;return result;
}
bool privatePhysicalRoundSourcePresentation() {
    // Presentation ownership is not permission to consume stale input. The
    // sampler and physical hand driver independently enforce input freshness.
    // A slow isolated frame must not fall into the unrelated no-XR teardown.
    return physicalSourceSessionActive()&&bvr_world_ready(&lifecycle)&&
        !lifecycle.pause&&!lifecycle.inventory&&!lifecycle.cinematic;
}
bool privatePhysicalRoundSourceFrame() {
    if(!physicalSourceSessionActive())return false;
    const auto now=GetTickCount64();
    const bool valid=privatePhysicalRoundSourcePresentation()&&
        now>=physicalSourceInput.stamp&&now-physicalSourceInput.stamp<=100;
    if(!valid&&privateInputTiming143()&&bvr_world_ready(&lifecycle)&&
       !lifecycle.pause&&!lifecycle.inventory&&!lifecycle.cinematic){
        static int64_t previous683=0;static unsigned reports683=0;
        if(reports683<24&&previous683!=physicalSourceInput.prediction){
            previous683=physicalSourceInput.prediction;++reports683;
            log("Private presentation rejection683: age=%llu pause=%u inventory=%u cinematic=%u prediction=%lld",
                (unsigned long long)(now>=physicalSourceInput.stamp?now-physicalSourceInput.stamp:UINT64_MAX),
                lifecycle.pause,lifecycle.inventory,lifecycle.cinematic,(long long)physicalSourceInput.prediction);
        }
    }
    return valid;
}
// R37 U0 (TEST HARNESS ONLY): see private_render_cadence.h. Only an isolated
// background synthetic-source session without OpenXR can request it; a headset
// session never reads these variables' effect (0 = the unchanged behaviour).
unsigned privateRenderCadence(){
    static int cached=-1;
    if(cached<0){
        wchar_t v[8]{};cached=0;
        const auto on=[&](const wchar_t* name){return GetEnvironmentVariableW(name,v,8)==1&&v[0]==L'1';};
        if(on(L"BUNKER_VR_BACKGROUND_TEST")&&on(L"BUNKER_VR_PHYSICAL_ROUND_SOURCE_PROBE")&&!on(L"BUNKER_VR_BACKGROUND_OPENXR")&&
           GetEnvironmentVariableW(L"BUNKER_VR_PRIVATE_RENDER_CADENCE",v,8)==1&&v[0]>=L'1'&&v[0]<=L'4')cached=int(v[0]-L'0');
    }
    return unsigned(cached);
}
PrivateCadenceRates privateCadenceRates(){
    static const PrivateCadenceRates rates=[]{
        PrivateCadenceRates result;
        if(privateRenderCadence()){
            const auto hz=[](const wchar_t* name){
                wchar_t value[8]{};
                return GetEnvironmentVariableW(name,value,8)==3 && wcscmp(value,L"120")==0?120u:60u;
            };
            result.physics=hz(L"BUNKER_VR_PRIVATE_CADENCE_PHYSICS_HZ");
            result.operatorHz=hz(L"BUNKER_VR_PRIVATE_CADENCE_OPERATOR_HZ");
            result.displayHz=result.physics*privateRenderCadence();
            wchar_t display[8]{};
            if(GetEnvironmentVariableW(L"BUNKER_VR_PRIVATE_CADENCE_DISPLAY_HZ",display,8)==2 && wcscmp(display,L"90")==0)
                result.displayHz=90;
        }
        return result;
    }();
    return rates;
}
double privateCadenceClock(){
    static LARGE_INTEGER frequency{};
    if(!frequency.QuadPart)QueryPerformanceFrequency(&frequency);
    LARGE_INTEGER now{};QueryPerformanceCounter(&now);
    return frequency.QuadPart?double(now.QuadPart)/double(frequency.QuadPart):0.0;
}
void beginPrivateCadenceRender(double displayTime){
    if(!privateRenderCadence()||!std::isfinite(displayTime))return;
    cadenceSource.rendering=true;cadenceSource.displayTime=displayTime;cadenceSource.renderSampled=false;
}
void endPrivateCadenceRender(){cadenceSource.rendering=false;}
bool samplePrivatePhysicalSourceStep144(uint64_t epoch){
    static thread_local bool sampling144=false;
    if(sampling144||!allowed()||currentExecution||epoch!=lifecycle.epoch||!privatePhysicalRoundSourceFrame()||!wglGetCurrentContext())return false;
    // R37 U0 (cadence mode): a headset steps physics on the controller of the last
    // render; no extra input sample is taken inside the update.
    if(privateRenderCadence()){
        static bool reported=false;
        if(!reported){reported=true;log("Private render cadence: pre-physics source sampling off (physics uses the last render's controller sample)");}
        return false;
    }
    struct SamplingScope144 {bool& busy;explicit SamplingScope144(bool& value):busy(value){busy=true;}~SamplingScope144(){busy=false;}} scope(sampling144);
    recordInput143(epoch,InputInterval143::PrePhysicsSampling,GetTickCount64(),static_cast<uint64_t>(physicalSourceInput.prediction));
    return samplePhysicalSourceInput(true);
}
void sampleScriptMenuInput(const XrRuntime* xr) {
    menuHip.stamp=0;
    const auto menuNow=GetTickCount64();
    if(menuHip.request&&menuNow-menuHip.request<=100&&allowed()&&inputMode.motion()&&
       xr&&xr->focused()&&xr->headValid()&&xr->shouldRender()){
        menuHip.left=bodySlots.mirrored();
        const auto& hand=xr->hand(menuHip.left?0:1);
        const auto& h=xr->headPose();Matrix head;float yaw=0;
        if(hand.gripValid&&poseMatrix({h.orientation.x,h.orientation.y,h.orientation.z,h.orientation.w},
                {h.position.x,h.position.y,h.position.z},head)){
            const auto& p=hand.grip.position;
            const bool waist=xr->waistHeading(yaw);
            if(bodySlots.menuHipOffset(head,{p.x,p.y,p.z},waist,yaw,menuHip.offset))menuHip.stamp=menuNow;
        }
    }
    if(!xr||!xr->focused())cameraCenter.cancel();
    else cameraCenter.ready(lifecycle.epoch,xr->inputGeneration(),false);
    controllerModelsFromSteamVR=xr&&xr->usesSteamVR();
    for(unsigned side=0;side<2;++side)digitalLabelFamilies[side]=xr?xr->controllerLabelFamily(side):0;
    for(unsigned i=0;i<DigitalSources::Count;++i)digitalHintButtons[i]=xr?xr->hintButton(i):0;
    if(!allowed()||(!xr&&!digitalBindingProbeEnabled&&!(physicalSourceInput.active&&physicalSourceInput.epoch==lifecycle.epoch))){digitalBindings.invalidate();resetDigitalConsumers();}
    // Without an XR runtime only the private background probe may own panel
    // controls; its injected edges must survive until the HUD consumes them.
    if(!allowed()||(!xr&&!privatePanelCancelEnabled))panelControls.reset();
    if(allowed()){
        if(xr&&xr->focused()&&xr->headValid()&&xr->shouldRender()){
            heightGeneration=xr->inputGeneration();
            // Pivot height: looking down must not read as a crouch (defect #8).
            physicalHeight.sample(heightGeneration,xr->displayTime(),GetTickCount64(),headPivotCorrectedHeight(xr->headPose()),true);
            sampleStandingFloor(*xr,GetTickCount64());
        }else if(!(physicalSourceInput.active&&physicalSourceInput.epoch==lifecycle.epoch))physicalHeight.invalidate();
        // A private source session samples its own head (samplePhysicalSourceInput);
        // the 100 ms freshness bound still retires it when publication stops.
    }
    if(!xr||!xr->shouldRender()||!xr->headValid()||!xr->focused())clearNativeAudioHead();
    if(!allowed()||!xr){creditsHold.clear();}
    visualComfortPresentation=xr&&xr->shouldRender()&&!xr->lost();
    if(!allowed()){menuPress.reset();inventoryPress.reset();resetPanelPointers();clearControllerSnapshots();return;}
    if(!xr||!xr->focused()||!xr->headValid()||bvr_world_ready(&lifecycle))menuCenter.cancel();
    else if(xr->shouldRender()&&menuCenter.applied(lifecycle.epoch,xr->inputGeneration()))xr->recenterPanel();
    if(!inputMode.motion()){
        // Headset presentation/height above remain available. No controller
        // frame, pointer press, restoration grip or motion action is published.
        if(controllerGeneration){clearControllerSnapshots();controllerGeneration=0;}
        resetDigitalConsumers();creditsHold.clear();gunDisplayOwner.clear();
        return;
    }
    // R88i P1 #9 gap (b): the gun hands of this sample, read before a lost presentation clears the owner below.
    ++inputSampleSerial;
    if(interaction())gunHandsSnapshot={lifecycle.epoch,lifecycle.world,inputSampleSerial,
        {scriptGunPhysicalHand(lifecycle.epoch,0),scriptGunPhysicalHand(lifecycle.epoch,1)}};
    gunDisplayPresentation=xr&&xr->focused()&&xr->headValid()&&xr->shouldRender();
    if(!gunDisplayPresentation&&!weaponFireSessionProbe()&&!physicalSourceSessionActive())gunDisplayOwner.clear();
    if(!xr){menuPress.reset();inventoryPress.reset();resetPanelPointers();if(samplePhysicalSourceInput()||sampleWeaponTriggerProbe())return;
        // R88i P1 #9: an unfocused runtime throttles its frames (runtime.cpp passes no XR frame then), so a
        // sample without one is the same input loss. A lost or stopped runtime still retires every hand
        // (runtime.cpp: no stereo desired -> suspendNativePhysicalHands), which ends the kept holds.
        sampleHoldFreeze(false,interaction());
        clearControllerSnapshots();bvr_observe_neutral(&lifecycle,false,false);return;}
    const unsigned surface=currentPanelSurface();
    const auto digitalBefore=digitalBindings.state();
    const auto releasedBefore=digitalBindings.proposalReleased();
    if(!digitalBindingProbeEnabled){
        const bool digitalFocus=xr->focused()&&xr->headValid()&&xr->shouldRender();
        digitalBindings.sample(lifecycle.epoch,xr->inputGeneration(),xr->displayTime(),GetTickCount64(),
            digitalFocus,panelSurface==surface?panelPage:0,chordedSources(*xr,xr->displayTime(),digitalFocus));
    }
    if(digitalBefore!=digitalBindings.state()||releasedBefore!=digitalBindings.proposalReleased())resetDigitalConsumers();
    if(!privatePanelCancelEnabled){
        const auto& navigation=xr->hand(movementHand.movement());
        const bool navigationActive=navigation.stickActive&&
            (digitalBindings.ready()||digitalBindings.proposalReleased());
        const int signals[PanelControls::Count]{
            navigationActive?PanelControls::direction(navigation.stick.y,true):-1,
            navigationActive?PanelControls::direction(navigation.stick.y,false):-1,
            navigationActive?PanelControls::direction(navigation.stick.x,false):-1,
            navigationActive?PanelControls::direction(navigation.stick.x,true):-1,
            digitalBindings.signal(DigitalBindings::Primary,false,true),
            digitalBindings.signal(DigitalBindings::Secondary,false,true)};
        panelControls.sample(lifecycle.epoch,xr->inputGeneration(),xr->displayTime(),GetTickCount64(),
            surface,panelSurface==surface?panelPage:0,xr->focused(),signals);
    }
    const bool creditsValid=xr->focused()&&xr->headValid()&&xr->shouldRender();
    const bool creditsActive[2]{creditsValid&&xr->hand(0).gripValid&&xr->hand(0).triggerActive,
                               creditsValid&&xr->hand(1).gripValid&&xr->hand(1).triggerActive};
    const bool creditsDown[2]{xr->hand(0).trigger>.55f,xr->hand(1).trigger>.55f};
    creditsHold.sample(lifecycle.epoch,lifecycle.world,xr->inputGeneration(),GetTickCount64(),xr->displayTime(),creditsActive,creditsDown);
    // Surface 4 (world combination lock) has no projected GUI or pointer.
    if(surface&&surface!=4&&xr->focused()&&xr->headValid()&&xr->shouldRender()) {
        const auto matrix=[](const XrPosef& p,Matrix& out){return poseMatrix({p.orientation.x,p.orientation.y,p.orientation.z,p.orientation.w},{p.position.x,p.position.y,p.position.z},out);};
        Matrix head;PanelPoint hit[2];bool valid[2]{};
        if(matrix(xr->panelReferencePose(),head))for(unsigned side=0;side<2;++side){
            const auto& hand=xr->hand(side);Matrix aim;
            valid[side]=hand.aimValid&&hand.triggerActive&&matrix(hand.aim,aim)&&panelRay(head,aim,xr->panelMetres(),xr->panelRatio(),hit[side]);
        }
        for(unsigned side=0;side<2;++side)panelPointers[side].sample(lifecycle.epoch,xr->inputGeneration(),surface,side,xr->displayTime(),GetTickCount64(),valid[side],hit[side],xr->hand(side).trigger);
        if(!panelPointers[panelHand].ownsGesture()) {
            if(valid[0]&&xr->hand(0).trigger>.28f)panelHand=0;
            else if(valid[1])panelHand=1;
            else panelHand=0;
        }
        if(panelPointers[panelHand].ownsGesture())panelPointers[1-panelHand].reset();
    } else resetPanelPointers();
    controllerGeneration=xr->inputGeneration();
    controllers.context(lifecycle.epoch,lifecycle.world,controllerGeneration);
    const bool interactionBefore=interaction();   // R88i P1 #9: before this sample's neutral observation
    if(!interaction()||!xr->focused()||!xr->headValid()||!xr->shouldRender())clearControllerSnapshots(true);   // R88j: the loss sample
    refreshGunRestore326();
    bool worldInput=xr->focused()&&xr->headValid()&&xr->shouldRender(),neutral=true;
    float freezeRaw[2]{NAN,NAN};
    for(unsigned side=0;side<2;++side) {
        const auto& hand=xr->hand(side);
        if(!hand.gripValid||!hand.squeezeActive||!hand.triggerActive)controllers.discard(side);
        worldInput=worldInput&&hand.squeezeActive&&hand.triggerActive&&
            std::isfinite(hand.squeeze)&&std::isfinite(hand.trigger)&&
            hand.squeeze>=0&&hand.squeeze<=1&&hand.trigger>=0&&hand.trigger<=1;
        const auto restoreNow325=GetTickCount64();
        // R37 U3 L8: the sticky-filtered grip (a gun held sticky when the menu opened is restored
        // into its hand as held; without a sticky owner this is the raw grip, as before).
        // R37 debug 2a item 3: a gun held sticky when the menu opened is restored as held.
        const bool pauseSticky=pauseGunResume[side].sticky&&pauseGunResumePending(side,restoreNow325);
        gunRestore325.sample(lifecycle.epoch,lifecycle.world,side,controllerGeneration,xr->displayTime(),restoreNow325,
            xr->focused()&&xr->headValid()&&xr->shouldRender()&&hand.gripValid&&hand.squeezeActive,pauseSticky?1.f:stickyGripSqueeze(side,hand.squeeze));
        // R87 (user: "my grip isn't lost ... map transition"): after a map change the native item handler
        // re-equips the item into the same VR hand (fire_items.hps saved side). A grip still closed on that
        // hand's published item tool is that continuing hold, not a new action: it does not keep the
        // post-transition neutral barrier (all world interaction) closed. The trigger must still be neutral.
        // R88i P1 #9 (hold_freeze.h): likewise a closed grip on the hold a headset input loss kept.
        neutral=neutral&&(hand.squeeze<.28f||gunRestore325.continuing(lifecycle.epoch,lifecycle.world,side,controllerGeneration,restoreNow325)||
            pauseGunResumePending(side,restoreNow325)||scriptToolRequested(side)||holdFreezeResuming(side)||
            emptyGripNeutral(side))&&hand.trigger<.28f;   // R88t: an empty closed grip is neutral
        for(unsigned button=0;button<4;++button)
            if(hand.buttonActive[button]&&hand.buttons[button])neutral=false;
        if(hand.squeezeActive&&std::isfinite(hand.squeeze))freezeRaw[side]=hand.squeeze;
    }
    // R88i P1 #9 (user decision "Freeze holds"): an input loss with world interaction enabled keeps the
    // existing holds (hold_freeze.h); the barrier below still blocks every new interaction until neutral.
    sampleHoldFreeze(worldInput,interactionBefore);
    // Presentation transitions and focus loss require an observed release.
    // HandGripEdge independently requires a fresh press and current contact.
    bvr_observe_neutral(&lifecycle,worldInput,neutral);
    // R88u (headset log 11320 on 1906 had no trace of why the barrier stayed shut): while only the controls keep world
    // interaction off (simulation allowed, input available), name each hand's blocking term. Bounded: from 1 s of
    // waiting, one line per 2 s, 32 lines per session.
    {
        static uint64_t waitingSince=0,lastReport=0;static unsigned reports=0;
        const auto now=GetTickCount64();
        if(worldInput&&lifecycle.input_neutral_required&&bvr_simulation_enabled(&lifecycle)&&!lifecycle.inventory){
            if(!waitingSince)waitingSince=now;
            if(now-waitingSince>=1000&&now-lastReport>=2000&&reports<32&&log){
                ++reports;lastReport=now;
                for(unsigned side=0;side<2;++side){
                    const auto& hand=xr->hand(side);unsigned pressed=0;
                    for(unsigned button=0;button<4;++button)if(hand.buttonActive[button]&&hand.buttons[button])pressed|=1u<<button;
                    log("Neutral barrier waiting: side=%u ms=%llu squeeze=%.2f trigger=%.2f buttons=0x%x emptyGrip=%d analogIdle=%d presenterIdle=%d kept=%d tool=%d held=%llu",
                        side,static_cast<unsigned long long>(now-waitingSince),hand.squeeze,hand.trigger,pressed,int(emptyGripNeutral(side)),
                        int(nativeAnalogRolesIdle(side)),int(nativePresenterAnalogRolesIdle(side)),int(holdFreezeResuming(side)),
                        int(scriptToolRequested(side)),static_cast<unsigned long long>(nativeHeldGripTicket(lifecycle.epoch,side)));
                }
            }
        } else waitingSince=0;
    }
    observeHoldFreezeResume(freezeRaw);
    // R88l: the left-revolver secondary route was withdrawn by the user (R28: B is Run with or without the
    // revolver, revolverContext=false below), but this copy still reserved the left secondary source while a
    // revolver was in the left hand, so Centre camera (and any role remapped there) went dead with no owner.
    const bool leftRevolver=false;
    const int pauseSignal=digitalBindings.signal(DigitalBindings::Pause,leftRevolver);
    const int inventorySignal=digitalBindings.signal(DigitalBindings::Inventory,leftRevolver);
    const int hintSignal=digitalBindings.signal(DigitalBindings::Primary,false,true);
    const auto hintNow=GetTickCount64();
    const bool hintReady=hintContinueReady&&hintNow>=hintContinueReady&&hintNow-hintContinueReady<=100;
    const bool hintActive[3]{hintReady&&hintSignal>=0,false,false},hintDown[3]{hintSignal==1,false,false};
    hintContinuePress.sample(lifecycle.epoch,xr->inputGeneration(),xr->displayTime(),hintNow,
        xr->focused(),hintActive,hintDown);
    const int centerSignal=digitalBindings.signal(DigitalBindings::CenterCamera,leftRevolver);
    const bool centerActive[3]{centerSignal>=0,false,false},centerDown[3]{centerSignal==1,false,false};
    centerCameraPress.sample(lifecycle.epoch,xr->inputGeneration(),xr->displayTime(),GetTickCount64(),xr->focused(),centerActive,centerDown);
    if(centerCameraPress.consume(lifecycle.epoch,GetTickCount64()))requestCameraCenter();
    sampleHandReset(*xr,interaction()&&!surface&&worldInput,leftRevolver);
    // R88ad: both stick clicks (StickChord) press Pause on every controller, whatever Pause is bound to.
    // The slot stays active while the bindings are ready so it arms (released-first) before the chord.
    const bool chordReady=digitalBindings.ready();
    const bool active[3]{pauseSignal>=0,chordReady,false},down[3]{pauseSignal==1,chordReady&&stickChord.chordDown(),false};
    menuPress.sample(lifecycle.epoch,xr->inputGeneration(),xr->displayTime(),GetTickCount64(),xr->focused(),active,down);
    const bool inventoryActive[3]{inventorySignal>=0,false,false},inventoryDown[3]{inventorySignal==1,false,false};
    inventoryPress.sample(lifecycle.epoch,xr->inputGeneration(),xr->displayTime(),GetTickCount64(),xr->focused(),inventoryActive,inventoryDown);
}
void finishScriptFrame(bool graphicsReady) {
    if(!allowed()) return;
    if(roundInput.active) {
        roundInputProbe(false);
        log("Native held round hip probe escaped its synchronous script scope; input restored");
    }
    // Private synthetic input fixtures cannot certify rendering. Preserve their
    // explicit simulated presentation only while that exact input source lives.
    if(weaponTriggerProbeEnabled()&&weaponTriggerProbeInput.active&&weaponTriggerProbeInput.epoch==lifecycle.epoch)graphicsReady=true;
    if(physicalSourceSessionActive())graphicsReady=true; // Explicit simulated presentation, not a graphics/headset pass.
    bvr_after_end_frame(&lifecycle,graphicsReady);
    if(!graphicsReady||!interaction())clearControllerSnapshots();
}
// R37 U1 row 2 (see renderAimReticleImpl).
void renderScriptAimReticle(uint64_t epoch){renderAimReticleImpl(epoch);}
bool privateSyntheticHeadPose(Vec3* position,Quat* rotation){return syntheticHeadPoseImpl(position,rotation);}
bool privateSyntheticTrigger(uint64_t epoch,unsigned side,float& trigger){
    if(side>=2||epoch!=lifecycle.epoch||!physicalSourceSessionActive())return false;
    trigger=physicalSourceInput.trigger[side];return true;
}
bool scriptAimReticleDrawn(uint64_t epoch,uint64_t render,Vec3& point){return aimReticleDrawnImpl(epoch,render,point);}
bool scriptShellTravelOwned(uint64_t epoch,unsigned shellSide,uint64_t shellTicket,const EntityIdentity& gun){
    return shellTicket&&epoch==lifecycle.epoch&&shellTravelOwner.epoch==epoch&&
        shellTravelOwner.side==shellSide&&shellTravelOwner.ticket==shellTicket&&shellTravelOwner.gun==gun&&
        roundInsertion.kind()==1&&roundInsertion.travelling();
}
bool scriptGunDisplayOwner(uint64_t epoch,unsigned& kind,EntityIdentity& item){
    kind=2;item={{255,UINT32_MAX,UINT32_MAX}};
    return gunDisplayOwnershipAvailable(epoch)&&
        gunDisplayOwner.read(epoch,lifecycle.world,controllerGeneration,GetTickCount64(),kind,item);
}
bool scriptRevolverSupportReady(uint64_t epoch,unsigned side,EntityIdentity& owner){
    const auto& state=revolverSupportPresentation;
    const auto now=GetTickCount64();
    if(side>1||state.side!=side||state.epoch!=epoch||state.generation!=controllerGeneration||
       now<state.tick||now-state.tick>100||!interaction())return false;
    unsigned kind=2;
    return scriptGunDisplayOwner(epoch,kind,owner)&&kind==0&&owner==state.owner;
}
unsigned scriptGunPhysicalHand(uint64_t epoch,unsigned kind){
    unsigned actual=2,side=2;EntityIdentity item;
    if(kind>1||!gunDisplayOwnershipAvailable(epoch)||
       !gunDisplayOwner.read(epoch,lifecycle.world,controllerGeneration,GetTickCount64(),actual,item,side)||actual!=kind)return 2;
    return side;
}
// R88l: runtime.cpp's XR session-loss / suspend teardown (recordSessionLossGunsImpl beside pauseGunResume).
void recordScriptSessionLossGuns(){recordSessionLossGunsImpl();}
// R27 (user: "the pump slide keeps displacing"): the VISIBLE fore-end bone
// against the VISIBLE gun frame, after this render's presentation (bone pin and
// held render shift). visible = how far the drawn slide is from its commanded
// place on the drawn gun; body = the same for the Newton fore-end body, which
// is what was drawn before R27. Bounded 0.5 s windows.
struct PumpDrawnBone {uint64_t epoch=0,render=0;Matrix bone=identity();bool valid=false;} pumpDrawnBone;
bool readScriptPumpDrawnBone(uint64_t epoch,uint64_t render,Matrix& bone){
    const auto& d=pumpDrawnBone;
    if(!d.valid||d.epoch!=epoch||d.render!=render||!rigidMatrix(d.bone))return false;
    bone=d.bone;return true;
}
// Place this render's slide at the same world-space rail target as its hand.
// The same pin as the presenter (render lease, restored with it); display only.
bool placeScriptPumpPin(uint64_t epoch,const Vec3& position){
    auto& d=pumpDrawnBone;
    if(!d.valid||d.epoch!=epoch||d.render!=nativeHandRenderCount()||!finite(position))return false;
    const Vec3 shift=subtract(position,{d.bone.m[3],d.bone.m[7],d.bone.m[11]});
    if(dot(shift,shift)<1e-12f)return true;
    if(dot(shift,shift)>.1f*.1f)return false;   // never more than a stroke
    unsigned kind=2;EntityIdentity item;
    if(!gunRenderDepth||!scriptGunDisplayOwner(epoch,kind,item)||kind!=1)return false;
    auto* entity=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(&item);
    auto* mesh=entity?reinterpret_cast<void* (*)(void*)>(base+bvr::retail::entity_mesh_accessor_thunk)(entity):nullptr;
    auto& lease=gunRenderPoseLease;
    if(!mesh||!lease.active||lease.epoch!=epoch||lease.item!=item||lease.mesh!=reinterpret_cast<uintptr_t>(mesh))return false;
    NativeString name("j_pump");
    auto* node=reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&name);
    if(!node)return false;
    const auto refresh=reinterpret_cast<void (*)(void*)>(base+bvr::retail::node_force_world_refresh);
    refresh(node);Matrix bone;
    if(!weaponSocketFrame(triggerValue<Matrix>(node,0x7c),bone))return false;
    Matrix expected=bone;expected.m[3]+=shift.x;expected.m[7]+=shift.y;expected.m[11]+=shift.z;
    Matrix correction=multiply(inverseRigid(bone),expected);
    if(!rigidMatrix(correction))return false;
    for(unsigned index:{3u,7u,11u})correction.m[index]*=100.f;
    const Matrix original=triggerValue<Matrix>(node,0x3c);
    const Matrix corrected=multiply(original,correction);
    if(lease.pump.hasValue())lease.pump.wrote(corrected);else lease.pump.update(original,corrected);
    reinterpret_cast<void (*)(void*,const Matrix*,bool)>(base+bvr::retail::node_set_matrix)(node,&corrected,true);
    refresh(node);reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(mesh);
    if(!weaponSocketFrame(triggerValue<Matrix>(node,0x7c),bone))return false;
    d.bone=bone;
    return true;
}
void reportScriptShotgunPumpPresented(uint64_t epoch){
    unsigned kind=2;EntityIdentity item;
    if(!gunRenderDepth||!scriptGunDisplayOwner(epoch,kind,item)||kind!=1)return;
    Matrix expected;float bodyMm=0;
    if(!readShotgunPumpPresentation(epoch,item,expected,bodyMm))return;
    auto* entity=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(&item);
    auto* mesh=entity?reinterpret_cast<void* (*)(void*)>(base+bvr::retail::entity_mesh_accessor_thunk)(entity):nullptr;
    if(!mesh)return;
    NativeString name("j_pump");
    auto* node=reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&name);
    Matrix bone;
    if(!node)return;
    const auto refresh=reinterpret_cast<void (*)(void*)>(base+bvr::retail::node_force_world_refresh);   // world-only refresh (as the render pin does)
    refresh(node);
    if(!weaponSocketFrame(triggerValue<Matrix>(node,0x7c),bone))return;
    // r27e measurement: with the gun redrawn on the controller (held render
    // shift) the fore-end bone stayed at its pre-shift pin, 23-42 mm average
    // (80 mm peak) off the drawn gun in a 1.4-1.8 m/s swing: the j_pump bone is
    // placed only by this module's pin, not by the body transform callback the
    // shift uses. This is the user's "pump slide displacing while moving"
    // (first reported on 1269, the first build with the shift). Pin it again
    // onto the gun as presented.
    auto& lease=gunRenderPoseLease;
    if(lease.active&&lease.epoch==epoch&&lease.item==item&&lease.mesh==reinterpret_cast<uintptr_t>(mesh)){
        Matrix correction=multiply(inverseRigid(bone),expected);
        const float cx=correction.m[3],cy=correction.m[7],cz=correction.m[11];
        if(rigidMatrix(correction)&&cx*cx+cy*cy+cz*cz>.0001f*.0001f){
            for(unsigned index:{3u,7u,11u})correction.m[index]*=100.f;
            const Matrix original=triggerValue<Matrix>(node,0x3c);
            const Matrix corrected=multiply(original,correction);
            if(lease.pump.hasValue())lease.pump.wrote(corrected);else lease.pump.update(original,corrected);
            reinterpret_cast<void (*)(void*,const Matrix*,bool)>(base+bvr::retail::node_set_matrix)(node,&corrected,true);
            refresh(node);reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(mesh);
            if(!weaponSocketFrame(triggerValue<Matrix>(node,0x7c),bone))return;
        }
    }
    pumpDrawnBone={epoch,nativeHandRenderCount(),bone,true};   // R30 row 6 probe: the slide as drawn this render
    const float x=bone.m[3]-expected.m[3],y=bone.m[7]-expected.m[7],z=bone.m[11]-expected.m[11];
    const float visibleMm=1000.f*std::sqrt(x*x+y*y+z*z);
    if(!std::isfinite(visibleMm))return;
    struct Window {uint64_t since=0;unsigned frames=0,reports=0;float visibleSum=0,visiblePeak=0,bodySum=0,bodyPeak=0;};
    static Window w;const auto now=GetTickCount64();
    if(!w.since)w.since=now;
    ++w.frames;w.visibleSum+=visibleMm;w.visiblePeak=std::max(w.visiblePeak,visibleMm);w.bodySum+=bodyMm;w.bodyPeak=std::max(w.bodyPeak,bodyMm);
    if(now-w.since>=500){
        if(w.reports<200&&(w.visiblePeak>.05f||w.bodyPeak>.05f||w.reports<4)){++w.reports;
            log("Shotgun pump presented: frames=%u visibleMm avg=%.2f max=%.2f bodyMm avg=%.2f max=%.2f",
                w.frames,w.visibleSum/w.frames,w.visiblePeak,w.bodySum/w.frames,w.bodyPeak);}
        const unsigned reports=w.reports;w=Window{};w.reports=reports;
    }
}
// R35 (user on 1395: putting on the gas mask, "half my eye went back and the other didn't"; heldcap
// label 25: during a native fade-out the first-rendered eye was black and the other unchanged): the
// engine draws its screen fade once per frame, into whichever eye renders first. The stereo renderer
// darkens the other eye by the same amount. 0x14017ba30 is the effect handler's own script-bound
// "float GetFadeAlpha()" (0 when no fade is active); the handler is gpBase (0x1409928f8) + 0xe8.
float nativeScreenFadeAlpha(){
    if(!base)return 0.f;
    void* game=*reinterpret_cast<void**>(base+bvr::retail::game_root);if(!game)return 0.f;
    void* handler=*reinterpret_cast<void**>(static_cast<char*>(game)+0xe8);if(!handler)return 0.f;
    const float alpha=reinterpret_cast<float (*)(void*)>(base+bvr::retail::screen_fade_alpha)(handler);
    return std::isfinite(alpha)?std::clamp(alpha,0.f,1.f):0.f;
}
bool publishScriptGunDisplay(uint64_t epoch,unsigned kind){
    auto unavailable=[&](unsigned line){if(physicalSourceInput.active){static unsigned previous=0;if(previous!=line){previous=line;log("Gun display 423: kind=%u line=%u",kind,line);}}return false;};
    unsigned currentKind=2;EntityIdentity item;NativeGunDisplay display;Matrix socket,triggerPose;
    if(!gunRenderDepth||!gunDisplayContext(epoch,kind)||!scriptGunDisplayOwner(epoch,currentKind,item)||currentKind!=kind||
       !readNativeGunDisplay(epoch,kind,display)||!weaponItemSocketForHand(kind,display.side,socket)||
       !gunTriggerBonePose(kind,display.pressed,triggerPose))return unavailable(__LINE__);
    auto* entity=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(&item);
    if(!entity||triggerValue<uint8_t>(entity,0x610)||!triggerValue<uint8_t>(entity,0x3c9)||!triggerValue<uint8_t>(entity,0x3f8))return unavailable(__LINE__);
    auto* mesh=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::entity_mesh_accessor_thunk)(entity);if(!mesh)return unavailable(__LINE__);
    NativeString name("j_trigger");
    auto* trigger=reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&name);
    auto* root=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root)(mesh);
    if(!trigger||!root)return unavailable(__LINE__);
    Matrix target=multiply(display.root,socket);
    const auto hand=nativePhysicalHandTicket(epoch,display.side);
    const bool carrierOwned=nativeOwnedWeaponFrameKind(epoch,display.side,hand)==kind;
    if(carrierOwned){
        // The grip motor can lag the controller or rotate around the index finger.
        // Render the registered weapon frame used by the bore and mechanism.
        if(!readNativeWeaponDisplayFrame(epoch,display.side,hand,item,kind,target))return unavailable(__LINE__);
    }
    if(!rigidMatrix(target))return unavailable(__LINE__);
    Matrix local=target;unsigned parentKind=0;
    // Native Entity3D3639f0 composes local with node+f8 or entity+110.
    // Refuse an unsupported scaled parent; no guessed inverse is applied.
    auto* parentNode=triggerValue<void*>(mesh,0xf8);
    auto* parentEntity=triggerValue<void*>(mesh,0x110);
    if(parentNode||parentEntity){
        const Matrix parent=parentNode?triggerValue<Matrix>(parentNode,0x7c):triggerValue<Matrix>(parentEntity,0x88);
        if(!rigidMatrix(parent))return unavailable(__LINE__);
        local=multiply(inverseRigid(parent),target);parentKind=parentNode?1:2;
    }
    const Matrix savedLocal=triggerValue<Matrix>(mesh,0x48),savedTrigger=triggerValue<Matrix>(trigger,0x3c);
    // Registered multi-body carriers already position bones from native
    // physics bodies. Translating its mesh to the receiver applies world
    // placement a second time to the skinned geometry.
    Matrix pumpSurface;
    const bool nativePumpPlacement=kind==1&&sampleShotgunPumpSurface(epoch,item,pumpSurface);
    const bool nativePlacement=carrierOwned||nativePumpPlacement;
    if(nativePlacement)local=savedLocal;
    if(gunRenderPoseLease.active&&(gunRenderPoseLease.epoch!=epoch||gunRenderPoseLease.item!=item||gunRenderPoseLease.mesh!=reinterpret_cast<uintptr_t>(mesh)))restoreGunRenderPose();
    auto& lease=gunRenderPoseLease;lease.active=true;lease.epoch=epoch;lease.item=item;lease.mesh=reinterpret_cast<uintptr_t>(mesh);
    if(!nativePlacement)lease.model.update(savedLocal,local);
    lease.trigger.update(savedTrigger,triggerPose);
    const auto reset=reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated);
    const auto setMesh=reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_matrix);
    const auto setBone=reinterpret_cast<void (*)(void*,const Matrix*,bool)>(base+bvr::retail::node_set_matrix);
    const auto refresh=reinterpret_cast<void (*)(void*)>(base+bvr::retail::node_force_world_refresh);
    reset(mesh);if(!nativePlacement)setMesh(mesh,&local);setBone(trigger,&triggerPose,true);refresh(root);reset(mesh);
    if(nativePumpPlacement){
        NativeString namePump("j_pump");
        auto* node=reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&namePump);
        if(node){
            refresh(node);
            Matrix current;
            if(weaponSocketFrame(triggerValue<Matrix>(node,0x7c),current)){
                Matrix correction=multiply(inverseRigid(current),pumpSurface);
                // Bone coordinates are centimetres; the verified world bone
                // is uniformly scaled by 0.01. Newton positions are metres.
                for(unsigned index:{3u,7u,11u})correction.m[index]*=100.f;
                const Matrix original=triggerValue<Matrix>(node,0x3c);
                const Matrix corrected=multiply(original,correction);
                lease.pump.update(original,corrected);
                setBone(node,&corrected,true);refresh(node);reset(mesh);
            }
        }
    }
    if(kind==1&&physicalSourceInput.active){
        NativeString pumpName("j_pump");
        auto* pump=reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&pumpName);
        Matrix surface;
        if(pump&&sampleShotgunPumpSurface(epoch,item,surface)){
            refresh(pump);
            const auto& bone=triggerValue<Matrix>(pump,0x7c);
            float x=bone.m[3]-surface.m[3],y=bone.m[7]-surface.m[7],z=bone.m[11]-surface.m[11];
            const float error=std::sqrt(x*x+y*y+z*z);
            static float peak=0;static unsigned samples=0;
            if(samples++<2||error>peak+.001f)log("Presented shotgun pump: sample=%u step=%llu error=%g bone=(%g,%g,%g) surface=(%g,%g,%g) mesh=(%g,%g,%g)",samples,static_cast<unsigned long long>(display.step),error,bone.m[3],bone.m[7],bone.m[11],surface.m[3],surface.m[7],surface.m[11],target.m[3],target.m[7],target.m[11]);
            peak=std::max(peak,error);
        }
    }
    const float rootError=nativePlacement?triggerMatrixError(triggerValue<Matrix>(mesh,0x48),savedLocal):
        triggerMatrixError(triggerValue<Matrix>(mesh,0x88),target);
    const float boneError=triggerMatrixError(triggerValue<Matrix>(trigger,0x3c),triggerPose);
    const bool valid=rootError<=.0002f&&boneError<=.0002f;
    if(!valid){
        if(!nativePlacement){setMesh(mesh,&savedLocal);lease.model.wrote(savedLocal);}
        setBone(trigger,&savedTrigger,true);refresh(root);reset(mesh);
        lease.trigger.wrote(savedTrigger);
    }
    static unsigned samples=0,failures=0;
    if((weaponFireSessionProbe()||physicalSourceInput.active)&&(samples++<2||(!valid&&failures++<4)))
        log("Native coordinated gun display: kind=%u valid=%d parent=%u rootError=%g triggerError=%g step=%llu",kind,valid,parentKind,rootError,boneError,static_cast<unsigned long long>(display.step));
    return valid;
}
bool beginScriptGunDisplayFrame(){
    if(!allowed()||gunRenderDepth==UINT_MAX)return false;
    ++gunRenderDepth;return true;
}
void endScriptGunDisplayFrame(){
    if(!owner()||!gunRenderDepth)return;
    if(--gunRenderDepth)return;
    sampleNativeSkinProbe();           // R37 U5 fixture probe (inactive unless configured)
    // R23b: held parts drawn on the tracked hand go back to their Newton pose.
    restoreNativeHeldRenderShifts();
    restoreNativeLatchedSubmeshes();   // R37 debug pass 1: latched displays' body-drawn submeshes
    if(gunRenderPoseLease.active){
        observeGunTriggerRender();gunObservedBeforeRestore=true;restoreGunRenderPose();
    }
}
bool physicalReleaseMotion(uint64_t epoch,unsigned side,Vec3 point,Vec3& velocity,Vec3& angular,ThrowReport* report) {
    return physicalReleaseMotionForHand(epoch,side,point,velocity,angular,report);
}
float stickyGripSqueeze(unsigned side,float raw){
    if(side>1||!interaction())return raw;
    if(stickyGrips[side].holding())return 1.f;
    // R88i P1 #9 (hold_freeze.h): the native hold kept through a headset input loss reads closed until its
    // fresh close. The presenter samples before this render's stickyFilter, so the record is read directly.
    return std::isfinite(raw)?holdFreezeGrip(side,raw):raw;
}
bool holdFreezeActive(uint64_t epoch){return holdFreezeActiveImpl(epoch);}
bool beginSuspensionHoldFreeze(){return beginSuspensionHoldFreezeImpl();}
bool holdFreezeAuthority(uint64_t epoch){return holdFreezeAuthorityImpl(epoch);}
bool holdFreezeKeepsHold(uint64_t epoch,unsigned side){return scriptHoldFrozen(epoch,side);}
// R88v (holdfreezesuspend on 1916/1917, runtime log "Held release reason ... interaction=0" at native_physics.cpp:4539
// one step before the render): the journal / item box / pause menu turns world interaction off inside the update, and
// the hold step released the held gun/grenade before the render reached beginSuspensionHoldFreeze, so the freeze found
// no hold to keep. The hold step now begins the SAME freeze, under the render's own suspension terms (pause, a scene
// that leaves stereo, an inventory that blocks stereo: runtime.cpp renderAll "desired"), before it judges authority.
// The bag (inventory with bag_open keeps stereo) and input loss are unaffected; the conditions inside the begin
// (motion input, playing, world ready, no death clip, no scene hands, a hold exists) are unchanged.
bool beginGameplaySuspensionHoldFreeze(uint64_t epoch){
    if(!allowed()||epoch!=lifecycle.epoch||!bvr_world_ready(&lifecycle))return false;
    const bool suspended=lifecycle.pause||!bvr_scene_allows_stereo(&lifecycle)||bvr_inventory_blocks_stereo(&lifecycle);
    return suspended&&beginSuspensionHoldFreezeImpl();
}
bool holdFreezeMechanismFrozen(uint64_t epoch,unsigned side){return holdFreezeMechanismFrozenImpl(epoch,side);}
bool holdFreezeMechanismSettling(uint64_t epoch,unsigned side){return holdFreezeMechanismSettlingImpl(epoch,side);}
bool scriptItemHandCordPose(uint64_t epoch,unsigned side,unsigned& clip) {
    clip=0;const auto now=GetTickCount64();
    if(side>1||!interaction()||epoch!=lifecycle.epoch||!cordFrame.valid||!cordFrame.held||!cordFrame.itemHand||
       cordFrame.side!=side||cordFrame.epoch!=epoch||now<cordFrame.stamp||now-cordFrame.stamp>100)return false;
    clip=cordFrame.itemClip;return true;
}
int scriptHandTool(uint64_t epoch,unsigned side) {
    if(side>1||!interaction()||epoch!=lifecycle.epoch)return -1;
    const auto& t=toolFrames[side];
    // Inventory debit removes the native equipped entity, but must not rebuild
    // the physical hand while it owns the lit flare. An explicitly equipped
    // different tool retains precedence and follows normal lease cleanup.
    const unsigned ownedKind=nativeInventoryHandTool(epoch,side,controllerGeneration);
    const unsigned kind=t.kind?t.kind:ownedKind;
    ControllerFrame frame;const auto now=GetTickCount64();
    if(kind&&kind==ownedKind){
        OwnedControllerPose owned;
        if(controllers.readOwnedPose(epoch,lifecycle.world,controllerGeneration,side,now,owned))return static_cast<int>(kind);
    }
    if(!kind) {
        if(side==cordFrame.side&&cordFrame.valid&&cordFrame.held&&cordFrame.epoch==epoch&&
           now>=cordFrame.stamp&&now-cordFrame.stamp<=100&&
           controllers.read(epoch,lifecycle.world,controllerGeneration,side,now,frame))
            return static_cast<int>(HandTool::LanternCord);
        return 0;
    }
    // A held mechanism's grip survives a short host stall (mechanismHoldGrace).
    const uint64_t toolAge=mechanismHoldLive(epoch,side,now)?mechanismHoldGrace:100;
    // R87 (held_tool_gap.h): a live native hold keeps its tool through a host stall, and after a
    // >100 ms controller gap a finger resting on the trigger (neutralRequired) no longer retires it:
    // the hold's owned pose continues. A publisher that stopped (insertion/consumption) still expires.
    const bool held=nativeHeldGripTicket(epoch,side)!=0;
    if(t.epoch!=epoch||t.generation!=controllerGeneration||now<t.stamp||
       !toolFrameLive(now-t.stamp,toolAge,held,t.sample,toolPublicationSample)||
       !(readMechanismInput(epoch,side,now,true,frame)||(held&&readHeldHandFrame(epoch,side,now,frame))))return -1;
    return static_cast<int>(kind);
}
void publishHolsterGuideEyes(const BvrLifecycle& scene,const Matrix (&eyes)[2],const Matrix& trackingOrigin) {
    for(unsigned i=0;i<2;++i)holsterGuideEyes.eye[i]={eyes[i].m[3],eyes[i].m[7],eyes[i].m[11]};
    const Vec3 axis{trackingOrigin.m[0],trackingOrigin.m[4],trackingOrigin.m[8]};
    holsterGuideEyes.clearance=.12f*gameplayMetric.unitsPerMetre*std::sqrt(dot(axis,axis));
    holsterGuideEyes.epoch=scene.epoch;
    holsterGuideEyes.world=scene.world;
    holsterGuideEyes.stamp=GetTickCount64();
}
void sampleScriptControllers(const XrRuntime& xr,const Matrix& worldFromLocal,float nativeYaw) {
    ++toolPublicationSample;
    if(allowed()&&bvr_world_ready(&lifecycle))observeNativeWeaponPause(lifecycle.epoch,nativeGamePaused116());
    if(!(interaction()||bagInputAllowed())||!xr.focused()||!xr.shouldRender()||!xr.headValid()){clearControllerSnapshots();return;}
    controllerGeneration=xr.inputGeneration();
    controllers.context(lifecycle.epoch,lifecycle.world,controllerGeneration);
    Matrix localGrips[2];bool validGrips[2]{};
    for(unsigned side=0;side<2;++side) {
        const auto& input=xr.hand(side);Matrix grip;
        if(!input.gripValid||!input.triggerActive||!input.squeezeActive||!poseMatrix(
           {input.grip.orientation.x,input.grip.orientation.y,input.grip.orientation.z,input.grip.orientation.w},
           {input.grip.position.x,input.grip.position.y,input.grip.position.z},grip)){
            centeredGrips[side].clear();
            controllers.discard(side);
            // R87 S1: a held item whose hand lost its pose while the grip/trigger input is live keeps a
            // release-only pose at the last valid grip, so letting go over a deposit zone still stows.
            // (A short grace after the hold ends lets the deposit route read the release; notePoseGap.)
            if(!input.gripValid&&input.triggerActive&&input.squeezeActive&&interaction())
                controllers.notePoseGap(side,GetTickCount64(),xr.displayTime(),stickyFilter(side,input.squeeze,GetTickCount64()),
                    nativeHeldGripTicket(lifecycle.epoch,side)!=0);
            else controllers.endPoseGap(side);
            observeNativeInventoryPoseSource(side,lifecycle.epoch,lifecycle.world,controllerGeneration,0,0,false,0);
            continue;
        }
        const Vec3 velocity=gameplayMetric.toWorldUnits({input.gripLinearVelocity.x,input.gripLinearVelocity.y,input.gripLinearVelocity.z});
        const Vec3 angular{input.gripAngularVelocity.x,input.gripAngularVelocity.y,input.gripAngularVelocity.z};
        localGrips[side]=grip;validGrips[side]=true;
        // Bag laser (decision B-10): this hand's OpenXR aim pose in world space.
        {Matrix aim;
         if(input.aimValid&&poseMatrix({input.aim.orientation.x,input.aim.orientation.y,input.aim.orientation.z,input.aim.orientation.w},
             {input.aim.position.x,input.aim.position.y,input.aim.position.z},aim))
             aimFrames[side]={multiply(worldFromLocal,gameplayMetric.trackingPose(aim)),GetTickCount64(),lifecycle.epoch,true};
         else aimFrames[side]={};}
        if(side==0&&nativeFineCylinderDiagnostic119()) {
            const auto snapshot=controllers.observe(lifecycle.epoch,lifecycle.world,controllerGeneration,side);
            const auto stamp=GetTickCount64();static unsigned reports=0;
            if(snapshot.prediction&&stamp>=snapshot.milliseconds&&stamp-snapshot.milliseconds>100&&reports++<12){
                log("Fine controller gap119: age=%llu neutral=%d squeeze=%g prediction=%lld next=%lld",
                    static_cast<unsigned long long>(stamp-snapshot.milliseconds),snapshot.neutralRequired,input.squeeze,
                    static_cast<long long>(snapshot.prediction),static_cast<long long>(xr.displayTime()));
                if(privateInputTiming143())inputTiming143().visitGap(lifecycle.epoch,[](unsigned group,unsigned index,const InputEvent143& event){
                    log("Private input interval143: group=%u index=%u stage=%u start=%llu end=%llu detail=%llu",group,index,event.stage,
                        static_cast<unsigned long long>(event.start),static_cast<unsigned long long>(event.end),static_cast<unsigned long long>(event.detail));
                });
            }
        }
        const auto now=GetTickCount64();
        // R23: every consumer of this sample sees the sticky-filtered grip.
        const float squeeze=stickyFilter(side,input.squeeze,now);
        const auto previous=controllers.observe(lifecycle.epoch,lifecycle.world,controllerGeneration,side);
        const bool pendingAim950=input.trigger>=.72f&&squeeze>=.72f&&
            xr.displayTime()>previous.prediction&&pendingOwnedGunAim950(lifecycle.epoch,side,now);
        // A neutral trigger is required before a new shot. An uninterrupted
        // accepted grip need not be released solely because Newton ran long.
        const bool continuing=previous.context&&previous.ticket&&!previous.neutralRequired&&
            xr.displayTime()>previous.prediction&&input.trigger<.28f&&(
            (squeeze>=.72f&&gunGripContinuesAfterGap(lifecycle.epoch,side,controllerGeneration,previous.milliseconds,now))||
            // A held mechanism keeps its grip through the stall (see mechanismHoldGrace).
            (squeeze>=.28f&&mechanismHoldLive(lifecycle.epoch,side,now))||
            // User 2026-11-10: a held health item rides through a stall as a
            // held gun does (1120: a 546 ms stall froze the bandage history).
            (squeeze>=.28f&&healthHoldContinues(lifecycle.epoch,side)));
        EntityIdentity centerOwner;uint64_t centerBody=0;
        if(centeredGrips[side].pending()&&nativeHeldEntityIdentity(lifecycle.epoch,side,centerOwner))centerBody=nativeHeldGripTicket(lifecycle.epoch,side);
        const bool centered=centeredGrips[side].sample(lifecycle.epoch,lifecycle.world,controllerGeneration,
            centerBody,centerOwner,now,true,squeeze,input.trigger);
        controllers.publish(side,now,xr.displayTime(),worldFromLocal,gameplayMetric.trackingPose(grip),input.trigger,squeeze,
            input.gripLinearVelocityValid?&velocity:nullptr,input.gripAngularVelocityValid?&angular:nullptr,
            nativePhysicalToolsEnabled()||carriesBag(lifecycle.epoch,side),
            centered||continuing||gunRestore325.continuing(lifecycle.epoch,lifecycle.world,side,controllerGeneration,now)||
            pauseGunResumePending(side,now)||holdFreezeMechanismResuming(side),pendingAim950);   // R88j: as a post-pause gun grip
        ControllerFrame observed;
        const bool accepted=controllers.read(lifecycle.epoch,lifecycle.world,controllerGeneration,side,GetTickCount64(),observed);
        if(accepted&&pendingAim950)
            weaponTrigger.input.resumeNativeAim(lifecycle.epoch,controllerGeneration,uint64_t(side)+1,now);
        if(privateInputTiming143()&&previous.context&&!previous.neutralRequired&&!accepted&&xr.displayTime()>previous.prediction){
            static unsigned reports550=0;
            if(reports550++<16)log("Gun input neutral550: side=%u age=%llu previous=%lld next=%lld trigger=%g squeeze=%g continuing=%d",
                side,static_cast<unsigned long long>(now>=previous.milliseconds?now-previous.milliseconds:UINT64_MAX),
                static_cast<long long>(previous.prediction),static_cast<long long>(xr.displayTime()),input.trigger,input.squeeze,continuing);
        }
        observeNativeInventoryPoseSource(side,lifecycle.epoch,lifecycle.world,controllerGeneration,
            accepted?observed.ticket:0,accepted?observed.prediction:0,accepted,accepted?observed.squeeze:0);
    }
    const auto& p=xr.headPose();Matrix head;
    if(!poseMatrix({p.orientation.x,p.orientation.y,p.orientation.z,p.orientation.w},
                   {p.position.x,p.position.y,p.position.z},head)){bodySlots.clear();locomotionMove.clear();sprintGesture.clear();locomotionTurn.clear();jumpPress.reset();crouchPress.reset();heldButtons.clear();return;}
    const Matrix worldHead=multiply(worldFromLocal,gameplayMetric.trackingPose(head));
    publishHeadView(xr,worldHead);
    float waistYaw=0;const bool waistValid=xr.waistHeading(waistYaw);
    bodySlots.sample(lifecycle.epoch,lifecycle.world,controllerGeneration,xr.displayTime(),GetTickCount64(),worldFromLocal,
        head,validGrips[0]?&localGrips[0]:nullptr,validGrips[1]?&localGrips[1]:nullptr,
        115u,waistValid,waistYaw); // Shoulders, revolver hip and (R87e) both chest zones, also in controller-only mode.
    Matrix body;float unusedRadius=0;const auto now=GetTickCount64();
    const bool bodyValid=bodySlots.read(lifecycle.epoch,lifecycle.world,controllerGeneration,3,now,body,unusedRadius);
    locomotionMove.context(lifecycle.epoch,lifecycle.world,controllerGeneration);
    const auto& left=xr.hand(0);const auto& right=xr.hand(1);
    const bool roleReady=movementHand.admit(xr.displayTime(),left.stickActive&&left.gripValid,left.stick.x,left.stick.y,
        right.stickActive&&right.gripValid,right.stick.x,right.stick.y);
    const auto& movement=xr.hand(movementHand.movement());
    Matrix worldGrips[2];
    for(unsigned side=0;side<2;++side)if(validGrips[side])worldGrips[side]=multiply(worldFromLocal,gameplayMetric.trackingPose(localGrips[side]));
    float selectedYaw=0;
    Matrix waist=identity();waist.m[0]=waist.m[10]=std::cos(waistYaw);
    waist.m[2]=std::sin(waistYaw);waist.m[8]=-waist.m[2];waist=multiply(worldFromLocal,waist);
    const bool headingValid=movementHeading(movementDirection,bodyValid?&body:nullptr,&worldHead,
        validGrips[0]?&worldGrips[0]:nullptr,validGrips[1]?&worldGrips[1]:nullptr,selectedYaw,waistValid?&waist:nullptr);
    locomotionMove.publish(now,xr.displayTime(),roleReady&&headingValid&&movement.stickActive&&movement.gripValid,
        movement.stick.x,movement.stick.y,selectedYaw,nativeYaw);
    EntityIdentity secondaryOwner;
    // Decision A-6 (B = cylinder button while the revolver is held, sprint
    // moved to double-tap-forward in that context) is withdrawn by the user
    // (R28, 2026-11-14): B is Run with or without the revolver, on its usual
    // controller, and the sprint mode is the user's own setting.
    const bool revolverContext=false;
    revolverSprintContext=false;
    sprintGesture.sample(lifecycle.epoch,lifecycle.world,controllerGeneration,xr.displayTime(),now,
        roleReady&&(doubleTapSprint||revolverContext)&&headingValid&&movement.stickActive&&movement.gripValid&&interaction()&&!nativeGamePaused116(),
        movement.stick.x,movement.stick.y);
    locomotionTurn.context(lifecycle.epoch,lifecycle.world,controllerGeneration);
    const auto& turning=xr.hand(movementHand.turning());
    locomotionTurn.publish(now,xr.displayTime(),roleReady&&turning.stickActive&&turning.gripValid,turning.stick.x);
    const unsigned secondarySide=revolverContext?scriptGunPhysicalHand(lifecycle.epoch,0):1;
    const auto& secondary=xr.hand(secondarySide<2?secondarySide:1);
    const bool leftRevolver=revolverContext&&secondarySide==0;
    hintLeftRevolver=leftRevolver;
    const int rawJumpSignal=digitalBindings.signal(DigitalBindings::Primary,leftRevolver);
    const int crouchSignal=digitalBindings.signal(DigitalBindings::Crouch,leftRevolver);
    const int rawSecondarySignal=digitalBindings.signal(DigitalBindings::Secondary,leftRevolver);
    // R18 holster placement owns A (save) and B (cancel) while it runs; they
    // neither jump nor work the cylinder then. The state is stepped from the
    // script update (stepHolsterPlacementScript), which also serves histories.
    placementCancelDown=rawSecondarySignal==1;
    placementConfirmSignal=digitalBindings.signal(DigitalBindings::Primary);
    const bool placing=holsterPlacement.active&&!lifecycle.pause&&!lifecycle.inventory;
    const int jumpSignal=placing?-1:rawJumpSignal;
    const int secondarySignal=placing?-1:rawSecondarySignal;
    const bool jumpActive[3]{jumpSignal>=0,false,false},jumpDown[3]{jumpSignal==1,false,false};
    jumpPress.sample(lifecycle.epoch,controllerGeneration,xr.displayTime(),now,true,jumpActive,jumpDown);
    const bool crouchActive[3]{crouchSignal>=0,false,false},crouchDown[3]{crouchSignal==1,false,false};
    crouchPress.sample(lifecycle.epoch,controllerGeneration,xr.displayTime(),now,true,crouchActive,crouchDown);
    weaponSecondary.sample(lifecycle.epoch,lifecycle.world,controllerGeneration,xr.displayTime(),now,
        secondarySide<2&&secondary.gripValid&&!nativeGamePaused116(),secondarySignal>=0,secondarySignal==1,
        revolverContext,secondaryOwner,secondarySide);
    const bool heldActive[2]{false,crouchSignal>=0},heldDown[2]{false,crouchSignal==1};
    heldButtons.sample(lifecycle.epoch,lifecycle.world,controllerGeneration,now,xr.displayTime(),heldActive,heldDown);
}
namespace { bool inventoryProbeInput=false;BvrLifecycle inventoryProbeView{}; }
bool beginInventoryProbeInput(){
    wchar_t option[4]{};
    const bool flare=GetEnvironmentVariableW(L"BUNKER_VR_FLARE_HANDOFF_PROBE",option,4)==1&&option[0]==L'1';
    const bool round=GetEnvironmentVariableW(L"BUNKER_VR_ROUND_HANDOFF_PROBE",option,4)==1&&option[0]==L'1';
    const bool privatePose=GetEnvironmentVariableW(L"BUNKER_VR_CONTACT_WORLD_PROBE",option,4)==1&&option[0]==L'1';
    const bool recovery=GetEnvironmentVariableW(L"BUNKER_VR_ROUND_RECOVERY_PROBE",option,4)==1&&option[0]==L'1';
    if(!allowed()||inventoryProbeInput||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||
       (!flare&&!round&&!privatePose&&!recovery))return false;
    inventoryProbeInput=true;return true;
}
void endInventoryProbeInput(){inventoryProbeInput=false;}
bool probeScriptLanternGrip(uint64_t epoch) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_FLARE_GRIP_PROBE",flag,4)!=1||flag[0]!=L'1'||
       epoch!=lifecycle.epoch||!roundInputProbe(true))return false;
    struct Restore {~Restore(){roundInputProbe(false);}} restore;
    Matrix root,ring,idle[6],world[6];Vec3 finger;
    if(!readNativeToolRoot(epoch,1,static_cast<unsigned>(HandTool::LanternCord),root)||
       !readNativeHandPoint(epoch,1,1,finger)||!lanternPullRingPose(root,ring)||
       !authoredCordPose(0,0,idle)||!cordWorldFrames(lanternCordParent,idle,world))return false;
    Matrix lantern=identity();const Vec3 rest=transform(world[5],lanternRingCenter);
    lantern.m[3]=finger.x-rest.x;lantern.m[7]=finger.y-rest.y;lantern.m[11]=finger.z-rest.z;
    const Matrix parent=multiply(lantern,lanternCordParent);const EntityIdentity owner{1,78,9};
    auto step=[&](float pinch,unsigned expected){
        return publishRoundInput(lantern,0,pinch,0,&root)&&
            updateLanternCord(epoch,&owner,true,&lantern,&parent)==expected;
    };
    if(!step(0,0)||!step(1,1))return false;
    for(unsigned i=0;i<20;++i) {
        if(!step(1,1)||!cordWorldFrames(parent,cordFrame.local,world))return false;
        for(unsigned k=0;k<16;++k)if(std::fabs(world[5].m[k]-ring.m[k])>.00003f)return false;
    }
    const Vec3 heldCenter=transform(world[5],lanternRingCenter);
    if(!step(0,0)||!cordWorldFrames(parent,cordFrame.local,world))return false;
    const Vec3 releasedCenter=transform(world[5],lanternRingCenter),delta=subtract(heldCenter,releasedCenter);
    if(dot(delta,delta)>1e-9f||!step(1,1))return false;
    return true;
}
const BvrLifecycle* scriptLifecycle() {
    if(!allowed())return nullptr;
    if(!inventoryProbeInput)return &lifecycle;
    // No real XR session is claimed and no production lifecycle field changes.
    inventoryProbeView=lifecycle;
    bvr_after_end_frame(&inventoryProbeView,true);
    bvr_observe_neutral(&inventoryProbeView,true,true);
    return &inventoryProbeView;
}
void* scriptPlayerCamera() {return allowed() && lifecycle.entered?playerCamera:nullptr;}
uint64_t scriptExecutionScope(){return allowed()?currentExecution:0;}
float scriptSubtitleDistance(){return allowed()?uiDistances.subtitle():.75f;}
bool scriptBagPose(Matrix& pose,unsigned& side){
    if(!bagPoseRead(pose,side))return false;
    Matrix drawn{};
    if(bagDisplay.epoch==lifecycle.epoch&&readNativeHintTargetFrame(bagDisplay.epoch,bagDisplay.mesh,nullptr,drawn)&&rigidMatrix(drawn))pose=drawn;
    return true;
}
Vec3 scriptBagDrawnPoint(Vec3 point){
    Matrix drawn;unsigned side=2;
    if(!scriptBagPose(drawn,side)||!rigidMatrix(bagVisuals.placement))return point;
    return transform(drawn,transform(inverseRigid(bagVisuals.placement),point));
}
bool scriptBagLaser(Vec3& from,Vec3& to){
    const auto now=GetTickCount64();
    if(!allowed()||!lifecycle.bag_open||bagVisuals.epoch!=lifecycle.epoch||!bagVisuals.laserStamp||now<bagVisuals.laserStamp||now-bagVisuals.laserStamp>100)return false;
    from=bagVisuals.from;to=bagVisuals.to;return true;
}
bool scriptBagCraftRing(Vec3& anchor,float& progress){
    const auto now=GetTickCount64();
    if(!allowed()||!lifecycle.bag_open||bagVisuals.epoch!=lifecycle.epoch||!bagVisuals.ringStamp||now<bagVisuals.ringStamp||now-bagVisuals.ringStamp>100)return false;
    anchor=bagVisuals.ring;progress=bagVisuals.progress;return true;
}
bool scriptPourPreview(Vec3& anchor,Vec3& normal){
    const auto now=GetTickCount64();
    if(!allowed()||lifecycle.bag_open||pourPreview.epoch!=lifecycle.epoch||!pourPreview.stamp||now<pourPreview.stamp||now-pourPreview.stamp>100)return false;
    anchor=pourPreview.anchor;normal=pourPreview.normal;return true;
}
// R86 save-lamp ring (state and publisher beside publishBagVisuals).
bool scriptWorldRing(Vec3& anchor,float& progress){
    const auto now=GetTickCount64();
    if(!allowed()||lifecycle.bag_open||worldRing.epoch!=lifecycle.epoch||!worldRing.stamp||now<worldRing.stamp||now-worldRing.stamp>100)return false;
    anchor=worldRing.anchor;progress=worldRing.progress;return true;
}
bool scriptDesktopMirrorEnabled(){return allowed()&&desktopMirrorPreference;}
bool scriptDoorHandTarget(uint64_t epoch,unsigned side,Matrix& target){
    if(side>1)return false;
    auto& anchor=doorHandAnchors983[side];const auto now=GetTickCount64();
    ControllerFrame input;
    if(!allowed()||!interaction()||epoch!=lifecycle.epoch||anchor.epoch!=epoch||
       anchor.world!=lifecycle.world||anchor.generation!=controllerGeneration||
       !anchor.stamp||now<anchor.stamp||now-anchor.stamp>mechanismHoldGrace||
       !readMechanismInput(epoch,side,now,true,input)||input.squeeze<.28f){
        anchor={};clearDoorHandWrapper991(side);return false;
    }
    target=anchor.target;return true;
}
uintptr_t scriptDoorHandWrapper(unsigned side){
    if(side>1)return 0;
    const uint64_t stamp=doorHandWrapperStamp991[side].load();
    const uint64_t now=GetTickCount64();
    if(!stamp||now<stamp||now-stamp>100){
        // An anchor that simply stopped being refreshed is a release too.
        const uintptr_t stale=doorHandWrapper991[side].load();
        if(stamp&&stale){
            doorHandReleased[side]=stale;doorHandReleasedFrame[side]=doorHandFrame1050[side].load();
            doorHandWrapper991[side]=0;doorHandWrapperStamp991[side]=0;doorHandFrame1050[side]=0;doorHandFrameStamp1050[side]=0;
        }
        return 0;
    }
    // Holding it again: the lingering release exclusion is superseded.
    return doorHandWrapper991[side].load();
}
uintptr_t scriptDoorHandReleasedWrapper(unsigned side){return side<2?doorHandReleased[side].load():0;}
uintptr_t scriptDoorHandReleasedFrame(unsigned side){return side<2?doorHandReleasedFrame[side].load():0;}
void clearScriptDoorHandReleased(unsigned side){if(side<2){doorHandReleased[side]=0;doorHandReleasedFrame[side]=0;}}
// R28: a released reseated item uses the same until-clear exclusion.
void setScriptHandReleased(unsigned side,uintptr_t wrapper){if(side<2&&wrapper){doorHandReleased[side]=wrapper;doorHandReleasedFrame[side]=0;}}
unsigned scriptDoorHandCapsule(unsigned side){
    if(side>1)return 0;
    const uint64_t stamp=doorHandCapsuleStamp[side].load(),now=GetTickCount64();
    return stamp&&now>=stamp&&now-stamp<=100?doorHandCapsule[side].load():0u;
}
uintptr_t scriptDoorHandFrameWrapper(unsigned side){
    if(side>1||!scriptDoorHandWrapper(side))return 0;
    const uint64_t stamp=doorHandFrameStamp1050[side].load();
    const uint64_t now=GetTickCount64();
    if(!stamp||now<stamp||now-stamp>100)return 0;
    return doorHandFrame1050[side].load();
}
bool scriptMotionInputEnabled(){return motionInputEnabled();}
unsigned scriptVignetteMode(){return vignetteValue();}
unsigned scriptMovementHand(){return movementHandSetting();}
bool scriptMovementRolesReady(){return motionInputEnabled()&&movementHand.ready();}
bool scriptSmaaDesired(){return allowed()&&aaMode==2;}
bool scriptSmaaArmed(){return scriptSmaaDesired()&&smaaReady&&smaaArmed;}
void scriptSmaaReadiness(bool ready){smaaReady=ready&&scriptSmaaDesired();if(!smaaReady)smaaArmed=false;}
bool scriptSmoothTurning(){return allowed()&&locomotionTurn.setting()==0;}
bool scriptWeaponPreviewCamera(Matrix& camera) {
    if(shellInspectionStamp&&GetTickCount64()-shellInspectionStamp<=100&&
       shellInspectionEpoch==lifecycle.epoch&&privatePhysicalRoundSourceFrame()){
        camera=shellInspectionCamera;
        return true;
    }
    if(readGunTriggerInspectCamera(camera))return true;
    if(!weaponPreviewImageEpoch||weaponPreviewImageEpoch!=lifecycle.epoch||
       !weaponPreviewEnabled()||!bvr_world_ready(&lifecycle))return false;
    camera=weaponPreviewCamera;return true;
}
unsigned consumeStereoImageRequest(unsigned& pairs) {
    const unsigned value=stereoImageRequested;
    pairs=stereoImagePairCount;stereoImageRequested=0;stereoImagePairCount=1;
    return value;
}
void privateStereoEdgeGlow(unsigned eye,bool before) {
    if(edgeGlow.epoch!=lifecycle.epoch||!privateStereoEnabled())return;
    if(lifecycle.step<edgeGlow.step||lifecycle.step-edgeGlow.step>1)return;
    // Map-specific script updates can run before the lifecycle module publishes
    // the next step. Never extend a probe over more than that one update.
    void* part=privateResolveEdgePart(edgeGlow.part,edgeGlow.parent);
    if(!part||nativeRead<EntityIdentity>(part,0xa8)!=edgeGlow.part){
        if(before)log("Private edge probe rejected: reason=submesh identity eye=%u",eye);
        return;
    }
    void* effects=privateEdgeEffectHandler();
    if(!effects||nativeRead<uintptr_t>(effects,0)!=base+bvr::retail::effect_handler_vtable){
        if(before)log("Private edge probe rejected: reason=effect handler eye=%u",eye);
        return;
    }
    struct Queue {int count=-1;bool present=false;};
    const auto queued=[&] {
        const auto begin=nativeRead<uintptr_t>(effects,0x198),end=nativeRead<uintptr_t>(effects,0x1a0);
        Queue result;
        if(end<begin||(end-begin)%sizeof(EntityIdentity)!=0||(end-begin)/sizeof(EntityIdentity)>1024)return result;
        result.count=static_cast<int>((end-begin)/sizeof(EntityIdentity));
        for(auto at=begin;at<end;at+=sizeof(EntityIdentity))
            if(copyEntityIdentity(reinterpret_cast<void*>(at))==edgeGlow.part){result.present=true;break;}
        return result;
    };
    const auto initial=queued();
    if(before&&edgeGlow.replay) {
        // Script-facing AddEdgeGlowObject for cSubMeshEntity. Thunk adjusts
        // the receiver by 0x150 and keeps the native effect queue authoritative.
        using AddGlow=void (*)(void*,void*,const float*,float,float,float);
        const float orange[]{1.f,.55f,0.f,1.f};
        reinterpret_cast<AddGlow>(base+bvr::retail::add_mesh_edge_glow)(effects,part,orange,.90f,.30f,100.f);
    }
    const auto current=queued();
    log("Private edge glow: step=%llu eye=%u before=%d replay=%d count=%d now=%d initial=%d present=%d publishStep=%llu",
        static_cast<unsigned long long>(lifecycle.step),eye,before,edgeGlow.replay,initial.count,current.count,
        initial.present,current.present,static_cast<unsigned long long>(edgeGlow.step));
}
int consumeShellLoadingImage(){
    const int stage=shellImageRequested;
    shellImageRequested=-1;
    return stage;
}
bool consumeScriptMenuImage(){if(!allowed())return false;bool requested=(lifecycle.pause||lifecycle.inventory)&&menuImageRequested;
    requested=requested||(healthPreviewEnabled()&&bvr_world_ready(&lifecycle)&&healthPreviewImageEpoch==lifecycle.epoch&&healthPreviewImageEpoch!=0);
    requested=requested||(weaponPreviewEnabled()&&bvr_world_ready(&lifecycle)&&weaponPreviewImageEpoch==lifecycle.epoch&&weaponPreviewImageEpoch!=0);
    menuImageRequested=false;healthPreviewImageEpoch=0;weaponPreviewImageEpoch=0;return requested;}
int consumeScriptFuelImage(){if(!allowed())return -1;int value=fuelImageRequested;fuelImageRequested=-1;return fuelVisualEnabled()?value:-1;}
uint64_t testVibrationStart=0;unsigned testVibrationStep=0;
void requestTestVibration(){if(allowed()){testVibrationStart=GetTickCount64();testVibrationStep=0;log("Haptic test requested from VR settings");}}
// Read-only test observation: accepted haptic requests per hand and cue, and
// a live zone buzz source. Background tests have no OpenXR output to read.
unsigned hapticAccepted[2][4]{};
// R37 U6 (L15): rolling bounded haptic summary (haptic_log_window.h); the first 12 detailed
// request/output lines are kept as before.
HapticLogWindow hapticLogWindow;
void logHapticWindow(){
    HapticLogWindow::Counts c;uint64_t span=0;
    if(!hapticLogWindow.take(GetTickCount64(),c,span))return;
    log("Haptic summary: spanMs=%llu left ready=%u/%u confirm=%u/%u strong=%u/%u out=%u peak=%.2f right ready=%u/%u confirm=%u/%u strong=%u/%u out=%u peak=%.2f (accepted/refused) n=%u",
        static_cast<unsigned long long>(span),c.accepted[0][1],c.refused[0][1],c.accepted[0][2],c.refused[0][2],c.accepted[0][3],c.refused[0][3],c.output[0],c.peak[0],
        c.accepted[1][1],c.refused[1][1],c.accepted[1][2],c.refused[1][2],c.accepted[1][3],c.refused[1][3],c.output[1],c.peak[1],hapticLogWindow.summaries);
}
unsigned privateHapticCount(unsigned side,unsigned cue){
    return physicalRoundSourceProbe()&&side<2&&cue<4?hapticAccepted[side][cue]:0;
}
bool privateZoneBuzz(unsigned side,unsigned route){
    return physicalRoundSourceProbe()&&shoulderBuzz.live(GetTickCount64(),side,route);
}
void queueScriptHaptic(uint64_t epoch,uint64_t input,unsigned side,HapticCue cue,bool protect) {
    if(!allowed()||epoch!=lifecycle.epoch||!bvr_world_ready(&lifecycle)||
       (cue==HapticCue::Ready&&!bvr_world_interaction_enabled(&lifecycle)))return;
    const bool accepted=interactionHaptics.queue(epoch,input,GetTickCount64(),side,cue,protect);
    if(accepted&&side<2&&unsigned(cue)<4)++hapticAccepted[side][unsigned(cue)];
    hapticLogWindow.request(GetTickCount64(),side,unsigned(cue),accepted);   // R37 U6 (L15) rolling summary
    static unsigned reports=0;
    if(reports<12){++reports;log("Haptic request: side=%u cue=%u accepted=%d epoch=%llu input=%llu",side,unsigned(cue),accepted,epoch,input);}
}
void flushScriptHaptics(XrRuntime* xr) {
    if(!owner()){if(xr)xr->stopHaptics();return;}
    logHapticWindow();
    // Menu calibration remains available while gameplay is paused. Process
    // the value-only request on the same owner that samples OpenXR input.
    if(allowed()&&xr) {
        xr->setFingerTracking(fingerTrackingPreference);
        xr->setAnalogRoles(analogRolesRequested,analogRolesIdle);
        analogRolesApplied=xr->appliedAnalogRoles();
        xr->setGazeEnabled(foveation::enabled());
        if(waistCalibrationRequested){
            const auto now=GetTickCount64();
            if(now>=waistCalibrationRequested&&now-waistCalibrationRequested<=1000){xr->resetWaistCalibration();locomotionMove.clear();sprintGesture.clear();}
            waistCalibrationRequested=0;
        }
        bool capable=xr->focused()&&xr->shouldRender()&&xr->displayTime()>0;
        for(unsigned side=0;side<2;++side){const auto& hand=xr->hand(side);
            capable=capable&&hand.fingerCurlValid&&hand.triggerActive&&hand.squeezeActive;}
        const unsigned command=fingerResetMenu.take(GetTickCount64(),xr->inputGeneration(),capable);
        if(command==1)xr->requestFingerReset();
        else if(command==2)xr->cancelFingerReset();
        fingerResetMenu.publish(static_cast<unsigned>(xr->fingerResetState()),xr->fingerResetCountdown(),
            capable,GetTickCount64(),xr->inputGeneration());
    } else {fingerResetMenu.unavailable();if(xr)xr->cancelFingerReset();}
    if(allowed()&&xr)xr->setPanelDistance(uiDistances.panel());
    if(hapticSettingsChanged&&xr){xr->stopHaptics();shoulderBuzz.clear();hapticSettingsChanged=false;}
    if(setupPulseAt){
        const auto age=GetTickCount64()-setupPulseAt;
        if(allowed()&&xr&&xr->focused()&&interactionHaptics.active()&&age<(setupPulseSent?35u:100u)){
            if(!setupPulseSent){
                xr->haptic(setupPulseSide,.32f*interactionHaptics.strength(),30'000'000);
                setupPulseSent=true;setupPulseAt=GetTickCount64();
            }
            return;
        }
        setupPulseAt=0;
    }
    // VR settings "Test vibration" (supported troubleshooting, diag-haptics D3):
    // left CONFIRM, left STRONG, right CONFIRM, right STRONG, then 1 s of the
    // shoulder buzz per hand, through the same XrRuntime::haptic output. It
    // works from the main and pause menus (no world needed).
    if(allowed()&&xr&&testVibrationStart&&xr->focused()&&interactionHaptics.active()){
        const auto now=GetTickCount64();const auto t=now>=testVibrationStart?now-testVibrationStart:0;
        const float s=interactionHaptics.strength();
        struct Step{uint64_t at;unsigned side;float amp;XrDuration dur;};
        static const Step steps[]{{0,0,.38f,18'000'000},{300,0,.62f,36'000'000},{600,1,.38f,18'000'000},{900,1,.62f,36'000'000},
            {1300,0,.07f,250'000'000},{1500,0,.07f,250'000'000},{1700,0,.07f,250'000'000},{1900,0,.07f,250'000'000},
            {2400,1,.07f,250'000'000},{2600,1,.07f,250'000'000},{2800,1,.07f,250'000'000},{3000,1,.07f,250'000'000}};
        while(testVibrationStep<sizeof(steps)/sizeof(steps[0])&&t>=steps[testVibrationStep].at){
            const auto& st=steps[testVibrationStep++];xr->haptic(st.side,st.amp*s,st.dur);hapticLogWindow.output(now,st.side,st.amp*s);
        }
        if(testVibrationStep>=sizeof(steps)/sizeof(steps[0])){testVibrationStart=0;testVibrationStep=0;}
    } else if(testVibrationStart&&(!xr||!xr->focused()||!interactionHaptics.active())){testVibrationStart=0;testVibrationStep=0;}
    if(!allowed()||!xr||!interactionHaptics.active()||!bvr_world_ready(&lifecycle)||!xr->focused()) {
        if(testVibrationStart)return; // a running menu test must not be stopped below
        static unsigned reports=0;
        if(reports<8&&(interactionHaptics.hasPending(0)||interactionHaptics.hasPending(1))){++reports;
            log("Haptic pending cancelled: runtime=%d enabled=%d interaction=%d focus=%d render=%d head=%d views=%d",xr!=nullptr,interactionHaptics.active(),bvr_world_interaction_enabled(&lifecycle),xr&&xr->focused(),xr&&xr->shouldRender(),xr&&xr->headValid(),xr&&xr->viewsValid());}
        interactionHaptics.clear();shoulderBuzz.clear();if(xr)xr->stopHaptics();return;
    }
    if(!bvr_world_interaction_enabled(&lifecycle)){
        // SOMA AC/FP: withdrawing readiness must not cancel the confirmation
        // of an action that just opened its native hint or interface.
        interactionHaptics.suppressReadiness();shoulderBuzz.revokeReadiness();
    }
    for(unsigned side=0;side<2;++side) {
        // A fresh accepted semantic event does not need a new visual pose.
        // Input epoch, world lifetime, focus and expiry still gate delivery.
        if(!xr->hand(side).gripValid){interactionHaptics.suppressReadiness(side);shoulderBuzz.revokeReadiness(side);}
        const bool pending=interactionHaptics.hasPending(side);
        const auto pulse=interactionHaptics.take(lifecycle.epoch,xr->inputGeneration(),GetTickCount64(),side,xr->displayTime());
        static unsigned reports=0;
        if(pending&&reports<12){++reports;log("Haptic flush: side=%u amplitude=%g epoch=%llu input=%llu",side,pulse.amplitude,lifecycle.epoch,xr->inputGeneration());}
        const auto feedback=shoulderBuzz.take(lifecycle.epoch,xr->inputGeneration(),GetTickCount64(),side,pulse,interactionHaptics.strength());
        if(feedback.stop)xr->stopHaptics(1u<<side);
        if(feedback.pulse.amplitude>0){xr->haptic(side,feedback.pulse.amplitude,feedback.pulse.duration);hapticLogWindow.output(GetTickCount64(),side,feedback.pulse.amplitude);}
    }
}
}
