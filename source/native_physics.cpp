// SPDX-License-Identifier: GPL-3.0-or-later
#include "bunker_native_addresses.h"
#include "native_physics.h"
#include "revolver_visual_kick.h"
#include "chair_hand_clearance.h"
#include "flourish_stroke.h"
#include <chrono>
#include "world_list_cache.h"
#include "roomscale_fit.h"
#include "gameplay_mode.h"
#include "newton_weapon_joint.h"
#include "weapon_pickup_lease.h"
#include "solid_bounds.h"
#include "ammunition_contact_motion.h"
#include "compound_query_filter.h"
#include "bounded_morph_query710.h"
#include "revolver_handle_surface.generated.h"
#include "shotgun_handle_surface.generated.h"
#include "capsule_triangle.h"
#include "native_list_front.h"
#include "throw_release.h"
#include <array>
#include "ammo_kernel/native_ammo_kernel.h"
#include "native_hands.h"
#include "grip_tuning.h"
#include "flare_contact.generated.h"
#include "health_tin_contact.generated.h"
#include "hand_collision.h"
#include "hand_surface.h"
#include "surface_guard.h"
#include "remote_grab.h"
#include "fitted_capsule_229.h"
#include "collision_polygon_snapshot.h"
#include "gun_index_sweep.h"
#include "shotgun_trigger_stroke.h"
#include "gun_aim_space.h"
#include "projectile_ray.h"
#include "hand_pose.h"
#include "cylinder_push_pose_181.h"
#include "hand_tool_pose.h"
#include "weapon_mechanism_pose.h"
#include "revolver_aux_motion.h"
#include "weapon_pose.h"
#include "revolver_carrier_frames.generated.h"
#include "finger_geometry.h"
#include "hand_contact_visual.h"
#include "hand_body_lease.h"
#include "body_exclusions.h"
#include "player_capsule_exclusion.h"
#include "assembly_collision_groups.h"
#include "loose_ammo_pairs.h"
#include "floor_round_pick.h"
#include "press_window_contact.h"
#include "held_tool_gap.h"
#include "camera_lease.h"
#include "newton_hand_joint.h"
#include "native_collision_query.h"
#include "private_hand_route_214.h"
#include "current_body_scan_218.h"
#include "assembly_sweep_poses.h"
#include "hand_recovery.h"
#include "held_translation_cast.h"
#include <climits>
#include "native_convex_separation.h"
#include "native_tree_triangles.h"
#include "finger_tree_clearance.h"
#include "small_contact_slice.h"
#include "win_util.h"
#include "revolver_collision.generated.h"
#include "occupied_revolver_contact.generated.h"
#include "pump_contact.generated.h"
#include "pump_contact_polygons.generated.h"
#include "shotgun_round_contact_157.generated.h"
#include "shotgun_loading_flap_164.h"
#include "supported_shell.h"
#include "native_mechanism_clock_165.h"
#include "mechanism_hand_envelope_160.h"
#include "pump_grip_136.h"
#include "pump_grip_frame.h"
#include "mechanism_hand_sweep_136.h"
#include "final_restore_warm_139.h"
#include "private_input_timing_143.h"
#include "immutable_mesh_windows.h"
#include "ammunition_collision.generated.h"
#include "world_round_seating397.h"
#include "pump_release_surface.h"
#include "ammunition_native_hulls.generated.h"
#include "weapon_cylinder.generated.h"
#include "revolver_rigid_collision.generated.h"
#include "shotgun_rigid_collision.generated.h"
#include "weapon_mass_properties.generated.h"
#include "shotgun_carrier_frames.generated.h"
#include "native_hull_stream.h"
#include "observation_worlds.h"
#include "convex_containment.h"
#include "weapon_profiles.generated.h"
#include "hand_gesture_motion.h"
#include "hand_grip_edge.h"
#include "ready_contact_window.h"
#include "inventory_grip_continuity.h"
#include "inventory_pose_grant.h"
#include "round_recovery_grip.h"
#include "held_world_query.h"
#include "held_sweep.h"
#include "held_render_shift.h"
#include "held_settle_display.h"
#include "held_route.h"
#include "loading_shell_seat.h"
#include "pump_grab_priority.h"
#include "pump_inertia.h"
#include "r88l_monotonic_clock.h"   // R88l (finding 6)
#include "r88l_render_motion.h"     // R88l (finding 3)
#include <type_traits>              // R88l: std::extent_v (relocateNativePlayerGripsPerHand)
#include "cylinder_travel_guard_167.h"
#include "cylinder_departure_169.h"
#include "cylinder_curve_189.h"
#include "cylinder_swept_bounds_194.h"
#include "cylinder_manifold_195.h"
#include "held_servo.h"
#include "newton_236_inertia.h"
#include "held_flags.h"
#include "held_body_lifetime.h"
#include "held_graph.h"
#include "held_force_authority.h"
#include "held_force_window.h"
#include "held_grip_pair.h"
#include "held_anchor.h"
#include "two_hand_target.h"
#include "two_hand_aim.h"
#include "held_finger_query.h"
#include "held_finger_visual.h"
#include "grab_intent.h"
#include "grab_owner.h"
#include "script_bridge.h"
#include "win_util.h"
#include <MinHook.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <sstream>
#include <iomanip>
#include <vector>
#include <new>
#include <xmmintrin.h>
namespace bvr {
void beginPrivateSourceStepTrace(void* world,float delta);
void nominatePrivateSourceStepTrace(uint64_t epoch,void* world,void* wrapper,unsigned profile);
void endPrivateSourceStepTrace();
void observePrivateWeaponStep754(void* world,float delta,bool after);
void observePrivateWeaponDrive754(const HeldServoInput&,const HeldServoOutput&);
void flushPrivateWeaponStep754();
void keepNativeHingeBrace(void* world);
void retireNativeHingeBrace(void* world,void* body);
void retireNativeAmmoBody100(void* world,void* body);
void retireNativeAmmoWorld100(void* world);
void retireNativeWeaponAssembly(void* world,void* body);
void finishNativeWeaponMotorStep(void* world);
void lockReleasedForeEnd(uintptr_t world,const EntityIdentity& owner);
void beginSlideWithdrawal(unsigned side);
bool separateReleasedWeaponHand(unsigned side);
void prepareSlideWithdrawal(void* world);
void endSlideWithdrawalStep();
bool heldPumpRail(uintptr_t world,const EntityIdentity& owner,void* raw,Vec3& axis,float& position,float& length);
bool heldAssemblyDisplayPose(uintptr_t world,const void* raw,Matrix& pose);
void traceShotgunTwoHandRender353(uintptr_t world,unsigned count,void* const* raws,const Matrix* drawn);   // R88u diagnostics
bool stepForeEndBone(uintptr_t world,const EntityIdentity& owner,const void* pumpRaw,PumpInertia& state,float dt,const Vec3* hand=nullptr);
bool heldPumpRailPose(uintptr_t world,const EntityIdentity& owner,void* raw,float position,Matrix& pose,const void*& frame);
namespace { void retireWeaponRestoreWorld243(void* world); void observeWeaponRestoreStep243(void* world); }
void observeNativeWeaponRelease(unsigned side,uint64_t hand,uint64_t input,int64_t frame,
    uint64_t now,bool valid,float squeeze);
void recordNativeWeaponDetachment(unsigned side,uint64_t epoch,uintptr_t world,
    uintptr_t owner,const EntityIdentity& identity,uint64_t hand,uint64_t input,int64_t press);
bool releasedWeaponGrip(uint64_t epoch,const EntityIdentity& identity);
void noteReleasedWeapon(uint64_t epoch,const EntityIdentity& identity);
// R12 #1 hand-only door handle proxies (see updateNativeHandleProxy).
struct HandleProxy {
    void* world=nullptr;void* body=nullptr;void* door=nullptr;
    uint64_t epoch=0,stamp=0;Vec3 size{};
    Matrix pose{};bool positioned=false,retiring=false;
};
HandleProxy handleProxies[handleProxySlotCount];
void clearHandleProxy(unsigned slot,bool teardown=false);
void* handleProxyDoor(const void* wrapper);
bool handleProxyBody(const void* wrapper);
bool nativeWeaponAssemblyJointCount(void* world,void* body,unsigned& count);
bool nativeWeaponAssemblyJoint(void* world,void* body,unsigned index,HeldGraphJoint& out);
bool stageNativeWeaponAssembly(uint64_t epoch,void* world,void* owner,void* const* bodies,unsigned kind);
namespace { unsigned physicalWeaponOwnerKind(void* owner); void* weaponPickupCurrentMap(); }
bool readBorrowedShotgunPart(uint64_t epoch,void* world,const EntityIdentity& gun,unsigned bone,void*& body,Matrix& pose);
bool borrowedShotgunPartLive(void* world,const EntityIdentity& gun,void* body,const EntityIdentity& bodyID);
bool readBorrowedShotgunPumpPosition(uint64_t epoch,void* world,const EntityIdentity& gun,float& progress);
void flushTerminalNativeAmmo108(void* world);
void publishLooseAmmoBodies248(void* world);   // ammo_owner/host.inc (R33)
bool prepareNativeAmmoOwnerHooks100();
bool prepareNativeAmmoRestoration112();
void retirePrivateSourceStepTrace(void* world,void* body);
void flushWeaponPickupConstruction();
namespace {
uintptr_t imageBase=0;
ObservationWorlds roundObservationWorlds;
LogFunction log=nullptr;
WorldListCache worldListCache;   // R21: world list membership (world_list_cache.h)
AssemblyCollisionGroups weaponCollisionGroups247;
// R33 (loose_ammo_pairs.h): live loose rounds/shells skip free movable props.
LooseAmmoBodies looseAmmoBodies248;
using NewtonMassRead248=void (*)(const void*,float*,float*,float*,float*);
using NewtonFirstJoint248=void* (*)(const void*);
NewtonMassRead248 newtonMass248=nullptr;NewtonFirstJoint248 newtonFirstJoint248=nullptr;
volatile LONG64 looseAmmoSkippedPairs248=0;
#include "weapon_contact_diagnostic.inc"
bool probe=false;
bool verifyAuthoredToolShapes=false;
bool bodyProbe=false;
bool lifetimeProbe=false;
bool solverFaultProbe=false;
// R87 C1 private fixture (stallrollback): 1 = reject the next completed step of `side`; 2 = its hand
// target stays cleared (drives refused) until the next stepGameplayHolds, which reports and ends it.
struct PrivateHeldReject {unsigned side=2,phase=0;} privateHeldReject;
bool idleProbe=false;
bool contactWorldProbe=false,contactWorldTested=false;
bool privateWorldActive=false;
bool privateFlareResponseActive=false;
unsigned privateFlagFailures=0;
bool injectCandidateFailure=false;
volatile LONG64 privateOverlapCalls=0,privateExcludedPairs=0;
volatile LONG64 privateMaskConversions=0;
LONG CALLBACK privateWorldException(EXCEPTION_POINTERS* error) {
    if(!privateWorldActive||!error||!error->ExceptionRecord||!log)return EXCEPTION_CONTINUE_SEARCH;
    const auto code=error->ExceptionRecord->ExceptionCode;
    if(code!=EXCEPTION_ACCESS_VIOLATION&&code!=0xc0000374&&code!=EXCEPTION_FLT_INVALID_OPERATION)return EXCEPTION_CONTINUE_SEARCH;
    if(code==EXCEPTION_FLT_INVALID_OPERATION&&error->ContextRecord) {
        // Newton 2.36 converts an SSE comparison mask (0xffffffff) to int
        // solely to test nonzero. With masked exceptions this produces the
        // specified indefinite integer 0x80000000, not a floating-point NaN.
        // Reproduce only this exact instruction/value in the explicit trap
        // diagnostic; keep trapping real arithmetic faults afterward.
        const auto* instruction=static_cast<const unsigned char*>(error->ExceptionRecord->ExceptionAddress);
        HMODULE module=nullptr;
        if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(instruction),&module)&&module==GetModuleHandleW(L"Newton.dll")&&
            std::memcmp(instruction,"\xf3\x0f\x2d\xc0",4)==0&&
            static_cast<uint32_t>(error->ContextRecord->Xmm0.Low)==0xffffffffu) {
            error->ContextRecord->Rax=0x80000000u;
            error->ContextRecord->Rip+=4;
            error->ContextRecord->MxCsr&=~1u;
            if(InterlockedIncrement64(&privateMaskConversions)==1)log("Private invalid diagnostic: intentional Newton mask-to-int conversion retained");
            return EXCEPTION_CONTINUE_EXECUTION;
        }
    }
    if(code==EXCEPTION_FLT_INVALID_OPERATION)_mm_setcsr(_mm_getcsr()|_MM_MASK_INVALID);
    log("Private world exception: code=%08lx address=%p",code,error->ExceptionRecord->ExceptionAddress);
    if(code==EXCEPTION_FLT_INVALID_OPERATION&&error->ContextRecord) {
        HMODULE module=nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(error->ExceptionRecord->ExceptionAddress),&module);
        log("Private invalid arithmetic: module=%p rva=0x%llx mxcsr=%08lx",module,
            static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress)-reinterpret_cast<uintptr_t>(module)),error->ContextRecord->MxCsr);
        const auto& c=*error->ContextRecord;
        log("Private invalid registers: rax=%llx rbx=%llx rcx=%llx rdx=%llx rsi=%llx rdi=%llx rbp=%llx rsp=%llx r8=%llx r9=%llx r10=%llx r11=%llx r12=%llx r13=%llx r14=%llx r15=%llx",
            c.Rax,c.Rbx,c.Rcx,c.Rdx,c.Rsi,c.Rdi,c.Rbp,c.Rsp,c.R8,c.R9,c.R10,c.R11,c.R12,c.R13,c.R14,c.R15);
        const auto* registers=&error->ContextRecord->Xmm0;
        for(unsigned i=0;i<16;++i)log("Private invalid XMM%u: low=%016llx high=%016llx",i,
            static_cast<unsigned long long>(registers[i].Low),static_cast<unsigned long long>(registers[i].High));
        if(module==GetModuleHandleW(L"Newton.dll")&&
           c.Rip-reinterpret_cast<uintptr_t>(module)==0x2f529) {
            // Exact fingerprinted CalculateJointForcesSimd frame. Read through
            // the OS so a damaged frame cannot recursively fault the recorder.
            for(const auto offset:{-0x10,0x170,0x230,0x2f0,0x4a8}) {
                uint32_t words[12]{};SIZE_T copied=0;
                const auto address=c.Rbp+static_cast<int64_t>(offset);
                if(ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),words,sizeof(words),&copied)&&copied==sizeof(words))
                    log("Private invalid solver frame: offset=%x words=%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x",
                        offset,words[0],words[1],words[2],words[3],words[4],words[5],words[6],words[7],words[8],words[9],words[10],words[11]);
            }
        }
    }
    if(code==EXCEPTION_ACCESS_VIOLATION&&error->ExceptionRecord->NumberParameters>=2)
        log("Private world access violation: access=%llu target=%p",
            static_cast<unsigned long long>(error->ExceptionRecord->ExceptionInformation[0]),reinterpret_cast<void*>(error->ExceptionRecord->ExceptionInformation[1]));
    void* frames[24]{};const USHORT count=CaptureStackBackTrace(0,24,frames,nullptr);
    for(USHORT i=0;i<count;++i) {
        HMODULE module=nullptr;wchar_t path[MAX_PATH]{};
        if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(frames[i]),&module))GetModuleFileNameW(module,path,MAX_PATH);
        log("Private world stack %u: %ls + 0x%llx",i,path,static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(frames[i])-reinterpret_cast<uintptr_t>(module)));
    }
    // Diagnostics never swallow a native fault or continue corrupted execution.
    if(code==EXCEPTION_FLT_INVALID_OPERATION)TerminateProcess(GetCurrentProcess(),code);
    return EXCEPTION_CONTINUE_SEARCH;
}
bool physicsReady=false;
using WorldUpdate=void (*)(void*,float);
using WorldDestroy=void* (*)(void*,uint64_t);
WorldUpdate originalWorldUpdate=nullptr;
WorldDestroy originalWorldDestroy=nullptr;
// Owner-thread, value-only private timing. Emit the final aggregate even if
// the bounded incremental reports were exhausted earlier in the history.
struct QuietProfile789 {
    uintptr_t world=0;uint64_t count=0,total=0,peak=0;unsigned reports=0;
} quietProfile789;
void finishQuietProfile789(void* world){
    if(!quietProfile789.count||quietProfile789.world!=reinterpret_cast<uintptr_t>(world))return;
    LARGE_INTEGER f{};QueryPerformanceFrequency(&f);
    log("Private quiet final789: count=%llu totalTicks=%llu peakTicks=%llu hz=%lld world=%p",
        (unsigned long long)quietProfile789.count,(unsigned long long)quietProfile789.total,
        (unsigned long long)quietProfile789.peak,f.QuadPart,world);
    quietProfile789={};
}
ammo::WorldKey loadingClockBegin165(void* world);
void loadingClockComplete165(const ammo::WorldKey& key,float delta);
void loadingClockRetire165(void* world);
void clearLooseGuides(const ammo::WorldKey& key);
void forgetLooseGuides(void* world);
thread_local unsigned physicsDepth=0;
thread_local unsigned destructionDepth=0;
uint64_t touchRevision=1;
struct PrivatePhysicsContext647 {uintptr_t world=0;uint64_t epoch=0;};
thread_local PrivatePhysicsContext647 privatePhysicsContext647;
HandBodyLeases bodyLeases;
struct FlareContactProxy {
    void* world=nullptr;
    void* body=nullptr;
    EntityIdentity owner{};
    uint64_t epoch=0,stamp=0;
    Matrix pose{};bool positioned=false,retiring=false;
    // R38 A2: the work hand this contact belongs to (it collides with that hand only).
    unsigned side=0;
} flareContactProxy;
FlareContactProxy healthContactProxies[2];
// Actual-owner ammo-only cylinder contact. These comparison keys are read
// during a joined Newton update; publication/retirement is owner-idle only.
struct FineCylinderProbe118 {
    unsigned side=2;
    struct Chamber127 {void* body=nullptr;void* data=nullptr;Matrix pose=identity();bool positioned=false;};
    void* world=nullptr;void* body=nullptr;void* roundBody=nullptr;void* data=nullptr;
    EntityIdentity gun{},round{},roundID{},carrierBodyID{};
    uint64_t epoch=0,stamp=0,resourceWorldSerial403=0;Matrix pose=identity();
    bool positioned=false,retiring=false,production=false,borrowedCarrier=false;
    Chamber127 chambers[6];
} fineCylinderProbe118;
struct FineContactCounters157{std::atomic<uint64_t> created{},destroyed{},queries{};};
FineContactCounters157 shotgunContactCounters157;
struct ShotgunRoundContact157 {
    unsigned side=2;
    struct Part{void* body=nullptr;void* data=nullptr;EntityIdentity bodyID{};Matrix pose=identity();uint64_t stamp=0;bool positioned=false;
        Matrix joinedPose160=identity();uint64_t joinedStep160=0;};
    void* world=nullptr;void* roundBody=nullptr;EntityIdentity gun{},round{},roundBodyID{};
    uint64_t epoch=0;DWORD ownerThread=0;bool retiring=false,borrowedCarrier=false;
    Part parts[shotgunRoundContact157::partCount];
} shotgunContact157;
bool shotgunRoundContactBody157(const void* wrapper){if(!wrapper)return false;for(const auto& p:shotgunContact157.parts)if(p.body==wrapper)return true;return false;}
bool shotgunRoundContactBodies157(){for(const auto& p:shotgunContact157.parts)if(p.body)return true;return false;}
void clearShotgunRoundContact157(bool teardown=false);
void validateShotgunRoundContact157(void* world);
void retireShotgunRoundContact157(void* world,void* body,bool shapeChange=false);
struct PumpContactProxy129 {
    void* world=nullptr;void* body=nullptr;void* data=nullptr;void* handBody=nullptr;
    EntityIdentity gun{};uint64_t epoch=0,stamp=0;DWORD ownerThread=0;
    Matrix pose=identity();bool positioned=false,retiring=false,borrowedCarrier=false;
    EntityIdentity bodyID{};
    // R24: the wooden fore-end's bounds centre in world space at its current
    // travel (j_pump socket frame plus the generated mesh's centre offset). The
    // grip zone is centred here, on the slide itself, not on the hand-root target.
    Vec3 slide{};
    unsigned side=2; // Owner-thread publication; callbacks never query script hand roles.
} pumpContactProxy129;
struct CylinderHandContact167 {
    void* world=nullptr;void* body=nullptr;void* data=nullptr;void* handBody=nullptr;
    EntityIdentity gun{},bodyID{};uint64_t epoch=0,stamp=0,joinedStep=0,pressureStep=0;
    DWORD ownerThread=0;Matrix pose=identity(),joinedPose=identity();Vec3 direction{},joinedDirection{};bool retiring=false;
    uint64_t turnHand=0,turnRevision=0,turnTouchAt=0;
    Vec3 turnOnHand{},turnOnCylinder{};
    unsigned side=2;
    bool borrowedCarrier=false; // Observation only; never owns/destroys the native cylinder.
} cylinderHandContact167;
void clearCylinderHandContact167(bool teardown=false);
void validateCylinderHandContact167(void* world);
void retireCylinderHandContact167(void* world,void* body,bool shapeChange=false);
struct PumpBinding136 {
    PumpGrip136 grip;
    Matrix closed=identity(),rear=identity(),tracked=identity(),releaseLocal=identity();
    Vec3 releaseNormal{};
    uint64_t frameStamp=0,trackedStamp=0;float current=0;
    bool frameValid=false,mutation=false;
    FinalRestoreWarm139 finalRestore;Matrix restoreFinalPose[19]{};
    unsigned queryReports150=0,sweepReports150=0;
    bool restorePlanned151=false,restoreClear151=false;
    unsigned restoreProbe=0;
    int64_t lastRestoreSample=0;
    float acquisitionRetreat=0.f;
    Vec3 approachUp{};
    float approachBest=0.f;
    bool approachStarted=false;
    unsigned acquisitionSpan=8;
    int64_t lastPumpSample=0;
    unsigned alignmentReports=0;
    float restoreRetreat151=.025f;Matrix restoreGoal151[19]{};
    // R30 row 6: the gun's physics parent frame and the travel the script was
    // given at the last sample (renderNativePumpPresentation draws from them).
    Matrix parentPhysics=identity();float sampled=0;uint64_t sampleStamp=0;bool parentValid=false;
    Matrix frameAtSample=identity();   // the gun frame body's Newton pose when parentPhysics was read
    // R35: the authored hand rail on the gun AS DRAWN at the last script sample
    // (the held correction x the Newton parent). Every grip measurement
    // (acquisition start, travel, withdrawal) is the controller against this.
    Matrix closedDrawn=identity(),rearDrawn=identity();bool drawnValid=false;
    // R37 U2 row 3: the two-hand aim (two_hand_aim.h). axis: primary hand root -> support controller in
    // the primary hand's frame at the grant; primaryRaw: the primary's last unaimed hand target.
    Vec3 aimAxis{};unsigned aimPrimary=2;bool aimValid=false;Matrix primaryRaw=identity();uint64_t primaryRawStamp=0;
} pumpBinding136;
// R35: the display-only slide grip leaves the physical pump hand free on its
// controller. While the grip lasts, and after it until that hand's collision is
// clear of the gun, the hand does not collide with any body of that gun.
struct PumpHandExclusion353 {uint64_t hand=0,epoch=0,since=0;uintptr_t world=0,pump=0;EntityIdentity gun{};unsigned clearSteps=0;bool releasing=false;unsigned side=2;};
PumpHandExclusion353 pumpHandExclusion353;
// R37 U2 rows 3/4: held-grip squeeze dips (two_hand_aim.h GripDipFilter) and the last sampled squeeze.
GripDipFilter heldGripDips[2];float lastGripSqueeze[2]{};
// Read by the broadphase filter on Newton workers: published by the owner.
std::atomic<uintptr_t> pumpExcludedHand353{0},pumpExcludedPump353{0};
// R37 debug 2a item 8 (U6 r37u6d: at the release the new thrown body touched the releasing
// physical hand and its drop sound started at the release point, 1-4 drops before the first world
// contact; a VR-only event). Native ThrowProp switches the thrown body's collision off for 0.1 s
// (PlayerState_UsingThrowable.hps:555-570, "to avoid bouncing back"). Here only the pair
// (releasing hand body, thrown body) is ignored for 100 ms; the world, the other hand and every
// other body keep their collision. Addresses only, never dereferenced (Newton workers read them).
std::atomic<uintptr_t> throwExcludedHand[2]{},throwExcludedBody[2]{};
std::atomic<uint64_t> throwExcludedUntil[2]{};
std::atomic<uint32_t> throwExcludedPairs[2]{};
void maintainPumpHandExclusion353(unsigned side,const HandBodyLease& lease);
void finishPumpHandExclusion353(const char* why);
thread_local bool pumpSolidQuery136=false;
thread_local bool pumpFinalPlacementDiagnostic=false;
void clearPumpBindingAt136(int line);
// R24 r24i: a granted pump grip was reset with no reason logged; every reset of a
// non-empty binding now logs its source line (bounded, pump_grip_native_136.inc).
#define clearPumpBinding136() clearPumpBindingAt136(__LINE__)
bool pumpBindingContext136();
void tickPumpBinding136(void* world);
bool drivePumpBinding136(uint64_t hand,const HandIdleInput& request,HandIdleInput& output);
bool pumpPairPass136(uint64_t hand);
unsigned pumpSide136();
bool pumpSurfaceTouch136(Vec3& point,Vec3& normal);
bool pumpOriginalHeld136();
bool pumpFreezeKept136();   // R88j (pump_grip_native_136.inc): the slide grip a headset input loss keeps
bool pumpWarmStep137(unsigned side,const HandBodyLease& hand,uint64_t step);
PumpPoseCommit136 finishPumpRestoration139(uint64_t hand,const Matrix (&expected)[19]);
bool pumpHandRestoring139(uint64_t hand);
void clearPumpContactProxy129(bool teardown=false);
void validatePumpContactProxy129(void* world);
void retirePumpContactBody129(void* world,void* body,bool shapeChange=false);
bool fineRoundContactBody127(const void* body) {
    if(!body)return false;
    if(!fineCylinderProbe118.borrowedCarrier&&body==fineCylinderProbe118.body)return true;
    for(const auto& part:fineCylinderProbe118.chambers)if(body==part.body)return true;
    return false;
}
bool fineRoundContactBodies127() {
    if(fineCylinderProbe118.body)return true;
    for(const auto& part:fineCylinderProbe118.chambers)if(part.body)return true;
    return false;
}
void clearFineCylinderProbe118(bool teardown=false);
void validateFineCylinderProbe118(void* world);
void retireFineCylinderBody118(void* world,void* body,bool shapeChange=false);
void traceFineHold119(const char* reason,unsigned side,uint64_t ticket,const HeldServoInput* input=nullptr);
static bool privateHandRouteTrace216() {
    static const bool enabled=[](){wchar_t a[4]{},b[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",a,4)==1&&a[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_HAND_ROUTE_TRACE216",b,4)==1&&b[0]==L'1';}();
    return enabled;
}
void clearFlareContactProxy(bool teardown=false);
void clearHealthContactProxy(unsigned part,bool teardown=false);
HeldBodyLifetimes heldBodies;
HeldFlags heldFlags;
HeldForceAuthority heldForceAuthority;
HeldForceWindow heldForceWindow;
HeldGripPair heldGrips;
GrabIntent grabIntent;
WeaponPickupLease weaponPickupLease;
struct WeaponPickupConstruction {
    uint64_t token=0,scope=0,epoch=0;
    uintptr_t world=0;
    EntityIdentity owner{};
    bool abort=false,recovery=false,authorized=false;
    uint64_t parkedStep=0;
    bool recoveryPrepared=false;
} weaponPickupConstruction;
GrabOwners grabOwners;
struct GrabOwnerPreparation {
    uint64_t intent=0,reservation=0,scope=0;
    GrabOwners::Begin kind=GrabOwners::Begin::Rejected;
    bool stockContact=false;
} grabOwnerPreparation;
struct GameplayHold {
    Vec3 chairShiftInHand{};
    Vec3 freeHandChairOffset{};
    uint64_t freeHandChairFrame=0,freeHandChairTicket=0;
    bool chairShiftActive=false;
    double revolverShotTime=-1;
    Vec3 shotForward{},shotUp{};
    bool acquisitionCommitted=false;
    bool weaponHandleChecked=false,weaponHandleEligible=false;
    bool caughtShotgunHandle=false;
    uint64_t withdrawnPumpHand=0,withdrawnPumpSince=0;
    SupportedShell shellPush;
    unsigned lastLoadingBlocker=9; // index into the current assembly, never a saved body pointer
    bool receiverAtWall=false;
    struct ReceiverSeat {uint64_t step=0;Matrix pose{};} receiverSeats[4];
    bool weaponSupport=false;
    bool supportZone=false;   // R24: support grip taken through the revolver support zone
    bool promotedToPrimary=false;   // R31: this support hold survived its primary; adopt the handle grip
    bool promotedAligning=false;    // R31: ... and its handle alignment has begun (the hand still shows tool 19)
    bool reseated=false;      // R28: the item was brought into an authored grip after the grab (nativeReseatHeld)
    bool foreEndGrip=false;
    PumpInertia foreEndInertia;   // R27: the slide's travel while one hand holds the gun by its fore-end
    bool fingerBalance=false,balanceArmed=false;
    uint64_t balancePermission=0;
    Vec3 balancePoint{},balanceHandPoint{};
    FlourishStroke flourish;
    bool balanceCatching=false;
    Matrix balanceOrientation{};
    uint64_t body=0,hand=0,epoch=0,inputEpoch=0;
    uintptr_t world=0;
    GrabOwnerIdentity semantic{};
    int64_t press=0;
    Vec3 localPoint{};
    HeldAnchor anchor;
    HeldServo servo;
    // SOMA H57.55DI/DR exact-seat router (held_route.h): a clear, converged
    // single rigid held body is seated exactly on its target each step; the
    // force servo stays the authority while anything blocks it.
    HeldRoute route;
    uint64_t seatSteps=0,coupledSteps=0;
    // R22 lag evidence (bounded release report): held body to hand-target
    // distance at the start of each full-drive step, by route outcome:
    // 0 exact seat, 1 coupled (blocked), 2 servo-only (not eligible).
    struct LagStat {uint64_t steps=0;double sum=0;float max=0;
        void add(float v){++steps;sum+=v;if(v>max)max=v;}} lag[3];
    HeldPointMotion pointMotion;
    HeldFingers fingers;
    HeldFingerVisual fingerVisual;
    float fingerCurls[19]{};
    uint64_t fingerStep=0;
    bool fingersReady=false;
    bool releasePending=false;
    bool inventoryOrigin=false;
    HandTool inventoryTool=HandTool::Free;
    HandTool acquisitionTool=HandTool::Free;
    RoundRecoveryGrip roundRecovery;
    // Independent value-only alignment state. It never authorizes a pickup.
    RoundRecoveryGrip weaponRecovery;
    uint64_t weaponAlignmentPendingStep947=0;
    // First tick the weapon alignment was found stale (0: live). See the grace
    // in stepGameplayHolds (2026-11-10 headset report / gungrip 1130).
    uint64_t weaponAlignmentStaleSince=0;
    uint64_t weaponIndexRevision=0,weaponIndexStep=0;
    bool weaponGripRejected=false;
    // Value-only opt-in observation of an actually committed existing motor.
    // Cleared with this hold; it contains no borrowed engine references.
    Matrix motorInput173=identity();HeldServoOutput motorOutput173{};
    uint64_t motorStep173=0;bool motorContact173=false;
    // R37 debug 2d (world-carried key ride, key_lock.hps): a script-owned body pose for THIS hold,
    // fresh for 100 ms (VR_HeldTargetOverride). Cleared with the hold.
    Matrix scriptTarget=identity();uint64_t scriptTargetStamp=0,scriptTargetBody=0,scriptTargetSteps=0;
};
static bool heldScriptTargetLive(const GameplayHold& hold){
    const auto now=GetTickCount64();
    return hold.body&&hold.scriptTargetBody==hold.body&&hold.scriptTargetStamp&&now>=hold.scriptTargetStamp&&
        now-hold.scriptTargetStamp<=100&&!hold.releasePending&&rigidMatrix(hold.scriptTarget);
}
GameplayHold gameplayHolds[2];
struct RecoveryDriveObservation {
    uint64_t epoch=0,body=0,step=0;
    float dt=0,mass=0,solverMass=0;
    Vec3 inertia{},solverInertia{},inverseInertia{},localOmega{},localTorque{};
    bool direct=false;
};
// Explicit native fixture only. Values, never engine references; both producer
// and consumer run on the game owner outside the native physics traversal.
uint64_t recoveryObservedBody=0,recoveryObservedEpoch=0;
RecoveryDriveObservation recoveryDriveObservation;
struct SourceBlockerSnapshot {
    uint64_t epoch=0,logicalContext=0,scope=0;
    EntityIdentity bodies[16]{};unsigned count=0;
} sourceBlockers;
bool liveGameplayOwner(const GameplayHold& hold) {
    if(!hold.semantic.owner)return privateWorldActive;
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=hold.semantic.epoch||hold.world!=hold.semantic.world)return false;
    void* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&hold.semantic.entityID);
    if(owner!=reinterpret_cast<void*>(hold.semantic.owner)||!owner)return false;
    // Generation lookup does not filter deferred deletion or authored release.
    const auto* bytes=static_cast<const unsigned char*>(owner);
    return !bytes[0x610]&&bytes[0x3c9]&&bytes[0x3f8];
}
bool solveHeldFingers(GameplayHold&,unsigned,const float (&)[5],bool,const float* displayed=nullptr);
bool releaseGameplayHold(unsigned side,const char* caller=nullptr,unsigned line=0,uint64_t retiringHand=0);
bool authoredHeldWarmStep(unsigned side,const HandBodyLease& hand,uint64_t step);
void stepGameplayHolds(void* world,float delta);
bool resumePrimaryWeaponAlignment946(unsigned side,uint64_t now,bool beforeStep=false);
void refreshHeldShotgunPump(void* world);
void snapShotgunMovingParts353(void* world);
bool heldShotgunPartExceptSlide(uintptr_t held,uintptr_t other);
void calmLooseRoundsUnderFreeHands(void* world);
bool writeShotgunPumpBoneShifted(uintptr_t world,const EntityIdentity& gun,const Matrix& correction);   // R36
void refreshHeldGunBonesAfterStep360(void* world);   // R36
template<class T>T field(void* p,size_t offset);
template<class T>T procedure(HMODULE module,const char* name);
BodyExclusions playerBodies;
// R87 player-capsule exclusion state; functions in player_capsule_exclusion.inc.
PlayerCapsuleExclusions playerCapsule;SoftDoorLeaves softDoorLeaves;std::atomic<uintptr_t> playerCapsuleBody{0};uintptr_t playerCapsuleWorld=0;
void clearPlayerCapsuleExclusion();void tickPlayerCapsuleExclusion(void* world);
uintptr_t playerBodyWorld=0;
unsigned playerBodyExpected=0,playerBodyLogs=0;
NewtonHandJoint handJoints[2];
HandGripEdge gripEdges[2];
struct RecentTouch648 {
    uint64_t hand=0,epoch=0,world=0,revision=0,step=0,time=0;
    Matrix target{};
    unsigned count=0;NativeHandTouch points[128]{};
} recentTouches648[2];
struct PressTouch663 {
    uint64_t hand=0,epoch=0,world=0,revision=0,step=0;
    int64_t press=0;
    Matrix target{},physical{};
    Matrix nominatedHand{},nominatedTarget{},looseBodyAtPress{};
    bool sampledLooseBody=false;
    void* nonSelectablePeer=nullptr;
    struct Point {NativeHandTouch touch{};uintptr_t raw=0,collision=0;Matrix pose{};bool readySurface=false,loosePickup=false;};
    unsigned count=0;Point points[128]{};
} pressTouches663[2];
struct ReadySurfaceContact {
    uint64_t ticket=0,step=0,revision=0,time=0;
    Matrix target{},physical{};
    PressTouch663::Point point{};
} readySurface[2];
void capturePressTouch663(unsigned side,const HandBodyLease& lease,void* world,bool active);
void surfaceGuardStep(unsigned side,const HandBodyLease& lease,const HandBodyState& pre);
void finishHeldPropPeerContact(unsigned side,void* world,uint64_t step);
void resetSurfaceGuard(unsigned side);
bool readyRevolverHand(unsigned side);
struct NeutralGripReplacement633 {
    uint64_t epoch=0,world=0,hand=0;
    HandGripEdge::NeutralArming input{};
} neutralGripReplacement633[2];
struct ClosingGripReplacement805 {
    uint64_t epoch=0,world=0,hand=0;
    HandGripEdge::ClosingReceipt input{};
} closingGripReplacement805[2];
struct ClosingShape805 {uint64_t hand=0,time=0;unsigned applied=0;bool closing=false;} closingShapes805[2];
InventoryGripContinuity inventoryGripEdges[2];
uint64_t inventoryProbeHand=0;
struct InventoryProbeInputScope {
    bool active=false;
    explicit InventoryProbeInputScope(bool requested):active(requested&&beginInventoryProbeInput()){}
    ~InventoryProbeInputScope(){if(active)endInventoryProbeInput();}
};
ULONGLONG targetTicks[2]{};
struct CompletedWeaponSolve {
    uint64_t hand{}, step{}, entered{}, returned{};
};
CompletedWeaponSolve completedWeaponSolves[2]{};
void traceTargetClear261(unsigned side,unsigned line){
    if(side>=2||!gameplayHolds[side].body||!weaponContactTrace246())return;
    static unsigned reports=0;if(reports++<24)log("Gun target clear261: side=%u line=%u hand=%llu body=%llu age=%llu",side,line,
        static_cast<unsigned long long>(gameplayHolds[side].hand),static_cast<unsigned long long>(gameplayHolds[side].body),
        static_cast<unsigned long long>(targetTicks[side]?GetTickCount64()-targetTicks[side]:UINT64_MAX));
}
uint64_t handPhysicsSteps[2]{};
uint64_t successfulHandSteps[2]{};
uint64_t privateGunIndexFaultTicket=0;
HandIdle handIdle[2];
HandTargetHistory targetHistory[2];
RenderMotionHistory renderMotion[2];   // R88l (finding 3): per-render hand target samples, real timestamps
HandIdleInput handRequests[2];
// Value-only departure target; no engine/body pointers survive the release call.
struct HandReleaseOffset {uint64_t epoch=0,world=0,hand=0;Vec3 offset{},applied{};};
HandReleaseOffset handReleaseOffsets[2];
HandServoMode handModes[2]{};
bool handAsleep[2]{};
unsigned recoveryHold[2]{};
// R88i (audit, rate parity): the reference's hold counts are 60 Hz steps; the same duration at the current
// outer step (4 at 60 Hz, 8 at 120 Hz). Never fewer steps than the reference count.
static unsigned referenceHoldSteps(unsigned steps60,float stepSeconds){
    if(!std::isfinite(stepSeconds)||stepSeconds<=.001f||stepSeconds>=.05f)return steps60;
    return std::max(steps60,static_cast<unsigned>((float(steps60)/60.f)/stepSeconds+.5f));
}
struct PlainPropContacts {
    uint64_t epoch=0;
    unsigned next=0,count=0;
    std::array<EntityIdentity,8> bodies{};
    bool contains(uint64_t active,const EntityIdentity& body)const{
        if(!active || epoch!=active)return false;
        return std::find(bodies.begin(),bodies.begin()+count,body)!=bodies.begin()+count;
    }
} plainPropContacts;
unsigned contactClearSteps[2]{},appliedFits[2]{};
Matrix appliedLocal[2][19]{};
HandGestureMotion gestureMotion[2];
unsigned gestureResumeFlags[2]{};
uint64_t lifetimeTickets[2]{};
uint64_t releaseRequests[2]{};
unsigned lifetimeSteps[2]{};
struct HandCandidate {
    uint64_t ticket=0,epoch=0;
    void* world=nullptr;
    void* shape=nullptr;
    void* margin=nullptr;
    unsigned fit=0;
    Matrix local[19]{};
    Vec3 extent{};
};
HandCandidate candidates[2];
HandContactVisual contactVisual[2];
int64_t lastHandDisplayTime=0;
struct FingerQueries {
    void* world=nullptr;unsigned fit=0;
    void* shapes[19]{};void* guards[19]{};void* arcBoxes[6]{};FingerEnvelope envelope[5]{},closed[5]{},allDigits{},closedLinks[2][19]{};
    uint64_t ticket=0,step=0;
    float safe[5]{},request[5]{};
    Matrix closedLocal[19]{};
    unsigned clearMask=0,closedMask=0,first=0,pairs=0;
};
static void* createFittedCapsule229(void*,float,float,const Matrix*);
static unsigned fittedHandPartCount229(unsigned,float=0);
FingerQueries fingerQueries[2];
void frontNativeShapeTrees(void* world,void* const* shapes,unsigned roots);
void discardFingerQueries(unsigned side) {
    const auto owned=fingerQueries[side];fingerQueries[side]={};
    if(owned.world) {
        // Performance (see frontNativeShapeTrees): one walk, then O(1) destroys.
        void* roots[64];unsigned n=0;
        for(auto shape:owned.shapes)if(shape&&n<64)roots[n++]=shape;
        for(auto shape:owned.guards)if(shape&&n<64)roots[n++]=shape;
        for(auto shape:owned.arcBoxes)if(shape&&n<64)roots[n++]=shape;
        frontNativeShapeTrees(owned.world,roots,n);
    }
    for(auto shape:owned.shapes)if(shape)
        reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_destroy_shape)(owned.world,shape);
    for(auto shape:owned.guards)if(shape)
        reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_destroy_shape)(owned.world,shape);
    for(auto shape:owned.arcBoxes)if(shape)
        reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_destroy_shape)(owned.world,shape);
}
bool ensureFingerQueries(unsigned side,unsigned fit,void* world,bool guards) {
    if(side>=2||fit>=4||fit%2!=side||!world||physicsDepth||destructionDepth)return false;
    auto& state=fingerQueries[side];
    if(state.world!=world||state.fit!=fit||!state.shapes[18]) {
        discardFingerQueries(side);state.world=world;state.fit=fit;
        const float closedCurls[5]{1,1,1,1,1};
        if(!freeHandPose(side,closedCurls,state.closedLocal)){discardFingerQueries(side);return false;}
        if(!fingerEnvelopes(fit,state.envelope)||!closedFingerEnvelopes(fit,state.closed,state.closedLinks)){discardFingerQueries(side);return false;}
        Matrix unit=identity();const auto& definition=metricHandFits[fit];
        for(unsigned i=0;i<19;++i) {
            state.shapes[i]=createFittedCapsule229(
                world,definition.fingers[i].radius,definition.fingers[i].height,&unit);
            if(!state.shapes[i]){discardFingerQueries(side);return false;}
        }
    }
    if(guards&&!state.guards[18]) {
        Matrix unit=identity();const auto& definition=metricHandFits[fit];
        for(unsigned i=0;i<19;++i) {
            state.guards[i]=createFittedCapsule229(
                world,definition.fingers[i].radius+.0025f,definition.fingers[i].height+.005f,&unit);
            if(!state.guards[i]){discardFingerQueries(side);return false;}
        }
    }
    return true;
}
// 2026-11-10 performance (Ghidra, Bunker exe): iPhysicsWorld (vtable
// 0x8b8d98) keeps every collide shape in an MSVC std::list at +0x10 (head
// sentinel pointer; size at +0x18) and every body in one at +0x20 (+0x28).
// Nodes are {next, prev, value}. Creation appends at the back (0x72f420).
// DestroyShape (0x387670) and DestroyBody (0x386d20) find their element by
// a linear walk from the front, and cCollideShapeNewton's destructor
// (0x740f00) calls DestroyShape for every compound child (the vector at
// +0x128). A hand body is a compound of fitted parts created moments ago, so
// each pose change cost one full walk of the map's lists per part (measured
// bodyDestroy 1.2-1.8 ms per grip or release, 1112). Moving exactly the nodes
// about to be destroyed to the front makes each native walk stop at once.
// List order carries no meaning (bookkeeping and teardown only) and the moved
// elements are destroyed in the same call. A broken link stops the move;
// whatever was not moved is still found by the unchanged native walk.
namespace {
unsigned collectNativeShapeTree(void* shape,void** out,unsigned count,unsigned capacity,unsigned depth) {
    if(!shape||count>=capacity)return count;
    out[count++]=shape;
    if(depth<3&&field<int>(shape,0x1c)==7) {
        const auto begin=field<uintptr_t>(shape,0x128),end=field<uintptr_t>(shape,0x130);
        if(begin&&end>=begin&&(end-begin)%sizeof(void*)==0&&(end-begin)/sizeof(void*)<=64)
            for(uintptr_t p=begin;p<end;p+=sizeof(void*))
                count=collectNativeShapeTree(*reinterpret_cast<void* const*>(p),out,count,capacity,depth+1);
    }
    return count;
}
// Recently created elements sit at the back; the walk is bounded.
unsigned frontWorldListNodes(void* world,size_t offset,void** targets,unsigned count) {
    return bvr::frontNativeListNodes(field<NativeListNode*>(world,offset),targets,count,16384);
}
}
// One bounded walk for several roots (their compound children included).
void frontNativeShapeTrees(void* world,void* const* shapes,unsigned roots) {
    if(!world||!shapes||!roots||physicsDepth||destructionDepth||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return;
    void* targets[512];unsigned count=0;
    for(unsigned i=0;i<roots;++i)if(shapes[i])count=collectNativeShapeTree(shapes[i],targets,count,512,0);
    frontWorldListNodes(world,0x10,targets,count);
}
void frontNativeShapeTree(void* world,void* shape){void* one[1]{shape};frontNativeShapeTrees(world,one,1);}
void frontNativeBody(void* world,void* body) {
    if(!world||!body||physicsDepth||destructionDepth||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return;
    void* target[1]{body};frontWorldListNodes(world,0x20,target,1);
    frontNativeShapeTree(world,field<void*>(body,0x130));
}
void discardCandidate(unsigned side) {
    const auto owned=candidates[side];candidates[side]={};
    // Outside physics and before native bulk destruction. Clear ownership
    // first, including when invoked by the world-destruction entry hook.
    const auto destroy=reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_destroy_shape);
    if(owned.margin){frontNativeShapeTree(owned.world,owned.margin);destroy(owned.world,owned.margin);}
    if(owned.shape){frontNativeShapeTree(owned.world,owned.shape);destroy(owned.world,owned.shape);}
}
void stepLifetimeProbe(void* world);
void injectSolverFault(const HandBodyLease& lease);
void verifySolverRecovery(unsigned side,const HandBodyLease& lease,const HandSolverDecision& decision);
void prepareHandDrive(unsigned side,const HandBodyLease& lease,uint64_t step,float delta,bool active);
void prepareFreeHandPairDrive(void* world,float delta);
void recoverStalledFreeHands(void* world,float delta);
bool verifyPrivateFreeHandRecovery(uint64_t epoch,void* world,unsigned fit,unsigned cycle);
bool freeHandRecoveryCorridor(unsigned side,const HandBodyLease& lease,const Matrix& from,const Matrix& to,bool translatingPair=false,int* rejectedAt=nullptr);
bool gunIndexStepDiagnostic();
void captureGunIndexStep(unsigned side,const HandBodyLease& lease);
void reportGunIndexStep(unsigned side,const HandBodyLease& lease,uint64_t step,float delta,const HandBodyState& before);
using DestroyBody=void (*)(void*,void*);
DestroyBody originalDestroyBody=nullptr;
unsigned observedUpdates=0,observedDestructions=0;
bool privatePumpCapture132() {
    static const bool enabled=[](){
        wchar_t flag[4]{};
        for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_PUMP_CAPTURE132"})
            if(GetEnvironmentVariableW(name,flag,4)!=1||flag[0]!=L'1')return false;
        return true;
    }();
    return enabled;
}
struct PrivateReleaseTiming536 {
    const char* name;uint64_t start;
    explicit PrivateReleaseTiming536(const char* label):name(label),start(privatePhysicalRoundSourceFrame()?GetTickCount64():0){}
    ~PrivateReleaseTiming536(){
        if(!start)return;const auto elapsed=GetTickCount64()-start;
        static unsigned reports=0;
        if(elapsed>=10&&reports++<48)log("Release timing536: phase=%s ms=%llu",name,static_cast<unsigned long long>(elapsed));
    }
};
// R87 diagnostic (tr-stallrollback on 1790): rejected hand solver steps per side (read by
// reportFreeHandStuck; counting only, never a gate).
unsigned handSolverRollbacks[2]{};
void worldUpdate(void* world,float delta) {
    // R21: list snapshots never span a physics step (world_list_cache.h).
    worldListCache.adopt(GetCurrentThreadId());worldListCache.invalidate();
    struct ListEpochAfterStep {~ListEpochAfterStep(){worldListCache.invalidate();}} listEpochAfterStep;
    observeWeaponRestoreStep243(world);
    const auto loadingClock165=loadingClockBegin165(world);
    clearLooseGuides(loadingClock165);
    const auto traceEpoch143=privateInputTiming143()&&scriptLifecycle()?scriptLifecycle()->epoch:0;
    InputIntervalScope143 traceWorld143(traceEpoch143,InputInterval143::PhysicsWorld,reinterpret_cast<uintptr_t>(world));
    // Private Map callbacks may publish several fresh controller samples
    // during native catch-up steps before rendering. Finish their existing
    // owner-thread sampler/presenter here, before capturing any body lease or
    // entering Newton. Other worlds, nested updates and real XR never enter.
    if(!physicsDepth&&!destructionDepth&&privatePhysicalRoundSourceFrame()){
        const auto* sourceState144=scriptLifecycle();bool leasedWorld144=false;
        if(sourceState144&&nativeHandWorldReady(sourceState144->epoch,world)){
            for(unsigned side=0;side<2;++side){const auto* hand144=bodyLeases.find(bodyLeases.at(side));
                if(hand144&&hand144->epoch==sourceState144->epoch&&hand144->world==reinterpret_cast<uintptr_t>(world))leasedWorld144=true;}
            if(leasedWorld144)samplePrivatePhysicalSourceStep144(sourceState144->epoch);
        }
    }
    const auto pumpStart132=privatePumpCapture132()&&pumpContactProxy129.body&&pumpContactProxy129.world==world?GetTickCount64():0;
    const bool portTiming158=nativeFineCylinderDiagnostic119()&&shotgunContact157.world==world;
    const auto fineStart119=nativeFineCylinderDiagnostic119()&&(fineCylinderProbe118.world==world||portTiming158)?GetTickCount64():0;
    if(!physicsDepth&&!destructionDepth)validateFineCylinderProbe118(world);
    if(!physicsDepth&&!destructionDepth)validateShotgunRoundContact157(world);
    if(!physicsDepth&&!destructionDepth)validatePumpContactProxy129(world);
    if(!physicsDepth&&!destructionDepth)validateCylinderHandContact167(world);
    if(!physicsDepth&&!destructionDepth){PrivateReleaseTiming536 timing("pump-binding");tickPumpBinding136(world);}
    if(!physicsDepth&&!destructionDepth)flushTerminalNativeAmmo108(world);
    if(!physicsDepth&&!destructionDepth)publishLooseAmmoBodies248(world);
    if(!physicsDepth&&!destructionDepth)for(unsigned part=0;part<2;++part) {
        const auto& proxy=healthContactProxies[part];
        if(proxy.world!=world)continue;
        const auto* state=scriptLifecycle();const auto now=GetTickCount64();
        const auto* left=bodyLeases.find(bodyLeases.at(proxy.side<2?proxy.side:0));
        const bool diagnostic=privateWorldActive&&privateFlareResponseActive;
        bool valid=state&&(bvr_world_interaction_enabled(state)||diagnostic)&&state->epoch==proxy.epoch&&
            now>=proxy.stamp&&now-proxy.stamp<=100&&
            (diagnostic||(left&&left->warmed&&left->epoch==proxy.epoch&&
            left->world==reinterpret_cast<uintptr_t>(world)));
        if(valid&&!diagnostic) {
            auto* owner=reinterpret_cast<unsigned char* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&proxy.owner);
            valid=owner&&!owner[0x610];
        }
        if(!valid)clearHealthContactProxy(part);
    }
    if(!physicsDepth&&!destructionDepth&&flareContactProxy.world==world) {
        const auto* state=scriptLifecycle();const auto now=GetTickCount64();
        if(!state||(!bvr_world_interaction_enabled(state)&&!(privateWorldActive&&privateFlareResponseActive))||state->epoch!=flareContactProxy.epoch||
           now<flareContactProxy.stamp||now-flareContactProxy.stamp>100) {
            if(privateWorldActive)log("Private flare proxy expired: state=%d interaction=%d epochMatch=%d age=%llu",state!=nullptr,state&&bvr_world_interaction_enabled(state),state&&state->epoch==flareContactProxy.epoch,static_cast<unsigned long long>(now-flareContactProxy.stamp));
            clearFlareContactProxy();
        }
        else if(!privateWorldActive) {
            auto* owner=reinterpret_cast<unsigned char* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&flareContactProxy.owner);
            if(!owner||owner[0x610])clearFlareContactProxy();
        }
    }
    // R12 #1: handle proxies live only while the script refreshes them.
    if(!physicsDepth&&!destructionDepth)for(unsigned slot=0;slot<handleProxySlotCount;++slot){
        auto& proxy=handleProxies[slot];if(!proxy.body||proxy.world!=world)continue;
        const auto* state=scriptLifecycle();const auto now=GetTickCount64();
        if(proxy.retiring||!state||!bvr_world_interaction_enabled(state)||state->epoch!=proxy.epoch||
           now<proxy.stamp||now-proxy.stamp>100)clearHandleProxy(slot);
    }
    grabIntent.cancel(); // A script nomination cannot span any physics update.
    if(!physicsDepth&&!destructionDepth)tickPlayerCapsuleExclusion(world); // R87, before Newton and the character update
    if(!physicsDepth&&!destructionDepth)for(auto& pending:releaseRequests)if(pending) {
        const auto ticket=pending;
        if(!bodyLeases.find(ticket)||releaseNativeHandBody(ticket))pending=0;
    }
    // HPL retains contact/body pointers through SolveContacts and its final
    // transform pass. Native shapes/bodies may only be changed outside the
    // OUTER update, even after NewtonUpdate itself has already returned.
    HandBodyLease before[2]{};
    HandBodyState preSolver[2]{};
    uint64_t stepNumbers[2]{};
    if(!physicsDepth&&!destructionDepth&&std::isfinite(delta)&&delta>0) {
        keepNativeHingeBrace(world);
        prepareFreeHandPairDrive(world,delta);
        const auto* state=scriptLifecycle();
        for(unsigned side=0;side<2;++side) {
            auto* lease=bodyLeases.find(bodyLeases.at(side));
            if(lease&&lease->world==reinterpret_cast<uintptr_t>(world)) {
                if(privatePhysicalRoundSourceFrame())privatePhysicsContext647={lease->world,lease->epoch};
                before[side]=*lease;
                const bool active=state&&state->epoch==lease->epoch&&bvr_world_ready(state)&&!bvr_hands_suspended(state)&&
                   targetTicks[side]&&GetTickCount64()-targetTicks[side]<=100;
                if(!active) {
                    if(gameplayHolds[side].body&&privatePhysicalRoundSourceFrame()){
                        static unsigned reports169=0;
                        if(reports169++<16)log("Native held inactivity169: side=%u age=%llu delta=%g state=%d ready=%d pause=%d inventory=%d cinematic=%d tracked=%d retained=%d warmed=%d step=%llu",
                            side,static_cast<unsigned long long>(targetTicks[side]?GetTickCount64()-targetTicks[side]:UINT64_MAX),delta,
                            state!=nullptr,state&&bvr_world_ready(state),state?state->pause:0,state?state->inventory:0,state?state->cinematic:0,
                            handRequests[side].tracked,handRequests[side].retainedSafe,lease->warmed,
                            static_cast<unsigned long long>(handPhysicsSteps[side]));
                    }
                    handJoints[side].park();
                    // Preserve the timestamp (never refresh it) for a stale-only
                    // park. Ownership can wait; drive/action freshness cannot.
                    if(!state||state->epoch!=lease->epoch||!bvr_world_ready(state)||bvr_hands_suspended(state)){
                        traceTargetClear261(side,__LINE__);targetTicks[side]=0;
                    }
                    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(reinterpret_cast<void*>(lease->body),false);
                }
                if(!playerBodies.ready(lease->epoch,lease->world))
                    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(reinterpret_cast<void*>(lease->body),false);
                if(privatePhysicalRoundSourceFrame()&&gripEdges[side].pendingFreshPress(lease->id,GetTickCount64())){
                    static unsigned reports642=0;
                    if(reports642++<12){
                        NewtonHandJoint::ContactPoints points642;unsigned count642=0;HandBodyState state642{};
                        const bool contacts642=handJoints[side].snapshotContactPoints(points642,count642);
                        const bool pose642=handJoints[side].snapshot(state642);
                        log("Fresh press642: side=%u hand=%llu precedingStep=%llu press=%lld valid=%d contacts=%u pose=%d p=(%g,%g,%g) v=(%g,%g,%g) target=(%g,%g,%g)",
                            side,static_cast<unsigned long long>(lease->id),static_cast<unsigned long long>(handPhysicsSteps[side]),
                            static_cast<long long>(gripEdges[side].pendingFreshPress(lease->id,GetTickCount64())),contacts642,count642,pose642,
                            state642.pose.m[3],state642.pose.m[7],state642.pose.m[11],state642.velocity.x,state642.velocity.y,state642.velocity.z,
                            handRequests[side].target.m[3],handRequests[side].target.m[7],handRequests[side].target.m[11]);
                    }
                }
                capturePressTouch663(side,*lease,world,active);
                const auto step=++handPhysicsSteps[side];
                const bool inputActive=active&&handRequests[side].tracked&&!handRequests[side].retainedSafe;
                const bool recoveryWarm=authoredHeldWarmStep(side,*lease,step);
                const bool pumpWarm=pumpWarmStep137(side,*lease,step);
                const bool edgeEligible=inputActive&&(lease->warmed||recoveryWarm||pumpWarm)&&playerBodies.ready(lease->epoch,lease->world);
                // R33 DIAGNOSTIC (pump regrab: a fresh press lost its catch): a step that is not
                // eligible while a press is pending or live cancels that press for good. Which
                // condition failed, bounded. Read-only.
                if(!edgeEligible&&(gripEdges[side].pendingFreshPress(lease->id,GetTickCount64())||gripEdges[side].catchPress(lease->id,GetTickCount64()))){
                    static unsigned reports=0;
                    if(log&&reports++<40)log("Grip press cancelled by step: side=%u hand=%llu step=%llu active=%d tracked=%d retainedSafe=%d warmed=%d recoveryWarm=%d pumpWarm=%d playerReady=%d",
                        side,static_cast<unsigned long long>(lease->id),static_cast<unsigned long long>(step),active,handRequests[side].tracked,
                        handRequests[side].retainedSafe,lease->warmed,recoveryWarm,pumpWarm,playerBodies.ready(lease->epoch,lease->world));
                }
                gripEdges[side].beginStep(lease->id,step,GetTickCount64(),edgeEligible);
                const bool inventoryShellWarm=recoveryWarm&&gameplayHolds[side].inventoryOrigin&&
                    gameplayHolds[side].inventoryTool==HandTool::ShotgunRound;
                inventoryGripEdges[side].beginStep(lease->id,step,GetTickCount64(),inputActive&&(lease->warmed||inventoryShellWarm)&&
                    playerBodies.ready(lease->epoch,lease->world));
                if(handJoints[side].beginStep(lease->epoch,step)) {
                    handJoints[side].snapshot(preSolver[side]);
                    stepNumbers[side]=step;{PrivateReleaseTiming536 timing("hand-drive");prepareHandDrive(side,*lease,step,delta,active);}
                }
                else {
                    // An already-invalid body must not enter Newton again.
                    // We are still before the outer update, so removal is safe.
                    const auto ticket=lease->id;before[side]={};
                    const bool released=releaseNativeHandBody(ticket);
                    log("Native hand invalid pre-step state quarantined: id=%llu released=%d",static_cast<unsigned long long>(ticket),released);
                }
            }
        }
    }
    if(!physicsDepth&&!destructionDepth){PrivateReleaseTiming536 timing("held-update");stepGameplayHolds(world,delta);}
    if(!physicsDepth&&!destructionDepth&&privateHeldReject.phase==2&&privateHeldReject.side<2){
        const unsigned side=privateHeldReject.side;privateHeldReject={};
        log("Private held step reject: side=%u targetCleared=%d held=%d (held update after the rejected step, no drive between)",
            side,int(targetTicks[side]==0),int(gameplayHolds[side].body!=0));
    }
    if(!physicsDepth&&!destructionDepth&&cylinderHandContact167.world==world&&!cylinderHandContact167.retiring){
        cylinderHandContact167.joinedPose=cylinderHandContact167.pose;
        cylinderHandContact167.joinedDirection=cylinderHandContact167.direction;
        const unsigned side=cylinderHandContact167.side;
        cylinderHandContact167.joinedStep=side<2?handPhysicsSteps[side]:0;
    }
    if(!physicsDepth&&!destructionDepth&&shotgunContact157.world==world&&!shotgunContact157.retiring){
        // Joined-step frames also identify the loading flap's actual contact
        // torque. Later animation updates must not relabel those contacts.
        const unsigned side=shotgunContact157.side;
        Matrix borrowedPoses[9];void* borrowedBodies[9]{};bool borrowedRead[9]{};
        for(unsigned i=0;i<shotgunRoundContact157::partCount;++i){auto& part=shotgunContact157.parts[i];
            if(!part.body||!part.positioned)continue;
            if(shotgunContact157.borrowedCarrier){
                const unsigned bone=shotgunRoundContact157::meshes[i].boneIndex;
                if(!borrowedRead[bone]){
                    readBorrowedShotgunPart(shotgunContact157.epoch,world,shotgunContact157.gun,
                        bone,borrowedBodies[bone],borrowedPoses[bone]);borrowedRead[bone]=true;
                }
                if(!borrowedBodies[bone]||borrowedBodies[bone]!=part.body){
                    part.joinedStep160=0;continue;
                }
                part.pose=borrowedPoses[bone];
            }
            part.joinedPose160=part.pose;part.joinedStep160=side<2?handPhysicsSteps[side]:0;
        }
    }
    const auto fineNativeStart119=fineStart119?GetTickCount64():0;
    static unsigned fineTimingReports123=0;
    static unsigned slowReports371=0,captureSteps371=0;
    static const bool severeTiming612=[](){wchar_t v[4]{};return
        GetEnvironmentVariableW(L"BUNKER_VR_NEWTON_PROFILE_SEVERE",v,4)==1&&v[0]==L'1';}();
    const bool privateTiming371=traceEpoch143&&slowReports371<24&&captureSteps371++<(severeTiming612?8192u:4096u);
    const auto start371=privateTiming371?GetTickCount64():0;
    static const bool profileOnly785=[](){wchar_t test[4]{},flag[4]{};return
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1&&test[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_NEWTON_PROFILE_ONLY",flag,4)==1&&flag[0]==L'1';}();
    const bool shellSolverCapture=weaponContactTrace246() && perfEnabled() &&
        GetTickCount64()<=perfState().shellCaptureUntil.load(std::memory_order_relaxed);
    const bool fineTiming123=!profileOnly785&&((fineStart119&&(portTiming158||fineTimingReports123<192))||privateTiming371||shellSolverCapture)&&ammo::kernel::beginFineTiming123();
    observePrivateWeaponStep754(world,delta,false);
    beginPrivateSourceStepTrace(world,delta);
    const auto pumpNativeStart132=pumpStart132?GetTickCount64():0;
    const auto solveEntered418=GetTickCount64();
    // Private isolated profiling only. The supported Newton binary stores the
    // optional public clock at +2460 (NewtonSetPerformanceClock). Never
    // replace another profiler's clock, or restore through a retired world.
    static const bool profileSolver=[](){wchar_t v[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_NEWTON_PROFILE",v,4)==1&&v[0]==L'1';}();
    using TickClock=unsigned (*)();
    using SetClock=void (*)(void*,TickClock);
    static const auto setClock=procedure<SetClock>(GetModuleHandleW(L"Newton.dll"),"NewtonSetPerformanceClock");
    static const auto readTicks=procedure<unsigned (*)(const void*,unsigned)>(GetModuleHandleW(L"Newton.dll"),"NewtonReadPerformanceTicks");
    const auto probeClock=+[]()->unsigned{LARGE_INTEGER t{};QueryPerformanceCounter(&t);return t.LowPart;};
    const auto* current=scriptLifecycle();
    const bool publishHandPair=!physicsDepth&&!destructionDepth&&current&&weaponContactAny246.load()&&
        nativeHandWorldReady(current->epoch,world);
    if(publishHandPair)for(unsigned side=0;side<2;++side){
        const auto* hand=bodyLeases.find(bodyLeases.at(side));
        const auto& hold=gameplayHolds[side];
        // Retained-pinch acquisition has already validated the canonical live
        // round, but inventoryTool is assigned only after recovery staging.
        // Keep the same solid hand bounds during that ownership handoff; this
        // publication neither authorizes a grab nor suppresses a contact.
        const bool acquiringAmmunition=hold.acquisitionTool==HandTool::RevolverRound||
            hold.acquisitionTool==HandTool::ShotgunRound;
        const bool ammunition=hold.body&&!hold.releasePending&&hold.hand==bodyLeases.at(side)&&
            hold.epoch==current->epoch&&hold.world==reinterpret_cast<uintptr_t>(world)&&
            (hold.inventoryTool==HandTool::RevolverRound||hold.inventoryTool==HandTool::ShotgunRound||acquiringAmmunition);
        const auto raw=hand&&hand->warmed&&hand->epoch==current->epoch&&hand->world==reinterpret_cast<uintptr_t>(world)&&
            (!hold.body||ammunition)?field<uintptr_t>(reinterpret_cast<void*>(hand->body),0x2b8):0;
        freeSolverHandRaw[side].store(raw);
    }
    void* timedWorld=nullptr;
    if(profileSolver&&traceEpoch143&&setClock&&readTicks&&nativeHandWorldReady(traceEpoch143,world)){
        auto* nw=field<void*>(world,0x240);
        if(nw&&!field<TickClock>(nw,0x2460)){
            timedWorld=nw;
            setClock(nw,probeClock);
        }
    }
    ammo::kernel::Diagnostics profileBefore607;
    const bool profileCounters607=timedWorld&&ammo::kernel::diagnostics(loadingClock165,0,0,profileBefore607);
    const auto processCpu783=[]()->uint64_t{
        FILETIME created{},exited{},kernel{},user{};
        if(!GetProcessTimes(GetCurrentProcess(),&created,&exited,&kernel,&user))return 0;
        return (uint64_t(kernel.dwHighDateTime)<<32)+kernel.dwLowDateTime+
            (uint64_t(user.dwHighDateTime)<<32)+user.dwLowDateTime;
    };
    const uint64_t cpuBefore783=timedWorld?processCpu783():0;
    const auto shellSolverStart=shellSolverCapture?perfNow():0;
    {InputIntervalScope143 traceNative143(traceEpoch143,InputInterval143::NativePhysics,reinterpret_cast<uintptr_t>(world));
        if(publishHandPair)prepareSlideWithdrawal(world);
        PhysicsDepthScope phase(physicsDepth);originalWorldUpdate(world,delta);}
    const double shellSolverMs=shellSolverStart&&perfState().hz>0 ?
        1000.*double(perfNow()-shellSolverStart)/double(perfState().hz):0.;
    const bool slowShellStep=shellSolverMs>=2.;
    if(publishHandPair)endSlideWithdrawalStep();
    const auto solveReturned418=GetTickCount64();
    const uint64_t cpuAfter783=timedWorld?processCpu783():0;
    if(publishHandPair)for(auto& hand:freeSolverHandRaw)hand.store(0);
    if(timedWorld&&nativeHandWorldReady(traceEpoch143,world)&&field<void*>(world,0x240)==timedWorld&&field<TickClock>(timedWorld,0x2460)==probeClock){
        if(profileOnly785){
            // Per-update aggregate only: no per-contact clocks or locks.
            if(quietProfile789.world!=reinterpret_cast<uintptr_t>(world)){
                finishQuietProfile789(reinterpret_cast<void*>(quietProfile789.world));
                quietProfile789.world=reinterpret_cast<uintptr_t>(world);
            }
            auto& count786=quietProfile789.count;auto& total786=quietProfile789.total;
            auto& peak786=quietProfile789.peak;auto& reports786=quietProfile789.reports;
            const uint64_t ticks786=readTicks(timedWorld,0);
            ++count786;total786+=ticks786;
            const bool newPeak786=ticks786>peak786;
            if(newPeak786)peak786=ticks786;
            if((newPeak786||count786%256==0)&&reports786<48){
                ++reports786;LARGE_INTEGER f{};QueryPerformanceFrequency(&f);
                log("Private quiet profile786: count=%llu totalTicks=%llu peakTicks=%llu hz=%lld lastTicks=%llu",
                    (unsigned long long)count786,(unsigned long long)total786,
                    (unsigned long long)peak786,f.QuadPart,(unsigned long long)ticks786);
            }
        }
        static const uint64_t profileMinimum=[](){wchar_t v[4]{};return
            GetEnvironmentVariableW(L"BUNKER_VR_NEWTON_PROFILE_SEVERE",v,4)==1&&v[0]==L'1'?100ull:40ull;}();
        if(slowShellStep){
            static unsigned shellReports=0;
            if(shellReports++<128){
                LARGE_INTEGER frequency{};QueryPerformanceFrequency(&frequency);
                log("Private shell solver: ms=%.4f hz=%lld total=%u collision=%u broad=%u narrow=%u dynamics=%u graph=%u solve=%u forces=%u",
                    shellSolverMs,frequency.QuadPart,readTicks(timedWorld,0),readTicks(timedWorld,1),readTicks(timedWorld,2),
                    readTicks(timedWorld,3),readTicks(timedWorld,4),readTicks(timedWorld,5),readTicks(timedWorld,6),readTicks(timedWorld,7));
            }
        }
        if(solveReturned418-solveEntered418>=profileMinimum){
            static unsigned remaining=18;
            if(remaining){--remaining;LARGE_INTEGER f{};QueryPerformanceFrequency(&f);
                log("Private Newton profile: duration=%llu hz=%lld total=%u collision=%u broad=%u narrow=%u dynamics=%u graph=%u solve=%u forces=%u",
                    static_cast<unsigned long long>(solveReturned418-solveEntered418),f.QuadPart,readTicks(timedWorld,0),readTicks(timedWorld,1),
                    readTicks(timedWorld,2),readTicks(timedWorld,3),readTicks(timedWorld,4),readTicks(timedWorld,5),readTicks(timedWorld,6),readTicks(timedWorld,7));
                if(cpuBefore783&&cpuAfter783>=cpuBefore783)
                    log("Private process CPU783: cpuMs=%.4f elapsedMs=%llu allProcessThreads=1",double(cpuAfter783-cpuBefore783)/10000.,static_cast<unsigned long long>(solveReturned418-solveEntered418));
                ammo::kernel::Diagnostics after607;
                if(profileCounters607&&ammo::kernel::diagnostics(loadingClock165,0,0,after607)){
                    std::ostringstream counters607;
                    const auto delta607=[&](const char* name,const auto& a,const auto& b){
                        counters607<<name<<'=';for(unsigned i=0;i<sizeof(a)/sizeof(a[0]);++i)counters607<<(i?",":"")<<(a[i]-b[i]);counters607<<' ';
                    };
                    delta607("clock",after607.clock,profileBefore607.clock);
                    delta607("requested",after607.requested,profileBefore607.requested);
                    delta607("handDrive",after607.handDrive,profileBefore607.handDrive);
                    counters607<<"maxRequested="<<after607.requested[4];
                    log("Private solver counters607: %s",counters607.str().c_str());
                }
            }
        }
        setClock(timedWorld,nullptr);
    }
    for(unsigned side=0;side<2;++side)if(stepNumbers[side])
        completedWeaponSolves[side]={before[side].id,stepNumbers[side],solveEntered418,solveReturned418};
    finishNativeWeaponMotorStep(world);
    const auto pumpNativeEnd132=pumpStart132?GetTickCount64():0;
    const auto fineNativeDone120=fineStart119?GetTickCount64():0;
    if(fineTiming123) {
        ammo::kernel::FineTiming123 timing;
        const bool captured158=ammo::kernel::endFineTiming123(timing);
        if(captured158&&timing.outsideCalls781){
            static unsigned initial781=0,positive781=0;
            if(timing.outsidePositive781?positive781++<16:initial781++<32)
                log("Outside sweep781: calls=%llu clear=%llu positive=%llu",(unsigned long long)timing.outsideCalls781,(unsigned long long)timing.outsideClear781,(unsigned long long)timing.outsidePositive781);
        }
        static unsigned portInitial158=0,portSlow158=0;
        const bool slow371=privateTiming371&&GetTickCount64()-start371>(severeTiming612?100u:20u);
        static unsigned shellKernelReports=0;
        const bool report158=(slowShellStep&&shellKernelReports++<64)||(fineStart119&&(!portTiming158||portInitial158++<4||
            (GetTickCount64()-fineNativeStart119>20&&portSlow158++<24)))||slow371;
        if(captured158&&report158) {
            if(slow371){++slowReports371;log("Private kernel duration371: milliseconds=%llu step=%u",static_cast<unsigned long long>(GetTickCount64()-start371),captureSteps371);}
            ++fineTimingReports123;std::ostringstream values;
            values<<"update="<<fineTimingReports123<<" frequency="<<timing.frequency<<" valid="<<timing.valid<<" invalid="<<timing.invalid;
            const auto append=[&](const char* name,const uint64_t* rows){values<<" "<<name<<"=";for(unsigned p=0;p<7;++p)values<<(p?",":"")<<rows[p];};
            append("calls",timing.calls);append("samples",timing.samples);append("ticks",timing.ticks);append("peak",timing.peak);
            log("Fine kernel timing123: %s",values.str().c_str());
            for(const auto& pair:timing.pairs784)if(pair.samples)
                log("Private CCD pair784: body=%llx,%llx method=%llx,%llx vertices=%u,%u caller=%x flags=%u samples=%llu",(unsigned long long)pair.body[0],(unsigned long long)pair.body[1],(unsigned long long)pair.method[0],(unsigned long long)pair.method[1],pair.vertices[0],pair.vertices[1],pair.caller,pair.flags,(unsigned long long)pair.samples);
        }
    }
    if(fineStart119) {
        const auto now=GetTickCount64();static unsigned reports=0;
        if(now>=fineStart119&&now-fineStart119>50&&reports++<12)
            log("Fine physics duration119: world=%p total=%llu beforeNative=%llu native=%llu delta=%g",
                world,static_cast<unsigned long long>(now-fineStart119),
                static_cast<unsigned long long>(fineNativeStart119-fineStart119),
                static_cast<unsigned long long>(now-fineNativeStart119),delta);
    }
    endPrivateSourceStepTrace();
    observePrivateWeaponStep754(world,delta,true);
    if(!physicsDepth&&!destructionDepth)flushTerminalNativeAmmo108(world);
    if(!physicsDepth&&!destructionDepth&&std::isfinite(delta)&&delta>0)
        heldForceWindow.finishWorld(reinterpret_cast<uintptr_t>(world));
    const auto* state=scriptLifecycle();
    if(!physicsDepth&&!destructionDepth)for(unsigned side=0;side<2;++side) {
        const auto* lease=bodyLeases.find(before[side].id);
        if(!lease||!stepNumbers[side])continue;
        if(!state||state->epoch!=lease->epoch){handJoints[side].abortStep();continue;}
        if(solverFaultProbe&&lifetimeTickets[side]==lease->id&&stepNumbers[side]==60)injectSolverFault(*lease);
        if(privateWorldActive&&privateGunIndexFaultTicket==lease->id){privateGunIndexFaultTicket=0;injectSolverFault(*lease);}
        if(gunIndexStepDiagnostic())captureGunIndexStep(side,*lease);
        HandSolverDecision decision;
        const bool solved=handJoints[side].finishStep(lease->epoch,stepNumbers[side],decision)&&!decision.rollback;
        // R87 C1 private fixture (stallrollback): this completed step is handled as a rejected one.
        const bool forcedReject=solved&&privateHeldReject.phase==1&&privateHeldReject.side==side&&
            privatePhysicalRoundSourceFrame()&&gameplayHolds[side].body!=0;
        if(forcedReject){privateHeldReject.phase=2;log("Private held step reject: side=%u step=%llu forced=1 (target cleared until the next held update)",
            side,static_cast<unsigned long long>(stepNumbers[side]));}
        const bool accepted=solved&&!forcedReject;
        successfulHandSteps[side]=accepted?stepNumbers[side]:0;
        if(!accepted) {
            if(gunIndexStepDiagnostic())reportGunIndexStep(side,*lease,stepNumbers[side],delta,preSolver[side]);
            gripEdges[side].finishStep(lease->id,stepNumbers[side],false);
            inventoryGripEdges[side].finishStep(lease->id,stepNumbers[side],false);
            if(!readyRevolverHand(side))resetSurfaceGuard(side);
            contactVisual[side].reset();
            contactClearSteps[side]=0;gestureMotion[side].reset();
            traceTargetClear261(side,__LINE__);targetTicks[side]=0;
            targetHistory[side].reset();handIdle[side].reset();recoveryHold[side]=decision.contactHold?referenceHoldSteps(decision.contactHold,delta):0;
            reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(reinterpret_cast<void*>(lease->body),false);
            if(decision.rollback)++handSolverRollbacks[side];
            log("Native hand solver recovery: id=%llu rollback=%d",static_cast<unsigned long long>(lease->id),decision.rollback);
            if(privateWorldActive)handJoints[side].visitRecentSubsteps(
                [&](unsigned index,const HandBodyState& body,Vec3 force,Vec3 torque,float dt,HandServoMode mode) {
                    log("Native private solver trace: step=%llu sample=%u dt=%g mode=%u p=(%g,%g,%g) v=(%g,%g,%g) w=(%g,%g,%g) f=(%g,%g,%g) t=(%g,%g,%g)",
                        static_cast<unsigned long long>(stepNumbers[side]),index,dt,static_cast<unsigned>(mode),
                        body.pose.m[3],body.pose.m[7],body.pose.m[11],body.velocity.x,body.velocity.y,body.velocity.z,
                        body.omega.x,body.omega.y,body.omega.z,force.x,force.y,force.z,torque.x,torque.y,torque.z);
                });
            if(solverFaultProbe&&decision.rollback)verifySolverRecovery(side,*lease,decision);
        }
        else if(handJoints[side].hasContact()) {
            gripEdges[side].finishStep(lease->id,stepNumbers[side],true);
            inventoryGripEdges[side].finishStep(lease->id,stepNumbers[side],true);
            contactClearSteps[side]=0;
            if(lease->warmed&&handModes[side]==HandServoMode::Free&&targetTicks[side])
                contactVisual[side].arm(lease->id,lastHandDisplayTime,delta,preSolver[side].pose,decision.state.pose);
            surfaceGuardStep(side,*lease,preSolver[side]);
        }
        else {
            gripEdges[side].finishStep(lease->id,stepNumbers[side],true);
            inventoryGripEdges[side].finishStep(lease->id,stepNumbers[side],true);
            contactClearSteps[side]=std::min(contactClearSteps[side]+1,1000u);
            surfaceGuardStep(side,*lease,preSolver[side]);
        }
    }
    if(!physicsDepth&&!destructionDepth&&state&&bvr_world_ready(state))
        for(unsigned side=0;side<2;++side)
            if(stepNumbers[side] && successfulHandSteps[side]==stepNumbers[side] &&
               stepNumbers[1-side] && successfulHandSteps[1-side]==stepNumbers[1-side])
                finishHeldPropPeerContact(side,world,stepNumbers[side]);
    if(!physicsDepth&&!destructionDepth&&state&&bvr_world_ready(state))
        for(const auto& lease:before)bodyLeases.finishWarmup(lease,state->epoch,delta);
    if(!physicsDepth&&!destructionDepth)for(unsigned side=0;side<2;++side)
        if(gameplayHolds[side].weaponAlignmentPendingStep947)
            resumePrimaryWeaponAlignment946(side,GetTickCount64());
    if(!physicsDepth&&!destructionDepth)stepLifetimeProbe(world);
    // R14 remote grab: velocity-only pulls, outside NewtonUpdate.
    if(!physicsDepth&&!destructionDepth&&std::isfinite(delta)&&delta>0){
        if(remoteGrabMode())stepRemotePulls(world,delta);
        if(gameplayMetric.unitsPerMetre!=1.f||requestedGameplayMetric.unitsPerMetre!=1.f||
           metricHandFits.scale[0]!=1.f||metricHandFits.scale[1]!=1.f)stepWorldSize(world);
    }
    if(!physicsDepth&&!destructionDepth)for(auto& pending:releaseRequests)if(pending) {
        const auto ticket=pending;
        if(!bodyLeases.find(ticket)||releaseNativeHandBody(ticket))pending=0;
    }
    // Logging the identity does not dereference it: a script callback inside
    // the original call may have retired this world.
    if(!physicsDepth&&observedUpdates<3) {
        ++observedUpdates;log("HPL outer physics update returned: world=%p dt=%g depth=0",world,delta);
    }
    if(!physicsDepth&&!destructionDepth)snapShotgunMovingParts353(world);   // R35: moving parts are bones
    if(!physicsDepth&&!destructionDepth)calmLooseRoundsUnderFreeHands(world);   // R37 debug 2a item 5
    // R36 (r36i trace: the render shift moved all 18 gun bones exactly by its correction, yet the
    // drawn frame bone stayed 0-35 mm off the shifted frame BODY during a swing): the engine copies
    // a skinned carrier's bones from its physics bodies in the mesh update, which runs before the
    // physics step, so the drawn gun was one step behind its own bodies. After the step (and the
    // part snap) a held gun's mesh runs its own update with dt 0 (UpdateLogic 0x140338a50 sets the
    // re-skin flag for awake skeleton bodies, PostUpdateLogic 0x14032ee10 copies them to the bones).
    if(!physicsDepth&&!destructionDepth)refreshHeldGunBonesAfterStep360(world);
    if(!physicsDepth&&!destructionDepth)refreshHeldShotgunPump(world);
    if(!physicsDepth&&!destructionDepth)for(unsigned side=0;side<2;++side){
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(!lease||lease->world!=reinterpret_cast<uintptr_t>(world)||gripEdges[side].observe().pressed)continue;
        NativeHandTouch points648[128];unsigned count648=0;
        if(readNativeHandTouches(lease->id,handPhysicsSteps[side],points648,count648)&&count648){
            auto& saved648=recentTouches648[side];
            saved648.hand=lease->id;saved648.epoch=lease->epoch;saved648.world=lease->world;
            saved648.revision=touchRevision;saved648.step=handPhysicsSteps[side];saved648.time=bvrMonotonicMs();   /* R88l (finding 6): QPC ms, as every consumer */ saved648.count=count648;
            saved648.target=handRequests[side].target;
            std::memcpy(saved648.points,points648,count648*sizeof(NativeHandTouch));
        }
    }
    if(!physicsDepth&&!destructionDepth)recoverStalledFreeHands(world,delta);
    publishNativeHeldSaveSnapshot();
    if(pumpStart132) {
        const auto end=GetTickCount64();static unsigned initial=0,slow=0;
        if(initial++<8||(end-pumpStart132>20&&slow++<24))
            log("Native pump physics timing132: before=%llu native=%llu after=%llu total=%llu step0=%llu step1=%llu dt=%g",
                static_cast<unsigned long long>(pumpNativeStart132-pumpStart132),static_cast<unsigned long long>(pumpNativeEnd132-pumpNativeStart132),
                static_cast<unsigned long long>(end-pumpNativeEnd132),static_cast<unsigned long long>(end-pumpStart132),
                static_cast<unsigned long long>(handPhysicsSteps[0]),static_cast<unsigned long long>(handPhysicsSteps[1]),delta);
    }
    if(fineStart119) {
        const auto now=GetTickCount64();static unsigned reports=0;
        if(reports++<192)log("Fine physics timing120: start=%llu end=%llu before=%llu native=%llu after=%llu step0=%llu step1=%llu dt=%g",
            static_cast<unsigned long long>(fineStart119),static_cast<unsigned long long>(now),
            static_cast<unsigned long long>(fineNativeStart119-fineStart119),
            static_cast<unsigned long long>(fineNativeDone120-fineNativeStart119),
            static_cast<unsigned long long>(now-fineNativeDone120),
            static_cast<unsigned long long>(handPhysicsSteps[0]),static_cast<unsigned long long>(handPhysicsSteps[1]),delta);
    }
    loadingClockComplete165(loadingClock165,delta);
}
void* worldDestroy(void* world,uint64_t flags) {
    worldListCache.invalidate();
    retireNativeHingeBrace(world,nullptr);
    finishQuietProfile789(world);
    if(privatePhysicsContext647.world==reinterpret_cast<uintptr_t>(world))privatePhysicsContext647={};
    retireWeaponContact246(world,nullptr);
    retireWeaponRestoreWorld243(world);
    retireNativeWeaponAssembly(world,nullptr);
    if(cylinderHandContact167.world==world)clearCylinderHandContact167(true);
    if(pumpContactProxy129.world==world)clearPumpContactProxy129(true);
    if(fineCylinderProbe118.world==world)clearFineCylinderProbe118(true);
    if(shotgunContact157.world==world)clearShotgunRoundContact157(true);
    retireNativeAmmoWorld100(world);
    retirePrivateSourceStepTrace(world,nullptr);
    roundObservationWorlds.retire(reinterpret_cast<uintptr_t>(world));
    privateGunIndexFaultTicket=0;
    for(unsigned part=0;part<2;++part)if(healthContactProxies[part].world==world)clearHealthContactProxy(part,true);
    if(flareContactProxy.world==world)clearFlareContactProxy(true);
    for(unsigned slot=0;slot<handleProxySlotCount;++slot)if(handleProxies[slot].world==world)clearHandleProxy(slot,true);retireRemoteGrabWorld(world);
    clearNativeHeldSaveSnapshot();
    grabIntent.cancel();
    grabOwners.retireWorld(reinterpret_cast<uintptr_t>(world));
    for(auto& hold:gameplayHolds)if(hold.world==reinterpret_cast<uintptr_t>(world))hold={};
    heldForceWindow.finishWorld(reinterpret_cast<uintptr_t>(world));
    for(auto& receipt:readySurface)receipt={};
    if(!++touchRevision)++touchRevision;
    PhysicsDepthScope phase(destructionDepth);
    heldBodies.retireWorld(reinterpret_cast<uintptr_t>(world),[](uint64_t ticket){heldFlags.retire(ticket);heldGrips.retire(ticket);});
    retireNativeHandWorld(world);
    // DestroyAll walks remaining shapes in insertion order and directly calls
    // their destructors. Unowned compound children occur before their parent;
    // leaving a cached compound there double-frees children. Release pending
    // roots through DestroyShape before native bulk teardown starts, while the
    // world and Newton instance are live. The destruction fence blocks reentry.
    for(unsigned side=0;side<2;++side)if(candidates[side].world==world)discardCandidate(side);
    for(unsigned side=0;side<2;++side)if(fingerQueries[side].world==world)discardFingerQueries(side);
    for(unsigned side=0;side<2;++side) {
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(lease&&lease->world==reinterpret_cast<uintptr_t>(world))handJoints[side].forget();
    }
    bodyLeases.retireWorld(reinterpret_cast<uintptr_t>(world));
    playerBodies.retireWorld(reinterpret_cast<uintptr_t>(world));
    playerCapsule.retireWorld(reinterpret_cast<uintptr_t>(world));softDoorLeaves.clear();
    if(playerCapsuleWorld==reinterpret_cast<uintptr_t>(world))clearPlayerCapsuleExclusion();
    looseAmmoBodies248.forgetWorld(reinterpret_cast<uintptr_t>(world));
    if(pumpHandExclusion353.world==reinterpret_cast<uintptr_t>(world))finishPumpHandExclusion353("world-gone");
    if(playerBodyWorld==reinterpret_cast<uintptr_t>(world))playerBodyWorld=0;
    if(observedDestructions++<3)log("HPL physics world teardown entered: world=%p updateDepth=%u",world,physicsDepth);
    void* result=originalWorldDestroy(world,flags);
    return result;
}
void destroyBody(void* world,void* body) {
    worldListCache.invalidate();
    retireNativeHingeBrace(world,body);
    looseAmmoBodies248.forget(reinterpret_cast<uintptr_t>(body));
    retireWeaponContact246(world,body);
    retireNativeWeaponAssembly(world,body);
    retireCylinderHandContact167(world,body);
    retireFineCylinderBody118(world,body);
    retireShotgunRoundContact157(world,body);
    retirePumpContactBody129(world,body);
    retireNativeAmmoBody100(world,body);
    retirePrivateSourceStepTrace(world,body);
    for(auto& proxy:healthContactProxies)if(proxy.world==world&&proxy.body==body)proxy={};
    if(flareContactProxy.world==world&&flareContactProxy.body==body)flareContactProxy={};
    // A destroyed proxy is forgotten; a destroyed DOOR retires its proxies
    // (never dereference the old door address afterwards).
    for(unsigned slot=0;slot<handleProxySlotCount;++slot){
        auto& proxy=handleProxies[slot];
        if(proxy.world!=world)continue;
        if(proxy.body==body)proxy={};
        else if(proxy.door==body)clearHandleProxy(slot,true);
    }
    clearNativeHeldSaveSnapshot();
    grabIntent.cancel(); // Invalidate before native listeners can reenter.
    heldForceWindow.retireBody(reinterpret_cast<uintptr_t>(body));
    for(auto& receipt:readySurface)if(receipt.point.touch.body==body)receipt={};
    if(!++touchRevision)++touchRevision;
    heldBodies.retireBody(reinterpret_cast<uintptr_t>(body),[](uint64_t ticket){heldFlags.retire(ticket);heldGrips.retire(ticket);});
    // HPL can destroy a body independently of map teardown. Invalidate before
    // native listeners run, including callbacks that reenter the VR bridge.
    for(unsigned side=0;side<2;++side) {
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(lease&&lease->body==reinterpret_cast<uintptr_t>(body)){handJoints[side].forget();contactVisual[side].reset();}
    }
    bodyLeases.retireBody(reinterpret_cast<uintptr_t>(body));
    playerBodies.retireBody(reinterpret_cast<uintptr_t>(body));
    playerCapsule.retireBody(reinterpret_cast<uintptr_t>(body));softDoorLeaves.retire(reinterpret_cast<uintptr_t>(body));
    if(playerCapsuleBody.load(std::memory_order_relaxed)==reinterpret_cast<uintptr_t>(body))playerCapsuleBody.store(0,std::memory_order_release);
    PhysicsDepthScope phase(destructionDepth);
    originalDestroyBody(world,body);
}
using BodyCount=int (*)(const void*);
using BodyData=void* (*)(const void*);
BodyCount bodyCount=nullptr;
void* (*createFittedModifier)(const void*,const void*,int)=nullptr;
void (*releaseFittedSource)(const void*,const void*)=nullptr;
BodyData bodyData=nullptr;
// Newton consumes a full 32-bit return value. Ghidra infers bool from the
// native branches, but every native exit writes EAX, not merely AL.
using Overlap=int (*)(const void*,const void*,const void*,int);
Overlap originalOverlap=nullptr;
using Collision=const void* (*)(const void*);
using Trigger=int (*)(const void*);
Collision bodyCollision=nullptr;
Trigger collisionTrigger=nullptr;
void (*invalidateContacts)(const void*)=nullptr;
using ScanBodies=void (*)(const void*,const float*,const float*,void (*)(const void*,void*),void*);
ScanBodies scanBodies=nullptr;
void (*getBodyMatrix)(const void*,float*)=nullptr;
bool handWrapper(const void* wrapper) {
    if(!wrapper)return false;
    for(unsigned side=0;side<2;++side) {
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(lease&&lease->body==reinterpret_cast<uintptr_t>(wrapper))return true;
    }
    return false;
}
// R29 cleanup: the unreferenced test switch HAND_PAIR_DISABLE205 is removed.
// User decision (2026-11-29, R88m): "When I touch my VR hands together, it lags the game tremendously ... In SOMA
// VR, the VR hands have no collision when they touch each other". Decision A-1 had kept two EMPTY hands solid
// against each other; the two VR hands now never collide, empty or not (SOMA parity). This disables the Newton
// hand-hand pair (handOverlap), the explicit hand/finger sweeps against the other hand (excludedHandPair), the
// free-hand pair drive and the touching-pair display (both gated by currentHandPair204).
bool handPairEnabled205(){return false;}
bool authoredWeaponHand(unsigned side,bool readyOnly=false){
    if(side>=2)return false;
    const auto& hold=gameplayHolds[side];
    const auto& binding=hold.weaponRecovery.binding();
    const auto phase=hold.weaponRecovery.phase();
    if((readyOnly?(phase!=RoundRecoveryPhase::Ready||binding.kind>1):
        (phase==RoundRecoveryPhase::Empty||binding.kind>1||!hold.weaponHandleEligible))||
       hold.weaponSupport||hold.releasePending||!hold.hand||binding.hand!=bodyLeases.at(side)||
       binding.hand!=hold.hand||binding.body!=hold.body||binding.epoch!=hold.epoch||
       binding.owner!=hold.semantic.entityID)return false;
    const auto* frame=heldBodies.find(hold.body);
    return frame&&frame->world==hold.world&&frame->epoch==hold.epoch&&frame->owner==hold.semantic.owner;
}
bool readyWeaponHand(unsigned side){return authoredWeaponHand(side,true);}
bool readyRevolverHand(unsigned side){return readyWeaponHand(side)&&gameplayHolds[side].weaponRecovery.binding().kind==0;}
// Decision A-1 (2026-11-09): SOMA never lets the two VR hands collide. The
// batch-204 hand-to-hand solidity is kept only for two EMPTY hands; whenever
// either hand holds a body or presents a held/operated tool (gun, round,
// grenade, lantern cord, pump, mechanism, ...), the hands pass through each
// other so reloading, pin and cord pulls and two-hand grips can meet
// (1078 headset defects #2 and #5).
bool loadingRoundHand205(unsigned side){
    if(side>=2)return false;
    const auto& hold=gameplayHolds[side];
    const auto tool=nativeHandToolKind(side);
    return tool==unsigned(HandTool::RevolverRound)||tool==unsigned(HandTool::ShotgunRound)||
        (hold.body&&(hold.acquisitionTool==HandTool::RevolverRound||hold.acquisitionTool==HandTool::ShotgunRound||
                     hold.inventoryTool==HandTool::RevolverRound||hold.inventoryTool==HandTool::ShotgunRound||
                     hold.roundRecovery.binding().kind<=1));
}
bool handOccupied205(unsigned side){
    return side<2&&(gameplayHolds[side].body!=0||nativeHandToolActive(side));
}
bool currentHandPair204(const void* a,const void* b){
    if(!handPairEnabled205())return false;
    if(!a||!b||a==b)return false;
    if(handOccupied205(0)||handOccupied205(1))return false;
    const auto* left=bodyLeases.find(bodyLeases.at(0));
    const auto* right=bodyLeases.find(bodyLeases.at(1));
    return left&&right&&left->warmed&&right->warmed&&left->epoch==right->epoch&&left->world==right->world&&
        !readyWeaponHand(0)&&!readyWeaponHand(1)&&
        ((left->body==reinterpret_cast<uintptr_t>(a)&&right->body==reinterpret_cast<uintptr_t>(b))||
         (left->body==reinterpret_cast<uintptr_t>(b)&&right->body==reinterpret_cast<uintptr_t>(a)));
}
bool excludedHandPair(const void* other,const void* wrapper,unsigned side=2) {
    // Once a native authorized handle grip starts handoff, its own assembly
    // must not fight the authored fingers. The gun remains solid to the world.
    if(side<2&&wrapper&&authoredWeaponHand(side)){
        const auto* frame=heldBodies.find(gameplayHolds[side].body);
        const auto part=reinterpret_cast<uintptr_t>(wrapper);
        if(frame->wrapper==part||weaponCollisionGroups247.same(frame->wrapper,part))return true;
    }
    // Both authored firing grips include contact with their own frame. Use the
    // same pair rule for Newton response and for explicit finger/hand sweeps.
    if(side<2&&wrapper&&readyWeaponHand(side)){
        const auto& hold=gameplayHolds[side];
        const auto* frame=heldBodies.find(hold.body);
        const auto part=reinterpret_cast<uintptr_t>(wrapper);
        if(frame->wrapper==part||weaponCollisionGroups247.same(frame->wrapper,part))return true;
        if(other&&ammo::kernel::isLooseLiveRound(hold.world,part,reinterpret_cast<uintptr_t>(other),
           reinterpret_cast<uintptr_t>(bodyCollision(other))))return true;
    }
    // 1078 headset defect #2 (approved 431 precedent extended to the loading
    // hand): while this hand holds a live round or shell and the OTHER hand
    // holds the gun, this hand's fingers pass through that gun's assembly
    // (frame, cylinder, release; receiver and port). The ROUND keeps its real
    // collision with the cylinder/port and still seats at 2/3 by contact.
    if(side<2&&wrapper&&authoredWeaponHand(1-side)&&loadingRoundHand205(side)){
        const auto* frame=heldBodies.find(gameplayHolds[1-side].body);
        const auto part=reinterpret_cast<uintptr_t>(wrapper);
        if(frame&&(frame->wrapper==part||weaponCollisionGroups247.same(frame->wrapper,part)))return true;
    }
    // A slide grip is authorized by solid contact. The native support pose
    // crosses the wood and receiver. Exclude only this hand's own shotgun;
    // release-clearance queries explicitly include it before re-enabling contact.
    if(side<2&&wrapper&&!pumpSolidQuery136){
        const auto hand=bodyLeases.at(side);
        const auto& proxy=pumpContactProxy129;
        const auto& hold=gameplayHolds[side];
        uintptr_t pump=0;
        if(proxy.side==side&&proxy.borrowedCarrier&&!proxy.retiring&&hand&&pumpPairPass136(hand))
            pump=reinterpret_cast<uintptr_t>(proxy.body);
        else if(hand&&hold.hand==hand&&hold.foreEndGrip&&!hold.releasePending){
            const auto* body=heldBodies.find(hold.body);
            if(body&&body->epoch==hold.epoch&&body->world==hold.world)pump=body->wrapper;
        }
        const auto part=reinterpret_cast<uintptr_t>(wrapper);
        if(pump&&(pump==part||weaponCollisionGroups247.same(pump,part)))return true;
    }
    // R37 debug 2a item 8: the body this hand just threw (100 ms), for explicit hand queries too.
    if(side<2&&wrapper){
        const auto thrown=throwExcludedBody[side].load(std::memory_order_acquire);
        const auto* lease=thrown?bodyLeases.find(bodyLeases.at(side)):nullptr;
        if(lease&&thrown==reinterpret_cast<uintptr_t>(wrapper)&&lease->body==throwExcludedHand[side].load(std::memory_order_acquire)&&
           GetTickCount64()<throwExcludedUntil[side].load(std::memory_order_acquire)){
            throwExcludedPairs[side].fetch_add(1,std::memory_order_relaxed);return true;}
    }
    // R35: a released display-only slide hand, until it is clear of its gun.
    if(side<2&&wrapper){
        const auto excluded=pumpExcludedHand353.load(std::memory_order_acquire);
        const auto pump=pumpExcludedPump353.load(std::memory_order_acquire);
        const auto* lease=excluded&&pump?bodyLeases.find(bodyLeases.at(side)):nullptr;
        const auto part=reinterpret_cast<uintptr_t>(wrapper);
        if(lease&&lease->body==excluded&&(pump==part||weaponCollisionGroups247.same(pump,part)))return true;
    }
    // Match handOverlap: this exact cylinder representation is ammo-only.
    // Shape queries bypass native overlap, so must honor the same role.
    if(fineRoundContactBody127(wrapper))return true;
    if(!shotgunContact157.borrowedCarrier&&shotgunRoundContactBody157(wrapper))return true;
    if(!cylinderHandContact167.borrowedCarrier&&wrapper&&wrapper==cylinderHandContact167.body&&
       (side>=2||side!=cylinderHandContact167.side))return true;
    if(!pumpContactProxy129.borrowedCarrier&&wrapper&&wrapper==pumpContactProxy129.body&&(side>=2||side!=pumpContactProxy129.side||
        (!pumpSolidQuery136&&pumpPairPass136(bodyLeases.at(side)))))return true;
    for(const auto& proxy:healthContactProxies)if(wrapper&&wrapper==proxy.body&&side!=proxy.side)return true;
    if(wrapper&&wrapper==flareContactProxy.body&&side!=flareContactProxy.side)return true;
    if(handWrapper(wrapper)){
        // Own-body queries must remain excluded, including a replacement at
        // the same physical root. Opposite-hand geometry is a real obstacle;
        // unspecified-side historical world diagnostics retain their scope.
        if(!handPairEnabled205()||side>=2||readyWeaponHand(side)||readyWeaponHand(1-side)||
           handOccupied205(0)||handOccupied205(1))return true;
        const auto* peer=bodyLeases.find(bodyLeases.at(1-side));
        if(!peer||!peer->warmed||peer->body!=reinterpret_cast<uintptr_t>(wrapper))return true;
    }
    if(playerBodies.contains(reinterpret_cast<uintptr_t>(wrapper)))return true;
    // Match native overlap 0x745220 for our non-character hand bodies.
    // Shape-vs-shape queries bypass that callback entirely; otherwise a
    // disabled collider or the character capsule can reject every spawn.
    if(wrapper) {
        const auto* flags=static_cast<const unsigned char*>(wrapper);
        if(!flags[0x2b0]||!flags[0xdc]||flags[0x221])return true;
    }
    const void* collision=bodyCollision(other);
    if(collision&&collisionTrigger(collision))return true;
    const void* entity=reinterpret_cast<const void* (*)(const void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(wrapper);
    if(reinterpret_cast<const void* (*)(const void*)>(imageBase+bvr::retail::lux_entity_to_area)(entity))return true;
    uintptr_t type=0;if(entity)std::memcpy(&type,entity,sizeof(type));
    return type==imageBase+bvr::retail::camera_entity_vtable;
}
// R37 debug 2a item 5 (row 19; tr-pumpejectfloor r37u3e/r37d2b: the standing player's hand coming
// down onto an ejected 12 g shell launched it 0.23-0.47 m away at up to 1.3 m/s before the grip, so
// the press closed on the floor). A 12 g round against a servo-driven 0.25 kg hand gets the hand's
// full contact impulse. After each outer step, a loose live round in CONTACT with an empty (free)
// hand keeps that contact but moves at most 0.25 m/s (spin 6 rad/s): the hand still pushes it, it
// is no longer flung. Rounds not touching a free hand (ejection, falls, a hand that holds
// something) are untouched; nothing is moved, only the round's own velocity is capped.
void calmLooseRoundsUnderFreeHands(void* world){
    if(!world||!looseAmmoBodies248.active()||!bodyData)return;
    static const auto module=GetModuleHandleW(L"Newton.dll");
    static const auto firstContact=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
    static const auto nextContact=procedure<void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
    static const auto body0=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody0");
    static const auto body1=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody1");
    static const auto contactCount=procedure<int (*)(const void*)>(module,"NewtonContactJointGetContactCount");
    static const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    static const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    static const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    static const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!firstContact||!nextContact||!body0||!body1||!contactCount||!getVelocity||!getOmega||!setVelocity||!setOmega)return;
    static unsigned reports=0;static float peak=0;static uint64_t since=0;static unsigned calmed=0;
    // 1454 r37d2f: a round kicked in ONE step had separated by the post-step check and rolled 29 cm at
    // 1.17 m/s: a round a free hand touched stays capped for 200 ms after the last touch (identities
    // are re-validated against the live loose-round list before use; never dereferenced otherwise).
    struct Touched {uintptr_t wrapper=0;uint64_t until=0;};static Touched touched[8];
    const auto nowTick=GetTickCount64();
    const auto cap=[&](void* raw){
        float v[4]{},w[4]{};getVelocity(raw,v);getOmega(raw,w);
        const float speed=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]),spin=std::sqrt(w[0]*w[0]+w[1]*w[1]+w[2]*w[2]);
        if(!std::isfinite(speed)||!std::isfinite(spin))return;
        if(speed>.25f){const float k=.25f/speed;const float nv[4]{v[0]*k,v[1]*k,v[2]*k,0};setVelocity(raw,nv);peak=std::max(peak,speed);++calmed;}
        if(spin>6.f){const float k=6.f/spin;const float nw[4]{w[0]*k,w[1]*k,w[2]*k,0};setOmega(raw,nw);}
    };
    for(auto& t:touched){
        if(!t.wrapper)continue;
        if(nowTick>=t.until||!looseAmmoBodies248.contains(t.wrapper)||heldBodies.findWrapper(t.wrapper)){t={};continue;}   // gone or now held
        void* raw=field<void*>(reinterpret_cast<void*>(t.wrapper),0x2b8);
        if(raw&&bodyData(raw)==reinterpret_cast<const void*>(t.wrapper))cap(raw);
    }
    for(unsigned side=0;side<2;++side){
        if(gameplayHolds[side].body||nativeHandToolActive(side))continue;   // an empty hand only
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(!lease||!lease->body||lease->world!=reinterpret_cast<uintptr_t>(world))continue;
        void* hand=field<void*>(reinterpret_cast<void*>(lease->body),0x2b8);
        if(!hand)continue;
        unsigned guard=0;
        for(void* joint=firstContact(hand);joint&&guard<64;joint=nextContact(hand,joint),++guard){
            if(contactCount(joint)<=0)continue;
            void* a=body0(joint);void* b=body1(joint);void* other=a==hand?b:a;
            if(!other)continue;
            const void* wrapper=bodyData(other);
            if(!wrapper||!looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(wrapper)))continue;
            cap(other);
            const auto key=reinterpret_cast<uintptr_t>(wrapper);
            Touched* slot=nullptr;
            for(auto& t:touched)if(t.wrapper==key){slot=&t;break;}
            if(!slot)for(auto& t:touched)if(!t.wrapper){slot=&t;break;}
            if(slot)*slot={key,nowTick+200};
        }
    }
    const auto now=GetTickCount64();if(!since)since=now;
    if(now-since>=2000){
        if(calmed&&log&&reports<24){++reports;log("Loose round pushed by a free hand: capped %u steps in 2 s (peak %.2f m/s -> 0.25)",calmed,peak);}
        calmed=0;peak=0;since=now;
    }
}
#include "player_capsule_exclusion.inc"
int handOverlap(const void* material,const void* first,const void* second,int thread) {
    if(privateWorldActive)InterlockedIncrement64(&privateOverlapCalls);
    // Keep HPL's filters and height-map checks for every accepted pair. Only
    // pairs involving our currently leased bodies receive additional filters.
    const void* a=bodyData(first);const void* b=bodyData(second);
    // R87: the player's capsule ignores what a hand holds or just released.
    if(playerCapsuleExcludedPair(a,b))return 0;
    if(!cylinderHandContact167.borrowedCarrier&&cylinderHandContact167.body&&
       (a==cylinderHandContact167.body||b==cylinderHandContact167.body)){
        const auto& proxy=cylinderHandContact167;
        const auto* left=proxy.side<2?bodyLeases.find(bodyLeases.at(proxy.side)):nullptr;
        const auto peer=reinterpret_cast<uintptr_t>(a==proxy.body?b:a);
        if(proxy.retiring||!left||proxy.handBody!=reinterpret_cast<void*>(peer)||left->body!=peer||
           left->world!=reinterpret_cast<uintptr_t>(proxy.world))return 0;
    }
    if(pumpContactProxy129.body&&(a==pumpContactProxy129.body||b==pumpContactProxy129.body)) {
        const unsigned side=pumpContactProxy129.side;
        const auto* left=side<2?bodyLeases.find(bodyLeases.at(side)):nullptr;
        const auto peer=reinterpret_cast<uintptr_t>(a==pumpContactProxy129.body?b:a);
        if(!pumpContactProxy129.borrowedCarrier){
            if(pumpContactProxy129.retiring||!left||left->body!=peer||pumpPairPass136(left->id)||
               left->world!=reinterpret_cast<uintptr_t>(pumpContactProxy129.world))return 0;
        }else if(left&&left->body==peer&&left->world==reinterpret_cast<uintptr_t>(pumpContactProxy129.world)&&
                 pumpPairPass136(left->id))return 0; // Only the mechanism's attached hand pair.
    }
    if(fineRoundContactBody127(a)||fineRoundContactBody127(b)) {
        const auto peer=fineRoundContactBody127(a)?b:a;
        if(fineCylinderProbe118.retiring||!fineCylinderProbe118.roundBody||peer!=fineCylinderProbe118.roundBody)return 0;
    }
    if(!shotgunContact157.borrowedCarrier&&(shotgunRoundContactBody157(a)||shotgunRoundContactBody157(b))){
        const auto peer=shotgunRoundContactBody157(a)?b:a;
        if(shotgunContact157.retiring||!shotgunContact157.roundBody||peer!=shotgunContact157.roundBody)return 0;
    }
    // R12 #1: a door handle proxy is solid for the two VR hand bodies only;
    // a hand already anchored to that proxy's door moves with the door and
    // passes through its handle (as through the anchored door body itself).
    if(handleProxyBody(a)||handleProxyBody(b)) {
        const void* proxyBody=handleProxyBody(a)?a:b;const void* peer=proxyBody==a?b:a;
        for(unsigned side=0;side<2;++side){
            const auto* hand=bodyLeases.find(bodyLeases.at(side));
            if(!hand||hand->body!=reinterpret_cast<uintptr_t>(peer))continue;
            const void* door=handleProxyDoor(proxyBody);
            if(!door||scriptDoorHandWrapper(side)==reinterpret_cast<uintptr_t>(door)||
               scriptDoorHandReleasedWrapper(side)==reinterpret_cast<uintptr_t>(door))return 0;
            return originalOverlap(material,first,second,thread);
        }
        return 0;
    }
    for(const auto& proxy:healthContactProxies)if(proxy.body&&(a==proxy.body||b==proxy.body)) {
        const auto* left=bodyLeases.find(bodyLeases.at(0));
        const auto peer=reinterpret_cast<uintptr_t>(a==proxy.body?b:a);
        if(!left||left->body!=peer||left->world!=reinterpret_cast<uintptr_t>(proxy.world))return 0;
    }
    if(flareContactProxy.body&&(a==flareContactProxy.body||b==flareContactProxy.body)) {
        const auto* left=bodyLeases.find(bodyLeases.at(0));
        const auto peer=reinterpret_cast<uintptr_t>(a==flareContactProxy.body?b:a);
        if(!left||left->body!=peer||left->world!=reinterpret_cast<uintptr_t>(flareContactProxy.world))return 0;
    }
    const bool handA=handWrapper(a),handB=handWrapper(b);
    if(handA||handB) {
        // Do not run a second ownership/filter path for this pair. HPL's
        // existing mask, enable and character flags remain authoritative.
        if(handA&&handB)return currentHandPair204(a,b)?originalOverlap(material,first,second,thread):0;
        const void* other=handA?second:first;
        const void* wrapper=handA?b:a;
        if(!wrapper)return false;
        if(playerBodies.contains(reinterpret_cast<uintptr_t>(wrapper))) {
            if(privateWorldActive)InterlockedIncrement64(&privateExcludedPairs);
            return 0;
        }
        const auto* held=heldBodies.findWrapper(reinterpret_cast<uintptr_t>(wrapper));
        if(held)for(unsigned side=0;side<2;++side) {
            const auto* hand=bodyLeases.find(bodyLeases.at(side));
            if(gameplayHolds[side].body&&hand&&hand->body==reinterpret_cast<uintptr_t>(handA?a:b)&&
               (heldFlags.users(held->ticket,HeldGravity)&(1u<<side)))return 0;
        }
        const auto* left=bodyLeases.find(bodyLeases.at(0));
        const unsigned side=left&&left->body==reinterpret_cast<uintptr_t>(handA?a:b)?0:1;
        if(excludedHandPair(other,wrapper,side))return false;
        // A hand pinned to an authored mechanism anchor moves with that body;
        // its solid contact would only wedge the native motor (lockdown wheel
        // evidence, mech993-wheel-diag). Other bodies keep hand collision.
        const uintptr_t anchored=scriptDoorHandWrapper(side);
        if(anchored&&anchored==reinterpret_cast<uintptr_t>(wrapper))return 0;
        // H1 user decision: a latch-tab grip may close into its own frame.
        const uintptr_t frame=scriptDoorHandFrameWrapper(side);
        if(frame&&frame==reinterpret_cast<uintptr_t>(wrapper))return 0;
        // R28: the part this hand just released, until the hand has left it.
        const uintptr_t released=scriptDoorHandReleasedWrapper(side),releasedFrame=scriptDoorHandReleasedFrame(side);
        if((released&&released==reinterpret_cast<uintptr_t>(wrapper))||(releasedFrame&&releasedFrame==reinterpret_cast<uintptr_t>(wrapper)))return 0;
        // R37 debug 2a item 8: the body this hand just threw, for 100 ms after the release.
        {const auto thrown=throwExcludedBody[side].load(std::memory_order_acquire);
         if(thrown&&thrown==reinterpret_cast<uintptr_t>(wrapper)&&
            throwExcludedHand[side].load(std::memory_order_acquire)==reinterpret_cast<uintptr_t>(handA?a:b)&&
            GetTickCount64()<throwExcludedUntil[side].load(std::memory_order_acquire)){
             throwExcludedPairs[side].fetch_add(1,std::memory_order_relaxed);return 0;}}
    }
    // R33 (loose_ammo_pairs.h, user decision "Ignore heavy props"): a loose live
    // round/shell and a free movable prop do not touch. Hands returned above.
    if(!handA&&!handB&&looseAmmoBodies248.active()&&newtonMass248&&newtonFirstJoint248){
        const bool looseA=looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(a)),looseB=looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(b));
        if(looseA!=looseB){
            const void* otherRaw=looseA?second:first;const void* other=looseA?b:a;
            float mass=0,ix=0,iy=0,iz=0;newtonMass248(otherRaw,&mass,&ix,&iy,&iz);
            const bool freeDynamic=std::isfinite(mass)&&mass>0&&!newtonFirstJoint248(otherRaw);
            const bool exempt=weaponCollisionGroups247.member(reinterpret_cast<uintptr_t>(other));
            if(!looseAmmoPairAllowed(looseA,looseB,looseA?false:freeDynamic,looseA?freeDynamic:false,looseA?false:exempt,looseA?exempt:false)){
                InterlockedIncrement64(&looseAmmoSkippedPairs248);
                return 0;
            }
        }
    }
    const int accepted=originalOverlap(material,first,second,thread);
    traceWeaponContact246(a,b,accepted);
    // A gun's joint-controlled parts form one mechanism. External bodies,
    // including the other gun and either hand, retain native collision.
    return accepted&&!weaponCollisionGroups247.same(reinterpret_cast<uintptr_t>(a),reinterpret_cast<uintptr_t>(b));
}
struct ProbeName {
    char text[16]="BVR_shape_probe";
    uint64_t length=15,capacity=15;
};
static_assert(sizeof(ProbeName)==32);
// R37 debug pass 1 (fixture probe, read-only): a mesh bone's world matrix (+0x7c) by name, via the
// same lookup the R36 gun bone probes use (0x14032d900). The name is passed as an MSVC tString:
// up to 15 characters in the small buffer, longer names through a heap-style pointer (capacity > 15),
// so "j_trench_shotgun" (16) is not truncated or written past the buffer.
bool meshBoneWorldImpl(void* mesh,const char* name,Matrix& out){
    if(!mesh||!name||!imageBase)return false;
    const size_t length=std::strlen(name);if(!length||length>=64)return false;
    struct LongName{const char* pointer;char pad[8];uint64_t length,capacity;};
    static_assert(sizeof(LongName)==32);
    ProbeName shortName;LongName longName{name,{},length,63};
    const void* text=nullptr;
    if(length<16){std::memset(shortName.text,0,sizeof(shortName.text));std::memcpy(shortName.text,name,length);shortName.length=length;shortName.capacity=15;text=&shortName;}
    else text=&longName;
    void* bone=reinterpret_cast<void* (*)(void*,const void*)>(imageBase+bvr::retail::mesh_bone_by_name)(mesh,text);
    if(!bone)return false;
    std::memcpy(&out,static_cast<unsigned char*>(bone)+0x7c,sizeof(out));
    return std::isfinite(out.m[3])&&std::isfinite(out.m[7])&&std::isfinite(out.m[11]);
}
using CreateBody=void* (*)(void*,const ProbeName*,void*,float);
using Bounds=void (*)(const void*,const float*,float*,float*);
Bounds bounds=nullptr;
using Support=void (*)(const void*,const float*,float*);
Support support=nullptr;
template<class T>T field(void* p,size_t offset){T v{};std::memcpy(&v,static_cast<char*>(p)+offset,sizeof(v));return v;}
template<class T>T procedure(HMODULE module,const char* name);
#include "fitted_capsule_native_229.inc"
// Synchronous owner-thread inspection. Compare membership before dereferencing
// a borrowed body/joint. These list nodes belong to the currently live world;
// none of the reads below dispatches scripts, updates physics or destroys data.
bool worldContains(void* world,size_t listOffset,uintptr_t identity) {
    PerfScope perf(Perf::WorldContains);
    // R21: exact snapshot lookup on the world-update thread (world_list_cache.h);
    // other threads walk the list as before.
    return worldListCache.contains(world,listOffset,identity);
}
void capturePressTouch663(unsigned side,const HandBodyLease& lease,void* world,bool active) {
    if(!active){pressTouches663[side]={};readySurface[side]={};return;}
    // Nominate from the actual manifold present at the squeeze,
    // before solver separation can erase this input's contact.
    auto& press663=pressTouches663[side];press663={};
    const auto edge663=gripEdges[side].pendingFreshPress(lease.id,GetTickCount64());
    if(edge663&&lease.warmed&&handRequests[side].tracked&&!handRequests[side].retainedSafe){
        NewtonHandJoint::ContactPoints points;unsigned count=0;HandBodyState physical;
        if(handJoints[side].snapshotContactPoints(points,count)&&handJoints[side].snapshot(physical)){
            press663.hand=lease.id;press663.epoch=lease.epoch;press663.world=lease.world;
            press663.revision=touchRevision;press663.step=handPhysicsSteps[side]+1;press663.press=edge663;
            press663.target=handRequests[side].target;press663.physical=physical.pose;
            for(unsigned i=0;i<count&&press663.count<128;++i){
                auto* wrapper=bodyData(points[i].other);
                if(!wrapper||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper))||
                   field<void*>(wrapper,0x128)!=world||field<const void*>(wrapper,0x2b8)!=points[i].other||
                   excludedHandPair(points[i].other,wrapper,side))continue;
                const auto collision=reinterpret_cast<uintptr_t>(bodyCollision(points[i].other));
                float rawPose[16];getBodyMatrix(points[i].other,rawPose);Matrix pose;
                for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=rawPose[c*4+r];
                if(!collision||!rigidMatrix(pose))continue;
                press663.points[press663.count++]={{wrapper,points[i].position,points[i].normal},
                    reinterpret_cast<uintptr_t>(points[i].other),collision,pose};
            }
            // The solver can separate a finger from a touched object between
            // the ready pulse and the squeeze. Preserve that specific physical
            // contact for this press while the hand remains at that surface.
            const auto& ready=readySurface[side];
            const auto& recent=recentTouches648[side];
            const auto now=bvrMonotonicMs();   // R88l (finding 6): ready.time and recent.time are QPC ms (the 50 ms ready window)
            if(log && privatePhysicalRoundSourceFrame()){
                static unsigned diagnostics=0;
                if(diagnostics<20){++diagnostics;
                    const auto surface=ready.point.touch.position;
                    log("Ready squeeze observation: side=%u contacts=%u usable=%u leased=%d readyStep=%llu recentStep=%llu pressStep=%llu revision=%d ageMs=%llu trackedMm=%.2f wristMm=%.2f trackedApproach=%d wristApproach=%d",
                        side,count,press663.count,ready.ticket==lease.id,(unsigned long long)ready.step,(unsigned long long)recent.step,
                        (unsigned long long)press663.step,ready.revision==touchRevision,(unsigned long long)(now-recent.time),
                        heldLength(subtract(heldPosition(press663.target),heldPosition(ready.target)))*1000.f,
                        heldLength(subtract(heldPosition(physical.pose),heldPosition(ready.physical)))*1000.f,
                        staysOnContactApproach(surface,ready.target,press663.target,.008f),
                        staysOnContactApproach(surface,ready.physical,physical.pose,.012f));
                }
            }
            const auto* peer=bodyLeases.find(bodyLeases.at(1-side));
            void* peerBody=peer && peer->world==lease.world && peer->epoch==lease.epoch?reinterpret_cast<void*>(peer->body):nullptr;
            const bool onlyPeer=peerBody && count && press663.count==count && std::all_of(press663.points,
                press663.points+press663.count,[peerBody](const auto& point){return point.touch.body==peerBody;});
            const bool peerSinceReady=peerBody && recent.count && recent.step>ready.step &&
                std::all_of(recent.points,recent.points+recent.count,[peerBody,&ready](const auto& point){return point.body==peerBody || point.body==ready.point.touch.body;});
            // A real wheel contact at the press is still a candidate if the
            // next manifold contains just the opposite hand. Other props and
            // newer selectable contacts keep their normal priority.
            // R88i (audit, rate parity): the four-step window is 4/60 s; at 120 Hz it was half as long.
            const float rimStep=lease.lastOuterStepSeconds;
            const uint64_t rimSteps=std::isfinite(rimStep)&&rimStep>.001f&&rimStep<.05f?
                std::max<uint64_t>(4,uint64_t((4.f/60.f)/rimStep+.5f)):4;
            if(peerBody && ready.ticket==lease.id && ready.revision==touchRevision &&
               ready.step && press663.step>=ready.step && press663.step-ready.step<=rimSteps &&
               ready.point.readySurface && !ready.point.loosePickup && press663.count &&
               press663.count==count && !onlyPeer){
                const bool singleOwner=std::all_of(press663.points,press663.points+press663.count,
                    [&](const auto& p){return p.touch.body==peerBody || (p.touch.body==ready.point.touch.body &&
                        p.raw==ready.point.raw && p.collision==ready.point.collision);});
                if(singleOwner)press663.nonSelectablePeer=peerBody;
            }
            if(log && privatePhysicalRoundSourceFrame() && ready.ticket==lease.id){
                static unsigned observations=0;
                if(observations++<20){
                    unsigned peerPoints=0,readyPoints=0;
                    for(unsigned i=0;i<press663.count;++i){
                        peerPoints+=press663.points[i].touch.body==peerBody;
                        readyPoints+=press663.points[i].touch.body==ready.point.touch.body;
                    }
                    log("Private rim squeeze: side=%u step=%llu contacts=%u peer=%u ready=%u recent=%u compatible=%d readyAgeMs=%llu angle=%g surface=%d",
                        side,(unsigned long long)press663.step,press663.count,peerPoints,readyPoints,recent.count,
                        peerSinceReady,(unsigned long long)(now-ready.time),heldLength(handRotationError(ready.target,press663.target)),
                        staysOnContactApproach(ready.point.touch.position,ready.physical,physical.pose,.006f));
                }
            }
            if((!count || onlyPeer) && ready.ticket==lease.id && ready.step && (ready.step==recent.step || peerSinceReady) &&
               recent.hand==lease.id && recent.epoch==lease.epoch && recent.world==lease.world &&
               ready.revision==touchRevision && recent.revision==touchRevision &&
               floor_round_pick::freshReadyContact(ready.step,press663.step,ready.time,now,
                   ready.point.loosePickup && looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(ready.point.touch.body)),
                   lease.lastOuterStepSeconds)){   // R88j: same real-time window at 60 and 120 Hz
                const auto travel=subtract(heldPosition(press663.target),heldPosition(ready.target));
                const auto surface=ready.point.touch.position;
                const bool pickupReach=ready.point.loosePickup &&
                    loosePickupSqueezeAtContact(surface,ready.target,press663.target) &&
                    heldLength(subtract(heldPosition(ready.physical),heldPosition(physical.pose)))<=.030f;
                // The other hand can push the wheel hand sideways while the
                // controller stays at its ready point. Restrict this tolerance
                // to a squeezed jointed surface with a live peer-only contact.
                const bool settledAgainstPeer=onlyPeer && !ready.point.loosePickup &&
                    heldLength(travel)<=.005f && heldLength(handRotationError(ready.target,press663.target))<=.05f &&
                    staysOnContactApproach(surface,ready.physical,physical.pose,.006f);
                if(settledAgainstPeer || pickupReach || handStayedAtReadySurface(ready.point.touch.position,ready.target,press663.target,
                                        ready.physical,physical.pose)){
                    if(onlyPeer)press663.count=0;
                    press663.nonSelectablePeer=peerBody;
                    if(pickupReach){
                        const auto& point=ready.point;
                        void* body=point.touch.body;
                        if(worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)) &&
                           field<void*>(body,0x128)==world &&
                           reinterpret_cast<uintptr_t>(field<void*>(body,0x2b8))==point.raw){
                            auto* raw=reinterpret_cast<void*>(point.raw);
                            if(raw && bodyData(raw)==body && reinterpret_cast<uintptr_t>(bodyCollision(raw))==point.collision){
                                float nativePose[16];getBodyMatrix(raw,nativePose);
                                for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)
                                    press663.looseBodyAtPress.m[r*4+c]=nativePose[c*4+r];
                                press663.sampledLooseBody=rigidMatrix(press663.looseBodyAtPress);
                            }
                        }
                    }
                    press663.nominatedHand=ready.physical;
                    press663.nominatedTarget=ready.target;
                    press663.points[press663.count++]=ready.point;
                    if(log && privatePhysicalRoundSourceFrame()){
                        static unsigned reports=0;
                        if(reports++<12)log("Ready contact at squeeze: side=%u ageMs=%llu controllerMm=%.3f",
                            side,(unsigned long long)(now-recent.time),heldLength(travel)*1000.f);
                    }
                }
            }
            readySurface[side]={};
        }
    }
}

// SOMA S26AG static-surface crossing guard for FREE hands (surface_guard.h;
// SOMA VR 1.1.1 surface_guard_ag.inc). Planes come only from this step's
// contacts with ownerless (+0x290 null), non-character (+0x221 false),
// player-colliding (+0x222 true), zero-mass bodies: static map geometry. The
// mod's own helper proxies are ownerless and zero-mass but never collide with
// the player capsule, so they never become planes. A correction is applied
// through the native transform callback (NewtonHandJoint::correctPose).
SurfaceGuard surfaceGuards[2];uint64_t surfaceGuardLease[2]{},surfaceGuardHold[2]{};
unsigned surfaceGuardCorrections[2]{},surfaceGuardLogs[2]{};
static bool buildSurfaceGuardHull(unsigned side,SurfaceGuardHull& hull) {
    hull={};const unsigned fit=appliedFits[side];
    if(fit>=4||fit%2!=side)return false;
    HandCollisionPose pose;if(!handCollisionPose(fit,appliedLocal[side],pose))return false;
    const auto& f=metricHandFits[fit];
    for(unsigned i=0;i<5;++i)hull.addBox(pose.palms[i],f.palms[i].dimensions);
    for(unsigned i=0;i<19;++i)hull.addCapsule(pose.fingers[i],f.fingers[i].radius,f.fingers[i].height);
    return hull.count==78;
}
void resetSurfaceGuard(unsigned side){if(side<2)surfaceGuards[side].reset();}
void surfaceGuardStep(unsigned side,const HandBodyLease& lease,const HandBodyState& pre) {
    auto& guard=surfaceGuards[side];
    const bool free=handModes[side]==HandServoMode::Free&&!gameplayHolds[side].body&&!heldGrips.at(side);
    const auto& hold=gameplayHolds[side];
    const uint64_t gripped=hold.hand==lease.id && !hold.releasePending && readyRevolverHand(side)?hold.body:0;
    if(!lease.warmed || (!free&&!gripped) || !targetTicks[side] || handAsleep[side]){guard.reset();return;}
    if(surfaceGuardLease[side]!=lease.id || surfaceGuardHold[side]!=gripped) {
        guard.reset();
        SurfaceGuardHull hull;surfaceGuardLease[side]=lease.id;surfaceGuardHold[side]=gripped;
        if(buildSurfaceGuardHull(side,hull))guard.setHull(hull);else guard.setHull(SurfaceGuardHull{});
    }
    if(!guard.ready()||!bodyData)return;
    static const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
    if(!getMass)return;
    NewtonHandJoint::ContactPoints points;unsigned count=0;
    if(!handJoints[side].snapshotContactPoints(points,count)){guard.reset();return;}
    // Contacts of the step just solved: their bodies are live. Classify each
    // distinct body once.
    const void* seen[16]{};bool isWorld[16]{};unsigned seenCount=0;
    guard.beginContacts();bool worldContact=false;
    for(unsigned i=0;i<count;++i) {
        const void* other=points[i].other;if(!other)continue;
        int known=-1;for(unsigned k=0;k<seenCount;++k)if(seen[k]==other){known=int(k);break;}
        bool world=false;
        if(known>=0)world=isWorld[known];
        else {
            void* wrapper=bodyData(other);
            if(wrapper&&field<const void*>(wrapper,0x2b8)==other&&!field<void*>(wrapper,0x290)&&
               !field<uint8_t>(wrapper,0x221)&&field<uint8_t>(wrapper,0x222)) {
                float mass=-1,ix=0,iy=0,iz=0;getMass(other,&mass,&ix,&iy,&iz);
                world=mass==0.f;
            }
            if(seenCount<16){seen[seenCount]=other;isWorld[seenCount]=world;++seenCount;}
        }
        if(!world)continue;
        worldContact=true;guard.contactPlane(other,points[i].position,points[i].normal,pre.pose);
    }
    guard.endContacts(worldContact);
    HandBodyState post;if(!handJoints[side].snapshot(post))return;
    Matrix out;Vec3 velocity=post.velocity,omega=post.omega;
    if(!guard.correct(pre.pose,post.pose,out,velocity,omega))return;
    if(!handJoints[side].correctPose({out,velocity,omega}))return;
    ++surfaceGuardCorrections[side];
    if(surfaceGuardLogs[side]<32) {
        ++surfaceGuardLogs[side];
        const float dx=out.m[3]-post.pose.m[3],dy=out.m[7]-post.pose.m[7],dz=out.m[11]-post.pose.m[11];
        log("Surface guard S26AG: side=%u correction=%u planes=%u push=%.5f",side,surfaceGuardCorrections[side],guard.planes(),
            std::sqrt(dx*dx+dy*dy+dz*dz));
    }
}

#include "private_gun_index_step.inc"
// R18: defined in gun_aim_space_scan.inc (after the weapon assemblies): a
// pre-narrow-phase body scan, never the unscoped native world query.
GunAimSpace queryNativeGunAimSpace(uint64_t epoch,void* world,void* shape,const Matrix& pose);
bool captureNativeHeldGraph(void* world,void* seed,void* expectedOwner,HeldGraph& result) {
    result={};
    if(physicsDepth||destructionDepth||!world||!seed||(!expectedOwner&&!privateWorldActive)||
       field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return false;
    const auto rawWorld=field<void*>(world,0x240);if(!rawWorld)return false;
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
    if(!getMass||!bodyData)return false;
    const auto ownerKey=expectedOwner?reinterpret_cast<uintptr_t>(expectedOwner):UINTPTR_MAX;
    auto jointCount=[](void* body,unsigned& count) {
        const auto begin=field<uintptr_t>(body,0x148),end=field<uintptr_t>(body,0x150);
        if(end<begin||(end-begin)%sizeof(void*)||end-begin>128*sizeof(void*)||(!begin&&end))return false;
        count=unsigned((end-begin)/sizeof(void*));return true;
    };
    auto readBody=[&](uintptr_t key,HeldGraphBody& out) {
        if(!worldContains(world,0x20,key))return false;
        void* body=reinterpret_cast<void*>(key);
        if(field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable)return false;
        void* raw=field<void*>(body,0x2b8);
        if(field<void*>(body,0x128)!=world||field<void*>(body,0x2c0)!=rawWorld||!raw||bodyData(raw)!=body||
           field<unsigned char>(body,0x221)||!jointCount(body,out.joints))return false;
        out.world=reinterpret_cast<uintptr_t>(world);
        out.owner=reinterpret_cast<uintptr_t>(reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(body));
        // Map::DestroyEntity marks +610 before queueing removal. Bodies are
        // still present until map cleanup; list membership alone is not enough.
        if(out.owner&&field<uint8_t>(reinterpret_cast<void*>(out.owner),0x610))return false;
        // Ownerless fixtures are accepted only in the isolated diagnostic world.
        if(!expectedOwner&&!out.owner)out.owner=ownerKey;
        float ix=0,iy=0,iz=0;getMass(raw,&out.mass,&ix,&iy,&iz);
        unsigned added=0;
        if(!nativeWeaponAssemblyJointCount(world,body,added)||added>128-out.joints)return false;
        out.joints+=added;
        return true;
    };
    auto readJoint=[&](uintptr_t key,unsigned index,HeldGraphJoint& out) {
        if(!worldContains(world,0x20,key))return false;
        void* body=reinterpret_cast<void*>(key);unsigned count=0;
        if(!jointCount(body,count))return false;
        if(index>=count)return nativeWeaponAssemblyJoint(world,body,index-count,out);
        void* list=field<void*>(body,0x148);
        out.identity=field<uintptr_t>(list,index*sizeof(void*));
        if(!worldContains(world,0x50,out.identity))return false;
        void* joint=reinterpret_cast<void*>(out.identity);
        out.parent=field<uintptr_t>(joint,0x48);out.child=field<uintptr_t>(joint,0x50);
        return true;
    };
    return captureHeldGraph(reinterpret_cast<uintptr_t>(seed),reinterpret_cast<uintptr_t>(world),ownerKey,readBody,readJoint,result);
}
bool applyHeldFlagChanges(const HeldFlagChanges& changes,bool restoring=false,bool validateOnly=false) {
    if(physicsDepth||destructionDepth||changes.count>512)return false;
    // Fault injection is scoped to private diagnostic worlds and fails before
    // any property write. Ordinary gameplay never sets this counter.
    if(privateWorldActive&&privateFlagFailures&&changes.count){--privateFlagFailures;return false;}
    void* wrappers[512]{};
    const auto* state=scriptLifecycle();
    // Validate the entire write set before the first mutation. World/body
    // destruction hooks retire tickets before native callbacks can reenter.
    for(unsigned i=0;i<changes.count;++i) {
        const auto& change=changes.values[i];const auto* id=heldBodies.find(change.body);
        // Input epoch is acquisition/drive authority, not body lifetime. Only
        // an empty replacement may restore old claims after departure; native
        // destruction hooks must still prove every saved body/world alive.
        if(!id||(!privateWorldActive&&(!state||(!restoring&&state->epoch!=id->epoch)))||
           (change.flag!=HeldGravity&&change.flag!=HeldCharacterCollision))return false;
        void* world=reinterpret_cast<void*>(id->world);
        if(!world||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable||!worldContains(world,0x20,id->wrapper))return false;
        void* body=reinterpret_cast<void*>(id->wrapper);void* raw=reinterpret_cast<void*>(id->raw);
        if(field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(body,0x128)!=world||
           field<void*>(body,0x2c0)!=field<void*>(world,0x240)||field<void*>(body,0x2b8)!=raw||!raw||bodyData(raw)!=body)return false;
        void* shape=field<void*>(body,0x130);
        if(!shape||field<void*>(shape,0x68)!=world||!field<void*>(shape,0x118))return false;
        wrappers[i]=body;
    }
    if(validateOnly)return true;   // releaseGameplayHold's pre-check: no write, no revision
    // Verified Bunker setters dispatch only native contact maintenance (gravity)
    // or a no-op notification (character collision), never scripts/world updates.
    // Gravity maintenance can replace collision/contact data. Invalidate every
    // borrowed manifold before the first setter, including during restoration.
    // Rejected transactions and empty write sets must not consume a revision.
    if(changes.count&&!++touchRevision)++touchRevision;
    for(unsigned i=0;i<changes.count;++i) {
        const auto& change=changes.values[i];
        reinterpret_cast<void (*)(void*,bool)>(imageBase+(change.flag==HeldGravity?bvr::retail::physics_set_gravity:bvr::retail::physics_set_character_collision))(wrappers[i],change.enabled);
    }
    return true;
}
bool replaceNativeHeldFlags(unsigned side,const HeldFlagRequest* requests,unsigned count) {
    auto next=heldFlags;HeldFlagChanges changes;
    if(!next.replace(side,requests,count,changes))return false;
    auto authority=heldForceAuthority;
    authority.collect([&](uint64_t ticket){return next.owned(ticket)!=0;});
    for(unsigned i=0;i<count;++i)if(requests[i].claim&HeldGravity){
        const auto* id=heldBodies.find(requests[i].body);
        if(!id||!authority.claim(id->ticket,id->epoch,side,next.users(id->ticket,HeldGravity)))return false;
    }
    if(!applyHeldFlagChanges(changes,count==0))return false;
    heldFlags=next;
    heldForceAuthority=authority;
    // Property-only callers cannot leave a semantic anchor behind after its
    // final gravity claim was released. Failed native writes retain the slot.
    if(const auto* grip=heldGrips.at(side))
        if(!(heldFlags.users(grip->body,HeldGravity)&(1u<<side)))heldGrips.release(side);
    heldBodies.collectReleased([](uint64_t ticket){return heldFlags.owned(ticket)!=0;});
    heldForceAuthority.collect([](uint64_t ticket){return heldBodies.find(ticket)!=nullptr;});
    return true;
}
// R88i audit (Lifecycle, "failed release repeats side effects"): restoring this hand's held
// flags is the release's only fallible step, and the step loop retries a refused release every
// step. Validate that exact empty replacement (same table copy and write-set checks as
// replaceNativeHeldFlags(side,nullptr,0)) before the release's earlier effects (hand separation
// and articulation, pump withdrawal capture, contact invalidation), so a refusal replays none.
// The private flag-failure injector is consumed here, once per attempt, as before.
bool heldFlagReleaseValid(unsigned side) {
    auto next=heldFlags;HeldFlagChanges changes;
    return next.replace(side,nullptr,0,changes)&&applyHeldFlagChanges(changes,true,true);
}
// The caller still owns fresh-edge/native interaction permission. This function
// owns only connected-body property capture and restoration, never OnInteract.
uint64_t replaceNativeHeldGraph(uint64_t epoch,unsigned side,void* world,void* seed,void* owner) {
    const auto* state=scriptLifecycle();HeldGraph graph;
    if(!epoch||side>=2||(!privateWorldActive&&(!state||state->epoch!=epoch||!bvr_world_ready(state)))||
       !captureNativeHeldGraph(world,seed,owner,graph))return 0;
    HeldFlagRequest requests[128]{};uint64_t primary=0;
    auto discardUnclaimed=[](){heldBodies.collectReleased([](uint64_t ticket){return heldFlags.owned(ticket)!=0;});};
    for(unsigned i=0;i<graph.count;++i) {
        void* body=reinterpret_cast<void*>(graph.dynamic[i]);
        const auto ticket=heldBodies.admit(epoch,reinterpret_cast<uintptr_t>(world),graph.dynamic[i],
            field<uintptr_t>(body,0x2b8),reinterpret_cast<uintptr_t>(owner));
        if(!ticket){discardUnclaimed();return 0;}
        const auto observed=uint8_t((field<uint8_t>(body,0x2d4)?HeldGravity:0)|
            (field<uint8_t>(body,0x222)?HeldCharacterCollision:0));
        requests[i]={ticket,HeldGravity|HeldCharacterCollision,observed};
        if(body==seed)primary=ticket;
    }
    auto grips=heldGrips;
    // Ownerless fixtures use their private world as a value-only owner key.
    // Gameplay capture already requires a genuine non-null entity owner.
    const auto ownerKey=reinterpret_cast<uintptr_t>(owner?owner:world);
    if(!primary||!grips.attach(side,{primary,epoch,reinterpret_cast<uintptr_t>(world),ownerKey})||
       !replaceNativeHeldFlags(side,requests,graph.count)){discardUnclaimed();return 0;}
    heldGrips=grips;
    return primary;
}
// Apply only to a previously admitted, currently claimed body. Caller supplies
// the approved target and outer step; this does not select contacts or dispatch
// interactions. All physical properties come from the current native body.
const HeldBodyIdentity* validateNativeHeldDrive(unsigned side,uint64_t ticket,uint64_t epoch,uint64_t step,
                                                HeldDriveRole required,HeldGraph& graph) {
    const auto* id=heldBodies.find(ticket);const auto* state=scriptLifecycle();
    if(side>=2||physicsDepth||destructionDepth||!id||id->epoch!=epoch||
       !heldForceWindow.eligible(id->world,id->wrapper)||
       (!privateWorldActive&&(!state||state->epoch!=epoch||!bvr_world_ready(state)||
            bvr_hands_suspended(state))))return nullptr;
    void* world=reinterpret_cast<void*>(id->world);
    if(!world||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable||!worldContains(world,0x20,id->wrapper))return nullptr;
    void* body=reinterpret_cast<void*>(id->wrapper);void* raw=reinterpret_cast<void*>(id->raw);
    if(field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(body,0x128)!=world||
       field<void*>(body,0x2c0)!=field<void*>(world,0x240)||field<void*>(body,0x2b8)!=raw||!raw||bodyData(raw)!=body||
       reinterpret_cast<uintptr_t>(reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(body))!=id->owner)return nullptr;
    if(!captureNativeHeldGraph(world,body,reinterpret_cast<void*>(id->owner),graph))return nullptr;
    const HeldGripIdentity grip{ticket,epoch,id->world,id->owner?id->owner:id->world};
    HeldPairRelation relation=HeldPairRelation::Disconnected;
    if(const auto* peer=heldGrips.at(1-side)) {
        const auto* peerBody=heldBodies.find(peer->body);
        if(!peerBody||peerBody->epoch!=peer->epoch||peerBody->world!=peer->world||
           (peerBody->owner?peerBody->owner:peerBody->world)!=peer->owner)return nullptr;
        for(unsigned i=0;i<graph.count;++i)
            if(graph.dynamic[i]==peerBody->wrapper)relation=HeldPairRelation::Connected;
    }
    // Sharing connected-body flags does not authorize driving a sibling.
    // Only the actual selected anchor may emit a full motor. HQ secondary
    // point demand is routed separately, never through this orientation path.
    if(heldGrips.role(side,grip,relation)!=required)return nullptr;
    const auto writer=static_cast<uint8_t>(1u<<side);
    if(!heldForceAuthority.eligible(ticket,epoch,step,side,writer))return nullptr;
    // A joint added since acquisition must be explicitly claimed first. Never
    // use its mass as support while silently leaving its gravity unmanaged.
    for(unsigned i=0;i<graph.count;++i) {
        const auto* member=heldBodies.findWrapper(graph.dynamic[i]);
        if(!member||member->epoch!=epoch||member->world!=id->world||member->owner!=id->owner||
           member->raw!=field<uintptr_t>(reinterpret_cast<void*>(graph.dynamic[i]),0x2b8)||
           !(heldFlags.users(member->ticket,HeldGravity)&(1u<<side))||
           !(heldFlags.users(member->ticket,HeldCharacterCollision)&(1u<<side)))return nullptr;
    }
    return id;
}
bool driveNativeHeldBody(unsigned side,uint64_t ticket,uint64_t epoch,uint64_t step,
                         const HeldServoInput& demand,HeldServo& servo,HeldServoOutput& result,uint64_t forceStep=0) {
    result={};HeldGraph graph;
    const auto reject=[&](const char* reason,const HeldServoInput* input=nullptr){traceFineHold119(reason,side,ticket,input);return false;};
    if(!forceStep)forceStep=step;
    const auto* id=validateNativeHeldDrive(side,ticket,epoch,forceStep,HeldDriveRole::Full,graph);
    if(!id)return reject("drive-validation");
    void* body=reinterpret_cast<void*>(id->wrapper);void* raw=reinterpret_cast<void*>(id->raw);
    const auto users=heldFlags.users(ticket,HeldGravity);
    const auto writer=static_cast<uint8_t>(1u<<side);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto matrix=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
    const auto velocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto omega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto mass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!matrix||!velocity||!omega||!mass||!setOmega)return reject("drive-api");
    HeldServoInput input=demand;input.epoch=epoch;input.body=ticket;input.step=step;
    float transform[16]{},v[4]{},w[4]{};matrix(raw,transform);velocity(raw,v);omega(raw,w);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)input.physical.m[r*4+c]=transform[c*4+r];
    input.velocity={v[0],v[1],v[2]};input.omega={w[0],w[1],w[2]};
    mass(raw,&input.mass,&input.inertia.x,&input.inertia.y,&input.inertia.z);
    const Vec3 requestedInertia=input.inertia;
    // physicsReady identifies the exact Newton 2.36 x64/float4 binary. The
    // live full-drive validation above excludes retired bodies and workers.
    // These are solver-local principal moments, not GetMassMatrix's originals.
    if(!physicsReady||!newton236SolverInertia(input.mass,requestedInertia,field<float>(raw,0x15c),
        field<Vec3>(raw,0x150),field<Vec3>(raw,0x160),input.inertia))return reject("drive-inertia",&input);
    input.assemblyMass=graph.mass;input.articulated=graph.joints!=0;input.twoHanded=users==3;
    auto next=servo;HeldServoOutput output;
    if(!next.calculate(input,output))return reject("drive-servo",&input);
    if(gameplayHolds[side].foreEndGrip){
        // The pump translates along its joint but rotates the whole shotgun.
        // Use the live graph's angular inertia around its combined centre.
        // Preserve the existing single force writer and each native body mass.
        if(graph.count!=9||graph.staticAnchors||graph.joints!=8||users==3)return reject("fore-end-assembly",&input);
        const auto centreOfMass=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
        if(!centreOfMass)return reject("fore-end-com",&input);
        const auto localTorque=rotateVector(inverseRigid(input.physical),output.torque);
        const auto angular=rotateVector(input.physical,{localTorque.x/input.inertia.x,localTorque.y/input.inertia.y,localTorque.z/input.inertia.z});
        Vec3 centres[9],totalCentre{},torque{},pumpCentre{};float masses[9]{};
        for(unsigned i=0;i<graph.count;++i){
            auto* member=field<void*>(reinterpret_cast<void*>(graph.dynamic[i]),0x2b8);
            float m[16]{},centre[4]{};Vec3 reported{},moments{};
            matrix(member,m);centreOfMass(member,centre);mass(member,&masses[i],&reported.x,&reported.y,&reported.z);
            Matrix orientation;
            for(unsigned r=0;r<4;++r)for(unsigned col=0;col<4;++col)orientation.m[r*4+col]=m[col*4+r];
            if(!rigidMatrix(orientation)||!newton236SolverInertia(masses[i],reported,field<float>(member,0x15c),
                field<Vec3>(member,0x150),field<Vec3>(member,0x160),moments))return reject("fore-end-member",&input);
            centres[i]=bvr::transform(orientation,{centre[0],centre[1],centre[2]});
            if(member==raw)pumpCentre=centres[i];
            totalCentre=heldAdd(totalCentre,heldScale(centres[i],masses[i]));
            torque=heldAdd(torque,heldWorldInertia(orientation,moments,angular));
        }
        totalCentre=heldScale(totalCentre,1/graph.mass);
        for(unsigned i=0;i<graph.count;++i){
            const auto arm=subtract(centres[i],totalCentre);
            torque=heldAdd(torque,heldScale(cross(arm,cross(angular,arm)),masses[i]));
        }
        // Implicit damping on the coupled angular drive; subtract the
        // torque already contributed by the linear force applied at the pump.
        const float damping=input.xrOmegaValid?46.f:70.f,gain=input.xrOmegaValid?34.f:26.f;
        torque=heldScale(torque,1/(1+input.dt*damping*(1+input.dt*gain)));
        output.torque=servoClampLength(subtract(torque,cross(subtract(pumpCentre,totalCentre),output.force)),800.f);
        if(!finite(output.torque))return reject("fore-end-torque",&input);
    }
    if(privatePhysicalRoundSourceFrame()&&gameplayHolds[side].foreEndGrip&&step%10==0){
        const auto error=worldRotationVector(input.physical,input.target);
        log("Fore-end drive: step=%llu source=%u angularError=(%g,%g,%g) demand=(%g,%g,%g) actual=(%g,%g,%g) mass=%g assembly=%g inertia=(%g,%g,%g) torque=(%g,%g,%g)",
            static_cast<unsigned long long>(step),unsigned(input.source),error.x,error.y,error.z,
            input.target.m[4],input.target.m[5],input.target.m[6],input.physical.m[4],input.physical.m[5],input.physical.m[6],
            input.mass,input.assemblyMass,input.inertia.x,input.inertia.y,input.inertia.z,output.torque.x,output.torque.y,output.torque.z);
    }
    // No callbacks between validation and the native accumulator writes.
    if(!heldForceAuthority.commit(ticket,epoch,forceStep,side,writer))return reject("drive-authority",&input);
    if(!heldForceWindow.commit(id->world,id->wrapper))return reject("drive-window",&input);
    if(output.writeOmega){const float value[4]{output.omega.x,output.omega.y,output.omega.z,0};setOmega(raw,value);}
    reinterpret_cast<void (*)(void*,const Vec3*)>(imageBase+bvr::retail::add_force)(body,&output.force);
    reinterpret_cast<void (*)(void*,const Vec3*)>(imageBase+bvr::retail::add_torque)(body,&output.torque);
    if(recoveryObservedBody==ticket&&recoveryObservedEpoch==epoch) {
        const auto local=[&](Vec3 v){return Vec3{
            input.physical.m[0]*v.x+input.physical.m[4]*v.y+input.physical.m[8]*v.z,
            input.physical.m[1]*v.x+input.physical.m[5]*v.y+input.physical.m[9]*v.z,
            input.physical.m[2]*v.x+input.physical.m[6]*v.y+input.physical.m[10]*v.z};};
        recoveryDriveObservation={epoch,ticket,step,input.dt,input.mass,field<float>(raw,0x15c),
            requestedInertia,field<Vec3>(raw,0x150),field<Vec3>(raw,0x160),
            local(input.omega),local(output.torque),output.writeOmega};
    }
    observePrivateWeaponDrive754(input,output);
    servo=next;result=output;return true;
}
// SOMA H57.55DH exact seat (s26n.c h5755dh_exact_seat). Same validation and
// single-writer authority as the force drive; the body is placed on its target
// through Newton and HPL's own transform callback. Plain holds default to
// zero velocity and omega. Recovered rounds may carry the physical hand's
// measured motion at their mass centre. Release uses controller history
// (throw_release.h).
bool seatNativeHeldBody(unsigned side,uint64_t ticket,uint64_t epoch,uint64_t forceStep,const Matrix& target,
                        Vec3 velocity={},Vec3 omega={}) {
    HeldGraph graph;
    const auto* id=validateNativeHeldDrive(side,ticket,epoch,forceStep,HeldDriveRole::Full,graph);
    if(!id||graph.count!=1||graph.joints||!rigidMatrix(target)||!finite(velocity)||!finite(omega))return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!callback||!setMatrix||!setVelocity||!setOmega)return false;
    void* raw=reinterpret_cast<void*>(id->raw);
    const auto transform=callback(raw);
    if(reinterpret_cast<uintptr_t>(transform)!=imageBase+bvr::retail::physics_transform_callback)return false;
    const auto writer=static_cast<uint8_t>(1u<<side);
    if(!heldForceAuthority.commit(ticket,epoch,forceStep,side,writer)||
       !heldForceWindow.commit(id->world,id->wrapper))return false;
    float m[16]{};
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m[c*4+r]=target.m[r*4+c];
    const float v[4]{velocity.x,velocity.y,velocity.z,0},w[4]{omega.x,omega.y,omega.z,0};
    setMatrix(raw,m);transform(raw,m,0);setVelocity(raw,v);setOmega(raw,w);
    return true;
}
// R12 #3 (guns trail the hand): a gun carrier is one jointed assembly (6 or
// 9 dynamic parts). Seat the whole assembly by ONE rigid delta D = T*F^-1 of
// the gripped frame F to its target T: every joint keeps its exact relative
// pose, and each part keeps its velocity RELATIVE to the frame (rotated by D),
// so cylinder spin, hammer and pump motion continue. The frame itself ends at
// rest. Same single-writer authority and transform callback as the body seat.
bool seatNativeHeldAssembly(unsigned side,uint64_t ticket,uint64_t epoch,uint64_t forceStep,const Matrix& target) {
    HeldGraph graph;
    const auto* id=validateNativeHeldDrive(side,ticket,epoch,forceStep,HeldDriveRole::Full,graph);
    if(!id||graph.count<2||graph.count>9||graph.staticAnchors||!rigidMatrix(target))return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!callback||!setMatrix||!getVelocity||!getOmega||!setVelocity||!setOmega||!getBodyMatrix)return false;
    void* frameRaw=reinterpret_cast<void*>(id->raw);
    float values[16]{};getBodyMatrix(frameRaw,values);
    Matrix frame;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)frame.m[r*4+c]=values[c*4+r];
    // R30: Newton part matrices drift by float error and compositions of two
    // near-rigid frames can leave rigidMatrix's .001 tolerance (as the seat
    // query, above); each is rebuilt exactly rigid within .01, never further.
    if(!rigidifyNearRigid(frame))return false;
    Matrix delta=multiply(target,inverseRigid(frame));
    if(!rigidifyNearRigid(delta))return false;
    float fv[4]{},fw[4]{};getVelocity(frameRaw,fv);getOmega(frameRaw,fw);
    const Vec3 frameV{fv[0],fv[1],fv[2]},frameW{fw[0],fw[1],fw[2]},frameP=heldPosition(frame);
    if(!finite(frameV)||!finite(frameW))return false;
    struct Part {void* raw;Matrix pose;Vec3 v,w;} parts[9];unsigned count=0;
    for(unsigned i=0;i<graph.count;++i){
        void* wrapper=reinterpret_cast<void*>(graph.dynamic[i]);
        void* raw=field<void*>(wrapper,0x2b8);if(!raw||bodyData(raw)!=wrapper)return false;
        // Every part must use HPL's own transform callback (no foreign owner).
        if(reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback)return false;
        float m[16]{},v[4]{},w[4]{};getBodyMatrix(raw,m);getVelocity(raw,v);getOmega(raw,w);
        Matrix pose;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=m[c*4+r];
        if(!rigidifyNearRigid(pose))return false;
        const Vec3 velocity{v[0],v[1],v[2]},omega{w[0],w[1],w[2]};
        if(!finite(velocity)||!finite(omega))return false;
        // Velocity relative to the moving frame, at this part's origin.
        const auto carried=heldAdd(frameV,cross(frameW,subtract(heldPosition(pose),frameP)));
        parts[count++]={raw,multiply(delta,pose),rotateVector(delta,subtract(velocity,carried)),rotateVector(delta,subtract(omega,frameW))};
        if(!rigidifyNearRigid(parts[count-1].pose))return false;
    }
    const auto writer=static_cast<uint8_t>(1u<<side);
    if(!heldForceAuthority.commit(ticket,epoch,forceStep,side,writer)||
       !heldForceWindow.commit(id->world,id->wrapper))return false;
    const auto transform=callback(frameRaw);
    for(unsigned i=0;i<count;++i){
        float m[16]{};
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m[c*4+r]=parts[i].pose.m[r*4+c];
        const bool isFrame=parts[i].raw==frameRaw;
        const float v[4]{isFrame?0.f:parts[i].v.x,isFrame?0.f:parts[i].v.y,isFrame?0.f:parts[i].v.z,0};
        const float w[4]{isFrame?0.f:parts[i].w.x,isFrame?0.f:parts[i].w.y,isFrame?0.f:parts[i].w.z,0};
        setMatrix(parts[i].raw,m);transform(parts[i].raw,m,0);setVelocity(parts[i].raw,v);setOmega(parts[i].raw,w);
    }
    return true;
}
// Conservative compound clearance for an assembly at a candidate frame pose:
// every part's own shape at its rigidly-carried pose; assembly parts and this
// hand are never obstacles to each other.
struct HeldDynamicBlockers;
struct AssemblyQueryContext;
bool heldDynamicBlocker(const AssemblyQueryContext* c,void* body);
struct AssemblyQueryContext {uintptr_t own=0,other=0,frame=0;const HeldGraph* graph=nullptr;
    // R88t render query of a held-back single prop: the dynamic bodies that blocked its last seat query stay solid
    // under staticOnly (heldDynamicBlockers).
    const HeldDynamicBlockers* dynamicBlockers=nullptr;
    // R23b render query only: the native pair policy (overlap 140745220):
    // a character body (+0x221) never pairs with a body whose CollideCharacter
    // (+0x222) is off, and the player's own body prop is never an obstacle
    // (as in the production source-space query).
    bool nativePairPolicy=false,collideCharacter=true;
    // R33 free-hand anchor only: dynamic bodies (mass > 0) are not obstacles; the hand
    // touching one gets real contacts within a step and the anchor then lets go.
    bool staticOnly=false;
    // R37 U6 (L7, free-hand anchor only: it reads only whether the pose is clear): stop at the
    // first solid hit, and test `preferRaw` (the Newton body that blocked this hand last time,
    // compared by identity among this scan's live candidates only) first. Clear stays clear
    // (every candidate is still tested); a blocked pose stays blocked.
    bool firstHit=false;const void* preferRaw=nullptr;
    // Valid only in the synchronous exact-seat query of a held shotgun or revolver (the other hand's loading round).
    const HeldBodyIdentity* heldLoadingShell=nullptr;
    // R87 loading_shell_seat.h: the shell's stage this step (identity compared by value only).
    LoadingShellStage loadingStage=LoadingShellStage::None;
};
HeldObstacle classifyAssemblyObstacle(void* raw,void* body);
bool heldQueryVerify();

// Keep this comparison separate from the full assembly verifier. Querying
// the entire scene twice can stall the synthetic controller before loading.
static bool heldShotgunShellVerify(){
    static const bool enabled=[](){
        wchar_t flag[4]{},test[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_HELD_SHOTGUN_SHELL_VERIFY",flag,4)==1&&flag[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1&&test[0]==L'1';
    }();
    return enabled;
}

// Reject only proven separation. The compound and individual primitive
// queries can disagree at contact; Newton's original compound remains the
// authority on every nearby pair. Use the actual Newton child list and its
// padded AABBs, including each primitive's local collision frame.
static bool heldShotgunShellBoundsSeparated(void* world,void* carrier,const Matrix& carrierPose,
                                          void* shell,const Matrix& shellPose)
{
    if(!bounds||field<void*>(carrier,0x68)!=world||field<void*>(shell,0x68)!=world)return false;
    const auto carrierCollision=field<const void*>(carrier,0x118);
    const auto shellCollision=field<const void*>(shell,0x118);
    if(!carrierCollision||!shellCollision||!rigidMatrix(shellPose))return false;
    const auto nativeMatrix=[](const Matrix& pose,float (&native)[16]){
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=pose.m[r*4+c];
    };
    const auto collisionBox=[](const void* collision,const float (&matrix)[16]){
        alignas(16) float lo[4]{},hi[4]{};
        bounds(collision,matrix,lo,hi);
        const Vec3 min{lo[0],lo[1],lo[2]},max{hi[0],hi[1],hi[2]};
        return SolidBounds{min,max,finite(min)&&finite(max)&&min.x<=max.x&&min.y<=max.y&&min.z<=max.z};
    };
    alignas(16) float gunMatrix[16]{},roundMatrix[16]{};
    nativeMatrix(carrierPose,gunMatrix);
    nativeMatrix(shellPose,roundMatrix);
    const auto round=collisionBox(shellCollision,roundMatrix);
    if(!round.valid)return false;
    constexpr float gap=.002f;
    if(solidBoundsGap(round,collisionBox(carrierCollision,gunMatrix))>gap)return true;
    if(field<int>(carrier,0x1c)!=7)return false;

    using CollisionInfo=void (*)(const void*,void*);
    static const auto info=procedure<CollisionInfo>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionGetInfo");
    if(!info)return false;
    alignas(16) unsigned char metadata[512]{};
    info(carrierCollision,metadata);
    if(field<int>(metadata,64)!=5)return false;
    for(unsigned i=0;i<16;++i)if(field<float>(metadata,i*4)!=(i%5==0?1.f:0.f))return false;
    const int count=field<int>(metadata,80);
    const auto children=field<const void* const*>(metadata,88);
    if(count<=0||count>4096||!children)return false;
    for(int i=0;i<count;++i){
        if(!children[i]||!(solidBoundsGap(round,collisionBox(children[i],gunMatrix))>gap))return false;
    }
    return true;
}
// R22 performance (1248 uncapped profile, gun-world-holster-0): a held gun's
// exact-seat sweep queried each of its 6 parts through native 140384e90, which
// runs the full pair narrowphase against EVERY body in range and only then
// reports it to our classifier. The other carrier parts and the helper bodies
// inside the gun (collision groups, round/cylinder/pump contact proxies, the
// palm) overlap each part, so each query paid deep-overlap GJK/EPA (Newton
// hull support 1800697a0) for bodies it then ignored: 75% of spike-frame CPU,
// ~20 ms physics steps, catch-up frames of 90 ms.
// This is the same query with the classifier applied BEFORE the pair test.
// Per body it keeps 140384e90's order and filters exactly (Ghidra): active
// +dc; collide +2b0 or character +221 (characters allowed: argument 10 = 1);
// not the queried body; priority +230 >= 0; mask +218 & ~0; shape type 9 (the
// terrain) passes 1404444f0 for the query's xz bounds; pair test = the world's
// own vtable+168 (= 14072eb60) with a one-point manifold and correction on;
// other pose = the HPL body matrix (+48). Candidates come from Newton's AABB
// scan of the part's tight bounds plus 2 cm (native gathers by the shape's
// bounding volume: no body outside the tight bounds can produce a contact).
// Ignored bodies contribute no push (native adds theirs to its aggregate):
// assembly hits are always merged as mixed, so the route never reads that push.
unsigned assemblyInvalidWhy=0;   // R30 DIAGNOSTIC: which early return of the last part query (index in source order)
unsigned assemblyLastScan=0;
HeldWorldContact queryHeldAssemblyPart(void* world,void* shape,const Matrix& pose,void* heldBody,void* context,unsigned* pairs=nullptr) {
    HeldWorldContact result;assemblyInvalidWhy=0;
    if(!world||!shape||!heldBody||!rigidMatrix(pose)||!bounds||!bodyCount||!scanBodies||!bodyData){assemblyInvalidWhy=1;return result;}
    const void* rawWorld=field<void*>(world,0x240);void* collision=field<void*>(shape,0x118);
    if(!rawWorld||!collision){assemblyInvalidWhy=2;return result;}
    float matrix[16]{},lo[4]{},hi[4]{};
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)matrix[r*4+c]=pose.m[c*4+r];
    bounds(collision,matrix,lo,hi);
    for(unsigned axis=0;axis<3;++axis){
        if(!std::isfinite(lo[axis])||!std::isfinite(hi[axis])||lo[axis]>hi[axis]){assemblyInvalidWhy=3;return result;}
        lo[axis]-=.02f;hi[axis]+=.02f;
    }
    const int count=bodyCount(rawWorld);if(count<0){assemblyInvalidWhy=4;return result;}
    CurrentBodyScan218 scan(static_cast<unsigned>(count));
    if(scan.incomplete){assemblyInvalidWhy=5;return result;}
    scanBodies(rawWorld,lo,hi,CurrentBodyScan218::collect,&scan);
    assemblyLastScan=scan.count;   // R37 U6 (L7) diagnostic: candidates of the last query
    if(scan.incomplete||bodyCount(rawWorld)!=count){assemblyInvalidWhy=6;return result;}
    const auto* queryContext=static_cast<const AssemblyQueryContext*>(context);
    if(queryContext&&queryContext->preferRaw)
        for(unsigned i=1;i<scan.count;++i)if(scan.bodies[i]==queryContext->preferRaw){std::swap(scan.bodies[0],scan.bodies[i]);break;}
    using PairTest=bool (*)(void*,void*,const Matrix*,void*,const Matrix*,NativeCollisionData*,int,bool,int);
    const auto pair=reinterpret_cast<PairTest>(field<void**>(world,0)[0x168/8]);
    if(reinterpret_cast<uintptr_t>(pair)!=imageBase+bvr::retail::physics_check_shape_collision){assemblyInvalidWhy=7;return result;}
    // 1404444f0(heightmap, min, max) forwards XMM3 (0.4, as 140384e90 passes)
    // to occupancy test 140444180, which reads (max-min) on x and z.
    using TerrainTest=uint8_t (*)(void*,const float*,const float*,float);
    const auto terrain=reinterpret_cast<TerrainTest>(imageBase+bvr::retail::terrain_test);
    bool anyHit=false;unsigned solid=0,freeHands=0;Vec3 push{};
    for(unsigned i=0;i<scan.count;++i){
        const void* raw=scan.bodies[i];void* body=bodyData(raw);
        // Bodies outside this HPL world's list are invisible to 140384e90.
        if(!body||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))continue;
        if(field<void*>(body,0x128)!=world||field<void*>(body,0x2c0)!=rawWorld||field<void*>(body,0x2b8)!=raw){assemblyInvalidWhy=8;return result;}
        if(body==heldBody||!field<uint8_t>(body,0xdc))continue;
        const bool isCharacter=field<uint8_t>(body,0x221)!=0;
        if(!field<uint8_t>(body,0x2b0)&&!isCharacter)continue;
        if(field<int>(body,0x230)<0||!field<uint32_t>(body,0x218))continue;
        const auto kind=classifyAssemblyObstacle(context,body);
        if(kind==HeldObstacle::Ignore){   // the whole point: no narrowphase
            // R87 (loading_shell_seat.h): the other hand's loading shell is never a carrier seat
            // obstacle. Private parity only (BUNKER_VR_HELD_SHOTGUN_SHELL_VERIFY): the bounds
            // separation the loading flap relies on must never claim a gap Newton contradicts.
            const auto* shell=queryContext?queryContext->heldLoadingShell:nullptr;
            if(shell&&heldShotgunShellVerify()&&shell->wrapper==reinterpret_cast<uintptr_t>(body)&&
               shell->raw==reinterpret_cast<uintptr_t>(raw)&&field<unsigned>(const_cast<void*>(rawWorld),0x2138)==1){
                void* shellShape=field<void*>(body,0x130);const Matrix shellPose=field<Matrix>(body,0x48);
                if(shellShape&&heldShotgunShellBoundsSeparated(world,shape,pose,shellShape,shellPose)){
                    struct ParityPoint {NativeCollisionPoint value;uint64_t sentinel=0x517ce80dda381b29ull;} parity;
                    NativeCollisionData data;data.header[1]=1;data.header[2]=1;
                    data.begin=&parity.value;data.end=data.capacity=&parity.value+1;
                    const bool hit=pair(world,shape,&pose,shellShape,&shellPose,&data,1,true,0);
                    static unsigned checked=0,mismatches=0;
                    ++checked;if(hit)++mismatches;
                    if(log&&(checked==1||checked%100==0||hit))
                        log("Held shotgun shell filter parity: pairs=%u mismatches=%u",checked,mismatches);
                }
            }
            continue;
        }
        void* other=field<void*>(body,0x130);
        if(!other){assemblyInvalidWhy=9;return result;}
        if(field<int>(other,0x1c)==9){
            const float minimum[3]{lo[0],lo[1],lo[2]},maximum[3]{hi[0],hi[1],hi[2]};
            if(!terrain(field<void*>(other,0x110),minimum,maximum,.4f))continue;
        }
        struct GuardedPoint {NativeCollisionPoint value;uint64_t sentinel=0x517ce80dda381b29ull;} point;
        NativeCollisionData data;data.header[1]=1;data.header[2]=1; // native cCollideData init values
        data.begin=&point.value;data.end=data.capacity=&point.value+1;
        const Matrix otherPose=field<Matrix>(body,0x48);
        if(pairs)++*pairs;
        const bool hit=pair(world,shape,&pose,other,&otherPose,&data,1,true,0);
        if(point.sentinel!=0x517ce80dda381b29ull||data.begin!=&point.value||data.end!=&point.value+1||
           data.capacity!=&point.value+1||data.count<0||data.count>1){assemblyInvalidWhy=10;return result;}
        if(!hit)continue;
        anyHit=true;
        if(result.count==16){assemblyInvalidWhy=11;return result;}   // HeldWorldCollector overflow semantics
        result.bodies[result.count++]=body;++solid;if(kind==HeldObstacle::FreeHand)++freeHands;
        if(data.count){
            const auto& p=point.value;const Vec3 v{p.normal.x*p.depth,p.normal.y*p.depth,p.normal.z*p.depth};
            if(finite(v)){
                if(std::fabs(push.x)<std::fabs(v.x))push.x=v.x;
                if(std::fabs(push.y)<std::fabs(v.y))push.y=v.y;
                if(std::fabs(push.z)<std::fabs(v.z))push.z=v.z;
            }
        }
        if(queryContext&&queryContext->firstHit&&kind!=HeldObstacle::FreeHand&&finite(push)){
            result.state=ShapeQuery::Hit;result.push=push;result.mixedIgnored=false;result.freeHandOnly=false;
            assemblyInvalidWhy=15;return result;
        }
    }
    if(!finite(push)){assemblyInvalidWhy=12;return result;}
    if(!anyHit||!solid){result.state=ShapeQuery::Clear;result.count=0;{assemblyInvalidWhy=13;return result;}}
    result.state=ShapeQuery::Hit;result.push=push;
    result.mixedIgnored=false;result.freeHandOnly=solid==freeHands;
    {assemblyInvalidWhy=14;return result;}
}
// Private verification (BUNKER_VR_HELD_QUERY_VERIFY=1, background tests):
// both queries run and any state/freeHand disagreement is logged (bounded).
bool heldQueryVerify(){
    static const bool enabled=[](){wchar_t flag[4]{},test[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_HELD_QUERY_VERIFY",flag,4)==1&&flag[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1&&test[0]==L'1';}();
    return enabled;
}
struct HeldQueryVerifyStats {uint64_t queries=0,agree=0,mismatch=0,nativeInvalid=0,filteredInvalid=0,pairs=0;} heldQueryVerifyStats;
HeldObstacle classifyAssemblyObstacle(void* raw,void* body){
    const auto* c=static_cast<const AssemblyQueryContext*>(raw);const auto b=reinterpret_cast<uintptr_t>(body);
    if(!b)return HeldObstacle::Solid;
    if(b==c->own)return HeldObstacle::Ignore;
    if(c->nativePairPolicy&&(playerBodies.contains(b)||(!c->collideCharacter&&field<uint8_t>(body,0x221))))return HeldObstacle::Ignore;
    if(c->staticOnly&&newtonMass248){
        float m=0,ix=0,iy=0,iz=0;void* raw=field<void*>(body,0x2b8);
        if(raw){newtonMass248(raw,&m,&ix,&iy,&iz);if(std::isfinite(m)&&m>0&&!heldDynamicBlocker(c,body))return HeldObstacle::Ignore;}
    }
    // A gun's own helper bodies sit inside it (1144a: every gun hold stayed
    // coupled): its collision-group parts and the round/cylinder/pump contact
    // proxies never collide with the carrier itself in Newton either.
    if(c->frame&&(weaponCollisionGroups247.same(c->frame,b)||fineRoundContactBody127(body)||shotgunRoundContactBody157(body)||
       body==cylinderHandContact167.body||body==pumpContactProxy129.body))return HeldObstacle::Ignore;
    // Handle proxies are hand-only; a held object passes through them in Newton too.
    if(handleProxyBody(body))return HeldObstacle::Ignore;
    if(c->graph)for(unsigned i=0;i<c->graph->count;++i)if(c->graph->dynamic[i]==b)return HeldObstacle::Ignore;
    // R22 (user report: held items lag when the other hand touches or grips
    // them; l22a: coupled-by-other-hand steps trailed 33-35 mm, max 75 mm,
    // vs 0.1 mm seated). The holding hand is the authority over its item; the
    // other VR hand is not a seat obstacle. Newton still resolves their real
    // contact (the seated item pushes the free hand), so the item no longer
    // falls back to the force servo merely because the free hand is near it.
    // SOMA S5755DI coupled instead, which trails by design. World bodies and
    // unknown owners remain solid.
    if(b==c->other)return HeldObstacle::Ignore;
    // R87 (loading_shell_seat.h, log 30940): the shell that hand holds for loading is the same
    // case. Newton keeps their real contact; the carrier seat never waits for or yields to it.
    if(c->heldLoadingShell&&b==c->heldLoadingShell->wrapper&&
       reinterpret_cast<uintptr_t>(field<void*>(body,0x2b8))==c->heldLoadingShell->raw&&
       !loadingShellSeatPolicy(c->loadingStage).shellIsSeatObstacle)return HeldObstacle::Ignore;
    return HeldObstacle::Solid;
}
// 1134 headset report: held props trailed the hand (the force servo alone was
// the authority; HeldRoute was never wired). SOMA routing: exact seat while the
// swept path is clear; coupled force servo on any world/hand block until four
// clear proofs within 6 mm / 0.035 rad. Mechanisms, guns (multi-body carriers),
// two-hand holds, authored round/weapon alignment and shell pushes are excluded.
// HeldRouteOutput::why of the last exactSeatHold per side (read by the bounded
// "Held seat blocked" report; the R30 per-step fore-end trace that found the
// flick flash was removed once the fix was verified).
unsigned seatWhy[2]{};
// R88k (keyhandoverprop r88k1856a: a hammer held beside a seated key stayed coupled, "Held seat blocked ...
// bodies=2", lag 96/193 mm, nothing in the report said WHICH bodies). The bodies of the query that blocks
// a seat, copied inside that synchronous query (identity, name, collision flags, mass, classification)
// while the bounded report below still has budget, and printed with it. Read-only.
// Collision-off bodies (iPhysicsBody::SetCollide 14069a830 writes +0x2b0) never reach this classifier:
// native 140384e90 (queryHeldWorld), queryHeldAssemblyPart and the hand-clearance scan all skip
// +0x2b0 == 0 unless +0x221 (character) first, so they cannot be these blockers.
struct SeatBlocker {EntityIdentity id{{UINT32_MAX,UINT32_MAX,UINT32_MAX}};char name[48]{};float mass=-1.f;
    uint8_t collide=0,character=0,ignored=0;};
SeatBlocker seatBlockers[2][4]{};unsigned seatBlockerCount[2]{},seatBlockReports=0;
void captureSeatBlockers(unsigned side,void* world,const HeldWorldContact& result,void* context){
    // A later clear query of the same route update (e.g. the current pose) keeps the blocking one.
    if(side>1||result.state!=ShapeQuery::Hit)return;
    seatBlockerCount[side]=0;
    for(unsigned i=0;i<result.count&&seatBlockerCount[side]<4;++i){
        void* body=result.bodies[i];
        if(!body||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))continue;
        auto& b=seatBlockers[side][seatBlockerCount[side]++];b=SeatBlocker{};
        const auto* bytes=static_cast<const unsigned char*>(body);
        b.id=copyEntityIdentity(bytes+0x30);
        // GetName 140230cc0 returns wrapper+0x10 (32-byte native string, as private_weapon_step754.inc).
        size_t length=0,capacity=0;std::memcpy(&length,bytes+0x10+16,8);std::memcpy(&capacity,bytes+0x10+24,8);
        const char* text=reinterpret_cast<const char*>(bytes+0x10);
        if(capacity>15)std::memcpy(&text,bytes+0x10,8);
        if(text&&length<=capacity&&capacity<4096)std::memcpy(b.name,text,std::min(length,sizeof(b.name)-1));
        for(char& c:b.name)if(c==' ')c='_';
        b.collide=bytes[0x2b0];b.character=bytes[0x221];
        b.ignored=context&&classifyAssemblyObstacle(context,body)==HeldObstacle::Ignore;
        void* raw=field<void*>(body,0x2b8);
        if(raw&&newtonMass248){float ix=0,iy=0,iz=0;newtonMass248(raw,&b.mass,&ix,&iy,&iz);}
    }
}
// R88t (user on 1898: a held brick "sometimes ... phased through the door"; log 19728 v201-208: the physics
// brick held 0.20-0.53 m back by the trench gate's moving leaf `Gate_Body_3` (5 kg) while the drawn brick stayed
// 9 mm from the controller). The render shift tests a held-back prop against STATIC geometry only (R36: loose
// props must not stall the drawn item), so a jointed door or gate leaf that stopped the physics never stopped
// the drawn prop. The dynamic bodies that blocked this hold's last seat query (identity only, value copies,
// valid for this hold) are kept here and stay solid for that hold's render check (classifyAssemblyObstacle).
struct HeldDynamicBlockers {uint64_t epoch=0,ticket=0;EntityIdentity ids[4]{};unsigned count=0;};
HeldDynamicBlockers heldDynamicBlockers[2]{};
void captureHeldDynamicBlockers(unsigned side,uint64_t epoch,uint64_t ticket,void* world,const HeldWorldContact& result,void* context){
    if(side>1)return;
    auto& kept=heldDynamicBlockers[side];
    if(kept.epoch!=epoch||kept.ticket!=ticket){kept={};kept.epoch=epoch;kept.ticket=ticket;}
    if(result.state!=ShapeQuery::Hit)return;
    kept.count=0;
    for(unsigned i=0;i<result.count&&kept.count<4;++i){
        void* body=result.bodies[i];
        if(!body||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))continue;
        if(context&&classifyAssemblyObstacle(context,body)==HeldObstacle::Ignore)continue;
        void* raw=field<void*>(body,0x2b8);float mass=0,ix=0,iy=0,iz=0;
        if(!raw||!newtonMass248)continue;
        newtonMass248(raw,&mass,&ix,&iy,&iz);
        if(!std::isfinite(mass)||mass<=0)continue;   // static geometry is already solid in the render check
        kept.ids[kept.count++]=copyEntityIdentity(static_cast<const unsigned char*>(body)+0x30);
    }
}
bool heldDynamicBlocker(const AssemblyQueryContext* c,void* body){
    if(!c||!c->dynamicBlockers||!body)return false;
    const auto id=copyEntityIdentity(static_cast<const unsigned char*>(body)+0x30);
    for(unsigned i=0;i<c->dynamicBlockers->count&&i<4;++i)if(c->dynamicBlockers->ids[i]==id)return true;
    return false;
}
// R27/R30: one physics step of the one-hand fore-end travel model (pump_inertia.h)
// for a hold driven this step, on either route. R29: it reads the HAND (its
// controller target), not the fore-end body, which stalls (R28 r28g-i) and
// trails. A step the model missed breaks its motion history (continuity).
void stepOneHandForeEnd(unsigned side,GameplayHold& hold,const HeldBodyIdentity& id,uint64_t step,float delta,char route){
    hold.foreEndInertia.continuity(step);
    const Vec3 handPoint=heldPosition(handRequests[side].target);
    (void)route;
    const bool trackedHand=handRequests[side].tracked&&finite(handPoint);
    if(trackedHand){
        // R88l (finding 3): the hand's acceleration from its per-render samples on their real timeline (60 Hz
        // baseline, the tuning's), not a per-step second difference of a per-render staircase. A target older
        // than 100 ms (the hold's own freshness bound) is no motion.
        Vec3 velocity{},acceleration{};
        const bool available=renderMotion[side].estimate(hold.hand,hold.epoch,bvrMonotonicSeconds(),1.0/60.0,.1,velocity,acceleration);
        hold.foreEndInertia.renderMotion(velocity,acceleration,available);
    }
    stepForeEndBone(id.world,hold.semantic.entityID,reinterpret_cast<void*>(id.raw),hold.foreEndInertia,delta,
        trackedHand?&handPoint:nullptr);
    hold.foreEndInertia.clearRenderMotion();   // R88l: never consumed by a later, unarmed step
}
// A live manifold already gives the solver ownership of this load contact.
// Never exact-seat the carrier through a shell the other hand is still holding.
static bool loadingShellAgainstCarrier(void* world,const HeldBodyIdentity& shell,const HeldGraph& graph){
    if(shell.world!=reinterpret_cast<uintptr_t>(world)||!worldContains(world,0x20,shell.wrapper))return false;
    auto* wrapper=reinterpret_cast<void*>(shell.wrapper);
    auto* raw=field<void*>(wrapper,0x2b8);
    if(!raw||field<void*>(wrapper,0x128)!=world||reinterpret_cast<uintptr_t>(raw)!=shell.raw||bodyData(raw)!=wrapper)return false;
    static const auto module=GetModuleHandleW(L"Newton.dll");
    static const auto first=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
    static const auto following=procedure<void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
    static const auto count=procedure<int (*)(const void*)>(module,"NewtonContactJointGetContactCount");
    static const auto body0=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody0");
    static const auto body1=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody1");
    if(!first||!following||!count||!body0||!body1)return false;
    unsigned visited=0;
    for(auto* joint=first(raw);joint&&visited++<128;joint=following(raw,joint)){
        if(count(joint)<=0)continue;
        auto* a=body0(joint);auto* b=body1(joint);
        auto* other=a==raw?b:(b==raw?a:nullptr);
        if(!other)continue;
        const auto part=reinterpret_cast<uintptr_t>(bodyData(other));
        for(unsigned i=0;i<graph.count;++i)if(graph.dynamic[i]==part)return true;
    }
    return false;
}
struct HeldPropSeat {
    uint64_t epoch=0,ticket=0,step=0,peer=0;
    Matrix pose{};
} heldPropSeat[2];
struct RenderedWallContact {uint64_t epoch=0,ticket=0,step=0;int64_t press=0;} renderedWallContact[2];
// R88t: the last seated mass-centre position of a plain single-body hold (exactSeatHold carryHandMotion); value only.
struct SeatMotion {uint64_t epoch=0,ticket=0,step=0;Vec3 centre{};} seatMotion[2];
bool privateContactTraceRequested();
// R88u 1912 (dogtagupright 120 Hz, 2 of 9 runs: a tag held with the hand pressed on a crate drew the hand 8 cm into
// the crate for 3 frames): the hand's world contact flickers on single steps while it rests on a surface, the route
// took that step as a clear seat (held_route.h SeatCandidate) and the next renders drew item and hand at the raw
// controller inside the crate. A contact counts for 50 ms (in steps of this rate) after the hand last touched.
static bool recentHandContact(unsigned side,bool now,uint64_t step,float stepDelta){
    static uint64_t last[2]{};static unsigned reports=0;
    if(side>1)return now;
    if(now){last[side]=step;return true;}
    const uint64_t window=stepDelta>0.f&&std::isfinite(stepDelta)?std::max<uint64_t>(1,uint64_t(.05f/stepDelta+.5f)):3;
    const bool held=last[side]&&step>last[side]&&step-last[side]<=window;
    if(held&&log&&reports<16){++reports;log("Held hand contact kept: side=%u stepsSinceContact=%llu window=%llu",side,
        static_cast<unsigned long long>(step-last[side]),static_cast<unsigned long long>(window));}
    return held;
}
bool exactSeatHold(unsigned side,GameplayHold& hold,const HeldGraph& graph,bool physicalRoundDrive,bool handContact,
                   const Matrix& target,uint64_t step,uint64_t forceStep,void* world,bool foreEndBone=false,float stepDelta=0.f) {
    const auto* id=heldBodies.find(hold.body);
    if(side>1||!id||!world)return false;
    // R22: a passive two-hand weapon support grip (round_recovery_commit: it
    // never drives the gun; its hand servo follows the gun frame) shares the
    // gun's held flags but must not demote the primary hand to the force
    // servo (l22a: servo-only while two-handing).
    const auto& peer=gameplayHolds[1-side];
    const bool passiveSupport=side<2&&peer.body&&peer.weaponSupport&&!peer.releasePending&&
        peer.semantic.owner==hold.semantic.owner&&peer.epoch==hold.epoch;
    const auto users=heldFlags.users(hold.body,HeldGravity);
    const auto recovery=hold.roundRecovery.phase();
    const bool recoveredRound=recovery==RoundRecoveryPhase::Staged||recovery==RoundRecoveryPhase::Ready;
    // R27 foreEndBone: one hand holding the shotgun by its fore-end seats the
    // whole gun on the hand like any other one-hand gun hold (it was a force
    // servo on a 9-body assembly with the receiver free on its rail).
    const bool common=!graph.staticAnchors&&!physicalRoundDrive&&(!hold.foreEndGrip||foreEndBone)&&!hold.fingerBalance&&!hold.weaponSupport&&
        (recovery==RoundRecoveryPhase::Empty||recoveredRound)&&hold.shellPush.phase==SupportedShell::Phase::Pinch&&
        (users==(1u<<side)||(passiveSupport&&users==3u));
    const bool single=common&&graph.count==1&&!graph.joints&&hold.weaponRecovery.phase()==RoundRecoveryPhase::Empty;
    // R12 #3: a gun held in Henri's authored grip seats as one assembly.
    // Revolver carrier (6 parts) only: seating the 9-part shotgun broke the
    // automated shotgun hand-over history on 1146 (it passes on 1145, where no
    // gun seated). The shotgun keeps the force servo until that is resolved.
    // R22: the 9-part shotgun seats too while held one-handed (l22a: it was
    // always servo-driven, 15-36 mm average lag). A pump-hand grip registers
    // the other hand on the assembly (users==3), which keeps the two-handed
    // fore-end steering on the servo. 1146's attempt (no prefiltered query,
    // no early exit) broke gun-shell's shoulder draw; re-validated on gun-shell.
    const bool assembly=common&&(hold.weaponRecovery.phase()==RoundRecoveryPhase::Ready||(foreEndBone&&graph.count==9))&&
        (graph.count==6||graph.count==9)&&graph.joints==graph.count-1;
    const bool eligible=single||assembly;
    float raw[16]{};getBodyMatrix(reinterpret_cast<void*>(id->raw),raw);
    HeldRouteInput in;in.epoch=hold.epoch;in.body=hold.body;in.step=step;in.tracked=target;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)in.physical.m[r*4+c]=raw[c*4+r];
    rigidifyNearRigid(in.physical);   // R30: Newton float drift (see the assembly query); refused if further than .01
    in.handWorldContact=handContact;in.forcePhysics=!eligible;in.mixedAggregate=assembly;
    AssemblyQueryContext context;context.graph=assembly?&graph:nullptr;context.frame=assembly?id->wrapper:0;
    // R88k (1857g tr-insertroundleft 120 Hz: the loading hand's revolver round blocked the revolver's seat,
    // "Held seat blocker: ...SourceRound...", the gun lagged and the aligned travel pulled out): the same R87
    // rule for the revolver and the round its other hand holds for loading.
    if(assembly&&peer.body&&!peer.releasePending&&peer.epoch==hold.epoch&&peer.world==hold.world&&
       ((graph.count==9&&peer.inventoryTool==HandTool::ShotgunRound)||
        (graph.count==6&&peer.inventoryTool==HandTool::RevolverRound)))
        context.heldLoadingShell=heldBodies.find(peer.body);
    // R87 (loading_shell_seat.h): a shell identity from another epoch or world is never matched.
    if(context.heldLoadingShell&&(context.heldLoadingShell->epoch!=hold.epoch||context.heldLoadingShell->world!=hold.world))
        context.heldLoadingShell=nullptr;
    const bool loadingAssembly=context.heldLoadingShell && !heldQueryVerify();
    bool loadingTravel=false,loadingManifold=false;
    if(context.heldLoadingShell){
        loadingTravel=scriptShellTravelOwned(hold.epoch,1-side,peer.body,hold.semantic.entityID);
        loadingManifold=!loadingTravel && loadingShellAgainstCarrier(world,*context.heldLoadingShell,graph);
        context.loadingStage=loadingShellStage(true,loadingTravel,loadingManifold);
        // R84-R87 forced the carrier onto the force servo here in contact and travel, so the
        // shell pushed the gun off the hand (log 30940). The carrier stays on its seat route.
        if(loadingShellSeatPolicy(context.loadingStage).forcesCarrierServo)in.forcePhysics=true;
    }
    if(loadingAssembly){
        context.firstHit=true;
        {
            const bool travelling=loadingTravel,touching=loadingManifold;
            if(perfEnabled() && log && GetTickCount64()<=perfState().shellCaptureUntil.load(std::memory_order_relaxed)){
                static uint64_t last=0;
                const uint64_t now=GetTickCount64();
                if(now-last>=50){
                    last=now;
                    const float gripGap=heldLength(subtract(heldPosition(in.physical),heldPosition(target)));
                    log("Private held loading sample: manifold=%d travel=%d gripGapMm=%.2f",int(touching),int(travelling),gripGap*1000.f);
                }
            }
        }
    }
    const bool recoveredShell=single&&!hold.inventoryOrigin&&recovery==RoundRecoveryPhase::Ready&&
        hold.roundRecovery.binding().kind==1;
    if(const auto* lease=bodyLeases.find(hold.hand))context.own=lease->body;
    if(const auto* peer=bodyLeases.find(bodyLeases.at(1-side)))context.other=peer->body;
    // R27 (user's 1269 headset log: most holds stayed on the coupled force
    // servo, 50-110 mm average lag, "target=2 bodies=1 otherHand=0"): the
    // seat query counted the player's own collider as a solid obstacle, so an
    // item near the torso or hip, or the capsule walking into it, coupled the
    // route. Newton does not collide them (native pair policy 140745220: a
    // character never pairs with a body whose CollideCharacter is off, and the
    // player's body prop is never an obstacle), and the render query has used
    // that policy since 1269. The seat now uses it too.
    context.nativePairPolicy=true;
    context.collideCharacter=field<uint8_t>(reinterpret_cast<void*>(id->wrapper),0x222)!=0;
    const auto worldQuery=reinterpret_cast<NativeWorldCollision>(imageBase+bvr::retail::world_collision);
    void* wrapper=reinterpret_cast<void*>(id->wrapper);void* shape=field<void*>(wrapper,0x130);
    const Matrix frame=in.physical;
    AssemblySweepPoses sweepPoses;
    const auto collisionAt=[&](const Matrix& pose){
        if(!assembly)return queryHeldWorld(worldQuery,world,shape,pose,wrapper,classifyAssemblyObstacle,&context);
        // Every carrier part at the pose the rigid assembly delta carries it to.
        const Matrix delta=multiply(pose,inverseRigid(frame));
        HeldWorldContact merged;merged.state=ShapeQuery::Clear;
        // Only a fresh proof of clearance can seat a held assembly. Probe its
        // last obstructed part first. A clear path still tests every part.
        const unsigned first=loadingAssembly && hold.lastLoadingBlocker<graph.count?hold.lastLoadingBlocker:0;
        for(unsigned n=0;n<graph.count;++n){
            const unsigned i=n==0?first:n==first?0:n;
            void* part=reinterpret_cast<void*>(graph.dynamic[i]);void* partRaw=field<void*>(part,0x2b8);
            void* partShape=field<void*>(part,0x130);
            if(!partRaw||!partShape){merged.state=ShapeQuery::Invalid;assemblyInvalidWhy=20+i;return merged;}
            const Matrix& partPose=sweepPoses.at(i,[&](float* columns){getBodyMatrix(partRaw,columns);});
            // R30 (1338 trace: a still hold's assembly query returned Invalid at the
            // first check, the carried part pose failing rigidMatrix's .001 basis
            // tolerance, every few steps; the route then coupled the gun to the
            // servo for 9-14 steps): delta x the part's Newton matrix composes two
            // near-rigid frames (as R24 r24aa). Rebuilt exactly rigid within .01;
            // anything further from rigid is still refused.
            Matrix carried=multiply(delta,partPose);
            if(!rigidifyNearRigid(carried)){merged.state=ShapeQuery::Invalid;assemblyInvalidWhy=40+i;return merged;}
            unsigned pairs=0;
            const auto contact=queryHeldAssemblyPart(world,partShape,carried,part,&context,&pairs);
            if(heldQueryVerify()){
                // Same part, same pose, through native 140384e90 (the old path).
                const auto native=queryHeldWorld(worldQuery,world,partShape,carried,part,classifyAssemblyObstacle,&context);
                auto& v=heldQueryVerifyStats;++v.queries;v.pairs+=pairs;
                if(native.state==ShapeQuery::Invalid)++v.nativeInvalid;
                if(contact.state==ShapeQuery::Invalid)++v.filteredInvalid;
                const bool same=native.state==contact.state&&(native.state!=ShapeQuery::Hit||native.freeHandOnly==contact.freeHandOnly);
                if(same)++v.agree;
                else if(++v.mismatch<=24&&log)log("Held query verify mismatch: part=%u native=%u/%d/%u filtered=%u/%d/%u",
                    i,unsigned(native.state),native.freeHandOnly,native.count,unsigned(contact.state),contact.freeHandOnly,contact.count);
                if(log&&(v.queries==200||v.queries%1000==0))log("Held query verify: queries=%llu agree=%llu mismatch=%llu nativeInvalid=%llu filteredInvalid=%llu pairsPerQuery=%.2f",
                    static_cast<unsigned long long>(v.queries),static_cast<unsigned long long>(v.agree),static_cast<unsigned long long>(v.mismatch),
                    static_cast<unsigned long long>(v.nativeInvalid),static_cast<unsigned long long>(v.filteredInvalid),double(v.pairs)/double(v.queries));
            }
            if(contact.state==ShapeQuery::Invalid){merged.state=ShapeQuery::Invalid;return merged;}
            if(contact.state==ShapeQuery::Hit&&merged.state==ShapeQuery::Clear){
                if(loadingAssembly)hold.lastLoadingBlocker=i;
                // An aggregate of several parts never proves a departure.
                merged=contact;merged.mixedIgnored=true;
                // R22: the route reads only clear/not clear from an assembly
                // pose (a mixed hit can never prove departure), so the
                // remaining parts cannot change the outcome.
                return merged;
            }
        }
        return merged;
    };
    HeldRouteOutput out;
    ShapeQuery observed=ShapeQuery::Invalid;
    unsigned contacts=0,observedWhy=0;
    bool assemblyObstructed=false;
    const auto query=[&](const Matrix& pose){
        auto result=collisionAt(pose);
        observed=result.state;contacts=result.count;observedWhy=assembly?assemblyInvalidWhy:0;
        assemblyObstructed |= result.state==ShapeQuery::Hit;
        // Only while a block edge could still be reported (bounded, no work on a continuing block).
        if(seatWhy[side]!=8&&seatBlockReports<48)captureSeatBlockers(side,world,result,&context);
        if(single&&!assembly)captureHeldDynamicBlockers(side,hold.epoch,hold.body,world,result,&context);
        return result;
    };
    {PerfScope perf(recoveredShell?Perf::RecoveredShellSeat:Perf::SeatQuery);
     out=hold.route.update(in,query);}
    // R87 (loading_shell_seat.h): one bounded summary per loading episode (the other hand holds a
    // shell for this shotgun): the carrier's route decisions and its physical distance to its
    // target at the start of each step. Flushed by this side's next seat call after the episode.
    {
        struct LoadingSeatEpisode {uint64_t epoch=0,gun=0,shell=0;unsigned steps=0,seated=0,coupled=0,forced=0,invalid=0,
            approach=0,contact=0,travel=0;float lagSum=0,lagMax=0;};
        static LoadingSeatEpisode episodes[2];static unsigned reports=0;
        const auto flush=[&](unsigned s){
            auto& x=episodes[s];
            if(log&&reports<64){++reports;
                log("Held loading seat: side=%u steps=%u seated=%u coupled=%u forced=%u invalid=%u approach=%u contact=%u travel=%u lagAvgMm=%.1f lagMaxMm=%.1f",
                    s,x.steps,x.seated,x.coupled,x.forced,x.invalid,x.approach,x.contact,x.travel,x.lagSum/float(x.steps),x.lagMax);}
            x=LoadingSeatEpisode{};
        };
        // r87f60: a gun released during its episode never calls this side again; the other
        // side's seat call reports it (value comparison of tickets only).
        if(episodes[1-side].steps&&(gameplayHolds[1-side].body!=episodes[1-side].gun||gameplayHolds[1-side].epoch!=episodes[1-side].epoch))
            flush(1-side);
        auto& e=episodes[side];
        const uint64_t shellKey=context.heldLoadingShell?peer.body:0;
        if(e.steps&&(e.epoch!=hold.epoch||e.gun!=hold.body||e.shell!=shellKey))flush(side);
        if(shellKey){
            e.epoch=hold.epoch;e.gun=hold.body;e.shell=shellKey;++e.steps;
            if(out.drive==HeldDrive::SeatCandidate)++e.seated;else if(out.why==5)++e.forced;else ++e.coupled;
            if(out.why==8&&observed==ShapeQuery::Invalid)++e.invalid;
            if(context.loadingStage==LoadingShellStage::Travel)++e.travel;
            else if(context.loadingStage==LoadingShellStage::Contact)++e.contact;else ++e.approach;
            const float lag=1000.f*heldLength(subtract(heldPosition(target),heldPosition(in.physical)));
            if(std::isfinite(lag)){e.lagSum+=lag;e.lagMax=std::max(e.lagMax,lag);}
        }
    }
    if(assembly && graph.count==6 && log && privateContactTraceRequested()){
        static unsigned records=0;
        if(records++<2400)log("Private receiver drive: step=%llu side=%u phys=%g target=%g wrist=%g why=%u contact=%d obstacle=%d boundary=%d",
            static_cast<unsigned long long>(step),side,frame.m[11],target.m[11],handRequests[side].target.m[11],
            out.why,int(handContact),int(assemblyObstructed),int(hold.receiverAtWall));
    }
    // Coupling to the unbounded force servo at the first fixed obstacle can
    // shove a light jointed assembly across it. Keep the actual receiver at
    // the reachable end of the drive, so withdrawing the wrist can recover it.
    const auto& renderedWall=renderedWallContact[side];
    const bool recentlyBlocked=renderedWall.epoch==hold.epoch && renderedWall.ticket==hold.body &&
        renderedWall.press==hold.press && step>=renderedWall.step && step-renderedWall.step<=1;
    if(assembly && graph.count==6 && !in.forcePhysics && out.drive!=HeldDrive::Reject &&
       (recentlyBlocked || hold.receiverAtWall || handContact || assemblyObstructed)){
        const bool wasAtWall=hold.receiverAtWall || recentlyBlocked;
        context.firstHit=true;
        // Newton may advance a part into the boundary after a clear seat.
        // Start from the last checked seat for this exact hold and recheck
        // every part in its current articulation. The controller can withdraw
        // even if Newton has left the physical wrist on the far side.
        Matrix goal=target,start=frame;
        Vec3 unused;
        if(handRequests[side].tracked && !handRequests[side].retainedSafe){
            Matrix trackedGoal;
            if(hold.anchor.target(hold.epoch,hold.body,handRequests[side].target,HeldTargetSource::Tracked,trackedGoal,unused))
                goal=trackedGoal;
        }
        const auto* lease=bodyLeases.find(hold.hand);
        auto* hand=lease?reinterpret_cast<void*>(lease->body):nullptr;
        auto* handShape=hand?field<void*>(hand,0x130):nullptr;
        const auto wristContact=[&](const Matrix& candidate,Matrix& wrist){
            if(!handShape || !hold.anchor.currentHand(hold.epoch,hold.body,candidate,wrist))return ShapeQuery::Invalid;
            return queryHeldAssemblyPart(world,handShape,wrist,hand,&context).state;
        };
        const auto clearance=[&](const Matrix& candidate){
            const auto parts=collisionAt(candidate).state;
            if(parts!=ShapeQuery::Clear)return parts;
            Matrix wrist;
            return wristContact(candidate,wrist);
        };
        for(unsigned age=1;age<=4 && age<step;++age){
            const auto& saved=hold.receiverSeats[(step-age)%4];
            if(saved.step!=step-age)continue;
            if(heldLength(subtract(heldPosition(frame),heldPosition(saved.pose)))>.15f)break;
            if(clearance(saved.pose)==ShapeQuery::Clear){start=saved.pose;break;}
        }
        const float distance=heldLength(subtract(heldPosition(goal),heldPosition(start)));
        const float angle=heldLength(worldRotationVector(start,goal));
        const float extent=std::max(distance/.012f,angle/.04f);
        if(std::isfinite(extent)){
            // Independent of how far the tracked hand has gone past the wall.
            // Probe at most eight short increments from the physical root.
            const float parts=std::max(1.f,std::ceil(extent));
            Matrix reached=start;
            bool wall=false,dynamic=false;
            for(unsigned n=1;n<=8 && float(n-1)<parts;++n){
                Matrix next;
                if(!heldRigidLerp(start,goal,std::min(1.f,float(n)/parts),next)){dynamic=true;break;}
                const auto hit=clearance(next);
                if(hit==ShapeQuery::Clear){reached=next;continue;}
                if(hit==ShapeQuery::Hit){
                    context.staticOnly=true;
                    wall=newtonMass248 && clearance(next)==ShapeQuery::Hit;
                    context.staticOnly=false;
                }
                dynamic=!wall;
                break;
            }
            const auto clear=(!dynamic && (wall || wasAtWall))?clearance(reached):ShapeQuery::Invalid;
            if(log && privateContactTraceRequested()){
                static unsigned records=0;
                if(records++<900)log("Private receiver boundary: step=%llu phys=%g reached=%g request=%g wall=%d dynamic=%d clear=%u",
                    static_cast<unsigned long long>(step),frame.m[11],reached.m[11],target.m[11],int(wall),int(dynamic),unsigned(clear));
            }
            if(clear==ShapeQuery::Clear &&
               seatNativeHeldAssembly(side,hold.body,hold.epoch,forceStep,reached)){
                hold.receiverAtWall=wall || parts>8.f;
                hold.receiverSeats[step%4]={step,reached};
                Matrix wrist;
                if(hold.anchor.currentHand(hold.epoch,hold.body,reached,wrist))
                    handJoints[side].drive({wrist,{},{}},HandServoMode::Contact);
                hold.servo.resetDerivative();++hold.seatSteps;return true;
            }
        }
    }
    // Record the actual swept contact. Two additional full diagnostic
    // queries on each block edge caused extra main-thread collision work.
    if(out.why==8&&seatWhy[side]!=8){
        if(log&&seatBlockReports++<48){
            // R87: the Newton platform (+0x2138 of the raw world; 1 enables the bounds checks in
            // this file) and the last part query's early return (assemblyInvalidWhy, 0 = none).
            const void* rawWorld=field<void*>(world,0x240);
            log("Held seat blocked: side=%u step=%llu assembly=%d parts=%u state=%u bodies=%u invalidWhy=%u platform=%d shellStage=%u",
                side,static_cast<unsigned long long>(step),assembly,graph.count,unsigned(observed),contacts,observedWhy,
                rawWorld?int(field<unsigned>(const_cast<void*>(rawWorld),0x2138)):-1,unsigned(context.loadingStage));
            // R88k: the bodies of the last blocking query (assembly holds: the last part queried).
            for(unsigned i=0;i<seatBlockerCount[side]&&i<4;++i){
                const auto& b=seatBlockers[side][i];
                log("Held seat blocker: side=%u index=%u name=%s id=%08x/%08x/%08x mass=%g collide=%u character=%u ignored=%u",
                    side,i,b.name[0]?b.name:"-",b.id.words[0],b.id.words[1],b.id.words[2],b.mass,
                    unsigned(b.collide),unsigned(b.character),unsigned(b.ignored));
            }
        }
    }
    seatBlockerCount[side]=0;
    seatWhy[side]=out.why;
    hold.lag[!eligible?2:out.drive==HeldDrive::SeatCandidate?0:1].add(heldLength(subtract(heldPosition(target),heldPosition(in.physical))));
    if(out.resetDerivative)hold.servo.resetDerivative();
    if(out.drive!=HeldDrive::SeatCandidate){
        if(eligible)++hold.coupledSteps;
        // Bounded reason report for assemblies that stay coupled.
        if(eligible&&!in.forcePhysics&&hold.coupledSteps%120==60){
            static unsigned reports=0;
            if(reports<48&&log){++reports;const auto probe=query(target);
                unsigned hands=0;for(unsigned i=0;i<probe.count;++i)if(reinterpret_cast<uintptr_t>(probe.bodies[i])==context.other)++hands;
                // R27: name the obstacle (identity compared only; mass and flags
                // read from this synchronous query's own body).
                void* b=probe.count?probe.bodies[0]:nullptr;void* braw=b?field<void*>(b,0x2b8):nullptr;
                float mass=-1,ix=0,iy=0,iz=0;
                const auto massMatrix=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
                if(braw&&massMatrix)massMatrix(braw,&mass,&ix,&iy,&iz);
                const auto* peerId=gameplayHolds[1-side].body?heldBodies.find(gameplayHolds[1-side].body):nullptr;
                log("Held seat coupled: side=%u assembly=%d contact=%d target=%u bodies=%u otherHand=%u character=%u player=%d otherHeld=%d mass=%g collideCharacter=%d",
                    side,assembly,handContact,unsigned(probe.state),probe.count,hands,b?unsigned(field<uint8_t>(b,0x221)):9u,
                    b&&playerBodies.contains(reinterpret_cast<uintptr_t>(b)),peerId&&reinterpret_cast<uintptr_t>(b)==peerId->wrapper,mass,context.collideCharacter);}
        }
        return false;
    }
    Vec3 velocity{},omega{};
    // R88t (user on 1898, 2026-12-01: "Using the brick on a door or lock took multiple thrusts to break ... Also,
    // sometimes, it phased through the door"; log 19728 v201-208: the trench gate took about 12 thrusts). A plain
    // single-body hold was seated with zero velocity, so Newton saw a resting brick; when the gate blocked the
    // route the force drive restarted it from rest under its 800 N cap and it met the leaf at 1-2 m/s, below the
    // ~2.8 m/s a 25 kg brick needs for WoodenBreakableComponent's energy rule (0.5 m v^2 > 100). The seated body
    // now carries the physical hand's measured motion at its mass centre, as recovered rounds already did, so a
    // contact (and the native impact, damage, sound and noise rules, all unchanged) happens at the real speed.
    // The next step re-seats or drives the body as before; release still uses controller history (throw_release.h).
    const bool carryHandMotion=recoveredRound||(single&&!assembly);
    if(carryHandMotion&&!recoveredRound){
        static const auto centreOfMass=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetCentreOfMass");
        float centre[4]{};
        if(centreOfMass)centreOfMass(reinterpret_cast<void*>(id->raw),centre);
        const Vec3 massCentre=transform(target,{centre[0],centre[1],centre[2]});
        if(!centreOfMass||!handJoints[side].motionAtPoint(massCentre,velocity,omega)||
           !finite(velocity)||!finite(omega)){velocity={};omega={};}
        // brickswing r88t60e (dev 1904): with the hand held at 4.5 m/s through contact the seated brick still met the
        // gate at 3.24 m/s every thrust: the PHYSICAL hand trails the controller at speed, while the seat places the
        // body on the tracked target. The seated body's own motion is its seat path: the mass centre's displacement
        // between consecutive seated steps of this hold over the step (bounded; any gap or first step keeps the hand's).
        auto& path=seatMotion[side];
        if(path.epoch==hold.epoch&&path.ticket==hold.body&&step==path.step+1&&std::isfinite(stepDelta)&&stepDelta>1e-4f){
            const Vec3 moved=scaled(subtract(massCentre,path.centre),1.f/stepDelta);
            if(finite(moved)&&dot(moved,moved)<=10.f*10.f)velocity=moved;
        }
        path={hold.epoch,hold.body,step,massCentre};
    }
    if(recoveredRound){
        // The authored pinch is already staged on a warmed hand. The
        // swept seat holds the two together when clear. Carry the real
        // hand's velocity at the round's mass centre through this step.
        static const auto centreOfMass=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetCentreOfMass");
        float centre[4]{};
        if(centreOfMass)centreOfMass(reinterpret_cast<void*>(id->raw),centre);
        if(!centreOfMass||!handJoints[side].motionAtPoint(transform(target,{centre[0],centre[1],centre[2]}),velocity,omega)){
            hold.route.reset();seatWhy[side]=10;return false;
        }
    }
    if(!(assembly?seatNativeHeldAssembly(side,hold.body,hold.epoch,forceStep,target):
                  seatNativeHeldBody(side,hold.body,hold.epoch,forceStep,target,velocity,omega))){hold.route.reset();seatWhy[side]=10;return false;}
    if(assembly && graph.count==6){
        hold.receiverSeats[step%4]={step,target};hold.receiverAtWall=false;
    }
    if(single && !recoveredRound && !hold.inventoryOrigin && !peer.body && !heldGrips.at(1-side))
        heldPropSeat[side]={hold.epoch,hold.body,step,bodyLeases.at(1-side),target};
    // S26BS: exact seating owns no force-controller derivative history.
    hold.servo.resetDerivative();++hold.seatSteps;
    return true;
}
// A free hand meeting a seated single-body prop can displace both in Newton's
// contact solve. Keep their solved contact, expressed in the attachment's
// frame, when neither participant has any third-party contact. The seat is
// valid only for this accepted outer step and this pair of live bodies.
void finishHeldPropPeerContact(unsigned side,void* world,uint64_t step){
    const auto seat=heldPropSeat[side];
    if(seat.step!=step || !seat.ticket)return;
    heldPropSeat[side]={};
    const auto& hold=gameplayHolds[side];
    const unsigned peer=1-side;
    if(hold.body!=seat.ticket || hold.epoch!=seat.epoch || hold.releasePending ||
       gameplayHolds[peer].body || heldGrips.at(peer) || bodyLeases.at(peer)!=seat.peer ||
       !handJoints[peer].hasContact())return;
    const auto* hand=bodyLeases.find(seat.peer);
    const auto* prop=heldBodies.find(seat.ticket);
    if(!hand||!prop||hand->epoch!=seat.epoch||prop->epoch!=seat.epoch||
       prop->world!=reinterpret_cast<uintptr_t>(world)||hand->world!=prop->world ||
       !worldContains(world,0x20,prop->wrapper)||!worldContains(world,0x20,hand->body))return;
    auto* raw=reinterpret_cast<void*>(prop->raw);
    auto* wrapper=reinterpret_cast<void*>(prop->wrapper);
    auto* palm=reinterpret_cast<void*>(hand->body);
    auto* handRaw=field<void*>(palm,0x2b8);
    if(!raw||!handRaw||bodyData(raw)!=wrapper||bodyData(handRaw)!=palm)return;
    static const auto module=GetModuleHandleW(L"Newton.dll");
    static const auto first=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
    static const auto next=procedure<void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
    static const auto count=procedure<int (*)(const void*)>(module,"NewtonContactJointGetContactCount");
    static const auto a=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody0");
    static const auto b=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody1");
    if(!first||!next||!count||!a||!b)return;
    const auto onlyPeer=[](void* body,void* other){
        bool found=false;unsigned visited=0;
        for(void* joint=first(body);joint;joint=next(body,joint)){
            if(++visited>64)return false;
            if(count(joint)<=0)continue;
            if(!((a(joint)==body && b(joint)==other)||(b(joint)==body && a(joint)==other)))return false;
            found=true;
        }
        return found;
    };
    if(!onlyPeer(raw,handRaw)||!onlyPeer(handRaw,raw))return;
    float native[16]{};getBodyMatrix(raw,native);
    Matrix actual;
    for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j)actual.m[4*i+j]=native[4*j+i];
    if(!rigidifyNearRigid(actual))return;
    const float distance=heldLength(subtract(heldPosition(actual),heldPosition(seat.pose)));
    const float angle=heldLength(worldRotationVector(actual,seat.pose));
    if((distance<.0002f && angle<.0005f) || distance>.015f || angle>.04f)return;
    HandBodyState solved;
    if(!handJoints[peer].snapshot(solved))return;
    const auto shift=multiply(seat.pose,inverseRigid(actual));
    const Matrix moved=multiply(shift,solved.pose);
    const auto worldQuery=reinterpret_cast<NativeWorldCollision>(imageBase+bvr::retail::world_collision);
    const auto clear=[&](void* object,uintptr_t ignore,uintptr_t ignoreHand,const Matrix& pose){
        AssemblyQueryContext context;context.own=ignore;context.other=ignoreHand;
        context.nativePairPolicy=true;context.collideCharacter=field<uint8_t>(object,0x222)!=0;
        auto* shape=field<void*>(object,0x130);
        return shape && queryHeldWorld(worldQuery,world,shape,pose,object,classifyAssemblyObstacle,&context).state==ShapeQuery::Clear;
    };
    const auto* owner=bodyLeases.find(hold.hand);
    if(!owner || !rigidMatrix(moved) || !clear(palm,prop->wrapper,0,moved) ||
       !clear(wrapper,hand->body,owner->body,seat.pose))return;
    using TransformCallback=void (*)(const void*,const float*,int);
    static const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    static const auto put=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    static const auto velocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    static const auto omega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    const auto notify=callback?callback(raw):nullptr;
    if(reinterpret_cast<uintptr_t>(notify)!=imageBase+bvr::retail::physics_transform_callback || !put || !velocity || !omega)return;
    if(!handJoints[peer].correctPose({moved,solved.velocity,solved.omega}))return;
    for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j)native[4*i+j]=seat.pose.m[4*j+i];
    const float zero[4]{};
    put(raw,native);notify(raw,native,0);velocity(raw,zero);omega(raw,zero);
}
// R23b held-item render lag (held_render_shift.h). For ONE render, the parts
// of an exactly seated one-hand hold are drawn moved by the correction that
// puts their derived hand on this render's tracked hand: HPL's own transform
// callback (140744010: writes the body entity's matrix +0x48 and runs the
// Entity3D update 1403639f0, immediately outside a simulation) is given the
// corrected pose. Newton's bodies are never written; the end of the render
// frame restores every entity from its unchanged Newton matrix. The corrected
// pose must pass the same world query as the seat (own hand, other hand and
// own parts ignored), so a shifted item is never drawn inside world geometry.
struct HeldRenderShift {uint64_t epoch=0;uintptr_t world=0,wrapper=0;void* raw=nullptr;};
HeldRenderShift heldRenderShifts[18];unsigned heldRenderShiftCount=0;
struct HeldRenderShared {uint64_t frame=0,epoch=0;uintptr_t owner=0;Matrix correction=identity();bool valid=false;} heldRenderShared;
uint64_t heldRenderFrame=1;
struct HeldRenderShiftStats {uint64_t frames=0,applied=0,restored=0,restoreMismatch=0,blocked=0,limit=0,ineligible=0,noHold=0,graph=0,secondHand=0,secondUnshifted=0,twoHand=0,
    relation=0,aligned=0,handBlocked=0,sweepBlocked=0,balance=0,aligningApplied=0;} heldRenderShiftStats;
// R35 (1395 video, held-item review: during a free grab before the handle grip
// the shotgun and revolver were drawn 15-25 cm off the hand for 5-13 frames
// while the log reported the hold shifted onto the controller): the held render
// shift moves the item's Newton bodies through the transform callback, but a
// skinned item (one SubMesh on bones driven by several bodies) draws its bones
// only after its mesh is invalidated (0x32fb90), which publishScriptGunDisplay
// did only once the authored grip was adopted. Refresh the bone world matrices
// and invalidate the mesh for every shifted (and restored) held owner.
// `measure`: bounded evidence of how far the refresh moved the root bone.
// R36 (shotgunloose on 1405: the drawn j_pump moved 80 mm against the drawn frame bone while a
// loosely held shotgun was swung; user screenshot: the slide beside the barrel). Ghidra: the
// world-only refresh 0x140317e90 sets the node's own update flag (+0xbe) and recomputes it with
// 0x140317d50(node,1), which recurses only into children whose own +0xbe flag is set. After the
// held render shift moved the frame, a clean child bone (j_pump, written as a local by
// refreshHeldShotgunPump after the physics step) kept its old world matrix and was skinned
// there, off the shifted gun by the shift itself. Every node of the tree is refreshed, parents
// first (children list at +0x198: sentinel-headed, child at entry[2], as 0x140317d50 walks it).
static void refreshNodeTree360(void* node,unsigned depth){
    if(!node||depth>32)return;
    reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::node_force_world_refresh)(node);
    auto* head=field<void**>(node,0x198);if(!head)return;
    unsigned guard=0;
    for(auto* entry=static_cast<void**>(*head);entry&&entry!=head&&guard<64;entry=static_cast<void**>(*entry),++guard)
        refreshNodeTree360(entry[2],depth+1);
}
// R36 (shotgunloose on 1410, diagnostic "frameBoneInBodyMm" up to 122 mm: the DRAWN gun-frame bone
// was not on the shifted frame body). A registered gun carrier's bones are placed from its physics
// bodies RELATIVE TO ITS MESH ENTITY (script_bridge: "Translating its mesh ... applies world
// placement a second time to the skinned geometry"); the held render shift moved the bodies' own
// matrices but never the mesh entity, so the skinned gun stayed drawn at its trailing physics pose
// while the hand was drawn on the controller: the gun lerp. For a held gun the mesh entity is
// moved by the same correction for the render (and restored with the bodies).
// r36g: moving the mesh entity left the frame bone 0-35 mm off (its physical bones' world matrices
// are written directly, their locals were stale, so a parent-derived refresh misplaced them). The
// gun's skeleton is shifted at the bone level instead: every node's world is saved, every node's
// local is rewritten from its CURRENT world (parent first), the root's from the corrected world,
// then the tree is refreshed: the whole skeleton moves rigidly by `correction`. The restore writes
// each node's local back so its world is exactly the saved world again.
inline Matrix inverseAffine360(const Matrix& m){
    const float a=m.m[0],b=m.m[1],c=m.m[2],d=m.m[4],e=m.m[5],f=m.m[6],g=m.m[8],h=m.m[9],i=m.m[10];
    const float A=e*i-f*h,B=-(d*i-f*g),C=d*h-e*g,det=a*A+b*B+c*C;
    Matrix r=identity();if(!(std::fabs(det)>1e-12f))return r;
    const float s=1.f/det;
    r.m[0]=A*s;r.m[1]=-(b*i-c*h)*s;r.m[2]=(b*f-c*e)*s;
    r.m[4]=B*s;r.m[5]=(a*i-c*g)*s;r.m[6]=-(a*f-c*d)*s;
    r.m[8]=C*s;r.m[9]=-(a*h-b*g)*s;r.m[10]=(a*e-b*d)*s;
    const Vec3 t{m.m[3],m.m[7],m.m[11]};
    r.m[3]=-(r.m[0]*t.x+r.m[1]*t.y+r.m[2]*t.z);r.m[7]=-(r.m[4]*t.x+r.m[5]*t.y+r.m[6]*t.z);r.m[11]=-(r.m[8]*t.x+r.m[9]*t.y+r.m[10]*t.z);
    return r;
}
static Matrix nodeParentWorld360(void* node){
    void* parent=field<void*>(node,0x178);void* entityParent=field<void*>(node,0x180);
    return parent?field<Matrix>(parent,0x7c):(entityParent?field<Matrix>(entityParent,0x88):identity());
}
struct HeldMeshShift {uint64_t epoch=0;void* owner=nullptr;void* mesh=nullptr;void* root=nullptr;unsigned count=0;void* nodes[96]{};Matrix worlds[96]{};bool active=false;} heldMeshShifts[2];
static void collectNodes360(void* node,HeldMeshShift& s,unsigned depth){
    if(!node||depth>32||s.count>=96)return;
    s.nodes[s.count]=node;s.worlds[s.count]=field<Matrix>(node,0x7c);++s.count;
    auto* head=field<void**>(node,0x198);if(!head)return;
    unsigned guard=0;
    for(auto* entry=static_cast<void**>(*head);entry&&entry!=head&&guard<64;entry=static_cast<void**>(*entry),++guard)
        collectNodes360(entry[2],s,depth+1);
}
static void writeNodeWorlds360(const HeldMeshShift& s,const Matrix* worlds){
    const auto setLocal=reinterpret_cast<void (*)(void*,const Matrix*,bool)>(imageBase+bvr::retail::node_set_matrix);
    const auto refresh=reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::node_force_world_refresh);
    for(unsigned n=0;n<s.count;++n){   // parents precede their children (depth-first collection)
        const Matrix local=multiply(inverseAffine360(nodeParentWorld360(s.nodes[n])),worlds[n]);
        setLocal(s.nodes[n],&local,false);refresh(s.nodes[n]);
    }
}
static bool shiftHeldOwnerMesh360(unsigned side,uint64_t epoch,void* owner,const Matrix& correction){
    if(side>1||!owner||!rigidMatrix(correction))return false;
    auto& s=heldMeshShifts[side];
    if(s.active)return false;   // already shifted this render
    auto* mesh=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::entity_mesh_accessor_thunk)(owner);if(!mesh)return false;
    auto* root=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::mesh_bone_state_root)(mesh);if(!root)return false;
    s=HeldMeshShift{};s.epoch=epoch;s.owner=owner;s.mesh=mesh;s.root=root;
    collectNodes360(root,s,0);
    if(!s.count){s=HeldMeshShift{};return false;}
    s.active=true;
    static Matrix shifted[96];
    for(unsigned n=0;n<s.count;++n)shifted[n]=multiply(correction,s.worlds[n]);
    writeNodeWorlds360(s,shifted);
    reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::mesh_reset_graphics_updated)(mesh);
    // R36 DIAGNOSTIC (r36h: 1411 and 1412 measured identically): bounded trace of the shift.
    static unsigned traces=0;
    if(log&&traces<12){++traces;
        float maxErr=0;for(unsigned n=0;n<s.count;++n){const Matrix now=field<Matrix>(s.nodes[n],0x7c);
            const Vec3 d=subtract(heldPosition(now),heldPosition(shifted[n]));maxErr=std::max(maxErr,std::sqrt(dot(d,d)));}
        const Vec3 move=subtract(heldPosition(shifted[0]),heldPosition(s.worlds[0]));
        log("Held mesh shift: side=%u nodes=%u rootMoveMm=%.1f maxNodeErrMm=%.2f",side,s.count,std::sqrt(dot(move,move))*1000.f,maxErr*1000.f);}
    return true;
}
static void restoreHeldOwnerMeshes360(){
    for(unsigned side=0;side<2;++side){
        auto& s=heldMeshShifts[side];
        if(!s.active)continue;
        // Only the same live owner still held by this side (never a retired pointer).
        const auto& hold=gameplayHolds[side];
        const bool live=hold.body&&!hold.releasePending&&hold.epoch==s.epoch&&liveGameplayOwner(hold)&&
            reinterpret_cast<void*>(hold.semantic.owner)==s.owner&&
            reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::entity_mesh_accessor_thunk)(s.owner)==s.mesh&&
            reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::mesh_bone_state_root)(s.mesh)==s.root;
        if(live){writeNodeWorlds360(s,s.worlds);reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::mesh_reset_graphics_updated)(s.mesh);}
        s=HeldMeshShift{};
    }
}
void refreshHeldOwnerMesh353(void* owner,bool measure){
    if(!owner)return;
    const auto* bytes=static_cast<const unsigned char*>(owner);
    if(bytes[0x610]||!bytes[0x3c9]||!bytes[0x3f8])return;
    auto* mesh=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::entity_mesh_accessor_thunk)(owner);if(!mesh)return;
    auto* root=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::mesh_bone_state_root)(mesh);
    const Matrix before=root?field<Matrix>(root,0x7c):identity();
    if(root)refreshNodeTree360(root,0);
    reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::mesh_reset_graphics_updated)(mesh);
    if(!measure||!root)return;
    const Matrix after=field<Matrix>(root,0x7c);
    const float dx=after.m[3]-before.m[3],dy=after.m[7]-before.m[7],dz=after.m[11]-before.m[11];
    const float moved=std::sqrt(dx*dx+dy*dy+dz*dz)*1000.f;
    static uint64_t since=0;static unsigned frames=0,moving=0,reports=0;static float peak=0;
    const auto now=GetTickCount64();if(!since)since=now;
    if(std::isfinite(moved)){++frames;if(moved>1.f)++moving;peak=std::max(peak,moved);}
    if(now-since>=2000){
        if(log&&reports<60&&moving){++reports;log("Held mesh refresh: frames=%u moved=%u peakMm=%.1f",frames,moving,peak);}
        frames=moving=0;peak=0;since=now;
    }
}
void restoreHeldRenderShiftsImpl() {
    ++heldRenderFrame;heldRenderShared.valid=false;
    if(!heldRenderShiftCount)return;
    const auto* state=scriptLifecycle();
    const auto module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    for(unsigned i=0;i<heldRenderShiftCount;++i){
        const auto& s=heldRenderShifts[i];
        // Only the same live world and epoch; the held identity must still own
        // this exact wrapper/raw pair (never dereference a retired body).
        bool live=state&&state->epoch==s.epoch&&callback&&getBodyMatrix&&!physicsDepth&&!destructionDepth;
        if(live){
            live=false;
            for(unsigned side=0;side<2&&!live;++side){
                const auto& hold=gameplayHolds[side];const auto* id=hold.body?heldBodies.find(hold.body):nullptr;
                if(!id||id->epoch!=s.epoch||id->world!=s.world)continue;
                HeldGraph graph;
                if(!captureNativeHeldGraph(reinterpret_cast<void*>(id->world),reinterpret_cast<void*>(id->wrapper),reinterpret_cast<void*>(id->owner),graph))continue;
                for(unsigned p=0;p<graph.count;++p)live=live||(graph.dynamic[p]==s.wrapper&&field<void*>(reinterpret_cast<void*>(s.wrapper),0x2b8)==s.raw);
            }
        }
        if(!live){++heldRenderShiftStats.restoreMismatch;continue;}
        float m[16]{};getBodyMatrix(s.raw,m);
        callback(s.raw)(s.raw,m,0);
        // The entity matrix is the transposed Newton matrix again.
        const auto* e=reinterpret_cast<const float*>(reinterpret_cast<const unsigned char*>(s.wrapper)+0x48);
        bool same=true;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)same=same&&std::fabs(e[r*4+c]-m[c*4+r])<1e-6f;
        if(same)++heldRenderShiftStats.restored;else ++heldRenderShiftStats.restoreMismatch;
    }
    // R36: a held gun's mesh entity back to its own matrix (see shiftHeldOwnerMesh360).
    if(!physicsDepth&&!destructionDepth)restoreHeldOwnerMeshes360();
    // R35: the restored bodies' skin as well (see refreshHeldOwnerMesh353).
    if(state&&!physicsDepth&&!destructionDepth)for(unsigned side=0;side<2;++side){
        const auto& hold=gameplayHolds[side];
        if(hold.body&&!hold.releasePending&&hold.epoch==state->epoch&&liveGameplayOwner(hold)){
            refreshHeldOwnerMesh353(reinterpret_cast<void*>(hold.semantic.owner),false);
            writeShotgunPumpBoneShifted(hold.world,hold.semantic.entityID,identity());
        }
    }
    heldRenderShiftCount=0;
}
// The side whose hold drives a two-hand item (the other is the revolver support
// or the shotgun fore-end hand). Rendered first, so its correction is ready
// for the other hand on the same item. 2 = no shared item.
// R27: the correction applied to each side's hold in this render, for a hand
// that is on the same item without holding it (the two-hand pump hand follows
// the measured slide; it is not a hold, so it was drawn at its physics pose
// while the gun was moved under it).
struct HeldRenderApplied {uint64_t frame=0,epoch=0,tick=0;Matrix correction=identity();} heldRenderApplied[2];
// R29: the correction the last render applied to this hand's held item (or
// identity when that render drew the physics pose), for code running between
// renders that must measure against the gun AS DRAWN (shotgun pump travel).
struct HeldRenderLast {uint64_t epoch=0,tick=0;Matrix correction=identity();} heldRenderLast[2];
bool privateContactTraceRequested(){
    static const bool enabled=[]{
        wchar_t test[4]{},capture[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1 && test[0]==L'1' &&
               GetEnvironmentVariableW(L"BUNKER_VR_R56_CONTACT_TRACE",capture,4)==1 && capture[0]==L'1';
    }();
    return enabled;
}
bool heldRenderLastCorrection(uint64_t epoch,unsigned side,Matrix& correction){
    correction=identity();
    if(side>1||heldRenderLast[side].epoch!=epoch||GetTickCount64()-heldRenderLast[side].tick>50)return false;
    correction=heldRenderLast[side].correction;return true;
}
bool heldRenderAppliedCorrection(uint64_t epoch,unsigned side,Matrix& correction){
    if(side>1||heldRenderApplied[side].frame!=heldRenderFrame||heldRenderApplied[side].epoch!=epoch)return false;
    correction=heldRenderApplied[side].correction;return true;
}
unsigned heldRenderPrimary(uint64_t epoch){
    for(unsigned side=0;side<2;++side){
        const auto& a=gameplayHolds[side];const auto& b=gameplayHolds[1-side];
        if(a.body&&!a.releasePending&&a.epoch==epoch&&!b.body&&nativePumpGripInput136(epoch,1-side,bodyLeases.at(1-side)))return side;
        if(!a.body||!b.body||a.releasePending||b.releasePending||a.epoch!=epoch||b.epoch!=epoch||a.semantic.owner!=b.semantic.owner)continue;
        if(!a.weaponSupport&&!a.foreEndGrip&&(b.weaponSupport||b.foreEndGrip))return side;
    }
    return 2;
}
// R37 U2 row 3 (user decision 2026-11-16: the support hand FULLY steers the shotgun): while the
// display-only slide grip is Active and the other hand holds that shotgun, the primary hand's
// target is turned about its own root toward the support controller (two_hand_aim.h), in the
// physics (the hand request the gun follows in Henri's grip) and in the drawn gun (the held
// render shift's target). The axis was captured at the grant, so the grant itself turns nothing.
bool pumpAimApplies(unsigned primary,uint64_t epoch){
    const auto& b=pumpBinding136;
    if(primary>1||!b.aimValid||b.aimPrimary!=primary||pumpSide136()!=1-primary||!nativePumpDisplayGrip353()||
       b.grip.phase()!=PumpGripPhase136::Active||b.grip.identity().epoch!=epoch)return false;
    const auto& h=gameplayHolds[primary];
    return h.body&&!h.releasePending&&h.epoch==epoch&&h.semantic.entityID==b.grip.identity().gun;
}
// R37 U2 row 12 (user decision: the off-hand on a held item is a SOMA two-hand hold; the item's
// authored grip belongs to the hand that drives it): the second hand on the same body.
bool heldPassiveImpl(uint64_t epoch,unsigned side){
    if(side>1||physicsDepth||destructionDepth)return false;
    const auto& h=gameplayHolds[side];const auto& p=gameplayHolds[1-side];
    if(!h.body||h.epoch!=epoch||h.releasePending||p.body!=h.body||p.releasePending)return false;
    const auto* id=heldBodies.find(h.body);if(!id)return false;
    return heldGrips.role(side,{id->ticket,id->epoch,id->world,id->owner},HeldPairRelation::Connected)==HeldDriveRole::Passive;
}
// This render's support controller (native_hands publishes it before the primary hand renders).
struct TwoHandAimSupport {uint64_t epoch=0,frame=0;Matrix pose=identity();bool valid=false;} twoHandAimSupport;
struct TwoHandAimStats {uint64_t since=0;unsigned physics=0,physicsRefused=0,render=0,renderRefused=0,renderNoSupport=0,reports=0;} twoHandAimStats;
void setTwoHandAimSupportImpl(uint64_t epoch,const Matrix& pose){twoHandAimSupport={epoch,heldRenderFrame,pose,rigidMatrix(pose)};}
unsigned pumpDisplaySideImpl(){
    return nativePumpDisplayGrip353()&&pumpBinding136.grip.phase()==PumpGripPhase136::Active&&pumpBinding136.aimValid?pumpSide136():2u;
}
bool aimPumpPrimaryTarget(unsigned primary,uint64_t epoch,const Matrix& raw,Matrix& aimed,bool render){
    if(!pumpAimApplies(primary,epoch))return false;
    auto& b=pumpBinding136;auto& st=twoHandAimStats;
    if(render){
        if(twoHandAimSupport.epoch!=epoch||twoHandAimSupport.frame!=heldRenderFrame||!twoHandAimSupport.valid){++st.renderNoSupport;return false;}
    } else {
        const auto now=GetTickCount64();
        if(!b.trackedStamp||now<b.trackedStamp||now-b.trackedStamp>100||!rigidMatrix(b.tracked)){++st.physicsRefused;return false;}
    }
    // Pivot the authored stock in place. Measure steering between the two
    // physical controllers, independently of the hands' different rig offsets.
    Vec3 line;
    const bool ok=nativePumpControllerLine(epoch,primary,line)&&
        twoHandAimTarget(raw,b.aimAxis,heldAdd(heldPosition(raw),line),aimed);
    ++(render?(ok?st.render:st.renderRefused):(ok?st.physics:st.physicsRefused));
    const auto now=GetTickCount64();if(!st.since)st.since=now;
    if(now-st.since>=2000){
        if(log&&st.reports<60){++st.reports;log("Two-hand aim: primary=%u physics=%u refused=%u render=%u refused=%u noSupport=%u in 2 s",
            primary,st.physics,st.physicsRefused,st.render,st.renderRefused,st.renderNoSupport);}
        const unsigned n=st.reports;st=TwoHandAimStats{};st.reports=n;st.since=now;
    }
    return ok;
}
// The support hand's request just changed: re-aim the primary's stored request with it, so
// the next physics step aims at this render's support controller (the primary drives first).
void reaimPumpPrimary(uint64_t epoch){
    const unsigned p=1-pumpSide136();auto& b=pumpBinding136;
    if(p>1||!pumpAimApplies(p,epoch)||!handRequests[p].tracked||handRequests[p].retainedSafe)return;
    const auto now=GetTickCount64();if(!b.primaryRawStamp||now<b.primaryRawStamp||now-b.primaryRawStamp>100)return;
    Matrix aimed;
    if(aimPumpPrimaryTarget(p,epoch,b.primaryRaw,aimed,false)){handRequests[p].target=aimed;handRequests[p].trackedOmegaValid=false;}
}
bool heldRenderHitsFreePeer(uint64_t epoch,unsigned side,void* world,void* item,void* itemRaw,const Matrix& pose,
                            const Matrix* drawnPeer,FingerLinkContact* handContact=nullptr) {
    const unsigned peer=1-side;
    const auto* hand=bodyLeases.find(bodyLeases.at(peer));
    if(!hand||!hand->warmed||hand->epoch!=epoch||hand->world!=reinterpret_cast<uintptr_t>(world)||
       nativeHandToolActive(peer)||excludedHandPair(itemRaw,item,peer)||!worldContains(world,0x20,hand->body))return false;
    HandBodyState physical;
    const bool provided=drawnPeer&&rigidMatrix(*drawnPeer);
    if(!provided&&(!handJoints[peer].snapshot(physical)||!rigidMatrix(physical.pose)))return false;
    const Matrix& handPose=provided?*drawnPeer:physical.pose;
    void* itemShape=field<void*>(item,0x130);
    void* handShape=field<void*>(reinterpret_cast<void*>(hand->body),0x130);
    if(!bounds||!itemShape||!handShape||field<void*>(itemShape,0x68)!=world||field<void*>(handShape,0x68)!=world)return false;
    auto box=[&](void* shape,const Matrix& matrix,float (&minimum)[4],float (&maximum)[4]){
        const void* collision=field<void*>(shape,0x118);
        if(!collision)return false;
        float native[16]{};
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=matrix.m[r*4+c];
        bounds(collision,native,minimum,maximum);
        return finite(Vec3{minimum[0],minimum[1],minimum[2]})&&finite(Vec3{maximum[0],maximum[1],maximum[2]});
    };
    float itemMin[4]{},itemMax[4]{},handMin[4]{},handMax[4]{};
    if(!box(itemShape,pose,itemMin,itemMax)||!box(handShape,handPose,handMin,handMax))return false;
    for(unsigned i=0;i<3;++i)if(itemMin[i]>handMax[i]||handMin[i]>itemMax[i])return false;
    if(handContact){
        *handContact=queryNativeContact(reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision),world,
                                        handShape,handPose,itemShape,pose);
        return handContact->valid&&handContact->hit;
    }
    return queryNativePair(reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision),world,
                           itemShape,pose,handShape,handPose)!=ShapeQuery::Clear;
}
bool applyHeldRenderShiftImpl(uint64_t epoch,unsigned side,uint64_t hand,const Matrix& visual,const Matrix& tracked,Matrix& shifted,
                              const Matrix* previousHand,const Matrix* previousController,const Matrix* drawnPeer) {
    ++heldRenderShiftStats.frames;
    if(log&&heldRenderShiftStats.frames%600==0)
        log("Held render shift: frames=%llu applied=%llu balance=%llu aligningEased=%llu aligned=%llu blocked=%llu sweepBlocked=%llu handBlocked=%llu relation=%llu limit=%llu ineligible=%llu noHold=%llu graph=%llu secondHand=%llu secondUnshifted=%llu twoHand=%llu restored=%llu restoreMismatch=%llu",
            static_cast<unsigned long long>(heldRenderShiftStats.frames),static_cast<unsigned long long>(heldRenderShiftStats.applied),
            static_cast<unsigned long long>(heldRenderShiftStats.balance),static_cast<unsigned long long>(heldRenderShiftStats.aligningApplied),
            static_cast<unsigned long long>(heldRenderShiftStats.aligned),
            static_cast<unsigned long long>(heldRenderShiftStats.blocked),static_cast<unsigned long long>(heldRenderShiftStats.sweepBlocked),
            static_cast<unsigned long long>(heldRenderShiftStats.handBlocked),static_cast<unsigned long long>(heldRenderShiftStats.relation),
            static_cast<unsigned long long>(heldRenderShiftStats.limit),
            static_cast<unsigned long long>(heldRenderShiftStats.ineligible),static_cast<unsigned long long>(heldRenderShiftStats.noHold),static_cast<unsigned long long>(heldRenderShiftStats.graph),
            static_cast<unsigned long long>(heldRenderShiftStats.secondHand),static_cast<unsigned long long>(heldRenderShiftStats.secondUnshifted),static_cast<unsigned long long>(heldRenderShiftStats.twoHand),static_cast<unsigned long long>(heldRenderShiftStats.restored),
            static_cast<unsigned long long>(heldRenderShiftStats.restoreMismatch));
    const auto refuse=[&](uint64_t& counter){++counter;return false;};
    auto& st=heldRenderShiftStats;
    if(side>1||!epoch||physicsDepth||destructionDepth||!getBodyMatrix)return refuse(st.ineligible);
    heldRenderLast[side]={epoch,GetTickCount64(),identity()};   // R29: drawn at the physics pose unless applied below
    const auto& hold=gameplayHolds[side];
    const auto* id=hold.body?heldBodies.find(hold.body):nullptr;
    const auto* lease=bodyLeases.find(hand);
    if(!id||!lease||hold.releasePending||hold.epoch!=epoch||hold.hand!=hand||id->epoch!=epoch||id->world!=hold.world||
       !liveGameplayOwner(hold))return refuse(st.noHold);
    // R37 debug 2d: a body the script places on a lock axis (riding key) is drawn where physics has it.
    if(heldScriptTargetLive(hold))return refuse(st.ineligible);
    // A second hand on an item the driving hand already moved this render
    // keeps its grip on the moved item: the same correction, no new query.
    const auto& peer=gameplayHolds[1-side];
    const bool shared=peer.body&&!peer.releasePending&&peer.epoch==hold.epoch&&peer.semantic.owner==hold.semantic.owner;
    if(shared&&heldRenderShared.valid&&heldRenderShared.frame==heldRenderFrame&&heldRenderShared.epoch==epoch&&heldRenderShared.owner==hold.semantic.owner){
        shifted=multiply(heldRenderShared.correction,visual);++st.secondHand;return rigidMatrix(shifted);
    }
    if(shared&&(hold.weaponSupport||hold.foreEndGrip))return refuse(st.secondUnshifted);
    const unsigned users=heldFlags.users(hold.body,HeldGravity);
    if(users!=(1u<<side)&&!(shared&&users==3u))return refuse(st.ineligible);
    HeldGraph graph;
    if(!captureNativeHeldGraph(reinterpret_cast<void*>(id->world),reinterpret_cast<void*>(id->wrapper),reinterpret_cast<void*>(id->owner),graph)||
       graph.staticAnchors||!graph.count||graph.count>9)return refuse(st.graph);
    const bool single=graph.count==1&&!graph.joints;
    const bool assembly=graph.count>=2&&graph.joints==graph.count-1;
    if(!single&&!assembly)return refuse(st.graph);
    // R27: the target is this render's CONTROLLER pose, so a relation that is
    // legitimately not "hand on the controller" must keep its physics display:
    // a gun still being aligned into the authored grip (the display hand is
    // locked onto the gun, the physical hand up to ~12 cm away), and the
    // finger-balance spin (the palm, not the gun, follows the wrist).
    // A driving hand that keeps its physics display on purpose (or needs no
    // correction) leaves nothing behind: the second hand on the same item
    // shares the identity correction.
    const auto shareIdentity=[&](){
        if(shared){heldRenderShared.frame=heldRenderFrame;heldRenderShared.epoch=epoch;heldRenderShared.owner=hold.semantic.owner;
            heldRenderShared.correction=identity();heldRenderShared.valid=true;}
    };
    if(hold.fingerBalance){shareIdentity();return refuse(st.balance);}
    if(hold.roundRecovery.phase()==RoundRecoveryPhase::Aligning){shareIdentity();return refuse(st.relation);}
    // Recover smoothly from a blocked render-only shift on loose ammunition.
    // Scope the handoff to the same logical hold and consecutive renders.
    struct RoundResume {
        uint64_t epoch=0,body=0,frame=0,hand=0;
        int64_t press=0;
        bool blocked=false;
    };
    static RoundResume roundResume[2];
    auto& resume=roundResume[side];
    const bool loose=single&&hold.roundRecovery.phase()!=RoundRecoveryPhase::Empty;
    const bool continuousRound=loose&&resume.epoch==epoch&&resume.body==hold.body&&resume.hand==hand&&
        resume.press==hold.press&&resume.frame+1==heldRenderFrame;
    if(!continuousRound)
        resume={epoch,hold.body,heldRenderFrame,hand,hold.press};
    resume.frame=heldRenderFrame;
    // R28 (1322 headset log: 28% of held frames refused here, in runs of up to
    // a minute): a gun whose authored-grip alignment has not completed is
    // still a gun in the hand. Its display hand is already locked onto the
    // grip (R18d, Alyx pickup lock, 100 ms); the same 100 ms now carries hand
    // and gun onto the controller. A gun pressed on a table stays put: the
    // corrected pose fails the world query below.
    Matrix eased;
    const Matrix* wanted=&tracked;
    if(hold.weaponRecovery.phase()==RoundRecoveryPhase::Aligning){
        // R36 (brief: once the hand grips the handle the authored pose is used; the user
        // rejects lerps): no 100 ms ease. The gun is drawn in the authored grip on the
        // controller from the render the grip is adopted (t=1).
        const float t=1.f;
        eased=blendRigid(visual,tracked,t);
        if(!rigidMatrix(eased)){shareIdentity();return refuse(st.relation);}
        wanted=&eased;++st.aligningApplied;
    }
    // R37 U2 row 3: the shotgun drawn aimed at this render's support controller.
    Matrix aimedRender;
    if(aimPumpPrimaryTarget(side,epoch,*wanted,aimedRender,true))wanted=&aimedRender;
    Matrix kicked;
    const float recoilAge=hold.revolverShotTime<0 ? -1.f : static_cast<float>(std::chrono::duration<double>(
        std::chrono::steady_clock::now().time_since_epoch()).count()-hold.revolverShotTime);
    const bool recoilVisible=hold.revolverShotTime>=0 && recoilAge>=0 && recoilAge<.16f && readyRevolverHand(side);
    if(recoilVisible){
        kicked=multiply(*wanted,revolverVisualKick(recoilAge,hold.shotForward,hold.shotUp));
        wanted=&kicked;
    }
    Matrix partialTarget;
    const bool partialRoundShift=loose&&resume.blocked&&previousHand&&previousController&&
        resumeHeldRenderPosition(*previousHand,*previousController,*wanted,HeldSettleDisplay::maxStep,partialTarget);
    if(partialRoundShift)wanted=&partialTarget;
    const Matrix& tracked_=*wanted;
    // R29: a plain object in BOTH hands is drawn at the one pose both hands
    // give it (two_hand_target.h), as it is driven, instead of from the first
    // hand alone (which snapped in and out at the 0.30 m limit: chair "steps").
    const Matrix* from=&visual;const Matrix* to=&tracked_;Matrix objectNow,objectWanted;
    if(single&&!shared&&!hold.inventoryOrigin&&hold.roundRecovery.phase()==RoundRecoveryPhase::Empty&&
       hold.weaponRecovery.phase()==RoundRecoveryPhase::Empty){
        // Ordinary props preserve the controller-to-contact offset at pickup
        // (H554). Render the same attachment the physics driver uses. Moving
        // the grip straight to the raw controller instead also rotates every
        // point of a long prop around the grip when the peer touches it.
        float m[16]{};getBodyMatrix(reinterpret_cast<void*>(id->raw),m);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)objectNow.m[r*4+c]=m[c*4+r];
        Vec3 point;
        if(!rigidMatrix(objectNow)||!hold.anchor.target(epoch,hold.body,tracked_,HeldTargetSource::Tracked,objectWanted,point))
            return refuse(st.ineligible);
        from=&objectNow;to=&objectWanted;
    }
    if(shared&&!hold.weaponSupport&&!hold.foreEndGrip&&!peer.weaponSupport&&!peer.foreEndGrip&&peer.body==hold.body&&
       hold.weaponRecovery.phase()==RoundRecoveryPhase::Empty&&peer.weaponRecovery.phase()==RoundRecoveryPhase::Empty&&
       hold.roundRecovery.phase()==RoundRecoveryPhase::Empty&&peer.roundRecovery.phase()==RoundRecoveryPhase::Empty&&
       handRequests[1-side].tracked){
        float m[16]{};getBodyMatrix(reinterpret_cast<void*>(id->raw),m);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)objectNow.m[r*4+c]=m[c*4+r];
        Matrix a,b;Vec3 pa,pb;
        if(rigidMatrix(objectNow)&&hold.anchor.target(hold.epoch,hold.body,tracked_,HeldTargetSource::Tracked,a,pa)&&
           peer.anchor.target(peer.epoch,peer.body,handRequests[1-side].target,HeldTargetSource::Tracked,b,pb)&&
           twoHandObjectTarget(a,pa,b,pb,objectWanted)){from=&objectNow;to=&objectWanted;++st.twoHand;}
    }
    struct RevolverDisplay {uint64_t epoch=0,ticket=0,render=0;uintptr_t part=0;int64_t press=0;Matrix frame{};bool blocked=false;};
    static RevolverDisplay previousDisplay[2];
    const bool heldRevolver=assembly&&readyRevolverHand(side);
    auto& lastGun=previousDisplay[side];
    const bool consecutive=heldRevolver&&lastGun.epoch==epoch&&lastGun.ticket==hold.body&&lastGun.press==hold.press&&
        heldRenderFrame>lastGun.render&&heldRenderFrame-lastGun.render<=(lastGun.blocked?3u:1u)&&
        graph.count&&lastGun.part==graph.dynamic[0];
    Matrix correction;float handDistance=0;
    // R36 (1404 headset log: the shotgun in Henri's grip trailed its controller by 100-170 mm
    // on average and up to 392 mm while the player moved, and on adopting the handle grip it
    // was 284 mm away and turned; every render beyond the default 0.30 m / 1.2 rad drew the gun
    // and the hand at that physics pose: "held items, guns, etc, still lerp when moving around").
    // A hold that far behind because it is moving is still in the hand; one held back by the
    // world fails the hand, sweep and pose queries below, which stay. Limits: 0.60 m, any angle.
    const auto verdict=heldRenderCorrectionVerdict(*from,*to,HeldRenderLimits{.60f,3.2f,.0002f},correction,&handDistance);
    const bool resumeAtPhysical=consecutive&&lastGun.blocked&&
        (verdict==HeldRenderVerdict::Aligned||verdict==HeldRenderVerdict::Beyond);
    const bool traceWall=heldRevolver&&log&&privateContactTraceRequested()&&handDistance>.15f;
    if(traceWall){
        static unsigned lines=0;
        if(lines++<1000)log("Private wall input: frame=%llu verdict=%u adjacent=%d blocked=%d gap=%g prevZ=%g visualZ=%g controllerZ=%g",
            static_cast<unsigned long long>(heldRenderFrame),unsigned(verdict),int(consecutive),int(lastGun.blocked),
            handDistance,lastGun.frame.m[11],visual.m[11],tracked.m[11]);
    }
    if(resumeAtPhysical)correction=identity();
    else if(verdict!=HeldRenderVerdict::Apply){
        if(verdict==HeldRenderVerdict::Aligned){if(!partialRoundShift)resume.blocked=false;shareIdentity();}
        ++(verdict==HeldRenderVerdict::Aligned?st.aligned:verdict==HeldRenderVerdict::Beyond?st.limit:st.ineligible);
        return false;
    }
    const auto module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    if(!callback)return refuse(st.ineligible);
    struct Part {void* wrapper;void* raw;Matrix base,pose;} parts[9];unsigned count=0;
    for(unsigned i=0;i<graph.count&&i<9;++i){
        void* wrapper=reinterpret_cast<void*>(graph.dynamic[i]);void* raw=field<void*>(wrapper,0x2b8);
        if(!raw||bodyData(raw)!=wrapper||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback)return refuse(st.ineligible);
        float m[16]{};getBodyMatrix(raw,m);
        Matrix pose;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=m[c*4+r];
        // The shotgun fore-end is drawn rigid on the frame (WeaponAssembly::pumpCommand).
        Matrix display;
        if(assembly&&heldAssemblyDisplayPose(id->world,raw,display))pose=display;
        if(!rigidMatrix(pose))return refuse(st.ineligible);
        parts[count++]={wrapper,raw,pose,multiply(correction,pose)};
    }
    if(heldRenderShiftCount+count>std::size(heldRenderShifts))return refuse(st.ineligible);
    // A settled gun can trail its tracked target when a wall stops it. Retain
    // the last visible frame for this exact hold to resolve a blocked render.
    // No engine object is read through this history.
    // The seat's own world query at the corrected pose of every part.
    AssemblyQueryContext context;context.graph=assembly?&graph:nullptr;context.frame=assembly?id->wrapper:0;
    context.own=lease->body;context.nativePairPolicy=true;
    context.collideCharacter=field<uint8_t>(reinterpret_cast<void*>(id->wrapper),0x222)!=0;
    if(const auto* other=bodyLeases.find(bodyLeases.at(1-side)))context.other=other->body;
    const auto worldQuery=reinterpret_cast<NativeWorldCollision>(imageBase+bvr::retail::world_collision);
    void* world=reinterpret_cast<void*>(id->world);
    // A contact-resolved free hand can already be resting against this
    // prop's physical body. The static-world check below cannot see the
    // peer hand. Preserve that contact before moving the visible prop.
    if(single&&!loose&&!peer.body&&!hold.inventoryOrigin&&
       heldRenderHitsFreePeer(epoch,side,world,parts[0].wrapper,parts[0].raw,parts[0].pose,drawnPeer)){
        auto& part=parts[0];
        auto touches=[&](const Matrix& pose){
            return heldRenderHitsFreePeer(epoch,side,world,part.wrapper,part.raw,pose,drawnPeer);
        };
        if(touches(part.base))return refuse(st.handBlocked);
        // A fingertip can reject the last millimetre of a correction. Keep
        // the clear portion instead of jumping all the way back to Newton.
        float clear=0,blocked=1;
        Matrix lastClear=part.base;
        for(unsigned sample=0;sample<4;++sample){
            const float fraction=(clear+blocked)*.5f;
            const Matrix pose=blendRigid(part.base,part.pose,fraction);
            if(touches(pose))blocked=fraction;
            else {clear=fraction;lastClear=pose;}
        }
        if(clear==0)return refuse(st.handBlocked);
        part.pose=lastClear;
        correction=multiply(lastClear,inverseRigid(part.base));
    }
    // R36 (user on 1404: held items "still lerp ... the key, the wrench, etc"; "items don't properly
    // anchor nor follow my hand nor body movements"). Before, the corrected pose was refused when the
    // HAND at the controller touched anything, when any of up to 5 points on the path touched anything
    // (dynamic props included), or when the item there touched anything: near a table, a prop or a
    // wall the item and hand fell back to the trailing physics pose. Now: a hold the last physics
    // step SEATED exactly on the hand (its swept path was clear, held_route.h) is drawn on this
    // render's controller without further queries; only a hold the physics is holding back (coupled:
    // blocked path or hand contact) is tested, and then only for static world geometry at the drawn
    // pose, so an item held against a wall or table is still drawn where it stopped.
    const bool seatedNow=hold.route.seated(hold.epoch,hold.body);
    bool retreated=false;
    bool blockedDisplay=false;
    // The physics route's clearance proves the last simulation pose. An
    // extrapolated render of a sprint can already cross the static wall
    // several renders before that route first reports the obstruction.
    if(!seatedNow||heldRevolver||partialRoundShift||loose||recoilVisible){
        context.staticOnly=true;
        // R88t: a single prop the physics is holding back is not drawn through the dynamic body that holds it
        // back (a door or gate leaf); other dynamic props stay ignored here (R36).
        const auto& dynamicBlock=heldDynamicBlockers[side];
        if(!seatedNow&&single&&!assembly&&!loose&&dynamicBlock.epoch==hold.epoch&&dynamicBlock.ticket==hold.body&&dynamicBlock.count)
            context.dynamicBlockers=&dynamicBlock;
        // Inventory retrieval and floor recovery produce the same shell shape.
        // Filter dynamic bodies before the static-world render check on either
        // route. The later Newton step still resolves shell/receiver contact.
        const bool inventoryShell=single && hold.inventoryOrigin && hold.inventoryTool==HandTool::ShotgunRound;
        const bool shellRender=inventoryShell || (loose && hold.roundRecovery.binding().kind==1);
        context.firstHit=assembly||shellRender;
        if(consecutive&&lastGun.blocked){
            // The far side of a thin wall can be clear while the route to it
            // is still blocked. Advance the whole assembly from the last
            // drawn frame before considering the destination free again.
            const Matrix goal=parts[0].pose;
            const Matrix baseInverse=inverseRigid(parts[0].base);
            const float distance=heldLength(subtract(heldPosition(goal),heldPosition(lastGun.frame)));
            const float rotation=heldLength(worldRotationVector(lastGun.frame,goal));
            const unsigned steps=std::max(1u,static_cast<unsigned>(std::ceil(std::max(distance/.015f,rotation/.05f))));
            Matrix reached=lastGun.frame;
            unsigned advanced=0;
            for(unsigned s=1;s<=std::min(steps,12u);++s){
                const Matrix candidate=blendRigid(lastGun.frame,goal,float(s)/steps);
                const Matrix shift=multiply(candidate,baseInverse);
                bool clear=true;
                for(unsigned p=0;p<count&&clear;++p){
                    void* shape=field<void*>(parts[p].wrapper,0x130);
                    if(!shape){clear=false;break;}
                    const auto hit=queryHeldAssemblyPart(world,shape,multiply(shift,parts[p].base),parts[p].wrapper,&context);
                    clear=hit.state==ShapeQuery::Clear;
                }
                if(!clear)break;
                advanced=s;reached=candidate;
            }
            if(advanced<steps){
                blockedDisplay=true;
                correction=multiply(reached,baseInverse);
                for(unsigned p=0;p<count;++p)parts[p].pose=multiply(correction,parts[p].base);
            }
            if(traceWall){
                static unsigned lines=0;
                if(lines++<700)log("Private wall sweep: frame=%llu advanced=%u steps=%u previousZ=%g baseZ=%g goalZ=%g reachedZ=%g",
                    static_cast<unsigned long long>(heldRenderFrame),advanced,steps,lastGun.frame.m[11],parts[0].base.m[11],goal.m[11],reached.m[11]);
            }
        }
        for(unsigned i=0;i<count;++i){
            void* shape=field<void*>(parts[i].wrapper,0x130);
            if(!shape)return refuse(st.ineligible);
            const auto checkPose=[&](const Matrix& pose){
                if(assembly||shellRender)return queryHeldAssemblyPart(world,shape,pose,parts[i].wrapper,&context);
                return queryHeldWorld(worldQuery,world,shape,pose,parts[i].wrapper,classifyAssemblyObstacle,&context);
            };
            if(shellRender && heldShotgunShellVerify()){
                // Private regression: compare at fresh poses, including a real static
                // surface below the held item, without moving the item or the hand.
                static bool tested[2]{};
                const unsigned route=inventoryShell?0:1;
                if(!tested[route]){
                    tested[route]=true;
                    unsigned clear=0,blocked=0,different=0,invalid=0;
                    for(unsigned sample=0;sample<=100 && !(clear && blocked);++sample){
                        Matrix samplePose=parts[i].pose;
                        samplePose.m[7]-=.02f*sample;
                        const auto expected=queryHeldWorld(worldQuery,world,shape,samplePose,parts[i].wrapper,classifyAssemblyObstacle,&context);
                        const auto observed=checkPose(samplePose);
                        if(expected.state==ShapeQuery::Invalid || observed.state==ShapeQuery::Invalid){++invalid;continue;}
                        if(expected.state!=observed.state){++different;continue;}
                        if(observed.state==ShapeQuery::Clear)++clear;
                        else ++blocked;
                    }
                    if(log)log("Shell render clearance comparison: inventory=%d clear=%u blocked=%u different=%u invalid=%u",
                               int(inventoryShell),clear,blocked,different,invalid);
                }
            }
            const auto contact=checkPose(parts[i].pose);
            if(contact.state!=ShapeQuery::Clear){
                blockedDisplay=true;
                if(loose)resume.blocked=true;
                ++heldRenderShiftStats.blocked;
                static unsigned reports=0;
                if(log&&reports<40&&contact.count){
                    ++reports;void* b=contact.bodies[0];void* raw=b?field<void*>(b,0x2b8):nullptr;
                    float mass=-1,ix=0,iy=0,iz=0,m[16]{};
                    const auto massMatrix=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
                    if(raw&&massMatrix)massMatrix(raw,&mass,&ix,&iy,&iz);
                    if(raw)getBodyMatrix(raw,m);
                    log("Held render shift blocked: side=%u part=%u/%u state=%u bodies=%u mass=%g at=(%g,%g,%g) part=(%g,%g,%g) gapMm=%.1f",
                        side,i,count,unsigned(contact.state),contact.count,mass,m[12],m[13],m[14],parts[i].pose.m[3],parts[i].pose.m[7],parts[i].pose.m[11],handDistance*1000.f);
                }
                if(heldRevolver&&contact.state==ShapeQuery::Hit){
                    // Preserve travel along the wall. Rotation still has to
                    // clear the wall with the entire gun at its current articulation.
                    const auto& root=parts[0];
                    auto fits=[&](const Matrix& frame,Matrix& move){
                        const Vec3 offset{frame.m[3]-root.base.m[3],frame.m[7]-root.base.m[7],frame.m[11]-root.base.m[11]};
                        if(dot(offset,offset)>.60f*.60f)return false;
                        move=multiply(frame,inverseRigid(root.base));
                        for(unsigned k=0;k<count;++k){
                            void* partShape=field<void*>(parts[k].wrapper,0x130);
                            if(!partShape||queryHeldAssemblyPart(world,partShape,multiply(move,parts[k].base),
                                parts[k].wrapper,&context).state!=ShapeQuery::Clear)return false;
                        }
                        return true;
                    };
                    Matrix slide=root.pose,move;
                    Vec3 normal=contact.push;
                    bool clear=false;
                    if(consecutive&&unit(normal)){
                        const Vec3 advance{slide.m[3]-lastGun.frame.m[3],slide.m[7]-lastGun.frame.m[7],slide.m[11]-lastGun.frame.m[11]};
                        const Vec3 inward=scaled(normal,dot(advance,normal));
                        slide.m[3]-=inward.x;slide.m[7]-=inward.y;slide.m[11]-=inward.z;
                        clear=fits(slide,move);
                    }
                    if(!clear&&consecutive)clear=fits(lastGun.frame,move);
                    if(!clear&&fits(root.base,move)){
                        // Keep the clear part of the render correction. The
                        // previous render may have different articulation or
                        // the attachment may just have become valid.
                        float low=0,high=1;
                        for(unsigned sample=0;sample<5;++sample){
                            const float mid=(low+high)*.5f;
                            Matrix attempt;
                            if(fits(blendRigid(root.base,root.pose,mid),attempt)){
                                low=mid;move=attempt;
                            }else high=mid;
                        }
                        clear=true;
                    }
                    if(clear){
                        correction=move;
                        for(unsigned k=0;k<count;++k)parts[k].pose=multiply(move,parts[k].base);
                        break;
                    }
                }
                if(!continuousRound||!previousHand||!previousController||contact.state!=ShapeQuery::Hit||
                   !rigidMatrix(*previousController))return false;
                // Keep real controller movement outside the return-step bound.
                const Matrix carried=multiply(multiply(tracked,inverseRigid(*previousController)),*previousHand);
                Matrix retreat,revised;
                if(!retreatHeldRenderPosition(carried,visual,HeldSettleDisplay::maxStep,retreat)||
                   !heldRenderCorrection(visual,retreat,HeldRenderLimits{.60f,3.2f,.0002f},revised))return false;
                const Matrix pose=multiply(revised,parts[i].base);
                if(checkPose(pose).state!=ShapeQuery::Clear)
                    return false;
                // One collision-checked recovery sample for the already
                // visible loose hold. The world can always veto the retreat.
                parts[i].pose=pose;
                correction=revised;
                retreated=true;
                static unsigned retreats=0;
                if(log&&retreats++<32)log("Held loose ammunition render retreat: side=%u",side);
            }
        }
    }
    if(!partialRoundShift&&!retreated)resume.blocked=false;
    if(assembly&&count==9){   // R88u: bounded two-hand shotgun render trace (weapon_carrier_assembly.inc)
        void* raws[9];Matrix drawnPoses[9];
        for(unsigned i=0;i<count;++i){raws[i]=parts[i].raw;drawnPoses[i]=parts[i].pose;}
        traceShotgunTwoHandRender353(id->world,count,raws,drawnPoses);
    }
    for(unsigned i=0;i<count;++i){
        float m[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m[c*4+r]=parts[i].pose.m[r*4+c];
        callback(parts[i].raw)(parts[i].raw,m,0);
        heldRenderShifts[heldRenderShiftCount++]={epoch,id->world,reinterpret_cast<uintptr_t>(parts[i].wrapper),parts[i].raw};
    }
    ++heldRenderShiftStats.applied;
    {const bool meshShifted=assembly&&shiftHeldOwnerMesh360(side,epoch,reinterpret_cast<void*>(hold.semantic.owner),correction);   // R36: the skinned gun with it
     static unsigned calls=0;if(log&&calls<8){++calls;log("Held mesh shift call: side=%u assembly=%d single=%d parts=%u shifted=%d",side,int(assembly),int(single),count,int(meshShifted));}}
    refreshHeldOwnerMesh353(reinterpret_cast<void*>(hold.semantic.owner),true);
    // R36: the shotgun slide bone drawn with the shifted gun (see writeShotgunPumpBoneShifted).
    if(assembly)writeShotgunPumpBoneShifted(id->world,hold.semantic.entityID,correction);
    if(heldRevolver){
        lastGun={epoch,hold.body,heldRenderFrame,reinterpret_cast<uintptr_t>(parts[0].wrapper),hold.press,parts[0].pose,blockedDisplay};
        // The stereo pose may meet the wall a render before the Newton grip.
        // Ask the next fixed step to sweep; it rechecks the actual geometry.
        if(blockedDisplay)renderedWallContact[side]={epoch,hold.body,handPhysicsSteps[side],hold.press};
    }
    if(traceWall){
        static unsigned lines=0;
        if(lines++<1000)log("Private wall output: frame=%llu blocked=%d baseZ=%g resultZ=%g",static_cast<unsigned long long>(heldRenderFrame),
            int(blockedDisplay),parts[0].base.m[11],parts[0].pose.m[11]);
    }
    heldRenderApplied[side].frame=heldRenderFrame;heldRenderApplied[side].epoch=epoch;heldRenderApplied[side].correction=correction;
    heldRenderLast[side]={epoch,GetTickCount64(),correction};
    if(shared){heldRenderShared.frame=heldRenderFrame;heldRenderShared.epoch=epoch;heldRenderShared.owner=hold.semantic.owner;heldRenderShared.correction=correction;heldRenderShared.valid=true;}
    shifted=multiply(correction,visual);
    if(!rigidMatrix(shifted))return false;
    return true;
}
bool driveNativeHeldPoint(unsigned side,uint64_t ticket,uint64_t epoch,uint64_t step,
                          Vec3 localAnchor,Vec3 desired,Vec3 handVelocity,HeldPointOutput& result,float dt=1.f/60.f) {
    result={};HeldGraph graph;
    if(!finite(localAnchor)||!finite(desired)||!finite(handVelocity))return false;
    const bool pivot=side<2&&gameplayHolds[side].fingerBalance&&gameplayHolds[side].body==ticket;
    const auto* id=validateNativeHeldDrive(side,ticket,epoch,step,pivot?HeldDriveRole::Full:HeldDriveRole::Point,graph);
    if(!id)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto matrix=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
    const auto velocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto omega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto centre=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    if(!matrix||!velocity||!omega||!centre)return false;
    void* raw=reinterpret_cast<void*>(id->raw);
    float values[16]{},v[4]{},w[4]{},com[4]{};
    matrix(raw,values);velocity(raw,v);omega(raw,w);centre(raw,com);
    Matrix physical;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)physical.m[r*4+c]=values[c*4+r];
    const Vec3 localCOM{com[0],com[1],com[2]},linear{v[0],v[1],v[2]},angular{w[0],w[1],w[2]};
    if(!rigidMatrix(physical)||!finite(localCOM)||!finite(linear)||!finite(angular))return false;
    const auto current=transform(physical,localAnchor);
    // H20/HQ: the matrix origin is not necessarily the centre of mass.
    const auto pointVelocity=heldAdd(linear,cross(angular,subtract(current,transform(physical,localCOM))));
    HeldPointOutput output;
    Vec3 application=current;
    // R12 #4 (pump hard to use, still displaced despite the brace; user:
    // "use an animated bone"): the fore-end is placed EXACTLY on its authored
    // rail at the hand's projected travel, kinematically, instead of being
    // pushed by impulses. The slider joint then has no error to resolve, the
    // fore-end cannot leave the rail, and the native pump state reads the
    // same body position as before. Velocity = frame velocity at the part plus
    // the rail speed, so release and native detection see real motion.
    bool railPlaced=false;Matrix railPose;const void* railFrame=nullptr;Vec3 railVelocity{},railOmega{};
    if(gameplayHolds[side].foreEndGrip&&!pivot){
        Vec3 axis;float position=0,length=0;
        if(!heldPumpRail(id->world,gameplayHolds[side].semantic.entityID,raw,axis,position,length))return false;
        const float request=position+dot(subtract(desired,current),axis);
        const float wanted=std::clamp(request,0.f,length);
        if(length==0.f){output.position=current;output.yielded=true;}
        else if(heldPumpRailPose(id->world,gameplayHolds[side].semantic.entityID,raw,wanted,railPose,railFrame)&&railFrame){
            float fvv[4]{},fww[4]{},fm[16]{};
            velocity(railFrame,fvv);omega(railFrame,fww);matrix(railFrame,fm);
            const Vec3 fv{fvv[0],fvv[1],fvv[2]},fw{fww[0],fww[1],fww[2]},fp{fm[12],fm[13],fm[14]};
            const float rate=dt>.0005f?(wanted-position)/dt:0.f;
            railVelocity=heldAdd(heldAdd(fv,cross(fw,subtract(heldPosition(railPose),fp))),heldScale(axis,rate));
            railOmega=fw;
            railPlaced=finite(railVelocity)&&finite(railOmega)&&rigidMatrix(railPose);
            output.position=transform(railPose,localAnchor);output.yielded=true;
        }
        if(!railPlaced&&length>0.f){
            const float travel=wanted-position;
            if(!heldSecondaryPoint(current,heldAdd(current,heldScale(axis,travel)),
                heldScale(axis,dot(handVelocity,axis)),heldScale(axis,dot(pointVelocity,axis)),angular,output,dt))return false;
        }
        application=transform(physical,localCOM);
    }else if(!heldSecondaryPoint(current,desired,handVelocity,pointVelocity,angular,output,dt))return false;
    const auto writer=static_cast<uint8_t>(1u<<side);
    if(!heldForceAuthority.commit(ticket,epoch,step,side,writer)||
       !heldForceWindow.commit(id->world,id->wrapper))return false;
    if(railPlaced){
        using Transform=void (*)(const void*,const float*,int);
        const auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
        const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
        const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
        const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
        if(callback&&setMatrix&&setVelocity&&setOmega&&reinterpret_cast<uintptr_t>(callback(raw))==imageBase+bvr::retail::physics_transform_callback){
            float m[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m[c*4+r]=railPose.m[r*4+c];
            const float v[4]{railVelocity.x,railVelocity.y,railVelocity.z,0},w[4]{railOmega.x,railOmega.y,railOmega.z,0};
            setMatrix(raw,m);callback(raw)(raw,m,0);setVelocity(raw,v);setOmega(raw,w);
        }
        result=output;return true;
    }
    // Even a safety yield consumes this outer-step opportunity. No second
    // call may turn it into another motor before Newton advances the world.
    if(!output.yielded) {
        const float delta[4]{output.deltaVelocity.x,output.deltaVelocity.y,output.deltaVelocity.z,0};
        const float point[4]{application.x,application.y,application.z,0};
        // HPL +0x743a30 forwards raw body, delta-V and world point unchanged
        // to NewtonBodyAddImpulse. No SetMatrix/SetOmega or AddTorque here.
        reinterpret_cast<void (*)(void*,const float*,const float*)>(imageBase+bvr::retail::body_add_impulse_at_position)(
            reinterpret_cast<void*>(id->wrapper),delta,point);
    }
    result=output;return true;
}
bool releaseGameplayHold(unsigned side,const char* caller,unsigned line,uint64_t retiringHand) {
    if(side>=2||physicsDepth||destructionDepth)return false;
    auto& hold=gameplayHolds[side];
    if(!hold.body)return true;
    // R24: also in release logging for gun and zone-support holds (user 1269:
    // "the revolver authored pose keeps breaking"; zone support hold lost in r24f).
    if(privateInputTiming143()||hold.supportZone||hold.weaponRecovery.phase()!=RoundRecoveryPhase::Empty){
        static unsigned reports682=0;
        if(log&&reports682++<24)log("Hold release caller682: side=%u file=%s line=%u phase=%u pending=%d support=%d zone=%d",side,
            caller?caller:"unknown",line,unsigned(hold.weaponRecovery.phase()),hold.releasePending,hold.weaponSupport,hold.supportZone);
    }
    traceFineHold119("release-entry221",side,hold.body);
    // R37 U2 row 4: every hold release with its caller (bounded; the inactive-step case also
    // logs "Held release reason" with the failing term).
    {static unsigned reports=0;
     if(log&&reports<96){++reports;
        log("Held release: side=%u line=%u shared=%d support=%d foreEnd=%d inventory=%d weaponPhase=%u",side,line,
            int(gameplayHolds[1-side].body==hold.body),int(hold.weaponSupport),int(hold.foreEndGrip),int(hold.inventoryOrigin),unsigned(hold.weaponRecovery.phase()));}}
    // R37 U3 row 19 (1421: two 0.25 s left-hand holds of a floor shell never reached Henri's pinch;
    // the log did not name the item or why the hold ended): a loose round's hold end, bounded.
    if(hold.roundRecovery.phase()!=RoundRecoveryPhase::Empty||hold.inventoryTool==HandTool::RevolverRound||hold.inventoryTool==HandTool::ShotgunRound){
        static unsigned reports=0;
        if(log&&reports<48){++reports;const auto now=GetTickCount64();const auto start=hold.roundRecovery.startedAt();
            log("Loose round hold end: side=%u kind=%u phase=%u ms=%llu tool=%u distMm=%.1f angle=%.3f slip=%.3f omega=%.2f caller=%u body=%llu",
                side,hold.roundRecovery.binding().kind,unsigned(hold.roundRecovery.phase()),
                static_cast<unsigned long long>(start&&now>=start?now-start:0),unsigned(hold.inventoryTool),
                hold.roundRecovery.lastDistance()*1000.f,hold.roundRecovery.lastRotation(),hold.roundRecovery.lastLinear(),
                hold.roundRecovery.lastAngular(),line,static_cast<unsigned long long>(hold.body));}
    }
    hold.releasePending=true;
    // R88i audit: a release that will be refused at its flag restoration has no other effect.
    if(!heldFlagReleaseValid(side))return false;
    // R28 (r28c read set: a seated dog tag did not come to rest after release):
    // a reseated item sits INSIDE the hand's shape (its grab box is far larger
    // than the plate in the pinch). Released, it stays out of collision with
    // THIS hand until the hand's shape has left it (maintainReleasedHandExclusion).
    if(hold.reseated){
        hold.reseated=false;
        const auto* releasedBody=heldBodies.find(hold.body);
        if(releasedBody&&releasedBody->wrapper)setScriptHandReleased(side,releasedBody->wrapper);
    }
    const bool authoredWeapon=hold.weaponRecovery.phase()==RoundRecoveryPhase::Ready;
    const bool ammunition=hold.inventoryTool==HandTool::RevolverRound||hold.inventoryTool==HandTool::ShotgunRound;
    // A retiring hand is destroyed on this same owner-thread call, before the next Newton step.
    const bool departing=retiringHand && retiringHand==hold.hand;
    bool separated=false;{PrivateReleaseTiming536 timing("separate");
        separated=!departing&&(hold.foreEndGrip||authoredWeapon||ammunition)&&separateReleasedWeaponHand(side);}
    if(hold.foreEndGrip){
        if(!departing && !separated)beginSlideWithdrawal(side);
        lockReleasedForeEnd(hold.world,hold.semantic.entityID);
    }
    const auto world=hold.world;
    {PrivateReleaseTiming536 timing("release-flags");if(!replaceNativeHeldFlags(side,nullptr,0))return false;}
    const bool committed=hold.acquisitionCommitted;
    const auto epoch=hold.epoch,hand=hold.hand,input=hold.inputEpoch;
    const auto owner=hold.semantic.owner;
    const auto identity=hold.semantic.entityID;
    const auto press=hold.press;
    if(hold.seatSteps||hold.coupledSteps||hold.lag[2].steps){
        static unsigned seatReports=0;
        const auto mm=[&](unsigned i){return hold.lag[i].steps?1000.*hold.lag[i].sum/double(hold.lag[i].steps):0.;};
        if(seatReports++<64)log("Held seat route: side=%u seated=%llu coupled=%llu servoOnly=%llu lagMm seat=%.1f/%.1f coupled=%.1f/%.1f servo=%.1f/%.1f",side,
            static_cast<unsigned long long>(hold.seatSteps),static_cast<unsigned long long>(hold.coupledSteps),
            static_cast<unsigned long long>(hold.lag[2].steps),mm(0),hold.lag[0].max*1000.,mm(1),hold.lag[1].max*1000.,mm(2),hold.lag[2].max*1000.);
    }
    hold={};
    grabOwners.released(side);
    // R29 (user: "if I let go of grip in the original hand that was gripping it,
    // it should snap to my other hand with its authored pose"). A revolver
    // support hand that survives its primary becomes the gun's primary: its
    // support adoption is cleared and the authored handle grip is adopted by the
    // ordinary rule on the following steps, wherever the hand holds the gun.
    {
        auto& peer=gameplayHolds[1-side];
        // R30 (handoversupport on 1351/1352, CONFIRMED): clearing the support hold's
        // recovery binding here (R29) ended the hold within two steps (its grip
        // continuity and its hand tool both come from that binding), so the gun fell
        // from both hands. The adopted support grip is kept: R24's design, the
        // surviving authored anchor drives the gun from this hand alone, in Henri's
        // support pose (weapon_carrier_assembly "A fully adopted support grip
        // survives primary release"). Adopting the handle (trigger) grip in that hand
        // afterwards is NOT done yet (see R29-failure-map R30).
        if(authoredWeapon&&peer.body&&peer.semantic.owner==owner&&peer.epoch==epoch&&peer.world==world&&
           !peer.releasePending&&peer.weaponSupport){
            peer.promotedToPrimary=true;   // R31: the presenter stages the handle grip (restageNativeWeaponHandle)
            static unsigned reports=0;
            if(log&&reports++<24)log("Weapon primary released: side=%u support side=%u keeps the gun in its authored support grip",side,1-side);
        }
    }
    if(committed)recordNativeWeaponDetachment(side,epoch,world,owner,identity,hand,input,press);
    {PrivateReleaseTiming536 timing("release-invalidate");invalidateContacts(field<void*>(reinterpret_cast<void*>(world),0x240));}
    return true;
}
// SOMA H31 release (s26n.c:20166-20171): a normal release (the grip opened)
// of a loose body by its LAST holder gets the measured release velocity
// (throw_release.h, H28 caps 7.5 m/s / 24 rad/s). A jointed body (Newton
// bilateral joint; contacts are excluded by NewtonBodyGetFirstJoint), a body
// the other hand still holds, guns, gun parts and loose rounds (their own
// separation/recovery contracts) keep their native release motion.
struct ReleaseStamp {uintptr_t raw=0,wrapper=0;Vec3 velocity{},omega{};bool valid=false;};
// R22 Alyx two-handed throw (server.dll 180d507a0, vr_two_handed_throw_interval
// = 0.3 s): when both hands hold the same object, the first release records
// its throw velocity; a second release within 0.3 s throws with the average
// of the two (linear only, as Alyx).
// R88i audit (Lifecycle, "stale twoHandRelease pointer"): keyed by the held-body ticket
// (HeldBodyLifetimes: monotonic, never reused), not the Newton body address, which a body
// destroyed and replaced inside the 0.3 s window (or a new world) can reuse.
struct TwoHandRelease {uint64_t ticket=0;Vec3 velocity{};uint64_t until=0;} twoHandRelease;
bool prepareReleaseStamp(unsigned side,const GameplayHold& hold,ReleaseStamp& stamp) {
    stamp={};
    const bool shared=side<2&&gameplayHolds[1-side].body==hold.body;
    if(side>=2||!hold.body||hold.inventoryOrigin||hold.foreEndGrip||hold.weaponSupport||
       hold.inventoryTool==HandTool::RevolverRound||hold.inventoryTool==HandTool::ShotgunRound||
       hold.weaponRecovery.phase()!=RoundRecoveryPhase::Empty||hold.roundRecovery.phase()!=RoundRecoveryPhase::Empty)return false;
    const auto* id=heldBodies.find(hold.body);
    if(!id||!id->raw||!getBodyMatrix)return false;
    static const auto module=GetModuleHandleW(L"Newton.dll");
    static const auto firstJoint=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstJoint");
    static const auto centre=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    if(!firstJoint||!centre)return false;
    auto* raw=reinterpret_cast<void*>(id->raw);
    if(firstJoint(raw))return false;
    float values[16]{},com[4]{};getBodyMatrix(raw,values);centre(raw,com);
    // Newton matrices are column-major; the velocity applies at the mass centre.
    const Vec3 point{values[0]*com[0]+values[4]*com[1]+values[8]*com[2]+values[12],
        values[1]*com[0]+values[5]*com[1]+values[9]*com[2]+values[13],
        values[2]*com[0]+values[6]*com[1]+values[10]*com[2]+values[14]};
    // R37 U2 L4 (1421: the two-hand chair trailed its hands by up to 1 m, "Held seat blocked",
    // and was released at 5.2 m/s, the hand's speed x1.6): a held body that is not where its
    // hand holds it (more than 15 cm behind the hand's grip point) is not being moved by that
    // hand, so the hand's throw is not given to it; it keeps its own physics motion.
    if(!shared){
        Matrix object;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
        Vec3 heldAt{},handAt{};Matrix unused;
        if(rigidMatrix(object)&&hold.anchor.currentPoint(hold.epoch,hold.body,object,heldAt)&&
           hold.anchor.target(hold.epoch,hold.body,handRequests[side].target,HeldTargetSource::Tracked,unused,handAt)){
            const Vec3 d=subtract(heldAt,handAt);const float gap=std::sqrt(dot(d,d));
            if(std::isfinite(gap)&&gap>.15f){
                static unsigned trailReports=0;
                if(log&&trailReports++<24)log("Physical release velocity skipped: side=%u gapMm=%.0f (held body trailing its hand; keeps its own motion)",side,gap*1000.f);
                twoHandRelease={};return false;
            }
        }
    }
    ThrowReport report;
    if(!finite(point)||!physicalReleaseMotion(hold.epoch,side,point,stamp.velocity,stamp.omega,&report)){
        if(shared)twoHandRelease={};
        return false;
    }
    const auto now=GetTickCount64();
    if(shared){
        // The other hand keeps the object: nothing is applied now.
        twoHandRelease={hold.body,stamp.velocity,now+300};stamp={};return false;
    }
    bool averaged=false;
    if(twoHandRelease.ticket==hold.body&&now<=twoHandRelease.until){
        stamp.velocity={(stamp.velocity.x+twoHandRelease.velocity.x)*.5f,(stamp.velocity.y+twoHandRelease.velocity.y)*.5f,
                        (stamp.velocity.z+twoHandRelease.velocity.z)*.5f};
        averaged=true;
    }
    twoHandRelease={};
    stamp.raw=id->raw;stamp.wrapper=id->wrapper;stamp.valid=true;
    static unsigned reports=0;
    if(reports<48){
        ++reports;
        log("Physical release velocity: side=%u speed=%.3f omega=%.3f runtime=%d finiteDifference=%d fd=%.3f handSpeed=%.3f twoHandAverage=%d (Alyx x1.6)",side,
            std::sqrt(stamp.velocity.x*stamp.velocity.x+stamp.velocity.y*stamp.velocity.y+stamp.velocity.z*stamp.velocity.z),
            std::sqrt(stamp.omega.x*stamp.omega.x+stamp.omega.y*stamp.omega.y+stamp.omega.z*stamp.omega.z),
            report.runtimeLinear,report.finiteDifference,report.finiteSpeed,report.before,averaged);
    }
    return true;
}
void applyReleaseStamp(const ReleaseStamp& stamp) {
    if(!stamp.valid||!stamp.raw||physicsDepth||destructionDepth)return;
    static const auto module=GetModuleHandleW(L"Newton.dll");
    static const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    static const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!setVelocity||!setOmega)return;
    const float v[4]{stamp.velocity.x,stamp.velocity.y,stamp.velocity.z,0},w[4]{stamp.omega.x,stamp.omega.y,stamp.omega.z,0};
    setVelocity(reinterpret_cast<void*>(stamp.raw),v);setOmega(reinterpret_cast<void*>(stamp.raw),w);
}
// User decision 2026-11-28 ("Count as throw", throw_release.h): a physical
// release whose applied velocity reaches the slowest native throw marks the
// body thrown by the player, once, as native Interact_Grab does for every
// grabbed prop (PlayerState_Interact_Grab.hps Update/OnLeaveState). The stamp
// already excludes authored gun grips, gun parts, loose rounds, inventory items
// (their own script routes), jointed and trailing bodies; the caller excludes
// the physical guns held anywhere (physicalWeaponOwnerKind). Only the flag byte is
// written (iPhysicsBody::SetThrownByPlayer, +0x2b1 in both retail images);
// velocity, collision and sound are untouched. The engine clears it after the
// body's next contact, as for a native throw.
// R88l (finding 1): the one validated flag write (iPhysicsBody::SetThrownByPlayer, +0x2b1, wrapper<->raw
// cross-checked through Newton user data and +0x2b8, the same offsets in the Steam and Epic images). The
// caller guarantees the body is live (a current-epoch, current-world heldBodies record or a valid stamp).
bool writeThrownByPlayerFlag(uintptr_t raw,uintptr_t wrapperAddress) {
    if(!raw||!wrapperAddress||physicsDepth||destructionDepth||!bodyData)return false;
    auto* wrapper=reinterpret_cast<void*>(wrapperAddress);
    if(bodyData(reinterpret_cast<void*>(raw))!=wrapper||field<void*>(wrapper,0x2b8)!=reinterpret_cast<void*>(raw))return false;
    const uint8_t thrown=1;
    std::memcpy(static_cast<char*>(wrapper)+0x2b1,&thrown,1);
    return true;
}
// R88l (finding 1): the held bodies native Interact_Grab would own and flag (PlayerState_Interact_Grab.hps:500
// OnLeaveState, :646 every Update): world props held by a physical hand. Excluded as prepareReleaseStamp
// excludes them: inventory-drawn items (their own script routes), the fore-end/support gun grips, gun
// alignment, loose rounds (native pickups, never grabbed) and the physical guns themselves.
bool heldWorldPropGrabParity(const GameplayHold& hold) {
    return hold.body&&!hold.inventoryOrigin&&!hold.foreEndGrip&&!hold.weaponSupport&&
        hold.inventoryTool!=HandTool::RevolverRound&&hold.inventoryTool!=HandTool::ShotgunRound&&
        hold.acquisitionTool!=HandTool::RevolverRound&&hold.acquisitionTool!=HandTool::ShotgunRound&&
        hold.weaponRecovery.phase()==RoundRecoveryPhase::Empty&&hold.roundRecovery.phase()==RoundRecoveryPhase::Empty&&
        hold.semantic.owner&&liveGameplayOwner(hold)&&
        physicalWeaponOwnerKind(reinterpret_cast<void*>(hold.semantic.owner))>1;
}
bool markReleaseThrownByPlayer(const ReleaseStamp& stamp) {
    // R88i (native parity, PlayerState_Interact_Grab.hps sets SetThrownByPlayer every held update and on
    // leaving the state): a world prop released from a physical hand is flagged at ANY speed, as a native
    // grabbed prop is when merely dropped. The 2.4 m/s rule (releaseCountsAsThrow) is only for the script
    // drop routes of inventory throwables, which have no native drop.
    if(!stamp.valid||!writeThrownByPlayerFlag(stamp.raw,stamp.wrapper))return false;   // R88l: shared validated write
    static unsigned reports=0;
    if(log&&reports<48){++reports;
        log("Physical release flagged as player-handled (native grab parity): speed=%.3f thrownByPlayer=1",
            std::sqrt(dot(stamp.velocity,stamp.velocity)));}
    return true;
}
bool authoredHeldWarmStep(unsigned side,const HandBodyLease& hand,uint64_t step) {
    if(side>=2)return false;
    const auto& hold=gameplayHolds[side];
    if(hold.shellPush.poseRevision&&hold.shellPush.poseRevision==hand.revision&&
       hold.shellPush.poseStep+1==step&&hold.hand==hand.id&&hold.world==hand.world&&
       hold.epoch==hand.epoch&&!hold.releasePending&&hold.inventoryTool==HandTool::ShotgunRound&&liveGameplayOwner(hold)){
        const auto now=GetTickCount64();
        return hold.inventoryOrigin?inventoryGripEdges[side].holding(hand.id,hold.inputEpoch,hold.press,now):
            gripEdges[side].holding(hand.id,hold.inputEpoch,hold.press,now);
    }
    const bool weapon=nativeWeaponGripInput(hand.epoch,side,hand.id);
    const auto& recovery=weapon?hold.weaponRecovery:hold.roundRecovery;
    const auto& id=recovery.binding();
    const bool indexWarm=weapon&&hold.weaponRecovery.phase()==RoundRecoveryPhase::Ready&&
        hold.weaponIndexRevision==hand.revision&&hold.weaponIndexStep!=UINT64_MAX&&
        step==hold.weaponIndexStep+1;
    if(hold.supportZone&&!hand.warmed){
        // R24 r24x: the zone support hold lost its grip continuity across the
        // support-pose warm step; record each term (bounded).
        static unsigned reports=0;
        if(log&&reports++<12){
            const auto e=gripEdges[side].observe();
            log("Zone support warm step: weapon=%d bodyMatch=%d handMatch=%d warmStep=%d holding=%d press=%lld edgePress=%lld consumed=%lld pressed=%d gen=%llu/%llu edgeBody=%llu hand=%llu",
                weapon,hold.body==id.body,hold.hand==hand.id,recovery.warmStep(hand.id,hand.revision,step),
                gripEdges[side].holding(hand.id,hold.inputEpoch,hold.press,GetTickCount64()),static_cast<long long>(hold.press),
                static_cast<long long>(e.press),static_cast<long long>(e.consumed),e.pressed,static_cast<unsigned long long>(hold.inputEpoch),
                static_cast<unsigned long long>(e.generation),static_cast<unsigned long long>(e.body),static_cast<unsigned long long>(hand.id));
        }
    }
    return hold.body&&hold.body==id.body&&hold.hand==hand.id&&hold.epoch==hand.epoch&&
        hold.world==hand.world&&hold.semantic.entityID==id.owner&&!hold.releasePending&&
        !hold.inventoryOrigin&&liveGameplayOwner(hold)&&
        (recovery.warmStep(hand.id,hand.revision,step)||indexWarm)&&
        gripEdges[side].holding(hand.id,hold.inputEpoch,hold.press,GetTickCount64());
}
// Resume observation only after a NEW accepted sample and a later successful
// hand step. This does not progress alignment or transfer another grip edge.
bool resumePrimaryWeaponAlignment946(unsigned side,uint64_t now,bool beforeStep) {
    if(side>=2||destructionDepth)return false;
    auto& hold=gameplayHolds[side];auto& recovery=hold.weaponRecovery;
    const auto* state=scriptLifecycle();const auto* hand=bodyLeases.find(hold.hand);
    if(recovery.phase()!=RoundRecoveryPhase::Aligning||hold.weaponSupport||
       hold.weaponGripRejected||hold.releasePending||!state||state->epoch!=hold.epoch||
       !bvr_world_interaction_enabled(state)||!hand||!hand->warmed||
       !handRequests[side].tracked||handRequests[side].retainedSafe||!liveGameplayOwner(hold)||
       !targetTicks[side]||now<targetTicks[side]||now-targetTicks[side]>100||
       !gripEdges[side].holding(hold.hand,hold.inputEpoch,hold.press,now))return false;
    const auto& binding=recovery.binding();
    const RoundRecoveryIdentity expected{hold.epoch,hold.world,hold.hand,hold.body,
        hold.inputEpoch,hold.press,hold.semantic.entityID,binding.kind};
    const auto step=handPhysicsSteps[side];
    if(!(binding==expected)||!step||
       !nativeRegisteredWeaponGrip(hold.epoch,side,hold.hand,hold.semantic.entityID,binding.kind,false))return false;
    if(recovery.live(expected,now,true)){hold.weaponAlignmentPendingStep947=0;return false;}
    // Pre-solver has incremented the counter, but cannot yet certify that step.
    // Preserve this exact hold for ONE solve, without driving its old anchor or
    // granting stability. Post-solver must prove success before observation resumes.
    if(successfulHandSteps[side]!=step){
        if(beforeStep&&!hold.weaponAlignmentPendingStep947&&successfulHandSteps[side]&&
           successfulHandSteps[side]==step-1){
            hold.weaponAlignmentPendingStep947=step;return true;
        }
        return false;
    }
    const bool resumed=recovery.resumeObservation(expected,now,step,true);
    if(resumed)hold.weaponAlignmentPendingStep947=0;
    if(resumed&&privatePhysicalRoundSourceFrame())
        log("Primary gun alignment resumed946: side=%u kind=%u step=%llu old-stability-discarded=1",
            side,binding.kind,static_cast<unsigned long long>(step));
    return resumed;
}
// R87 (user on 1783: "Lag spikes / low FPS cause me to lose grip on held objects ... I don't like
// that behaviour"): a hold whose input or hand target is stale (host stall, tracking/focus gap)
// waits instead of being released. Held bodies already have gravity off (held_flags.h: a claimed
// HeldGravity is forced false), but they keep their last velocity, so an undriven body is stopped
// here. R87 C2: a two-hand hold is stopped when the stale hand is its driver (the Passive peer does
// not drive it); a stale Passive hand leaves the live driver alone. A jointed assembly (a gun) stops
// as a whole: every dynamic body of its held graph. The next fresh step re-anchors it through the
// ordinary seat/servo route with the derivative reset (no fling).
void freezeHeldGap(unsigned side,GameplayHold& hold){
    hold.servo.resetDerivative();hold.pointMotion.reset();
    if(side>=2||physicsDepth||destructionDepth)return;
    const bool shared=gameplayHolds[1-side].body==hold.body;
    const auto* grip=shared?heldGrips.at(side):nullptr;
    if(!heldGapStopsBody(shared,grip&&heldGrips.role(side,*grip,HeldPairRelation::Connected)==HeldDriveRole::Full))return;
    const auto* id=heldBodies.find(hold.body);
    if(!id||!id->raw||id->epoch!=hold.epoch||id->world!=hold.world)return;
    static const auto module=GetModuleHandleW(L"Newton.dll");
    static const auto firstJoint=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstJoint");
    static const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    static const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!firstJoint||!setVelocity||!setOmega)return;
    auto* raw=reinterpret_cast<void*>(id->raw);
    const float zero[4]{};
    if(firstJoint(raw)){
        HeldGraph graph;
        if(!captureNativeHeldGraph(reinterpret_cast<void*>(hold.world),reinterpret_cast<void*>(id->wrapper),reinterpret_cast<void*>(id->owner),graph))return;
        for(unsigned i=0;i<graph.count;++i){
            void* part=graph.dynamic[i]?field<void*>(reinterpret_cast<void*>(graph.dynamic[i]),0x2b8):nullptr;
            if(part){setVelocity(part,zero);setOmega(part,zero);}
        }
    }
    else {setVelocity(raw,zero);setOmega(raw,zero);}
    static unsigned reports=0;static uint64_t lastReport[2]{};
    const auto now=GetTickCount64();
    if(log&&reports<48&&now-lastReport[side]>=1000){++reports;lastReport[side]=now;log("Held gap frozen: side=%u body=%llu (stale input or target; hold kept, re-anchors on the next fresh step)",
        side,static_cast<unsigned long long>(hold.body));}
}
void stepGameplayHolds(void* world,float delta) {
    const auto privateHold=[&](unsigned side){return inventoryProbeHand&&gameplayHolds[side].hand==inventoryProbeHand&&gameplayHolds[side].world==reinterpret_cast<uintptr_t>(world);};
    InventoryProbeInputScope syntheticInput(privateHold(0)||privateHold(1));
    const auto* state=scriptLifecycle();
    // The body survives hand retirement. Its force-write ordering must
    // survive the replacement hand's step counter restarting at one.
    static uint64_t forceStep=0;
    if(forceStep==UINT64_MAX)return;
    ++forceStep;
    for(unsigned side=0;side<2;++side) {
        auto& hold=gameplayHolds[side];
        if(!hold.body||hold.world!=reinterpret_cast<uintptr_t>(world))continue;
        const auto staleNow=GetTickCount64();
        const bool staleOwned=hold.inventoryOrigin?
            inventoryGripEdges[side].staleOwned(hold.hand,hold.inputEpoch,hold.press,staleNow):
            gripEdges[side].staleOwned(hold.hand,hold.inputEpoch,hold.press,staleNow);
        const auto* retainedHand=bodyLeases.find(hold.hand);
        const auto* retainedBody=heldBodies.find(hold.body);
        // R88i P1 #9 (user decision 2026-11-28 "Freeze holds"; hold_freeze.h): a hold kept through a headset
        // input loss (focus, head, render, an inactive controller) keeps its authority while world interaction
        // waits for the input and its neutral observation. Pause, cinematics, inventory, authored body states,
        // world changes and motion-off are not covered (holdFreezeAuthority) and still end it below.
        // R88v: a gameplay suspension (journal, item box, pause menu, flat cutscene) begins the render's hold freeze
        // here, before the release below (script_bridge.cpp beginGameplaySuspensionHoldFreeze).
        if(state&&state->epoch==hold.epoch&&!hold.releasePending&&!bvr_world_interaction_enabled(state))
            beginGameplaySuspensionHoldFreeze(state->epoch);
        const bool interactionAuthority=state&&(bvr_world_interaction_enabled(state)||holdFreezeAuthority(state->epoch));
        if(!hold.releasePending&&state&&state->epoch==hold.epoch&&interactionAuthority&&
           retainedHand&&retainedHand->epoch==hold.epoch&&retainedHand->world==hold.world&&bodyLeases.at(side)==hold.hand&&
           retainedBody&&retainedBody->epoch==hold.epoch&&retainedBody->world==hold.world&&liveGameplayOwner(hold)&&
           staleOwned){
            // R87: no longer requires a tracked hand: a tracking gap is a wait, not a release.
            freezeHeldGap(side,hold);
            continue; // no old-input force, alignment, acquisition or use
        }
        // Script progression can disappear without another explicit call
        // (menu, exception, owner retirement). Never let an abandoned alignment
        // keep driving a new anchor indefinitely on a still-held grip.
        if(resumePrimaryWeaponAlignment946(side,GetTickCount64(),true)&&hold.weaponAlignmentPendingStep947){
            hold.servo.resetDerivative();hold.pointMotion.reset();continue;
        }
        const auto weaponPhase=hold.weaponRecovery.phase();
        const bool alignmentActive=!hold.weaponRecovery.paused()&&(weaponPhase==RoundRecoveryPhase::Aligning||weaponPhase==RoundRecoveryPhase::Staged);
        const auto alignNow=GetTickCount64();
        const bool alignHolding=gripEdges[side].holding(hold.hand,hold.inputEpoch,hold.press,alignNow);
        const bool alignmentStale=alignmentActive&&!hold.weaponRecovery.live(hold.weaponRecovery.binding(),alignNow,alignHolding);
        if(!alignmentStale)hold.weaponAlignmentStaleSince=0;
        // 2026-11-10 (headset report "no Henri grip"; gungrip 1130: the shotgun
        // hand-over abandoned then rejected): a processing hitch over 100 ms
        // made a still-squeezed grip's alignment stale, which abandoned it and
        // locked the grip out of Henri's pose until a regrip (or dropped a
        // staged gun). A squeezed grip now waits up to 500 ms (the mechanism
        // grace) without driving, for resumePrimaryWeaponAlignment946 to resume
        // it on a fresh sample. A released grip or a longer gap is unchanged.
        if(alignmentStale&&alignHolding){
            if(!hold.weaponAlignmentStaleSince)hold.weaponAlignmentStaleSince=alignNow;
            if(alignNow-hold.weaponAlignmentStaleSince<500){hold.servo.resetDerivative();hold.pointMotion.reset();continue;}
        }
        if(alignmentStale) {
            if(weaponContactTrace246()&&log)log("Weapon pose282: abandoned side=%u phase=%u holding=%d",side,unsigned(weaponPhase),
                gripEdges[side].holding(hold.hand,hold.inputEpoch,hold.press,GetTickCount64()));
            if(weaponPhase==RoundRecoveryPhase::Aligning){
                hold.anchor=hold.weaponRecovery.presentation();hold.weaponRecovery.clear();
                hold.weaponSupport=false;
                hold.servo.resetDerivative();hold.weaponGripRejected=true;
            }else hold.releasePending=true;
        }
        const auto* id=heldBodies.find(hold.body);
        const auto* hand=bodyLeases.find(hold.hand);
        const bool recoveryWarm=hand&&authoredHeldWarmStep(side,*hand,handPhysicsSteps[side]);
        // R87: native authority (lifecycle, interaction, owner, hand/body world; a cleared target
        // means world-not-ready or suspended hands) is separate from freshness (a stale hand
        // target or an out-of-range step after a stall). Only authority loss or a sampled open
        // grip releases; a stale hold with its press still owned waits (freezeHeldGap).
        // R87 C1 (held_tool_gap.h heldStep): world-ready and unsuspended hands are authority terms; a
        // zeroed target (solver rollback, refused drive) is only staleness and falls into the wait.
        const bool authority=!hold.releasePending&&state&&state->epoch==hold.epoch&&interactionAuthority&&liveGameplayOwner(hold)&&
            hand&&hand->world==hold.world&&(hand->warmed||recoveryWarm)&&id&&id->epoch==hold.epoch&&id->world==hold.world&&
            bvr_world_ready(state)&&!bvr_hands_suspended(state);
        const auto stepNow=GetTickCount64();
        const bool fresh=targetTicks[side]&&stepNow>=targetTicks[side]&&stepNow-targetTicks[side]<=100&&std::isfinite(delta)&&delta>.0005f&&delta<=.1f;
        const bool context=authority&&fresh;
        const bool gripHolding=hold.inventoryOrigin?inventoryGripEdges[side].holding(hold.hand,hold.inputEpoch,hold.press,GetTickCount64()):
            (recoveryWarm||nativeHandGripHolding(hold.hand,hold.inputEpoch,hold.press));
        // The press itself, without nativeHandGripHolding's tracked-hand requirement (kept for its
        // acquisition/continuation callers): an untracked hand that still owns its press waits.
        const bool pressOwned=gripHolding||staleOwned||(!hold.inventoryOrigin&&
            gripEdges[side].holding(hold.hand,hold.inputEpoch,hold.press,GetTickCount64()));
        // R88w (holdfreezesuspend on 1918: "Hold freeze: begin" with the hold recorded, then the same step released it:
        // the journal/item box's inventory() clears the controller snapshots, so gripHolding read 0 with squeeze 1.00):
        // while world interaction is off, a hold the suspension freeze kept is held as in an input gap (undriven,
        // hidden), not judged for release. Its native owner must still be live (liveGameplayOwner: a native
        // deactivation or deletion still ends it). The resume after the UI uses the freeze's existing grip filter.
        if(state&&!bvr_world_interaction_enabled(state)&&!hold.releasePending&&liveGameplayOwner(hold)&&
           holdFreezeKeepsHold(state->epoch,side)){freezeHeldGap(side,hold);continue;}
        {
            static struct {uint64_t body=0,since=0;} targetWait[2];
            if(targetWait[side].body!=hold.body)targetWait[side]={hold.body,0};
            HeldStepInput heldInput;heldInput.authority=authority;heldInput.worldReady=true;heldInput.handsSuspended=false;
            heldInput.leaseCurrent=bodyLeases.at(side)==hold.hand;heldInput.target=fresh?stepNow:0;heldInput.now=stepNow;heldInput.deltaValid=true;
            heldInput.gripHolding=gripHolding;heldInput.pressOwned=pressOwned;heldInput.staleOwned=staleOwned;heldInput.waitSince=targetWait[side].since;
            if(heldStep(heldInput)==HeldStep::Freeze){
                // The bounded wait counts live-input time only; a stale-input gap restarts it.
                if(staleOwned)targetWait[side].since=0;
                else if(!targetWait[side].since)targetWait[side].since=stepNow;
                freezeHeldGap(side,hold);continue;
            }
            if(authority&&heldInput.leaseCurrent&&pressOwned&&!fresh&&targetWait[side].since){
                static unsigned reports=0;
                if(log&&reports++<24)log("Held target wait expired: side=%u body=%llu waitedMs=%llu (live input, no accepted hand target)",
                    side,static_cast<unsigned long long>(hold.body),static_cast<unsigned long long>(stepNow-targetWait[side].since));
            }
            targetWait[side].since=0;
        }
        const bool active=context&&gripHolding;
        if(!active){
            traceFineHold119("step-inactive",side,hold.body);
            // R37 U2 row 4 (1421: a two-hand hold let go of its support hand with nothing logged;
            // research: squeeze dip or a hand-body replacement, undecided): every inactive-hold
            // release with the failing term (bounded production log).
            {static unsigned reports=0;
             if(log&&reports<64){++reports;const auto e=gripEdges[side].observe();const auto now=GetTickCount64();
                const bool shared=gameplayHolds[1-side].body==hold.body;
                log("Held release reason: side=%u shared=%d gripHolding=%d context=%d pending=%d state=%d interaction=%d owner=%d hand=%d leaseNow=%llu hold=%llu world=%d warmed=%d recoveryWarm=%d body=%d targetAgeMs=%llu delta=%.4f edgePressed=%d samePress=%d sameGen=%d sameBody=%d sampleAgeMs=%llu resets=%u why=%u squeeze=%.2f dipLow=%u sticky=%d inventory=%d",
                    side,int(shared),int(gripHolding),int(context),int(hold.releasePending),int(state&&state->epoch==hold.epoch),
                    int(state&&bvr_world_interaction_enabled(state)),int(liveGameplayOwner(hold)),int(hand!=nullptr),
                    static_cast<unsigned long long>(bodyLeases.at(side)),static_cast<unsigned long long>(hold.hand),
                    int(hand&&hand->world==hold.world),int(hand&&hand->warmed),int(recoveryWarm),int(id&&id->epoch==hold.epoch&&id->world==hold.world),
                    static_cast<unsigned long long>(targetTicks[side]&&now>=targetTicks[side]?now-targetTicks[side]:0),delta,
                    int(e.pressed),int(e.press==hold.press),int(e.generation==hold.inputEpoch),int(e.body==hold.hand),
                    static_cast<unsigned long long>(e.sampleTime&&now>=e.sampleTime?now-e.sampleTime:0),e.resets,unsigned(e.resetWhy),
                    lastGripSqueeze[side],heldGripDips[side].low(),int(stickyGripSqueeze(side,0.f)>=1.f),int(hold.inventoryOrigin));}}
            if(hold.supportZone){
                // R24: which term ends a zone support hold (r24f/r24p/r24r: one frame after its grant).
                static unsigned reports=0;
                if(log&&reports++<16)log("Zone support hold inactive: pending=%d state=%d interaction=%d owner=%d hand=%d world=%d warmed=%d recoveryWarm=%d body=%d target=%d targetAge=%llu delta=%g gripHolding=%d",
                    hold.releasePending,state&&state->epoch==hold.epoch,state&&bvr_world_interaction_enabled(state),liveGameplayOwner(hold),
                    hand!=nullptr,hand&&hand->world==hold.world,hand&&hand->warmed,recoveryWarm,id&&id->epoch==hold.epoch&&id->world==hold.world,
                    targetTicks[side]!=0,static_cast<unsigned long long>(targetTicks[side]?GetTickCount64()-targetTicks[side]:0),delta,gripHolding);
                const auto edge=gripEdges[side].observe();
                if(log&&reports<=16)log("Zone support grip edge: side=%u leaseSide=%d tracked=%d retained=%d edgeBody=%d edgeGen=%llu holdGen=%llu edgePress=%lld holdPress=%lld consumed=%lld pressed=%d sampleAge=%llu resets=%u why=%u warmed=%d",
                    side,bodyLeases.at(side)==hold.hand,handRequests[side].tracked,handRequests[side].retainedSafe,edge.body==hold.hand,
                    static_cast<unsigned long long>(edge.generation),static_cast<unsigned long long>(hold.inputEpoch),
                    static_cast<long long>(edge.press),static_cast<long long>(hold.press),static_cast<long long>(edge.consumed),edge.pressed,
                    static_cast<unsigned long long>(edge.sampleTime?GetTickCount64()-edge.sampleTime:0),edge.resets,
                    static_cast<unsigned>(edge.resetWhy),hand&&hand->warmed);
            }
            // Only an opened grip in an otherwise live hold is a normal release.
            ReleaseStamp stamp;
            if(context&&!gripHolding)prepareReleaseStamp(side,hold,stamp);
            // R88i (lifecycle audit #1 follow-up): a refused release is retried on later steps with the
            // release context blocked by releasePending, so the retry had no stamp and the item lost its
            // throw. The first attempt's stamp is kept for that same hold (ticket + epoch) for 100 ms.
            static struct {ReleaseStamp stamp;uint64_t body=0,epoch=0,tick=0;} retriedStamps[2];
            auto& retried=retriedStamps[side];
            if(!stamp.valid&&retried.body&&retried.body==hold.body&&retried.epoch==hold.epoch&&
               GetTickCount64()-retried.tick<=100)stamp=retried.stamp;
            retried.body=0;
            // "Count as throw" (2026-11-28): the physical guns (revolver_physical/shotgun_physical.ent,
            // held anywhere before their handle grip) are never thrown natively and are not marked.
            const bool throwMarkable=stamp.valid&&hold.semantic.owner&&liveGameplayOwner(hold)&&
                physicalWeaponOwnerKind(reinterpret_cast<void*>(hold.semantic.owner))>1;
            // R88l (finding 1): native OnLeaveState flags the grabbed body on EVERY leave, so a world prop whose
            // stamp is invalid (jointed, trailing its hand, shared, no release motion) is flagged too: flag only,
            // no velocity. Only under live authority (current epoch/world body record), never on teardown.
            uintptr_t parityRaw=0,parityWrapper=0;
            if(!throwMarkable&&authority&&id&&heldWorldPropGrabParity(hold)){parityRaw=id->raw;parityWrapper=id->wrapper;}
            const uint64_t releaseEpoch=hold.epoch;
            const bool releasedInventory=hold.inventoryOrigin&&context&&!gripHolding;
            uintptr_t releasedWrapper=0;
            if(releasedInventory){const auto* rid=heldBodies.find(hold.body);if(rid)releasedWrapper=rid->wrapper;}
            if(releaseGameplayHold(side,__FILE__,__LINE__)){
                applyReleaseStamp(stamp);
                if(throwMarkable)markReleaseThrownByPlayer(stamp);   // user decision 2026-11-28 "Count as throw"
                else if(parityRaw&&writeThrownByPlayerFlag(parityRaw,parityWrapper)){   // R88l (finding 1)
                    static unsigned reports=0;
                    if(log&&reports++<24)log("Physical release flagged as player-handled without release motion (native grab parity): side=%u",side);
                }
                // R37 debug 2a item 8 (1452 tr-throw: the carried burning flare still started its drop
                // sound at the release frame; its script release registers one update later): a body
                // THROWN from a physical hold (release speed >= 1 m/s) ignores the releasing hand for
                // 100 ms from the release step itself, as native ThrowProp. Slow drops keep contact.
                if(stamp.valid&&dot(stamp.velocity,stamp.velocity)>=1.f)
                    excludeThrownFromHand(releaseEpoch,side,reinterpret_cast<void*>(stamp.wrapper));
                // An item drawn from the inventory (a lit flare, a grenade carried as a body) gets its
                // throw from its own script one update later (prepareReleaseStamp skips inventory holds);
                // 1454 tr-throw: the lit flare touched the releasing hand in that update (one drop sound
                // at the release frame, 3 of 3 runs). Its releasing hand ignores it from this step.
                else if(releasedInventory&&releasedWrapper)
                    excludeThrownFromHand(releaseEpoch,side,reinterpret_cast<void*>(releasedWrapper));
            }
            else if(stamp.valid&&gameplayHolds[side].body)
                retried={stamp,gameplayHolds[side].body,gameplayHolds[side].epoch,GetTickCount64()};
            continue;
        }
        // R88l (finding 1, native parity PlayerState_Interact_Grab.hps:646): native re-sets SetThrownByPlayer on
        // every held update and the engine clears it after each collision callback (FUN_1403973c0), so a held
        // prop's impacts count as player-made. Re-set before every physics step while a live hold (active:
        // authority + current-epoch/world body record) owns a world prop. Flag byte only; no motion or log.
        if(id&&heldWorldPropGrabParity(hold))writeThrownByPlayerFlag(id->raw,id->wrapper);
        // In-place round grip articulation preserves the original consumed
        // world press through ONE identified collision warm step. No held
        // motor runs against an unvalidated new hand shape during that step.
        if(!hand->warmed)continue;
        HeldGraph graph;
        if(!captureNativeHeldGraph(world,reinterpret_cast<void*>(id->wrapper),reinterpret_cast<void*>(id->owner),graph)) {
            traceFineHold119("step-graph",side,hold.body);releaseGameplayHold(side,__FILE__,__LINE__);continue;
        }
        HeldPairRelation relation=HeldPairRelation::Disconnected;
        if(const auto* peer=heldGrips.at(1-side)) {
            const auto* other=heldBodies.find(peer->body);
            if(!other){traceFineHold119("step-peer",side,hold.body);releaseGameplayHold(side,__FILE__,__LINE__);continue;}
            for(unsigned i=0;i<graph.count;++i)if(graph.dynamic[i]==other->wrapper)relation=HeldPairRelation::Connected;
        }
        const auto role=heldGrips.role(side,{id->ticket,id->epoch,id->world,id->owner},relation);
        if(role==HeldDriveRole::Passive){hold.pointMotion.reset();continue;}
        HandBodyState physical;
        if(!handJoints[side].snapshot(physical)){traceFineHold119("step-hand-snapshot",side,hold.body);releaseGameplayHold(side,__FILE__,__LINE__);continue;}
        // R37 debug 2d diagnostic (row 19, r37g2a: the drawn hand moved 11-13.5 mm per render in the first
        // steps of a floor-round hold in 1 of 3 runs per side, drawn on its physical body): the physical
        // hand's motion per step while a loose round aligns into the pinch, its contact state, its gap to
        // the controller target and the round's distance from the hand. Bounded (8 steps per hold, 96).
        if(log&&hold.roundRecovery.phase()!=RoundRecoveryPhase::Empty&&hold.roundRecovery.phase()!=RoundRecoveryPhase::Ready){
            static unsigned reports=0;static uint64_t lastHold[2]{};static unsigned steps[2]{};static Vec3 last[2]{};
            if(lastHold[side]!=hold.body){lastHold[side]=hold.body;steps[side]=0;last[side]=heldPosition(physical.pose);}
            if(steps[side]<8&&reports<96){
                ++steps[side];++reports;
                float rv[16]{};getBodyMatrix(reinterpret_cast<void*>(id->raw),rv);
                const Vec3 round{rv[12],rv[13],rv[14]},hand=heldPosition(physical.pose);
                const Vec3 moved=subtract(hand,last[side]),gap=subtract(hand,heldPosition(handRequests[side].target)),rh=subtract(round,hand);
                log("Loose round hold step: side=%u n=%u phase=%u handMovedMm=%.1f (%.1f,%.1f,%.1f) handToTargetMm=%.1f roundToHandMm=%.1f contact=%d mode=%u v=%.2f",
                    side,steps[side],unsigned(hold.roundRecovery.phase()),std::sqrt(dot(moved,moved))*1000.f,moved.x*1000.f,moved.y*1000.f,moved.z*1000.f,
                    std::sqrt(dot(gap,gap))*1000.f,std::sqrt(dot(rh,rh))*1000.f,int(handJoints[side].hasContact()),unsigned(handModes[side]),
                    std::sqrt(dot(physical.velocity,physical.velocity)));
                last[side]=hand;
            }
        }
        const bool contact=handJoints[side].hasContact()||recoveryHold[side]!=0||hold.roundRecovery.physicalTarget()||hold.weaponRecovery.physicalTarget();
        // Canonical inventory rounds are authored in the physical hand at
        // handoff. A frozen tracking/physical displacement would detach their
        // collision body from that grip after the hand leaves an obstruction.
        // Generic prop anchors retain their acquisition behavior (SOMA H554).
        const bool canonicalInventoryRound218=hold.inventoryOrigin&&
            (hold.inventoryTool==HandTool::RevolverRound||hold.inventoryTool==HandTool::ShotgunRound);
        // A recovered live shell already targets its physical pinch once the
        // authored grip is ready. Near the same held shotgun, drive it like an
        // inventory shell: Newton resolves contact directly and the port no
        // longer gets a second exact-seat sweep of every receiver part.
        const auto& opposite=gameplayHolds[1-side];
        const bool recoveredShellDrive=hold.inventoryTool==HandTool::ShotgunRound&&
            hold.roundRecovery.phase()==RoundRecoveryPhase::Ready&&hold.roundRecovery.binding().kind==1&&
            opposite.world==hold.world&&opposite.epoch==hold.epoch&&readyWeaponHand(1-side)&&
            opposite.weaponRecovery.binding().kind==1;
        const bool physicalTarget218=contact||canonicalInventoryRound218;
        const auto source=physicalTarget218?HeldTargetSource::PhysicalContact:HeldTargetSource::Tracked;
        Matrix target;Vec3 point;
        if(!hold.anchor.target(hold.epoch,hold.body,physicalTarget218?physical.pose:handRequests[side].target,source,target,point)) {
            traceFineHold119("step-anchor",side,hold.body);releaseGameplayHold(side,__FILE__,__LINE__);continue;
        }
        // R29 (user: a chair held in both hands turned in "jitter steps"): a
        // plain object held in both hands is driven to ONE pose from both hands
        // (two_hand_target.h, SOMA H57.55EF); the passive hand used to be ignored.
        {
            auto& peer=gameplayHolds[1-side];
            const bool plain=[](const GameplayHold& h){return !h.weaponSupport&&!h.foreEndGrip&&!h.fingerBalance&&!h.inventoryOrigin&&
                h.weaponRecovery.phase()==RoundRecoveryPhase::Empty&&h.roundRecovery.phase()==RoundRecoveryPhase::Empty;}(hold);
            if(plain&&peer.body==hold.body&&peer.epoch==hold.epoch&&!peer.releasePending&&!peer.weaponSupport&&!peer.foreEndGrip&&
               peer.weaponRecovery.phase()==RoundRecoveryPhase::Empty&&peer.roundRecovery.phase()==RoundRecoveryPhase::Empty&&
               handRequests[1-side].tracked&&!handRequests[1-side].retainedSafe){
                Matrix peerTarget,combined;Vec3 peerPoint;
                if(peer.anchor.target(peer.epoch,peer.body,handRequests[1-side].target,HeldTargetSource::Tracked,peerTarget,peerPoint)&&
                   twoHandObjectTarget(target,point,peerTarget,peerPoint,combined)){
                    target=combined;
                    static unsigned reports=0;
                    if(log&&reports++<16)log("Two-hand object target: side=%u peer=%u",side,1-side);
                }
            }
        }
        if(hold.shellPush.phase!=SupportedShell::Phase::Pinch){
            const auto now=GetTickCount64();
            if(now>=hold.shellPush.stamp&&now-hold.shellPush.stamp<=100)
                target=hold.shellPush.bodyDemand;
            else hold.shellPush.phase=SupportedShell::Phase::Pinch;
        }
        const auto step=handPhysicsSteps[side];
        const bool observeMotor173=privatePhysicalRoundSourceFrame();
        if(observeMotor173)hold.motorStep173=0;
        bool driven=false;
        // R37 debug 2d (world-carried key ride, key_lock.hps BunkerVRKeyCarry): while the script rides a
        // physically held key on its lock axis, the key's body is placed exactly at the script's on-axis
        // pose each step (its collision is off while aligned: the documented keyhole exception), instead
        // of the hand-derived target the hold would servo it to. One plain rigid body only; the hold,
        // its press, release and ownership are unchanged. A stale request (> 100 ms) ends it.
        if(role==HeldDriveRole::Full&&heldScriptTargetLive(hold)&&!hold.fingerBalance&&!hold.weaponSupport&&!hold.foreEndGrip&&
           !hold.inventoryOrigin&&hold.weaponRecovery.phase()==RoundRecoveryPhase::Empty&&hold.roundRecovery.phase()==RoundRecoveryPhase::Empty&&
           graph.count==1&&!graph.joints&&!graph.staticAnchors){
            if(seatNativeHeldBody(side,hold.body,hold.epoch,forceStep,hold.scriptTarget)){
                hold.route.reset();hold.servo.resetDerivative();hold.pointMotion.reset();
                if(!hold.scriptTargetSteps++){static unsigned reports=0;
                    if(log&&reports++<24)log("Held script target: side=%u body=%llu placed on the script pose",side,static_cast<unsigned long long>(hold.body));}
                continue;
            }
        }
        if(role==HeldDriveRole::Full&&hold.fingerBalance){
            const auto pivot=transform(physical.pose,hold.balanceHandPoint);
            const auto axis=hold.flourish.axis;
            float raw[16]{};getBodyMatrix(reinterpret_cast<void*>(id->raw),raw);
            Matrix wanted=identity(),observed=identity();
            for(unsigned r=0;r<3;++r)for(unsigned col=0;col<3;++col)observed.m[4*r+col]=raw[4*col+r];
            const float lag=dot(worldRotationVector(observed,hold.balanceOrientation),axis);
            const float advance=hold.balanceCatching?0.f:hold.flourish.advance(delta,lag);
            const float rate=delta>0?advance/delta:0.f;
            const float c=std::cos(advance),s=std::sin(advance);
            for(unsigned col=0;col<3;++col){
                const auto& rest=hold.balanceOrientation;
                const Vec3 v{rest.m[col],rest.m[4+col],rest.m[8+col]};
                const auto rotated=heldAdd(heldScale(v,c),heldAdd(heldScale(cross(axis,v),s),heldScale(axis,dot(axis,v)*(1.f-c))));
                wanted.m[col]=rotated.x;wanted.m[4+col]=rotated.y;wanted.m[8+col]=rotated.z;
            }
            hold.balanceOrientation=wanted;
            const auto origin=subtract(pivot,transform(wanted,hold.balancePoint));
            wanted.m[3]=origin.x;wanted.m[7]=origin.y;wanted.m[11]=origin.z;
            if(hold.balanceCatching){
                Vec3 unused;
                if(!hold.anchor.target(hold.epoch,hold.body,physical.pose,HeldTargetSource::PhysicalContact,wanted,unused))
                    continue;
            }
            HeldServoInput demand;demand.target=wanted;demand.source=HeldTargetSource::PhysicalContact;
            demand.dt=delta;demand.xrOmegaValid=true;demand.xrOmega=heldScale(axis,rate);
            HeldServoOutput output;
            driven=driveNativeHeldBody(side,hold.body,hold.epoch,step,demand,hold.servo,output,forceStep);
        }else if(role==HeldDriveRole::Full&&exactSeatHold(side,hold,graph,canonicalInventoryRound218||recoveredShellDrive,
                // R12 #3: only a REAL hand obstruction couples the route. An
                // authored gun grip always targets the physical hand pose
                // (physicalTarget), which is not an obstruction (1145a log:
                // every gun hold "contact=1" with a clear target sweep).
                recentHandContact(side,handJoints[side].hasContact()||recoveryHold[side]!=0,step,delta),target,step,forceStep,world,
                hold.foreEndGrip&&heldFlags.users(hold.body,HeldGravity)==(1u<<side),delta)) {
            hold.pointMotion.reset();driven=true;
            // R27 (user: the one-handed pump "should still use the animated
            // bone"): the gun was just seated rigidly on the hand by its
            // fore-end; the slide's travel is one number driven by the hand's
            // acceleration along the rail (pump_inertia.h), and the rest of
            // the gun is placed on the rail at that travel. No free joint.
            if(hold.foreEndGrip&&heldFlags.users(hold.body,HeldGravity)==(1u<<side))
                stepOneHandForeEnd(side,hold,*id,step,delta,'S');
        }else if(role==HeldDriveRole::Full) {
            hold.pointMotion.reset();
            HeldServoInput demand;demand.target=target;demand.source=source;demand.dt=delta;
            demand.xrOmegaValid=!physicalTarget218&&handRequests[side].trackedOmegaValid;
            if(demand.xrOmegaValid)demand.xrOmega=handRequests[side].trackedOmega;
            HeldServoOutput output;
            {
                PerfScope perf(Perf::RecoveredShellDrive,recoveredShellDrive);
                driven=driveNativeHeldBody(side,hold.body,hold.epoch,step,demand,hold.servo,output,forceStep);
            }
            if(driven&&recoveredShellDrive&&observeMotor173&&log){
                static uint64_t lastShell=0;
                if(lastShell!=hold.body){
                    lastShell=hold.body;
                    log("Private recovered shell uses physical drive: epoch=%llu body=%llu side=%u",
                        static_cast<unsigned long long>(hold.epoch),static_cast<unsigned long long>(hold.body),side);
                }
            }
            // R30 (tr-pumpflick intermittent flash, traced on 1335): a one-hand
            // fore-end hold that is NOT exactly seated this step (coupled for a
            // few steps; the route's own probes) used to skip the travel model,
            // so a flick inside such a window never racked and the next seated
            // step read the whole stroke as one jerk. The model reads the hand,
            // not the gun body, so it runs whichever route drives the gun.
            if(driven&&hold.foreEndGrip&&heldFlags.users(hold.body,HeldGravity)==(1u<<side))
                stepOneHandForeEnd(side,hold,*id,step,delta,contact?'H':'C');
            if(driven&&observeMotor173){
                hold.motorInput173=demand.target;hold.motorOutput173=output;
                hold.motorStep173=step;hold.motorContact173=contact;
            }
        } else if(role==HeldDriveRole::Point) {
            Vec3 velocity;
            HeldPointOutput output;
            driven=hold.pointMotion.sample(step,source,point,delta,velocity)&&
                driveNativeHeldPoint(side,hold.body,hold.epoch,forceStep,hold.localPoint,point,velocity,output,delta);
        }
        if(!driven){traceFineHold119("step-drive",side,hold.body);releaseGameplayHold(side,__FILE__,__LINE__);}
    }
}
// R28: end the lingering release exclusion (script_bridge doorHandReleased)
// once this hand's collision shape has been clear of the released body, and
// of its latch frame, for 8 consecutive steps. The body is used only after it
// is found in this live world's body list; a body that left the world, or a
// hand that changed, ends the exclusion at once.
void maintainReleasedHandExclusion(unsigned side,const HandBodyLease& lease){
    static unsigned clearSteps[2]{};static uintptr_t watched[2]{};static uint64_t since[2]{};
    const uintptr_t released=scriptDoorHandReleasedWrapper(side);
    if(!released){clearSteps[side]=0;watched[side]=0;return;}
    if(watched[side]!=released){watched[side]=released;clearSteps[side]=0;since[side]=GetTickCount64();}
    void* world=reinterpret_cast<void*>(lease.world);void* hand=reinterpret_cast<void*>(lease.body);
    const auto finish=[&](const char* why){
        static unsigned reports=0;
        if(log&&reports++<60)log("Released mechanism exclusion ended: side=%u reason=%s after=%llu ms",side,why,
            static_cast<unsigned long long>(GetTickCount64()-since[side]));
        clearScriptDoorHandReleased(side);clearSteps[side]=0;watched[side]=0;
    };
    if(!world||!hand||!worldContains(world,0x20,released))return finish("body-gone");
    using PairTest=bool (*)(void*,void*,const Matrix*,void*,const Matrix*,NativeCollisionData*,int,bool,int);
    const auto pair=reinterpret_cast<PairTest>(field<void**>(world,0)[0x168/8]);
    void* shape=field<void*>(hand,0x130);
    if(reinterpret_cast<uintptr_t>(pair)!=imageBase+bvr::retail::physics_check_shape_collision||!shape)return;   // unknown layout: keep the exclusion
    const Matrix pose=field<Matrix>(hand,0x48);
    if(!rigidMatrix(pose))return;
    bool overlapping=false;
    for(const uintptr_t target:{released,scriptDoorHandReleasedFrame(side)}){
        if(!target||!worldContains(world,0x20,target))continue;
        void* body=reinterpret_cast<void*>(target);void* other=field<void*>(body,0x130);
        if(!other)continue;
        struct GuardedPoint {NativeCollisionPoint value;uint64_t sentinel=0x517ce80dda381b29ull;} point;
        NativeCollisionData data;data.header[1]=1;data.header[2]=1;
        data.begin=&point.value;data.end=data.capacity=&point.value+1;
        const Matrix otherPose=field<Matrix>(body,0x48);
        const bool hit=pair(world,shape,&pose,other,&otherPose,&data,1,true,0);
        if(point.sentinel!=0x517ce80dda381b29ull)return;
        overlapping=overlapping||hit;
    }
    if(overlapping){clearSteps[side]=0;return;}
    // R88l (finding 2, rate parity): 8 consecutive clear steps is 8/60 s = 133 ms at native 60 Hz but only
    // 67 ms at 120 Hz. The count now covers 133 ms of consecutive clear outer steps at the hand's measured
    // step length (the R88i rimSteps rule); unknown or implausible lengths keep the 60 Hz count of 8.
    const float stepSeconds=lease.lastOuterStepSeconds;
    const unsigned required=std::isfinite(stepSeconds)&&stepSeconds>.001f&&stepSeconds<.05f?
        std::max(8u,unsigned((8.f/60.f)/stepSeconds+.5f)):8u;
    if(++clearSteps[side]>=required)finish("hand-clear");
}
struct FreeHandPairDrive {
    uintptr_t world=0;
    uint64_t hand[2]{};
    Vec3 towardRight{};
    float lead=0.f,speed=0.f;
} freeHandPairDrive;
void prepareFreeHandPairDrive(void* world,float delta){
    freeHandPairDrive={};
    const auto* left=bodyLeases.find(bodyLeases.at(0));
    const auto* right=bodyLeases.find(bodyLeases.at(1));
    const auto now=GetTickCount64();
    if(!left||!right||left->world!=reinterpret_cast<uintptr_t>(world)||
       !targetTicks[0]||!targetTicks[1]||now-targetTicks[0]>100||now-targetTicks[1]>100||
       !handRequests[0].tracked||!handRequests[1].tracked||handRequests[0].retainedSafe||handRequests[1].retainedSafe||
       !currentHandPair204(reinterpret_cast<void*>(left->body),reinterpret_cast<void*>(right->body)))return;
    const auto* rightRaw=field<void*>(reinterpret_cast<void*>(right->body),0x2b8);
    if(!rightRaw)return;
    NewtonHandJoint::ContactPoints contacts;unsigned count=0;
    if(!handJoints[0].snapshotContactPoints(contacts,count))return;
    HandBodyState state[2];
    if(!handJoints[0].snapshot(state[0])||!handJoints[1].snapshot(state[1]))return;
    const Vec3 between=subtract(heldPosition(state[1].pose),heldPosition(state[0].pose));
    Vec3 normal{};
    for(unsigned i=0;i<count;++i)if(contacts[i].other==rightRaw){
        Vec3 next=contacts[i].normal;
        if(dot(next,between)<0)next={-next.x,-next.y,-next.z};
        normal=heldAdd(normal,next);
    }
    if(!unit(normal))return;
    const Vec3 tracked=subtract(heldPosition(handRequests[1].target),heldPosition(handRequests[0].target));
    const float lead=dot(subtract(between,tracked),normal);
    float speed=0;
    Matrix old[2];
    if(delta>=.001f&&delta<=.1f&&targetHistory[0].lastPose(old[0])&&targetHistory[1].lastPose(old[1])){
        const auto previous=subtract(heldPosition(old[1]),heldPosition(old[0]));
        speed=std::clamp(dot(subtract(previous,tracked),normal)/delta,-12.f,12.f);
    }
    freeHandPairDrive={left->world,{left->id,right->id},normal,lead,speed};
}
void prepareHandDrive(unsigned side,const HandBodyLease& lease,uint64_t step,float delta,bool active) {
    maintainReleasedHandExclusion(side,lease);
    maintainPumpHandExclusion353(side,lease);
    auto setSleep=[&](bool sleep) {
        if(sleep==handAsleep[side])return;
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_auto_sleep)(reinterpret_cast<void*>(lease.body),sleep);
        handAsleep[side]=sleep;
        log("Native hand idle state: id=%llu asleep=%d",static_cast<unsigned long long>(lease.id),sleep);
    };
    if(!active){handIdle[side].reset();targetHistory[side].reset();setSleep(false);return;}
    HandBodyState physical;
    if(!handJoints[side].snapshot(physical)){handJoints[side].park();return;}
    auto input=handRequests[side];input.physical=physical.pose;input.velocity=physical.velocity;input.omega=physical.omega;
    // Retain the reference's four-step contact hold across intermittent
    // manifolds; otherwise a resting hand can oscillate between servo laws.
    if(handJoints[side].hasContact())recoveryHold[side]=referenceHoldSteps(4,delta);
    if(recoveryHold[side])input.contact=true;
    const auto idle=handIdle[side].sample(lease.id,step,input);
    if(!idle.valid){handJoints[side].park();setSleep(false);targetHistory[side].reset();return;}
    if(idle.sleep)handJoints[side].zeroMotion();
    setSleep(idle.parked);
    if(idle.parked){handJoints[side].park();return;}
    if(idle.wake)targetHistory[side].reset();
    GestureMotionResume resumed;
    // The new body's first outer step is dormant; the next one is age one.
    // Expire after two steps and never replay motion across a contact or mode change.
    const unsigned gestureAge=step>1?static_cast<unsigned>(std::min<uint64_t>(step-1,3)):0;
    if(gestureMotion[side].consume(lease.epoch,lease.world,lease.id,gestureAge,input.target,delta,
                                 !input.contact&&handModes[side]==HandServoMode::Free,resumed)) {
        HandServoTarget ignored;
        targetHistory[side].reset();
        targetHistory[side].sample(lease.id,lease.body,step-1,resumed.history,delta,ignored);
        handJoints[side].resumeMotion(resumed.velocity,resumed.omega,resumed.restoreVelocity,resumed.restoreOmega);
        gestureResumeFlags[side]=(resumed.restoreVelocity?1u:0u)|(resumed.restoreOmega?2u:0u);
    }
    HandServoTarget target;
    if(!targetHistory[side].sample(lease.id,lease.body,step,input.target,delta,target)){handJoints[side].park();return;}
    const auto mode=handModes[side]==HandServoMode::PhysicalControl?HandServoMode::PhysicalControl:
        input.contact?HandServoMode::Contact:handModes[side];
    if(recoveryHold[side])--recoveryHold[side];
    const auto& pair=freeHandPairDrive;
    if(mode==HandServoMode::Contact&&pair.world==lease.world&&pair.hand[side]==lease.id){
        auto normal=pair.towardRight;
        if(side==1)normal={-normal.x,-normal.y,-normal.z};
        limitPeerHandClosing(target,normal,pair.lead,pair.speed);
    }
    // R37 debug 2b row 9 (tr-twohandprop r37u2g/r37e2b: a free hand pushed 15 cm into the chair the OTHER
    // hand holds was drawn 18.3 mm inside it on its physical body): the free hand's servo and the holding
    // hand's servo pressed the same contact against each other and the solver settled with the fingers
    // inside the prop. Limit inward point motion while leaving tangential motion and withdrawal free.
    if(side<2&&!gameplayHolds[side].body&&mode==HandServoMode::Contact &&
       (gameplayHolds[1-side].body || plainPropContacts.epoch==lease.epoch)){
        const auto* held=heldBodies.find(gameplayHolds[1-side].body);
        NewtonHandJoint::ContactPoints points;unsigned count=0;
        if(handJoints[side].snapshotContactPoints(points,count)){
            Vec3 into{};unsigned hits=0;bool peerContact=false;
            Vec3 freeVelocity=physical.velocity;
            bool limitedMomentum=false;
            const auto& holder=gameplayHolds[1-side];
            const bool seatedProp=held && holder.route.seated(lease.epoch,holder.body) &&
                !holder.inventoryOrigin && holder.weaponRecovery.phase()==RoundRecoveryPhase::Empty &&
                holder.roundRecovery.phase()==RoundRecoveryPhase::Empty;
            const Matrix toHand=inverseRigid(physical.pose);
            EntityIdentity supportOwner{};
            const bool supportingRevolver=held&&readyRevolverHand(1-side)&&scriptRevolverSupportReady(lease.epoch,side,supportOwner)&&
                supportOwner==gameplayHolds[1-side].semantic.entityID;
            const Vec3 root{physical.pose.m[3],physical.pose.m[7],physical.pose.m[11]};
            for(unsigned i=0;i<count;++i){
                // R37 fix pass 3 (group B, holsterpump r37v: a free hand reaching the held shotgun pressed
                // 45-60 mm into it with 16 contacts, its solver rolled back 6 times and the stock ring and
                // hammer left their commands by 21.9 / 20.8 mm): a jointed shotgun is ONE held prop, so a
                // contact on any of its other parts counts too; the fore-end slide (part 3) is excluded,
                // as its grip is authorized by solid contact (pump acquisition unchanged).
                const auto touched=reinterpret_cast<uintptr_t>(bodyData(points[i].other));
                if(!touched)continue;
                const bool peerProp=held&&held->wrapper&&(touched==held->wrapper||
                    (supportingRevolver&&weaponCollisionGroups247.same(held->wrapper,touched))||
                    heldShotgunPartExceptSlide(held->wrapper,touched));
                if(!peerProp&&!plainPropContacts.contains(lease.epoch,copyEntityIdentity(reinterpret_cast<const unsigned char*>(touched)+0x30)))continue;
                Vec3 n=points[i].normal;if(!unit(n))continue;
                if(dot(n,subtract(points[i].position,root))<0)n={-n.x,-n.y,-n.z};
                if(peerProp){
                    peerContact=true;
                    // A rotating wrist can advance one fingertip while the
                    // average of all contacts is stationary. Remove only each
                    // actual contact's inward point motion.
                    const auto point=points[i].position;
                    const Vec3 desired=transform(target.pose,transform(toHand,point));
                    const float inward=dot(subtract(desired,point),n);
                    if(inward>0){
                        target.pose.m[3]-=n.x*inward;target.pose.m[7]-=n.y*inward;target.pose.m[11]-=n.z*inward;
                    }
                    const float velocity=dot(target.velocity,n)+dot(cross(target.omega,subtract(point,root)),n);
                    if(velocity>0)target.velocity=subtract(target.velocity,scaled(n,velocity));
                    Vec3 surfaceVelocity,unusedOmega;
                    if(seatedProp && handJoints[1-side].motionAtPoint(point,surfaceVelocity,unusedOmega)){
                        const Vec3 spin=cross(physical.omega,subtract(point,root));
                        const float closing=dot(subtract(heldAdd(freeVelocity,spin),surfaceVelocity),n);
                        if(closing>0){freeVelocity=subtract(freeVelocity,scaled(n,closing));limitedMomentum=true;}
                    }
                    continue;
                }
                into={into.x+n.x,into.y+n.y,into.z+n.z};++hits;
            }
            if(limitedMomentum)handJoints[side].resumeMotion(freeVelocity,physical.omega,true,false);
            if(!peerContact&&hits&&unit(into)){
                Vec3 d{target.pose.m[3]-root.x,target.pose.m[7]-root.y,target.pose.m[11]-root.z};
                // A prop controlled by the other hand already has a driver.
                // Give it no extra inward shove from this hand. Keep the
                // normal pushing allowance when moving unheld props around.
                const float lead=dot(d,into),excess=lead-.01f;
                if(excess>0){
                    target.pose.m[3]-=into.x*excess;target.pose.m[7]-=into.y*excess;target.pose.m[11]-=into.z*excess;
                    static unsigned reports=0;
                    if(log&&reports++<24)log("Free hand press on contacted prop limited: side=%u leadMm=%.1f contacts=%u",side,lead*1000.f,hits);
                    const float vIn=dot(target.velocity,into);
                    if(vIn>0)target.velocity=subtract(target.velocity,scaled(into,vIn));
                }
            }
        }
    }
    // The other hand owns the resting pose of a seated prop. A previous-step
    // contact manifold is too late to prevent the approaching hand's first
    // impulse. Check its requested skin against that same attachment, keeping
    // a small contact depth for Newton and the normal acquisition signals.
    const unsigned holder=1-side;
    const auto& owned=gameplayHolds[holder];
    if(log&&privateContactTraceRequested()&&!gameplayHolds[side].body && owned.body &&
       owned.roundRecovery.phase()==RoundRecoveryPhase::Empty&&owned.weaponRecovery.phase()==RoundRecoveryPhase::Empty){
        static unsigned reports=0;
        if(reports++<2200)log("Private peer step: step=%llu side=%u mode=%u seated=%d why=%u inventory=%d tracked=%d current=(%g,%g,%g) target=(%g,%g,%g) speed=(%g,%g,%g)",
            static_cast<unsigned long long>(step),side,unsigned(mode),int(owned.route.seated(lease.epoch,owned.body)),seatWhy[holder],
            int(owned.inventoryOrigin),int(handRequests[holder].tracked),physical.pose.m[3],physical.pose.m[7],physical.pose.m[11],
            target.pose.m[3],target.pose.m[7],target.pose.m[11],physical.velocity.x,physical.velocity.y,physical.velocity.z);
    }
    if(!gameplayHolds[side].body && (mode==HandServoMode::Free||mode==HandServoMode::Contact) &&
       owned.body && !owned.releasePending && owned.epoch==lease.epoch && owned.world==lease.world &&
       !owned.inventoryOrigin && owned.roundRecovery.phase()==RoundRecoveryPhase::Empty &&
       owned.weaponRecovery.phase()==RoundRecoveryPhase::Empty && owned.route.seated(lease.epoch,owned.body) &&
       handRequests[holder].tracked){
        const auto* item=heldBodies.find(owned.body);
        Matrix gripTarget;Vec3 point;
        if(item&&item->epoch==lease.epoch&&item->world==lease.world &&
           owned.anchor.target(lease.epoch,owned.body,handRequests[holder].target,HeldTargetSource::Tracked,gripTarget,point)){
            void* world=reinterpret_cast<void*>(lease.world);
            FingerLinkContact contact;
            // At first contact the wrist can already be moving past its
            // target (the note replay measured 0.32 m/s with <1 mm of
            // target lead). Include that step of travel in the pair query.
            Matrix probe=target.pose;
            if(delta>.0001f&&delta<=.1f){
                // At the current speed a target just short of the skin can
                // already deliver a full-speed impact on the following step.
                // Look one additional step ahead, only in the direction of
                // travel. This query does not move the hand to the probe.
                const Vec3 actualStep=servoClampLength(scaled(physical.velocity,2.f*delta),.05f);
                Vec3 axis=actualStep;
                if(unit(axis)){
                    const float extra=dot(subtract(actualStep,subtract(heldPosition(target.pose),heldPosition(physical.pose))),axis);
                    if(extra>0&&extra<=.05f){
                        probe.m[3]+=axis.x*extra;probe.m[7]+=axis.y*extra;probe.m[11]+=axis.z*extra;
                    }
                }
            }
            const auto intersects=[&](const Matrix& candidate){
                return heldRenderHitsFreePeer(lease.epoch,holder,world,reinterpret_cast<void*>(item->wrapper),
                                              reinterpret_cast<void*>(item->raw),gripTarget,&candidate,&contact);
            };
            bool predicted=false;
            if(worldContains(world,0x20,item->wrapper)){
                // A controller can already be beyond a held sheet while the
                // solid wrist is still at its near face. Inspect one reachable
                // step before interrogating the far endpoint and its normal.
                if(delta>.0001f&&delta<=.1f){
                    const Vec3 travel=subtract(heldPosition(probe),heldPosition(physical.pose));
                    const float reach=heldLength(physical.velocity)*delta+
                        handServoLaw(mode).linear.acceleration*delta*delta;
                    if(heldLength(travel)>reach){
                        const Vec3 reachable=heldAdd(heldPosition(physical.pose),servoClampLength(travel,reach));
                        Matrix approach=probe;approach.m[3]=reachable.x;approach.m[7]=reachable.y;approach.m[11]=reachable.z;
                        if(intersects(approach)&&dot(travel,contact.normal)<0){probe=approach;predicted=true;}
                    }
                }
                if(!predicted)predicted=intersects(probe);
            }
            if(log && privateContactTraceRequested()){
                static unsigned samples=0;
                if(samples++<2500)log("Private peer prediction: step=%llu side=%u probe=(%g,%g,%g) attachment=(%g,%g,%g) touch=%d",
                    static_cast<unsigned long long>(step),side,probe.m[3],probe.m[7],probe.m[11],
                    gripTarget.m[3],gripTarget.m[7],gripTarget.m[11],int(predicted));
            }
            if(predicted){
                const Vec3 advance=subtract(heldPosition(probe),heldPosition(physical.pose));
                const float inward=-dot(advance,contact.normal);
                const float space=std::max(0.f,inward-contact.depth);
                // Approach the last few mm with diminishing normal speed.
                // A small contact allowance still lets the native hand touch
                // and acquire a prop. Tangential movement is unaffected.
                const float allowed=std::min(inward,space*.5f+.0005f);
                const float correction=inward-allowed;
                if(log&&privateContactTraceRequested()){
                    static unsigned reports=0;
                    if(reports++<450)log("Private peer hit: step=%llu side=%u depth=%g inward=%g correction=%g normal=(%g,%g,%g)",
                        static_cast<unsigned long long>(step),side,contact.depth,inward,correction,contact.normal.x,contact.normal.y,contact.normal.z);
                }
                if(correction>0){
                    const float targetLead=dot(subtract(heldPosition(probe),heldPosition(target.pose)),contact.normal);
                    const float targetCorrection=std::max(0.f,correction+targetLead);
                    target.pose.m[3]+=targetCorrection*contact.normal.x;
                    target.pose.m[7]+=targetCorrection*contact.normal.y;
                    target.pose.m[11]+=targetCorrection*contact.normal.z;
                    static const auto getVelocity=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetVelocity");
                    float objectVelocity[4]{};
                    if(getVelocity)getVelocity(reinterpret_cast<void*>(item->raw),objectVelocity);
                    const Vec3 carry{objectVelocity[0],objectVelocity[1],objectVelocity[2]};
                    if(getVelocity&&finite(carry)){
                        const float speed=dot(subtract(target.velocity,carry),contact.normal);
                        if(owned.chairShiftActive){
                            const float permitted=heldChairNormalSpeed(speed,targetCorrection,space,delta,handServoLaw(mode).linear);
                            target.velocity=heldAdd(target.velocity,scaled(contact.normal,permitted-speed));
                        }
                        else if(speed<0)target.velocity=subtract(target.velocity,scaled(contact.normal,speed));
                        // A drive target alone cannot remove the first impact
                        // from a hand that already has closing momentum. Allow
                        // exactly enough travel to reach the contacting skin.
                        if(delta>.0001f&&delta<=.1f){
                            const float remaining=std::max(0.f,allowed);
                            const float closing=-dot(subtract(physical.velocity,carry),contact.normal);
                            const float excess=closing-remaining/delta;
                            if(excess>0){
                                const Vec3 adjusted=heldAdd(physical.velocity,scaled(contact.normal,excess));
                                handJoints[side].resumeMotion(adjusted,physical.omega,true,false);
                            }
                        }
                    }
                }
            }
        }
    }
    handJoints[side].drive(target,mode);
}
void verifySolverRecovery(unsigned side,const HandBodyLease& lease,const HandSolverDecision& decision) {
    HandBodyState physical;
    if(!handJoints[side].snapshot(physical))return;
    const Matrix wrapper=field<Matrix>(reinterpret_cast<void*>(lease.body),0x48);
    float error=0;
    for(unsigned i=0;i<16;++i)error=std::max(error,std::max(std::fabs(physical.pose.m[i]-decision.state.pose.m[i]),std::fabs(wrapper.m[i]-decision.state.pose.m[i])));
    log("Native hand solver recovery verified: id=%llu transformError=%g velocitySquared=%g omegaSquared=%g rigid=%d",
        static_cast<unsigned long long>(lease.id),error,dot(physical.velocity,physical.velocity),dot(physical.omega,physical.omega),rigidMatrix(wrapper)&&rigidMatrix(physical.pose));
}
void stepLifetimeProbe(void* updatedWorld) {
    if(!lifetimeProbe)return;
    for(unsigned side=0;side<2;++side) {
        const auto ticket=lifetimeTickets[side];
        const auto* lease=bodyLeases.find(ticket);
        if(!lease||!lease->warmed||lease->world!=reinterpret_cast<uintptr_t>(updatedWorld))continue;
        HandIdleInput target;target.tracked=true;
        const float sign=side?1.f:-1.f;
        poseMatrix({0,std::sin(.1f*sign),0,std::cos(.1f*sign)},{.05f*sign,.03f,0},target.target);
        ++lifetimeSteps[side];
        if(idleProbe) {
            const unsigned move=std::min(10u,lifetimeSteps[side]>150?lifetimeSteps[side]-150:0u);
            target.target.m[3]+=.0002f*move;
            if(lifetimeSteps[side]>=200)target.curl[0]=.01f;
            if(lifetimeSteps[side]==149||lifetimeSteps[side]==158||lifetimeSteps[side]==199||lifetimeSteps[side]==201)
                log("Native hand idle probe sample: side=%u step=%u asleep=%d rows=%u",side,lifetimeSteps[side],handAsleep[side],handJoints[side].rowsSubmitted());
        }
        if(lifetimeSteps[side]<(idleProbe?260u:120u)+side) {
            if(!driveNativeHandBody(ticket,target,HandServoMode::Free)&&lifetimeSteps[side]==1)
                log("Native hand lifetime servo rejected: side=%u",side);
            continue;
        }
        void* world=reinterpret_cast<void*>(lease->world);
        void* body=reinterpret_cast<void*>(lease->body);
        const bool dormant=!field<unsigned char>(body,0x2b0);
        const Matrix physical=field<Matrix>(body,0x48);
        const Vec3 delta{physical.m[3]-target.target.m[3],physical.m[7]-target.target.m[7],physical.m[11]-target.target.m[11]};
        const Vec3 rotation=handRotationError(physical,target.target);
        const float positionError=std::sqrt(dot(delta,delta)),rotationError=std::sqrt(dot(rotation,rotation));
        log("Native hand lifetime servo: side=%u positionError=%g rotationError=%g rows=%u rejected=%u rigid=%d",
            side,positionError,rotationError,handJoints[side].rowsSubmitted(),handJoints[side].rejectedSubmissions(),rigidMatrix(physical));
        const auto shapes=field<uint64_t>(world,0x18),bodies=field<uint64_t>(world,0x28);
        void* newtonWorld=field<void*>(world,0x240);
        const int native=bodyCount(newtonWorld);
        const unsigned retiredShapeCount232=fittedHandPartCount229(appliedFits[side])+1;
        const bool released=releaseNativeHandBody(ticket);
        const bool balanced=released&&field<uint64_t>(world,0x18)+retiredShapeCount232==shapes&&
            field<uint64_t>(world,0x28)+1==bodies&&bodyCount(newtonWorld)+1==native;
        const bool staleRejected=!setNativeHandBodyContacts(ticket,true)&&!releaseNativeHandBody(ticket);
        log("Native hand lifetime probe: side=%u steps=%u dormant=%d released=%d balanced=%d staleRejected=%d",
            side,lifetimeSteps[side],dormant,released,balanced,staleRejected);
        lifetimeTickets[side]=0;
    }
}
template<class T>T procedure(HMODULE module,const char* name) {
    auto address=GetProcAddress(module,name);T value{};
    static_assert(sizeof(value)==sizeof(address));
    std::memcpy(&value,&address,sizeof(value));return value;
}
void injectSolverFault(const HandBodyLease& lease) {
    // Explicit diagnostic only: collision must be disabled for this update.
    // Inject after the outer solver returns and before its guarded snapshot;
    // the poisoned pose must never enter collision solving.
    void* wrapper=reinterpret_cast<void*>(lease.body);
    if(field<unsigned char>(wrapper,0x2b0))return;
    HMODULE module=GetModuleHandleW(L"Newton.dll");
    auto get=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
    auto set=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    auto omega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!get||!set||!omega)return;
    void* body=field<void*>(wrapper,0x2b8);float m[16]{},spike[4]{0,50,0,0};
    get(body,m);m[12]+=1;set(body,m);omega(body,spike);
    log("Native hand solver fault injected: id=%llu collisionDisabled=1",static_cast<unsigned long long>(lease.id));
}
using CreateBox=void* (*)(void*,const Vec3*,const Matrix*);
using CreateCapsule=void* (*)(void*,float,float,const Matrix*);
struct ShapeVector {void** begin;void** end;void** capacity;};
using CreateCompound=void* (*)(void*,const ShapeVector*);
using DestroyShape=void (*)(void*,void*);
void clearHealthContactProxy(unsigned part,bool teardown) {
    auto& proxy=healthContactProxies[part];
    if(proxy.body&&!teardown&&grabIntent.busy()) {
        proxy.retiring=true;
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(proxy.body,false);
        return;
    }
    const auto old=proxy;proxy={};
    if(old.body)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(old.world,old.body);
}
void clearFlareContactProxy(bool teardown) {
    if(flareContactProxy.body&&!teardown&&grabIntent.busy()) {
        // Native DestroyBody invalidates the global synchronous acquisition.
        // Stop contact now, but retire this unrelated helper only after that
        // scope unwinds. Do not weaken native body-destruction invalidation.
        flareContactProxy.retiring=true;
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(flareContactProxy.body,false);
        return;
    }
    const auto old=flareContactProxy;flareContactProxy={};
    // Registry is retired before destruction can reenter the bridge. The
    // world/body destruction hooks call this while ownership is still live.
    if(old.body)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(old.world,old.body);
}
bool shapeBounds(void* shape,void* world,float (&lo)[4],float (&hi)[4]) {
    if(!shape||field<void*>(shape,0x68)!=world)return false;
    auto collision=field<void*>(shape,0x118);if(!collision)return false;
    const Matrix unit=identity();
    bounds(collision,unit.m,lo,hi);
    for(unsigned i=0;i<3;++i)
        if(!std::isfinite(lo[i])||!std::isfinite(hi[i])||lo[i]>hi[i])return false;
    return true;
}
bool convexBounds(void* shape,float (&lo)[4],float (&hi)[4]) {
    // Same support-vertex policy as SOMA S26CT. CalculateAABB includes
    // broadphase padding; it cannot validate physical hand dimensions.
    const auto type=field<int>(shape,0x1c);
    if(type<1||type>4)return false;
    const auto collision=field<void*>(shape,0x118);
    for(unsigned a=0;a<3;++a) {
        float direction[4]{},vertex[4]{};direction[a]=1;
        support(collision,direction,vertex);hi[a]=vertex[a];
        direction[a]=-1;support(collision,direction,vertex);lo[a]=vertex[a];
        if(!std::isfinite(lo[a])||!std::isfinite(hi[a])||lo[a]>hi[a]||hi[a]-lo[a]>.6f)return false;
    }
    return true;
}
static unsigned fittedHandPartCount229(unsigned fitIndex,float margin){
    if(fitIndex>=4)return 0;unsigned count=5;
    for(const auto& link:metricHandFits[fitIndex].fingers){
        FittedCapsule229 fit;if(!fit.initialize(link.radius+margin,link.height,identity()))return 0;count+=fit.count;
    }
    return count;
}
static void* buildFittedHand229(void* world,unsigned fitIndex,const HandCollisionPose& pose,Vec3& extent,float margin){
    const auto& fit=metricHandFits[fitIndex];void* children[fittedHandPartCapacity229]{};unsigned made=0;
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    bool valid=true;
    for(unsigned i=0;i<5;++i){
        auto d=fit.palms[i].dimensions;
        d.x+=2*margin;d.y+=2*margin;d.z+=2*margin;
        const Matrix& placement=pose.palms[i];
        auto* child=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&d,&placement);
        if(!child){valid=false;break;}children[made++]=child;
    }
    if(valid)for(unsigned i=0;i<19;++i)
        if(!appendFittedCapsule229(world,fit.fingers[i].radius+margin,fit.fingers[i].height,pose.fingers[i],
            children,made,fittedHandPartCapacity229)){valid=false;break;}
    float lo[3]{INFINITY,INFINITY,INFINITY},hi[3]{-INFINITY,-INFINITY,-INFINITY};
    if(valid)for(unsigned i=0;i<made;++i){
        float lower[4]{},upper[4]{};
        if(field<void*>(children[i],0x68)!=world||!convexBounds(children[i],lower,upper)){valid=false;break;}
        for(unsigned a=0;a<3;++a){lo[a]=std::min(lo[a],lower[a]);hi[a]=std::max(hi[a],upper[a]);}
    }
    const Vec3 dimensions{hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2]};
    valid=valid&&finite(dimensions)&&dimensions.x>=.001f&&dimensions.y>=.001f&&dimensions.z>=.001f&&
        dimensions.x<=.6f&&dimensions.y<=.6f&&dimensions.z<=.6f&&made==fittedHandPartCount229(fitIndex,margin);
    if(valid){
        const ShapeVector vector{children,children+made,children+made};
        if(auto* root=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&vector)){extent=dimensions;return root;}
    }
    for(unsigned i=0;i<made;++i)destroy(world,children[i]);return nullptr;
}
// No production body yet: these shapes are exercised in a private native
// world before adding hand filtering, ownership and moving proxy lifetime.
void* createHealthTinDiscBox(void* world,const HealthTinDisc& disc,unsigned i) {
    const Vec3 dimensions{disc.height,2*disc.radius,2*disc.radius*.1316524976f};
    const float angle=i*3.14159265359f/12,c=std::cos(angle),s=std::sin(angle);
    Matrix offset=identity();
    offset.m[5]=c;offset.m[6]=-s;offset.m[9]=s;offset.m[10]=c;
    offset.m[3]=disc.centre.x;offset.m[7]=disc.centre.y;offset.m[11]=disc.centre.z;
    return reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&offset);
}
void* createHealthTinDisc(void* world,const HealthTinDisc& disc) {
    // Native capsule/cylinder queries miss some coincident and axial overlaps
    // (preserved in health-tin-contact-overlap-diagnostic-native-run.txt).
    // Twelve narrow diametric boxes cover the disc without changing its
    // thickness. Their maximum radial excess is r*(sec(pi/24)-1), <.4mm.
    void* children[12]{};unsigned made=0;
    for(unsigned i=0;i<12;++i) {
        auto* shape=createHealthTinDiscBox(world,disc,i);
        if(!shape)break;
        children[made++]=shape;
    }
    if(made==12) {
        const ShapeVector vector{children,children+made,children+made};
        if(auto* shape=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&vector))return shape;
    }
    for(unsigned i=0;i<made;++i)reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,children[i]);
    return nullptr;
}
void* createHealthTinShape(void* world) {
    void* children[36]{};unsigned made=0;
    for(const auto& wall:healthTinWalls) {
        auto* shape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&wall.size,&wall.frame);
        if(!shape)break;
        children[made++]=shape;
    }
    if(made==24)for(unsigned i=0;i<12;++i) {
        auto* bottom=createHealthTinDiscBox(world,healthTinBottom,i);
        if(!bottom)break;
        children[made++]=bottom;
    }
    if(made==36) {
        const ShapeVector vector{children,children+made,children+made};
        if(auto* shape=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&vector))return shape;
    }
    for(unsigned i=0;i<made;++i)reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,children[i]);
    return nullptr;
}
bool verifyPrivateHealthTinShape(void* world,unsigned cycle) {
    const auto before=field<uint64_t>(world,0x18);
    auto* tin=createHealthTinShape(world);
    auto* lid=createHealthTinDisc(world,healthTinLid);
    const auto& finger=metricHandFits[cycle%4].fingers[18];
    const Matrix unit=identity();
    auto* point=createFittedCapsule229(world,finger.radius,finger.height,&unit);
    bool passed=tin&&lid&&point;
    unsigned hits=0,clear=0,expectedHits=0,expectedClear=0;
    const auto query=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
    if(passed&&cycle==0) {
        float lo[4]{},hi[4]{};
        const bool bounds=shapeBounds(lid,world,lo,hi);
        log("Native tin lid bounds: valid=%d min=(%g,%g,%g) max=(%g,%g,%g) fingerRadius=%g fingerHeight=%g",
            bounds,lo[0],lo[1],lo[2],hi[0],hi[1],hi[2],finger.radius,finger.height);
        for(unsigned axis=0;axis<3;++axis)for(float offset:{-.02f,-.01f,-.001f,0.f,.001f,.01f,.02f}) {
            Matrix position=unit;
            position.m[3]=healthTinLid.centre.x;position.m[7]=healthTinLid.centre.y;position.m[11]=healthTinLid.centre.z;
            position.m[axis*4+3]+=offset;
            const auto full=queryNativePenetration(query,world,point,position,lid,unit);
            log("Native tin lid overlap diagnostic: axis=%u offset=%g query=%d reverse=%d manifoldValid=%d manifoldHit=%d depth=%g",
                axis,offset,int(queryNativePair(query,world,point,position,lid,unit)),
                int(queryNativePair(query,world,lid,unit,point,position)),full.valid,full.hit,full.depth);
        }
    }
    if(passed)for(unsigned transformIndex=0;transformIndex<3;++transformIndex) {
        Matrix frame=unit;
        if(transformIndex==1)poseMatrix({.3f,.4f,-.2f,.7f},{1.7f,-.4f,2.2f},frame);
        if(transformIndex==2)poseMatrix({-.5f,.2f,.6f,.1f},{-2.1f,.9f,-1.3f},frame);
        auto check=[&](void* shape,Vec3 position,ShapeQuery expected) {
            Matrix local=unit;local.m[3]=position.x;local.m[7]=position.y;local.m[11]=position.z;
            const auto result=queryNativePair(query,world,point,multiply(frame,local),shape,frame);
            if(expected==ShapeQuery::Hit){++expectedHits;if(result==expected)++hits;}
            else {++expectedClear;if(result==expected)++clear;}
            if(result!=expected)log("Native tin query mismatch: cycle=%u transform=%u point=(%g,%g,%g) expected=%d actual=%d",
                cycle,transformIndex,position.x,position.y,position.z,int(expected),int(result));
        };
        // Both wall centres and the seams must contact. Central cavity and
        // outward clearance are checked at the same angles.
        for(unsigned i=0;i<48;++i) {
            const float angle=i*6.28318530718f/48;
            const float c=std::cos(angle),s=std::sin(angle);
            const auto centre=healthTinBottom.centre;
            const float radius=healthTinBottom.radius+finger.radius-.0015f;
            check(tin,{-.015f,centre.y+c*radius,centre.z+s*radius},ShapeQuery::Hit);
            check(tin,{-.015f,centre.y+c*.02f,centre.z+s*.02f},ShapeQuery::Clear);
            check(tin,{-.015f,centre.y+c*.065f,centre.z+s*.065f},ShapeQuery::Clear);
        }
        check(tin,{0,healthTinBottom.centre.y,healthTinBottom.centre.z},ShapeQuery::Clear);
        check(tin,{-.074f,healthTinBottom.centre.y,healthTinBottom.centre.z},ShapeQuery::Clear);
        check(tin,healthTinBottom.centre,ShapeQuery::Hit);
        check(lid,healthTinLid.centre,ShapeQuery::Hit);
        for(unsigned axis=0;axis<3;++axis)for(float offset:{-.01f,-.001f,.001f,.01f}) {
            Vec3 position=healthTinLid.centre;
            if(axis==0)position.x+=offset;
            if(axis==1)position.y+=offset;
            if(axis==2)position.z+=offset;
            check(lid,position,ShapeQuery::Hit);
        }
        check(lid,{-.04f,healthTinLid.centre.y,healthTinLid.centre.z},ShapeQuery::Clear);
    }
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    if(point)destroy(world,point);
    if(lid)destroy(world,lid);
    if(tin)destroy(world,tin);
    const bool retired=field<uint64_t>(world,0x18)==before;
    passed=passed&&retired&&hits==expectedHits&&clear==expectedClear;
    log("Native private health tin shape: cycle=%u hits=%u/%u clear=%u/%u retired=%d passed=%d",
        cycle,hits,expectedHits,clear,expectedClear,retired,passed);
    return passed;
}
void* createFlareContactShape(void* world) {
    // Bunker factory verified at 72f590: native cylinders run along X.
    // Rotate each to plug-local Y, retaining the extracted metric centres.
    using Cylinder=void* (*)(void*,float,float,const Matrix*);
    void* children[16]{};unsigned made=0;
    for(const auto& band:flareContactBands) {
        Matrix offset=identity();offset.m[0]=0;offset.m[1]=-1;offset.m[4]=1;offset.m[5]=0;
        offset.m[3]=band.centre.x;offset.m[7]=band.centre.y;offset.m[11]=band.centre.z;
        auto* child=reinterpret_cast<Cylinder>(imageBase+bvr::retail::create_cylinder)(world,band.radius,band.height,&offset);
        if(!child)break;
        if(privateWorldActive&&made==0) {
            float lo[4]{},hi[4]{};shapeBounds(child,world,lo,hi);
            log("Native flare cylinder diagnostic: inputRadius=%g inputHeight=%g nativeRadius=%g nativeHeight=%g bounds=(%g,%g,%g)-(%g,%g,%g)",
                band.radius,band.height,field<float>(child,0x10),field<float>(child,0x14),lo[0],lo[1],lo[2],hi[0],hi[1],hi[2]);
            for(unsigned axis=0;axis<3;++axis){float direction[4]{},vertex[4]{};direction[axis]=1;support(field<void*>(child,0x118),direction,vertex);
                log("Native flare cylinder support: axis=%u vertex=(%g,%g,%g)",axis,vertex[0],vertex[1],vertex[2]);}
        }
        children[made++]=child;
    }
    if(made==16) {
        const ShapeVector vector{children,children+16,children+16};
        if(auto* shape=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&vector))return shape;
    }
    for(unsigned i=0;i<made;++i)reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,children[i]);
    return nullptr;
}
bool verifyPrivateFlareContactShape(void* world,unsigned cycle) {
    const auto before=field<uint64_t>(world,0x18);
    auto* shape=createFlareContactShape(world);if(!shape)return false;
    const Matrix unit=identity();
    const auto& finger=metricHandFits[cycle%4].fingers[18];
    Matrix fingerAxis=unit;fingerAxis.m[0]=0;fingerAxis.m[1]=-1;fingerAxis.m[4]=1;fingerAxis.m[5]=0;
    // Exercise the delivered fingertip collider, not a synthetic 1mm box:
    // the latter produced no contact even at the centre of the native plug.
    auto* point=createFittedCapsule229(world,finger.radius,finger.height,&fingerAxis);
    bool passed=point&&field<uint64_t>(world,0x18)==before+18;
    unsigned contacts=0,clear=0;
    if(point&&cycle==0) {
        float lo[4]{},hi[4]{};shapeBounds(shape,world,lo,hi);
        log("Native flare compound diagnostic: bounds=(%g,%g,%g)-(%g,%g,%g)",lo[0],lo[1],lo[2],hi[0],hi[1],hi[2]);
        for(unsigned i=0;i<8;++i) {
            Matrix p=unit;const auto& band=flareContactBands[8];p.m[7]=band.centre.y;p.m[3]=i*.002f;
            const auto query=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
            log("Native flare depth diagnostic: x=%g query=%d reverse=%d",p.m[3],int(queryNativePair(query,world,point,p,shape,unit)),int(queryNativePair(query,world,shape,unit,point,p)));
        }
        for(unsigned i=1;i<=4;++i) {
            Vec3 extent{.005f*i,.005f*i,.005f*i};
            auto* larger=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&extent,&unit);
            Matrix p=unit;p.m[7]=flareContactBands[8].centre.y;
            const auto query=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
            log("Native flare size diagnostic: extent=%g query=%d",extent.x,int(queryNativePair(query,world,larger,p,shape,unit)));
            reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,larger);
        }
    }
    if(point)for(const auto& band:flareContactBands)for(unsigned axis=0;axis<4;++axis) {
        Matrix surface=unit;
        const float dx=axis==0?1.f:axis==1?-1.f:0.f;
        const float dz=axis==2?1.f:axis==3?-1.f:0.f;
        surface.m[3]=band.centre.x+dx*(band.radius+finger.radius-.001f);
        surface.m[7]=band.centre.y;
        surface.m[11]=band.centre.z+dz*(band.radius+finger.radius-.001f);
        const auto query=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
        if(queryNativePair(query,world,point,surface,shape,unit)==ShapeQuery::Hit)++contacts;
        // Outside the entire plug, not merely outside this stepped band.
        surface.m[3]=band.centre.x+dx*(.014f+finger.radius);
        surface.m[11]=band.centre.z+dz*(.014f+finger.radius);
        if(queryNativePair(query,world,point,surface,shape,unit)==ShapeQuery::Clear)++clear;
    }
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    if(point)destroy(world,point);
    destroy(world,shape);
    const bool retired=field<uint64_t>(world,0x18)==before;
    passed=passed&&contacts==64&&clear==64&&retired;
    log("Native private flare plug shape: cycle=%u contacts=%u clear=%u retired=%d passed=%d",cycle,contacts,clear,retired,passed);
    return passed;
}
bool verifyPrivateFlareResponse(uint64_t epoch,void* world,unsigned fit,unsigned cycle,unsigned healthPart=0) {
    if(!privateWorldActive)return false;
    // The private physics suite executes during map loading. Its own response
    // body may run then; production proxies retain the interaction-state gate.
    // Never change the actual map state to admit a diagnostic body.
    struct ResponseScope {
        ResponseScope(){privateFlareResponseActive=true;}
        ~ResponseScope(){clearFlareContactProxy();clearHealthContactProxy(0);clearHealthContactProxy(1);privateFlareResponseActive=false;}
    } responseScope;
    const auto beforeShapes=field<uint64_t>(world,0x18),beforeBodies=field<uint64_t>(world,0x28);
    Matrix local[19];float curls[5]{};HandCollisionPose geometry;
    if(!freeHandPose(fit%2,curls,local)||!handCollisionPose(fit,local,geometry))return false;
    const auto ticket=createNativeHandBody(epoch,fit,world,local,identity());if(!ticket)return false;
    if(!beginNativePlayerBodies(epoch,world,0)||!endNativePlayerBodies(epoch))return false;
    worldUpdate(world,1.f/60);
    void* shape=healthPart==1?createHealthTinShape(world):
        healthPart==2?createHealthTinDisc(world,healthTinLid):createFlareContactShape(world);
    if(!shape)return false;
    ProbeName name;std::strcpy(name.text,"BVR_contact");name.length=11;
    auto* body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,shape,0.f);
    if(!body){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
    auto& contactProxy=healthPart?healthContactProxies[healthPart-1]:flareContactProxy;
    contactProxy={world,body,{},epoch,GetTickCount64()};
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::scriptable_set_saved)(body,false);
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_character_collision)(body,false);
    auto* raw=field<void*>(body,0x2b8);
    auto module=GetModuleHandleW(L"Newton.dll");
    using Transform=void (*)(const void*,const float*,int);
    const auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    if(!raw||!callback||!setMatrix||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback)return false;
    Matrix offset=identity();offset.m[3]=metricHandFits[fit].palms[0].dimensions.x*.5f+.008f;
    offset.m[7]=.009f;
    if(healthPart==1) {
        // Present the closed bottom to the palm; the hollow mouth points away.
        offset.m[0]=-1;offset.m[10]=-1;
        offset.m[3]=metricHandFits[fit].palms[0].dimensions.x*.5f+
            healthTinBottom.centre.x+healthTinBottom.height*.5f-.001f;
        offset.m[7]=-healthTinBottom.centre.y;offset.m[11]=healthTinBottom.centre.z;
    }
    if(healthPart==2) {
        offset.m[3]=metricHandFits[fit].palms[0].dimensions.x*.5f-
            healthTinLid.centre.x+healthTinLid.height*.5f-.001f;
        offset.m[7]=-healthTinLid.centre.y;offset.m[11]=-healthTinLid.centre.z;
    }
    const Matrix initial=multiply(geometry.palms[0],offset);
    unsigned contacts=0;float displacement=0;
    HandIdleInput target;target.tracked=true;
    for(unsigned step=0;step<80;++step) {
        Matrix pose=initial;
        // Native box-pair depth subtracts7.8125mm (audit/soma111/health867).
        // Health response must exercise positive depth, not incidental side
        // contacts during the original2mm stroke. This is a response/lifetime
        // fixture, not proof of zero visible penetration. Flare is unchanged.
        const float stroke=healthPart?.012f:.002f;
        if(step>=40)for(unsigned row=0;row<3;++row)pose.m[row*4+3]-=geometry.palms[0].m[row*4]*stroke*float(step-39)/40.f;
        float native[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[r*4+c]=pose.m[c*4+r];
        if(step==0||step>=40){setMatrix(raw,native);callback(raw)(raw,native,0);}
        contactProxy.stamp=GetTickCount64();
        if(!driveNativeHandBody(ticket,target,HandServoMode::Free)||!setNativeHandBodyContacts(ticket,true))return false;
        worldUpdate(world,1.f/60);
        if(contactProxy.body!=body){log("Native contact response lifetime rejected: healthPart=%u step=%u proxyRetired=1",healthPart,step);return false;}
        HandBodyState actual;if(!handJoints[fit%2].snapshot(actual))return false;
        if(handJoints[fit%2].hasContact())++contacts;
        const float d=std::sqrt(actual.pose.m[3]*actual.pose.m[3]+actual.pose.m[7]*actual.pose.m[7]+actual.pose.m[11]*actual.pose.m[11]);
        displacement=std::max(displacement,d);
    }
    if(healthPart)clearHealthContactProxy(healthPart-1);else clearFlareContactProxy();
    const bool released=releaseNativeHandBody(ticket);
    const bool balanced=field<uint64_t>(world,0x18)==beforeShapes&&field<uint64_t>(world,0x28)==beforeBodies;
    const bool response=fit%2==0?(contacts>0&&displacement>.0001f):(contacts==0&&displacement<.0001f);
    const bool passed=response&&released&&balanced;
    if(healthPart)log("Native private health response: part=%u cycle=%u side=%u contacts=%u displacement=%g released=%d balanced=%d passed=%d",
        healthPart,cycle,fit%2,contacts,displacement,released,balanced,passed);
    else log("Native private flare response: cycle=%u side=%u contacts=%u displacement=%g released=%d balanced=%d passed=%d",cycle,fit%2,contacts,displacement,released,balanced,passed);
    return passed;
}
bool configureBody(void* wrapper,void* body,const float (&extent)[3],const Matrix& pose,bool exerciseCollision) {
    HMODULE module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    auto getMatrix=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
    auto setMass=procedure<void (*)(const void*,float,float,float,float)>(module,"NewtonBodySetMassMatrix");
    auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    auto setLinear=procedure<void (*)(const void*,float)>(module,"NewtonBodySetLinearDamping");
    auto getLinear=procedure<float (*)(const void*)>(module,"NewtonBodyGetLinearDamping");
    auto setAngular=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetAngularDamping");
    auto getAngular=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetAngularDamping");
    auto getAutoSleep=procedure<int (*)(const void*)>(module,"NewtonBodyGetAutoSleep");
    auto getCCD=procedure<int (*)(const void*)>(module,"NewtonBodyGetContinuousCollisionMode");
    if(!callback||!setMatrix||!getMatrix||!setMass||!getMass||!setLinear||!getLinear||!setAngular||!getAngular||!getAutoSleep||!getCCD)return false;
    auto transformCallback=callback(body);
    if(reinterpret_cast<uintptr_t>(transformCallback)!=imageBase+bvr::retail::physics_transform_callback)return false;
    using Flag=void (*)(void*,bool);
    reinterpret_cast<Flag>(imageBase+bvr::retail::scriptable_set_saved)(wrapper,false); // native SetIsSaved
    reinterpret_cast<Flag>(imageBase+bvr::retail::physics_set_gravity)(wrapper,false); // native gravity flag + wake
    reinterpret_cast<Flag>(imageBase+bvr::retail::physics_set_character_collision)(wrapper,false); // character collision
    reinterpret_cast<Flag>(imageBase+bvr::retail::physics_set_auto_sleep)(wrapper,false); // native autosleep -> Newton
    reinterpret_cast<Flag>(imageBase+bvr::retail::physics_set_continuous_collision)(wrapper,true); // native continuous collision
    reinterpret_cast<Flag>(imageBase+bvr::retail::physics_set_collision)(wrapper,false); // no contacts during warm-up
    const bool dormant=!field<unsigned char>(wrapper,0x2b0);
    if(exerciseCollision)reinterpret_cast<Flag>(imageBase+bvr::retail::physics_set_collision)(wrapper,true);
    const bool active=field<unsigned char>(wrapper,0x2b0)!=0;
    float inertia[3];
    for(unsigned a=0;a<3;++a) {
        float b=extent[(a+1)%3],c=extent[(a+2)%3];
        inertia[a]=std::max(.00005f,.25f*(b*b+c*c)/12.f);
    }
    setMass(body,.25f,inertia[0],inertia[1],inertia[2]);
    setLinear(body,.15f);float damping[4]{.20f,.20f,.20f,0};setAngular(body,damping);
    float mass=0,actualI[3]{};getMass(body,&mass,&actualI[0],&actualI[1],&actualI[2]);
    float actualDamping[4]{};getAngular(body,actualDamping);
    bool properties=std::fabs(mass-.25f)<1e-6f&&std::fabs(getLinear(body)-.15f)<1e-6f&&
        !field<unsigned char>(wrapper,8)&&!field<unsigned char>(wrapper,0x2d4)&&!field<unsigned char>(wrapper,0x222)&&
        dormant&&(active==exerciseCollision)&&!getAutoSleep(body)&&getCCD(body)==1;
    for(unsigned a=0;a<3;++a)properties=properties&&std::fabs(actualI[a]-inertia[a])<1e-7f&&std::fabs(actualDamping[a]-.2f)<1e-6f;
    float native[16]{},observed[16]{};
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[r*4+c]=pose.m[c*4+r];
    setMatrix(body,native);
    // The callback belongs to HPL. Synchronize the wrapper and graph through
    // it, never by overwriting only the wrapper's cached matrix.
    transformCallback(body,native,0);getMatrix(body,observed);
    Matrix local=field<Matrix>(wrapper,0x48);float maximumError=0;
    for(unsigned i=0;i<16;++i) {
        if(!std::isfinite(observed[i])||!std::isfinite(local.m[i]))return false;
        maximumError=std::max(maximumError,std::max(std::fabs(native[i]-observed[i]),std::fabs(pose.m[i]-local.m[i])));
    }
    log("Native hand body configuration: properties=%d mass=%g inertia=(%g,%g,%g) nativeCallback=1 transformError=%g unsaved=%d",
        properties,mass,actualI[0],actualI[1],actualI[2],maximumError,!field<unsigned char>(wrapper,8));
    log("Native hand body collision settings: dormant=%d active=%d autoSleep=%d continuous=%d",
        dormant,active,getAutoSleep(body),getCCD(body));
    return properties&&maximumError<1e-5f;
}
bool verifyPrivateHeldFingers(void* world,unsigned cycle) {
    const unsigned fit=cycle%4;const auto unit=identity();
    struct QueryShapes {
        void* world;void* exact[19]{};void* guard[19]{};void* obstacle=nullptr;
        ~QueryShapes(){
            const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
            for(auto shape:exact)if(shape)destroy(world,shape);
            for(auto shape:guard)if(shape)destroy(world,shape);
            if(obstacle)destroy(world,obstacle);
        }
    } shapes{world};
    const auto create=createFittedCapsule229;
    for(unsigned i=0;i<19;++i){
        const auto& link=metricHandFits[fit].fingers[i];
        shapes.exact[i]=create(world,link.radius,link.height,&unit);
        shapes.guard[i]=create(world,link.radius+.0025f,link.height+.005f,&unit);
        if(!shapes.exact[i]||!shapes.guard[i]){log("Native private held finger shape failed: cycle=%u link=%u",cycle,i);return false;}
    }
    // Place a small obstacle at an actual authored middle-finger phalanx in
    // the half-closed pose, independently of the held-finger solver result.
    float half[19];std::fill(half,half+19,.5f);Matrix local[19];HandCollisionPose geometry;
    if(!jointHandPose(fit%2,half,local)||!handCollisionPose(fit,local,geometry)){log("Native private held finger geometry failed: cycle=%u",cycle);return false;}
    unsigned middle=0;while(middle<19&&handJointDefinitions[fit%2][middle].finger!=2)++middle;
    if(middle>=18)return false;++middle;
    Matrix obstaclePose=geometry.fingers[middle];Vec3 dimensions{.020f,.020f,.020f};
    shapes.obstacle=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&unit);
    if(!shapes.obstacle)return false;
    unsigned queries=0,invalidQueries=0;
    auto query=[&](uint32_t mask,const float (&curl)[19],HeldFingerSample& result){
        ++queries;int failure=0;
        const bool accepted=queryHeldFingerPose(reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision),world,fit,
            unit,curl,mask,shapes.exact,shapes.guard,shapes.obstacle,obstaclePose,result,&failure);
        if(!accepted&&++invalidQueries<=4)log("Native private held finger query invalid: cycle=%u query=%u stage=%d mask=%x",cycle,queries,failure,mask);
        return accepted;
    };
    float seed[19]{},raw[19],out[19]{};std::fill(raw,raw+19,1.f);
    HeldFingerSample latch;
    if(!query(0x7ffffu,seed,latch)){log("Native private held finger latch failed: cycle=%u",cycle);return false;}
    HeldFingers fingers;if(!fingers.seedWrap(1,1,fit%2,raw,query,out))return false;
    for(unsigned step=1;step<=120;++step)if(!fingers.update(1,1,step,raw,query,out))return false;
    HeldFingerSample settled;if(!query(0x7ffffu,out,settled)){log("Native private held finger settled query failed: cycle=%u",cycle);return false;}
    unsigned limited=0;bool depthBound=true;
    for(unsigned i=0;i<19;++i){
        const auto finger=handJointDefinitions[fit%2][i].finger;
        const float desired=finger==0?.78f:finger==1?.88f:1.f;
        if(out[i]<desired-.005f)++limited;
        depthBound=depthBound&&settled.depth[i]<=latch.depth[i]+.000751f;
    }
    float beforeOpen[19];std::copy(out,out+19,beforeOpen);
    std::fill(raw,raw+19,0.f);
    if(!fingers.update(1,1,121,raw,query,out))return false;
    // H558 intentionally retains stopped motion inside its .025 input noise
    // band. Deliberate opening must be immediate; this test must not require
    // that noise suppression itself be removed to reach exactly zero curl.
    bool opened=true;float residual=0;
    for(unsigned i=0;i<19;++i){
        opened=opened&&out[i]<=beforeOpen[i]&&out[i]<=.025f&&(beforeOpen[i]<=.025f||out[i]==0);
        residual=std::max(residual,out[i]);
    }
    log("Native private held fingers: cycle=%u fit=%u links=19 queries=%u limited=%u fixedDepth=%d opened=%d residual=%g seeded=1",cycle,fit,queries,limited,depthBound,opened,residual);
    return limited>0&&depthBound&&opened;
}
bool verifyPrivateHeldPairMotion(void* world,void* first,void* second,uint64_t firstTicket,uint64_t secondTicket,unsigned cycle) {
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto matrix=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
    const auto velocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto omega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    if(!matrix||!velocity||!omega)return false;
    const auto read=[&](void* wrapper,Matrix& pose) {
        const auto raw=field<void*>(wrapper,0x2b8);
        float values[16]{},v[4]{},w[4]{};matrix(raw,values);velocity(raw,v);omega(raw,w);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=values[c*4+r];
        return rigidMatrix(pose)&&finite(Vec3{v[0],v[1],v[2]})&&finite(Vec3{w[0],w[1],w[2]});
    };
    Matrix firstTarget,secondTarget;
    if(!read(first,firstTarget)||!read(second,secondTarget))return false;
    firstTarget.m[7]+=.12f;secondTarget.m[7]+=.12f;
    const Vec3 localPoint{.03f,.02f,0};const auto pointTarget=transform(secondTarget,localPoint);
    HeldServo primaryServo,survivorServo;
    const bool releasePrimary=cycle%2!=0;
    unsigned yields=0;
    float pairedPointError=0,pairedPrimaryError=0;
    // Consume the preceding single-impulse fixture before a new motor demand.
    worldUpdate(world,1.f/60);
    for(unsigned n=1;n<=240;++n) {
        if(n==121&&!replaceNativeHeldFlags(releasePrimary?0:1,nullptr,0))return false;
        const unsigned side=n<=120||!releasePrimary?0:1;
        const auto ticket=side?secondTicket:firstTicket;
        HeldServoInput demand;demand.dt=1.f/60;demand.target=side?secondTarget:firstTarget;
        HeldServoOutput motor;
        if(!driveNativeHeldBody(side,ticket,1,370+n,demand,side?survivorServo:primaryServo,motor)||motor.writeOmega)return false;
        if(n<=120) {
            HeldPointOutput point;
            if(!driveNativeHeldPoint(1,secondTicket,1,370+n,localPoint,pointTarget,{},point))return false;
            if(point.yielded)++yields;
        }
        worldUpdate(world,1.f/60);
        Matrix firstPose,secondPose;
        if(!read(first,firstPose)||!read(second,secondPose))return false;
        if(n==120) {
            pairedPointError=heldLength(subtract(transform(secondPose,localPoint),pointTarget));
            pairedPrimaryError=heldLength(subtract(heldPosition(firstPose),heldPosition(firstTarget)));
            if(pairedPointError>=.01f||pairedPrimaryError>=.005f) {
                log("Native private held pair failed during dual hold: cycle=%u pointError=%g primaryError=%g yields=%u",cycle,pairedPointError,pairedPrimaryError,yields);
                return false;
            }
        }
    }
    Matrix actual;
    if(!read(releasePrimary?second:first,actual))return false;
    const auto& target=releasePrimary?secondTarget:firstTarget;
    const float positionError=heldLength(subtract(heldPosition(actual),heldPosition(target)));
    const float rotationError=heldLength(heldRotationVector(actual,target));
    log("Native private held pair motion: cycle=%u steps=240 releasedPrimary=%d yields=%u pairedPointError=%g pairedPrimaryError=%g positionError=%g rotationError=%g passed=%d",cycle,releasePrimary,yields,pairedPointError,pairedPrimaryError,positionError,rotationError,positionError<.005f&&rotationError<.02f);
    if(positionError>=.005f||rotationError>=.02f)return false;
    // Restore both fixture claims for the subsequent destruction/flag tests.
    return replaceNativeHeldGraph(1,releasePrimary?0:1,world,releasePrimary?first:second,nullptr)==
        (releasePrimary?firstTicket:secondTicket);
}
bool verifyPrivateHeldForce(void* world,unsigned cycle) {
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMatrix=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
    const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    if(!getMatrix||!getVelocity||!getOmega||!getMass)return false;
    Vec3 dimensions{.06f,.10f,.08f};Matrix unit=identity();
    void* shape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&unit);
    if(!shape)return false;
    ProbeName name;std::strcpy(name.text,"BVR_held_probe");name.length=std::strlen(name.text);
    const float expectedMass=cycle%2?.5f:8.f;
    void* body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,shape,expectedMass);
    if(!body){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::scriptable_set_saved)(body,false);
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_gravity)(body,false);
    const auto raw=field<void*>(body,0x2b8);
    if(!raw||bodyData(raw)!=body)return false;
    {
        // Value-only entity header exercises deferred-removal admission against
        // a real native body list. Never execute engine entity methods, update
        // physics or retain a lifetime ticket while this header is attached.
        uint8_t ownerHeader[0x611]{};
        void* ownerSlot=static_cast<char*>(body)+0x290;
        struct RestoreOwner {void* slot;void* saved;~RestoreOwner(){std::memcpy(slot,&saved,sizeof(saved));}} restore{ownerSlot,field<void*>(body,0x290)};
        void* header=ownerHeader;std::memcpy(ownerSlot,&header,sizeof(header));HeldGraph ownerGraph;
        if(!captureNativeHeldGraph(world,body,ownerHeader,ownerGraph)||ownerGraph.count!=1)return false;
        ownerHeader[0x610]=1;
        if(captureNativeHeldGraph(world,body,ownerHeader,ownerGraph)||ownerGraph.count)return false;
        log("Native private held pending owner: cycle=%u liveAccepted=1 pendingRejected=1 bodyStillPresent=1 valueHeaderOnly=1",cycle);
    }
    HeldServo servo;HeldServoInput input;input.epoch=1;input.body=1;input.dt=1.f/60;
    if(!poseMatrix({0,.05f,0,.9987492f},{.08f,.04f,.03f},input.target))return false;
    const bool halfTurn=cycle%4>=2;
    if(halfTurn&&!poseMatrix(cycle%2?Quat{1,0,0,0}:Quat{0,1,0,0},{.08f,.04f,.03f},input.target))return false;
    float initialMass=0;Vec3 initialInertia;
    getMass(raw,&initialMass,&initialInertia.x,&initialInertia.y,&initialInertia.z);
    if(std::fabs(initialMass-expectedMass)>.00001f)return false;
    const unsigned firstSide=cycle%2;
    auto driveTicket=replaceNativeHeldGraph(1,firstSide,world,body,nullptr);
    if(!driveTicket)return false;
    if(nativeAnalogRolesIdle(firstSide))return false;
    log("Native analog role admission870: cycle=%u side=%u heldGraphBlocks=1",cycle,firstSide);
    auto snapshot=[&](){
        float matrix[16]{},velocity[4]{},omega[4]{};
        getMatrix(raw,matrix);getVelocity(raw,velocity);getOmega(raw,omega);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)input.physical.m[r*4+c]=matrix[c*4+r];
        input.velocity={velocity[0],velocity[1],velocity[2]};input.omega={omega[0],omega[1],omega[2]};
        getMass(raw,&input.mass,&input.inertia.x,&input.inertia.y,&input.inertia.z);
        return rigidMatrix(input.physical)&&finite(input.velocity)&&finite(input.omega)&&
            input.mass==initialMass&&input.inertia.x==initialInertia.x&&input.inertia.y==initialInertia.y&&input.inertia.z==initialInertia.z;
    };
    for(unsigned step=1;step<=360;++step) {
        if(!snapshot())return false;input.step=step;HeldServoOutput output;
        if(step==120&&replaceNativeHeldGraph(1,1-firstSide,world,body,nullptr)!=driveTicket)return false;
        if(step==240&&!replaceNativeHeldFlags(firstSide,nullptr,0))return false;
        const unsigned driveSide=step<240?firstSide:1-firstSide;
        if(!driveNativeHeldBody(driveSide,driveTicket,1,step,input,servo,output)||output.writeOmega)return false;
        const Vec3 appliedForce=field<Vec3>(body,0x30c),appliedTorque=field<Vec3>(body,0x318);
        HeldServoOutput duplicate;
        if(driveNativeHeldBody(driveSide,driveTicket,1,step,input,servo,duplicate)||
           driveNativeHeldBody(1-driveSide,driveTicket,1,step,input,servo,duplicate))return false;
        if(step==360){
            const auto old=driveTicket;
            if(!replaceNativeHeldFlags(driveSide,nullptr,0))return false;
            driveTicket=replaceNativeHeldGraph(1,driveSide,world,body,nullptr);
            HeldServo fresh;
            if(!driveTicket||driveTicket==old||driveNativeHeldBody(driveSide,driveTicket,1,step,input,fresh,duplicate)||
               driveNativeHeldBody(driveSide,driveTicket,1,step+1,input,fresh,duplicate))return false;
        }
        if(std::memcmp(&appliedForce,static_cast<char*>(body)+0x30c,sizeof(Vec3))||
           std::memcmp(&appliedTorque,static_cast<char*>(body)+0x318,sizeof(Vec3)))return false;
        worldUpdate(world,input.dt);
    }
    if(!snapshot())return false;
    const float positionError=heldLength(subtract(heldPosition(input.physical),heldPosition(input.target)));
    const float rotationError=heldLength(heldRotationVector(input.physical,input.target));
    const bool passed=positionError<.002f&&rotationError<.01f;
    log("Native private held force: cycle=%u mass=%g positionError=%g rotationError=%g trueAngle=1 halfTurn=%d propertiesUnchanged=1 passed=%d",cycle,expectedMass,positionError,rotationError,halfTurn,passed);
    if(!passed)return false;
    if(!replaceNativeHeldFlags(1-firstSide,nullptr,0)||heldBodies.find(driveTicket))return false;
    if(!nativeAnalogRolesIdle(0)||!nativeAnalogRolesIdle(1))return false;
    log("Native analog role release870: cycle=%u bothIdle=1",cycle);
    log("Native private held drive: cycle=%u steps=360 duplicateRejected=1 secondaryRejected=1 nativeProperties=1 existingPrimaryRetained=1 survivorPromoted=1 reacquireRejected=1",cycle);
    // Two diagnostic bodies exercise shared flag ownership, independently of
    // the connected-graph discovery which is not enabled for gameplay yet.
    void* siblingShape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&unit);
    if(!siblingShape)return false;
    std::strcpy(name.text,"BVR_held_aux");name.length=std::strlen(name.text);
    void* sibling=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,siblingShape,1.f);
    if(!sibling){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,siblingShape);return false;}
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::scriptable_set_saved)(sibling,false);
    // Exercise the real HPL body/joint lists and endpoint getters. No physics
    // update occurs while the temporary diagnostic graph is assembled.
    HeldGraph graph;
    if(!captureNativeHeldGraph(world,body,nullptr,graph)||graph.count!=1||graph.joints||graph.mass!=expectedMass)return false;
    const auto topologyTicket=replaceNativeHeldGraph(1,0,world,body,nullptr);
    if(!topologyTicket)return false;
    Vec3 pivot{},pin{0,1,0};
    const auto createJoint=reinterpret_cast<void* (*)(void*,const ProbeName*,const Vec3*,const Vec3*,void*,void*)>(imageBase+bvr::retail::create_joint);
    const auto destroyJoint=reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::destroy_joint);
    std::strcpy(name.text,"BVR_graph_link");name.length=std::strlen(name.text);
    void* link=createJoint(world,&name,&pivot,&pin,body,sibling);if(!link)return false;
    HeldServoOutput topologyOutput;HeldServo topologyServo;
    const Vec3 beforeTopologyForce=field<Vec3>(body,0x30c),beforeTopologyTorque=field<Vec3>(body,0x318);
    if(driveNativeHeldBody(0,topologyTicket,1,361,input,topologyServo,topologyOutput)||
       std::memcmp(&beforeTopologyForce,static_cast<char*>(body)+0x30c,sizeof(Vec3))||
       std::memcmp(&beforeTopologyTorque,static_cast<char*>(body)+0x318,sizeof(Vec3)))return false;
    if(!replaceNativeHeldFlags(0,nullptr,0))return false;
    log("Native private held topology: cycle=%u addedUnclaimedRejected=1 accumulatorsUnchanged=1",cycle);
    if(!captureNativeHeldGraph(world,body,nullptr,graph)||graph.count!=2||graph.joints!=1||graph.mass!=expectedMass+1)return false;
    void* fixedShape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&unit);
    if(!fixedShape)return false;
    std::strcpy(name.text,"BVR_graph_fixed");name.length=std::strlen(name.text);
    void* fixed=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,fixedShape,0.f);
    if(!fixed){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,fixedShape);return false;}
    std::strcpy(name.text,"BVR_graph_pin");name.length=std::strlen(name.text);
    void* anchor=createJoint(world,&name,&pivot,&pin,fixed,sibling);if(!anchor)return false;
    if(!captureNativeHeldGraph(world,body,nullptr,graph)||graph.count!=2||graph.staticAnchors!=1||graph.joints!=2)return false;
    HeldGraph rejected;
    if(captureNativeHeldGraph(world,fixed,nullptr,rejected)||rejected.count)return false;
    destroyJoint(world,link);
    if(!captureNativeHeldGraph(world,body,nullptr,graph)||graph.count!=1||graph.joints||graph.staticAnchors)return false;
    if(!captureNativeHeldGraph(world,sibling,nullptr,graph)||graph.count!=1||graph.joints!=1||graph.staticAnchors!=1)return false;
    destroyJoint(world,anchor);reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,fixed);
    log("Native private held graph: cycle=%u connected=2 fixedAnchors=1 staticSeedRejected=1 severed=1",cycle);
    const uint8_t authored=uint8_t(cycle%4),siblingAuthored=uint8_t((cycle+1)%4);
    const auto setFlags=[&](void* wrapper,uint8_t flags){
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_gravity)(wrapper,bool(flags&HeldGravity));
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_character_collision)(wrapper,bool(flags&HeldCharacterCollision));
    };
    const auto readFlags=[](void* wrapper){return uint8_t((field<uint8_t>(wrapper,0x2d4)?HeldGravity:0)|
        (field<uint8_t>(wrapper,0x222)?HeldCharacterCollision:0));};
    setFlags(body,authored);setFlags(sibling,siblingAuthored);
    const auto primaryTicket=heldBodies.admit(1,reinterpret_cast<uintptr_t>(world),reinterpret_cast<uintptr_t>(body),reinterpret_cast<uintptr_t>(raw),0);
    const auto siblingRaw=field<void*>(sibling,0x2b8);
    if(!siblingRaw||bodyData(siblingRaw)!=sibling)return false;
    const auto siblingTicket=heldBodies.admit(1,reinterpret_cast<uintptr_t>(world),reinterpret_cast<uintptr_t>(sibling),reinterpret_cast<uintptr_t>(siblingRaw),0);
    if(!primaryTicket||!siblingTicket)return false;
    auto& flags=heldFlags;HeldFlagChanges changes;
    HeldFlagRequest invalid[2]{{primaryTicket,3,authored},{UINT64_MAX,3,3}};
    const auto rejectedRevision=touchRevision;
    if(replaceNativeHeldFlags(0,invalid,2)||flags.owned(primaryTicket)||readFlags(body)!=authored||readFlags(sibling)!=siblingAuthored)return false;
    if(touchRevision!=rejectedRevision)return false;
    std::strcpy(name.text,"BVR_graph_hold");name.length=std::strlen(name.text);
    link=createJoint(world,&name,&pivot,&pin,body,sibling);if(!link)return false;
    if(replaceNativeHeldGraph(1,0,world,body,nullptr)!=primaryTicket||readFlags(body)||readFlags(sibling))return false;
    if(touchRevision==rejectedRevision)return false;
    const Vec3 siblingForceBefore=field<Vec3>(sibling,0x30c),siblingTorqueBefore=field<Vec3>(sibling,0x318);
    HeldServo siblingServo;HeldServoOutput siblingOutput;
    // Flag ownership alone must not let the primary drive a sibling segment.
    if(driveNativeHeldBody(0,siblingTicket,1,362,input,siblingServo,siblingOutput))return false;
    if(replaceNativeHeldGraph(1,1,world,sibling,nullptr)!=siblingTicket)return false;
    // The distinct sibling is now a real second anchor, but it still must not
    // emit a second orientation motor through the full-servo entry point.
    if(driveNativeHeldBody(1,siblingTicket,1,362,input,siblingServo,siblingOutput)||
       std::memcmp(&siblingForceBefore,static_cast<char*>(sibling)+0x30c,sizeof(Vec3))||
       std::memcmp(&siblingTorqueBefore,static_cast<char*>(sibling)+0x318,sizeof(Vec3)))return false;
    float pointPoseBefore[16]{},pointPoseAfter[16]{},pointVelocityBefore[4]{},pointVelocityAfter[4]{},pointOmegaBefore[4]{},pointOmegaAfter[4]{};
    const auto pointRaw=field<void*>(sibling,0x2b8);
    const auto setPointOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    const auto setPointCOM=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetCentreOfMass");
    if(!setPointOmega||!setPointCOM)return false;
    const bool expectYield=cycle%2!=0;
    if(expectYield){const float runaway[4]{0,25,0,0};setPointOmega(pointRaw,runaway);}
    else {
        const float displacedCOM[4]{.01f,0,0,0},turning[4]{0,0,1,0};
        setPointCOM(pointRaw,displacedCOM);setPointOmega(pointRaw,turning);
    }
    getMatrix(pointRaw,pointPoseBefore);getVelocity(pointRaw,pointVelocityBefore);getOmega(pointRaw,pointOmegaBefore);
    HeldPointOutput pointResult,duplicatePoint;
    if(!driveNativeHeldPoint(1,siblingTicket,1,362,{.03f,.02f,0},{.04f,.02f,0},{},pointResult)||
       pointResult.yielded!=expectYield||heldLength(pointResult.deltaVelocity)>.30001f)return false;
    // Independent identity-pose oracle: w=(0,0,1), r=(.02,.02,0)
    // gives point velocity=(-.02,.02,0), desired velocity=(.14,0,0).
    if(!expectYield&&heldLength(subtract(pointResult.deltaVelocity,{.16f,-.02f,0}))>.00001f)return false;
    getMatrix(pointRaw,pointPoseAfter);getVelocity(pointRaw,pointVelocityAfter);getOmega(pointRaw,pointOmegaAfter);
    if(std::memcmp(pointPoseBefore,pointPoseAfter,sizeof(pointPoseBefore))||
       std::memcmp(&siblingForceBefore,static_cast<char*>(sibling)+0x30c,sizeof(Vec3))||
       std::memcmp(&siblingTorqueBefore,static_cast<char*>(sibling)+0x318,sizeof(Vec3))||
       driveNativeHeldPoint(1,siblingTicket,1,362,{.03f,.02f,0},{.04f,.02f,0},{},duplicatePoint)||
       driveNativeHeldPoint(0,primaryTicket,1,362,{},{},{},duplicatePoint))return false;
    if(expectYield) {
        if(std::memcmp(pointVelocityBefore,pointVelocityAfter,3*sizeof(float))||
           std::memcmp(pointOmegaBefore,pointOmegaAfter,3*sizeof(float)))return false;
        const float stopped[4]{};setPointOmega(pointRaw,stopped);
    } else if(!(pointVelocityAfter[0]>0)||!finite(Vec3{pointVelocityAfter[0],pointVelocityAfter[1],pointVelocityAfter[2]})||
              !finite(Vec3{pointOmegaAfter[0],pointOmegaAfter[1],pointOmegaAfter[2]}))return false;
    const float resetCOM[4]{};setPointCOM(pointRaw,resetCOM);
    log("Native private held secondary point: cycle=%u bounded=1 yielded=%d matrixUnchanged=1 accumulatorsUnchanged=1 duplicateRejected=1 primaryRejected=1 centreOfMassChecked=1",cycle,expectYield);
    if(!verifyPrivateHeldPairMotion(world,body,sibling,primaryTicket,siblingTicket,cycle))return false;
    if(!replaceNativeHeldFlags(1,nullptr,0))return false;
    log("Native private held anchor authority: cycle=%u unselectedSiblingRejected=1 secondaryMotorRejected=1 accumulatorsUnchanged=1",cycle);
    destroyJoint(world,link);
    if(replaceNativeHeldGraph(1,1,world,sibling,nullptr)!=siblingTicket)return false;
    const bool deleted=cycle%2!=0;
    if(deleted){reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,body);body=nullptr;if(heldBodies.find(primaryTicket))return false;}
    if(!replaceNativeHeldFlags(0,nullptr,0)||readFlags(sibling)||(body&&readFlags(body)!=authored))return false;
    if(heldBodies.find(primaryTicket)||!heldBodies.find(siblingTicket))return false;
    setFlags(sibling,3);flags.reassert(siblingTicket,readFlags(sibling),changes);
    if(!applyHeldFlagChanges(changes)||readFlags(sibling))return false;
    if(!replaceNativeHeldFlags(1,nullptr,0)||readFlags(sibling)!=siblingAuthored||heldBodies.find(siblingTicket))return false;
    log("Native private held transaction: cycle=%u invalidRejected=1 atomic=1 releasedCollected=1 sharedRetained=1 revisionInvalidated=1",cycle);
    log("Native private held flags: cycle=%u authored=%u siblingAuthored=%u primaryDeleted=%d shared=1 restored=1 reasserted=1",cycle,authored,siblingAuthored,deleted);
    reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,sibling);
    if(body)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,body);
    if(heldBodies.find(primaryTicket)||heldBodies.find(siblingTicket))return false;
    log("Native private held lifetimes: cycle=%u primary=%llu sibling=%llu destroyHooks=1 retired=1",cycle,
        static_cast<unsigned long long>(primaryTicket),static_cast<unsigned long long>(siblingTicket));
    return true;
}
#include "gun_index_world.inc"
#include "private_mesh_shape.inc"
#include "private_gun_index_sweep.inc"
#include "private_gun_aim_space.inc"
#include "private_gun_index_commit.inc"
bool verifyPrivateBodyShapeReplacement(void* world,unsigned cycle) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_NATIVE_SHAPE_PROBE",flag,4)!=1||flag[0]!=L'1')return true;
    if(!privateWorldActive||physicsDepth||destructionDepth||!world)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto setMass=procedure<void (*)(const void*,float,float,float,float)>(module,"NewtonBodySetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    const auto setCOM=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetCentreOfMass");
    const auto getMatrix=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
    const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    const auto getCollision=procedure<const void* (*)(const void*)>(module,"NewtonBodyGetCollision");
    if(!getMass||!setMass||!getCOM||!setCOM||!getMatrix||!getVelocity||!getOmega||!setVelocity||!setOmega||!getCollision||!bounds)return false;
    const auto shapesBefore=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
    const int nativeBefore=bodyCount(field<void*>(world,0x240));
    Vec3 extent{.08f,.1f,.12f};Matrix pose=identity();pose.m[3]=.17f;pose.m[7]=.29f;pose.m[11]=-.31f;
    const auto create=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box);
    auto* shape=create(world,&extent,&pose);
    if(!shape)return false;
    ProbeName name;
    auto* wrapper=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,shape,.25f);
    if(!wrapper){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
    auto* raw=field<void*>(wrapper,0x2b8);
    const float dimensions[]{extent.x,extent.y,extent.z};
    if(!raw||!configureBody(wrapper,raw,dimensions,pose,false))return false;
    if(field<uintptr_t>(wrapper,0)!=imageBase+bvr::retail::physics_body_vtable||
       field<uintptr_t>(reinterpret_cast<void*>(field<uintptr_t>(wrapper,0)),0x88)!=imageBase+bvr::retail::physics_body_set_shape)return false;
    const float requestedCOM[4]{.012f,-.004f,.002f,0},requestedV[4]{.1f,.2f,-.3f,0},requestedW[4]{-.3f,.2f,.1f,0};
    setCOM(raw,requestedCOM);setVelocity(raw,requestedV);setOmega(raw,requestedW);
    float mass=0,inertia[3]{},center[4]{},matrix[16]{},velocity[4]{},omega[4]{};
    getMass(raw,&mass,&inertia[0],&inertia[1],&inertia[2]);getCOM(raw,center);
    getMatrix(raw,matrix);getVelocity(raw,velocity);getOmega(raw,omega);
    const auto shapeFlags=[](void* p){return unsigned(field<uint8_t>(p,8))|
        (unsigned(field<uint8_t>(p,0x2d4))<<8)|(unsigned(field<uint8_t>(p,0x222))<<16)|(unsigned(field<uint8_t>(p,0x2b0))<<24);};
    const auto flags=shapeFlags(wrapper);
    bool nativePropertiesChanged=false;
    for(unsigned step=0;step<8;++step) {
        const Vec3 size{.05f+.003f*step,.11f,.07f};Matrix offset=identity();offset.m[3]=.02f+.002f*step;
        auto* next=create(world,&size,&offset);
        if(!next||next==shape)return false;
        // Native assignment consumes this fresh shape. Never inspect the old
        // shape after its reference is released, even to check its refcount.
        reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_body_set_shape)(wrapper,next);
        shape=next;
        float nextMass=0,nextI[3]{},nextCOM[4]{},observed[16]{},v[4]{},w[4]{};
        getMass(raw,&nextMass,&nextI[0],&nextI[1],&nextI[2]);getCOM(raw,nextCOM);
        for(unsigned i=0;i<3;++i)nativePropertiesChanged=nativePropertiesChanged||std::fabs(nextI[i]-inertia[i])>1e-7f||std::fabs(nextCOM[i]-center[i])>1e-6f;
        setCOM(raw,center);setMass(raw,mass,inertia[0],inertia[1],inertia[2]);
        getMatrix(raw,observed);getVelocity(raw,v);getOmega(raw,w);
        bool same=field<void*>(wrapper,0x2b8)==raw&&field<void*>(wrapper,0x130)==shape&&field<int>(shape,0x64)==1&&shapeFlags(wrapper)==flags&&
            worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper))&&field<uint64_t>(world,0x18)==shapesBefore+1&&
            field<uint64_t>(world,0x28)==bodiesBefore+1&&bodyCount(field<void*>(world,0x240))==nativeBefore+1;
        for(unsigned i=0;i<16;++i)same=same&&std::isfinite(observed[i])&&std::fabs(observed[i]-matrix[i])<1e-6f;
        for(unsigned i=0;i<3;++i)same=same&&std::isfinite(v[i])&&std::isfinite(w[i])&&std::fabs(v[i]-velocity[i])<1e-6f&&std::fabs(w[i]-omega[i])<1e-6f;
        const Matrix unit=identity();float lower[4]{},upper[4]{},expectedLower[4]{},expectedUpper[4]{};
        bounds(getCollision(raw),unit.m,lower,upper);bounds(field<void*>(shape,0x118),unit.m,expectedLower,expectedUpper);
        for(unsigned i=0;i<3;++i)same=same&&std::isfinite(lower[i])&&std::isfinite(upper[i])&&std::fabs(lower[i]-expectedLower[i])<1e-6f&&std::fabs(upper[i]-expectedUpper[i])<1e-6f;
        getMass(raw,&nextMass,&nextI[0],&nextI[1],&nextI[2]);getCOM(raw,nextCOM);
        same=same&&std::fabs(nextMass-mass)<1e-6f;
        for(unsigned i=0;i<3;++i)same=same&&std::fabs(nextI[i]-inertia[i])<1e-7f&&std::fabs(nextCOM[i]-center[i])<1e-6f;
        if(!same)return false;
    }
    reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,wrapper);
    const bool balanced=nativePropertiesChanged&&field<uint64_t>(world,0x18)==shapesBefore&&field<uint64_t>(world,0x28)==bodiesBefore&&bodyCount(field<void*>(world,0x240))==nativeBefore;
    log("Native private body shape replacement: cycle=%u swaps=8 sameBody=1 nativeCollisionBounds=1 motionPreserved=1 massCOMRestored=1 propertiesChanged=%d balanced=%d passed=%d",cycle,nativePropertiesChanged,balanced,balanced);
    return balanced;
}
#include "private_hand_retention.inc"
bool verifyPrivateHandShapeReplacement(uint64_t epoch,unsigned fit,uint64_t ticket,void* world,HandIdleInput& target,unsigned cycle) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_NATIVE_SHAPE_PROBE",flag,4)!=1||flag[0]!=L'1')return true;
    const unsigned side=fit%2;
    const auto* lease=bodyLeases.find(ticket);
    if(!privateWorldActive||physicsDepth||destructionDepth||!lease||!lease->warmed||
       lease->epoch!=epoch||lease->world!=reinterpret_cast<uintptr_t>(world)||gameplayHolds[side].body||handJoints[side].hasContact())return false;
    discardCandidate(side);discardFingerQueries(side);
    const auto shapesBefore=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
    auto* wrapper=reinterpret_cast<void*>(lease->body);auto* raw=field<void*>(wrapper,0x2b8);
    Matrix original[19],curled[19];std::memcpy(original,appliedLocal[side],sizeof(original));
    const float curls[5]{.5f,.5f,.5f,.5f,.5f};
    if(!freeHandPose(side,curls,curled))return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto setMass=procedure<void (*)(const void*,float,float,float,float)>(module,"NewtonBodySetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    const auto setCOM=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetCentreOfMass");
    if(!getMass||!setMass||!getCOM||!setCOM)return false;
    const auto submissions=handJoints[side].rowsSubmitted();
    for(unsigned phase=0;phase<2;++phase) {
        const auto& local=phase?original:curled;
        HandBodyState before;
        if(!handJoints[side].snapshot(before))return false;
        Vec3 extent;auto* next=createNativeHandShape(epoch,fit,world,local,extent);
        if(!next)return false;
        // Clear-space native fixture only. A production change still needs a
        // swept index path, staged publication and cancellation/rollback.
        if(queryNativeHandShape(epoch,world,next,before.pose,side)!=ShapeQuery::Clear){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,next);return false;}
        float mass=0,inertia[3]{},center[4]{};
        getMass(raw,&mass,&inertia[0],&inertia[1],&inertia[2]);getCOM(raw,center);
        reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_body_set_shape)(wrapper,next);
        setCOM(raw,center);setMass(raw,mass,inertia[0],inertia[1],inertia[2]);
        if(!++touchRevision)++touchRevision;
        contactVisual[side].reset();gripEdges[side].reset();inventoryGripEdges[side].reset();
        HandBodyState instant;
        if(!handJoints[side].snapshot(instant)||std::memcmp(&before,&instant,sizeof(before))||
           field<void*>(wrapper,0x2b8)!=raw||field<void*>(wrapper,0x130)!=next||field<int>(next,0x64)!=1)return false;
        // No display/script consumer runs between the replacement and this
        // complete physics step inside this private synchronous fixture.
        if(!driveNativeHandBody(ticket,target,HandServoMode::Free))return false;
        worldUpdate(world,1.f/60);
        std::memcpy(appliedLocal[side],local,sizeof(original));
        for(unsigned step=0;step<12;++step){
            target.target.m[3]+=.001f;
            if(!driveNativeHandBody(ticket,target,HandServoMode::Free))return false;
            worldUpdate(world,1.f/60);
        }
        HandBodyState observed;Matrix observedLocal[19];bool warm=false;
        if(!readNativeHandBody(ticket,observed,observedLocal,warm)||!warm||
           std::memcmp(local,observedLocal,sizeof(original))||!rigidMatrix(observed.pose)||
           std::fabs(observed.pose.m[3]-target.target.m[3])>.01f||handJoints[side].rejectedSubmissions()||
           !bodyLeases.find(ticket)||bodyLeases.find(ticket)->body!=reinterpret_cast<uintptr_t>(wrapper))return false;
    }
    const bool passed=handJoints[side].rowsSubmitted()>submissions&&field<uint64_t>(world,0x18)==shapesBefore&&field<uint64_t>(world,0x28)==bodiesBefore;
    log("Native private hand shape replacement: cycle=%u swaps=2 sameLease=1 liveJointStepped=1 motionPreserved=1 oldPoseRestored=1 balanced=%d passed=%d",cycle,passed,passed);
    return passed;
}
#include "private_inventory_pose.inc"
#include "private_hand_pair_204.inc"
// Individual hand leases can retire while their query geometry is still owned
// by the world. Compare allocation counts at equivalent idle-cache boundaries.
static bool retirePrivateIdleFingerQueries(void* world) {
    if(!privateWorldActive)return false;
    for(unsigned side=0;side<2;++side) {
        const auto& queries=fingerQueries[side];
        if(queries.world!=world)continue;
        if(queries.ticket||bodyLeases.at(side))return false;
        discardFingerQueries(side);
    }
    return true;
}
bool verifyPrivateContactWorld(uint64_t epoch,void* liveWorld) {
    if(physicsDepth||destructionDepth||bodyLeases.at(0)||bodyLeases.at(1))return false;
    wchar_t trapOption[4]{};
    const bool trapInvalid=GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",trapOption,4)==1&&trapOption[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_TRAP_INVALID",trapOption,4)==1&&trapOption[0]==L'1';
    // Explicit private-process diagnostic only: stop at the first invalid SSE
    // operation instead of allowing its NaN to propagate to the safety rollback.
    // The factory constructs Newton but does not initialize HPL's scene job
    // buffers. Native SetWorld (38b240), normally reached through 379600,
    // owns that second phase. In particular, +1d8 is uninitialized until then
    // and the base destructor frees it. Borrow only the live scene/job system;
    // never replace its +110 physics-world owner with our diagnostic world.
    void* scene=liveWorld?field<void*>(liveWorld,0xd8):nullptr;
    if(!scene||field<void*>(scene,0x110)!=liveWorld||!field<void*>(scene,0xe0))return false;
    struct DiagnosticScope {
        void* handler=AddVectoredExceptionHandler(1,privateWorldException);
        int64_t savedDisplayTime=lastHandDisplayTime;
        unsigned savedCsr=_mm_getcsr();
        DiagnosticScope(){privateWorldActive=true;}
        ~DiagnosticScope(){privateFlagFailures=0;NewtonHandJoint::diagnoseInvalidArithmetic(false);_mm_setcsr(savedCsr);privateWorldActive=false;setNativeHandDisplayTime(savedDisplayTime);if(handler)RemoveVectoredExceptionHandler(handler);}
    } diagnostics;
    if(!diagnostics.handler)return false;
    NewtonHandJoint::diagnoseInvalidArithmetic(trapInvalid);
    unsigned cycles=64;char cycleOption[16]{};
    const DWORD cycleLength=GetEnvironmentVariableA("BUNKER_VR_CONTACT_WORLD_CYCLES",cycleOption,sizeof(cycleOption));
    if(cycleLength&&cycleLength<sizeof(cycleOption)) {
        char* end=nullptr;const auto requested=std::strtoul(cycleOption,&end,10);
        if(end&&!*end&&requested>=4&&requested<=1024&&requested%4==0)cycles=static_cast<unsigned>(requested);
    }
    log("Native private contact suite starting: cycles=%u scene=%p",cycles,scene);
    bool flareTeardownPassed=true,allCyclesPassed232=true;
    for(unsigned cycle=0;cycle<cycles;++cycle) {
        const char* stage232="world-setup";
        const auto runCycle232=[&]()->bool {
        const unsigned fit=cycle%4;
        if(bodyLeases.at(0)||bodyLeases.at(1))return false;
        void* world=reinterpret_cast<void* (*)()>(imageBase+bvr::retail::physics_create_private_world)();
        if(!world)return false;
        reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_world_set_scene)(world,scene);
        // Normal native destructor owns every remaining body, joint and shape,
        // including early failure paths and the outstanding-body teardown test.
        struct WorldOwner {
            void* world;bool& result;unsigned cycle;uint64_t pending=0;
            ~WorldOwner(){
                reinterpret_cast<WorldDestroy>(imageBase+bvr::retail::physics_world_destroy)(world,1);
                if(pending){
                    const bool retired=!flareContactProxy.body&&!healthContactProxies[0].body&&!healthContactProxies[1].body&&
                        !grabIntent.read(pending)&&!bodyLeases.at(0)&&!bodyLeases.at(1);
                    result=result&&retired;grabIntent.finish(pending);
                    log("Native private flare teardown: cycle=%u pendingScope=1 retired=%d",cycle,retired);
                    log("Native private health teardown: cycle=%u parts=2 pendingScope=1 retired=%d",cycle,retired);
                }
            }
        } owner{world,flareTeardownPassed,cycle};
        if(field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return false;
        if(field<void*>(world,0xd8)!=scene||field<int>(world,0x1d0)<=0||!field<void*>(world,0x1d8)||field<void*>(scene,0x110)!=liveWorld)return false;
        stage232="free-hand-recovery";if(!verifyPrivateFreeHandRecovery(epoch,world,fit,cycle))return false;
        stage232="hand-pair";if(!verifyPrivateHandPair204(epoch,world,cycle))return false;
        stage232="index-tree";if(!verifyPrivateGunIndexTree(world,cycle))return false;
        stage232="index-sweep";if(!verifyPrivateGunIndexSweep(world,cycle))return false;
        stage232="index-commit";if(!verifyPrivateGunIndexCommit(world,cycle))return false;
        stage232="body-shape-replacement";if(!verifyPrivateBodyShapeReplacement(world,cycle))return false;
        stage232="health-tin";if(!verifyPrivateHealthTinShape(world,cycle))return false;
        stage232="flare-plug";if(!verifyPrivateFlareContactShape(world,cycle))return false;
        stage232="held-force";if(!verifyPrivateHeldForce(world,cycle))return false;
        stage232="held-fingers";if(!verifyPrivateHeldFingers(world,cycle))return false;
        stage232="body-and-query-controls";
        if(!retirePrivateIdleFingerQueries(world))return false;
        const auto shapesBefore=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
        const int nativeBefore=bodyCount(field<void*>(world,0x240));
        Matrix local[19],unit=identity();float curls[5]{};
        if(!freeHandPose(fit%2,curls,local))return false;
        auto ticket=createNativeHandBody(epoch,fit,world,local,unit);
        if(!ticket)return false;
        Vec3 dimensions{.2f,2,2};Matrix offset=identity();offset.m[3]=.5f;
        // Offset belongs to the shape. Static body remains at the origin.
        void* shape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&offset);
        if(!shape)return false;
        ProbeName wallName;std::strcpy(wallName.text,"BVR_wall_probe");wallName.length=14;
        void* wall=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&wallName,shape,0);
        if(!wall){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::scriptable_set_saved)(wall,false);
        const auto* queryLease=bodyLeases.find(ticket);
        if(!queryLease)return false;
        void* handShape=field<void*>(reinterpret_cast<void*>(queryLease->body),0x130);
        const auto pairQuery=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
        Matrix intersect=identity();intersect.m[3]=.4f;
        Matrix separated=identity();separated.m[3]=-2.f;
        const auto hit=queryNativePair(pairQuery,world,handShape,intersect,shape,unit);
        const auto clear=queryNativePair(pairQuery,world,handShape,separated,shape,unit);
        log("Native private shape query: cycle=%u fit=%u hit=%d clear=%d",cycle,fit,hit==ShapeQuery::Hit,clear==ShapeQuery::Clear);
        if(hit!=ShapeQuery::Hit||clear!=ShapeQuery::Clear)return false;
        const auto worldQuery=reinterpret_cast<NativeWorldCollision>(imageBase+bvr::retail::world_collision);
        void* queryBody=reinterpret_cast<void*>(queryLease->body);
        const auto worldHit=queryHeldWorld(worldQuery,world,handShape,intersect,queryBody);
        const auto worldClear=queryHeldWorld(worldQuery,world,handShape,separated,queryBody);
        const auto ignoreWall=[](void* context,void* body){return context==body?HeldObstacle::Ignore:HeldObstacle::Solid;};
        const auto worldIgnored=queryHeldWorld(worldQuery,world,handShape,intersect,queryBody,ignoreWall,wall);
        log("Native private held world query: cycle=%u hit=%d clear=%d ignored=%d pushFinite=%d",cycle,
            worldHit.state==ShapeQuery::Hit,worldClear.state==ShapeQuery::Clear,
            worldIgnored.state==ShapeQuery::Clear,finite(worldHit.push));
        if(worldHit.state!=ShapeQuery::Hit||worldClear.state!=ShapeQuery::Clear||worldIgnored.state!=ShapeQuery::Clear)return false;
        const auto heldQuery=[&](const Matrix& pose){return queryHeldWorld(worldQuery,world,handShape,pose,queryBody);};
        Matrix clearEnd=separated;clearEnd.m[3]+=.1f;
        const auto sweepClear=sweepHeldTarget(separated,clearEnd,false,heldQuery);
        Matrix approach=intersect;approach.m[3]-=.2f;
        const auto sweepBlocked=sweepHeldTarget(approach,intersect,false,heldQuery);
        const auto handBlocked=sweepHeldTarget(separated,clearEnd,true,heldQuery);
        log("Native private held sweep: cycle=%u clear=%d blocked=%d handBlocked=%d invalid=%d",cycle,
            sweepClear.clear,!sweepBlocked.clear,!handBlocked.clear&&handBlocked.queries==0,
            sweepClear.invalid||sweepBlocked.invalid||handBlocked.invalid);
        if(!sweepClear.clear||sweepBlocked.clear||handBlocked.clear||sweepClear.invalid||sweepBlocked.invalid||handBlocked.invalid)return false;
        if(!beginNativePlayerBodies(epoch,world,0)||!endNativePlayerBodies(epoch))return false;
        worldUpdate(world,1.f/60); // Dormant warm-up, no steering or contacts.
        // Fixed-root regression: isolate finger wake from camera/head motion.
        // Every finger must wake the native parked joint, including ring/little
        // fingers that do not change the controller squeeze action.
        HandIdleInput stationary;stationary.tracked=true;
        bool fingerWake=true;
        for(unsigned finger=0;finger<5;++finger) {
            for(unsigned rest=0;rest<60;++rest) {
                if(!driveNativeHandBody(ticket,stationary,HandServoMode::Free))return false;
                worldUpdate(world,1.f/60);
            }
            const auto parkedRows=handJoints[fit%2].rowsSubmitted();
            if(!driveNativeHandBody(ticket,stationary,HandServoMode::Free))return false;
            worldUpdate(world,1.f/60);
            fingerWake=fingerWake&&handAsleep[fit%2]&&handJoints[fit%2].rowsSubmitted()==parkedRows;
            stationary.curl[finger]=.3f;
            if(!driveNativeHandBody(ticket,stationary,HandServoMode::Free))return false;
            worldUpdate(world,1.f/60);
            fingerWake=fingerWake&&!handAsleep[fit%2]&&handJoints[fit%2].rowsSubmitted()>parkedRows;
            HandBodyState wakeState;
            if(!handJoints[fit%2].snapshot(wakeState))return false;
            for(unsigned k=0;k<16;++k)fingerWake=fingerWake&&std::fabs(wakeState.pose.m[k]-unit.m[k])<1e-5f;
        }
        log("Native private stationary finger wake: cycle=%u fingers=5 passed=%d",cycle,fingerWake);
        if(!fingerWake)return false;
        float visualInput[5]{.13f,.27f,.42f,.61f,.83f},visualSeed[5]{},visualOutput[5]{};
        const auto shapesBeforeVisual=field<uint64_t>(world,0x18);
        if(!readNativeHandFingers(ticket,visualInput,visualSeed,visualOutput))return false;
        const auto shapesAfterVisual=field<uint64_t>(world,0x18);
        // 19 logical query roots; each short union owns3 additional leaves.
        const unsigned fingerWrapperCount229=25+3*((fittedHandPartCount229(fit)-24)/2);
        bool visualFree=fingerQueries[fit%2].clearMask==31&&fingerQueries[fit%2].pairs==0;
        for(unsigned f=0;f<5;++f)visualFree=visualFree&&visualInput[f]==visualOutput[f];
        visualInput[2]=.97f; // New XR input on the SAME physics boundary.
        if(!readNativeHandFingers(ticket,visualInput,visualOutput,visualSeed))return false;
        const bool cachedFingerShapes229=shapesAfterVisual==shapesBeforeVisual+fingerWrapperCount229&&field<uint64_t>(world,0x18)==shapesAfterVisual;
        visualFree=visualFree&&visualSeed[2]==.97f&&cachedFingerShapes229;
        Matrix capsuleAtWall=identity();capsuleAtWall.m[3]=.4f;
        const auto boundaryContact229=queryNativeContact(pairQuery,world,fingerQueries[fit%2].shapes[0],capsuleAtWall,shape,unit);
        // Independent shipped-Newton four-fit fixture231: fit1has a small
        // positive cylinder depth; the other three have only zero depths.
        const bool boundaryContract231=boundaryContact229.hit&&
            (fit==1?(boundaryContact229.valid&&boundaryContact229.depth>0):!boundaryContact229.valid)&&
            queryNativePair(pairQuery,world,fingerQueries[fit%2].shapes[0],capsuleAtWall,shape,unit)==ShapeQuery::Hit;
        // Keep unknown zero-depth contact obstructed, then exercise a real
        // positive manifold at the independently verified penetrating pose.
        capsuleAtWall.m[3]=.41f;
        const auto capsuleContact=queryNativeContact(pairQuery,world,fingerQueries[fit%2].shapes[0],capsuleAtWall,shape,unit);
        const bool contactProtocol=capsuleContact.valid&&capsuleContact.hit&&capsuleContact.depth>0;
        log("Native private continuous fingers: cycle=%u freeImmediate=%d cachedShapes=%d manifold=%d",cycle,visualFree,cachedFingerShapes229,contactProtocol);
        log("Native private finger fixture231: cycle=%u logicalRoots=19 ownedWrappers=%u allocationDelta=%llu boundaryContract=%d boundaryPositive=%d",cycle,fingerWrapperCount229,static_cast<unsigned long long>(shapesAfterVisual-shapesBeforeVisual),boundaryContract231,boundaryContact229.valid);
        if(!visualFree||!contactProtocol||!boundaryContract231)return false;
        const bool scanHit=queryNativeHandShape(epoch,world,handShape,intersect)==ShapeQuery::Hit;
        const bool scanClear=queryNativeHandShape(epoch,world,handShape,separated)==ShapeQuery::Clear;
        log("Native private world shape scan: cycle=%u hit=%d clear=%d",cycle,scanHit,scanClear);
        if(!scanHit||!scanClear)return false;
        // Clearance must follow the same native collision-enable flag as
        // simulation. Re-enable at the same pose and require the hit again.
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(wall,false);
        const bool disabledClear=queryNativeHandShape(epoch,world,handShape,intersect)==ShapeQuery::Clear;
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(wall,true);
        const bool enabledHit=queryNativeHandShape(epoch,world,handShape,intersect)==ShapeQuery::Hit;
        log("Native private collision flag scan: cycle=%u disabledClear=%d enabledHit=%d",cycle,disabledClear,enabledHit);
        if(!disabledClear||!enabledHit)return false;
        // A temporary scoped wall tests the exact proxy routing shared by
        // clearance and Newton overlap. Native filters remain authoritative.
        flareContactProxy={world,wall,{},epoch,GetTickCount64()};
        const bool plugLeft=queryNativeHandShape(epoch,world,handShape,intersect,0)==ShapeQuery::Hit;
        const bool plugRight=queryNativeHandShape(epoch,world,handShape,intersect,1)==ShapeQuery::Clear;
        const bool plugUnspecified=queryNativeHandShape(epoch,world,handShape,intersect)==ShapeQuery::Clear;
        auto* rawHand=field<void*>(queryBody,0x2b8);auto* rawWall=field<void*>(wall,0x2b8);
        const bool oldContacts=field<unsigned char>(queryBody,0x2b0)!=0;
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(queryBody,true);
        const bool nativePair=originalOverlap(nullptr,rawHand,rawWall,0)!=0;
        const bool scopedPair=handOverlap(nullptr,rawHand,rawWall,0)!=0;
        const bool reversedPair=handOverlap(nullptr,rawWall,rawHand,0)!=0;
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(queryBody,oldContacts);
        flareContactProxy={}; // Wall remains owned by this private fixture.
        const bool filterPassed=plugLeft&&plugRight&&plugUnspecified&&nativePair&&
            scopedPair==(fit%2==0)&&reversedPair==scopedPair;
        log("Native private flare contact filter: cycle=%u left=%d right=%d unspecified=%d native=%d pair=%d reverse=%d passed=%d",
            cycle,plugLeft,plugRight,plugUnspecified,nativePair,scopedPair,reversedPair,filterPassed);
        if(!filterPassed)return false;
        stage232="candidate-cache";
        const auto shapesBeforeCandidate=field<uint64_t>(world,0x18);
        const unsigned candidateShapeCount232=fittedHandPartCount229(fit)+fittedHandPartCount229(fit,.003f)+2;
        if(prepareNativeHandPose(ticket,fit,local)!=ShapeQuery::Clear)return false;
        const bool candidateAllocated=field<uint64_t>(world,0x18)==shapesBeforeCandidate+candidateShapeCount232;
        for(unsigned retry=0;retry<32;++retry)if(prepareNativeHandPose(ticket,fit,local)!=ShapeQuery::Clear)return false;
        // Invalid input must not reuse or retire the last valid compound, even
        // when the only changed component is NaN (ordered epsilon checks miss it).
        Matrix invalidLocal[19];std::memcpy(invalidLocal,local,sizeof(local));
        invalidLocal[0].m[3]=NAN;
        if(prepareNativeHandPose(ticket,fit,invalidLocal)!=ShapeQuery::Invalid||
           prepareNativeHandPose(ticket,fit,local)!=ShapeQuery::Clear)return false;
        const bool candidateReused=field<uint64_t>(world,0x18)==shapesBeforeCandidate+candidateShapeCount232;
        log("Native private candidate cache: cycle=%u allocated=%d reused=%d",cycle,candidateAllocated,candidateReused);
        if(!candidateAllocated||!candidateReused)return false;
        stage232="contact-history";
        HandIdleInput target;target.tracked=true;target.target.m[3]=.8f;
        unsigned contactSteps=0,visualBridges=0,touchSteps=0,gripEdgeCount=0,sourceHeldReads=0;float largestX=0;
        for(unsigned i=0;i<360;++i) {
            const int64_t displayTime=1000000000ll+int64_t(i)*16666667ll;
            setNativeHandDisplayTime(displayTime);
            if(!driveNativeHandBody(ticket,target,HandServoMode::Free)||!setNativeHandBodyContacts(ticket,true))return false;
            sampleNativeHandGrip(ticket,1,displayTime,true,(i>=100&&i<150)||i>=200?1.f:0.f);
            // Authored-item continuity must never mint an ordinary world-grab
            // edge. Exercise deliberately different press/release boundaries.
            sampleNativeInventoryGrip(ticket,7,displayTime,true,i>=50&&i<175?1.f:0.f);
            if(i==100||i==200) {
                NativeHandPressIdentity early;
                if(!readNativeHandPressIdentity(ticket,early)||early.press!=displayTime||
                   early.processedPrediction!=displayTime-16666667ll||early.consumed)return false;
            }
            worldUpdate(world,1.f/60);
            uint64_t inventoryGeneration=0;int64_t inventoryPress=0;
            const bool inventoryHeld=inventoryGripEdges[fit%2].heldIdentity(ticket,GetTickCount64(),inventoryGeneration,inventoryPress);
            if(inventoryHeld!=(i>=50&&i<175)||
               (inventoryHeld&&(inventoryGeneration!=7||inventoryPress!=1000000000ll+50ll*16666667ll))||
               (!inventoryHeld&&(inventoryGeneration||inventoryPress)))return false;
            const auto gripStep=nativeHandPhysicsStep(ticket);
            const auto gripEdge=readNativeHandGripEdge(ticket,gripStep);
            if(bool(gripEdge)!=(i==100||i==200))return false;
            const auto firstPress=1000000000ll+100ll*16666667ll;
            const auto secondPress=1000000000ll+200ll*16666667ll;
            if(nativeHandGripHolding(ticket,1,firstPress)!=(i>=100&&i<150)||
               nativeHandGripHolding(ticket,1,secondPress)!=(i>=200)||
               nativeHandGripHolding(ticket,2,firstPress)||nativeHandGripHolding(ticket+1,1,firstPress))return false;
            if(gripEdge) {
                ++gripEdgeCount;
                if(gripEdge!=displayTime||readNativeHandGripEdge(ticket,gripStep-1))return false;
                if(i==100&&(!consumeNativeHandGripEdge(ticket,gripStep,gripEdge)||
                   consumeNativeHandGripEdge(ticket,gripStep,gripEdge)||readNativeHandGripEdge(ticket,gripStep)))return false;
                // The second edge is intentionally missed. Next step MUST expire it.
            }
            NativeHandPressIdentity sourceIdentity,again,invalid;
            const auto unchangedEdge=readNativeHandGripEdge(ticket,gripStep);
            const bool sourceHeld=readNativeHandPressIdentity(ticket,sourceIdentity);
            if(sourceHeld!=((i>=100&&i<150)||i>=200)||
               readNativeHandPressIdentity(ticket,again)!=sourceHeld)return false;
            if(sourceHeld){
                ++sourceHeldReads;const auto expectedPress=i>=200?secondPress:firstPress;
                if(sourceIdentity.epoch!=epoch||sourceIdentity.world!=reinterpret_cast<uintptr_t>(world)||
                   sourceIdentity.hand!=ticket||sourceIdentity.step!=gripStep||sourceIdentity.inputGeneration!=1||
                   sourceIdentity.press!=expectedPress||again.press!=expectedPress||again.inputGeneration!=1||
                   sourceIdentity.processedPrediction!=displayTime||again.processedPrediction!=displayTime||
                   sourceIdentity.consumed!=(i<150)||again.consumed!=sourceIdentity.consumed)return false;
            }else if(sourceIdentity.epoch||sourceIdentity.world||sourceIdentity.hand||sourceIdentity.step||
                     sourceIdentity.inputGeneration||sourceIdentity.press||sourceIdentity.processedPrediction||sourceIdentity.consumed)return false;
            invalid.epoch=UINT64_MAX;invalid.processedPrediction=INT64_MAX;invalid.consumed=true;
            if(readNativeHandPressIdentity(ticket+1,invalid)||invalid.epoch||invalid.world||invalid.hand||
               invalid.step||invalid.inputGeneration||invalid.press||invalid.processedPrediction||invalid.consumed||
               readNativeHandGripEdge(ticket,gripStep)!=unchangedEdge)return false;
            HandBodyState actualBefore,actualAfter;
            if(!handJoints[fit%2].snapshot(actualBefore))return false;
            Matrix presentation=actualBefore.pose;
            applyNativeHandContactVisual(ticket,displayTime,presentation);
            if(!handJoints[fit%2].snapshot(actualAfter))return false;
            if(std::memcmp(&actualBefore.pose,&actualAfter.pose,sizeof(Matrix)))return false;
            if(std::memcmp(&actualBefore.pose,&presentation,sizeof(Matrix)))++visualBridges;
            for(unsigned f=0;f<5;++f)visualInput[f]=float((i/20+f)%3)*.5f;
            if(!readNativeHandFingers(ticket,visualInput,visualSeed,visualOutput)||fingerQueries[fit%2].pairs>48)return false;
            std::copy(visualOutput,visualOutput+5,visualSeed);
            HandBodyState physical;
            if(!handJoints[fit%2].snapshot(physical)||!rigidMatrix(physical.pose))return false;
            NativeHandTouch touches[128];unsigned touchCount=0;
            const auto currentStep=nativeHandPhysicsStep(ticket);
            if(!readNativeHandTouches(ticket,currentStep,touches,touchCount))return false;
            if(readNativeHandTouchCount(ticket,currentStep,nativeHandTouchRevision())!=static_cast<int>(touchCount)||
               readNativeHandTouchCount(ticket,currentStep-1,nativeHandTouchRevision())!=-1||
               readNativeHandTouchCount(ticket,currentStep,0)!=-1)return false;
            if(touchCount)++touchSteps;
            for(unsigned p=0;p<touchCount;++p) {
                if(touches[p].body!=wall||touches[p].position.x<.375f||touches[p].position.x>.425f||
                   touches[p].normal.x>-.8f)return false;
                Vec3 selected{9,9,9};const auto revision=nativeHandTouchRevision();
                if(readNativeHandTouch(ticket,currentStep,revision,p,&selected)!=wall||
                   std::memcmp(&selected,&touches[p].position,sizeof(selected)))return false;
                if(readNativeHandTouch(ticket,currentStep,revision+1,p,&selected)||
                   selected.x||selected.y||selected.z)return false;
            }
            Vec3 missing{9,9,9};
            if(readNativeHandTouch(ticket,currentStep,nativeHandTouchRevision(),touchCount,&missing)||
               missing.x||missing.y||missing.z)return false;
            unsigned staleCount=999;
            if(readNativeHandTouches(ticket,currentStep-1,touches,staleCount)||staleCount)return false;
            HandBodyState afterTouchRead;
            if(!handJoints[fit%2].snapshot(afterTouchRead)||std::memcmp(&physical,&afterTouchRead,sizeof(physical)))return false;
            largestX=std::max(largestX,physical.pose.m[3]);
            if(handJoints[fit%2].hasContact())++contactSteps;
        }
        log("Native private contact visual bridge: cycle=%u applied=%u solverUnchanged=1",cycle,visualBridges);
        log("Native private grip edge: cycle=%u edges=%u consumedOnce=1 missedExpired=1 holdIdentity=1 releaseEndsHold=1",cycle,gripEdgeCount);
        if(gripEdgeCount!=2)return false;
        log("Native private source press identity: cycle=%u held=%u repeatedRead=1 inventoryFeedExcluded=1 edgeUnchanged=1 invalidCleared=1",cycle,sourceHeldReads);
        log("Native private source input ordering: cycle=%u processedInput=1 consumedLedger=1 renderBeforePhysics=2",cycle);
        if(sourceHeldReads!=210)return false;
        log("Native private inventory grip: cycle=%u independentPress=1 independentRelease=1 worldEdgesUnchanged=1",cycle);
        log("Native private exact hand touches: cycle=%u steps=%u zeroMassOwner=1 staleStepRejected=1 solverUnchanged=1 revisionChecked=1 indexedRead=1",cycle,touchSteps);
        if(touchSteps!=contactSteps)return false;
        if(!visualBridges)return false;
        const bool blocked=contactSteps>250&&largestX<.7f&&handJoints[fit%2].rejectedSubmissions()==0;
        const bool candidateBlocked=prepareNativeHandPose(ticket,fit,local)==ShapeQuery::Hit;
        log("Native private candidate contact: cycle=%u blocked=%d",cycle,candidateBlocked);
        if(!candidateBlocked)return false;
        const auto contactTicket=ticket;
        if(rebuildNativeHandPose(ticket,fit,local)!=HandPoseCommit::Deferred||ticket!=contactTicket)return false;
        if(!verifyPrivateHandRetentionContact(epoch,fit,ticket,world,wall,target,cycle))return false;
        if(handJoints[fit%2].rejectedSubmissions()) {
            log("Native private servo delta: rejected=%g last=%g minimum=%g",handJoints[fit%2].failedDelta(),handJoints[fit%2].lastDelta(),handJoints[fit%2].minimumDelta());
            const auto& rejected=handJoints[fit%2].lastRejectedState();
            log("Native private rejected servo: cycle=%u count=%u v=(%g,%g,%g) w=(%g,%g,%g)",cycle,handJoints[fit%2].rejectedSubmissions(),rejected.velocity.x,rejected.velocity.y,rejected.velocity.z,rejected.omega.x,rejected.omega.y,rejected.omega.z);
            for(unsigned row=0;row<4;++row)log("Native private rejected matrix row %u: %.9g %.9g %.9g %.9g",row,rejected.pose.m[4*row],rejected.pose.m[4*row+1],rejected.pose.m[4*row+2],rejected.pose.m[4*row+3]);
        }
        // Publish a real nonempty exclusion set. Only this hand-wall pair may
        // become transparent; no material-wide collision setting is changed.
        if(!beginNativePlayerBodies(epoch,world,1)||!addNativePlayerBody(epoch,wall)||!endNativePlayerBodies(epoch))return false;
        const bool scanExcluded=queryNativeHandShape(epoch,world,handShape,intersect)==ShapeQuery::Clear;
        log("Native private excluded shape scan: cycle=%u clear=%d",cycle,scanExcluded);
        if(!scanExcluded)return false;
        privateOverlapCalls=privateExcludedPairs=0;
        for(unsigned i=0;i<240;++i) {
            if(!driveNativeHandBody(ticket,target,HandServoMode::Free))return false;
            worldUpdate(world,1.f/60);
        }
        HandBodyState released;
        if(!handJoints[fit%2].snapshot(released))return false;
        const bool excluded=!handJoints[fit%2].hasContact()&&std::fabs(released.pose.m[3]-.8f)<.005f;
        // Wake from idle with a small continuing target, then replace at the
        // physical root. Alternate successful and injected partial-body failure.
        for(unsigned i=0;i<12;++i) {
            target.target.m[3]=.8f+.002f*(i+1);
            if(!driveNativeHandBody(ticket,target,HandServoMode::Free))return false;
            worldUpdate(world,1.f/60);
        }
        if(!verifyPrivateHandShapeReplacement(epoch,fit,ticket,world,target,cycle))return false;
        HandBodyState beforeReplacement;if(!handJoints[fit%2].snapshot(beforeReplacement))return false;
        Matrix curled[19];float nextCurls[5]{.5f,.5f,.5f,.5f,.5f};
        if(!freeHandPose(fit%2,nextCurls,curled))return false;
        const auto oldTicket=ticket;injectCandidateFailure=(cycle%2)!=0;
        const auto committed=rebuildNativeHandPose(ticket,fit,curled);
        const bool expected=committed==(cycle%2?HandPoseCommit::Restored:HandPoseCommit::Staged);
        HandBodyState replacement;Matrix currentLocal[19];bool warmed=true;
        if(!readNativeHandBody(ticket,replacement,currentLocal,warmed))return false;
        float rootError=0;for(unsigned i=0;i<16;++i)rootError=std::max(rootError,std::fabs(replacement.pose.m[i]-beforeReplacement.pose.m[i]));
        const bool retiredTicket=!driveNativeHandBody(oldTicket,target,HandServoMode::Free);
        const bool earlyDrive=!driveNativeHandBody(ticket,target,HandServoMode::Free);
        worldUpdate(world,1.f/60);
        bool warmNow=false;if(!readNativeHandBody(ticket,replacement,currentLocal,warmNow))return false;
        float localError=0;
        for(unsigned i=0;i<19;++i)for(unsigned j=0;j<16;++j)localError=std::max(localError,std::fabs(currentLocal[i].m[j]-(cycle%2?local:curled)[i].m[j]));
        log("Native private pose replacement: cycle=%u expected=%d rootError=%g retired=%d dormant=%d earlyDrive=%d warmed=%d localError=%g",cycle,expected,rootError,retiredTicket,!warmed,earlyDrive,warmNow,localError);
        if(!expected||rootError>1e-6f||!retiredTicket||warmed||!earlyDrive||!warmNow||localError>1e-6f)return false;
        target.target.m[3]+=.002f;
        if(!driveNativeHandBody(ticket,target,HandServoMode::Free))return false;
        worldUpdate(world,1.f/60);
        const bool resumed=(gestureResumeFlags[fit%2]&1u)!=0;
        log("Native private gesture motion: cycle=%u resumed=%d expected=%d",cycle,resumed,cycle%2==0);
        if(resumed!=(cycle%2==0))return false;
        log("Native private exclusion callbacks: fit=%u calls=%llu excluded=%llu",fit,static_cast<unsigned long long>(privateOverlapCalls),static_cast<unsigned long long>(privateExcludedPairs));
        stage232="inventory-source-pose";if(!verifyPrivateInventorySourcePose(epoch,fit,ticket,world,target,cycle))return false;
        stage232="held-cleanup";
        const auto beforeDestruction=nativeHandTouchRevision();
        reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,wall);
        Vec3 retiredPoint{9,9,9};
        if(nativeHandTouchRevision()==beforeDestruction||
           readNativeHandTouch(ticket,nativeHandPhysicsStep(ticket),beforeDestruction,0,&retiredPoint)||
           retiredPoint.x||retiredPoint.y||retiredPoint.z)return false;
        const bool retired=!playerBodies.contains(reinterpret_cast<uintptr_t>(wall));
        // Exercise presentation relinquishing its ticket while native flag
        // restoration fails across both immediate and outer-step cleanup.
        // A retry must retain both owners and never destroy the hand early.
        Vec3 heldDimensions{.06f,.1f,.08f};Matrix heldOffset=identity();
        void* heldShape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&heldDimensions,&heldOffset);
        if(!heldShape)return false;
        ProbeName heldName;std::strcpy(heldName.text,"BVR_retry");heldName.length=9;
        void* heldBody=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&heldName,heldShape,.5f);
        if(!heldBody){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,heldShape);return false;}
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::scriptable_set_saved)(heldBody,false);
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_gravity)(heldBody,true);
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_character_collision)(heldBody,true);
        const unsigned side=fit%2;
        {
            // A value-only owner header, as in the admission fixture above.
            // No entity method, physics update or presentation draw runs while
            // it is installed. Release every ticket before restoring the slot.
            uint8_t ownerHeader[0x611]{};void* ownerSlot=static_cast<char*>(heldBody)+0x290;
            struct RestoreOwner {void* slot;void* saved;~RestoreOwner(){std::memcpy(slot,&saved,sizeof(saved));}}
                restore{ownerSlot,field<void*>(heldBody,0x290)};
            void* header=ownerHeader;std::memcpy(ownerSlot,&header,sizeof(header));
            const auto visualTicket=replaceNativeHeldGraph(epoch,side,world,heldBody,ownerHeader);
            if(!visualTicket||gameplayHolds[side].body)return false;
            HandBodyState physical;float original[16]{};Matrix object;
            if(!handJoints[side].snapshot(physical))return false;
            void* raw=field<void*>(heldBody,0x2b8);getBodyMatrix(raw,original);
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=original[c*4+r];
            GameplayHold visual;visual.body=visualTicket;visual.hand=ticket;visual.epoch=epoch;
            visual.world=reinterpret_cast<uintptr_t>(world);
            if(!visual.anchor.capture(epoch,visualTicket,physical.pose,physical.pose,object,{}))return false;
            float fingerInput[5]{.7f,.7f,.7f,.7f,.7f},displayed[19]{};
            if(!solveHeldFingers(visual,side,fingerInput,true,displayed)||!visual.fingersReady)return false;
            gameplayHolds[side]=visual;
            Matrix rendered;
            if(readNativeHeldHandPresentation(epoch,side,ticket,rendered)!=HeldHandPresentation::Attached)return false;
            Matrix firstFingers[19],sameFingers[19],movedFingers[19];
            if(!readNativeHeldFingers(epoch,side,ticket,1000000000,fingerInput,firstFingers)||
               !readNativeHeldFingers(epoch,side,ticket,1000000000,fingerInput,sameFingers)||
               std::memcmp(firstFingers,sameFingers,sizeof(firstFingers)))return false;
            float error=0;for(unsigned i=0;i<16;++i)error=std::max(error,std::fabs(rendered.m[i]-physical.pose.m[i]));
            Matrix motion;if(!poseMatrix({0,.19866933f,0,.98006658f},{.12f,.02f,-.03f},motion))return false;
            const auto moved=multiply(motion,object),expected=multiply(motion,physical.pose);
            float native[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=moved.m[r*4+c];
            const auto setMatrix=procedure<void (*)(const void*,const float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodySetMatrix");
            if(!setMatrix)return false;setMatrix(raw,native);
            if(readNativeHeldHandPresentation(epoch,side,ticket,rendered)!=HeldHandPresentation::Attached)return false;
            if(!readNativeHeldFingers(epoch,side,ticket,1020000000,fingerInput,movedFingers))return false;
            for(const auto& joint:movedFingers)if(!rigidMatrix(joint))return false;
            for(unsigned i=0;i<16;++i)error=std::max(error,std::fabs(rendered.m[i]-expected.m[i]));
            float after[16]{};getBodyMatrix(raw,after);
            if(std::memcmp(after,native,sizeof(native)))return false;
            ownerHeader[0x610]=1;
            const bool rejected=readNativeHeldHandPresentation(epoch,side,ticket,rendered)==HeldHandPresentation::Invalid;
            if(readNativeHeldFingers(epoch,side,ticket,1030000000,fingerInput,movedFingers))return false;
            ownerHeader[0x610]=0;gameplayHolds[side].releasePending=true;
            const bool pending=readNativeHeldHandPresentation(epoch,side,ticket,rendered)==HeldHandPresentation::Invalid;
            if(!rejected||!pending||error>.0001f)return false;
            setMatrix(raw,original);
            if(!releaseGameplayHold(side,__FILE__,__LINE__)||heldBodies.find(visualTicket)||
               readNativeHeldHandPresentation(epoch,side,ticket,rendered)!=HeldHandPresentation::Free)return false;
            log("Native private held presentation: cycle=%u attached=1 followsObject=1 nativeMatrixUnchanged=1 pendingOwnerRejected=1 releasePendingRejected=1 released=1 error=%g",cycle,error);
            log("Native private held finger bridge: cycle=%u seeded=1 duplicateStable=1 moved=1 finite=1 pendingOwnerRejected=1 released=1",cycle);
        }
        const auto heldTicket=replaceNativeHeldGraph(epoch,side,world,heldBody,nullptr);
        if(!heldTicket||gameplayHolds[side].body)return false;
        GameplayHold cleanup;cleanup.body=heldTicket;cleanup.hand=ticket;cleanup.epoch=epoch;
        cleanup.world=reinterpret_cast<uintptr_t>(world);cleanup.releasePending=true;
        gameplayHolds[side]=cleanup;
        privateFlagFailures=4;
        requestNativeHandRelease(ticket);
        if(!bodyLeases.find(ticket)||releaseRequests[side]!=ticket||!gameplayHolds[side].body||privateFlagFailures!=3)return false;
        const auto releaseStep=handPhysicsSteps[side];
        if(cycle%2) {
            for(unsigned retry=0;retry<3;++retry) {
                flushNativeHandReleases();
                if(!bodyLeases.find(ticket)||releaseRequests[side]!=ticket||
                   gameplayHolds[side].body!=heldTicket||handPhysicsSteps[side]!=releaseStep)return false;
            }
            if(privateFlagFailures)return false;
            flushNativeHandReleases();
            if(handPhysicsSteps[side]!=releaseStep)return false;
        } else {
            worldUpdate(world,1.f/60);
            if(privateFlagFailures||!bodyLeases.find(ticket)||releaseRequests[side]!=ticket||
               gameplayHolds[side].body!=heldTicket||field<uint8_t>(heldBody,0x2d4)||field<uint8_t>(heldBody,0x222))return false;
            worldUpdate(world,1.f/60);
        }
        if(bodyLeases.find(ticket)||releaseRequests[side]||gameplayHolds[side].body||heldBodies.find(heldTicket)||
           !field<uint8_t>(heldBody,0x2d4)||!field<uint8_t>(heldBody,0x222))return false;
        // Retain native lifetimes but deliberately use an obsolete input
        // generation. Disable only the private epoch bypass for these two
        // calls, proving ordinary stale writes fail while release succeeds.
        const auto obsolete=replaceNativeHeldGraph(epoch+1,side,world,heldBody,nullptr);
        if(!obsolete)return false;
        HeldFlagChanges staleWrites;heldFlags.reassert(obsolete,HeldGravity|HeldCharacterCollision,staleWrites);
        bool staleRejected=false,oldEpochRestored=false;
        {
            struct EpochCheck {
                bool previous=privateWorldActive;
                EpochCheck(){privateWorldActive=false;}
                ~EpochCheck(){privateWorldActive=previous;}
            } check;
            staleRejected=!applyHeldFlagChanges(staleWrites);
            oldEpochRestored=replaceNativeHeldFlags(side,nullptr,0);
        }
        if(!staleRejected||!oldEpochRestored||heldBodies.find(obsolete)||
           !field<uint8_t>(heldBody,0x2d4)||!field<uint8_t>(heldBody,0x222))return false;
        reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,heldBody);
        log("Native private held release retry: cycle=%u failures=4 retained=1 restored=1 handReleased=1 noLostOwner=1 paused=%u staleWriteRejected=1 oldEpochRestored=1",cycle,cycle%2);
        const auto cachedShapeCount=field<uint64_t>(world,0x18);
        if(!retirePrivateIdleFingerQueries(world))return false;
        log("Native private idle query retirement: cycle=%u before=%llu retained=%llu after=%llu bodies=%llu/%llu native=%d/%d",
            cycle,(unsigned long long)shapesBefore,(unsigned long long)cachedShapeCount,
            (unsigned long long)field<uint64_t>(world,0x18),(unsigned long long)bodiesBefore,
            (unsigned long long)field<uint64_t>(world,0x28),nativeBefore,bodyCount(field<void*>(world,0x240)));
        const bool balanced=field<uint64_t>(world,0x18)==shapesBefore&&field<uint64_t>(world,0x28)==bodiesBefore&&bodyCount(field<void*>(world,0x240))==nativeBefore;
        log("Native private contact world: fit=%u contactSteps=%u largestX=%g blocked=%d excluded=%d finalX=%g retired=%d balanced=%d cycle=%u",fit,contactSteps,largestX,blocked,excluded,released.pose.m[3],retired,balanced,cycle);
        if(!blocked||!excluded||!retired||!balanced)return false;
        stage232="flare-response";if(!verifyPrivateFlareResponse(epoch,world,fit,cycle))return false;
        stage232="health-response";if(!verifyPrivateFlareResponse(epoch,world,fit,cycle,1)||
           !verifyPrivateFlareResponse(epoch,world,fit,cycle,2))return false;
        // Leave a leased hand outstanding. WorldOwner must invalidate it before
        // native destruction, even though DestroyAll bypasses DestroyBody.
        if(!beginNativePlayerBodies(epoch,world,0)||!endNativePlayerBodies(epoch))return false;
        shape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&offset);
        if(!shape)return false;
        wall=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&wallName,shape,0);
        if(!wall){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
        stage232="clear-spawn-and-teardown";
        const auto initialShapes=field<uint64_t>(world,0x18);
        for(unsigned retry=0;retry<32;++retry)
            if(createClearNativeHandBody(epoch,fit,world,local,intersect))return false;
        const bool spawnCached=field<uint64_t>(world,0x18)==initialShapes+candidateShapeCount232&&!bodyLeases.at(fit%2);
        const auto teardownTicket=createClearNativeHandBody(epoch,fit,world,local,unit);
        const bool spawnConsumed=teardownTicket&&field<uint64_t>(world,0x18)==initialShapes+fittedHandPartCount229(fit)+1;
        log("Native private clear spawn: cycle=%u blockedCached=%d consumed=%d",cycle,spawnCached,spawnConsumed);
        if(!spawnCached||!spawnConsumed)return false;
        reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,wall);
        worldUpdate(world,1.f/60);
        if(prepareNativeHandPose(teardownTicket,fit,curled)!=ShapeQuery::Clear)return false;
        if(!candidates[fit%2].shape||!candidates[fit%2].margin)return false;
        log("Native private cached teardown: cycle=%u outstandingBody=1 candidate=1 margin=1",cycle);
        auto* plugShape=createFlareContactShape(world);if(!plugShape)return false;
        ProbeName plugName;std::strcpy(plugName.text,"BVR_teardown");plugName.length=12;
        auto* plugBody=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&plugName,plugShape,0.f);
        if(!plugBody){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,plugShape);return false;}
        flareContactProxy={world,plugBody,{},epoch,GetTickCount64()};
        for(unsigned part=0;part<2;++part) {
            auto* healthShape=part?createHealthTinDisc(world,healthTinLid):createHealthTinShape(world);
            if(!healthShape)return false;
            auto* healthBody=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&plugName,healthShape,0.f);
            if(!healthBody){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,healthShape);return false;}
            healthContactProxies[part]={world,healthBody,{},epoch,GetTickCount64()};
        }
        GrabIntentIdentity pending;
        pending.epoch=epoch;pending.hand=teardownTicket;pending.step=1;pending.revision=touchRevision;
        pending.inputEpoch=1;pending.scriptScope=0x54454152444f574e;pending.press=1;
        pending.world=reinterpret_cast<uintptr_t>(world);
        pending.contact=pending.interaction=pending.contactRaw=pending.interactionRaw=pending.owner=1;
        owner.pending=grabIntent.begin(pending);if(!owner.pending)return false;
        clearFlareContactProxy();
        if(!flareContactProxy.retiring||!grabIntent.read(owner.pending))return false;
        for(unsigned part=0;part<2;++part) {
            clearHealthContactProxy(part);
            if(!healthContactProxies[part].retiring||!grabIntent.read(owner.pending))return false;
        }
        return true;
        }; // Every return above destroys this cycle's private world first.
        const bool passed232=runCycle232();
        const bool clean232=!bodyLeases.at(0)&&!bodyLeases.at(1)&&!grabIntent.busy()&&
            !candidates[0].shape&&!candidates[0].margin&&!candidates[1].shape&&!candidates[1].margin;
        log("Native private cycle232: cycle=%u fit=%u stage=%s passed=%d cleaned=%d",cycle,cycle%4,stage232,passed232,clean232);
        allCyclesPassed232=allCyclesPassed232&&passed232;
        if(!clean232)return false; // No independent test may inherit live ownership.
        privateFlagFailures=0; // Only the explicit synthetic failure injector.
    }
    const bool retired=allCyclesPassed232&&flareTeardownPassed&&!bodyLeases.at(0)&&!bodyLeases.at(1)&&
        !candidates[0].shape&&!candidates[0].margin&&!candidates[1].shape&&!candidates[1].margin;
    log("Native private contact teardown: allLeasesRetired=%d",retired);
    return retired;
}
}
// R37 debug 2a item 8: owner thread, outside NewtonUpdate. `body` is the thrown iPhysicsBody
// (the native body wrapper, compared by address only); `side` the releasing hand.
// R87d: see registerSpawnedForPlayerCapsule (player_capsule_exclusion.inc).
bool excludeSpawnFromPlayerCapsule(uint64_t epoch,void* body){return registerSpawnedForPlayerCapsule(epoch,body);}
bool excludeThrownFromHand(uint64_t epoch,unsigned side,void* body){
    if(side>1||!body||physicsDepth||destructionDepth)return false;
    const auto* lease=bodyLeases.find(bodyLeases.at(side));
    if(!lease||lease->epoch!=epoch||!lease->body)return false;
    const uint32_t previous=throwExcludedPairs[side].exchange(0,std::memory_order_relaxed);
    throwExcludedHand[side].store(lease->body,std::memory_order_release);
    throwExcludedBody[side].store(reinterpret_cast<uintptr_t>(body),std::memory_order_release);
    throwExcludedUntil[side].store(GetTickCount64()+100,std::memory_order_release);
    static unsigned reports=0;
    if(log&&reports<48){++reports;log("Throw release hand exclusion: side=%u for 100 ms (native ThrowProp collision-off window); previous throw ignored %u hand pair tests",side,previous);}
    return true;
}
namespace {CylinderNativeReduce195 cylinderNativeReduce195=nullptr;}
void initializeNativePhysics(uintptr_t base,LogFunction logger) {
    imageBase=base;log=logger;
    cylinderNativeReduce195=nullptr;
    createFittedModifier=nullptr;releaseFittedSource=nullptr;
    physicsReady=false;bounds=nullptr;support=nullptr;bodyCount=nullptr;bodyData=nullptr;
    wchar_t option[4]{};
    probe=GetEnvironmentVariableW(L"BUNKER_VR_COLLISION_PROBE",option,4)==1&&option[0]==L'1';
    verifyAuthoredToolShapes=probe || (GetEnvironmentVariableW(L"BUNKER_VR_BODY_PROBE",option,4)==1 && option[0]==L'1');
    // The shape self-test allocates temporary compounds for four fits.
    // Normal hands bind through physicsReady; only an explicit probe runs this suite.
    probe=probe||(GetEnvironmentVariableW(L"BUNKER_VR_PHYSICAL_HAND_DIAGNOSTIC",option,4)==1&&option[0]==L'1');
    probe=probe||(GetEnvironmentVariableW(L"BUNKER_VR_DEFERRED_OWNER_PROBE",option,4)==1&&option[0]==L'1');
    probe=probe||(GetEnvironmentVariableW(L"BUNKER_VR_FLARE_HANDOFF_PROBE",option,4)==1&&option[0]==L'1');
    // Physical ammunition ownership remains active independently of diagnostics.
    HMODULE module=GetModuleHandleW(L"Newton.dll");
    if(!module||sha256File(modulePath(module))!="c214d87360e0996226478350562af5cb2e9fc36275666c0b852a4670fff9edc9") {
        log("Hand shape diagnostic rejected: Newton module identity mismatch");probe=false;return;
    }
    auto version=procedure<int (*)()>(module,"NewtonWorldGetVersion");
    auto size=procedure<int (*)()>(module,"NewtonWorldFloatSize");
    bounds=procedure<Bounds>(module,"NewtonCollisionCalculateAABB");
    support=procedure<Support>(module,"NewtonCollisionSupportVertex");
    if(!version||!size||!bounds||!support||version()!=236||size()!=4||!NewtonHandJoint::initialize(module)){probe=false;log("Hand shape diagnostic rejected: Newton ABI mismatch");return;}
    // Internal query-only reducer is supported exclusively by this exact DLL.
    // The prefix also rejects a patched entry, retaining the old public path.
    const unsigned char reducerPrefix195[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57,
        0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0xe0,0,0,0};
    const auto reducerAddress195=reinterpret_cast<uintptr_t>(module)+0x3b2d0;
    if(!std::memcmp(reinterpret_cast<const void*>(reducerAddress195),reducerPrefix195,sizeof(reducerPrefix195)))
        cylinderNativeReduce195=reinterpret_cast<CylinderNativeReduce195>(reducerAddress195);

    bodyProbe=GetEnvironmentVariableW(L"BUNKER_VR_BODY_PROBE",option,4)==1&&option[0]==L'1';
    lifetimeProbe=bodyProbe&&GetEnvironmentVariableW(L"BUNKER_VR_BODY_LIFETIME_PROBE",option,4)==1&&option[0]==L'1';
    solverFaultProbe=lifetimeProbe&&GetEnvironmentVariableW(L"BUNKER_VR_SOLVER_FAULT_PROBE",option,4)==1&&option[0]==L'1';
    idleProbe=lifetimeProbe&&GetEnvironmentVariableW(L"BUNKER_VR_HAND_IDLE_PROBE",option,4)==1&&option[0]==L'1';
    contactWorldProbe=bodyProbe&&GetEnvironmentVariableW(L"BUNKER_VR_CONTACT_WORLD_PROBE",option,4)==1&&option[0]==L'1';
    createFittedModifier=procedure<decltype(createFittedModifier)>(module,"NewtonCreateConvexHullModifier");
    releaseFittedSource=procedure<decltype(releaseFittedSource)>(module,"NewtonReleaseCollision");
    bodyCount=procedure<BodyCount>(module,"NewtonWorldGetBodyCount");
    bodyData=procedure<BodyData>(module,"NewtonBodyGetUserData");
    bodyCollision=procedure<Collision>(module,"NewtonBodyGetCollision");
    collisionTrigger=procedure<Trigger>(module,"NewtonCollisionIsTriggerVolume");
    invalidateContacts=procedure<decltype(invalidateContacts)>(module,"NewtonInvalidateCache");
    scanBodies=procedure<ScanBodies>(module,"NewtonWorldForEachBodyInAABBDo");
    getBodyMatrix=procedure<decltype(getBodyMatrix)>(module,"NewtonBodyGetMatrix");
    if(!bodyCount||!bodyData||!bodyCollision||!collisionTrigger||!invalidateContacts||!scanBodies||!getBodyMatrix){probe=false;log("Hand body diagnostic rejected: missing Newton ownership/collision exports");return;}
    physicsReady=true;
}
namespace {
using NewtonJointSolve=void (*)(void*,int,float*,float);
NewtonJointSolve originalNewtonJointSolve=nullptr;
bool paddingRepair=true,paddingPoison=false,paddingDiagnostic=false;
volatile LONG64 paddingNonfinite=0,paddingCalls=0;
// Newton 2.36 reserves each constraint's rows rounded up to four, but this
// SIMD solver reads inverse diagonals across the padding before multiplying
// by activeRow=0. A stale quiet NaN survives that multiplication and poisons
// the reduction. Initialize only unused rows; retain every authored row.
// Verified against the shipped DLL, including a controlled native repro and
// naturally occurring 0xffffffff padding. See audit/newton-padding-fix.json.
void guardedNewtonJointSolve(void* solver,int joint,float* forces,float tolerance) {
    if(solver&&joint>=0) {
        const auto records=field<uintptr_t>(solver,0x40);
        auto* record=reinterpret_cast<void*>(records+static_cast<uintptr_t>(joint)*32);
        const int first=field<int>(record,8),count=field<int>(record,12);
        if(first>=0&&count>=0&&count<=48&&(first&3)==0) {
            auto* inverse=field<uint32_t*>(solver,0x80);
            const int rounded=(count+3)&~3;
            if(privateWorldActive)InterlockedIncrement64(&paddingCalls);
            for(int row=count;row<rounded;++row) {
                const auto before=inverse[first+row];
                if(privateWorldActive&&(before&0x7f800000u)==0x7f800000u) {
                    const auto event=InterlockedIncrement64(&paddingNonfinite);
                    if(event<=8)log("Newton padded inverse diagonal: event=%lld joint=%d first=%d count=%d row=%d bits=%08x repair=%d",
                        event,joint,first,count,row,before,paddingRepair);
                }
                // A deliberately poisoned padding lane tests the real native
                // SIMD read, not a reimplementation of Newton. Never enabled
                // outside this explicit isolated-process diagnostic.
                if(privateWorldActive&&paddingPoison)inverse[first+row]=0xffffffffu;
                if(!privateWorldActive||paddingRepair)inverse[first+row]=0;
            }
        }
    }
    originalNewtonJointSolve(solver,joint,forces,tolerance);
}
}
bool prepareNewtonPaddingHook() {
    wchar_t option[32]{};
    const DWORD length=GetEnvironmentVariableW(L"BUNKER_VR_NEWTON_PADDING_PROBE",option,32);
    if(length) {
        if(length>=32)return false;
        paddingDiagnostic=true;
        paddingRepair=std::wcscmp(option,L"repair")==0||std::wcscmp(option,L"poison-repair")==0;
        paddingPoison=std::wcscmp(option,L"poison")==0||std::wcscmp(option,L"poison-repair")==0;
        if(!paddingRepair&&!paddingPoison&&std::wcscmp(option,L"observe")!=0)return false;
        if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,32)!=1||option[0]!=L'1')return false;
    }
    HMODULE module=GetModuleHandleW(L"Newton.dll");
    if(!module||sha256File(modulePath(module))!="c214d87360e0996226478350562af5cb2e9fc36275666c0b852a4670fff9edc9")return false;
    auto* site=reinterpret_cast<unsigned char*>(module)+0x2e960;
    const unsigned char expected[]{0x48,0x8b,0xc4,0xf3,0x0f,0x11,0x58,0x20,0x4c,0x89,0x40,0x18};
    if(std::memcmp(site,expected,sizeof(expected)))return false;
    if(MH_CreateHook(site,reinterpret_cast<void*>(guardedNewtonJointSolve),reinterpret_cast<void**>(&originalNewtonJointSolve))!=MH_OK||
       MH_QueueEnableHook(site)!=MH_OK)return false;
    log("Newton SIMD padding initialization enabled: privateDiagnostic=%d privateRepair=%d privatePoison=%d",paddingDiagnostic,paddingRepair,paddingPoison);
    return true;
}
namespace {
struct HeldSaveValue {uintptr_t object=0;unsigned kind=0;bool value=false;};
HeldSaveValue heldSaveValues[258]{};
unsigned heldSaveCount=0;
SRWLOCK heldSaveLock=SRWLOCK_INIT;
std::atomic<bool> heldSaveActive{false};
std::atomic<unsigned> heldSaveReports{0};
using SaveProperty=void (*)(void*,void*,void*,int,void*,uintptr_t,int);
using SaveBoolean=void (*)(void*,void*,void*,bool);
SaveProperty originalSaveProperty=nullptr;
SaveBoolean originalSaveBoolean=nullptr;
bool heldSaveOverride(void* object,void* name,bool& value) {
    if(!heldSaveActive.load(std::memory_order_acquire))return false;
    // name is the serializer's own valid string argument, not an engine query.
    const auto length=field<size_t>(name,16);
    const char* text=field<size_t>(name,24)>15?field<const char*>(name,0):static_cast<const char*>(name);
    const unsigned kind=length==7&&!std::memcmp(text,"Gravity",7)?1:
        length==18&&!std::memcmp(text,"mbCollideCharacter",18)?2:
        length==18&&!std::memcmp(text,"mbIsInteractedWith",18)?3:0;
    if(!kind)return false;
    bool found=false;
    AcquireSRWLockShared(&heldSaveLock);
    for(unsigned i=0;i<heldSaveCount;++i)if(heldSaveValues[i].object==reinterpret_cast<uintptr_t>(object)&&heldSaveValues[i].kind==kind) {
        value=heldSaveValues[i].value;found=true;break;
    }
    ReleaseSRWLockShared(&heldSaveLock);
    if(found&&heldSaveReports.fetch_add(1,std::memory_order_relaxed)<12)
        log("Held save property: kind=%u value=%d thread=%lu",kind,value,GetCurrentThreadId());
    return found;
}
void saveProperty(void* object,void* output,void* name,int type,void* data,uintptr_t extra,int count) {
    bool value=false;
    if(type==0&&heldSaveOverride(object,name,value))data=&value;
    originalSaveProperty(object,output,name,type,data,extra,count);
}
void saveBoolean(void* object,void* output,void* name,bool value) {
    heldSaveOverride(object,name,value);originalSaveBoolean(object,output,name,value);
}
}
void clearNativeHeldSaveSnapshot() {
    AcquireSRWLockExclusive(&heldSaveLock);
    heldSaveCount=0;heldSaveActive.store(false,std::memory_order_release);
    ReleaseSRWLockExclusive(&heldSaveLock);
}
void publishNativeHeldSaveSnapshot() {
    if(!physicsReady||!scriptLifecycle()||physicsDepth||destructionDepth||privateWorldActive)return;
    // R22: runs after every top-level script execution (hundreds per frame).
    // Build only the live entries (no 8 KB change list or 6 KB zero fill) and
    // publish only when the snapshot differs; a save always reads the latest.
    struct Entry {uintptr_t object;unsigned kind;bool value;};
    Entry next[258];unsigned count=0;
    heldFlags.forEachSaveOverride([&](uint64_t body,HeldFlag flag){
        if(count>=256)return;
        if(const auto* id=heldBodies.find(body))next[count++]={id->wrapper,flag==HeldGravity?1u:2u,true};
    });
    for(const auto& hold:gameplayHolds)
        if(hold.body&&liveGameplayOwner(hold))next[count++]={hold.semantic.owner,3,false};
    const auto same=[&]{
        if(count!=heldSaveCount)return false;
        for(unsigned i=0;i<count;++i)if(heldSaveValues[i].object!=next[i].object||heldSaveValues[i].kind!=next[i].kind||heldSaveValues[i].value!=next[i].value)return false;
        return true;
    };
    AcquireSRWLockShared(&heldSaveLock);const bool unchanged=same();ReleaseSRWLockShared(&heldSaveLock);
    if(unchanged)return;
    AcquireSRWLockExclusive(&heldSaveLock);
    for(unsigned i=0;i<count;++i)heldSaveValues[i]={next[i].object,next[i].kind,next[i].value};
    heldSaveCount=count;
    heldSaveActive.store(count!=0,std::memory_order_release);
    ReleaseSRWLockExclusive(&heldSaveLock);
}
bool prepareNativePhysicsHooks() {
    if(!physicsReady)return true;
    {const auto newton=GetModuleHandleW(L"Newton.dll");
     newtonMass248=newton?procedure<NewtonMassRead248>(newton,"NewtonBodyGetMassMatrix"):nullptr;
     newtonFirstJoint248=newton?procedure<NewtonFirstJoint248>(newton,"NewtonBodyGetFirstJoint"):nullptr;
     if(log&&(!newtonMass248||!newtonFirstJoint248))log("Loose ammunition pair filter unavailable: mass=%d joint=%d",newtonMass248!=nullptr,newtonFirstJoint248!=nullptr);}
    if(!prepareNewtonPaddingHook()||!prepareNativeAmmoOwnerHooks100()||!preparePlayerCapsuleHook())return false;
    void* update=reinterpret_cast<void*>(imageBase+bvr::retail::physics_world_update);
    void* destroy=reinterpret_cast<void*>(imageBase+bvr::retail::physics_world_destroy);
    void* bodyDestroy=reinterpret_cast<void*>(imageBase+bvr::retail::physics_destroy_body);
    void* overlap=reinterpret_cast<void*>(imageBase+bvr::retail::physics_material_overlap);
    void* save=reinterpret_cast<void*>(imageBase+bvr::retail::save_object);
    void* boolean=reinterpret_cast<void*>(imageBase+bvr::retail::save_boolean);
    const unsigned char saveBytes[]{0x48,0x89,0x5c,0x24,0x18,0x55,0x41,0x56,0x41,0x57,0x48,0x8b,0xec,0x48,0x83,0xec,0x70,0x41,0x8b,0xd9};
    const unsigned char booleanBytes[]{0x44,0x88,0x4c,0x24,0x20,0x48,0x83,0xec,0x28,0x49,0x8b,0xc0,0x4c,0x8d,0x4c,0x24};
    if(std::memcmp(boolean,booleanBytes,sizeof(booleanBytes)))return false;
    if(std::memcmp(save,saveBytes,sizeof(saveBytes)))return false;
    return MH_CreateHook(update,reinterpret_cast<void*>(worldUpdate),reinterpret_cast<void**>(&originalWorldUpdate))==MH_OK&&
        MH_CreateHook(save,reinterpret_cast<void*>(saveProperty),reinterpret_cast<void**>(&originalSaveProperty))==MH_OK&&
        MH_CreateHook(boolean,reinterpret_cast<void*>(saveBoolean),reinterpret_cast<void**>(&originalSaveBoolean))==MH_OK&&
        MH_CreateHook(destroy,reinterpret_cast<void*>(worldDestroy),reinterpret_cast<void**>(&originalWorldDestroy))==MH_OK&&
        MH_CreateHook(bodyDestroy,reinterpret_cast<void*>(destroyBody),reinterpret_cast<void**>(&originalDestroyBody))==MH_OK&&
        MH_CreateHook(overlap,reinterpret_cast<void*>(handOverlap),reinterpret_cast<void**>(&originalOverlap))==MH_OK&&
        MH_QueueEnableHook(boolean)==MH_OK&&MH_QueueEnableHook(save)==MH_OK&&MH_QueueEnableHook(update)==MH_OK&&MH_QueueEnableHook(destroy)==MH_OK&&MH_QueueEnableHook(bodyDestroy)==MH_OK&&MH_QueueEnableHook(overlap)==MH_OK;
}
#include "private_native_convex_shape.inc"
#include "private_native_user_mesh.inc"
#include "native_round_collision.inc"
#include "weapon_cylinder_shape.inc"
#include "weapon_carrier_shapes.inc"
#include "weapon_carrier_assembly.inc"
#include "native_hinge_brace.inc"
#include "private_weapon_step754.inc"
#include "slide_release_overlap.inc"
bool gunGripContinuesAfterGap(uint64_t epoch,unsigned side,uint64_t generation,uint64_t previous,uint64_t now){
    if(side>1||!previous||previous>now||now-previous<=100||physicsDepth||destructionDepth)return false;
    const auto* state=scriptLifecycle();const auto& hold=gameplayHolds[side];
    const auto* hand=bodyLeases.find(hold.hand);const auto* body=heldBodies.find(hold.body);
    const auto rejected925=[&](unsigned reason){
        static unsigned reports=0;
        if(privateInputTiming143()&&reports++<12)log("Gun gap rejection925: reason=%u side=%u age=%llu stateEpoch=%llu holdEpoch=%llu input=%llu expected=%llu release=%d hand=%llu currentHand=%llu body=%llu tracked=%d retained=%d inventory=%d tool=%u recovery=%u support=%d",
            reason,side,static_cast<unsigned long long>(now-previous),static_cast<unsigned long long>(state?state->epoch:0),
            static_cast<unsigned long long>(hold.epoch),static_cast<unsigned long long>(hold.inputEpoch),static_cast<unsigned long long>(generation),
            hold.releasePending,static_cast<unsigned long long>(hold.hand),static_cast<unsigned long long>(bodyLeases.at(side)),
            static_cast<unsigned long long>(hold.body),handRequests[side].tracked,handRequests[side].retainedSafe,hold.inventoryOrigin,
            static_cast<unsigned>(hold.inventoryTool),static_cast<unsigned>(hold.weaponRecovery.phase()),hold.weaponSupport);
        return false;
    };
    if(!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||hold.epoch!=epoch||
       hold.inputEpoch!=generation||hold.releasePending||!hand||!body||bodyLeases.at(side)!=hold.hand||
       hand->epoch!=epoch||body->epoch!=epoch||hand->world!=hold.world||body->world!=hold.world||
       !handRequests[side].tracked||handRequests[side].retainedSafe||!liveGameplayOwner(hold))return rejected925(1);
    // Callers prove either a new neutral-trigger sample or the exact existing
    // unfired native-aim request. This helper proves physical ownership only.
    // Prove the existing accepted press, rather than infer ownership from how
    // much of the gap happened inside Newton. No new contact edge is granted.
    const bool owned=hold.inventoryOrigin?
        (inventoryGripEdges[side].staleOwned(hold.hand,generation,hold.press,now)||inventoryGripEdges[side].holding(hold.hand,generation,hold.press,now)):
        (gripEdges[side].staleOwned(hold.hand,generation,hold.press,now)||gripEdges[side].holding(hold.hand,generation,hold.press,now));
    if(!owned)return rejected925(2);
    const unsigned tool=static_cast<unsigned>(hold.inventoryTool);
    if(tool==3||tool==4){Matrix model;return readNativeHeldRoundModelPose(epoch,side,tool-3,model);}
    // Continue physical ownership, not completion of its authored hand pose.
    // A newly drawn or regripped gun can already own this accepted press while
    // its presentation binding is empty/aligning. That binding is not a valid
    // source of entity/kind until adoption. The live assembly registry proves
    // the exact primary frame instead. This never grants a new grip or shot:
    // the caller requires a fresh sample before action, and firing keeps
    // its separate handle-eligibility and current-input checks.
    const unsigned kind=nativeOwnedWeaponFrameKind(epoch,side,hold.hand);
    const bool valid=kind<2&&!hold.weaponSupport&&
        nativeRegisteredWeaponGrip(epoch,side,hold.hand,hold.semantic.entityID,kind,false);
    return valid?true:rejected925(3);
}
#include "ammo_owner/factory_proof.inc"
#include "ammo_owner/prepared_resources.inc"
#include "ammo_owner/world_domains.inc"
#include "ammo_owner/restore_receipts.inc"
#include "ammo_owner/host.inc"
#include "weapon_restore.inc"
#include "ammo_owner/restoration.inc"
#include "weapon_impact.inc"
#include "static_mesh_body_129.inc"
#include "private_fine_cylinder_probe_118.inc"
#include "shotgun_round_contact_157.inc"
#include "shotgun_loading_flap_164.inc"
#include "native_pump_contact_129.inc"
#include "private_morph_pair700.inc"
#include "cylinder_palm_native_181.inc"
#include "cylinder_hand_contact_167.inc"
#include "ammo_owner/pair_observation.inc"
#include "private_ammunition_capture.inc"
#include "private_source_contact_capture.inc"
#include "private_source_step_trace.inc"
#include "private_source_contacts.inc"
#include "private_captured_hand_contact_229.inc"
#include "private_fitted_capsule_controls_229.inc"
bool verifyNativeHandShapes(uint64_t epoch,unsigned fitIndex,void* world) {
    const auto* state=scriptLifecycle();
    if(!probe||physicsDepth||destructionDepth||!state||!bvr_world_ready(state)||state->epoch!=epoch||fitIndex>=4||!world)return false;
    if(field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable) {
        log("Hand shape diagnostic rejected: unexpected HPL physics world type");return false;
    }
    if(!verifyPrivateAmmunitionProfiles(world,fitIndex))return false;
    if(!verifyNativeConvexWrapper(world,fitIndex))return false;
    if(!verifyNativeUserMeshWrapper(world,fitIndex))return false;
    if(!verifyPrivateRoundShape(world,fitIndex))return false;
    // A selected map may initialize only fits2/3. Explicitly cover all4fits
    // once on its left-hand call, including the measured fit0contact replay.
    if(fitIndex%2==0)for(unsigned checkedFit=0;checkedFit<4;++checkedFit)
        if(!verifyFittedCapsules229(world,checkedFit))return false;
    const auto& fit=metricHandFits[fitIndex];
    const auto createBox=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box);
    const auto createCompound=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound);
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    for(unsigned step=0;step<3;++step) {
        float curl[5];for(float& c:curl)c=step*.5f;
        Matrix local[19];HandCollisionPose pose;
        if(!freeHandPose(fit.side,curl,local)||!handCollisionPose(fitIndex,local,pose))return false;
        const auto before=field<uint64_t>(world,0x18);
        const auto bodiesBefore=field<uint64_t>(world,0x28);
        void* newtonWorld=field<void*>(world,0x240);
        const int nativeBefore=bodyProbe?bodyCount(newtonWorld):0;
        void* children[fittedHandPartCapacity229]{};void* compound=nullptr;
        unsigned made=0;bool valid=true;
        float unionLo[3]{1e10f,1e10f,1e10f},unionHi[3]{-1e10f,-1e10f,-1e10f};
        float solidLo[3]{1e10f,1e10f,1e10f},solidHi[3]{-1e10f,-1e10f,-1e10f};
        for(unsigned i=0;i<5;++i) {
            auto* child=createBox(world,&fit.palms[i].dimensions,&pose.palms[i]);
            if(!child){valid=false;break;}children[made++]=child;
        }
        if(valid)for(unsigned i=0;i<19;++i)
            if(!appendFittedCapsule229(world,fit.fingers[i].radius,fit.fingers[i].height,pose.fingers[i],
                children,made,fittedHandPartCapacity229)){valid=false;break;}
        if(valid)for(unsigned i=0;i<made;++i) {
            float lo[4]{},hi[4]{};auto* child=children[i];
            if(!shapeBounds(child,world,lo,hi)){valid=false;break;}
            for(unsigned a=0;a<3;++a){unionLo[a]=std::min(unionLo[a],lo[a]);unionHi[a]=std::max(unionHi[a],hi[a]);}
            if(!convexBounds(child,lo,hi)){valid=false;break;}
            for(unsigned a=0;a<3;++a){solidLo[a]=std::min(solidLo[a],lo[a]);solidHi[a]=std::max(solidHi[a],hi[a]);}
        }
        float extent[3]{};float maxError=0;
        if(valid&&made==fittedHandPartCount229(fitIndex)) {
            ShapeVector vector{children,children+made,children+made};
            compound=createCompound(world,&vector);
            if(!compound)valid=false;
            else {
                float lo[4]{},hi[4]{};
                valid=shapeBounds(compound,world,lo,hi)&&field<uint64_t>(world,0x18)==before+fittedHandPartCount229(fitIndex)+1;
                for(unsigned a=0;a<3;++a) {
                    extent[a]=solidHi[a]-solidLo[a];
                    maxError=std::max(maxError,std::max(std::fabs(lo[a]-unionLo[a]+.125f),std::fabs(hi[a]-unionHi[a]-.125f)));
                    if(extent[a]<.001f||extent[a]>.6f)valid=false;
                }
                // Measured independently with known-size boxes by
                // test_newton_bounds.py: compound adds another 0.125 m.
                // This comparison verifies assembly, never contact clearance.
                valid=valid&&maxError<1e-5f;
            }
        }
        // Compound destructor owns the children (0x740f00). Destroying both
        // paths would double-free them. Unassembled children stay ours.
        if(compound&&valid&&bodyProbe) {
            const ProbeName name;
            // Create and destroy synchronously on the script owner thread.
            // No physics step, rendering or save can observe the temporary body.
            auto body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,compound,.25f);
            if(body) {
                const auto nativeBody=field<void*>(body,0x2b8);
                const bool ownership=field<void*>(body,0x128)==world&&field<void*>(body,0x130)==compound&&
                    field<void*>(body,0x2c0)==newtonWorld&&nativeBody&&bodyData(nativeBody)==body&&
                    field<int>(compound,0x64)==1&&field<uint64_t>(world,0x28)==bodiesBefore+1&&
                    bodyCount(newtonWorld)==nativeBefore+1;
                Matrix probePose;poseMatrix({0,std::sin(.31f),0,std::cos(.31f)},{1.25f,2.5f,-3.75f},probePose);
                const bool configuration=ownership&&configureBody(body,nativeBody,extent,probePose,true);
                reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,body);
                compound=nullptr; // Body destruction releases its shape and children.
                const bool bodyReleased=field<uint64_t>(world,0x28)==bodiesBefore&&bodyCount(newtonWorld)==nativeBefore;
                log("Native hand body probe: fit=%u curl=%.1f ownership=%d released=%d",fitIndex,curl[0],ownership,bodyReleased);
                valid=valid&&ownership&&configuration&&bodyReleased;
            } else {valid=false;destroy(world,compound);compound=nullptr;}
        }
        else if(compound)destroy(world,compound);
        else for(unsigned i=0;i<made;++i)destroy(world,children[i]);
        const bool released=field<uint64_t>(world,0x18)==before;
        log("Native hand shape probe: fit=%u curl=%.1f children=%u extent=(%g,%g,%g) unionError=%g released=%d valid=%d",fitIndex,curl[0],made,extent[0],extent[1],extent[2],maxError,released,valid);
        if(!valid||!released)return false;
    }
    // The prologue uses intact hands. Exercise both authored injury variants
    // without changing the campaign body or leaving test shapes in the world.
    if(verifyAuthoredToolShapes) {
        for(unsigned toolFit=fit.side;toolFit<4;toolFit+=2) for(unsigned kind=1;kind<=handToolLast;++kind) {
            if(!validHandTool(fit.side,kind))continue;
            const auto before=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
            Matrix fingers[19];Vec3 extent;
            void* shape=toolHandPose(fit.side,static_cast<HandTool>(kind),fingers)?
                createNativeHandShape(epoch,toolFit,world,fingers,extent):nullptr;
            bool valid=shape&&field<uint64_t>(world,0x18)==before+fittedHandPartCount229(toolFit)+1;
            if(shape&&bodyProbe) {
                const ProbeName name;
                void* nw=field<void*>(world,0x240);const int countBefore=bodyCount(nw);
                void* body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,shape,.25f);
                if(body) {
                    const auto nb=field<void*>(body,0x2b8);
                    float dimensions[3]{extent.x,extent.y,extent.z};
                    valid=valid&&nb&&bodyData(nb)==body&&field<void*>(body,0x130)==shape&&
                        bodyCount(nw)==countBefore+1&&configureBody(body,nb,dimensions,identity(),true);
                    reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,body);shape=nullptr;
                    valid=valid&&bodyCount(nw)==countBefore;
                } else valid=false;
            }
            if(shape)destroy(world,shape);
            valid=valid&&field<uint64_t>(world,0x18)==before&&field<uint64_t>(world,0x28)==bodiesBefore;
            log("Native authored tool shape probe: fit=%u kind=%u passed=%d",toolFit,kind,valid);
            if(!valid)return false;
        }
    }
    if(contactWorldProbe&&!contactWorldTested) {
        contactWorldTested=true;
        const bool passed=verifyPrivateContactWorld(epoch,world);
        log("Native private contact world suite: passed=%d",passed);
        if(!passed)return false;
    }
    if(lifetimeProbe) {
        Matrix local[19],pose=identity();float curl[5]{};
        if(!freeHandPose(fit.side,curl,local))return false;
        const auto ticket=createNativeHandBody(epoch,fitIndex,world,local,pose);
        if(!ticket)return false;
        lifetimeTickets[fit.side]=ticket;lifetimeSteps[fit.side]=0;
        const bool earlyRejected=!setNativeHandBodyContacts(ticket,true);
        log("Native hand lifetime warmup gate: side=%u earlyContactsRejected=%d",fit.side,earlyRejected);
        if(!earlyRejected){releaseNativeHandBody(ticket);lifetimeTickets[fit.side]=0;return false;}
    }
    return true;
}
static thread_local bool privateRouteQueryTrace216=false;
static ShapeQuery queryNativeHandShapeInternal(uint64_t epoch,void* world,void* shape,const Matrix& pose,
                                               unsigned side,uintptr_t ownedRound,const HeldGraph* ownedWeapon=nullptr) {
    PerfScope perf(Perf::ShapeQuery);
    const auto* state=scriptLifecycle();
    const auto invalid216=[&](const char* reason,const void* raw=nullptr,const void* wrapper=nullptr) {
        static unsigned reports216=0;
        if(privateRouteQueryTrace216&&reports216++<64) {
            log("Private hand query invalid216: side=%u reason=%s epoch=%llu ready=%d rigid=%d playerBodies=%d raw=%p wrapper=%p",
                side,reason,static_cast<unsigned long long>(epoch),state&&bvr_world_ready(state),rigidMatrix(pose),
                world&&playerBodies.ready(epoch,reinterpret_cast<uintptr_t>(world)),raw,wrapper);
            if(!rigidMatrix(pose))log("Private hand query matrix216: [%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g]",
                pose.m[0],pose.m[1],pose.m[2],pose.m[3],pose.m[4],pose.m[5],pose.m[6],pose.m[7],pose.m[8],pose.m[9],pose.m[10],pose.m[11],pose.m[12],pose.m[13],pose.m[14],pose.m[15]);
        }
        return ShapeQuery::Invalid;
    };
    if(!physicsReady||physicsDepth||destructionDepth||!state||!bvr_world_ready(state)||state->epoch!=epoch||
       !world||!shape||!rigidMatrix(pose)||!playerBodies.ready(epoch,reinterpret_cast<uintptr_t>(world))||
       field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable||field<void*>(shape,0x68)!=world)return invalid216("initial-world-shape-or-pose");
    const void* collision=field<void*>(shape,0x118);
    const void* rawWorld=field<void*>(world,0x240);
    if(!collision||!rawWorld)return invalid216("raw-world-or-collision");
    float matrix[16]{},lo[4]{},hi[4]{};
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)matrix[r*4+c]=pose.m[c*4+r];
    bounds(collision,matrix,lo,hi);
    for(unsigned i=0;i<3;++i) {
        if(!std::isfinite(lo[i])||!std::isfinite(hi[i])||lo[i]>hi[i])return invalid216("native-bounds");
        lo[i]-=.001f;hi[i]+=.001f;
    }
    const int nativeCount218=bodyCount(rawWorld);
    if(nativeCount218<0)return invalid216("native-body-count218");
    const bool trace286=weaponContactTrace246();
    const auto scanStart286=trace286?GetTickCount64():0;
    CurrentBodyScan218 scan(static_cast<unsigned>(nativeCount218));
    if(scan.incomplete)return invalid216("body-scan-allocation218");
    scanBodies(rawWorld,lo,hi,CurrentBodyScan218::collect,&scan);
    if(scan.incomplete||bodyCount(rawWorld)!=nativeCount218)return invalid216("incomplete-or-mutated-broadphase218");
    if(trace286){static unsigned reports=0;const auto elapsed=GetTickCount64()-scanStart286;
        if(elapsed>=8&&reports++<24)log("Hand query286: side=%u phase=scan ms=%llu nativeCount=%d candidates=%u",side,static_cast<unsigned long long>(elapsed),nativeCount218,scan.count);}
    const auto query=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
    // HPL compound geometry bounds are assembled from current child bounds.
    // Newton can report a phantom hit even19cm outside the actual
    // convex support geometry (query303). Scope this precheck to live guns;
    // overlapping/unknown geometry still follows the native contact query.
    const auto solidBounds302=[&](void* source,const Matrix& matrix,Vec3& low,Vec3& high){
        if(!source||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(source))||
           field<void*>(source,0x68)!=world||field<int>(source,0x1c)!=7)return false;
        Vec3 localLow{},localHigh{};
        using Getter=Vec3* (*)(void*,Vec3*);
        auto* box=static_cast<unsigned char*>(source)+0x80;
        reinterpret_cast<Getter>(imageBase+bvr::retail::bounds_local_low)(box,&localLow);
        reinterpret_cast<Getter>(imageBase+bvr::retail::bounds_local_high)(box,&localHigh);
        if(!finite(localLow)||!finite(localHigh)||localLow.x>localHigh.x||localLow.y>localHigh.y||localLow.z>localHigh.z)return false;
        const auto result=transformSolidBounds(localLow,localHigh,matrix);
        low=result.minimum;high=result.maximum;return result.valid;
    };
    Vec3 handLow302{},handHigh302{};
    bool hasGun304=offeredWeaponWorld655(world);for(const auto& a:weaponAssemblies)if(a.world==world&&a.committed&&a.kind<2){hasGun304=true;break;}
    const bool handBounds302=hasGun304&&solidBounds302(shape,pose,handLow302,handHigh302);
    bool checkedAssembly304[8]{},liveAssembly304[8]{};
    for(unsigned i=0;i<scan.count;++i) {
        const auto memberStart286=trace286?GetTickCount64():0;
        const auto* raw=scan.bodies[i];
        auto* wrapper=bodyData(raw);
        // Broadphase membership proves the raw body, not its opaque userdata.
        // Validate current HPL membership before reading that wrapper. Unknown
        // raw-only representations remain Invalid; no obstacle is skipped.
        if(!wrapper||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper)))return invalid216("userdata-not-current-HPL-body",raw,wrapper);
        if(!wrapper||field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2c0)!=rawWorld||
           field<void*>(wrapper,0x2b8)!=raw)return invalid216("body-world-or-raw-identity",raw,wrapper);
        // Nonzero only for the freshly validated SINGLE canonical round in
        // this hand's existing held graph. Ordinary queries never pass it.
        // The live hand/owned-round pair already has this collision exclusion.
        if(ownedRound&&reinterpret_cast<uintptr_t>(wrapper)==ownedRound)continue;
        // Stack-only graph supplied by authored weapon handoff after checking
        // every current member's ownership claim. Match the owning-hand solver
        // exclusion, without excluding the other hand or unrelated obstacles.
        if(ownedWeapon){bool owned=false;
            for(unsigned member=0;member<ownedWeapon->count;++member)
                if(ownedWeapon->dynamic[member]==reinterpret_cast<uintptr_t>(wrapper)){owned=true;break;}
            if(owned)continue;
        }
        if(excludedHandPair(raw,wrapper,side))continue;
        // H1: a hand pinned to a mechanism anchor never collides with that one
        // body (overlap exclusion in the contact callback). Its authored grip
        // pose therefore need not be clear of it; every other body still is.
        if(side<2){const uintptr_t anchored=scriptDoorHandWrapper(side),frame=scriptDoorHandFrameWrapper(side);
            if(anchored&&anchored==reinterpret_cast<uintptr_t>(wrapper))continue;
            if(frame&&frame==reinterpret_cast<uintptr_t>(wrapper))continue;
            // R28: nor of the part it just released (so the fist can reopen there).
            const uintptr_t released=scriptDoorHandReleasedWrapper(side),releasedFrame=scriptDoorHandReleasedFrame(side);
            if(released&&released==reinterpret_cast<uintptr_t>(wrapper))continue;
            if(releasedFrame&&releasedFrame==reinterpret_cast<uintptr_t>(wrapper))continue;
            // R14: that door's own handle proxy, as in handOverlap (1172 grip:
            // with proxies now on the handle, Henri's fist stayed deferred,
            // reason 5, because the query still saw the proxy as solid).
            if(anchored&&reinterpret_cast<uintptr_t>(handleProxyDoor(wrapper))==anchored)continue;}
        auto* other=field<void*>(wrapper,0x130);
        // HPL may copy Newton collisions. Wrapper ownership, rather than raw
        // collision pointer equality, identifies the native shape to query.
        if(!other||field<void*>(other,0x68)!=world||!field<void*>(other,0x118))return invalid216("other-shape-world-or-collision",raw,wrapper);
        float nativePose[16]{};getBodyMatrix(raw,nativePose);
        Matrix otherPose{};
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)otherPose.m[r*4+c]=nativePose[c*4+r];
        unsigned weaponKind302=2,weaponPart302=99;
        WeaponQueryBounds* weaponQueryCache=nullptr;
        for(unsigned index=0;index<8;++index){auto& assembly=weaponAssemblies[index];
            if(assembly.world!=world||assembly.count>9)continue;
            for(unsigned part=0;part<assembly.count;++part){const auto& member=assembly.bodies[part];
                if(member.wrapper!=wrapper)continue;
                if(!checkedAssembly304[index]){checkedAssembly304[index]=true;liveAssembly304[index]=weaponAssemblyLive(assembly);}
                if(liveAssembly304[index]&&member.raw==raw&&member.shape==other&&member.collision==bodyCollision(raw)){
                    weaponKind302=assembly.kind;weaponPart302=part;weaponQueryCache=&assembly.bodies[part].queryBounds;}
            }
        }
        const int offeredPart655=offeredWeaponPart655(world,wrapper,raw);
        if(weaponKind302>1&&offeredPart655>=0){weaponKind302=0;weaponPart302=unsigned(offeredPart655);}
        if(privatePalmQuery700&&weaponKind302<2){
            // Native GJK has twice failed to terminate for this query-only
            // morph enclosure against a gun compound (699/709). Prove clear
            // using bounded convex support queries, or leave the pose alone.
            // Never change the actual hand/gun response or fall back to GJK
            // for an uncertain pair in this narrowly identified query route.
            const auto children710=[&](void* parent,std::vector<const void*>& output){
                if(!worldContains(world,0x10,reinterpret_cast<uintptr_t>(parent))||field<void*>(parent,0x68)!=world)return false;
                const auto add=[&](void* child){
                    if(!child||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(child))||field<void*>(child,0x68)!=world||
                       field<int>(child,0x1c)<1||field<int>(child,0x1c)>5)return false;
                    const auto collision=field<void*>(child,0x118);if(!collision)return false;
                    output.push_back(collision);return true;
                };
                if(field<int>(parent,0x1c)!=7)return add(parent);
                const auto first=field<uintptr_t>(parent,0x128),last=field<uintptr_t>(parent,0x130);
                if(!first||last<=first||(last-first)%sizeof(void*)||(last-first)/sizeof(void*)>4096)return false;
                for(auto at=first;at<last;at+=sizeof(void*))if(!add(*reinterpret_cast<void**>(at)))return false;
                return true;
            };
            std::vector<const void*> ac,bc;
            if(!children710(shape,ac)||!children710(other,bc)||ac.size()!=1)return ShapeQuery::Invalid;
            const auto handBox710=convexQueryBounds(support,ac[0],pose);
            if(!handBox710.valid)return ShapeQuery::Invalid;
            for(const auto* child:bc){
                const auto childBox710=convexQueryBounds(support,child,otherPose);
                if(!childBox710.valid)return ShapeQuery::Invalid;
                if(solidBoundsGap(handBox710,childBox710)>.002f)continue;
                if(boundedMorphPair710(support,ac[0],pose,child,otherPose)!=ShapeQuery::Clear)return ShapeQuery::Invalid;
            }
            continue;
        }
        Vec3 otherLow302{},otherHigh302{};
        const bool pairBounds302=handBounds302&&weaponKind302<2&&solidBounds302(other,otherPose,otherLow302,otherHigh302);
        const float gap302=solidBoundsGap({handLow302,handHigh302,handBounds302},{otherLow302,otherHigh302,pairBounds302});
        if(pairBounds302&&gap302>.001f){
            if(trace286){static unsigned reports304=0;if(reports304++<24)
                log("Gun clearance304: kind=%u part=%u separated=%g",weaponKind302,weaponPart302,gap302);}
            continue;
        }
        const auto pairStart286=trace286?GetTickCount64():0;
        ShapeQuery result=ShapeQuery::Invalid;
        // CPU70/72 adaptation: only the independently verified SSE backend.
        // Default Newton platform0 has two compound/primitive boundary
        // disagreements in the native1800-case suite; leave it native.
        if(pairBounds302&&field<unsigned>(const_cast<void*>(rawWorld),0x2138)==1){
                const auto children306=[&](void* parent,unsigned capacity,std::vector<ConvexQueryChild>& output){
                    if(field<int>(parent,0x1c)!=7)return false;
                    const auto first=field<uintptr_t>(parent,0x128),last=field<uintptr_t>(parent,0x130);
                    if(!first||last<=first||(last-first)%sizeof(void*)||(last-first)/sizeof(void*)>capacity)return false;
                    output.reserve((last-first)/sizeof(void*));
                    for(auto at=first;at<last;at+=sizeof(void*)){
                        auto* child=*reinterpret_cast<void**>(at);
                        if(!child||field<void*>(child,0x68)!=world||field<int>(child,0x1c)<1||
                           field<int>(child,0x1c)>5||!field<void*>(child,0x118))return false;
                        output.push_back({child,field<void*>(child,0x118)});
                    }
                    return true;
                };
            std::vector<ConvexQueryChild> ac,bc;CompoundQueryStats stats;
            if(children306(shape,64,ac)&&children306(other,4096,bc))
                result=filteredCompoundPair(query,support,world,ac,pose,bc,otherPose,stats,weaponQueryCache);
            if(pumpFinalPlacementDiagnostic&&result==ShapeQuery::Hit){
                const auto relative=multiply(inverseRigid(otherPose),pose);
                log("Pump final overlap: part=%u handChild=%u gunChild=%u wristInPart=[%g,%g,%g,%g;%g,%g,%g,%g;%g,%g,%g,%g]",
                    weaponPart302,stats.handChild,stats.otherChild,relative.m[0],relative.m[1],relative.m[2],relative.m[3],
                    relative.m[4],relative.m[5],relative.m[6],relative.m[7],relative.m[8],relative.m[9],relative.m[10],relative.m[11]);
            }
            if(trace286){static unsigned reports307=0;if(reports307++<16)
                log("Gun filter307: kind=%u part=%u result=%u pairs=%u skipped=%u bounds=%u ms=%llu",
                    weaponKind302,weaponPart302,unsigned(result),stats.pairs,stats.skipped,stats.bounds,
                    static_cast<unsigned long long>(GetTickCount64()-pairStart286));}
        }
        if(result==ShapeQuery::Invalid){
            const auto capture700=capturePalmPair700(world,shape,pose,other,otherPose,side);
            result=queryNativePair(query,world,shape,pose,other,otherPose);
            if(capture700)log("Private palm pair700: end=%u result=%u",capture700,unsigned(result));
        }
        if(trace286&&pairBounds302){
            static unsigned observed=0,separated=0,contradictions=0;static uint64_t separatedMs=0;
            ++observed;
            if(gap302>.001f){++separated;separatedMs+=GetTickCount64()-pairStart286;if(result!=ShapeQuery::Clear)++contradictions;}
            if(observed<=24||observed%128==0||contradictions)
                if(observed<=2048)log("Gun bounds302: kind=%u part=%u gap=%g result=%u observed=%u separated=%u contradictions=%u separatedMs=%llu",
                    weaponKind302,weaponPart302,gap302,unsigned(result),observed,separated,contradictions,static_cast<unsigned long long>(separatedMs));
            static unsigned supportReports303=0;
            if(gap302>.001f&&result==ShapeQuery::Hit&&supportReports303++<4){
                const auto actualBounds=[&](void* parent,const Matrix& matrix,Vec3& low,Vec3& high){
                    using Info=void (*)(const void*,void*);
                    const auto info=procedure<Info>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionGetInfo");
                    if(!info)return false;
                    alignas(16) unsigned char metadata[512]{};info(field<void*>(parent,0x118),metadata);
                    if(field<int>(metadata,64)!=5)return false;
                    for(unsigned i=0;i<16;++i)if(field<float>(metadata,i*4)!=(i%5==0?1.f:0.f))return false;
                    const auto first=field<uintptr_t>(parent,0x128),last=field<uintptr_t>(parent,0x130);
                    if(!first||last<=first||(last-first)%sizeof(void*)||last-first>4096*sizeof(void*))return false;
                    const auto count=(last-first)/sizeof(void*);
                    auto** nativeChildren=field<void**>(metadata,88);
                    if(field<int>(metadata,80)!=static_cast<int>(count)||!nativeChildren)return false;
                    Vec3 minimum{1e30f,1e30f,1e30f},maximum{-1e30f,-1e30f,-1e30f};
                    for(auto at=first;at<last;at+=sizeof(void*)){
                        auto* child=*reinterpret_cast<void**>(at);
                        if(!child||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(child))||field<void*>(child,0x68)!=world||
                           field<int>(child,0x1c)<1||field<int>(child,0x1c)>5||!field<void*>(child,0x118))return false;
                        auto* collision=nativeChildren[(at-first)/sizeof(void*)];
                        if(!collision)return false;
                        alignas(16) unsigned char actualInfo[512]{},wrapperInfo[512]{};
                        info(collision,actualInfo);info(field<void*>(child,0x118),wrapperInfo);
                        if(field<int>(actualInfo,64)==5||field<int>(actualInfo,64)!=field<int>(wrapperInfo,64))return false;
                        float lo[3]{},hi[3]{};
                        for(unsigned axis=0;axis<3;++axis){float direction[4]{},point[4]{};direction[axis]=1;
                            support(collision,direction,point);hi[axis]=point[axis];
                            direction[axis]=-1;support(collision,direction,point);lo[axis]=point[axis];
                            if(!std::isfinite(lo[axis])||!std::isfinite(hi[axis])||lo[axis]>hi[axis])return false;}
                        minimum.x=std::min(minimum.x,lo[0]);minimum.y=std::min(minimum.y,lo[1]);minimum.z=std::min(minimum.z,lo[2]);
                        maximum.x=std::max(maximum.x,hi[0]);maximum.y=std::max(maximum.y,hi[1]);maximum.z=std::max(maximum.z,hi[2]);
                    }
                    low={1e30f,1e30f,1e30f};high={-1e30f,-1e30f,-1e30f};
                    for(unsigned corner=0;corner<8;++corner){const auto p=transform(matrix,{corner&1?maximum.x:minimum.x,corner&2?maximum.y:minimum.y,corner&4?maximum.z:minimum.z});
                        low.x=std::min(low.x,p.x);low.y=std::min(low.y,p.y);low.z=std::min(low.z,p.z);
                        high.x=std::max(high.x,p.x);high.y=std::max(high.y,p.y);high.z=std::max(high.z,p.z);}
                    return finite(low)&&finite(high);
                };
                Vec3 a{},b{},c{},d{};
                const bool handValid=actualBounds(shape,pose,a,b),gunValid=actualBounds(other,otherPose,c,d);
                const float actualGap=handValid&&gunValid?std::max(std::max(std::max(c.x-b.x,a.x-d.x),std::max(c.y-b.y,a.y-d.y)),std::max(c.z-b.z,a.z-d.z)):0;
                log("Gun bounds303: kind=%u part=%u handValid=%d gunValid=%d registeredGap=%g supportGap=%g handNative=[%g,%g,%g;%g,%g,%g] gunNative=[%g,%g,%g;%g,%g,%g]",
                    weaponKind302,weaponPart302,handValid,gunValid,gap302,actualGap,a.x,a.y,a.z,b.x,b.y,b.z,c.x,c.y,c.z,d.x,d.y,d.z);
            }
        }
        if(trace286){static unsigned reports=0;const auto end=GetTickCount64();
            if((end-pairStart286>=8||pairStart286-memberStart286>=8)&&reports++<32){
                const auto id=copyEntityIdentity(static_cast<unsigned char*>(wrapper)+0x30);
                unsigned weaponKind=2,weaponPart=99;
                for(const auto& assembly:weaponAssemblies)if(assembly.world==world)
                    for(unsigned part=0;part<assembly.count;++part)if(assembly.bodies[part].wrapper==wrapper){weaponKind=assembly.kind;weaponPart=part;}
                log("Hand query286: side=%u phase=pair membershipMs=%llu pairMs=%llu peer=%u,%u,%u shape=%d result=%u weapon=%u part=%u hand=%d",side,
                    static_cast<unsigned long long>(pairStart286-memberStart286),static_cast<unsigned long long>(end-pairStart286),
                    id.words[0],id.words[1],id.words[2],field<int>(other,0x1c),unsigned(result),weaponKind,weaponPart,handWrapper(wrapper));}}
        if(privateRouteQueryTrace216&&result!=ShapeQuery::Clear) {
            static unsigned reports216=0;
            if(reports216++<64) {
                const auto id=copyEntityIdentity(static_cast<unsigned char*>(wrapper)+0x30);
                const auto* peer=side<2?bodyLeases.find(bodyLeases.at(1-side)):nullptr;
                unsigned weapon589=2,part589=99;
                for(const auto& a:weaponAssemblies)if(a.world==world)
                    for(unsigned p=0;p<a.count;++p)if(a.bodies[p].wrapper==wrapper){weapon589=a.kind;part589=p;}
                log("Private route owner589: weapon=%u part=%u",weapon589,part589);
                log("Private route obstruction216: side=%u result=%u body=%u,%u,%u peer=%d cylinder=%d pump=%d shape=%d p=(%.9g,%.9g,%.9g)",
                    side,unsigned(result),id.words[0],id.words[1],id.words[2],peer&&peer->body==reinterpret_cast<uintptr_t>(wrapper),
                    cylinderHandContact167.epoch==epoch&&cylinderHandContact167.body==wrapper,
                    pumpContactProxy129.epoch==epoch&&pumpContactProxy129.body==wrapper,field<int>(other,0x1c),
                    otherPose.m[3],otherPose.m[7],otherPose.m[11]);
            }
        }
        if(privatePumpCapture132()&&side==pumpContactProxy129.side&&
           pumpBinding136.grip.phase()!=PumpGripPhase136::Empty&&result!=ShapeQuery::Clear) {
            // Read-only values from the existing owner-thread query. No new
            // contact call, cached body reference, filter or result override.
            if(pumpBinding136.queryReports150++<24) {
                const auto* peerHand=bodyLeases.find(bodyLeases.at(1-side));
                int part=-1;
                for(const auto& assembly:weaponAssemblies)if(assembly.world==world&&assembly.identity==pumpContactProxy129.gun)
                    for(unsigned i=0;i<assembly.count;++i)if(assembly.bodies[i].wrapper==wrapper)part=int(i);
                log("Native pump shape query: phase=%u part=%d result=%u epoch=%llu step=%llu peer=%p forend=%d otherHand=%d hand=(%g,%g,%g) other=(%g,%g,%g)",
                    unsigned(pumpBinding136.grip.phase()),part,static_cast<unsigned>(result),static_cast<unsigned long long>(epoch),static_cast<unsigned long long>(handPhysicsSteps[side]),wrapper,
                    wrapper==pumpContactProxy129.body,peerHand&&peerHand->body==reinterpret_cast<uintptr_t>(wrapper),
                    pose.m[3],pose.m[7],pose.m[11],otherPose.m[3],otherPose.m[7],otherPose.m[11]);
            }
        }
        if((privatePumpPair932||privateRoutePair942)&&result!=ShapeQuery::Clear){
            const auto captured=capturePalmPair700(world,shape,pose,other,otherPose,side);
            if(captured)log("Private captured pair: id=%u part=%u result=%u pump932=%d route942=%d",captured,weaponPart302,unsigned(result),privatePumpPair932,privateRoutePair942);
        }
        if(result!=ShapeQuery::Clear)return result;
    }
    return ShapeQuery::Clear;
}
ShapeQuery queryNativeHandShape(uint64_t epoch,void* world,void* shape,const Matrix& pose,unsigned side) {
    return queryNativeHandShapeInternal(epoch,world,shape,pose,side,0);
}
#include "private_hand_geometry_228.inc"
static bool currentHandSolidBounds218(void* world,void* shape,float (&lo)[4],float (&hi)[4]) {
    if(!world||!shape||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape))||
       field<void*>(shape,0x68)!=world||field<int>(shape,0x1c)!=7)return false;
    // This is the current HPL compound's owned child vector, verified for the
    // supported binary at 0x741ea0. Support vertices include each child's local
    // offset. CalculateAABB's broadphase padding must not become hand geometry.
    const auto begin=field<uintptr_t>(shape,0x128),end=field<uintptr_t>(shape,0x130);
    if(!begin||end<begin||(end-begin)%sizeof(void*)||end-begin<24*sizeof(void*)||end-begin>fittedHandPartCapacity229*sizeof(void*))return false;
    const unsigned count=unsigned((end-begin)/sizeof(void*));
    for(unsigned a=0;a<3;++a){lo[a]=1e10f;hi[a]=-1e10f;}
    for(unsigned i=0;i<count;++i) {
        auto* child=reinterpret_cast<void**>(begin)[i];
        if(!child||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(child))||field<void*>(child,0x68)!=world)return false;
        const auto type=field<int>(child,0x1c);
        if(i<5?type!=1:(type<2||type>4))return false;
        float childLo[4]{},childHi[4]{};
        if(!field<void*>(child,0x118)||!convexBounds(child,childLo,childHi))return false;
        for(unsigned a=0;a<3;++a){lo[a]=(std::min)(lo[a],childLo[a]);hi[a]=(std::max)(hi[a],childHi[a]);}
    }
    return true;
}
int readNativePrivateHandRoute214(uint64_t epoch,unsigned side,const Matrix& goal,unsigned index,Matrix& point) {
    point=identity();
    struct State {
        uint64_t epoch=0,world=0,hand=0,peer=0,revision=0,peerRevision=0,held=0;
        Matrix goal{},peerPose{};PrivateHandRoute214 route;
        uint64_t peakCallMs=0,calls=0;
    };
    static State states[2];
    static unsigned reports214=0;
    if(side>=2)return -1;
    auto& route=states[side];const auto reject=[&](const char* reason="unspecified"){
        static unsigned reports216=0;
        if(privateHandRouteTrace216()&&reports216++<64)log("Private route rejection216: side=%u operation=%u reason=%s epoch=%llu tid=%lu ownerTid=%lu",
            side,index,reason,static_cast<unsigned long long>(epoch),GetCurrentThreadId(),nativeAmmoOwnerThread108.load(std::memory_order_acquire));
        if(index!=UINT_MAX-3&&index!=UINT_MAX-4)route={};return -1;
    };
    const auto* state=scriptLifecycle();
    const auto ammoThread647=nativeAmmoOwnerThread108.load(std::memory_order_acquire);
    if(physicsDepth||destructionDepth||!privatePhysicalRoundSourceFrame()||!scriptExecutionScope()||
       !state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||!rigidMatrix(goal)||
       (ammoThread647!=GetCurrentThreadId()&&(ammoThread647||privatePhysicsContext647.epoch!=epoch)))return reject("execution-or-owner-context");
    const auto* hand=bodyLeases.find(bodyLeases.at(side));const auto* peer=bodyLeases.find(bodyLeases.at(1-side));
    if(!hand||!peer||!hand->warmed||!peer->warmed||hand->epoch!=epoch||peer->epoch!=epoch||hand->world!=peer->world||
       !nativeHandWorldReady(epoch,reinterpret_cast<void*>(hand->world)))return reject("current-hand-leases");
    if(!ammoThread647&&privatePhysicsContext647.world!=hand->world)return reject("physics-world-context");
    const auto now=GetTickCount64();
    for(unsigned i=0;i<2;++i)if(!targetTicks[i]||now<targetTicks[i]||now-targetTicks[i]>100||
        !handRequests[i].tracked||handRequests[i].retainedSafe) {
        reject("fresh-hand-input");return -4; // Private retry state; no stale query is run.
    }
    void* world=reinterpret_cast<void*>(hand->world);
    // Current membership precedes ALL engine wrapper/shape reads. Retained
    // route metadata contains only lease IDs/scalars/matrices, never pointers.
    if(!worldContains(world,0x20,hand->body)||!worldContains(world,0x20,peer->body))return reject("body-membership");
    auto* ownWrapper=reinterpret_cast<void*>(hand->body);auto* peerWrapper=reinterpret_cast<void*>(peer->body);
    if(field<void*>(ownWrapper,0x128)!=world||field<void*>(peerWrapper,0x128)!=world)return reject("body-world");
    auto* shape=field<void*>(ownWrapper,0x130);auto* peerShape=field<void*>(peerWrapper,0x130);
    if(!worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape))||
       !worldContains(world,0x10,reinterpret_cast<uintptr_t>(peerShape))||
       field<void*>(shape,0x68)!=world||field<void*>(peerShape,0x68)!=world||
       !field<void*>(shape,0x118)||!field<void*>(peerShape,0x118))return reject("current-shapes");
    HandBodyState actual,other;Matrix local[19];bool warm=false;
    if(!readNativeHandBody(hand->id,actual,local,warm)||!warm||
       !readNativeHandBody(peer->id,other,local,warm)||!warm)return reject("physical-hand-snapshot");
    const auto& held=gameplayHolds[side];uintptr_t ownedRound=0;Matrix observedModel=identity();unsigned kind216=2;
    if(held.body) {
        const unsigned tool=static_cast<unsigned>(held.inventoryTool);
        if(tool<3||tool>4)return reject("held-tool-role");
        if(!readNativeHeldRoundModelPose(epoch,side,tool-3,observedModel))return reject("held-round-model");
        const auto* body=heldBodies.find(held.body);if(!body||body->epoch!=epoch||body->world!=hand->world)return reject("held-round-membership");
        ownedRound=body->wrapper;kind216=tool-3;
    }
    if(index==UINT_MAX-3||index==UINT_MAX-4)
        return capturePrivateHandGeometry228(epoch,side,hand->id,peer->id,world,shape,peerShape,peerWrapper,actual,other,index==UINT_MAX-4);
    if(privateHandRouteTrace216()&&held.body) {
        struct Last {uint64_t held=0,stamp=0;};static Last previous216[2];static unsigned reports216=0;
        auto& previous=previous216[side];
        if(reports216<96&&(previous.held!=held.body||now-previous.stamp>=500)) {
            previous={held.body,now};++reports216;Matrix canonical,fingers[19],nominalHand,nominalModel;
            if(leftReloadGrip(kind216,canonical,fingers)&&readPrivateRoundNominalTarget175(epoch,side,kind216,nominalHand,nominalModel)) {
                const auto physicalExpected=multiply(actual.pose,canonical),requestedExpected=multiply(handRequests[side].target,canonical);
                const auto slip=subtract(heldPosition(observedModel),heldPosition(physicalExpected));
                const auto frozen=subtract(heldPosition(nominalModel),heldPosition(requestedExpected));
                const auto lag=subtract(heldPosition(actual.pose),heldPosition(handRequests[side].target));
                log("Private held frame216: held=%llu hand=%llu step=%llu kind=%u inventory=%d contact=%d recoveryPhysical=%d gripSlip=%.9g nominalOffset=%.9g handLag=%.9g",
                    static_cast<unsigned long long>(held.body),static_cast<unsigned long long>(hand->id),static_cast<unsigned long long>(handPhysicsSteps[side]),kind216,
                    held.inventoryOrigin,handJoints[side].hasContact()||recoveryHold[side]!=0,held.roundRecovery.physicalTarget(),
                    std::sqrt(dot(slip,slip)),std::sqrt(dot(frozen,frozen)),std::sqrt(dot(lag,lag)));
                const auto print=[&](const char* label,const Matrix& m){log("Private held matrix216: held=%llu name=%s [%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g]",
                    static_cast<unsigned long long>(held.body),label,m.m[0],m.m[1],m.m[2],m.m[3],m.m[4],m.m[5],m.m[6],m.m[7],m.m[8],m.m[9],m.m[10],m.m[11],m.m[12],m.m[13],m.m[14],m.m[15]);};
                print("model",observedModel);print("physical",actual.pose);print("requested",handRequests[side].target);print("nominal",nominalModel);
            }
        }
    }
    const auto query=[&](const Matrix& pose){
        struct TraceScope {bool old;TraceScope():old(privateRouteQueryTrace216){privateRouteQueryTrace216=privateHandRouteTrace216();}~TraceScope(){privateRouteQueryTrace216=old;}} trace;
        return queryNativeHandShapeInternal(epoch,world,shape,pose,side,ownedRound);
    };
    if(index==UINT_MAX-2){route={};return 1;}
    if(index==UINT_MAX) {
        struct CaptureScope942 {
            bool old;
            explicit CaptureScope942(bool enabled):old(privateRoutePair942){privateRoutePair942=enabled;}
            ~CaptureScope942(){privateRoutePair942=old;}
        } capture(held.body&&kind216==0);
        const auto result=query(goal);
        return result==ShapeQuery::Clear?1:result==ShapeQuery::Hit?2:0;
    }
    if(index==UINT_MAX-1) {
        // A departure INPUT proposal, not permission to move a body or a CCD
        // certificate. Actual native solver contacts remain authoritative.
        // Never invent a normal from a merely overlapping candidate pose.
        NativeHandTouch touches[128];unsigned count=0;
        const bool observed=readNativeHandTouches(hand->id,nativeHandPhysicsStep(hand->id),touches,count);
        if(privateHandRouteTrace216())log("Private route escape216: side=%u touchesValid=%d count=%u currentClearance=%u",side,observed,count,unsigned(query(actual.pose)));
        const auto failure221=[&](const char* reason){
            static unsigned reports221=0;
            if(privateHandRouteTrace216()&&reports221++<48)log("Private departure failure221: side=%u reason=%s contacts=%u step=%llu",side,reason,count,static_cast<unsigned long long>(nativeHandPhysicsStep(hand->id)));
            return 0;
        };
        if(!observed||!count)return 0;
        static unsigned contactReports221=0;
        if(privateHandRouteTrace216()&&contactReports221++<4)for(unsigned i=0;i<count&&i<32;++i)
            log("Private departure contact221: side=%u index=%u pump=%d peer=%d n=(%.9g,%.9g,%.9g) p=(%.9g,%.9g,%.9g)",
                side,i,touches[i].body==pumpContactProxy129.body,reinterpret_cast<uintptr_t>(touches[i].body)==peer->body,
                touches[i].normal.x,touches[i].normal.y,touches[i].normal.z,touches[i].position.x,touches[i].position.y,touches[i].position.z);
        Vec3 direction{};
        for(unsigned i=0;i<count;++i){auto n=touches[i].normal;if(!unit(n))return failure221("invalid-normal");direction.x+=n.x;direction.y+=n.y;direction.z+=n.z;}
        if(!unit(direction))return failure221("degenerate-normal-sum");
        for(unsigned i=0;i<count;++i)if(dot(direction,touches[i].normal)<=.0001f)return failure221("sum-not-outward-to-every-contact");
        for(unsigned i=1;i<=8;++i){
            Matrix candidate=actual.pose;const float distance=.02f*float(i);
            candidate.m[3]+=direction.x*distance;candidate.m[7]+=direction.y*distance;candidate.m[11]+=direction.z*distance;
            const auto result=query(candidate);if(result==ShapeQuery::Invalid)return failure221("candidate-query-invalid");
            if(result==ShapeQuery::Clear){point=candidate;return 1;}
        }
        return failure221("no-clear-endpoint-through-16cm");
    }
    float goalDifference=0;
    for(unsigned i=0;i<16;++i)goalDifference=(std::max)(goalDifference,std::abs(goal.m[i]-route.goal.m[i]));
    const auto shift=subtract(heldPosition(other.pose),heldPosition(route.peerPose));
    const auto turn=route.epoch?worldRotationVector(route.peerPose,other.pose):Vec3{};
    const bool changed=route.epoch!=epoch||route.world!=hand->world||route.hand!=hand->id||route.peer!=peer->id||
        route.revision!=hand->revision||route.peerRevision!=peer->revision||route.held!=held.body||goalDifference>1e-5f||
        dot(shift,shift)>.003f*.003f||dot(turn,turn)>.0174532925f*.0174532925f;
    if(changed) {
        static unsigned reports216=0;
        if(privateHandRouteTrace216()&&reports216++<96)log("Private route reset216: held=%llu oldHeld=%llu hand=%llu oldHand=%llu revision=%llu oldRevision=%llu peerRevision=%llu oldPeerRevision=%llu goalDifference=%.9g peerShift=%.9g peerTurn=%.9g oldQueries=%u",
            static_cast<unsigned long long>(held.body),static_cast<unsigned long long>(route.held),static_cast<unsigned long long>(hand->id),static_cast<unsigned long long>(route.hand),
            static_cast<unsigned long long>(hand->revision),static_cast<unsigned long long>(route.revision),static_cast<unsigned long long>(peer->revision),static_cast<unsigned long long>(route.peerRevision),
            goalDifference,std::sqrt(dot(shift,shift)),std::sqrt(dot(turn,turn)),route.route.queries());
        float ownLo[4]{},ownHi[4]{},peerLo[4]{},peerHi[4]{},peerLocalLo218[4]{},peerLocalHi218[4]{};
        if(!currentHandSolidBounds218(world,shape,ownLo,ownHi)||
           !currentHandSolidBounds218(world,peerShape,peerLocalLo218,peerLocalHi218))return reject("current-solid-hand-bounds218");
        float radiusSquared=0;
        for(unsigned i=0;i<3;++i){const float extent=(std::max)(std::abs(ownLo[i]),std::abs(ownHi[i]));radiusSquared+=extent*extent;}
        for(unsigned a=0;a<3;++a){peerLo[a]=1e10f;peerHi[a]=-1e10f;}
        for(unsigned corner218=0;corner218<8;++corner218) {
            const auto p218=transform(other.pose,{corner218&1?peerLocalHi218[0]:peerLocalLo218[0],
                corner218&2?peerLocalHi218[1]:peerLocalLo218[1],corner218&4?peerLocalHi218[2]:peerLocalLo218[2]});
            const float coordinates218[3]{p218.x,p218.y,p218.z};
            for(unsigned a=0;a<3;++a){peerLo[a]=(std::min)(peerLo[a],coordinates218[a]);peerHi[a]=(std::max)(peerHi[a],coordinates218[a]);}
        }
        route={};route.epoch=epoch;route.world=hand->world;route.hand=hand->id;route.peer=peer->id;
        route.revision=hand->revision;route.peerRevision=peer->revision;route.held=held.body;
        route.goal=goal;route.peerPose=other.pose;
        if(!route.route.begin(actual.pose,goal,{peerLo[0],peerLo[1],peerLo[2]},
            {peerHi[0],peerHi[1],peerHi[2]},std::sqrt(radiusSquared))) {
            static unsigned reports217=0;
            const auto distance217=subtract(heldPosition(actual.pose),heldPosition(goal));
            if(privateHandRouteTrace216()&&reports217++<8)log("Private route bounds217: side=%u radius=%.9g distance=%.9g startRigid=%d goalRigid=%d ownLo=(%.9g,%.9g,%.9g) ownHi=(%.9g,%.9g,%.9g) peerLo=(%.9g,%.9g,%.9g) peerHi=(%.9g,%.9g,%.9g)",
                side,std::sqrt(radiusSquared),std::sqrt(dot(distance217,distance217)),rigidMatrix(actual.pose),rigidMatrix(goal),
                ownLo[0],ownLo[1],ownLo[2],ownHi[0],ownHi[1],ownHi[2],peerLo[0],peerLo[1],peerLo[2],peerHi[0],peerHi[1],peerHi[2]);
            return reject("route-begin217");
        }
        // A replacement path may be shorter than the caller's old waypoint
        // index and finish all its queries in one advance. Publish Pending
        // once so the private caller resets that index before any point read.
        return 0;
    }
    const auto before=route.route.state();const auto start=GetTickCount64();
    const auto result=route.route.advance(8,query);
    if(privateHandRouteTrace216()&&route.route.queries()&&route.route.queries()%512==0)log("Private route progress216: held=%llu state=%u queries=%u points=%u",
        static_cast<unsigned long long>(held.body),unsigned(result),route.route.queries(),route.route.count());
    route.peakCallMs=(std::max)(route.peakCallMs,GetTickCount64()-start);++route.calls;
    if(before!=result&&reports214++<64)log("Private hand route214: side=%u result=%u queries=%u points=%u peakCallMs=%llu calls=%llu",
        side,unsigned(result),route.route.queries(),route.route.count(),static_cast<unsigned long long>(route.peakCallMs),
        static_cast<unsigned long long>(route.calls));
    if(privateHandRouteTrace216()&&before!=result&&
       (result==PrivateRouteState214::Blocked||result==PrivateRouteState214::Invalid)) {
        static unsigned failures225=0;
        if(failures225++<32) {
            const auto progress225=route.route.progress();
            log("Private route failure225: side=%u candidate=%u segment=%u sample=%u samples=%u queryLimit=%d hasRejected=%d rejected=[%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g]",
                side,progress225.candidate,progress225.segment,progress225.sample,progress225.samples,progress225.queryLimit,progress225.hasRejected,
                progress225.rejected.m[0],progress225.rejected.m[1],progress225.rejected.m[2],progress225.rejected.m[3],
                progress225.rejected.m[4],progress225.rejected.m[5],progress225.rejected.m[6],progress225.rejected.m[7],
                progress225.rejected.m[8],progress225.rejected.m[9],progress225.rejected.m[10],progress225.rejected.m[11],
                progress225.rejected.m[12],progress225.rejected.m[13],progress225.rejected.m[14],progress225.rejected.m[15]);
        }
    }
    if(result==PrivateRouteState214::Planning)return 0;
    if(result==PrivateRouteState214::StartContact)return -3;
    if(result==PrivateRouteState214::Blocked)return -2;
    if(result!=PrivateRouteState214::Ready||!route.route.point(index,point))return -1;
    return int(route.route.count());
}
int readNativePrivateHandClearance214(uint64_t epoch,unsigned side,const Matrix& pose) {
    Matrix unused;const auto result=readNativePrivateHandRoute214(epoch,side,pose,UINT_MAX,unused);
    return result==1||result==2?result:0;
}
bool readNativePrivateHandEscape214(uint64_t epoch,unsigned side,Matrix& goal) {
    return readNativePrivateHandRoute214(epoch,side,identity(),UINT_MAX-1,goal)==1;
}
static bool validHandShapeRequest(uint64_t epoch,unsigned fitIndex,void* world,float margin) {
    const auto* state=scriptLifecycle();
    if(!physicsReady||physicsDepth||destructionDepth||!bounds||!support||!state||!bvr_world_ready(state)||state->epoch!=epoch||fitIndex>=4||!world||
       field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable||!std::isfinite(margin)||margin<0||margin>.01f)return false;
    return true;
}
static bool cacheHandCandidate(uint64_t epoch,uint64_t ticket,unsigned fit,void* world,const Matrix (&local)[19]) {
    const unsigned side=fit%2;
    auto& candidate=candidates[side];
    bool same=candidate.ticket==ticket&&candidate.epoch==epoch&&candidate.world==world&&candidate.fit==fit&&candidate.shape&&candidate.margin;
    if(same && !std::memcmp(candidate.local,local,sizeof(local)))return true;
    HandCollisionPose checked;
    if(!handCollisionPose(fit,local,checked))return false;
    if(same)for(unsigned i=0;i<19;++i)for(unsigned j=0;j<16;++j)
        if(std::fabs(candidate.local[i].m[j]-local[i].m[j])>1e-6f)same=false;
    if(!same) {
        discardCandidate(side);
        candidate.ticket=ticket;candidate.epoch=epoch;candidate.fit=fit;
        candidate.world=world;
        std::memcpy(candidate.local,local,sizeof(local));
        // Both shapes use the same bone frames. Each factory still checks the
        // world and records its own build, including a failed allocation.
        const auto build=[&](Vec3& extent,float margin)->void*{
            PerfScope perf(Perf::ShapeBuild);
            if(!validHandShapeRequest(epoch,fit,world,margin))return nullptr;
            return buildFittedHand229(world,fit,checked,extent,margin);
        };
        candidate.shape=build(candidate.extent,0.f);
        Vec3 marginExtent;
        if(candidate.shape)candidate.margin=build(marginExtent,.003f);
        if(!candidate.shape||!candidate.margin){discardCandidate(side);return false;}
    }
    return true;
}
#include "gun_finger_query.inc"
bool readNativeHandFingers(uint64_t ticket,const float (&input)[5],const float (&seed)[5],float (&out)[5],unsigned* clearFingers) {
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!lease->warmed||!nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return false;
    unsigned side=bodyLeases.at(0)==ticket?0:1;
    if(bodyLeases.at(side)!=ticket)return false;
    for(unsigned f=0;f<5;++f)if(!std::isfinite(input[f])||input[f]<0||input[f]>1||!std::isfinite(seed[f])||seed[f]<0||seed[f]>1)return false;
    const auto fit=appliedFits[side];void* world=reinterpret_cast<void*>(lease->world);
    auto& state=fingerQueries[side];
    if(!ensureFingerQueries(side,fit,world,false))return false;
    if(!state.arcBoxes[5]) {
        const Matrix unit=identity();
        // R35 (user on 1395: "My fingers articulate so slowly when pressing grip or trigger near
        // doors, items, etc, when I'm not even touching anything"): the clear-arc proof used a
        // CUBE of side 2r round the finger's curl envelope, whose corners reach 1.7r (10-17 cm),
        // so any door, frame or table that close sent the finger to the budgeted per-link solver
        // (one physics step at a time, 48 pairs shared by five fingers). The envelope is a SPHERE
        // of radius r (finger_geometry.h); HPL's own sphere shape (0x14072fd60, CreateSphereShape:
        // world, radius in XMM1, offset) is that exact region.
        using CreateSphere=void* (*)(void*,float,const Matrix*);
        state.allDigits=wholeFingerEnvelope(state.envelope);
        for(unsigned f=0;f<6;++f) {
            const float radius=f==5?state.allDigits.radius:state.envelope[f].radius;
            state.arcBoxes[f]=reinterpret_cast<CreateSphere>(imageBase+bvr::retail::create_sphere)(world,radius,&unit);
            if(!state.arcBoxes[f]){discardFingerQueries(side);return false;}
        }
    }
    if(state.ticket!=ticket) {
        state.ticket=ticket;state.step=0;state.clearMask=0;state.closedMask=0;state.first=0;
        std::copy(seed,seed+5,state.safe);
    }
    const auto step=handPhysicsSteps[side];
    // A warmed body can already be the requested fist. Its committed shape is
    // solid at this very pose, even when something is touching its exterior.
    // Rechecking the open-to-closed sweep can only change the picture here.
    const bool fullInput=std::all_of(input,input+5,[](float v){return v==1.f;});
    if(fullInput && std::memcmp(appliedLocal[side],state.closedLocal,sizeof(state.closedLocal))==0){
        std::fill_n(state.safe,5,1.f);
        std::fill_n(out,5,1.f);
        if(clearFingers)*clearFingers=31;
        // A change of input, including one within this physics step, must
        // start at the committed shape and run the ordinary contact checks.
        state.step=0;
        state.clearMask=state.closedMask=0;
        return true;
    }
    if(step!=state.step) {
        HandBodyState body;if(!handJoints[side].snapshot(body)||!rigidMatrix(body.pose))return false;
        state.step=step;state.clearMask=0;state.closedMask=0;state.pairs=0;
        std::copy(input,input+5,state.request);
        // Private capture only: distinguish broadphase enumeration from the
        // native manifold calls before attempting any collision optimization.
        const bool capture321=privatePhysicalRoundSourceFrame();
        const auto clock321=[&](){LARGE_INTEGER t{};if(capture321)QueryPerformanceCounter(&t);return t.QuadPart;};
        const auto start321=clock321();
        long long pairTicks321=0,peakTicks321=0;void* peakShape321=nullptr;
        unsigned peakFinger321=0,peakJoint321=0;
        struct Neighbour {void* shape=nullptr;const void* raw=nullptr;Matrix pose{};SolidBounds worldBounds{},gunBounds322{};int parts=-1,compound=-1;bool peer=false,arcMiss=false;};
        struct Neighbours {Neighbour bodies[64];unsigned count=0;bool complete=true;};
        Neighbours neighbourhood[5];
        // Adjacent digit queries usually return the same nine or ten bodies.
        // These point into this call's stack only. Each digit still enumerates
        // its own native region and applies its own sphere-vs-bounds test.
        const Neighbour* known[64]{};unsigned knownCount=0;
        const void* ignored[64]{};unsigned ignoredCount=0;
        GunFingerParts gunParts[72];unsigned gunPartCount=0;
        GunFingerParts peerParts;
        bool peerExamined=false;
        struct CompoundBounds {
            SolidBounds children[32];unsigned count=0;
            bool misses(Vec3 center,float radius)const {
                for(unsigned i=0;i<count;++i)
                    if(!outsideFingerEnvelope(center,radius,children[i].minimum,children[i].maximum))return false;
                return count!=0;
            }
            bool misses(const SolidBounds& link)const {
                for(unsigned i=0;i<count;++i)if(!(solidBoundsGap(link,children[i])>.002f))return false;
                return count!=0;
            }
        };
        CompoundBounds compounds[4];unsigned compoundCount=0;
        const auto* peerHand=bodyLeases.find(bodyLeases.at(1-side));
        unsigned peerChecks=0,peerRejected=0;
        // A separated world AABB proves that the native convex leaves cannot
        // touch. Overlap, missing bounds or an unknown shape still use HPL.
        const auto peerMiss=[&](const SolidBounds& box){
            ++peerChecks;
            if(!box.valid||!peerParts.valid)return false;
            for(const auto& leaf:peerParts.leaves)
                if(!(solidBoundsGap(box,leaf.bounds)>.002f))return false;
            ++peerRejected;return true;
        };
        bool checkedGun322[8]{},liveGun322[8]{};
        const void* rawWorld=field<void*>(world,0x240);
        // Classify ALL fingers before one obstructed finger consumes the pair
        // budget. A palm/one-finger obstruction must not delay the other four.
        for(unsigned f=0;f<5;++f) {
            auto& neighbours=neighbourhood[f];const auto& envelope=state.envelope[f];
            const auto center=transform(body.pose,envelope.center);
            float lo[4]{center.x-envelope.radius,center.y-envelope.radius,center.z-envelope.radius,0};
            float hi[4]{center.x+envelope.radius,center.y+envelope.radius,center.z+envelope.radius,0};
            ShapeQueryBodies scan;scanBodies(rawWorld,lo,hi,ShapeQueryBodies::collect,&scan);
            if(scan.incomplete){neighbours.complete=false;continue;}
            for(unsigned i=0;i<scan.count;++i) {
                const auto* raw=scan.bodies[i];
                if(std::find(ignored,ignored+ignoredCount,raw)!=ignored+ignoredCount)continue;
                unsigned k=0;
                while(k<knownCount&&known[k]->raw!=raw)++k;
                if(k<knownCount){
                    const auto& item=*known[k];const auto& bb=item.worldBounds;
                    if(!bb.valid||!outsideFingerEnvelope(center,envelope.radius,bb.minimum,bb.maximum))
                        neighbours.bodies[neighbours.count++]=item;
                    continue;
                }
                auto* wrapper=bodyData(raw);
                if(!wrapper||field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2c0)!=rawWorld||field<void*>(wrapper,0x2b8)!=raw) {neighbours.complete=false;break;}
                if(excludedHandPair(raw,wrapper,side)){
                    if(ignoredCount<64)ignored[ignoredCount++]=raw;
                    continue;
                }
                auto* shape=field<void*>(wrapper,0x130);
                if(!shape||field<void*>(shape,0x68)!=world||!field<void*>(shape,0x118)){neighbours.complete=false;break;}
                auto& item=neighbours.bodies[neighbours.count++];item.shape=shape;item.raw=raw;
                float native[16]{};getBodyMatrix(raw,native);
                for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)item.pose.m[r*4+c]=native[c*4+r];
                if(!rigidMatrix(item.pose)){neighbours.complete=false;break;}
                float low[4]{},high[4]{};
                bounds(field<void*>(shape,0x118),native,low,high);
                Vec3 lower{low[0],low[1],low[2]},upper{high[0],high[1],high[2]};
                item.worldBounds={lower,upper,finite(lower)&&finite(upper)&&
                    lower.x<=upper.x&&lower.y<=upper.y&&lower.z<=upper.z};
                if(item.worldBounds.valid && outsideFingerEnvelope(center,envelope.radius,lower,upper)){
                    --neighbours.count;
                    continue;
                }
                if(peerHand&&peerHand->warmed&&peerHand->world==lease->world&&peerHand->epoch==lease->epoch&&
                   peerHand->body==reinterpret_cast<uintptr_t>(wrapper)&&field<int>(shape,0x1c)==7){
                    if(!peerExamined){
                        peerExamined=true;
                        prepareGunFingerParts(world,shape,item.pose,peerParts);
                    }
                    item.peer=peerParts.valid;
                }
                // Current broadphase body plus independently validated owned
                // assembly: no arbitrary shape is assigned gun semantics.
                for(unsigned g=0;g<8;++g){const auto& gun=weaponAssemblies[g];
                    if(gun.world!=world||gun.kind>1||gun.count>9)continue;
                    for(unsigned part=0;part<gun.count;++part){const auto& member=gun.bodies[part];
                        if(member.wrapper!=wrapper||member.raw!=raw||member.shape!=shape)continue;
                        if(!checkedGun322[g]){checkedGun322[g]=true;liveGun322[g]=weaponAssemblyLive(gun);}
                        if(!liveGun322[g]||field<int>(shape,0x1c)!=7)continue;
                        // Same verified HPL compound-local bounds getters as
                        // whole-hand clearance302; transformed in this call.
                        Vec3 low{},high{};using Getter=Vec3* (*)(void*,Vec3*);
                        auto* box=static_cast<unsigned char*>(shape)+0x80;
                        reinterpret_cast<Getter>(imageBase+bvr::retail::bounds_local_low)(box,&low);
                        reinterpret_cast<Getter>(imageBase+bvr::retail::bounds_local_high)(box,&high);
                        item.gunBounds322=transformSolidBounds(low,high,item.pose);
                    }
                }
                if(!item.gunBounds322.valid&&field<int>(shape,0x1c)==7&&offeredWeaponPart655(world,wrapper,raw)>=0){
                    Vec3 low{},high{};using Getter=Vec3* (*)(void*,Vec3*);
                    auto* box=static_cast<unsigned char*>(shape)+0x80;
                    reinterpret_cast<Getter>(imageBase+bvr::retail::bounds_local_low)(box,&low);
                    reinterpret_cast<Getter>(imageBase+bvr::retail::bounds_local_high)(box,&high);
                    item.gunBounds322=transformSolidBounds(low,high,item.pose);
                }
                if(item.gunBounds322.valid){
                    for(unsigned p=0;p<gunPartCount;++p)if(gunParts[p].shape==shape&&gunParts[p].valid){item.parts=int(p);break;}
                    if(item.parts<0&&gunPartCount<72){
                        const unsigned p=gunPartCount++;
                        if(prepareGunFingerParts(world,shape,item.pose,gunParts[p]))item.parts=int(p);
                    }
                }
                // Loose furniture can have a hand-sized opening between several
                // solids. The broadphase box includes the opening. Keep actual
                // instance bounds for this query only; overlapping leaves still
                // use the unmodified HPL narrow phase.
                if(!item.peer && !item.gunBounds322.valid && field<int>(shape,0x1c)==7 && compoundCount<4){
                    static const auto info=procedure<void (*)(const void*,void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionGetInfo");
                    const void* collision=field<void*>(shape,0x118);
                    // HPL's CheckShapeCollision passes shape+0x118, even if
                    // Newton created a distinct collision instance for the body.
                    if(info && collision){
                        alignas(16) unsigned char data[512]{};
                        info(collision,data);
                        Matrix parent{};
                        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)
                            parent.m[4*r+c]=field<float>(data,(4*c+r)*4);
                        const int count=field<int>(data,80);
                        const auto children=field<const void* const*>(data,88);
                        if(field<int>(data,64)==5 && rigidMatrix(parent) && children && count>0 && count<=32){
                            const Matrix parentPose=multiply(item.pose,parent);
                            auto& boxes=compounds[compoundCount];
                            unsigned n=0;
                            for(;n<unsigned(count) && children[n];++n){
                                alignas(16) unsigned char childInfo[512]{};
                                info(children[n],childInfo);
                                if(field<int>(childInfo,64)==0){
                                    Matrix local{};
                                    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)
                                        local.m[4*r+c]=field<float>(childInfo,(4*c+r)*4);
                                    const Vec3 half{field<float>(childInfo,80)*.5f,field<float>(childInfo,84)*.5f,field<float>(childInfo,88)*.5f};
                                    if(!finite(half)||half.x<=0||half.y<=0||half.z<=0||!rigidMatrix(local))break;
                                    boxes.children[n]=transformSolidBounds({-half.x,-half.y,-half.z},half,multiply(parentPose,local));
                                    if(!boxes.children[n].valid)break;
                                    continue;
                                }
                                alignas(16) float l[4]{},h[4]{};
                                float childFrame[16];
                                for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)childFrame[c*4+r]=parentPose.m[4*r+c];
                                bounds(children[n],childFrame,l,h);
                                const Vec3 a{l[0],l[1],l[2]},b{h[0],h[1],h[2]};
                                if(!finite(a)||!finite(b)||a.x>b.x||a.y>b.y||a.z>b.z)break;
                                boxes.children[n]={a,b,true};
                            }
                            if(n==unsigned(count)){boxes.count=n;item.compound=int(compoundCount++);}
                        }
                    }
                }
                if(knownCount<64)known[knownCount++]=&item;
            }
            if(neighbours.complete&&!neighbours.count){state.clearMask|=1u<<f;state.safe[f]=input[f];}
        }
        const auto scanned321=clock321();
        bool retry=false;
        const auto pair=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
        // SOMA's full-motion clearance principle: a mesh's broadphase box
        // alone is not evidence that it obstructs a finger. This conservative
        // box contains the entire analytic curl envelope, not only endpoints.
        // Native no-contact against EVERY current neighbour proves the whole
        // arc clear. Unknown/overlapping/incomplete work retains the original
        // per-link solver. No clear proof survives the next physics boundary.
        // Keep the original48-link budget; bound extra cheap probes separately
        // so a dense neighbourhood cannot starve the existing contact solver.
        unsigned arcPairs981=0;
        // One separating query can prove all five curl envelopes clear of the
        // same body. Reuse that proof only within this immutable physics step.
        unsigned totalCandidates=0;
        for(const auto& digit:neighbourhood)totalCandidates+=digit.count;
        Matrix wholePose=body.pose;
        const auto wholeCenter=transform(body.pose,state.allDigits.center);
        wholePose.m[3]=wholeCenter.x;wholePose.m[7]=wholeCenter.y;wholePose.m[11]=wholeCenter.z;
        const void* sharedBodies[16]{};
        bool sharedClear[16]{};
        unsigned sharedCount=0,sharedMisses=0;
        const auto treeMiss=[&](const Neighbour& other,Vec3 center,float radius){
            static const auto info=procedure<void (*)(const void*,void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionGetInfo");
            static const auto faces=procedure<NewtonTreeFaces>(GetModuleHandleW(L"Newton.dll"),"NewtonTreeCollisionGetVertexListIndexListInAABB");
            auto* tree=field<void*>(other.shape,0x118);
            if(!info||!faces||tree!=bodyCollision(other.raw))return false;
            alignas(16) unsigned char metadata[512]{};
            info(tree,metadata);
            if(field<int>(metadata,64)!=9 || field<void*>(tree,0x1d8))return false;
            for(unsigned i=0;i<16;++i)if(field<float>(metadata,i*4)!=(i%5==0?1.f:0.f))return false;
            return fingerEnvelopeMissesTree(faces,tree,transform(inverseRigid(other.pose),center),radius);
        };
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
        const char* ringReason="no neighbours";
        void* ringObstacle=nullptr;
        const unsigned ringCount=neighbourhood[3].count;
        if(!neighbourhood[3].complete)ringReason="incomplete";
#endif
        for(unsigned order=0;order<5;++order) {
            const unsigned f=(state.first+order)%5;auto& neighbours=neighbourhood[f];
            if((state.clearMask&(1u<<f))||!neighbours.complete)continue;
            Matrix arc=body.pose;const auto center=transform(body.pose,state.envelope[f].center);
            arc.m[3]=center.x;arc.m[7]=center.y;arc.m[11]=center.z;
            bool clear=true;
            for(unsigned n=0;n<neighbours.count;++n) {
                auto& other=neighbours.bodies[n];
                if(totalCandidates>32 && !other.peer && other.parts<0 && !other.gunBounds322.valid &&
                   field<int>(other.shape,0x1c)<7){
                    unsigned k=0;while(k<sharedCount && sharedBodies[k]!=other.raw)++k;
                    if(k==sharedCount && k<16 && sharedMisses<2){
                        ++sharedCount;sharedBodies[k]=other.raw;
                        const int kind=field<int>(other.shape,0x1c);
                        if(kind==6){
                            sharedClear[k]=treeMiss(other,wholeCenter,state.allDigits.radius);
                        }else if(kind>=1 && kind<=5){
                            sharedClear[k]=queryNativePair(pair,world,state.arcBoxes[5],wholePose,other.shape,other.pose)==ShapeQuery::Clear;
                        }
                        if(!sharedClear[k])++sharedMisses;
                    }
                    if(k<sharedCount && sharedClear[k]){other.arcMiss=true;continue;}
                }
                if(other.compound>=0 && compounds[other.compound].misses(center,state.envelope[f].radius)){
                    other.arcMiss=true;continue;
                }
                if(arcPairs981>=32){
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
                    if(f==3)ringReason="budget";
#endif
                    clear=false;break;}
                // R16 (1175 headset freeze, bunker-vr-19564 stall trace): this
                // unscoped arc-box probe against a held shotgun's full compound
                // (coarse hulls) never returned from Newton's convex solver
                // (newton+0x8bf20 via the 0x98790 hook) right after a hand-over.
                // Gun parts are queried only through their prepared parts or the
                // bounded leaf scope (per-link path below); never here.
                if(other.gunBounds322.valid||other.parts>=0){clear=false;break;}
                if(other.peer){
                    const float r=state.envelope[f].radius;
                    const SolidBounds box{{center.x-r,center.y-r,center.z-r},{center.x+r,center.y+r,center.z+r},true};
                    if(peerMiss(box)){other.arcMiss=true;continue;}
                }
                ++arcPairs981;
                if(queryNativePair(pair,world,state.arcBoxes[f],arc,other.shape,other.pose)!=ShapeQuery::Clear){
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
                    if(f==3){ringReason="envelope";ringObstacle=other.shape;}
#endif
                    clear=false;break;
                }
                const int kind=field<int>(other.shape,0x1c);
                if(kind>=1 && kind<=5)other.arcMiss=true;
            }
            if(clear){state.clearMask|=1u<<f;state.safe[f]=input[f];}
        }
        for(unsigned order=0;order<5;++order) {
            const unsigned f=(state.first+order)%5;auto& neighbours=neighbourhood[f];
            if(state.clearMask&(1u<<f))continue;
            if(!neighbours.complete){retry=true;continue;}
            // R35: a finger opening (uncurling) leaves what it closed on; it follows its input at
            // once instead of waiting for the swept solver (visual articulation only).
            if(input[f]<state.safe[f]){state.safe[f]=input[f];continue;}
            if(std::fabs(state.safe[f]-input[f])<.0015f)continue;
            // Arc classification stops at the first obstruction. Bodies later in
            // this digit's list can still be known clear from another digit.
            for(unsigned n=0;n<neighbours.count;++n){
                auto& other=neighbours.bodies[n];
                for(unsigned k=0;k<sharedCount;++k)
                    if(sharedClear[k] && sharedBodies[k]==other.raw){other.arcMiss=true;break;}
            }
            Matrix initial[19],desired[19];
            if(!fingerMatrices(fit,f,state.safe[f],body.pose,initial)||!fingerMatrices(fit,f,input[f],body.pose,desired))return false;
            auto signature=[&](const Matrix (&matrices)[19],FingerLinkContact (&contacts)[19]) {
                for(unsigned i=0;i<19;++i)if(handJointDefinitions[side][i].finger==f) {
                    auto& aggregate=contacts[i];aggregate.center={matrices[i].m[3],matrices[i].m[7],matrices[i].m[11]};aggregate.valid=true;
                    const auto& link=metricHandFits[fit].fingers[i];
                    const auto exactBounds=fittedFingerBounds(matrices[i],link.radius,link.height);
                    SolidBounds fingerBounds322{};bool boundsRead322=false;
                    for(unsigned n=0;n<neighbours.count;++n) {
                        const auto& other=neighbours.bodies[n];
                        // Every queried capsule is inside this digit's swept envelope.
                        // A prior separation proof remains valid for this fixed body pose.
                        if(other.arcMiss)continue;
                        if(solidBoundsGap(exactBounds,other.worldBounds)>.002f)continue;
                        if(other.compound>=0 && compounds[other.compound].misses(exactBounds))continue;
                        if(other.peer && peerMiss(exactBounds))continue;
                        if(!boundsRead322){
                            boundsRead322=true;
                            // Finger shapes can themselves be compounds. Newton's
                            // AABB covers all leaves in the current pose.
                            float matrix[16],lo[4],hi[4];
                            for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col)
                                matrix[row*4+col]=matrices[i].m[col*4+row];
                            bounds(field<void*>(state.shapes[i],0x118),matrix,lo,hi);
                            const Vec3 lower{lo[0],lo[1],lo[2]},upper{hi[0],hi[1],hi[2]};
                            fingerBounds322={lower,upper,finite(lower)&&finite(upper)&&
                                lower.x<=upper.x&&lower.y<=upper.y&&lower.z<=upper.z};
                        }
                        if(solidBoundsGap(fingerBounds322,other.worldBounds)>.002f)continue;
                        if(state.pairs>=48){retry=true;return false;}++state.pairs;
                        const auto before321=clock321();
                        ammo::kernel::FingerQueryScope323 scope323(other.gunBounds322.valid?const_cast<void*>(rawWorld):nullptr,
                            field<void*>(state.shapes[i],0x118),field<void*>(other.shape,0x118));
                        auto contact=other.parts>=0?
                            queryGunFingerParts(world,field<void*>(state.shapes[i],0x118),matrices[i],fingerBounds322,exactBounds,gunParts[other.parts]):
                            queryNativeContactBounded322(pair,world,state.shapes[i],matrices[i],other.shape,other.pose,
                                fingerBounds322,other.gunBounds322);
                        const auto elapsed321=clock321()-before321;
                        pairTicks321+=elapsed321;
                        if(elapsed321>peakTicks321){peakTicks321=elapsed321;peakShape321=other.shape;peakFinger321=f;peakJoint321=i;}
                        if(!contact.valid){retry=true;return false;}
                        if(contact.hit&&(!aggregate.hit||contact.depth>aggregate.depth))aggregate=contact;
                    }
                }
                return true;
            };
            FingerLinkContact baseline[19]{};
            if(!signature(initial,baseline))continue;
            float travel=0;
            for(unsigned i=0;i<19;++i)if(handJointDefinitions[side][i].finger==f) {
                // Include both ends of the capsule, not only its centre.
                for(float sign:{-1.f,1.f}) {
                    const Vec3 point{sign*metricHandFits[fit].fingers[i].height*.5f,0,0};
                    const auto movement=subtract(transform(desired[i],point),transform(initial[i],point));
                    travel=std::max(travel,std::sqrt(dot(movement,movement)));
                }
            }
            const float start=state.safe[f],delta=input[f]-start;
            const auto swept=sweepFinger(travel,[&](float fraction) {
                Matrix candidate[19];FingerLinkContact contacts[19]{};
                if(!fingerMatrices(fit,f,start+delta*fraction,body.pose,candidate)||!signature(candidate,contacts))return -1;
                for(unsigned i=0;i<19;++i)if(handJointDefinitions[side][i].finger==f&&!fingerContactAllows(baseline[i],contacts[i]))return 0;
                return 1;
            });
            state.safe[f]=start+delta*swept.fraction;
            retry=retry||!swept.complete;
        }
        if(retry)state.first=(state.first+1)%5;
        // When the physical solver has already closed a digit, an obstacle
        // beside its open pose need not displace its closed presentation.
        // Certify only this fixed endpoint, never extra travel or a later curl.
        if(fullInput){
            for(unsigned f=0;f<5;++f){
                const auto& neighbours=neighbourhood[f];
                if((state.clearMask&(1u<<f))||state.safe[f]!=1.f||!neighbours.complete)continue;
                const auto center=transform(body.pose,state.closed[f].center);
                bool clear=true;
                for(unsigned n=0;n<neighbours.count;++n){
                    const auto& other=neighbours.bodies[n];
                    if(other.arcMiss)continue;
                    unsigned k=0;while(k<sharedCount&&sharedBodies[k]!=other.raw)++k;
                    if(k<sharedCount&&sharedClear[k])continue;
                    const auto& bb=other.worldBounds;
                    if(bb.valid&&outsideFingerEnvelope(center,state.closed[f].radius,bb.minimum,bb.maximum))continue;
                    if(other.compound>=0 && compounds[other.compound].misses(center,state.closed[f].radius))continue;
                    if(field<int>(other.shape,0x1c)==6 && treeMiss(other,center,state.closed[f].radius))continue;
                    // The two displayed endpoint poses can be clear even when
                    // the empty space between their link capsules is occupied.
                    // Both endpoints must pass, including the physical peer.
                    for(const auto& pose:state.closedLinks){
                        for(unsigned j=0;j<19 && clear;++j){
                            if(handJointDefinitions[side][j].finger!=f)continue;
                            const auto p=transform(body.pose,pose[j].center);
                            const auto r=pose[j].radius;
                            if(bb.valid && outsideFingerEnvelope(p,r,bb.minimum,bb.maximum))continue;
                            if(other.compound>=0 && compounds[other.compound].misses(p,r))continue;
                            if(other.peer && peerMiss({{p.x-r,p.y-r,p.z-r},{p.x+r,p.y+r,p.z+r},true}))continue;
                            if(field<int>(other.shape,0x1c)==6 && treeMiss(other,p,r))continue;
                            clear=false;
                        }
                    }
                    if(!clear)break;
                }
                if(clear)state.closedMask|=1u<<f;
            }
        }
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
        static unsigned traceCount[2]{},lastClear[2]{};
        const unsigned ringClear=state.clearMask&8;
        if(capture321 && input[3]>.99f && traceCount[side]<512 && ringClear!=lastClear[side]
           && GetTickCount64()<perfState().shellCaptureUntil.load()){
            ++traceCount[side];
            log("R77 full squeeze: side=%u step=%llu ringClear=%u reason=%s candidates=%u obstacle=%p type=%d arc=%u pairs=%u retry=%d safe=%.3f",
                side,(unsigned long long)step,ringClear,ringReason,ringCount,ringObstacle,
                ringObstacle?field<int>(ringObstacle,0x1c):-1,arcPairs981,state.pairs,retry,state.safe[3]);
        }
        lastClear[side]=input[3]>.99f?ringClear:16;
        if(capture321 && input[3]>.99f && state.safe[3]<.95f && step%12<2 &&
           GetTickCount64()<perfState().shellCaptureUntil.load()){
            const auto& ring=neighbourhood[3];
            unsigned proved=0;
            for(unsigned k=0;k<sharedCount;++k)proved+=sharedClear[k];
            log("R77 constrained ring: side=%u step=%llu complete=%d safe=%f candidates=%u proved=%u reason=%s pairs=%u retry=%d",
                side,(unsigned long long)step,ring.complete,state.safe[3],ring.count,proved,ringReason,state.pairs,retry);
            static unsigned detailed[2]{};
            if(side==0 && detailed[side]<10 && ring.count>5){
                ++detailed[side];
                const auto center=transform(body.pose,state.envelope[3].center);
                for(unsigned n=0;n<ring.count;++n){
                    const auto& other=ring.bodies[n];
                    unsigned k=0;while(k<sharedCount && sharedBodies[k]!=other.raw)++k;
                    if(other.arcMiss || (k<sharedCount && sharedClear[k]))continue;
                    const int count=other.compound<0?0:compounds[other.compound].count;
                    log("R77 remaining body: step=%llu side=%u native=%p hpl=%d compound=%d leaves=%d peer=%d position=%.3f,%.3f,%.3f ring=%.3f,%.3f,%.3f radius=%.3f",
                        (unsigned long long)step,side,other.raw,field<int>(other.shape,0x1c),other.compound,count,other.peer,
                        other.pose.m[3],other.pose.m[7],other.pose.m[11],center.x,center.y,center.z,state.envelope[3].radius);
                    if(!other.peer && other.compound<0 && field<int>(other.shape,0x1c)==7){
                        static const auto info=procedure<void (*)(const void*,void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionGetInfo");
                        alignas(16) unsigned char data[512]{};
                        const auto* shape=field<void*>(other.shape,0x118);
                        if(info && shape){
                            info(shape,data);
                            log("R77 compound admission: same=%d type=%d count=%d known=%u parts=%d gun=%d root=(%.4f,%.4f,%.4f,%.4f) offset=(%.4f,%.4f,%.4f)",
                                shape==bodyCollision(other.raw),field<int>(data,64),field<int>(data,80),compoundCount,other.parts,other.gunBounds322.valid,
                                field<float>(data,0),field<float>(data,20),field<float>(data,40),field<float>(data,60),
                                field<float>(data,48),field<float>(data,52),field<float>(data,56));
                        }
                    }
                }
            }
        }
#endif
        if(capture321){
            const auto end321=clock321();LARGE_INTEGER frequency321{};QueryPerformanceFrequency(&frequency321);
            const double ms321=1000.0/double(frequency321.QuadPart);
            static unsigned articulation980=0;
            bool delayed980=false;
            for(unsigned f=0;f<5;++f)delayed980|=std::fabs(input[f]-state.safe[f])>.02f;
            if((delayed980||arcPairs981)&&articulation980++<128)
                log("Finger articulation981: side=%u step=%llu clear=%u pairs=%u arcPairs=%u retry=%d request=(%.3f,%.3f,%.3f,%.3f,%.3f) safe=(%.3f,%.3f,%.3f,%.3f,%.3f) neighbours=%u,%u,%u,%u,%u",
                    side,static_cast<unsigned long long>(step),state.clearMask,state.pairs,arcPairs981,retry,
                    input[0],input[1],input[2],input[3],input[4],state.safe[0],state.safe[1],state.safe[2],state.safe[3],state.safe[4],
                    neighbourhood[0].count,neighbourhood[1].count,neighbourhood[2].count,neighbourhood[3].count,neighbourhood[4].count);
            static unsigned peerReports=0;
            if(peerChecks&&peerReports<96){++peerReports;
                log("Private peer finger bounds: side=%u step=%llu checks=%u clear=%u costMs=%.3f",
                    side,static_cast<unsigned long long>(step),peerChecks,peerRejected,(end321-start321)*ms321);
            }
            static unsigned reports321=0;
            if((end321-start321)*ms321>=12.0&&reports321++<32)
                log("Finger cost321: side=%u step=%llu totalMs=%.3f scanMs=%.3f pairMs=%.3f peakMs=%.3f pairs=%u peakShape=%p finger=%u joint=%u neighbours=%u,%u,%u,%u,%u",
                    side,static_cast<unsigned long long>(step),(end321-start321)*ms321,(scanned321-start321)*ms321,
                    pairTicks321*ms321,peakTicks321*ms321,state.pairs,peakShape321,peakFinger321,peakJoint321,
                    neighbourhood[0].count,neighbourhood[1].count,neighbourhood[2].count,neighbourhood[3].count,neighbourhood[4].count);
        }
    }
    // Clear full-arc envelopes allow immediate XR-cadence articulation without
    // waiting for the next physics tick or a coarse collision-body rebuild.
    for(unsigned f=0;f<5;++f)out[f]=(state.clearMask&(1u<<f))?input[f]:state.safe[f];
    if(clearFingers)*clearFingers=state.clearMask|
        (fullInput?state.closedMask:0u);
    return true;
}
void cancelNativeHandCandidate(uint64_t epoch,unsigned side) {
    if(side<2&&!physicsDepth&&!destructionDepth&&scriptLifecycle()&&candidates[side].epoch==epoch)discardCandidate(side);
}
ShapeQuery prepareNativeHandPose(uint64_t ticket,unsigned fit,const Matrix (&local)[19]) {
    const auto* lease=bodyLeases.find(ticket);const auto* state=scriptLifecycle();
    if(physicsDepth||destructionDepth||!state||!lease||fit>=4||bodyLeases.at(fit%2)!=ticket||
       state->epoch!=lease->epoch||!lease->warmed||!bvr_world_ready(state)||bvr_hands_suspended(state))return ShapeQuery::Invalid;
    const unsigned side=fit%2;
    if(!cacheHandCandidate(lease->epoch,ticket,fit,reinterpret_cast<void*>(lease->world),local))return ShapeQuery::Invalid;
    const auto& candidate=candidates[side];
    HandBodyState physical;
    if(!handJoints[side].snapshot(physical))return ShapeQuery::Invalid;
    // 2026-11-10 performance: the margin shape is the same fitted parts grown
    // by 3 mm (boxes +2m, capsule radius +m at identical placements), so it
    // encloses the shape and scans a superset of bodies. A clear margin proves
    // a clear shape: one broadphase query instead of two on the common path
    // (profile: up to 2.5 ms each near map geometry). A margin hit still queries
    // the shape and returns exactly what the shape-then-margin order returned.
    const auto margin=queryNativeHandShape(lease->epoch,candidate.world,candidate.margin,physical.pose,fit%2);
    if(margin==ShapeQuery::Clear)return margin;
    const auto result=queryNativeHandShape(lease->epoch,candidate.world,candidate.shape,physical.pose,fit%2);
    if(result!=ShapeQuery::Clear)return result;
    return margin;
}
void* createNativeHandShape(uint64_t epoch,unsigned fitIndex,void* world,const Matrix (&local)[19],Vec3& extent,float margin) {
    PerfScope perf(Perf::ShapeBuild);
    if(!validHandShapeRequest(epoch,fitIndex,world,margin))return nullptr;
    HandCollisionPose pose;
    if(!handCollisionPose(fitIndex,local,pose))return nullptr;
    return buildFittedHand229(world,fitIndex,pose,extent,margin);
}
static uint64_t adoptHandShape(uint64_t epoch,unsigned fit,void* world,void* shape,Vec3 dimensions,
                              const Matrix (&local)[19],const Matrix& pose) {
    PerfScope perf(Perf::BodyCreate);
    const ProbeName name;
    void* body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,shape,.25f);
    if(!body){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return 0;}
    const uint64_t ticket=bodyLeases.adopt(fit%2,epoch,reinterpret_cast<uintptr_t>(world),reinterpret_cast<uintptr_t>(body));
    traceTargetClear261(fit%2,__LINE__);targetTicks[fit%2]=0;
    handRequests[fit%2]={};
    handPhysicsSteps[fit%2]=0;
    contactClearSteps[fit%2]=0;gestureMotion[fit%2].reset();gestureResumeFlags[fit%2]=0;
    targetHistory[fit%2].reset();handIdle[fit%2].reset();handAsleep[fit%2]=false;recoveryHold[fit%2]=0;
    const float extent[]{dimensions.x,dimensions.y,dimensions.z};
    void* nativeBody=field<void*>(body,0x2b8);
    if(!ticket||!nativeBody||!configureBody(body,nativeBody,extent,pose,false)||
       !handJoints[fit%2].attach(field<void*>(world,0x240),nativeBody)) {
        reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,body);return 0;
    }
    if(privateWorldActive&&injectCandidateFailure) {
        injectCandidateFailure=false;
        reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,body);return 0;
    }
    appliedFits[fit%2]=fit;std::memcpy(appliedLocal[fit%2],local,sizeof(local));
    log("Native hand body leased: id=%llu epoch=%llu fit=%u dormant=1",static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(epoch),fit);
    return ticket;
}
uint64_t createNativeHandBody(uint64_t epoch,unsigned fit,void* world,const Matrix (&local)[19],const Matrix& pose) {
    // Shape creation checks the live script epoch and the outer physics fence.
    if(fit>=4||bodyLeases.at(fit%2)||!rigidMatrix(pose))return 0;
    Vec3 dimensions;
    void* shape=createNativeHandShape(epoch,fit,world,local,dimensions);
    return shape?adoptHandShape(epoch,fit,world,shape,dimensions,local,pose):0;
}
bool nativeHandWorldReady(uint64_t epoch,void* world) {
    const auto* state=scriptLifecycle();
    return physicsReady&&!physicsDepth&&!destructionDepth&&state&&state->epoch==epoch&&
        bvr_world_ready(state)&&!bvr_hands_suspended(state)&&
        world&&playerBodies.ready(epoch,reinterpret_cast<uintptr_t>(world));
}
void clearNativeFlareContact() {
    if(!physicsDepth&&!destructionDepth)clearFlareContactProxy();
}
void clearNativeHealthContact() {
    if(!physicsDepth&&!destructionDepth)for(unsigned part=0;part<2;++part)clearHealthContactProxy(part);
}
bool updateNativeHealthContact(uint64_t epoch,const EntityIdentity& source,unsigned part,const Matrix& pose,bool enabled) {
    return updateNativeHealthContactFor(epoch,source,part,pose,enabled,0);
}
// R38 A2: the tin/lid contact for the work hand `side` (the other hand holds the tin).
bool updateNativeHealthContactFor(uint64_t epoch,const EntityIdentity& source,unsigned part,const Matrix& pose,bool enabled,unsigned side) {
    if(part>=2||side>1||physicsDepth||destructionDepth)return false;
    auto& proxy=healthContactProxies[part];
    if(grabIntent.busy()){clearHealthContactProxy(part);return false;}
    if(proxy.retiring)clearHealthContactProxy(part);
    if(!enabled){clearHealthContactProxy(part);return true;}
    const auto* hand=bodyLeases.find(bodyLeases.at(side));
    auto* world=hand?reinterpret_cast<void*>(hand->world):nullptr;
    if(!hand||hand->epoch!=epoch||!hand->warmed||!nativeHandWorldReady(epoch,world)||!rigidMatrix(pose)) {
        clearHealthContactProxy(part);return false;
    }
    auto* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&source);
    if(!owner||field<unsigned char>(owner,0x610)){clearHealthContactProxy(part);return false;}
    if(proxy.body&&(proxy.world!=world||proxy.epoch!=epoch||proxy.owner!=source||proxy.side!=side))clearHealthContactProxy(part);
    if(!proxy.body) {
        auto* shape=part?createHealthTinDisc(world,healthTinLid):createHealthTinShape(world);
        if(!shape)return false;
        ProbeName name;std::strcpy(name.text,part?"BVR_tin_lid":"BVR_tin_body");name.length=std::strlen(name.text);
        auto* body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,shape,0.f);
        if(!body){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
        proxy={world,body,source,epoch,GetTickCount64()};proxy.side=side;
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::scriptable_set_saved)(body,false);
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_character_collision)(body,false);
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_gravity)(body,false);
    }
    auto* raw=field<void*>(proxy.body,0x2b8);
    using Transform=void (*)(const void*,const float*,int);
    auto module=GetModuleHandleW(L"Newton.dll");
    const auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    if(!raw||!callback||!setMatrix||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback) {
        clearHealthContactProxy(part);return false;
    }
    if(!proxy.positioned||std::memcmp(proxy.pose.m,pose.m,sizeof(pose.m))) {
        float native[16]{};
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[r*4+c]=pose.m[c*4+r];
        setMatrix(raw,native);callback(raw)(raw,native,0);
        proxy.pose=pose;proxy.positioned=true;
    }
    proxy.stamp=GetTickCount64();return true;
}
bool updateNativeFlareContact(uint64_t epoch,const EntityIdentity& source,const Matrix& pose,bool enabled) {
    return updateNativeFlareContactFor(epoch,source,pose,enabled,0);
}
// R38 A2: the flare cap contact for the work hand `side` (the other hand holds the flare).
bool updateNativeFlareContactFor(uint64_t epoch,const EntityIdentity& source,const Matrix& pose,bool enabled,unsigned side) {
    if(side>1||physicsDepth||destructionDepth)return false;
    if(grabIntent.busy()){clearFlareContactProxy();return false;}
    if(flareContactProxy.retiring)clearFlareContactProxy();
    if(fineCylinderProbe118.retiring)clearFineCylinderProbe118();
    if(shotgunContact157.retiring)clearShotgunRoundContact157();
    if(!enabled){clearFlareContactProxy();return true;}
    const auto* hand=bodyLeases.find(bodyLeases.at(side));
    auto* world=hand?reinterpret_cast<void*>(hand->world):nullptr;
    if(!hand||hand->epoch!=epoch||!hand->warmed||!nativeHandWorldReady(epoch,world)||!rigidMatrix(pose)) {
        clearFlareContactProxy();return false;
    }
    // Resolve full generation-bearing identity before reading deletion state.
    auto* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&source);
    if(!owner||field<unsigned char>(owner,0x610)){clearFlareContactProxy();return false;}
    if(flareContactProxy.body&&(flareContactProxy.world!=world||flareContactProxy.epoch!=epoch||flareContactProxy.owner!=source||flareContactProxy.side!=side))
        clearFlareContactProxy();
    if(!flareContactProxy.body) {
        auto* shape=createFlareContactShape(world);if(!shape)return false;
        ProbeName name;std::strcpy(name.text,"BVR_flare_plug");name.length=14;
        auto* body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,shape,0.f);
        if(!body){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
        flareContactProxy={world,body,source,epoch,GetTickCount64()};flareContactProxy.side=side;
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::scriptable_set_saved)(body,false);
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_character_collision)(body,false);
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_gravity)(body,false);
    }
    auto* body=flareContactProxy.body;auto* raw=field<void*>(body,0x2b8);
    auto module=GetModuleHandleW(L"Newton.dll");
    using Transform=void (*)(const void*,const float*,int);
    auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    if(!raw||!callback||!setMatrix||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback) {
        clearFlareContactProxy();return false;
    }
    if(flareContactProxy.positioned&&!std::memcmp(flareContactProxy.pose.m,pose.m,sizeof(pose.m))) {
        flareContactProxy.stamp=GetTickCount64();return true;
    }
    float native[16]{};
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[r*4+c]=pose.m[c*4+r];
    setMatrix(raw,native);callback(raw)(raw,native,0);
    flareContactProxy.pose=pose;flareContactProxy.positioned=true;
    flareContactProxy.stamp=GetTickCount64();return true;
}
// R12 #1 (door handles without hand collision; audit/handle-collision.json:
// wooden, Delisle, bronze doors and several lockers have 0% of the handle
// geometry inside any collision shape). A handle proxy is a static box at the
// handle's live world pose, solid ONLY for the two VR hand bodies (handOverlap)
// and ignored by held-object queries: player, Beast, props and native
// collision are unchanged. A hand touching a proxy is reported as touching the
// proxy's door body, so the existing door grab/anchor path runs unchanged.
// The script refreshes up to four proxies every frame; a slot not refreshed for
// 100 ms is destroyed. Identities are compared as addresses only.
void clearHandleProxy(unsigned slot,bool teardown) {
    if(slot>=handleProxySlotCount||!imageBase)return;auto& proxy=handleProxies[slot];
    if(proxy.body&&!teardown&&grabIntent.busy()) {
        proxy.retiring=true;
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(proxy.body,false);
        return;
    }
    const auto old=proxy;proxy={};
    if(old.body)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(old.world,old.body);
}
void* handleProxyDoor(const void* wrapper) {
    if(!wrapper)return nullptr;
    for(const auto& proxy:handleProxies)if(proxy.body==wrapper&&!proxy.retiring&&proxy.door)return proxy.door;
    return nullptr;
}
bool handleProxyBody(const void* wrapper) {
    if(!wrapper)return false;
    for(const auto& proxy:handleProxies)if(proxy.body==wrapper)return true;
    return false;
}
bool updateNativeHandleProxy(uint64_t epoch,unsigned slot,void* door,const Matrix& pose,Vec3 size) {
    if(slot>=handleProxySlotCount||physicsDepth||destructionDepth)return false;
    auto& proxy=handleProxies[slot];
    if(proxy.retiring)clearHandleProxy(slot,false);
    if(!door){clearHandleProxy(slot,false);return true;}
    const auto* hand=bodyLeases.find(bodyLeases.at(0));
    if(!hand)hand=bodyLeases.find(bodyLeases.at(1));
    auto* world=hand?reinterpret_cast<void*>(hand->world):nullptr;
    if(!hand||hand->epoch!=epoch||!nativeHandWorldReady(epoch,world)||!rigidMatrix(pose)||!finite(size)||
       size.x<.004f||size.y<.004f||size.z<.004f||size.x>.6f||size.y>.6f||size.z>.6f){clearHandleProxy(slot,false);return false;}
    // The door body must be a live body of this world (address membership only).
    if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(door))||field<uintptr_t>(door,0)!=imageBase+bvr::retail::physics_body_vtable){
        clearHandleProxy(slot,false);return false;
    }
    const bool resized=proxy.body&&(std::fabs(proxy.size.x-size.x)>.001f||std::fabs(proxy.size.y-size.y)>.001f||std::fabs(proxy.size.z-size.z)>.001f);
    if(proxy.body&&(proxy.world!=world||proxy.epoch!=epoch||resized))clearHandleProxy(slot,false);
    if(proxy.retiring)return false;
    if(!proxy.body) {
        const Matrix unit=identity();
        auto* shape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,&unit);if(!shape)return false;
        ProbeName name;std::strcpy(name.text,"BVR_handle");name.length=10;
        auto* body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,shape,0.f);
        if(!body){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
        proxy={world,body,door,epoch,GetTickCount64(),size};
        // Same static, non-character, no-gravity configuration as the flare plug proxy.
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::scriptable_set_saved)(body,false);
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_character_collision)(body,false);
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_gravity)(body,false);
        static unsigned created=0;
        if(created++<16)log("Handle proxy created: slot=%u size=(%.3f,%.3f,%.3f)",slot,size.x,size.y,size.z);
    }
    proxy.door=door;
    auto* raw=field<void*>(proxy.body,0x2b8);
    auto module=GetModuleHandleW(L"Newton.dll");
    using Transform=void (*)(const void*,const float*,int);
    auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    if(!raw||!callback||!setMatrix||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback){clearHandleProxy(slot,false);return false;}
    if(!proxy.positioned||std::memcmp(proxy.pose.m,pose.m,sizeof(pose.m))) {
        float native[16]{};
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[r*4+c]=pose.m[c*4+r];
        setMatrix(raw,native);callback(raw)(raw,native,0);
        proxy.pose=pose;proxy.positioned=true;
    }
    proxy.stamp=GetTickCount64();return true;
}
#include "remote_grab.inc"
#include "world_scale_physics.inc"
bool probeNativeHealthContact(uint64_t epoch,const EntityIdentity& source,const Matrix& pose) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_FLARE_GRIP_PROBE",option,4)!=1||option[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||
       healthContactProxies[0].body||healthContactProxies[1].body)return false;
    const auto* hand=bodyLeases.find(bodyLeases.at(0));if(!hand)return false;
    auto* world=reinterpret_cast<void*>(hand->world);
    if(!hand->warmed||!nativeHandWorldReady(epoch,world))return false;
    const auto shapes=field<uint64_t>(world,0x18),bodies=field<uint64_t>(world,0x28);
    bool passed=true;void* first[2]{};
    for(unsigned step=0;step<12;++step)for(unsigned part=0;part<2;++part) {
        Matrix target=pose;target.m[3]+=1.f+.003f*float(step/2);target.m[7]+=.2f*part;
        if(!updateNativeHealthContact(epoch,source,part,target,true)){passed=false;break;}
        const auto& proxy=healthContactProxies[part];
        if(!first[part])first[part]=proxy.body;
        const auto observed=field<Matrix>(proxy.body,0x48);
        passed=passed&&first[part]==proxy.body&&!field<unsigned char>(proxy.body,8)&&
            !field<unsigned char>(proxy.body,0x222);
        for(unsigned k=0;k<16;++k)passed=passed&&std::fabs(observed.m[k]-target.m[k])<1e-6f;
    }
    passed=passed&&field<uint64_t>(world,0x18)==shapes+50&&field<uint64_t>(world,0x28)==bodies+2;
    // Accepted lid ownership removes only its contact representation. Check
    // native allocation counts and the still-live tin body before re-enabling.
    Matrix lidTarget=pose;lidTarget.m[3]+=1.f;
    bool lidRetired=updateNativeHealthContact(epoch,source,1,lidTarget,false)&&
        !healthContactProxies[1].body&&healthContactProxies[0].body==first[0]&&
        field<uint64_t>(world,0x18)==shapes+37&&field<uint64_t>(world,0x28)==bodies+1;
    bool lidRestored=updateNativeHealthContact(epoch,source,1,lidTarget,true)&&
        healthContactProxies[1].body&&healthContactProxies[0].body==first[0]&&
        field<uint64_t>(world,0x18)==shapes+50&&field<uint64_t>(world,0x28)==bodies+2;
    passed=passed&&lidRetired&&lidRestored;
    log("Native health lid contact ownership: passed=%d tinPreserved=%d lidRetired=%d lidRestored=%d",
        lidRetired&&lidRestored,healthContactProxies[0].body==first[0],lidRetired,lidRestored);
    GrabIntentIdentity nomination;
    nomination.epoch=epoch;nomination.hand=hand->id;nomination.step=1;nomination.revision=touchRevision;
    nomination.inputEpoch=1;nomination.scriptScope=0x4845414c5448;nomination.press=1;
    nomination.world=reinterpret_cast<uintptr_t>(world);
    nomination.contact=nomination.interaction=hand->body;
    nomination.contactRaw=nomination.interactionRaw=field<uintptr_t>(reinterpret_cast<void*>(hand->body),0x2b8);
    nomination.owner=1;
    const auto intent=grabIntent.begin(nomination);
    clearNativeHealthContact();
    const bool preserved=intent&&grabIntent.read(intent)&&healthContactProxies[0].retiring&&healthContactProxies[1].retiring;
    if(intent)grabIntent.finish(intent);
    flushNativeHandReleases();
    passed=passed&&preserved&&!healthContactProxies[0].body&&!healthContactProxies[1].body&&
        field<uint64_t>(world,0x18)==shapes&&field<uint64_t>(world,0x28)==bodies;
    const EntityIdentity missing{};
    for(unsigned part=0;part<2;++part)passed=!updateNativeHealthContact(epoch,missing,part,pose,true)&&
        !healthContactProxies[part].body&&passed;
    log("Native health contact lifetime: passed=%d moved=12 stationary=12 cached=2 unsaved=2 scopePreserved=%d retired=2 invalidIdentity=2",
        passed,preserved);
    clearNativeHealthContact();
    return passed;
}
bool probeNativeFlareContact(uint64_t epoch,const EntityIdentity& source,const Matrix& pose) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_FLARE_GRIP_PROBE",option,4)!=1||option[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||flareContactProxy.body)return false;
    const auto* left=bodyLeases.find(bodyLeases.at(0));if(!left)return false;
    auto* world=reinterpret_cast<void*>(left->world);
    const auto shapes=field<uint64_t>(world,0x18),bodies=field<uint64_t>(world,0x28);
    bool passed=true;void* first=nullptr;
    for(unsigned step=0;step<12;++step) {
        Matrix target=pose;target.m[3]+=1.f+.003f*float(step/2);
        if(!updateNativeFlareContact(epoch,source,target,true)){passed=false;break;}
        auto* body=flareContactProxy.body;if(!first)first=body;
        const auto observed=field<Matrix>(body,0x48);
        passed=passed&&body==first&&!field<unsigned char>(body,8)&&!field<unsigned char>(body,0x222)&&
            field<uint64_t>(world,0x18)==shapes+17&&field<uint64_t>(world,0x28)==bodies+1;
        for(unsigned k=0;k<16;++k)passed=passed&&std::fabs(observed.m[k]-target.m[k])<1e-6f;
    }
    // Value-only nomination: no native permission or callback is dispatched.
    // This isolates whether proxy cleanup cancels an unrelated active scope.
    GrabIntentIdentity nomination;
    nomination.epoch=epoch;nomination.hand=left->id;nomination.step=1;nomination.revision=touchRevision;
    nomination.inputEpoch=1;nomination.scriptScope=0x464c415245;nomination.press=1;
    nomination.world=reinterpret_cast<uintptr_t>(world);
    nomination.contact=nomination.interaction=left->body;
    nomination.contactRaw=nomination.interactionRaw=field<uintptr_t>(reinterpret_cast<void*>(left->body),0x2b8);
    nomination.owner=1;
    const auto intent=grabIntent.begin(nomination);
    clearNativeFlareContact();
    const bool scopePreserved=intent&&grabIntent.read(intent);
    log("Native flare cleanup scope: preserved=%d proxyPending=%d",scopePreserved,flareContactProxy.body!=nullptr);
    if(intent)grabIntent.finish(intent);
    flushNativeHandReleases();
    passed=passed&&scopePreserved&&!flareContactProxy.body&&field<uint64_t>(world,0x18)==shapes&&field<uint64_t>(world,0x28)==bodies;
    // A stale/unknown ID must never be used as permission to create a body.
    const EntityIdentity missing{};
    passed=!updateNativeFlareContact(epoch,missing,pose,true)&&!flareContactProxy.body&&passed;
    log("Native flare contact lifetime: passed=%d moved=6 stationary=6 cached=1 unsaved=1 cleared=1 rejectedIdentity=1",passed);
    return passed;
}
unsigned probeNativeOwnerAdmission(uint64_t epoch,void* world,void* body,void* owner) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_DEFERRED_OWNER_PROBE",option,4)!=1||option[0]!=L'1'||
       !nativeHandWorldReady(epoch,world)||!body||!owner)return 0;
    if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))return 0;
    // This diagnostic uses real script-created entities. Private physics-only
    // fixtures instead have value headers and intentionally no map identity.
    if(reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(body)!=owner)return 0;
    const auto id=copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140);
    if(reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&id)!=owner)return 0;
    HeldGraph graph;
    return 1u|(captureNativeHeldGraph(world,body,owner,graph)?2u:0u);
}
bool nativeInteractionOwnerLive(uint64_t epoch,void* world,void* body,void* owner) {
    if(!nativeHandWorldReady(epoch,world)||!body||!owner||!bodyData||
       field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable||
       !worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))return false;
    if(field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(body,0x128)!=world||
       field<void*>(body,0x2c0)!=field<void*>(world,0x240))return false;
    void* raw=field<void*>(body,0x2b8);
    if(!raw||bodyData(raw)!=body||
       reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(body)!=owner)return false;
    return !field<uint8_t>(owner,0x610);
}
float nativeHandStepSeconds(uint64_t epoch,uint64_t ticket) {
    const auto* lease=bodyLeases.find(ticket);
    if(!lease || !lease->warmed || lease->epoch!=epoch)return 0.f;
    return lease->lastOuterStepSeconds;
}
uint64_t nativeHandPhysicsStep(uint64_t ticket) {
    if(physicsDepth||destructionDepth||!scriptLifecycle()||!bodyLeases.find(ticket))return 0;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket)return handPhysicsSteps[side];
    return 0;
}
float probeNativeCasingSurfaceGap(uint64_t epoch,void* world,void* body) {
    wchar_t flag[4]{};
    const auto* state=scriptLifecycle();
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_CASING_LANDING_PROBE",flag,4)!=1||flag[0]!=L'1'||
       !physicsReady||physicsDepth||destructionDepth||!state||state->epoch!=epoch||
       !bvr_world_ready(state)||!world||!body)return 999.f;
    // Establish current-map ownership before dereferencing a borrowed wrapper.
    void* global=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    if(!global)return 999.f;
    void* map=field<void*>(global,0x3f8);
    if(!map){void* handler=field<void*>(global,0x178);if(handler)map=field<void*>(handler,0x258);}
    if(!map||field<void*>(map,0x378)!=world||
       !worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))return 999.f;
    if(field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(body,0x128)!=world)return 999.f;
    void* raw=field<void*>(body,0x2b8);
    if(!raw||bodyData(raw)!=body)return 999.f;
    void* shape=field<void*>(body,0x130);
    if(!shape||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape))||
       field<void*>(shape,0x68)!=world)return 999.f;
    const int kind=field<int>(shape,0x1c);
    const void* collision=bodyCollision(raw);
    if(!collision)return 999.f;
    float matrix[16]{},local[4]{},direction[4]{};
    getBodyMatrix(raw,matrix);
    for(float value:matrix)if(!std::isfinite(value)||std::fabs(value)>100000.f)return 999.f;
    float bottom[4]{};int profileIndex=-1;
    const int committedProfile=privatePhysicalRoundSourceFrame()?observeCommittedNativeAmmo103(world,body,raw,collision,kind):-1;
    if(kind==7) {
        // Public Newton support is convex-only. Admit only an exact generated
        // ammunition owner and complete copied native polygon geometry. The
        // existing inspector resolves fresh full identities, verifies both the
        // HPL shape and body clone, and retires its owned comparison shape.
        profileIndex=committedProfile;
        if(profileIndex<0){
            void* owner=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(body);
            if(inspectNativeRoundShape(epoch,world,body,owner,false,&profileIndex)!=7)return 999.f;
        }
        if(profileIndex<0||unsigned(profileIndex)>=authoredAmmunition::profileCount)return 999.f;
        const auto& profile=authoredAmmunition::profiles[profileIndex];
        bool found=false;
        // Newton's body matrix is column-major; source metres are relative to
        // the authored body centre, as in the verified collider factory. A
        // linear support extremum is attained at an original source vertex.
        for(unsigned s=0;s<profile.sectionCount;++s) {
            const auto& section=profile.sections[s];
            for(unsigned i=0;i<section.count;++i) {
                float point[3]{};
                for(unsigned row=0;row<3;++row) {
                    double value=matrix[12+row];
                    for(unsigned col=0;col<3;++col)
                        value+=double(matrix[col*4+row])*double(section.vertices[3*i+col]-profile.center[col]);
                    point[row]=float(value);
                    if(!std::isfinite(point[row]))return 999.f;
                }
                if(!found||point[1]<bottom[1]){for(unsigned a=0;a<3;++a)bottom[a]=point[a];found=true;}
            }
        }
        if(!found)return 999.f;
    } else {
        if(kind<1||kind>4||field<const void*>(shape,0x118)!=collision)return 999.f;
        direction[0]=-matrix[1];direction[1]=-matrix[5];direction[2]=-matrix[9];
        support(collision,direction,local);
        for(unsigned row=0;row<3;++row) {
            bottom[row]=matrix[12+row];
            for(unsigned col=0;col<3;++col)bottom[row]+=matrix[col*4+row]*local[col];
            if(!std::isfinite(bottom[row]))return 999.f;
        }
    }
    using Mass=void (*)(const void*,float*,float*,float*,float*);
    using Prefilter=unsigned (*)(const void*,const void*,void*);
    using Filter=float (*)(const void*,const float*,int,void*,float);
    using Ray=void (*)(const void*,const float*,const float*,Filter,void*,Prefilter);
    HMODULE module=GetModuleHandleW(L"Newton.dll"); // Fingerprinted at initialization.
    const auto mass=procedure<Mass>(module,"NewtonBodyGetMassMatrix");
    const auto ray=procedure<Ray>(module,"NewtonWorldRayCast");
    if(!mass||!ray)return 999.f;
    struct Query {Mass mass;Trigger trigger;const void* ignore;float closest=1.f;bool hit=false;const void* floor=nullptr;};
    Query query{mass,collisionTrigger,raw};
    const auto pre=+[](const void* candidate,const void* shape,void* context)->unsigned {
        auto& q=*static_cast<Query*>(context);if(candidate==q.ignore||!shape||q.trigger(shape))return 0;
        float m=0,x=0,y=0,z=0;q.mass(candidate,&m,&x,&y,&z);
        return m==0.f?1u:0u;
    };
    const auto filter=+[](const void* candidate,const float* normal,int,void* context,float fraction)->float {
        auto& q=*static_cast<Query*>(context);
        if(normal&&normal[1]>.5f&&std::isfinite(fraction)&&fraction>=0&&fraction<q.closest) {
            q.closest=fraction;q.hit=true;q.floor=candidate;
        }
        return q.closest;
    };
    // A long symmetric ray can choose a higher storey's upward-facing floor.
    // Capture the landing surface below the falling source, allowing only a
    // small above-bottom margin for an already penetrating contact.
    const bool capturing=privateCasingCaptureEnabled();
    const float above=capturing?.05f:1.f,below=capturing?3.f:1.f;
    float start[4]{bottom[0],bottom[1]+above,bottom[2],0};
    float end[4]{bottom[0],bottom[1]-below,bottom[2],0};
    // Synchronous public Newton ray; borrowed callbacks retain no references.
    ray(field<void*>(world,0x240),start,end,filter,&query,pre);
    if(!query.hit)return 999.f;
    const float floor=start[1]-(above+below)*query.closest;
    if(profileIndex>=0&&privatePhysicalRoundSourceFrame())freezeNativeAmmoPairObservation104(world,bottom[1]-floor);
    if(profileIndex>=0)observePrivateSourceContacts(epoch,world,body,raw,query.floor,unsigned(profileIndex),bottom[1]-floor);
    if(profileIndex>=0&&query.floor)capturePrivateCasingEnvironment(epoch,world,raw,query.floor,unsigned(profileIndex));
    if(profileIndex>=0&&privatePhysicalRoundSourceFrame()) {
        // Read-only exact-c214 derived metrics on this freshly validated
        // canonical compound. No borrowed pointer survives the owner call.
        const auto address=reinterpret_cast<uintptr_t>(module);
        const auto* table=*static_cast<const uintptr_t* const*>(collision);
        const unsigned char minGetter[]{0xf3,0x0f,0x10,0x41,0x74,0xc3};
        const unsigned char maxGetter[]{0xf3,0x0f,0x10,0x41,0x78,0xc3};
        if(table&&table[0x60/8]==address+0x7fbe0&&table[0x68/8]==address+0x7fbf0&&
           !std::memcmp(reinterpret_cast<const void*>(table[0x60/8]),minGetter,sizeof(minGetter))&&
           !std::memcmp(reinterpret_cast<const void*>(table[0x68/8]),maxGetter,sizeof(maxGetter))) {
            const auto minimum=reinterpret_cast<float (*)(const void*)>(table[0x60/8])(collision);
            const auto maximum=reinterpret_cast<float (*)(const void*)>(table[0x68/8])(collision);
            void* nativeWorld=field<void*>(world,0x240);
            log("Private source collision metrics: epoch=%llu profile=%d world=%p raw=%p minRadius=%.9g maxRadius=%.9g solver=%u friction=%u accuracy=%u maxStep=%.9g",
                static_cast<unsigned long long>(epoch),profileIndex,world,nativeWorld,minimum,maximum,
                field<unsigned>(nativeWorld,0x1a8c),field<unsigned>(nativeWorld,0x1a90),
                field<unsigned>(world,0x2e4),field<float>(world,0x2d8));
        }
    }
    log("Private casing support: epoch=%llu bottom=%g floor=%g gap=%g",static_cast<unsigned long long>(epoch),bottom[1],floor,bottom[1]-floor);
    return bottom[1]-floor;
}
bool probeNativeDebrisPart(uint64_t epoch,void* world,void* body,void* owner,unsigned index,unsigned count,Matrix* offset,Vec3* size) {
    if(!offset||!size)return false;*offset=identity();*size={};
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_WEAPON_STATE_PROBE",option,4)!=1||option[0]!=L'1'||
       physicsDepth||destructionDepth||count>32||!count||index>=count||!scriptLifecycle()||
       scriptLifecycle()->epoch!=epoch||!physicsReady||!world||!body||!owner)return false;
    // Read-only debris inspection needs current-map ownership, not the
    // physical-hand/player-collision ledger used by interaction admission.
    void* base=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    if(!base)return false;
    void* map=field<void*>(base,0x3f8);
    if(!map){void* handler=field<void*>(base,0x178);if(handler)map=field<void*>(handler,0x258);}
    if(!map||field<void*>(map,0x378)!=world)return false;
    HeldGraph graph;
    if(!captureNativeHeldGraph(world,body,owner,graph)||graph.count!=1)return false;
    void* shape=field<void*>(body,0x130);
    if(!shape||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape))||
       field<void*>(shape,0x68)!=world||field<int>(shape,0x1c)!=7){log("Native debris snapshot rejected: compound index=%u",index);return false;}
    // Verified 0x741ea0 compound owns [begin,end) at +128/+130. Copy only
    // the requested child's values; no engine reference survives this call.
    const auto begin=field<uintptr_t>(shape,0x128),end=field<uintptr_t>(shape,0x130);
    if(!begin||end<begin||end-begin!=count*sizeof(void*)){log("Native debris snapshot rejected: count=%llu wanted=%u",static_cast<unsigned long long>((end-begin)/sizeof(void*)),count);return false;}
    void* child=reinterpret_cast<void**>(begin)[index];
    if(!child||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(child))||
       field<void*>(child,0x68)!=world){log("Native debris snapshot rejected: child index=%u",index);return false;}
    const auto matrix=field<Matrix>(child,0x20);const auto dimensions=field<Vec3>(child,0x10);
    if(!rigidMatrix(matrix)||!finite(dimensions)){log("Native debris snapshot rejected: values index=%u",index);return false;}
    *offset=matrix;*size=dimensions;return true;
}
void setNativeHandDisplayTime(int64_t predictedTime) {
    if(predictedTime<=0||predictedTime<lastHandDisplayTime)for(auto& visual:contactVisual)visual.reset();
    lastHandDisplayTime=predictedTime>0?predictedTime:0;
}
void applyNativeHandContactVisual(uint64_t ticket,int64_t predictedTime,Matrix& renderCopy) {
    if(physicsDepth||destructionDepth||!bodyLeases.find(ticket))return;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket)contactVisual[side].apply(ticket,predictedTime,renderCopy);
}
uint64_t createClearNativeHandBody(uint64_t epoch,unsigned fit,void* world,const Matrix (&local)[19],const Matrix& pose) {
    if(!nativeHandWorldReady(epoch,world)||fit>=4||bodyLeases.at(fit%2)||!rigidMatrix(pose))return 0;
    const unsigned side=fit%2;
    if(!cacheHandCandidate(epoch,0,fit,world,local))return 0;
    const auto candidate=candidates[side];
    // Margin first (it encloses the shape, prepareNativeHandPose): a clear
    // margin proves a clear shape, saving one broadphase query per spawn.
    const auto margin=queryNativeHandShape(epoch,world,candidate.margin,pose,side);
    const auto actual=margin==ShapeQuery::Clear?ShapeQuery::Clear:queryNativeHandShape(epoch,world,candidate.shape,pose,side);
    if(actual!=ShapeQuery::Clear||margin!=ShapeQuery::Clear) {
        static uint64_t reported[2]{};
        const auto now=GetTickCount64();
        if(!privateWorldActive&&now-reported[side]>=5000) {
            reported[side]=now;
            log("Native physical hand spawn blocked: side=%u actual=%d margin=%d",side,int(actual),int(margin));
        }
        return 0;
    }
    candidates[side].shape=nullptr;discardCandidate(side);
    return adoptHandShape(epoch,fit,world,candidate.shape,candidate.extent,local,pose);
}
void requestNativeHandRelease(uint64_t ticket) {
    if(!scriptLifecycle()||!bodyLeases.find(ticket))return;
    // Presentation relinquishes its handle immediately. Keep native ownership
    // until held-property restoration and body destruction actually succeed.
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket) {
        releaseRequests[side]=ticket;
        traceTargetClear261(side,__LINE__);targetTicks[side]=0;
        if(!physicsDepth&&!destructionDepth&&releaseNativeHandBody(ticket))releaseRequests[side]=0;
    }
}
void flushNativeHandReleases() {
    static bool flushing=false;
    if(flushing||!scriptLifecycle()||physicsDepth||destructionDepth||grabIntent.busy())return;
    flushing=true;
    for(unsigned part=0;part<2;++part)if(healthContactProxies[part].retiring)clearHealthContactProxy(part);
    if(flareContactProxy.retiring)clearFlareContactProxy();
    for(auto& pending:releaseRequests)if(pending) {
        const auto ticket=pending;
        if((!bodyLeases.find(ticket)||releaseNativeHandBody(ticket))&&pending==ticket)pending=0;
    }
    flushing=false;
}
#include "private_gun_self_ray.inc"
#include "native_projectile_ray.inc"
int nativeGunAimSpace(uint64_t epoch,unsigned kind,void* world,void* shape,const Matrix* pose) {
    if(!pose||kind>1||!nativeGunIndexRequired(epoch,kind))return -1;
    const auto result=queryNativeGunAimSpace(epoch,world,shape,*pose);
    static const bool faultRequested=[] {
        wchar_t flag[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_GUN_INDEX_INPUT_PROBE",flag,4)==1&&flag[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_GUN_AIM_FAULT_ONCE",flag,4)==1&&flag[0]==L'1';
    }();
    static bool faultInjected=false;
    static uint64_t faultEpoch=0,faultStep=0;
    if(faultRequested&&!faultInjected&&result==GunAimSpace::Clear) {
        const auto* state=scriptLifecycle();
        if(state){faultInjected=true;faultEpoch=epoch;faultStep=state->step;
            log("Native gun aim transient fault: epoch=%llu kind=%u validatedClear=1 returned=-1 steps=3",static_cast<unsigned long long>(epoch),kind);}
    }
    const auto* faultState=scriptLifecycle();
    if(faultInjected&&faultState&&faultState->epoch==faultEpoch&&faultState->step>=faultStep&&faultState->step-faultStep<3)
        return -1; // Private availability window, never an acceptance override.
    return static_cast<int>(result);
}
int probeNativeGunAimSpace(uint64_t epoch,void* world,void* shape,const Matrix* pose) {
    wchar_t flag[16]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,16)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_GUN_INDEX_INPUT_PROBE",flag,16)!=1||flag[0]!=L'1'||
       !GetEnvironmentVariableW(L"BUNKER_VR_MOUSE_FOCUS_PROBE",flag,16)||
       !nativeHandWorldReady(epoch,world)||!shape||!pose||!rigidMatrix(*pose)||
       !worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape))||field<void*>(shape,0x68)!=world)return -1;
    static unsigned samples=0;if(samples>=8)return -1;
    ++samples;
    HeldWorldCollector::Table table{nullptr,HeldWorldCollector::collect};
    HeldWorldCollector collector;collector.table=&table;
    collector.classify=[](void*,void* body){return handWrapper(body)?HeldObstacle::Ignore:HeldObstacle::Solid;};
    Vec3 push{};
    // Exact script wrapper 0x69ae10 arguments, including its fourth false
    // boolean (native argument 10). Unlike the held-object helper, this query
    // excludes native character bodies. The native loop visits all candidates.
    const bool hit=reinterpret_cast<NativeWorldCollision>(imageBase+bvr::retail::world_collision)(
        world,&push,shape,pose,nullptr,0,0,0,&collector,0,0,1,0xffffffffu,0,0)!=0;
    if(collector.invalid||!finite(push)||(hit&&!collector.count)||(!hit&&collector.count))return -1;
    for(unsigned i=0;i<collector.count;++i) {
        auto* body=collector.bodies[i];
        if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||field<void*>(body,0x128)!=world)return -1;
        auto* ownShape=field<void*>(body,0x130);
        const int kind=ownShape&&worldContains(world,0x10,reinterpret_cast<uintptr_t>(ownShape))?field<int>(ownShape,0x1c):-1;
        const auto bodyPose=field<Matrix>(body,0x48);
        const auto* left=bodyLeases.find(bodyLeases.at(0));const auto* right=bodyLeases.find(bodyLeases.at(1));
        const int hand=left&&left->body==reinterpret_cast<uintptr_t>(body)?0:right&&right->body==reinterpret_cast<uintptr_t>(body)?1:-1;
        log("Native gun aim obstacle: sample=%u body=%p hand=%d shape=%d mass=%g p=(%g,%g,%g)",
            samples,body,hand,kind,field<float>(body,0x2e0),bodyPose.m[3],bodyPose.m[7],bodyPose.m[11]);
    }
    const int result=!hit?0:collector.solid?2:1;
    log("Native gun aim space probe: sample=%u result=%d hit=%d count=%u solid=%u push=(%g,%g,%g)",
        samples,result,hit,collector.count,collector.solid,push.x,push.y,push.z);
    return result;
}
bool readNativeHandBody(uint64_t ticket,HandBodyState& output,Matrix (&local)[19],bool& warmed) {
    const auto* lease=bodyLeases.find(ticket);const auto* state=scriptLifecycle();
    if(physicsDepth||destructionDepth||!lease||!state||state->epoch!=lease->epoch)return false;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket) {
        if(!handJoints[side].snapshot(output)||!rigidMatrix(output.pose)||!finite(output.velocity)||!finite(output.omega))return false;
        std::memcpy(local,appliedLocal[side],sizeof(local));warmed=lease->warmed;return true;
    }
    return false;
}
bool readNativeHandDrive151(uint64_t epoch,unsigned side,Matrix& physical,Matrix& target,Vec3& velocity,Vec3& omega){
    physical=target=identity();velocity=omega={};
    if(side>=2||physicsDepth||destructionDepth)return false;
    const auto ticket=bodyLeases.at(side);const auto* hand=bodyLeases.find(ticket);const auto now=GetTickCount64();
    if(!hand||hand->epoch!=epoch||!hand->warmed||!nativeHandWorldReady(epoch,reinterpret_cast<void*>(hand->world))||
       !targetTicks[side]||now<targetTicks[side]||now-targetTicks[side]>100||!handRequests[side].tracked||handRequests[side].retainedSafe)return false;
    HandBodyState actual;Matrix local[19];bool warmed=false;
    if(!readNativeHandBody(ticket,actual,local,warmed)||!warmed||!rigidMatrix(handRequests[side].target))return false;
    physical=actual.pose;target=handRequests[side].target;velocity=actual.velocity;omega=actual.omega;return true;
}
bool nativeHandPointMotion113(uint64_t epoch,unsigned side,Vec3 point,Vec3& velocity,Vec3& omega) {
    velocity=omega={};const auto* state=scriptLifecycle();
    if(side>=2||!state||state->epoch!=epoch||physicsDepth||destructionDepth)return false;
    const auto ticket=bodyLeases.at(side);const auto* lease=bodyLeases.find(ticket);
    if(!ticket||!lease||lease->epoch!=epoch||!lease->warmed)return false;
    return handJoints[side].motionAtPoint(point,velocity,omega);
}
// R37 debug pass 2c, row 19 (floor_round_pick.h; user on 1421 "ejected live shells on the floor
// can't be gripped", tr-pumpejectfloor: the floor holds a standing player's physical hand 10-15 cm
// above its under-floor controller, so the pinch closed 7.6-9.2 cm short of the shell, or on another
// shell). At a fresh press of an EMPTY hand that rests on a static surface and is held 3 cm or more
// from its controller target, the loose live round nearest the CONTROLLER-projected thumb-index
// pinch (that pinch pushed back out of the surfaces the hand rests on) within 6 cm is offered as a
// touched body, unless the hand already touches a loose round. Every consumer of this list (the
// script selector, BeginGrabIntent's re-read, StillTouched) sees the same entry while the press is
// pending; the ordinary acquisition, native CanInteract/OnInteract, adoption and the loose-round
// hold then bring it into Henri's pinch of the hand as drawn (the physical hand resting on the
// surface). Identities are re-validated against the live world before any read.
// R37 debug 2d (row 19, readiness feedback must match eligibility, AGENTS "Direct interaction"): with
// no press pending the same rule runs read-only and records the round a press on this physics step
// would be offered (no list change, no log); the script's READY tick (touch_selection GrabReadyTick)
// reads it through VR_HandFloorRoundReady. Value identities only; re-validated in this world on read.
struct FloorRoundReady {uint64_t ticket=0,step=0;uintptr_t wrapper=0;};
static FloorRoundReady floorRoundReady[2];
static FloorGripAim floorGripAim[2];
static FloorGripAim floorTipAim[2][3];   // R87b: the open thumb/index/middle fingertips (hand-local) for the press
static FloorSupportMemory recentFloorSupport[2];
// Henri's authored round pinch (reload_grip.h ammunitionPinchForHand, the hold's handToBody): where
// the held round's BODY ORIGIN sits in the hand frame, per kind (0 revolver, 1 shotgun) and side.
// Fixed in the hand frame, independent of the live finger curl.
static bool authoredRoundOriginInHand(unsigned kind,unsigned side,Vec3& out){
    static Vec3 cache[2][2];static bool ready[2][2]{},tried[2][2]{};
    if(kind>1||side>1)return false;
    if(!tried[kind][side]){
        tried[kind][side]=true;Matrix cartridge,fingers[19];
        if(reloadGripForHand(kind,side,cartridge,fingers)){
            const auto& pd=authoredAmmunition::profiles[kind*2];
            cache[kind][side]=transform(cartridge,Vec3{pd.center[0],pd.center[1],pd.center[2]});
            ready[kind][side]=finite(cache[kind][side]);
        }
    }
    if(ready[kind][side])out=cache[kind][side];
    return ready[kind][side];
}
// R87 fingertip reach: no static (mass 0), non-trigger geometry between a fingertip and a loose
// round's surface, apart from the round itself and this hand. Dynamic bodies (the player capsule,
// props) are not obstructions here. Synchronous public Newton ray; nothing is retained.
static bool hoverPinchPathClear(void* world,Vec3 from,Vec3 to,const void* roundRaw,const void* handRaw){
    using Prefilter=unsigned (*)(const void*,const void*,void*);
    using Filter=float (*)(const void*,const float*,int,void*,float);
    using Ray=void (*)(const void*,const float*,const float*,Filter,void*,Prefilter);
    static const auto ray=procedure<Ray>(GetModuleHandleW(L"Newton.dll"),"NewtonWorldRayCast");
    void* newton=world?field<void*>(world,0x240):nullptr;
    if(!ray||!collisionTrigger||!newton||!finite(from)||!finite(to))return false;
    struct Query {const void* round;const void* hand;bool hit=false;const void* body=nullptr;float fraction=1.f;Vec3 normal{};};
    Query query{roundRaw,handRaw};
    const auto pre=+[](const void* body,const void* shape,void* context)->unsigned {
        const auto& q=*static_cast<const Query*>(context);
        if(body==q.round||body==q.hand||!shape||collisionTrigger(shape))return 0u;
        static const auto mass=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
        float m=1,x=0,y=0,z=0;if(mass)mass(body,&m,&x,&y,&z);
        return m==0.f?1u:0u;
    };
    const auto filter=+[](const void* body,const float* normal,int,void* context,float fraction)->float {
        // r87m60 (1793): every "block" was at 0.0 mm with a zero normal — the ray STARTED inside static
        // geometry (the drawn fingertip resting a hair inside the floor's collision). An initial overlap is
        // not an obstruction between the fingertip and the round (AGENTS: verify inside-shape / zero-distance
        // query conventions); only a real crossing (fraction > 0 with a surface normal) blocks.
        const bool inside=fraction<=1e-4f||!normal||normal[0]*normal[0]+normal[1]*normal[1]+normal[2]*normal[2]<.25f;
        if(inside)return 1.f;
        auto& q=*static_cast<Query*>(context);q.hit=true;q.body=body;q.fraction=fraction;
        if(normal)q.normal={normal[0],normal[1],normal[2]};
        return 0.f;
    };
    const float a[4]{from.x,from.y,from.z,0},b[4]{to.x,to.y,to.z,0};
    ray(newton,a,b,filter,&query,pre);
    // r87l60 (1792): the fingertip gap ray was blocked (blocked=1 at 10.3 mm) by an unidentified static
    // body. Bounded production record of what blocks it (body, its HPL owner wrapper, where, normal).
    if(query.hit&&log){
        static unsigned reports=0;
        if(reports<24){++reports;const Vec3 d=subtract(to,from);
            log("Fingertip reach blocked: body=%p wrapper=%p atMm=%.1f of %.1f normal=(%.2f,%.2f,%.2f) from=(%.3f,%.3f,%.3f) to=(%.3f,%.3f,%.3f)",
                query.body,bodyData?bodyData(query.body):nullptr,query.fraction*std::sqrt(dot(d,d))*1000.f,std::sqrt(dot(d,d))*1000.f,
                query.normal.x,query.normal.y,query.normal.z,from.x,from.y,from.z,to.x,to.y,to.z);}
    }
    return !query.hit;
}
static void offerFloorRoundUnderControllerPinch(unsigned side,uint64_t ticket,uint64_t step,const HandBodyLease& lease,void* world,void* rawWorld,
    const NewtonHandJoint::ContactPoints& points,unsigned pointCount,NativeHandTouch (&pending)[128],unsigned& accepted){
    if(side>1)return;
    floorRoundReady[side]=FloorRoundReady{ticket,step,0};
    if(!looseAmmoBodies248.active()||looseAmmoBodies248.world()!=reinterpret_cast<uintptr_t>(world))return;
    const int64_t press=readNativeHandGripEdge(ticket,step);
    const bool readiness=press<=0;   // no fresh, unconsumed press: read-only readiness evaluation
    // Bounded production record, once per press: why nothing was offered, or what was.
    static unsigned reports=0;static int64_t loggedPress[2]{};
    const auto skip=[&](unsigned why){
        if(!readiness&&log&&reports<48&&loggedPress[side]!=press){++reports;loggedPress[side]=press;
            log("Floor round under the controller pinch: side=%u offered=0 skipped=%u",side,why);}
    };
    if(gameplayHolds[side].body||heldGrips.at(side)||nativeHandToolActive(side)||!handRequests[side].tracked||
       !rigidMatrix(handRequests[side].target))return;   // not an empty tracked hand: not a pickup attempt (no log)
    static const auto massMatrix=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
    static const auto centreOfMass=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetCentreOfMass");
    if(!massMatrix||!centreOfMass)return;
    // A hand touching any other dynamic body (which the selector would take first) is left to its real
    // contacts. Touched loose rounds stay candidates: the one under the controller pinch is put first.
    for(unsigned i=0;i<accepted;++i){
        if(looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(pending[i].body)))continue;
        void* raw=pending[i].body?field<void*>(pending[i].body,0x2b8):nullptr;
        float mass=0,ix=0,iy=0,iz=0;if(raw)massMatrix(raw,&mass,&ix,&iy,&iz);
        if(!(mass==0.f))return skip(1);
    }
    HandBodyState physical;
    if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose))return skip(2);
    const Vec3 hand=heldPosition(physical.pose),target=heldPosition(handRequests[side].target);
    FloorSupport support;
    // R87 (1809 tr-stallhold): contacts classified for the fingertip-reach fallback: static WORLD
    // geometry (mass 0, no game entity owner: floors, walls, shelves) versus anything else touched
    // (a mass-0 pickup prop or mechanism, a dynamic body, a loose round).
    const auto luxOwner=[&](const void* raw)->void*{
        void* wrapper=bodyData?bodyData(raw):nullptr;
        return wrapper?reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(wrapper):nullptr;
    };
    // R87b (alignCad tr-droptipnear, per-render controller sampling as a headset): the history held the
    // middle fingertip 6.1 mm from the round for five updates and squeezed; the press read 17.3 mm (refused).
    // A headset's render loop takes the squeeze and curls the drawn fingers before physics judges the
    // press, so the live fingertips had already curled away. As the pinch aim below (floorGripAim), the
    // OPEN fingertips are captured while the grip is open and judged at the press on the current hand body
    // (valid while the grip was open within the last 200 ms, this hand and input only).
    const auto tipNow=GetTickCount64();
    const auto tipGrip=gripEdges[side].observe();
    const auto tipNeutral=gripEdges[side].neutralArming(ticket,tipNow);
    if(tipNeutral.time&&lastGripSqueeze[side]<.28f)
        for(int k=0;k<3;++k){
            if(floorTipAim[side][k].captured(ticket,tipNeutral.generation,tipGrip.resets,tipNeutral.time))continue;
            Vec3 local;
            if(readNativeHandLocalPoint(lease.epoch,side,k,local))
                floorTipAim[side][k].remember(ticket,tipNeutral.generation,tipGrip.resets,tipNeutral.time,local);
        }
    unsigned worldContacts=0,otherContacts=0;
    // R87b diagnostic (sk1810 shakedown: the fingertip fallback never ran with only the floor in the support
    // set): what each non-world contact is, logged below when it blocks the fallback (bounded, value-only).
    struct OtherContact {const void* raw;float mass;void* owner;int player;int peer;int loose;};
    OtherContact others[4]{};unsigned otherListed=0;
    const auto* peerLease=bodyLeases.find(bodyLeases.at(1-side));
    const auto noteOther=[&](const void* raw,float mass){
        if(otherListed>=4||!raw)return;
        void* wrapper=bodyData?bodyData(raw):nullptr;
        others[otherListed++]={raw,mass,luxOwner(raw),int(wrapper&&playerBodies.contains(reinterpret_cast<uintptr_t>(wrapper))),
            int(peerLease&&wrapper&&peerLease->body==reinterpret_cast<uintptr_t>(wrapper)),
            int(wrapper&&looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(wrapper)))};
    };
    // R87b: a static surface is any mass-0 body except Henri's own (floor_round_pick.h).
    const auto staticSurface=[&](const void* raw,float mass){
        if(!raw)return false;
        void* wrapper=bodyData?bodyData(raw):nullptr;
        return floor_round_pick::staticSurfaceContact(mass,wrapper&&playerBodies.contains(reinterpret_cast<uintptr_t>(wrapper)));
    };
    unsigned looseRoundContacts=0;   // R87b: touched loose live rounds are fingertip candidates, not blockers
    for(unsigned i=0;i<pointCount;++i){
        const auto& p=points[i];if(!p.other)continue;
        float mass=1,ix=0,iy=0,iz=0;massMatrix(p.other,&mass,&ix,&iy,&iz);
        if(staticSurface(p.other,mass))++worldContacts;
        else if(looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(bodyData(p.other))))++looseRoundContacts;
        else{++otherContacts;noteOther(p.other,mass);}
        // Static world, mass-0 props, and a loose round the hand rests on (1461: a hand pressing on the
        // shell itself, not the floor, was not "held up") hold the hand up; other dynamic bodies do not.
        if(!(mass==0.f)&&!looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(bodyData(p.other))))continue;
        support.add({p.position,p.normal},hand,mass==0.f);
    }
    // (1462 r37f2k: at the press the live snapshot was empty while the list came from the saved press
    // contacts (Range_Shell_Floor), so no surface was found: the accepted touches count as well.)
    for(unsigned i=0;i<accepted;++i){
        void* raw=pending[i].body?field<void*>(pending[i].body,0x2b8):nullptr;
        float mass=1,ix=0,iy=0,iz=0;if(raw)massMatrix(raw,&mass,&ix,&iy,&iz);
        if(staticSurface(raw,mass))++worldContacts;
        else if(looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(pending[i].body)))++looseRoundContacts;
        else{++otherContacts;noteOther(raw,mass);}
    }
    for(unsigned i=0;i<accepted&&support.fixedContactCount()<8;++i){
        void* raw=pending[i].body?field<void*>(pending[i].body,0x2b8):nullptr;if(!raw)continue;
        float mass=1,ix=0,iy=0,iz=0;massMatrix(raw,&mass,&ix,&iy,&iz);
        if(!(mass==0.f)&&!looseAmmoBodies248.contains(reinterpret_cast<uintptr_t>(pending[i].body)))continue;
        support.add({pending[i].position,pending[i].normal},hand,mass==0.f);
    }
    const unsigned supportCount=support.fixedContactCount()+support.looseContactCount();
    auto& recent=recentFloorSupport[side];
    const bool heldUp=handHeldUpByWorld(hand,target,supportCount);
    if(heldUp)recent.remember(ticket,step,target,support);
    else if(supportCount||!handHeldUpByWorld(hand,target,1))recent.reset();
    const bool retainedSupport=!supportCount&&recent.current(ticket,step,target,support);
    const bool resting=!heldUp&&!retainedSupport;
    // R87 fingertip reach (floor_round_pick.h nearestFingertipRound; user: "sometimes it takes multiple
    // grabs"): a hand that touches NOTHING is offered the loose live round whose capsule surface is
    // within 12 mm of its nearest thumb, index or middle fingertip (drawn fingers on the physical
    // hand), with a clear line from that fingertip. Readiness uses this same rule (read-only, no
    // press). Any contact or support keeps the contact, resting and deep paths (they keep priority).
    // R87 (1809 tr-stallhold, the user's "takes multiple grabs"): the same rule is also the fallback when
    // the hand touches ONLY static world geometry (the floor it rests on) and the resting/deep pick found
    // nothing under the pinch (that press: floor only, round 70 mm from the pinch, fingertip at it).
    const auto fingertipReachPick=[&]()->void{
        Vec3 tips[3];unsigned tipCount=0,openTips=0;
        for(int k=0;k<3;++k){
            Vec3 p,local;
            if(!readiness&&floorTipAim[side][k].current(ticket,tipGrip.generation,tipGrip.resets,tipNow,local)){
                p=transform(physical.pose,local);
                if(finite(p)){tips[tipCount++]=p;++openTips;continue;}
            }
            if(readNativeHandPoint(lease.epoch,side,k,p)&&finite(p))tips[tipCount++]=p;
        }
        if(!tipCount)return skip(4);
        const void* handRaw=field<void*>(reinterpret_cast<void*>(lease.body),0x2b8);
        Vec3 centresH[LooseAmmoBodies::capacity];float surfaceH[LooseAmmoBodies::capacity];bool clearH[LooseAmmoBodies::capacity];
        void* wrappersH[LooseAmmoBodies::capacity];unsigned nh=0,blockedH=0;
        const unsigned totalH=looseAmmoBodies248.size();
        for(unsigned i=0;i<totalH&&i<LooseAmmoBodies::capacity;++i){
            const uintptr_t w=looseAmmoBodies248.at(i);
            if(!w||!worldContains(world,0x20,w)||heldBodies.findWrapper(w))continue;
            void* wrapper=reinterpret_cast<void*>(w);
            if(field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2c0)!=rawWorld)continue;
            void* raw=field<void*>(wrapper,0x2b8);
            if(!raw||bodyData(raw)!=wrapper||excludedHandPair(raw,wrapper,side))continue;
            float m[16]{},c[4]{};getBodyMatrix(raw,m);centreOfMass(raw,c);Matrix pose;
            for(unsigned r=0;r<4;++r)for(unsigned k=0;k<4;++k)pose.m[r*4+k]=m[k*4+r];
            if(!rigidMatrix(pose))continue;
            const unsigned kind=looseAmmoBodies248.kindAt(i);
            if(kind>1)continue;   // live profiles only (0 revolver, 1 shotgun)
            const auto& profile=authoredAmmunition::profiles[kind*2];
            centresH[nh]=transform(pose,{c[0],c[1],c[2]});
            const auto capsule=roundCapsule(centresH[nh],Vec3{pose.m[0],pose.m[4],pose.m[8]},profile.size[0],
                std::fmax(profile.size[1],profile.size[2]));
            unsigned tip=0;surfaceH[nh]=nearestFingertip(tips,tipCount,capsule,&tip);
            // The ray only for a candidate inside the reach (readiness runs every step).
            // r87i60 (1790): a ray to the axis point was reported blocked (surface 2.5 mm, offered=0) with
            // only the floor, the player and this hand nearby. Only the GAP is tested: from the fingertip to
            // the round's surface along the line to its axis, against static (mass 0) geometry only.
            Vec3 onAxis{};capsuleSurfaceDistance(tips[tip],capsule,&onAxis);
            Vec3 toAxis=subtract(onAxis,tips[tip]);const float axisDistance=std::sqrt(dot(toAxis,toAxis));
            const Vec3 atSurface=axisDistance>capsule.radius?
                Vec3{tips[tip].x+toAxis.x*(1.f-capsule.radius/axisDistance),tips[tip].y+toAxis.y*(1.f-capsule.radius/axisDistance),
                     tips[tip].z+toAxis.z*(1.f-capsule.radius/axisDistance)}:tips[tip];
            clearH[nh]=surfaceH[nh]<=floor_round_pick::fingertipReach&&hoverPinchPathClear(world,tips[tip],atSurface,raw,handRaw);
            if(surfaceH[nh]<=floor_round_pick::fingertipReach&&!clearH[nh])++blockedH;
            wrappersH[nh]=wrapper;++nh;
        }
        float reachMm=-1;
        const int hp=nearestFingertipRound(surfaceH,clearH,nh,&reachMm);
        if(readiness){if(hp>=0)floorRoundReady[side].wrapper=reinterpret_cast<uintptr_t>(wrappersH[hp]);return;}
        // R87b (openCad on 1813): this line had no per-press marker of its own (the fallback cleared the
        // shared one), so a held squeeze over nothing logged it every physics step and spent the shared
        // 48-line budget (47 lines from one hand), hiding the other hand's later pinch records.
        static unsigned tipReports=0;static int64_t loggedTipPress[2]{};
        if(log&&tipReports<48&&loggedTipPress[side]!=press){
            ++tipReports;loggedTipPress[side]=press;
            float nearestS=3.4e38f;for(unsigned i=0;i<nh;++i)nearestS=std::fmin(nearestS,surfaceH[i]);
            log("Floor round at a fingertip: side=%u offered=%d surfaceMm=%.1f nearestSurfaceMm=%.1f candidates=%u tips=%u openTips=%u blocked=%u",
                side,hp>=0,reachMm*1000.f,nh?nearestS*1000.f:-1.f,nh,tipCount,openTips,blockedH);
        }
        if(hp<0||accepted>=128)return;
        // First in the list; the static surfaces the hand rests on stay after it.
        for(unsigned i=accepted;i>0;--i)pending[i]=pending[i-1];
        pending[0]={wrappersH[hp],centresH[hp],Vec3{0,1,0}};++accepted;
    };
    if(resting&&floor_round_pick::hoverPickAllowed(accepted,pointCount,supportCount)){fingertipReachPick();return;}
    const bool fingertipFallback=floor_round_pick::fingertipFallbackAllowed(worldContacts,looseRoundContacts,otherContacts);
    // R87b (openCad :mid): a hand resting only on the round itself (no floor under it) ended here with
    // nothing offered; the fingertip rule reaches the round it rests on.
    if(resting&&!support.fixedContactCount()){
        if(fingertipFallback){fingertipReachPick();return;}
        return skip(supportCount?3:4);
    }
    // A crouched/standing player aims with the open fingers. Keep that local
    // point through grip closure so changing finger curls cannot steer the
    // press to an adjacent shell. The authored round centre is the fallback
    // when this hand had no readable open pinch over the supporting surface.
    const auto now=GetTickCount64();
    const auto grip=gripEdges[side].observe();
    const auto neutral=gripEdges[side].neutralArming(ticket,now);
    if(neutral.time&&lastGripSqueeze[side]<.28f&&
       !floorGripAim[side].captured(ticket,neutral.generation,grip.resets,neutral.time)){
        Vec3 thumb,index;
        if(readNativeHandLocalPoint(lease.epoch,side,0,thumb)&&readNativeHandLocalPoint(lease.epoch,side,1,index))
            floorGripAim[side].remember(ticket,neutral.generation,grip.resets,neutral.time,
                {(thumb.x+index.x)*.5f,(thumb.y+index.y)*.5f,(thumb.z+index.z)*.5f});
    }
    Vec3 authoredLocal[2];
    const bool openAim=floorGripAim[side].current(ticket,grip.generation,grip.resets,now,authoredLocal[0]);
    if(openAim)authoredLocal[1]=authoredLocal[0];
    else if(!authoredRoundOriginInHand(0,side,authoredLocal[0])||!authoredRoundOriginInHand(1,side,authoredLocal[1]))return skip(5);
    float behind=0;
    const Matrix& aimPose=resting?physical.pose:handRequests[side].target;
    const Vec3 rawPinch[2]{transform(aimPose,authoredLocal[0]),transform(aimPose,authoredLocal[1])};
    const Vec3 authored[2]{support.project(rawPinch[0]),support.project(rawPinch[1],&behind)};
    if(retainedSupport&&behind<=0.f)return skip(4);
    Vec3 origins[LooseAmmoBodies::capacity],centres[LooseAmmoBodies::capacity];unsigned kinds[LooseAmmoBodies::capacity];
    void* wrappers[LooseAmmoBodies::capacity];unsigned n=0;
    const unsigned total=looseAmmoBodies248.size();
    for(unsigned i=0;i<total&&i<LooseAmmoBodies::capacity;++i){
        const uintptr_t w=looseAmmoBodies248.at(i);
        if(!w||!worldContains(world,0x20,w)||heldBodies.findWrapper(w))continue;
        void* wrapper=reinterpret_cast<void*>(w);
        if(field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2c0)!=rawWorld)continue;
        void* raw=field<void*>(wrapper,0x2b8);
        if(!raw||bodyData(raw)!=wrapper||excludedHandPair(raw,wrapper,side))continue;
        float m[16]{},c[4]{};getBodyMatrix(raw,m);centreOfMass(raw,c);Matrix pose;
        for(unsigned r=0;r<4;++r)for(unsigned k=0;k<4;++k)pose.m[r*4+k]=m[k*4+r];
        if(!rigidMatrix(pose))continue;
        origins[n]=heldPosition(pose);
        if(resting&&!support.supportsRestingRound(origins[n]))continue;
        centres[n]=transform(pose,{c[0],c[1],c[2]});kinds[n]=looseAmmoBodies248.kindAt(i);wrappers[n]=wrapper;++n;
    }
    float distance=-1,nearest=-1;
    // R87: a resting hand over a floor-like shelf is judged along that shelf, to the round's mass
    // centre (log 30940: an open pinch 31 mm above a bullet, 5 mm beside its middle, read 40.6 mm to
    // its end origin and was refused). The readiness buzz below uses this same pick.
    Vec3 shelf{0,1,0};
    const int pick=resting&&support.shelfNormal(shelf)?nearestRestingRound(authored,shelf,centres,kinds,n,&distance):
        nearestRoundPerKind(authored,origins,kinds,n,resting?floor_round_pick::restingRadius:floor_round_pick::radius,&distance);
    const int any=nearestRoundPerKind(authored,origins,kinds,n,1e3f,&nearest);
    if(readiness){
        if(pick>=0)floorRoundReady[side].wrapper=reinterpret_cast<uintptr_t>(wrappers[pick]);
        else if(fingertipFallback)fingertipReachPick();
        return;
    }
    int touchedAt=-1;
    if(pick>=0)for(unsigned i=0;i<accepted;++i)if(pending[i].body==wrappers[pick])touchedAt=int(i);
    if(log&&reports<48&&loggedPress[side]!=press){
        ++reports;loggedPress[side]=press;
        const Vec3 g=subtract(hand,target);
        const Vec3 c=any>=0?origins[any]:Vec3{};const unsigned ak=any>=0&&kinds[any]<2?kinds[any]:1;
        // For comparison only: the closing fingers' thumb-index midpoint as the controller places it (2c's point).
        Vec3 thumb,index,fingerPinch{};
        if(readNativeHandLocalPoint(lease.epoch,side,0,thumb)&&readNativeHandLocalPoint(lease.epoch,side,1,index))
            fingerPinch=support.project(transform(handRequests[side].target,Vec3{(thumb.x+index.x)*.5f,(thumb.y+index.y)*.5f,(thumb.z+index.z)*.5f}));
        const Vec3 fp=subtract(fingerPinch,authored[ak]);
        log("Floor round under the controller pinch: side=%u offered=%d touchedAt=%d distMm=%.1f nearestMm=%.1f candidates=%u fixed=%u loose=%u pinchBehindMm=%.1f handHeldMm=%.1f "
            "pinch=(%.3f,%.3f,%.3f) kind=%u fingerPinchFromAimMm=%.1f nearestRound=(%.3f,%.3f,%.3f) rawPinch=(%.3f,%.3f,%.3f) openAim=%d rememberedSupport=%d lightReach=%d",
            side,pick>=0,touchedAt,distance*1000.f,nearest*1000.f,n,support.fixedContactCount(),support.looseContactCount(),behind*1000.f,
            std::sqrt(dot(g,g))*1000.f,authored[ak].x,authored[ak].y,authored[ak].z,ak,std::sqrt(dot(fp,fp))*1000.f,c.x,c.y,c.z,
            rawPinch[ak].x,rawPinch[ak].y,rawPinch[ak].z,openAim,retainedSupport,resting);
    }
    if(pick<0){
        // The fingertip-reach line is logged once per press, so free the per-press slot used above.
        if(fingertipFallback)fingertipReachPick();
        else if(log){
            static unsigned blockedReports=0;
            if(blockedReports<24){++blockedReports;
                log("Fingertip fallback blocked: side=%u world=%u other=%u loose=%u listed=%u",side,worldContacts,otherContacts,
                    support.looseContactCount(),otherListed);
                for(unsigned i=0;i<otherListed;++i)
                    log("Fingertip fallback blocker: side=%u raw=%p mass=%g owner=%p player=%d peerHand=%d looseRound=%d",side,others[i].raw,
                        others[i].mass,others[i].owner,others[i].player,others[i].peer,others[i].loose);
            }
        }
        return;
    }
    // First in the list (the selector tries dynamic touches in order): an already touched round is moved
    // there, an untouched one inserted there.
    NativeHandTouch chosen{wrappers[pick],centres[pick],support.normal()};
    if(touchedAt>=0)chosen=pending[touchedAt];
    const unsigned from=touchedAt>=0?unsigned(touchedAt):accepted;
    for(unsigned i=from;i>0;--i)pending[i]=pending[i-1];
    pending[0]=chosen;
    if(touchedAt<0)++accepted;
}
bool readNativeHandTouches(uint64_t ticket,uint64_t expectedStep,NativeHandTouch (&out)[128],unsigned& count,bool includeSqueeze) {
    count=0;
    NewtonHandJoint::ContactSnapshotStatus snapshotStatus;
    unsigned pointCount=0,accepted=0,excluded=0;
    const auto observed=[&](unsigned reason,bool result){
        if(nativeAmmoObservationEnabled103()) {
            struct Last {uint64_t ticket=0,step=0;unsigned reason=~0u,accepted=0,excluded=0;};
            static Last last[2];static unsigned reports=0;
            const unsigned slot=bodyLeases.at(0)==ticket?0:1;
            const Last next{ticket,expectedStep,reason,accepted,excluded};
            const auto& previous=last[slot];
            if(reports<1400&&(previous.ticket!=ticket||previous.step!=expectedStep||previous.reason!=reason||
                previous.accepted!=accepted||previous.excluded!=excluded)) {
                ++reports;last[slot]=next;
                log("Private hand touch snapshot106: event=%u side=%u ticket=%llu step=%llu revision=%llu reason=%u snapshot=%u joints=%u expected=%d points=%u accepted=%u excluded=%u",
                    reports,slot,static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(expectedStep),
                    static_cast<unsigned long long>(touchRevision),reason,snapshotStatus.reason,snapshotStatus.joints,
                    snapshotStatus.expected,pointCount,accepted,excluded);
            }
        }
        return result;
    };
    const auto* lease=bodyLeases.find(ticket);
    if(physicsDepth||destructionDepth)return observed(1,false);
    if(!lease)return observed(2,false);
    if(!lease->warmed||!expectedStep)return observed(3,false);
    if(!nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return observed(4,false);
    unsigned side=bodyLeases.at(0)==ticket?0:1;
    if(bodyLeases.at(side)!=ticket||handPhysicsSteps[side]!=expectedStep)return observed(5,false);
    if(!targetTicks[side]||GetTickCount64()-targetTicks[side]>100)return observed(6,false);
    if(handRequests[side].retainedSafe)return observed(7,false);
    const auto* state=scriptLifecycle();
    if(!state||bvr_hands_suspended(state))return observed(8,false);
    NewtonHandJoint::ContactPoints points;
    if(!handJoints[side].snapshotContactPoints(points,pointCount,&snapshotStatus))return observed(9,false);
    NativeHandTouch pending[128]{};
    void* world=reinterpret_cast<void*>(lease->world);
    void* rawWorld=field<void*>(world,0x240);
    for(unsigned i=0;i<pointCount;++i) {
        const auto& p=points[i];void* wrapper=bodyData(p.other);
        // The engine may clone collision shapes. Validate body ownership, never
        // collision-pointer equality, and retain exact zero-mass contacts.
        if(!wrapper||field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2c0)!=rawWorld||
           field<void*>(wrapper,0x2b8)!=p.other)return observed(10,false);
        if(excludedHandPair(p.other,wrapper,side)){++excluded;continue;}
        // R12 #1: touching a door handle proxy is touching its door.
        if(void* door=handleProxyDoor(wrapper)){
            if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(door))){++excluded;continue;}
            wrapper=door;
        }
        pending[accepted++]={wrapper,p.position,p.normal};
    }
    if(accepted&&!gripEdges[side].observe().pressed){
        auto& saved=recentTouches648[side];saved.hand=ticket;saved.epoch=lease->epoch;saved.world=lease->world;
        saved.revision=touchRevision;saved.step=expectedStep;saved.time=bvrMonotonicMs();saved.count=accepted;   // R88l (finding 6): QPC ms
        saved.target=handRequests[side].target;std::memcpy(saved.points,pending,accepted*sizeof(NativeHandTouch));
    }
    void* movingReadyBody=nullptr;
    const auto& squeezed=pressTouches663[side];
    const bool livePeerOnly=accepted && accepted<128 && squeezed.step==expectedStep && squeezed.nonSelectablePeer &&
        std::all_of(pending,pending+accepted,[&squeezed](const auto& point){return point.body==squeezed.nonSelectablePeer;});
    if(!accepted || livePeerOnly){
        const auto& saved=pressTouches663[side];HandBodyState actual;
        const bool traceReady=saved.count==1 && saved.points[0].readySurface && privatePhysicalRoundSourceFrame();
        if((traceReady || privateInputTiming143())&&readNativeHandGripEdge(ticket,expectedStep)>0){
            static uint64_t reported680[2]{};
            static unsigned reports680=0;
            if(reports680<24&&reported680[side]!=expectedStep){
                ++reports680;
                reported680[side]=expectedStep;
                const bool pose680=handJoints[side].snapshot(actual);
                const auto target680=subtract(heldPosition(saved.target),heldPosition(handRequests[side].target));
                const auto physical680=pose680?subtract(heldPosition(saved.physical),heldPosition(actual.pose)):Vec3{};
                log("Press snapshot680: side=%u step=%llu savedStep=%llu count=%u identity=%d revision=%d edge=%d pose=%d targetDistance=%g physicalDistance=%g targetAngle=%g physicalAngle=%g",
                    side,(unsigned long long)expectedStep,(unsigned long long)saved.step,saved.count,
                    saved.hand==ticket&&saved.epoch==lease->epoch&&saved.world==lease->world,
                    saved.revision==touchRevision,readNativeHandGripEdge(ticket,expectedStep)==saved.press,pose680,
                    heldLength(target680),heldLength(physical680),saved.hand?heldLength(handRotationError(saved.target,handRequests[side].target)):-1.f,
                    saved.hand&&pose680?heldLength(handRotationError(saved.physical,actual.pose)):-1.f);
            }
        }
        const auto moved=[](const Matrix& a,const Matrix& b,float distance,float angle){
            const auto p=subtract(heldPosition(a),heldPosition(b)),r=handRotationError(a,b);
            return dot(p,p)>distance*distance||dot(r,r)>angle*angle;
        };
        if(!gripEdges[side].closingDispatch(expectedStep)&&saved.hand==ticket&&saved.epoch==lease->epoch&&saved.world==lease->world&&
           saved.revision==touchRevision&&saved.step==expectedStep&&saved.press>0&&
           readNativeHandGripEdge(ticket,expectedStep)==saved.press&&
           !moved(saved.target,handRequests[side].target,.01f,.15f)&&
           handJoints[side].snapshot(actual)&&!moved(saved.physical,actual.pose,.03f,.35f)){
            for(unsigned i=0;i<saved.count;++i){
                const auto& point=saved.points[i];auto* wrapper=point.touch.body;
                if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper)))continue;
                auto* raw=field<void*>(wrapper,0x2b8);
                if(field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2c0)!=rawWorld||
                   reinterpret_cast<uintptr_t>(raw)!=point.raw||!raw||bodyData(raw)!=wrapper||
                   reinterpret_cast<uintptr_t>(bodyCollision(raw))!=point.collision||excludedHandPair(raw,wrapper,side))continue;
                float rawPose[16];getBodyMatrix(raw,rawPose);Matrix pose;
                for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=rawPose[c*4+r];
                if(traceReady || privateInputTiming143()){
                    static unsigned reports683=0;
                    if(reports683++<32){
                        float mass683=0,inertia683[3]{};
                        const auto massFn683=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
                        if(massFn683)massFn683(raw,&mass683,&inertia683[0],&inertia683[1],&inertia683[2]);
                        log("Press peer683: side=%u step=%llu index=%u raw=%p mass=%g position=(%g,%g,%g) distance=%g angle=%g rigid=%d moved=%d",
                            side,(unsigned long long)expectedStep,i,raw,mass683,point.touch.position.x,point.touch.position.y,point.touch.position.z,
                            heldLength(subtract(heldPosition(point.pose),heldPosition(pose))),heldLength(handRotationError(point.pose,pose)),
                            rigidMatrix(pose),moved(point.pose,pose,.03f,.35f));
                    }
                }
                if(!rigidMatrix(pose))continue;
                const bool persistentPatch=point.loosePickup || (livePeerOnly && point.readySurface);
                const bool rollingAtPress=point.loosePickup && saved.sampledLooseBody && moved(point.pose,pose,.020f,.35f) &&
                    compactPickupAcrossPress(point.touch.position,saved.nominatedTarget,saved.target,
                                             handRequests[side].target,point.pose,saved.looseBodyAtPress,pose);
                const bool samePickupPatch=rollingAtPress || (persistentPatch && !moved(point.pose,pose,.020f,.35f) &&
                    (pickupPatchStayedTogether(point.touch.position,saved.nominatedHand,actual.pose,point.pose,pose,
                                               point.loosePickup?.012f:.005f) ||
                     (point.loosePickup && trackedPickupContactAtSqueeze(point.touch.position,saved.nominatedTarget,
                                                                          saved.target,point.pose,pose))));
                if(point.readySurface && !samePickupPatch && moved(point.pose,pose,.003f,.025f)){
                    // The original point can no longer certify contact on a
                    // moving pickup. Recheck this body's actual shape below.
                    movingReadyBody=wrapper;
                    continue;
                }
                if(!rollingAtPress && moved(point.pose,pose,.03f,.35f)){
                    // Only a verified live-ammo body can use surface travel
                    // instead of the generic angular guard. Exact same press,
                    // world, body, shape and hand-motion checks above still apply.
                    int profile697=-1;
                    void* owner697=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(wrapper);
                    if(inspectNativeRoundShape(lease->epoch,world,wrapper,owner697,false,&profile697)!=7||
                       !ammunitionContactTravel697(unsigned(profile697),point.pose,pose))continue;
                }
                bool duplicate=false;for(unsigned j=0;j<accepted;++j)if(pending[j].body==wrapper)duplicate=true;
                if(duplicate)continue;
                const Matrix delta=multiply(pose,inverseRigid(point.pose));
                pending[accepted++]={wrapper,transform(delta,point.touch.position),rotateVector(delta,point.touch.normal)};
            }
            if(accepted&&privatePhysicalRoundSourceFrame()){
                static unsigned reports663=0;if(reports663++<24)log("Press actual contact663: side=%u step=%llu count=%u",side,
                    static_cast<unsigned long long>(expectedStep),accepted);
            }
        }
    }
    if(!accepted&&!gripEdges[side].closingDispatch(expectedStep)&&readNativeHandGripEdge(ticket,expectedStep)>0){
        const auto& saved=recentTouches648[side];const auto now=bvrMonotonicMs();   // R88l (finding 6): same clock as saved.time
        const bool trace649=privatePhysicalRoundSourceFrame();
        if(trace649){static unsigned reports649=0;if(reports649++<12)log("Recent contact guard649: hand=%llu saved=%llu epoch=%d world=%d revision=%d stepAge=%llu timeAge=%llu count=%u targetDistance=%g",
            static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(saved.hand),saved.epoch==lease->epoch,saved.world==lease->world,saved.revision==touchRevision,
            static_cast<unsigned long long>(expectedStep-saved.step),static_cast<unsigned long long>(now-saved.time),saved.count,
            std::sqrt(dot(subtract(heldPosition(saved.target),heldPosition(handRequests[side].target)),subtract(heldPosition(saved.target),heldPosition(handRequests[side].target)))));}
        if(saved.hand==ticket&&saved.epoch==lease->epoch&&saved.world==lease->world&&saved.revision==touchRevision&&
           // R87 (workhold 120 Hz, 1806): the recent-contact window was 4 physics STEPS, i.e. 67 ms at
           // 60 Hz but only 33 ms at 120 Hz, so a grip a moment after the hand brushed an item was refused
           // twice as often at 120 Hz. Same real time at both rates: 4 steps, or up to 8 steps while the
           // contact is no older than 67 ms (unchanged at 60 Hz, where steps 5+ are already > 67 ms old).
           // R88 (user on 1817: grabbing doors, lockers, cabinets and props "can sometimes be spotty"): SOMA
           // keeps a touched body claimable for a short real-time window with no hand-stillness rule; this
           // guard refused a contact older than 4 steps / 67 ms or after the hand target had moved 1 cm,
           // which a moving hand almost never meets. Now up to 200 ms and 6 cm of target travel; the
           // geometric re-check below (the CURRENT hand moved 3 mm toward the saved contact must still
           // collide with that body) remains the proof that the hand is at it.
           saved.step<expectedStep&&expectedStep-saved.step<=24&&
           now>=saved.time&&now-saved.time<=200&&saved.count<=128&&
           worldContains(world,0x20,lease->body)&&
           (movingReadyBody || dot(subtract(heldPosition(saved.target),heldPosition(handRequests[side].target)),subtract(heldPosition(saved.target),heldPosition(handRequests[side].target)))<=.0036f)){
            auto* handShape=field<void*>(reinterpret_cast<void*>(lease->body),0x130);HandBodyState handState;
            if(handShape&&worldContains(world,0x10,reinterpret_cast<uintptr_t>(handShape))&&handJoints[side].snapshot(handState)){
                static const auto query=procedure<NewtonPairCollision>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionCollide");
                for(unsigned i=0;i<saved.count;++i){
                    auto* wrapper=saved.points[i].body;
                    if(movingReadyBody && wrapper!=movingReadyBody)continue;
                    if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper)))return observed(11,false);
                    bool duplicate=false;for(unsigned j=0;j<accepted;++j)if(pending[j].body==wrapper)duplicate=true;
                    if(duplicate)continue;
                    auto* raw=field<void*>(wrapper,0x2b8);
                    if(field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2c0)!=rawWorld||!raw||bodyData(raw)!=wrapper)return observed(12,false);
                    if(excludedHandPair(raw,wrapper,side))continue;
                    auto* shape=field<void*>(wrapper,0x130);
                    if(!shape||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape))||field<void*>(shape,0x68)!=world)return observed(13,false);
                    Vec3 direction=saved.points[i].normal;if(!unit(direction))continue;
                    Matrix candidate=handState.pose;candidate.m[3]-=.003f*direction.x;candidate.m[7]-=.003f*direction.y;candidate.m[11]-=.003f*direction.z;
                    float matrix[16];getBodyMatrix(raw,matrix);Matrix other;
                    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)other.m[r*4+c]=matrix[c*4+r];
                    if(!rigidMatrix(other))return observed(14,false);
                    NativeCollisionPoint result;
                    const bool offered657=offeredWeaponPart655(world,wrapper,raw)>=0&&field<unsigned>(rawWorld,0x2138)==1;
                    // Semantic selectors read the same contact repeatedly. Reuse only
                    // the exact offered-source geometry calculation, after all live
                    // ownership/exclusion checks above; never extend contact/input age.
                    struct TouchMemo659 {
                        uint64_t scope=0,step=0,hand=0,epoch=0,world=0,revision=0;
                        uintptr_t handShape=0,handRaw=0,body=0,raw=0,shape=0,shapeRaw=0;
                        Matrix a{},b{};NativeCollisionPoint point{};
                        ShapeQuery status=ShapeQuery::Invalid;
                    };
                    static TouchMemo659 memo659[2][128];
                    auto& memo=memo659[side][i];
                    const auto scope659=scriptExecutionScope();
                    const auto handRaw659=field<uintptr_t>(handShape,0x118),shapeRaw659=field<uintptr_t>(shape,0x118);
                    const bool reuse659=offered657&&scope659&&memo.scope==scope659&&memo.step==expectedStep&&
                        memo.hand==ticket&&memo.epoch==lease->epoch&&memo.world==lease->world&&memo.revision==touchRevision&&
                        memo.handShape==reinterpret_cast<uintptr_t>(handShape)&&memo.handRaw==handRaw659&&
                        memo.body==reinterpret_cast<uintptr_t>(wrapper)&&memo.raw==reinterpret_cast<uintptr_t>(raw)&&
                        memo.shape==reinterpret_cast<uintptr_t>(shape)&&memo.shapeRaw==shapeRaw659&&
                        std::memcmp(memo.a.m,candidate.m,sizeof(candidate.m))==0&&
                        std::memcmp(memo.b.m,other.m,sizeof(other.m))==0&&memo.status!=ShapeQuery::Invalid;
                    ShapeQuery status;
                    if(reuse659){status=memo.status;result=memo.point;}
                    else {
                        status=offered657?queryOfferedTouch657(query,world,handShape,candidate,shape,other,result):
                            queryNewtonTouch650(query,rawWorld,reinterpret_cast<void*>(handRaw659),candidate,reinterpret_cast<void*>(shapeRaw659),other,result);
                        if(offered657&&scope659)memo={scope659,expectedStep,ticket,lease->epoch,lease->world,touchRevision,
                            reinterpret_cast<uintptr_t>(handShape),handRaw659,reinterpret_cast<uintptr_t>(wrapper),reinterpret_cast<uintptr_t>(raw),
                            reinterpret_cast<uintptr_t>(shape),shapeRaw659,candidate,other,result,status};
                    }
                    if(trace649){static unsigned pairs650=0;if(pairs650++<12)log("Recent contact geometry650: status=%d depth=%g",int(status),result.depth);}
                    if(movingReadyBody && trace649){
                        static unsigned readyRechecks=0;
                        if(readyRechecks<12){++readyRechecks;log("Moving ready pickup shape recheck: hand=%u step=%llu status=%d",side,(unsigned long long)expectedStep,int(status));}
                    }
                    if(status==ShapeQuery::Invalid)return observed(15,false);
                    if(status!=ShapeQuery::Hit)continue;
                    pending[accepted++]={wrapper,result.point,result.normal};
                }
                if(accepted&&privatePhysicalRoundSourceFrame()){static unsigned reports648=0;if(reports648++<24)log("Recent actual contact648: side=%u step=%llu originalStep=%llu count=%u",side,static_cast<unsigned long long>(expectedStep),static_cast<unsigned long long>(saved.step),accepted);}
            }
        }
    }
    if(accepted<128)offerFloorRoundUnderControllerPinch(side,ticket,expectedStep,*lease,world,rawWorld,points,pointCount,pending,accepted);
    if(includeSqueeze&&accepted<128){
        // R87 (radio button beside RadioLamp_1, press_window_contact.h): a static, unmoved body of the
        // squeeze manifold is listed after every live contact (so live indices and the live count are
        // unchanged) for the press selector only (VR_HandPressTouchCount). Same press/step/edge/hand-motion
        // guards as the no-live-contact path above.
        const auto& saved=pressTouches663[side];HandBodyState actual;
        const auto moved=[](const Matrix& a,const Matrix& b,float distance,float angle){
            const auto p=subtract(heldPosition(a),heldPosition(b)),r=handRotationError(a,b);
            return dot(p,p)>distance*distance||dot(r,r)>angle*angle;
        };
        static const auto massFn=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
        if(massFn&&!gripEdges[side].closingDispatch(expectedStep)&&saved.hand==ticket&&saved.epoch==lease->epoch&&saved.world==lease->world&&
           saved.revision==touchRevision&&saved.step==expectedStep&&saved.press>0&&saved.count<=128&&
           readNativeHandGripEdge(ticket,expectedStep)==saved.press&&
           !moved(saved.target,handRequests[side].target,.01f,.15f)&&
           handJoints[side].snapshot(actual)&&!moved(saved.physical,actual.pose,.03f,.35f)){
            unsigned kept=0;
            for(unsigned i=0;i<saved.count&&accepted<128;++i){
                const auto& point=saved.points[i];auto* wrapper=point.touch.body;
                if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper)))continue;
                auto* raw=field<void*>(wrapper,0x2b8);
                if(field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2c0)!=rawWorld||
                   reinterpret_cast<uintptr_t>(raw)!=point.raw||!raw||bodyData(raw)!=wrapper||
                   reinterpret_cast<uintptr_t>(bodyCollision(raw))!=point.collision||excludedHandPair(raw,wrapper,side))continue;
                bool live=false;for(unsigned j=0;j<accepted;++j)if(pending[j].body==wrapper)live=true;
                float rawPose[16];getBodyMatrix(raw,rawPose);Matrix pose;
                for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=rawPose[c*4+r];
                float mass=-1.f,ix=0,iy=0,iz=0;massFn(raw,&mass,&ix,&iy,&iz);
                if(!rigidMatrix(pose)||!press_window::keepSqueezeContact(live,mass,moved(point.pose,pose,.003f,.025f),
                                                                         point.loosePickup,point.readySurface))continue;
                pending[accepted++]={wrapper,point.touch.position,point.touch.normal};++kept;
            }
            static unsigned reportsKept=0;
            if(kept&&log&&reportsKept<24){++reportsKept;log("Press squeeze contact kept: side=%u step=%llu kept=%u live=%u",side,
                static_cast<unsigned long long>(expectedStep),kept,accepted-kept);}
        }
    }
    std::memcpy(out,pending,sizeof(pending));count=accepted;return observed(0,true);
}
uint64_t nativeHandTouchRevision() {
    return !physicsDepth&&!destructionDepth&&scriptLifecycle()?touchRevision:0;
}
bool continuingHoldBinding170(unsigned side,const HandBodyLease& hand,uint64_t inputEpoch,bool inventory){
    if(side>=2)return false;const auto& hold=gameplayHolds[side];const auto* body=heldBodies.find(hold.body);
    const auto* state=scriptLifecycle();
    return state&&bvr_world_interaction_enabled(state)&&state->epoch==hand.epoch&&hold.body&&body&&
        !hold.releasePending&&hold.inventoryOrigin==inventory&&hold.hand==hand.id&&hold.epoch==hand.epoch&&
        hold.world==hand.world&&hold.inputEpoch==inputEpoch&&hold.press>0&&body->epoch==hand.epoch&&body->world==hand.world;
}
void reportOwnedContinuation170(unsigned side,bool inventory,int64_t press,int64_t frame){
    if(privatePhysicalRoundSourceFrame()){
        static unsigned reports=0;if(reports++<16)log("Native held continuation170: side=%u inventory=%d originalPress=%lld currentInput=%lld newContactEdge=0",
            side,inventory,static_cast<long long>(press),static_cast<long long>(frame));
    }
}
bool updateRevolverBalancePermission(uint64_t epoch,const EntityIdentity& owner,bool permitted){
    for(unsigned side=0;side<2;++side){
        auto& hold=gameplayHolds[side];
        if(hold.epoch==epoch&&hold.semantic.entityID==owner&&readyRevolverHand(side)){
            hold.balancePermission=permitted?GetTickCount64():0;
            return hold.fingerBalance;
        }
    }
    return false;
}
// A light analog pull opts into the flourish. Depositing at the hip takes priority.
void sampleNativeFlourish(unsigned side,const XrRuntime& xr,const Matrix& worldFromLocal){
    if(side>1)return;
    auto& hold=gameplayHolds[side];
    if(!hold.fingerBalance||hold.balanceCatching||!xr.headValid()||!xr.hand(side).gripValid)return;
    const auto& head=xr.headPose();
    const auto& grip=xr.hand(side).grip.position;
    Matrix view;
    if(!poseMatrix({head.orientation.x,head.orientation.y,head.orientation.z,head.orientation.w},{},view))return;
    Vec3 right{view.m[0],0,view.m[8]};
    if(!unit(right))return;
    hold.flourish.sample(xr.displayTime(),{grip.x,grip.y,grip.z},
                         {head.position.x,head.position.y,head.position.z},
                         right,rotateVector(worldFromLocal,right));
}
static uint64_t revolverHolsterReadyStamp[2]{};
void noteRevolverHolsterReady(unsigned side,bool ready){if(side<2)revolverHolsterReadyStamp[side]=ready?GetTickCount64():0;}
static float sampleRevolverBalance(unsigned side,uint64_t generation,int64_t frame,bool valid,float squeeze,float trigger){
    auto& hold=gameplayHolds[side];const auto now=GetTickCount64();
    const bool holstering=!hold.fingerBalance&&revolverHolsterReadyStamp[side]&&now>=revolverHolsterReadyStamp[side]&&
        now-revolverHolsterReadyStamp[side]<=150;
    const bool eligible=valid&&!holstering&&hold.inputEpoch==generation&&hold.balancePermission&&now>=hold.balancePermission&&
        now-hold.balancePermission<=100&&readyRevolverHand(side)&&!heldGrips.at(1-side);
    const bool light=trigger>=.06f&&trigger<.55f;
    if(!eligible||!light)hold.balanceArmed=false;
    else if(squeeze>=.72f)hold.balanceArmed=true;
    if(!hold.fingerBalance&&!(eligible&&hold.balanceArmed&&squeeze<.28f&&
        gripEdges[side].releasing(hold.hand,generation,hold.press,frame,now,true,squeeze)))return squeeze;
    if(hold.fingerBalance&&eligible&&light&&squeeze<.72f&&!hold.balanceCatching)return 1.f;
    const auto* body=heldBodies.find(hold.body);
    HandBodyState hand;Matrix object;bool observed=body&&handJoints[side].snapshot(hand)&&rigidMatrix(hand.pose);
    if(observed){
        float raw[16]{};getBodyMatrix(reinterpret_cast<void*>(body->raw),raw);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=raw[c*4+r];
        observed=rigidMatrix(object);
    }
    if(hold.fingerBalance){
        Matrix desired;Vec3 unused;
        if(observed&&eligible&&squeeze>=.72f&&hold.anchor.target(hold.epoch,hold.body,hand.pose,HeldTargetSource::PhysicalContact,desired,unused)){
            const auto offset=subtract(heldPosition(object),heldPosition(desired));
            const auto angle=worldRotationVector(object,desired);
            if(dot(offset,offset)>=.025f*.025f||dot(angle,angle)>=.35f*.35f){
                hold.balanceCatching=true;return 1.f;
            }
            hold.fingerBalance=hold.balanceArmed=hold.balanceCatching=false;
            hold.pointMotion.reset();hold.servo.resetDerivative();
            return squeeze;
        }
        hold.fingerBalance=hold.balanceArmed=hold.balanceCatching=false;
        hold.pointMotion.reset();hold.servo.resetDerivative();
        return 0;
    }
    Vec3 index;
    if(!observed||!readNativeHandPoint(hold.epoch,side,1,index))return squeeze;
    hold.balancePoint=transform(inverseRigid(object),index);
    hold.balanceHandPoint=transform(inverseRigid(hand.pose),index);
    hold.pointMotion.reset();hold.servo.resetDerivative();
    hold.flourish={};hold.balanceCatching=false;hold.balanceOrientation=object;
    hold.fingerBalance=true;
    {static unsigned reports=0;if(log&&reports++<40)log("Revolver balance: index pivot acquired side=%u trigger=%.2f squeeze=%.2f",side,trigger,squeeze);}
    return 1.f;
}
void sampleNativeHandGrip(uint64_t ticket,uint64_t inputEpoch,int64_t frame,bool active,float squeeze,float trigger) {
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket){
        const bool valid=active&&!pumpHandRestoring139(ticket)&&handRequests[side].tracked&&!handRequests[side].retainedSafe;
        // R24 support-zone continuity: every grip sample of a support hold
        // (zone and contact, for comparison), with the edge before and after.
        struct SupportSampleTrace{unsigned side;uint64_t ticket;bool active,valid;float squeeze;HandGripEdge::Observation before;
            ~SupportSampleTrace(){
                static unsigned reports=0;const auto& hold=gameplayHolds[side];
                if(!log||!(hold.supportZone||hold.weaponSupport)||reports>=48)return;
                const auto after=gripEdges[side].observe();
                if(active&&valid&&after.resets==before.resets&&after.press==before.press&&after.consumed==before.consumed&&
                   after.pressed==before.pressed)return;   // only changes and inactive samples
                ++reports;
                log("Support grip sample: zone=%d side=%u holdHand=%d active=%d valid=%d tracked=%d retained=%d squeeze=%g press=%lld->%lld consumed=%lld->%lld pressed=%d->%d resets=%u->%u why=%u phase=%u",
                    hold.supportZone,side,hold.hand==ticket,active,valid,handRequests[side].tracked,handRequests[side].retainedSafe,squeeze,
                    static_cast<long long>(before.press),static_cast<long long>(after.press),static_cast<long long>(before.consumed),
                    static_cast<long long>(after.consumed),before.pressed,after.pressed,before.resets,after.resets,
                    static_cast<unsigned>(after.resetWhy),static_cast<unsigned>(hold.weaponRecovery.phase()));
                if(!active){
                    const auto& id=hold.weaponRecovery.binding();const auto* grip=heldGrips.at(side);
                    log("Support grip input: side=%u physicalTarget=%d idEpoch=%d idHand=%d idBody=%d idInput=%d idPress=%d support=%d registered=%d role=%d peerPhase=%u",
                        side,hold.weaponRecovery.physicalTarget(),id.epoch==hold.epoch,id.hand==ticket,id.body==hold.body,id.input==hold.inputEpoch,
                        id.press==hold.press,hold.weaponSupport,nativeRegisteredWeaponGrip(hold.epoch,side,ticket,id.owner,id.kind,hold.weaponSupport),
                        grip?static_cast<int>(heldGrips.role(side,*grip,HeldPairRelation::Connected)):-1,
                        static_cast<unsigned>(gameplayHolds[1-side].weaponRecovery.phase()));
                }
            }} supportTrace{side,ticket,active,valid,squeeze,gripEdges[side].observe()};
        auto& closing805=closingGripReplacement805[side];
        if(closing805.hand){
            const auto now=GetTickCount64();
            if(closing805.hand!=ticket||closing805.epoch!=lease->epoch||closing805.world!=lease->world||
               closing805.input.generation!=inputEpoch||!active||!std::isfinite(squeeze)||squeeze<=.55f||squeeze>1||
               now<closing805.input.time||now-closing805.input.time>100||now>=closing805.input.deadline||
               gameplayHolds[side].body||heldGrips.at(side)||nativePhysicalMechanismBusy139(lease->epoch,side))closing805={};
            else if(lease->warmed&&valid){
                gripEdges[side].resumeClosing(closing805.input,ticket,inputEpoch,frame,now,true,squeeze);
                closing805={};
            }
        }
        auto& replacement633=neutralGripReplacement633[side];
        if(replacement633.hand){
            const auto now633=GetTickCount64();
            if(replacement633.hand!=ticket||replacement633.epoch!=lease->epoch||replacement633.world!=lease->world||
               replacement633.input.generation!=inputEpoch||!active||!std::isfinite(squeeze)||squeeze<0||squeeze>.55f||
               now633<replacement633.input.time||now633-replacement633.input.time>100)replacement633={};
            else if(lease->warmed&&valid){
                const bool resumed633=gripEdges[side].resumeNeutral(replacement633.input,ticket,inputEpoch,frame,now633,true,squeeze);
                if(privatePhysicalRoundSourceFrame()&&log)log("Neutral grip replacement633: hand=%llu resumed=%d",static_cast<unsigned long long>(ticket),resumed633);
                replacement633={};
            }
        }
        squeeze=sampleRevolverBalance(side,inputEpoch,frame,valid,squeeze,trigger);
        observeNativeWeaponRelease(side,ticket,inputEpoch,frame,GetTickCount64(),valid,squeeze);
        // R37 U2 rows 3/4: a hand that holds the slide or a gameplay hold sees squeeze dips through
        // GripDipFilter (two_hand_aim.h): 3 consecutive samples below .28, or one below .15, release.
        lastGripSqueeze[side]=squeeze;
        const auto heldDip=[&](float raw){
            if(!valid){heldGripDips[side].reset();return raw;}
            const float seen=heldGripDips[side].filter(frame,raw);
            static unsigned reports=0;
            if(seen!=raw&&log&&reports<32&&heldGripDips[side].low()==1){++reports;
                log("Held grip dip: side=%u squeeze=%.2f held (release after %u samples below %.2f or one below %.2f)",
                    side,raw,GripDipFilter::samples,GripDipFilter::release,GripDipFilter::open);}
            return seen;};
        if(nativePumpGripInput136(lease->epoch,side,ticket)&&pumpBindingContext136()&&
           pumpBinding136.grip.phase()!=PumpGripPhase136::Releasing&&
           pumpBinding136.grip.identity().inputGeneration==inputEpoch){
            const auto press=pumpBinding136.grip.identity().press;
            gripEdges[side].sampleOwned(ticket,inputEpoch,frame,GetTickCount64(),valid,heldDip(squeeze),press);
        }else if(continuingHoldBinding170(side,*lease,inputEpoch,false)){
            const auto press=gameplayHolds[side].press;
            if(gripEdges[side].sampleOwned(ticket,inputEpoch,frame,GetTickCount64(),valid,heldDip(squeeze),press))reportOwnedContinuation170(side,false,press,frame);
        } else {
            heldGripDips[side].reset();
            const auto& pending=weaponPickupConstruction;
            const auto* receipt=weaponPickupLease.pending(pending.token,GetTickCount64());
            const auto* state=scriptLifecycle();
            const bool continuing=receipt&&state&&bvr_world_interaction_enabled(state)&&
                !pending.scope&&!pending.abort&&pending.authorized&&
                (!pending.recovery||pending.recoveryPrepared)&&
                receipt->epoch==state->epoch&&receipt->epoch==lease->epoch&&
                receipt->world==lease->world&&receipt->hand==ticket&&receipt->side==side&&
                receipt->input==inputEpoch&&!gameplayHolds[side].body&&!heldGrips.at(side)&&
                !grabIntent.busy()&&!grabOwnerPreparation.reservation;
            if(continuing)gripEdges[side].sampleClaimed(ticket,inputEpoch,frame,GetTickCount64(),valid,squeeze,receipt->press);
            else gripEdges[side].sample(ticket,inputEpoch,frame,GetTickCount64(),valid,squeeze);
        }
    }
}
void publishNativeHandClosing(uint64_t ticket,unsigned applied,unsigned requested) {
    const auto* lease=bodyLeases.find(ticket);if(!lease||applied>2||requested>2)return;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket){
        auto& s=closingShapes805[side];
        const bool advanced=s.hand==ticket&&applied>s.applied;
        s={ticket,GetTickCount64(),applied,requested>applied||advanced||closingGripReplacement805[side].hand==ticket};
    }
}
void rememberReadySurfaceContact(unsigned side,uint64_t ticket,uint64_t step,uint64_t revision,void* body,bool loosePickup) {
    if(side>=2 || !body || !ticket || !step || physicsDepth || destructionDepth || revision!=touchRevision ||
       bodyLeases.at(side)!=ticket || gripEdges[side].observe().pressed)return;
    const auto& recent=recentTouches648[side];
    const auto* lease=bodyLeases.find(ticket);
    if(!lease || !lease->warmed || recent.hand!=ticket || recent.step!=step || recent.revision!=revision ||
       recent.epoch!=lease->epoch || recent.world!=lease->world)return;
    auto* world=reinterpret_cast<void*>(lease->world);
    auto& ready=readySurface[side];
    if(ready.ticket==ticket && ready.step==step && ready.revision==revision && ready.point.touch.body==body)return;
    if(log && privatePhysicalRoundSourceFrame()){
        static unsigned samples=0;
        if(samples<24){++samples;
            unsigned matches=0;
            for(unsigned i=0;i<recent.count;++i)if(recent.points[i].body==body)++matches;
            log("Ready surface nomination: side=%u step=%llu ticket=%llu contactCount=%u matching=%u",
                side,(unsigned long long)step,(unsigned long long)ticket,recent.count,matches);
        }
    }
    ready={};
    if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)) || field<void*>(body,0x128)!=world)return;
    auto* raw=field<void*>(body,0x2b8);
    if(!raw || bodyData(raw)!=body || excludedHandPair(raw,body,side))return;
    const auto collision=reinterpret_cast<uintptr_t>(bodyCollision(raw));
    HandBodyState physical;
    if(!collision || !handJoints[side].snapshot(physical) || !rigidMatrix(physical.pose))return;
    if(!recent.count)return;
    // The other tracked hand is solid but cannot be selected as an item.
    // A rim pressed between both hands still has one eligible owner.
    const auto* peer=bodyLeases.find(bodyLeases.at(1-side));
    const uintptr_t peerBody=peer && peer->world==recent.world && peer->epoch==recent.epoch?peer->body:0;
    const NativeHandTouch* selected=nullptr;
    for(unsigned i=0;i<recent.count;++i){
        const auto& point=recent.points[i];
        if(point.body==body){if(!selected)selected=&point;}
        else if(!peerBody || reinterpret_cast<uintptr_t>(point.body)!=peerBody){
            if(log && privatePhysicalRoundSourceFrame()){
                static unsigned conflicts=0;
                if(conflicts++<16)log("Ready target has competing body: side=%u requested=%p other=%p peer=%p",side,body,point.body,reinterpret_cast<void*>(peerBody));
            }
            return;
        }
    }
    if(!selected)return;
    float columns[16];getBodyMatrix(raw,columns);Matrix pose;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=columns[c*4+r];
    if(rigidMatrix(pose))ready={ticket,step,revision,bvrMonotonicMs(),recent.target,physical.pose,   // R88l (finding 6): QPC ms
        {*selected,reinterpret_cast<uintptr_t>(raw),collision,pose,true,loosePickup}};
}
// R87 (pump_grab_priority.h): the shotgun script's last pump permission (sampleNativePumpGrip136's
// `eligible`), stamped per sample; 0 = refused or never offered.
struct PumpPermit136 {uint64_t epoch=0;EntityIdentity gun{};uint64_t stamp=0;} pumpPermit136;
// R87 (pump_grab_priority.h, store 1801 tr-pumpsoundleft): whether the direct-grab dispatch must
// leave this hand's press to the pump sampler. Values only; the hand body is read through its lease.
bool directGrabYieldsToPump136(uint64_t epoch,unsigned side,uint64_t ticket,uint64_t now){
    if(side>1||physicsDepth||destructionDepth)return false;
    const auto& proxy=pumpContactProxy129;const auto& other=gameplayHolds[1-side];
    PumpGrabPriorityInput in;
    in.pumpSide=proxy.side==side&&bodyLeases.at(side)==ticket;
    in.otherHandHoldsGun=other.body&&!other.releasePending&&other.epoch==epoch&&other.semantic.entityID==proxy.gun;
    in.proxyFresh=proxy.body&&!proxy.retiring&&proxy.epoch==epoch&&proxy.ownerThread==GetCurrentThreadId()&&
        now>=proxy.stamp&&now-proxy.stamp<=100;
    in.pumpPermitted=pumpPermit136.epoch==epoch&&pumpPermit136.gun==proxy.gun&&pumpPermit136.stamp&&
        now>=pumpPermit136.stamp&&now-pumpPermit136.stamp<=100;
    in.pumpFree=pumpBinding136.grip.phase()==PumpGripPhase136::Empty;
    in.catchPress=gripEdges[side].catchPress(ticket,now);
    if(!in.catchPress||!in.pumpSide||!in.otherHandHoldsGun||!in.proxyFresh||!in.pumpPermitted||!in.pumpFree)return false;
    HandBodyState body;Matrix local[19];bool warmed=false;float distance=-1.f;Vec3 point,normal;
    in.inZoneOrTouching=(readNativeHandBody(ticket,body,local,warmed)&&warmed&&pumpZoneReach129(epoch,side,body.pose,distance))||
        pumpSurfaceTouch136(point,normal)||pumpBlockedTrackedReach129(epoch,side,ticket,distance);
    return directGrabYieldsToPump(in);
}
bool beginNativeDirectGrabDispatch(uint64_t epoch,unsigned side) {
    if(physicsDepth||destructionDepth||side>1)return false;
    const auto ticket=bodyLeases.at(side);const auto* lease=bodyLeases.find(ticket);
    const auto* state=scriptLifecycle();
    if(!lease||lease->epoch!=epoch||!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||
       !lease->warmed||!handRequests[side].tracked||handRequests[side].retainedSafe||
       gameplayHolds[side].body||heldGrips.at(side)||grabIntent.busy()||grabOwnerPreparation.reservation||
       nativePhysicalMechanismBusy139(epoch,side)){
        gripEdges[side].cancelClosing();return false;
    }
    const auto step=nativeHandPhysicsStep(ticket),now=GetTickCount64();
    // R87 (pump_grab_priority.h): a press in the pump zone of the shotgun the other hand holds
    // belongs to the slide while its catch lasts; the pump sampler claims the same edge.
    if(directGrabYieldsToPump136(epoch,side,ticket,now)){
        static unsigned yields=0;static int64_t lastPress=0;const auto press=gripEdges[side].catchPress(ticket,now);
        if(log&&press!=lastPress&&yields<32){++yields;lastPress=press;
            log("Direct grab yields to pump: side=%u hand=%llu press=%lld",side,static_cast<unsigned long long>(ticket),static_cast<long long>(press));}
        return false;
    }
    // Idle free hands need no manifold scan. This preserves the original edge
    // and the bounded closing receipt without manufacturing either authority.
    if(!gripEdges[side].read(ticket,step,now)&&
       !gripEdges[side].closingReceipt(ticket,now).press)return false;
    NativeHandTouch contacts[128];unsigned count=0;
    // With no ordinary edge readNativeHandTouches uses current manifold only:
    // original-press/recent-contact fallback requires readNativeHandGripEdge.
    const bool contact=readNativeHandTouches(ticket,step,contacts,count)&&count!=0;
    const auto& shape=closingShapes805[side];
    // R14 remote grab: the initiating press stays dispatchable while its pull
    // brings the item to the palm (bounded window renewed by the pull only).
    // R88 (user on 1817: grabs are spotty; SOMA lets fingers catch what they touch while they close): the
    // closing window is the 200 ms after the press (HandGripEdge closingDeadline), as the grip-zone curl
    // catch already is, not only while the hand collision shape is still reported closing.
    // (The remote-grab pull keeps renewing that deadline itself through extendClosing.)
    (void)shape;
    const bool closing=true;
    const bool dispatched=gripEdges[side].beginDispatch(ticket,step,now,closing,contact);
    if(dispatched&&gripEdges[side].closingDispatch(step)&&privatePhysicalRoundSourceFrame()){
        static unsigned reports806=0;
        if(reports806++<16)log("Closing contact806: side=%u hand=%llu step=%llu press=%lld count=%u",
            side,static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(step),
            static_cast<long long>(gripEdges[side].read(ticket,step,now)),count);
    }
    return dispatched;
}
int64_t readNativeHandGripEdge(uint64_t ticket,uint64_t step) {
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!lease->warmed||!nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world))||
       !step||nativeHandPhysicsStep(ticket)!=step)return 0;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket&&handRequests[side].tracked&&!handRequests[side].retainedSafe)
        return gripEdges[side].read(ticket,step,GetTickCount64());
    return 0;
}
void sampleNativeInventoryGrip(uint64_t ticket,uint64_t inputEpoch,int64_t frame,bool active,float squeeze) {
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket){
        const bool valid=active&&!pumpHandRestoring139(ticket)&&handRequests[side].tracked&&!handRequests[side].retainedSafe;
        if(continuingHoldBinding170(side,*lease,inputEpoch,true)){
            const auto press=gameplayHolds[side].press;
            if(inventoryGripEdges[side].sampleOwned(ticket,inputEpoch,frame,GetTickCount64(),valid,squeeze,press))reportOwnedContinuation170(side,true,press,frame);
        } else inventoryGripEdges[side].sample(ticket,inputEpoch,frame,GetTickCount64(),valid,squeeze);
    }
}
// R87 S1 (audit of 1787): the presenter's pose-gap route (native_hands "Held tracking gap") with live
// analog input. A grip opened during the gap (GripDipFilter: 3 samples below .28 over 25 ms, or one
// below .15) ends the owned press, so stepGameplayHolds releases the hold where it was frozen, with
// no hand velocity (the target is stale, so no release stamp). A stow at the shoulder is decided by
// the script from the last valid pose (ControllerFrames::notePoseGap). Returns true on release.
bool releaseNativeHeldGripWithoutPose(uint64_t ticket,uint64_t inputEpoch,int64_t frame,float squeeze){
    if(physicsDepth||destructionDepth||!ticket)return false;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket){
        auto& hold=gameplayHolds[side];
        if(!hold.body||hold.hand!=ticket||hold.inputEpoch!=inputEpoch||hold.press<=0||hold.releasePending)return false;
        const float seen=heldGripDips[side].filter(frame,squeeze);
        if(!(seen<GripDipFilter::release))return false;
        const bool opened=hold.inventoryOrigin?inventoryGripEdges[side].openedWithoutPose(ticket,inputEpoch,hold.press,frame,seen):
            gripEdges[side].openedWithoutPose(ticket,inputEpoch,hold.press,frame,seen);
        if(opened&&log){static unsigned reports=0;if(reports++<24)log("Held grip opened in a pose gap: side=%u body=%llu squeeze=%.2f (released at the last valid pose, no throw)",
            side,static_cast<unsigned long long>(hold.body),squeeze);}
        return opened;
    }
    return false;
}
bool requestPrivateHeldStepReject(unsigned side){
    if(side>1||physicsDepth||destructionDepth||!privatePhysicalRoundSourceFrame()||!gameplayHolds[side].body||privateHeldReject.phase)return false;
    privateHeldReject={side,1};return true;
}
// R87 C1 private fixture, second variant (stallrollback ":stall:refused"): the next `drives` calls of
// driveNativeHandBody for this hand are REFUSED, as a real refusal is (target cleared, false returned).
struct PrivateHeldRefusal {unsigned side=2,drives=0;bool logged=false;} privateHeldRefusal;
bool requestPrivateHeldDriveRefusal(unsigned side,unsigned drives){
    if(side>1||!drives||drives>120||physicsDepth||destructionDepth||!privatePhysicalRoundSourceFrame()||
       !gameplayHolds[side].body||privateHeldRefusal.drives)return false;
    privateHeldRefusal={side,drives,false};return true;
}
// R87 (held_tool_gap.h heldDriveRefusalKeepsHand): the presenter keeps a holding hand across a refused drive.
bool nativeHeldDriveRefusalKeepsHand(uint64_t epoch,unsigned side,uint64_t ticket){
    if(side>1||!ticket)return false;
    const auto* lease=bodyLeases.find(ticket);const auto* state=scriptLifecycle();
    const bool holding=(nativeHeldGripTicket(epoch,side)!=0&&gameplayHolds[side].hand==ticket)||
        nativePumpGripInput136(epoch,side,ticket)||nativeWeaponSupportGripInput(epoch,side,ticket);
    return heldDriveRefusalKeepsHand(holding,lease&&bodyLeases.at(side)==ticket,state&&lease&&state->epoch==lease->epoch&&state->epoch==epoch,
        state&&bvr_world_ready(state),state&&bvr_hands_suspended(state),state&&bvr_world_interaction_enabled(state));
}
bool consumeNativeHandGripEdge(uint64_t ticket,uint64_t step,int64_t edge) {
    if(!edge||readNativeHandGripEdge(ticket,step)!=edge)return false;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket)
        return gripEdges[side].consume(ticket,step,edge,GetTickCount64());
    return false;
}
// R17 zone curl catch (hand_grip_edge.h catchPress): the warmed, tracked hand's
// current press within 200 ms of its start, unconsumed. Callers (script grip
// zones) still prove their own zone, permission and free hand.
int64_t readNativeGripCatch(uint64_t epoch,unsigned side) {
    if(side>1||physicsDepth||destructionDepth)return 0;
    const auto ticket=bodyLeases.at(side);const auto* lease=bodyLeases.find(ticket);
    if(!lease||lease->epoch!=epoch||!lease->warmed||!nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world))||
       !handRequests[side].tracked||handRequests[side].retainedSafe)return 0;
    return gripEdges[side].catchPress(ticket,GetTickCount64());
}
bool consumeNativeGripCatch(uint64_t epoch,unsigned side,int64_t press) {
    if(!press||readNativeGripCatch(epoch,side)!=press)return false;
    return gripEdges[side].consumeCatch(bodyLeases.at(side),press,GetTickCount64());
}
bool nativeHandGripHolding(uint64_t ticket,uint64_t inputEpoch,int64_t acquisitionPress) {
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!lease->warmed||!nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return false;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket&&handRequests[side].tracked&&!handRequests[side].retainedSafe)
        return gripEdges[side].holding(ticket,inputEpoch,acquisitionPress,GetTickCount64());
    return false;
}
// R23 sticky holding: a physical hold of the revolver or the shotgun (either
// the authored handle grip or the initial free grab of a world gun) stays held
// after the grip is let go; a second press, let go, releases it. The revolver
// support hand and the shotgun fore-end hand are two-hand grips, not item
// holds: they keep hold-to-grip, as do loose props and ammunition. Opaque key
// of this exact hold (0 = not sticky); never dereferenced elsewhere.
uint64_t nativeStickyHoldKey(uint64_t epoch,unsigned side) {
    if(side>1||!epoch)return 0;
    const auto& hold=gameplayHolds[side];
    if(!hold.body||hold.releasePending||hold.epoch!=epoch||hold.inventoryOrigin||hold.weaponSupport||
       !liveGameplayOwner(hold))return 0;
    // The pump hand is a work hand while the other hand holds the gun (unchanged). R88i (audit: after the pump
    // hand-over, transferShotgunForeEnd makes the fore-end hold the gun's ONLY holder, and opening that hand
    // dropped the shotgun despite R88g): as the sole holder it is a sticky, kept owner like the firing hand.
    if(nativeForeEndGrip(epoch,side,hold.hand)) {
        const auto& other=gameplayHolds[1-side];
        if(other.body&&other.epoch==epoch&&!other.releasePending&&other.world==hold.world&&liveGameplayOwner(other)&&
           other.semantic.entityID==hold.semantic.entityID)return 0;
    }
    bool gun=nativeOwnedWeaponFrameKind(epoch,side,hold.hand)<2;
    for(const auto& a:weaponAssemblies)gun=gun||(a.identity==hold.semantic.entityID&&
        reinterpret_cast<uintptr_t>(a.world)==hold.world&&weaponAssemblyLive(a));
    if(!gun)return 0;
    const uint64_t key=(hold.body*0x9E3779B97F4A7C15ull)^static_cast<uint64_t>(hold.press)^(hold.inputEpoch<<32);
    return key?key:1;
}
// R88g (handover 1840: with the revolver kept in the left hand, the right hand on the handle could never
// take it over): the other hand holds the same gun (its handle, the support grip or the fore-end). A kept
// gun may then be let go by this hand: it is handed over, never dropped.
bool nativeStickyHandOverReady(uint64_t epoch,unsigned side) {
    if(side>1||!epoch)return false;
    const auto& a=gameplayHolds[side];const auto& b=gameplayHolds[1-side];
    return a.body&&b.body&&a.epoch==epoch&&b.epoch==epoch&&!a.releasePending&&!b.releasePending&&
        a.world==b.world&&liveGameplayOwner(a)&&liveGameplayOwner(b)&&a.semantic.entityID==b.semantic.entityID;
}
bool readNativeMeshBoneWorld(void* mesh,const char* name,Matrix& out){return meshBoneWorldImpl(mesh,name,out);}
bool applyNativeHeldRenderShift(uint64_t epoch,unsigned side,uint64_t hand,const Matrix& visual,const Matrix& tracked,Matrix& shifted,
                                const Matrix* previousHand,const Matrix* previousController,const Matrix* drawnPeer){
    return applyHeldRenderShiftImpl(epoch,side,hand,visual,tracked,shifted,previousHand,previousController,drawnPeer);
}
void beginRevolverVisualKick(uint64_t epoch,unsigned side,const Matrix* shot){
    if(!shot||!rigidMatrix(*shot)||!readyRevolverHand(side))return;
    auto& hold=gameplayHolds[side];
    if(hold.epoch!=epoch||!handRequests[side].tracked||!rigidMatrix(handRequests[side].target))return;
    const Matrix local=multiply(inverseRigid(handRequests[side].target),*shot);
    hold.shotForward={local.m[2],local.m[6],local.m[10]};
    hold.shotUp={local.m[1],local.m[5],local.m[9]};
    hold.revolverShotTime=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
void noteFreePropContact(uint64_t epoch,const EntityIdentity* body){
    if(!epoch||!body||body->isInvalid())return;
    auto& props=plainPropContacts;
    if(props.epoch!=epoch){props={};props.epoch=epoch;}
    if(props.contains(epoch,*body))return;
    props.bodies[props.next]=*body;
    props.next=(props.next+1)%props.bodies.size();
    props.count=std::min<unsigned>(props.count+1,props.bodies.size());
}
void restoreNativeHeldRenderShifts(){restoreHeldRenderShiftsImpl();}

// R88l (finding 5): the shared preconditions of both relocation routes. Outside them nothing is moved; a hold
// then left behind is released by the held-runaway rule (free_hand_recovery.inc).
static bool relocationAllowed(uint64_t epoch,void* world,const Matrix& warp){
    const auto* state=scriptLifecycle();
    // R88i P1 #9 (hold_freeze.h): also for the holds a headset input loss keeps (an authored teleport is not input).
    return state&&state->epoch==epoch&&(bvr_world_interaction_enabled(state)||holdFreezeAuthority(epoch))&&world&&
       !physicsDepth&&!destructionDepth&&!heldRenderShiftCount&&!grabIntent.busy()&&rigidMatrix(warp);
}
static bool relocateNativePlayerGripsPerHand(uint64_t epoch,void* world,const Matrix& warp);
static bool relocateNativePlayerGripsClean(uint64_t epoch,void* world,const Matrix& warp);
// R88l (finding 5): Player_Teleport ignores this result, and the all-or-nothing route below declines on an
// unwarmed lease, a script-driven key ride, a finger balance, a static anchor, a failed graph capture or a
// non-Clear destination; the hands and held items then stayed at the old spot until a pause. When the clean
// route declines, each hand is handled on its own (relocateNativePlayerGripsPerHand).
bool relocateNativePlayerGrips(uint64_t epoch,void* world,const Matrix& warp) {
    if(!relocationAllowed(epoch,world,warp))return false;
    if(relocateNativePlayerGripsClean(epoch,world,warp))return true;
    return relocateNativePlayerGripsPerHand(epoch,world,warp);
}
// R88l (finding 5) per-hand fallback, only after the clean route moved nothing:
//  - a world prop (native Interact_Grab parity set), a script-driven key ride, a dead owner or a pending release
//    is released where it is (the prop stays behind, recoverable, as a dropped prop);
//  - a script-owned tool or gun (physical guns, gun alignment, inventory items, rounds) moves with its hand by
//    the same warp even when the destination query is not Clear: the hand solver resolves the penetration;
//  - every current hand lease is reseated at the warped pose. A hand that cannot be reseated lets go of its
//    hold, so no hand is left holding a body far from the player.
static bool relocateNativePlayerGripsPerHand(uint64_t epoch,void* world,const Matrix& warp){
    if(!relocationAllowed(epoch,world,warp))return false;
    const auto worldKey=reinterpret_cast<uintptr_t>(world);
    const auto module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!callback||!setMatrix||!getVelocity||!getOmega||!setVelocity||!setOmega||!getBodyMatrix||!invalidateContacts)return false;
    unsigned released=0,refused=0,movedBodies=0;bool handMoved[2]{};
    const auto letGo=[&](unsigned side){
        if(!gameplayHolds[side].body)return;
        if(releaseGameplayHold(side,__FILE__,__LINE__)&&!gameplayHolds[side].body)++released;else ++refused;
    };
    // 1. Holds that do not travel with the player.
    for(unsigned side=0;side<2;++side){
        const auto& hold=gameplayHolds[side];
        if(!hold.body)continue;
        const bool travels=!hold.releasePending&&hold.epoch==epoch&&hold.world==worldKey&&hold.hand==bodyLeases.at(side)&&
            liveGameplayOwner(hold)&&!heldScriptTargetLive(hold)&&!heldWorldPropGrabParity(hold);
        if(!travels)letGo(side);
    }
    // 2. Every current hand lease to the warped pose. A refused release keeps its hand (and body) in place.
    HandBodyState oldHands[2];
    for(unsigned side=0;side<2;++side){
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(!lease||lease->epoch!=epoch||lease->world!=worldKey)continue;
        const auto& hold=gameplayHolds[side];
        if(hold.body&&(hold.releasePending||hold.hand!=lease->id||!heldBodies.find(hold.body)))continue;
        if(!handJoints[side].snapshot(oldHands[side]))continue;
        HandBodyState moved{multiply(warp,oldHands[side].pose),{},{}};
        if(!rigidifyNearRigid(moved.pose))continue;
        handMoved[side]=handJoints[side].relocateReleased(moved);
        if(!handMoved[side])letGo(side);
    }
    // 3. The graph of each kept, travelling hold whose hand moved (shared graphs move once).
    uintptr_t done[std::extent_v<decltype(HeldGraph::dynamic)>]{};unsigned doneCount=0;
    const auto transformBody=reinterpret_cast<TransformCallback>(imageBase+bvr::retail::physics_transform_callback);
    for(unsigned side=0;side<2;++side){
        const auto& hold=gameplayHolds[side];
        if(!hold.body)continue;
        if(!handMoved[side]){letGo(side);continue;}
        const auto* id=heldBodies.find(hold.body);
        HeldGraph owned;
        if(!id||id->epoch!=epoch||id->world!=worldKey||
           !captureNativeHeldGraph(world,reinterpret_cast<void*>(id->wrapper),reinterpret_cast<void*>(id->owner),owned)||owned.staticAnchors){
            letGo(side);continue;
        }
        struct Move {void* raw=nullptr;float pose[16]{},v[4]{},w[4]{};uintptr_t key=0;};
        Move moves[std::extent_v<decltype(HeldGraph::dynamic)>]{};unsigned count=0;bool valid=true;
        for(unsigned i=0;i<owned.count&&valid;++i){
            const uintptr_t key=owned.dynamic[i];
            bool seen=false;for(unsigned k=0;k<doneCount;++k)seen=seen||done[k]==key;
            for(unsigned h=0;h<2&&!seen;++h){const auto* hand=bodyLeases.find(bodyLeases.at(h));seen=hand&&hand->body==key;}   // hands moved in step 2
            if(seen)continue;
            const auto* member=heldBodies.findWrapper(key);
            auto* wrapper=reinterpret_cast<void*>(key);
            void* raw=member?field<void*>(wrapper,0x2b8):nullptr;
            if(!member||member->epoch!=epoch||member->world!=worldKey||member->owner!=id->owner||!worldContains(world,0x20,key)||
               !raw||member->raw!=reinterpret_cast<uintptr_t>(raw)||bodyData(raw)!=wrapper||
               reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback){valid=false;break;}
            float native[16]{},v[4]{},w[4]{};getBodyMatrix(raw,native);getVelocity(raw,v);getOmega(raw,w);
            Matrix pose;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=native[c*4+r];
            if(!rigidifyNearRigid(pose)){valid=false;break;}
            pose=multiply(warp,pose);
            const Vec3 velocity=rotateVector(warp,{v[0],v[1],v[2]}),omega=rotateVector(warp,{w[0],w[1],w[2]});
            if(!rigidifyNearRigid(pose)||!finite(velocity)||!finite(omega)){valid=false;break;}
            auto& m=moves[count++];m.raw=raw;m.key=key;
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m.pose[c*4+r]=pose.m[r*4+c];
            m.v[0]=velocity.x;m.v[1]=velocity.y;m.v[2]=velocity.z;m.w[0]=omega.x;m.w[1]=omega.y;m.w[2]=omega.z;
        }
        if(!valid){letGo(side);continue;}
        for(unsigned i=0;i<count;++i){
            auto& m=moves[i];
            setMatrix(m.raw,m.pose);transformBody(m.raw,m.pose,0);setVelocity(m.raw,m.v);setOmega(m.raw,m.w);
            if(doneCount<std::size(done))done[doneCount++]=m.key;
            ++movedBodies;
        }
    }
    if(!handMoved[0]&&!handMoved[1]&&!released){
        static unsigned reports=0;
        if(log&&reports++<16)log("Authored player teleport grips per hand: nothing moved (refused releases=%u)",refused);
        return false;
    }
    invalidateContacts(field<void*>(world,0x240));
    for(unsigned side=0;side<2;++side)if(handMoved[side]){
        auto& request=handRequests[side];
        request.target=multiply(warp,request.target);
        HandBodyState now;if(handJoints[side].snapshot(now))request.physical=now.pose;
        request.velocity=request.omega=request.trackedOmega={};request.trackedOmegaValid=false;
        targetHistory[side].reset();handIdle[side].reset();gestureMotion[side].reset();renderMotion[side].reset();
        resetSurfaceGuard(side);contactVisual[side].reset();contactClearSteps[side]=0;recoveryHold[side]=0;handAsleep[side]=false;
        auto& hold=gameplayHolds[side];
        hold.route.reset();hold.servo.resetDerivative();hold.pointMotion.reset();
    }
    refreshHeldGunBonesAfterStep360(world);
    static unsigned reports=0;
    if(log&&reports++<16)log("Authored player teleport grips per hand: epoch=%llu hands=(%d,%d) bodies=%u released=%u refused=%u",
        static_cast<unsigned long long>(epoch),int(handMoved[0]),int(handMoved[1]),movedBodies,released,refused);
    return true;
}
static bool relocateNativePlayerGripsClean(uint64_t epoch,void* world,const Matrix& warp) {
    if(!relocationAllowed(epoch,world,warp))return false;   // R88l: preconditions shared with the per-hand route

    const auto worldKey=reinterpret_cast<uintptr_t>(world);
    const auto module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!callback||!setMatrix||!getVelocity||!getOmega||!setVelocity||!setOmega||!getBodyMatrix||!invalidateContacts)return false;

    struct BodyMove {void* wrapper=nullptr;void* raw=nullptr;Matrix pose;Vec3 velocity{},omega{};};
    HeldGraph moving;
    BodyMove bodies[std::size(moving.dynamic)]{};
    HandBodyState oldHands[2],newHands[2];
    bool moveHand[2]{};
    uintptr_t handWrappers[2]{};
    const auto addBody=[&](uintptr_t key) {
        for(unsigned i=0;i<moving.count;++i)if(moving.dynamic[i]==key)return true;
        if(moving.count>=std::size(bodies)||!worldContains(world,0x20,key))return false;
        auto* wrapper=reinterpret_cast<void*>(key);
        void* raw=field<void*>(wrapper,0x2b8);
        if(!raw||bodyData(raw)!=wrapper||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback)return false;
        float native[16]{},v[4]{},w[4]{};
        getBodyMatrix(raw,native);getVelocity(raw,v);getOmega(raw,w);
        Matrix pose;
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=native[c*4+r];
        if(!rigidifyNearRigid(pose))return false;
        pose=multiply(warp,pose);
        const Vec3 velocity=rotateVector(warp,{v[0],v[1],v[2]}),omega=rotateVector(warp,{w[0],w[1],w[2]});
        if(!rigidifyNearRigid(pose)||!finite(velocity)||!finite(omega))return false;
        bodies[moving.count]={wrapper,raw,pose,velocity,omega};
        moving.dynamic[moving.count++]=key;
        return true;
    };
    for(unsigned side=0;side<2;++side){
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        const auto& hold=gameplayHolds[side];
        if(!lease){if(hold.body)return false;continue;}
        if(lease->epoch!=epoch||lease->world!=worldKey||!lease->warmed||
           !handJoints[side].snapshot(oldHands[side])||!addBody(lease->body))return false;
        newHands[side]={multiply(warp,oldHands[side].pose),{},{}};
        moveHand[side]=true;
        handWrappers[side]=lease->body;
        if(!hold.body)continue;
        const auto* id=heldBodies.find(hold.body);
        if(!id||id->epoch!=epoch||id->world!=worldKey||hold.hand!=lease->id||
           hold.releasePending||heldScriptTargetLive(hold)||hold.fingerBalance||!liveGameplayOwner(hold))return false;
        HeldGraph owned;
        if(!captureNativeHeldGraph(world,reinterpret_cast<void*>(id->wrapper),reinterpret_cast<void*>(id->owner),owned)||
           owned.staticAnchors)return false;
        for(unsigned i=0;i<owned.count;++i){
            const auto* member=heldBodies.findWrapper(owned.dynamic[i]);
            if(!member||member->epoch!=epoch||member->world!=worldKey||member->owner!=id->owner||
               member->raw!=field<uintptr_t>(reinterpret_cast<void*>(member->wrapper),0x2b8)||
               !heldFlags.users(member->ticket,HeldGravity)||!addBody(owned.dynamic[i]))return false;
        }
    }
    if(!moving.count)return false;
    // Player_Teleport has already moved the character. Check the destination
    // of the same arrangement, including every member of each held assembly.
    // The original position and the intervening space are not swept.
    AssemblyQueryContext context;
    context.graph=&moving;context.nativePairPolicy=true;context.firstHit=true;
    for(unsigned i=0;i<moving.count;++i){
        const auto& move=bodies[i];
        context.frame=reinterpret_cast<uintptr_t>(move.wrapper);
        context.collideCharacter=field<uint8_t>(move.wrapper,0x222)!=0;
        auto contact=queryHeldAssemblyPart(world,field<void*>(move.wrapper,0x130),move.pose,move.wrapper,&context);
        if(contact.state!=ShapeQuery::Clear){
            static unsigned reports=0;
            if(log&&reports++<16)log("Authored player teleport grips declined: destination=%u body=%u",unsigned(contact.state),i);
            return false;
        }
    }
    for(unsigned side=0;side<2;++side)if(moveHand[side]&&!handJoints[side].relocateReleased(newHands[side])){
        if(side==1&&moveHand[0])handJoints[0].relocateReleased(oldHands[0]);
        return false;
    }
    const auto transformBody=reinterpret_cast<TransformCallback>(imageBase+bvr::retail::physics_transform_callback);
    for(unsigned i=0;i<moving.count;++i){
        const auto& move=bodies[i];
        if(moving.dynamic[i]==handWrappers[0]||moving.dynamic[i]==handWrappers[1])continue;
        float native[16]{};
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=move.pose.m[r*4+c];
        const float v[4]{move.velocity.x,move.velocity.y,move.velocity.z,0},w[4]{move.omega.x,move.omega.y,move.omega.z,0};
        setMatrix(move.raw,native);transformBody(move.raw,native,0);setVelocity(move.raw,v);setOmega(move.raw,w);
    }
    invalidateContacts(field<void*>(world,0x240));
    for(unsigned side=0;side<2;++side)if(moveHand[side]){
        auto& request=handRequests[side];
        request.target=multiply(warp,request.target);
        request.physical=newHands[side].pose;
        request.velocity=request.omega=request.trackedOmega={};request.trackedOmegaValid=false;
        targetHistory[side].reset();handIdle[side].reset();gestureMotion[side].reset();
        resetSurfaceGuard(side);contactVisual[side].reset();contactClearSteps[side]=0;recoveryHold[side]=0;handAsleep[side]=false;
        auto& hold=gameplayHolds[side];
        hold.route.reset();hold.servo.resetDerivative();hold.pointMotion.reset();
    }
    refreshHeldGunBonesAfterStep360(world);
    static unsigned reports=0;
    if(log&&reports++<16)log("Authored player teleport grips moved: epoch=%llu bodies=%u",
        static_cast<unsigned long long>(epoch),moving.count);
    return true;
}

bool readNativeHeldDrawnItem(uint64_t epoch,unsigned side,Matrix& item){
    if(side>1||physicsDepth||destructionDepth)return false;
    const auto& hold=gameplayHolds[side];const auto* id=hold.body?heldBodies.find(hold.body):nullptr;
    if(!id||hold.releasePending||hold.epoch!=epoch||id->epoch!=epoch||!liveGameplayOwner(hold))return false;
    item=field<Matrix>(reinterpret_cast<void*>(id->wrapper),0x48);   // HPL body matrix (row-major), the drawn pose
    return rigidifyNearRigid(item);
}
bool nativeHeldRenderCorrection(uint64_t epoch,unsigned side,Matrix& correction){return heldRenderAppliedCorrection(epoch,side,correction);}
// R37 U2 (rows 3, 12): public wrappers.
bool nativeHeldPassive(uint64_t epoch,unsigned side){return heldPassiveImpl(epoch,side);}
void setNativeTwoHandAimSupport(uint64_t epoch,const Matrix& pose){setTwoHandAimSupportImpl(epoch,pose);}
unsigned nativePumpDisplaySide(){return pumpDisplaySideImpl();}
// R37 U1: the held body's Newton (physics) pose, never shifted by a render (the
// frame script-time poses were computed in). Same validity as readNativeHeldDrawnItem.
bool readNativeHeldNewton(uint64_t epoch,unsigned side,Matrix& item){
    if(side>1||physicsDepth||destructionDepth||!getBodyMatrix)return false;
    const auto& hold=gameplayHolds[side];const auto* id=hold.body?heldBodies.find(hold.body):nullptr;
    if(!id||!id->raw||hold.releasePending||hold.epoch!=epoch||id->epoch!=epoch||!liveGameplayOwner(hold))return false;
    float m[16]{};getBodyMatrix(reinterpret_cast<void*>(id->raw),m);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)item.m[r*4+c]=m[c*4+r];
    return rigidifyNearRigid(item);
}
// R37 U1: the correction THIS render applied to `side`'s hold (drawn = correction x
// physics), identity when this render drew the physics pose or before the hold rendered.
// `applied` tells whether a shift was applied this render.
Matrix nativeHeldDrawnCorrection(uint64_t epoch,unsigned side,bool* applied){
    Matrix c=identity();const bool a=heldRenderAppliedCorrection(epoch,side,c);
    if(applied)*applied=a;return a?c:identity();
}
// R37 U1: the correction the LAST render applied (for script-time code, <= 50 ms), else identity.
Matrix nativeHeldLastCorrection(uint64_t epoch,unsigned side){
    Matrix c=identity();if(!heldRenderLastCorrection(epoch,side,c))c=identity();return c;
}
// R27 (user: "hand jitters ... while moving"): an EMPTY hand is a physical
// body chasing the previous render's controller pose (r27e: 13-33 mm behind in
// a swing, more while the player walks), and it moves only on a 60 Hz physics
// step while the headset renders faster. When nothing holds it back it may be
// drawn on the controller: no contact on the body, and its own shape free at
// the controller pose and along the way there (prefiltered query; the other
// hand and the player's own collider are not obstacles). A hand held back by
// the world keeps its physical display.
// R33 diagnostic (read by the bounded "Hand present jump" log): why the last call returned false.
int nativeHandFreeReason[2]{};

void clearFreeHandPropOverlap(uint64_t epoch,unsigned side,uint64_t ticket,uint64_t frame,const Matrix (&fingers)[19],Matrix& drawn){
    if(side>1 || physicsDepth || destructionDepth || !ticket || !scanBodies || !bodyCollision ||
       plainPropContacts.epoch!=epoch || bodyLeases.at(side)!=ticket || gameplayHolds[side].body)return;
    const auto* lease=bodyLeases.find(ticket);
    if(!lease || lease->epoch!=epoch || !lease->warmed || appliedFits[side]>=4 || !rigidMatrix(drawn))return;
    void* world=reinterpret_cast<void*>(lease->world);
    if(!nativeHandWorldReady(epoch,world))return;
    const int reason=nativeHandFreeReason[side];
    if(reason!=6 && reason!=7 && reason!=8 && reason!=30)return;
    void* rawWorld=field<void*>(world,0x240);
    const auto* peer=heldBodies.find(gameplayHolds[1-side].body);
    const auto& fit=metricHandFits[appliedFits[side]];
    Matrix joints[19];
    Vec3 points[38];
    float lo[4]={1e20f,1e20f,1e20f,0},hi[4]={-1e20f,-1e20f,-1e20f,0};
    const Matrix wrist=multiply(drawn,fit.wrist);
    for(unsigned i=0;i<19;++i){
        const auto& link=fit.fingers[i];
        joints[i]=multiply(link.parent<0?wrist:joints[link.parent],fingers[i]);
        points[i*2]=transform(joints[i],{});
        points[i*2+1]=transform(joints[i],link.tip);
        for(unsigned j=i*2;j<=i*2+1;++j){
            const auto p=points[j];
            lo[0]=std::min(lo[0],p.x);lo[1]=std::min(lo[1],p.y);lo[2]=std::min(lo[2],p.z);
            hi[0]=std::max(hi[0],p.x);hi[1]=std::max(hi[1],p.y);hi[2]=std::max(hi[2],p.z);
        }
    }
    ShapeQueryBodies nearby;scanBodies(rawWorld,lo,hi,ShapeQueryBodies::collect,&nearby);
    if(nearby.incomplete)return;
    static const auto info=procedure<void (*)(const void*,void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionGetInfo");
    if(!info)return;
    for(unsigned i=0;i<nearby.count;++i){
        const void* raw=nearby.bodies[i];
        void* wrapper=bodyData(raw);
        if(!wrapper || field<void*>(wrapper,0x128)!=world || field<const void*>(wrapper,0x2b8)!=raw)continue;
        const bool peerProp=peer && peer->wrapper==reinterpret_cast<uintptr_t>(wrapper);
        // A released hand can still intersect a large mess-hall chair as the
        // other hand carries it past. Keep both its physical hold and its pose.
        if(peerProp && !gameplayHolds[1-side].chairShiftActive)continue;
        if(!peerProp && !plainPropContacts.contains(epoch,copyEntityIdentity(static_cast<const unsigned char*>(wrapper)+0x30)))continue;
        const auto* collision=bodyCollision(raw);
        if(!collision)continue;
        alignas(16) unsigned char record[512]{};
        info(collision,record);
        const auto kind=field<int>(record,64);
        if(kind!=0 && kind!=5)continue;
        Matrix compound=identity();
        if(kind==5){
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)compound.m[r*4+c]=field<float>(record,(c*4+r)*4);
            if(!rigidMatrix(compound))continue;
        }
        const void* single=collision;
        const int count=kind==5?field<int>(record,80):1;
        const auto children=kind==5?field<const void* const*>(record,88):&single;
        if(!children || count<=0 || count>32)continue;
        PropContactBox boxes[32];unsigned used=0;
        for(int j=0;j<count;++j){
            if(!children[j])continue;
            info(children[j],record);
            if(field<int>(record,64)!=0)continue;
            Matrix child{};
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)child.m[r*4+c]=field<float>(record,(c*4+r)*4);
            const Vec3 half={field<float>(record,80)*.5f,field<float>(record,84)*.5f,field<float>(record,88)*.5f};
            if(rigidMatrix(child) && finite(half) && half.x>0 && half.y>0 && half.z>0)
                boxes[used++]={inverseRigid(multiply(compound,child)),half};
        }
        if(!used)continue;
        Matrix prop=field<Matrix>(wrapper,0x48);
        for(unsigned c=0;c<3;++c){
            Vec3 axis{prop.m[c],prop.m[4+c],prop.m[8+c]};
            if(!unit(axis))return;
            prop.m[c]=axis.x;prop.m[4+c]=axis.y;prop.m[8+c]=axis.z;
        }
        if(!rigidMatrix(prop))continue;
        const Matrix inverse=inverseRigid(prop);
        Vec3 local[38];for(unsigned j=0;j<38;++j)local[j]=transform(inverse,points[j]);
        Vec3 shift{};
        if(peerProp){
            auto& owner=gameplayHolds[1-side];
            LARGE_INTEGER start{};
            const bool measure=log && privatePhysicalRoundSourceFrame();
            if(measure)QueryPerformanceCounter(&start);
            Vec3 skin[2048];unsigned vertices=0;
            if(!skinHandSurface(appliedFits[side],fingers,skin,vertices))continue;
            const Matrix inProp=multiply(inverse,drawn);
            for(unsigned j=0;j<vertices;++j)skin[j]=transform(inProp,skin[j]);
            const Vec3 wristOrigin=transform(wrist,{});
            float reachSquared=0.f;
            for(const Vec3 point:points){
                const Vec3 reach=subtract(point,wristOrigin);
                reachSquared=std::max(reachSquared,dot(reach,reach));
            }
            const bool consecutive=owner.freeHandChairTicket==ticket && frame>=owner.freeHandChairFrame &&
                frame-owner.freeHandChairFrame<=1;
            shift=clearChairHand(skin,vertices,boxes,used,reachSquared,consecutive?owner.freeHandChairOffset:Vec3{});
            owner.freeHandChairOffset=shift;owner.freeHandChairFrame=frame;owner.freeHandChairTicket=ticket;
            if(measure){
                LARGE_INTEGER now{},frequency{};QueryPerformanceCounter(&now);QueryPerformanceFrequency(&frequency);
                static double total=0.,peak=0.;static unsigned samples=0;
                const double us=1e6*double(now.QuadPart-start.QuadPart)/double(frequency.QuadPart);
                total+=us;peak=std::max(peak,us);
                if(++samples==1 || samples%128==0)
                    log("Chair free-hand clearance: samples=%u meanUsec=%.1f maxUsec=%.1f",samples,total/samples,peak);
            }
        }else shift=freeHandBoxClearance(local,38,boxes,used);
        if(dot(shift,shift)==0.f)continue;
        const Vec3 delta=subtract(transform(prop,shift),transform(prop,{}));
        drawn.m[3]+=delta.x;drawn.m[7]+=delta.y;drawn.m[11]+=delta.z;
        if(privatePhysicalRoundSourceFrame()){
            static unsigned samples=0;
            if(samples++<32)log("Ordinary prop finger clearance: side=%u boxes=%u distanceMm=%.2f",side,used,1000.f*std::sqrt(dot(shift,shift)));
        }
        return;
    }
}
// R37 U6 (L7): read-only cost counters (native_physics.h readNativeFreeSweepStat).
struct FreeSweepStats {uint64_t calls=0,cached=0,pairs=0,poses=0,scanned=0;double ms=0,maxMs=0;} freeSweepStats[2];
float readNativeFreeSweepStat(unsigned side,unsigned field){
    if(side>1)return -1.f;const auto& s=freeSweepStats[side];
    switch(field){case 0:return float(s.calls);case 1:return float(s.ms);case 2:return float(s.maxMs);case 3:return float(s.pairs);
        case 4:return float(s.poses);case 5:return float(s.cached);case 6:return float(s.scanned);default:return -1.f;}
}
void resetNativeFreeSweepStats(){freeSweepStats[0]={};freeSweepStats[1]={};}
// A rapid empty-hand movement may outrun the servo in genuinely open space.
// A sphere around the live collision shape encloses every intermediate wrist
// rotation. Its swept box is conservative and requires no convex pair tests.
static bool emptyHandSweepClear(void* world,void* body,const Matrix& physical,const Matrix& tracked){
    if(!world||!body||!bounds||!bodyCount||!scanBodies||!bodyData)return false;
    auto* rawWorld=field<void*>(world,0x240);
    auto* shape=field<void*>(body,0x130);
    auto* collision=shape?field<void*>(shape,0x118):nullptr;
    if(!rawWorld||!collision||field<void*>(shape,0x68)!=world)return false;
    alignas(16) float unitMatrix[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    alignas(16) float lo[4]{},hi[4]{};
    bounds(collision,unitMatrix,lo,hi);
    float radiusSquared=0;
    for(unsigned k=0;k<3;++k){
        if(!std::isfinite(lo[k])||!std::isfinite(hi[k])||lo[k]>hi[k])return false;
        const float extent=std::max(std::fabs(lo[k]),std::fabs(hi[k]));
        radiusSquared+=extent*extent;
    }
    const float radius=std::sqrt(radiusSquared)+.002f;
    for(unsigned k=0;k<3;++k){
        const float a=physical.m[3+4*k],b=tracked.m[3+4*k];
        lo[k]=std::min(a,b)-radius;hi[k]=std::max(a,b)+radius;
    }
    const int count=bodyCount(rawWorld);
    if(count<0)return false;
    CurrentBodyScan218 scan(static_cast<unsigned>(count));
    scanBodies(rawWorld,lo,hi,CurrentBodyScan218::collect,&scan);
    if(scan.incomplete||bodyCount(rawWorld)!=count)return false;
    AssemblyQueryContext context;context.own=reinterpret_cast<uintptr_t>(body);
    context.nativePairPolicy=true;context.collideCharacter=false;
    for(unsigned i=0;i<scan.count;++i){
        void* candidate=bodyData(scan.bodies[i]);
        if(!candidate||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(candidate))||
           field<void*>(candidate,0x128)!=world||field<void*>(candidate,0x2b8)!=scan.bodies[i])return false;
        if(!field<uint8_t>(candidate,0xdc)||!field<uint8_t>(candidate,0x2b0)||
           field<int>(candidate,0x230)<0||!field<uint32_t>(candidate,0x218))continue;
        if(classifyAssemblyObstacle(&context,candidate)!=HeldObstacle::Ignore)return false;
    }
    return true;
}
// R87 diagnostic (tr-stallrollback on 1790, runtime 45788: before the press the free right hand was
// drawn 94 mm from its physical body for 274 frames, 36 hand solver rollbacks, free-hand anchor
// physicalLagMm 161-543 at weight 1). Called by native_hands.cpp once per stuck episode (physical
// lag > 100 mm for > 250 ms): the hand's state and every body it touches, named by value only
// (Newton raw/HPL wrapper addresses, entity tID words, mass, live-world membership). Bounded.
void reportFreeHandStuck(uint64_t epoch,unsigned side,uint64_t hand,float lagMm,uint64_t stuckMs){
    // R88u (headset log 11320: the session-wide budget of 32 ran out at 15:50 of an 82-minute run, so every later
    // stuck episode was unlogged): 8 reports per map (lifecycle epoch), at least 5 s apart.
    static unsigned reports=0;static uint64_t reportEpoch=0,lastReport=0;
    if(side>1||!log||physicsDepth||destructionDepth)return;
    if(epoch!=reportEpoch){reportEpoch=epoch;reports=0;lastReport=0;}
    const auto now=GetTickCount64();
    if(reports>=8||(lastReport&&now-lastReport<5000))return;
    const auto* lease=bodyLeases.find(hand);
    if(!lease||lease->epoch!=epoch||!lease->body)return;
    ++reports;lastReport=now;
    void* wrapper=reinterpret_cast<void*>(lease->body);void* world=reinterpret_cast<void*>(lease->world);
    log("Free hand stuck: side=%u hand=%llu lagMm=%.1f stuckMs=%llu reason=%d rollbacks=%u contact=%d recoveryHold=%u active=%d warmed=%d targetAgeMs=%lld held=%d",
        side,static_cast<unsigned long long>(hand),lagMm,static_cast<unsigned long long>(stuckMs),nativeHandFreeReason[side],
        handSolverRollbacks[side],int(handJoints[side].hasContact()),unsigned(recoveryHold[side]),int(field<uint8_t>(wrapper,0xdc)),
        int(lease->warmed),targetTicks[side]&&now>=targetTicks[side]?static_cast<long long>(now-targetTicks[side]):-1LL,
        int(gameplayHolds[side].body!=0));
    static const auto massMatrix=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
    unsigned listed=0;
    handJoints[side].visitContacts([&](const void* raw,int points){
        if(listed>=6)return;++listed;
        void* other=bodyData(raw);
        const bool live=other&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(other))&&field<void*>(other,0x2b8)==raw;
        float mass=-1,ix=0,iy=0,iz=0;if(massMatrix)massMatrix(raw,&mass,&ix,&iy,&iz);
        EntityIdentity id{{UINT32_MAX,UINT32_MAX,UINT32_MAX}};void* owner=nullptr;
        if(live){
            id=copyEntityIdentity(static_cast<unsigned char*>(other)+0x30);
            owner=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(other);
        }
        const auto& peer=gameplayHolds[1-side];
        log("Free hand stuck contact: side=%u raw=%p body=%p live=%d points=%d mass=%g player=%d character=%d owner=%p id=%08x/%08x/%08x otherHandHolds=%d",
            side,raw,other,int(live),points,mass,int(live&&playerBodies.contains(reinterpret_cast<uintptr_t>(other))),
            live?int(field<uint8_t>(other,0x221)):-1,owner,id.words[0],id.words[1],id.words[2],
            int(live&&peer.body&&peer.semantic.owner==reinterpret_cast<uintptr_t>(owner)));
    });
    if(!listed)log("Free hand stuck contact: side=%u none (reason %d is not a manifold)",side,nativeHandFreeReason[side]);
}
bool nativeHandFreeAtPose(uint64_t epoch,unsigned side,uint64_t hand,const Matrix& physical,const Matrix& tracked,
                          bool carriedTool,const EntityIdentity* supportRevolver,bool holdingFlarePlug,bool unoccupiedHand){
    if(side<2)nativeHandFreeReason[side]=1;
    if(side>1||!epoch||!hand||physicsDepth||destructionDepth||!getBodyMatrix)return false;
    const auto* lease=bodyLeases.find(hand);
    nativeHandFreeReason[side]=!lease||lease->epoch!=epoch?2:!lease->warmed?3:bodyLeases.at(side)!=hand?4:gameplayHolds[side].body?5:0;
    if(nativeHandFreeReason[side])return false;
    // r27j (wrench history): a hand pressed on the grating had contact on some
    // steps and none on others, so the display flipped between the physical
    // hand and the controller 26-50 cm away, and the script-drawn wrench with
    // it. A hand counts as free only after 250 ms without any contact.
    static uint64_t lastContact[2]{};static uint64_t contactHand[2]{};
    const auto now=GetTickCount64();
    if(!contactHand[side]){contactHand[side]=hand;lastContact[side]=now;}   // R29: a replaced body does not restart the dwell
    // R35 (user on 1395: the carried key and other items "lag/trail behind my hand"): a hand
    // carrying a script-placed tool (key, fuel can, lighter...) is not held back by a touch: the
    // item is not a physics hold. Its anchor ignores contact and the dwell; the static-world
    // sweep below still keeps it out of walls and tables.
    // R36 (1404 log: the carried wrench fell back to the trailing physical hand on 5-20% of
    // frames with reason 7): recoveryHold is the 4-step contact hold, set by any contact, and it
    // was tested BEFORE the R35 carried-tool exception, so a touch still dropped the anchor.
    if(supportRevolver){
        // Presentation only. Resting on this gun or its grip hand is part of
        // the intended pose. Every other contact and the static sweep still block it.
        const auto& peer=gameplayHolds[1-side];
        if(!peer.body||peer.releasePending||peer.epoch!=epoch||peer.world!=lease->world||
           peer.semantic.entityID!=*supportRevolver||!peer.semantic.owner)return false;
        const auto* peerHand=bodyLeases.find(peer.hand);
        bool blocked=false;
        handJoints[side].visitContacts([&](const void* raw,int){
            if(blocked)return;
            void* wrapper=bodyData(raw);
            if(peerHand&&reinterpret_cast<uintptr_t>(wrapper)==peerHand->body)return;
            blocked=!wrapper||reinterpret_cast<uintptr_t>(
                reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(wrapper))!=peer.semantic.owner;
        });
        if(blocked){nativeHandFreeReason[side]=6;return false;}
    }else if(!carriedTool){
        if(recoveryHold[side]){lastContact[side]=now;nativeHandFreeReason[side]=7;return false;}
        if(handJoints[side].hasContact()){lastContact[side]=now;nativeHandFreeReason[side]=6;return false;}
        if(now-lastContact[side]<250){nativeHandFreeReason[side]=8;return false;}
    }
    nativeHandFreeReason[side]=9;
    // r27l (wrench history, still failing with the dwell): there the physical
    // hand stays 26-38 cm from the commanded controller with no contact
    // reported, and anchoring it inside the 30 cm item limit made the
    // displayed tool jump between the two. A hand that far from its
    // controller is being held back or is in the compliant control law, not
    // lagging: servo lag is centimetres (r27e: 13-33 mm in a swing). An empty
    // or tool hand is anchored only within the bounded correction envelope.
    // The revolver preview has already excluded every contact except its own
    // accepted gun and primary hand. Keep testing its static sweep even if
    // touching those permitted bodies selected the compliant servo law.
    if(!supportRevolver&&handModes[side]==HandServoMode::PhysicalControl)return false;
    Matrix correction;float distance=0;
    // R36 (1404 headset log: carried tools 20-70 mm behind while moving): a carried tool may be
    // anchored up to 25 cm (r27l's held-back wrench hand was 26-38 cm away and stays refused).
    // The nearby open revolver hand can trail its controller by over 12 cm in
    // a sprint. The support pose still uses the tighter controller proximity
    // radius, but its independently checked path from physics uses the tool
    // presentation range. It still runs the static sweep below.
    // The detached cord is drawn on the pinch. At a quick walk its free body
    // can trail by 16 cm. Keep the full contact, dwell, and swept-world checks.
    const bool wideEmptySweep=unoccupiedHand && handModes[side]==HandServoMode::Free;
    const float maxCorrection=wideEmptySweep?.50f:((carriedTool||supportRevolver||holdingFlarePlug)?.25f:.12f);
    // Authored proximity support can rotate an open hand into its pose.
    // Check the short rotation arc along with the translation before drawing it.
    const float maxTurn=supportRevolver?3.2f:1.2f;
    const auto verdict=heldRenderCorrectionVerdict(physical,tracked,HeldRenderLimits{maxCorrection,maxTurn,.0002f},correction,&distance);
    if(verdict==HeldRenderVerdict::Aligned){nativeHandFreeReason[side]=0;return true;}
    nativeHandFreeReason[side]=10+int(verdict);
    if(verdict!=HeldRenderVerdict::Apply)return false;
    const bool longHandPath=wideEmptySweep && distance>.12f;
    if(longHandPath && emptyHandSweepClear(reinterpret_cast<void*>(lease->world),reinterpret_cast<void*>(lease->body),physical,tracked)){
        nativeHandFreeReason[side]=0;
        return true;
    }
    // A room-sized mesh can overlap the broadphase anywhere inside a room.
    // Resolve an inconclusive broadphase with the actual hand and world shapes.
    // R36 (user: carried items "don't properly anchor nor follow my hand nor body movements"; 1404
    // log: the bandage tin anchored on 0-22 of ~200 frames, reason 30 = the static sweep; the
    // R36 diagnostic: the table under the hand): a hand carrying a tool is drawn on its controller
    // unless it is really pressed against something: in contact AND more than 3 cm short of the
    // controller (then it stays where it stopped: no hand or item inside a wall or table).
    if(carriedTool){
        const bool pressed=(handJoints[side].hasContact()||recoveryHold[side])&&distance>.03f;
        nativeHandFreeReason[side]=pressed?31:0;
        return !pressed;
    }
    void* body=reinterpret_cast<void*>(lease->body);void* shape=field<void*>(body,0x130);
    void* world=reinterpret_cast<void*>(lease->world);
    if(!shape||!world)return false;
    // R33 (pump regrab; 1386-1393 timings): this query collided the hand with the shotgun's
    // multi-hull compound, 5-61 ms per render near a gun, which collapsed the frame rate,
    // left >100 ms between grip samples and so dropped grip presses (HandGripEdge resets a
    // stale edge). Only static bodies are tested now (staticOnly): a hand meeting a dynamic
    // body gets real contacts within a step and the anchor then lets it go. Measured: no
    // query above 1 ms on the test range (was up to 61 ms); a 5-box palm proxy was tried
    // and was not needed.
    AssemblyQueryContext context;context.own=lease->body;context.nativePairPolicy=true;context.collideCharacter=false;context.staticOnly=!longHandPath;
    if(const auto* other=bodyLeases.find(bodyLeases.at(1-side)))context.other=other->body;
    // R37 U6 (L7: 3-6 ms per query beside a table in the 1421 headset log): only clear/blocked is
    // read here, so the query stops at the first solid hit and tests last time's blocker first.
    static const void* lastBlocker[2]{};static uint64_t lastBlockerHand[2]{};
    if(lastBlockerHand[side]!=hand){lastBlocker[side]=nullptr;lastBlockerHand[side]=hand;}
    context.firstHit=true;context.preferRaw=lastBlocker[side];
    // R35 (1395 log: this query still cost 3.4-4.1 ms per hand per render at the bandage
    // table): the physical pose moves once per 60 Hz step. A result is reused while
    // neither the physical nor the tracked pose has moved 5 mm since it was computed
    // (within 25 ms), so a 90-120 Hz render reuses most results within a step.
    struct SweepCache{uint64_t hand=0,tick=0;Matrix physical{},tracked{};bool clear=false;};
    static SweepCache caches[2][2];
    auto& cached=caches[side][supportRevolver?1:0];
    // R88l (finding 6): the 25 ms reuse window on the QPC clock (a GetTickCount64 window was 15.6-31.3 ms);
    // the cache's tick is written only below, from this same stamp.
    const uint64_t sweepNow=bvrMonotonicMs();
    {const auto& c=cached;
     const Vec3 dp=subtract(heldPosition(physical),heldPosition(c.physical));
     const Vec3 dt=subtract(heldPosition(tracked),heldPosition(c.tracked));
     if(!longHandPath&&c.hand==hand&&sweepNow>=c.tick&&sweepNow-c.tick<=25&&dot(dp,dp)<.005f*.005f&&dot(dt,dt)<.005f*.005f&&
        (!supportRevolver||(heldLength(heldRotationVector(physical,c.physical))<.03f&&
                           heldLength(heldRotationVector(tracked,c.tracked))<.03f))){
         ++freeSweepStats[side].cached;
         nativeHandFreeReason[side]=c.clear?0:30;return c.clear;}}
    const float turn=(supportRevolver||longHandPath)?heldLength(heldRotationVector(physical,tracked)):0.f;
    const unsigned sweep=longHandPath?std::max(heldRenderSweepSteps(distance,turn),unsigned(std::ceil(distance/.04f))-1):heldRenderSweepSteps(distance,turn);
    // R33 DIAGNOSTIC (1386: this sweep cost 6-61 ms per render): queries, pairs and time.
    LARGE_INTEGER q0,q1,qf;QueryPerformanceCounter(&q0);unsigned pairs=0,poses=0,scanned=0;bool clear=true;
    for(unsigned k=1;k<=sweep+1;++k){
        const Matrix pose=k>sweep?tracked:blendRigid(physical,tracked,float(k)/float(sweep+1));
        if(!rigidMatrix(pose)){clear=false;break;}
        const auto contact=queryHeldAssemblyPart(world,shape,pose,body,&context,&pairs);
        ++poses;scanned+=assemblyLastScan;
        if(contact.state!=ShapeQuery::Clear){
            clear=false;
            lastBlocker[side]=contact.count&&contact.bodies[0]?field<void*>(contact.bodies[0],0x2b8):nullptr;
            // R36 DIAGNOSTIC (1404 log and health histories: a carried bandage tin / cloth end
            // anchored on 0-22 of ~200 frames, reason 30, while the hand was in open air): what
            // static body blocks the hand. Bounded; identity compared only, the body's own
            // matrix, mass and bounds read in this synchronous query.
            static unsigned reports=0;
            if(log&&reports<48&&contact.count){
                ++reports;void* b=contact.bodies[0];void* raw=b?field<void*>(b,0x2b8):nullptr;
                float mass=-1,ix=0,iy=0,iz=0,lo[4]{},hi[4]{};const Matrix other=b?field<Matrix>(b,0x48):identity();
                if(raw&&newtonMass248)newtonMass248(raw,&mass,&ix,&iy,&iz);
                if(void* os=b?field<void*>(b,0x130):nullptr){void* oc=field<void*>(os,0x118);float mm[16]{};
                    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)mm[r*4+c]=other.m[c*4+r];
                    if(oc&&bounds)bounds(oc,mm,lo,hi);}
                const Vec3 rel=subtract(heldPosition(other),heldPosition(tracked));
                log("Free hand blocked: side=%u carried=%d step=%u/%u state=%u bodies=%u owner=%p mass=%g collide=%u character=%u relToHand=(%.3f,%.3f,%.3f) size=(%.3f,%.3f,%.3f) shapeType=%d",
                    side,int(carriedTool),k,sweep+1,unsigned(contact.state),contact.count,
                    b?reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(b):nullptr,mass,b?unsigned(field<uint8_t>(b,0x2b0)):9u,
                    b?unsigned(field<uint8_t>(b,0x221)):9u,rel.x,rel.y,rel.z,hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2],
                    b&&field<void*>(b,0x130)?field<int>(field<void*>(b,0x130),0x1c):-1);
            }
            break;
        }
    }
    QueryPerformanceCounter(&q1);QueryPerformanceFrequency(&qf);
    {const double ms=(q1.QuadPart-q0.QuadPart)*1000.0/double(qf.QuadPart);
     // Bounded summary: per hand, once a second while the query runs (count, mean, max, pairs at max).
     struct Cost{uint64_t since=0;unsigned n=0,maxPairs=0,reports=0;double sum=0,max=0;};static Cost costs[2];auto& c=costs[side];
     const auto now=GetTickCount64();if(!c.since)c.since=now;
     ++c.n;c.sum+=ms;if(ms>c.max){c.max=ms;c.maxPairs=pairs;}
     {auto& s=freeSweepStats[side];++s.calls;s.ms+=ms;if(ms>s.maxMs)s.maxMs=ms;s.pairs+=pairs;s.poses+=poses;s.scanned+=scanned;}
     if(now-c.since>=1000){
         if(log&&c.reports<120&&c.max>1.0){++c.reports;log("Free hand sweep cost: side=%u queries=%u meanMs=%.2f maxMs=%.2f pairsAtMax=%u",side,c.n,c.sum/c.n,c.max,c.maxPairs);}
         const unsigned r=c.reports;c=Cost{};c.reports=r;c.since=now;
     }}
    cached={longHandPath?0:hand,sweepNow,physical,tracked,clear};   // R88l (finding 6): QPC ms stamp
    if(!clear){nativeHandFreeReason[side]=30;return false;}
    nativeHandFreeReason[side]=0;
    return true;
}
// R37 U6 (L7) private matched before/after: the free-hand static query of nativeHandFreeAtPose for
// this hand's live shape at `pose`, `repeats` times, mode 0 = the 1446 query (every candidate,
// scan order), mode 1 = the current one (first solid hit, last blocker first). Read-only.
bool benchNativeFreeSweep(uint64_t epoch,unsigned side,const Matrix& pose,unsigned repeats,unsigned mode,float& ms,unsigned& hits,unsigned& pairs){
    ms=-1;hits=0;pairs=0;
    if(side>1||!epoch||physicsDepth||destructionDepth||!rigidMatrix(pose)||!repeats||repeats>1000||mode>1)return false;
    const auto* lease=bodyLeases.find(bodyLeases.at(side));
    if(!lease||lease->epoch!=epoch||!lease->warmed)return false;
    void* body=reinterpret_cast<void*>(lease->body);void* shape=field<void*>(body,0x130);void* world=reinterpret_cast<void*>(lease->world);
    if(!shape||!world)return false;
    AssemblyQueryContext context;context.own=lease->body;context.nativePairPolicy=true;context.collideCharacter=false;context.staticOnly=true;
    if(const auto* other=bodyLeases.find(bodyLeases.at(1-side)))context.other=other->body;
    static const void* blocker[2]{};
    context.firstHit=mode==1;
    LARGE_INTEGER q0,q1,qf;QueryPerformanceCounter(&q0);
    for(unsigned r=0;r<repeats;++r){
        context.preferRaw=mode==1?blocker[side]:nullptr;
        const auto contact=queryHeldAssemblyPart(world,shape,pose,body,&context,&pairs);
        if(contact.state!=ShapeQuery::Clear){++hits;if(mode==1)blocker[side]=contact.count&&contact.bodies[0]?field<void*>(contact.bodies[0],0x2b8):nullptr;}
    }
    QueryPerformanceCounter(&q1);QueryPerformanceFrequency(&qf);
    ms=float((q1.QuadPart-q0.QuadPart)*1000.0/double(qf.QuadPart)/repeats);
    return true;
}
unsigned nativeHeldRenderFirstSide(uint64_t epoch){const unsigned p=heldRenderPrimary(epoch);return p<2?p:0u;}
bool readNativeHandPressIdentity(uint64_t ticket,NativeHandPressIdentity& out,bool sourceDiagnostic) {
    out={};
    auto reject=[&](const char* reason,unsigned side=2){
        if(sourceDiagnostic&&privatePhysicalRoundSourceFrame()){
            static unsigned reports954=0;
            if(reports954++<24){
                const auto edge=side<2?gripEdges[side].observe():HandGripEdge::Observation{};
                const auto now=GetTickCount64();
                log("Private source identity954: reason=%s hand=%llu side=%u step=%llu successful=%llu tracked=%d retained=%d edgeBody=%llu generation=%llu press=%lld consumed=%lld pressed=%d age=%llu",
                    reason,static_cast<unsigned long long>(ticket),side,
                    static_cast<unsigned long long>(side<2?handPhysicsSteps[side]:0),
                    static_cast<unsigned long long>(side<2?successfulHandSteps[side]:0),
                    side<2&&handRequests[side].tracked,side<2&&handRequests[side].retainedSafe,
                    static_cast<unsigned long long>(edge.body),static_cast<unsigned long long>(edge.generation),
                    static_cast<long long>(edge.press),static_cast<long long>(edge.consumed),edge.pressed,
                    static_cast<unsigned long long>(now>=edge.sampleTime?now-edge.sampleTime:UINT64_MAX));
            }
        }
        return false;
    };
    if(physicsDepth||destructionDepth)return reject("physics-or-destruction");
    const auto* lease=bodyLeases.find(ticket);
    unsigned diagnosticSide=2;
    if(sourceDiagnostic&&privatePhysicalRoundSourceFrame())
        for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket)diagnosticSide=side;
    if(!lease)return reject("lease",diagnosticSide);
    if(!lease->warmed)return reject("warmup",diagnosticSide);
    if(!nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return reject("world",diagnosticSide);
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket&&handRequests[side].tracked&&!handRequests[side].retainedSafe){
        uint64_t generation=0;int64_t press=0;
        const auto step=nativeHandPhysicsStep(ticket);
        if(!step)return reject("completed-step",side);
        if(!gripEdges[side].heldIdentity(ticket,GetTickCount64(),generation,press))return reject("continuous-press",side);
        out={lease->epoch,lease->world,ticket,step,generation,press,gripEdges[side].completedInput(ticket,step,GetTickCount64()),
             gripEdges[side].consumed(ticket,generation,press,GetTickCount64())};return true;
    }
    return reject("tracking-or-retained",diagnosticSide);
}
InventoryPoseCommit stageNativeInventoryPose(InventoryPoseGrant& source,uint64_t token,uint64_t& ticket,unsigned fit) {
    if(!token||source.token()!=token)return InventoryPoseCommit::Invalid;
    const auto now=GetTickCount64();
    if(!source.tick(now))return InventoryPoseCommit::Invalid;
    const auto* state=scriptLifecycle();
    const auto identity=source.source();const unsigned side=identity.side;
    const auto* lease=bodyLeases.find(ticket);
    auto reject=[&](const char* reason){
        if(privatePhysicalRoundSourceFrame())log("Native production source stage rejected: reason=%s phase=%u hand=%llu sourceHand=%llu step=%llu",
            reason,static_cast<unsigned>(source.phase()),static_cast<unsigned long long>(ticket),
            static_cast<unsigned long long>(source.hand()),static_cast<unsigned long long>(nativeHandPhysicsStep(ticket)));
        source.cancel();return InventoryPoseCommit::Invalid;
    };
    if(physicsDepth||destructionDepth||fit>=4||side!=fit%2||source.hand()!=ticket||
       !lease||bodyLeases.at(side)!=ticket||lease->epoch!=identity.physical.epoch||
       lease->world!=identity.physical.world||!state||state->epoch!=lease->epoch||
       !bvr_world_interaction_enabled(state)||!nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world))||
       !handRequests[side].tracked||handRequests[side].retainedSafe||
       gameplayHolds[side].body||heldGrips.at(side))return reject("lease-state-or-owner");
    Matrix fingers[19];
    if(!toolHandPose(side,static_cast<HandTool>(source.binding().tool),fingers))return reject("authored-pose");
    if(source.phase()==InventoryPosePhase::Replacing||source.phase()==InventoryPosePhase::Ready) {
        if(appliedFits[side]!=fit||std::memcmp(appliedLocal[side],fingers,sizeof(fingers)))return reject("replacement-pose");
        if(!lease->warmed)return InventoryPoseCommit::Waiting;
        if(source.phase()==InventoryPosePhase::Replacing&&!source.warmed(token,ticket,now))return reject("warm-acknowledgement");
        return InventoryPoseCommit::Ready;
    }
    if(!lease->warmed)return InventoryPoseCommit::Waiting;
    if(grabIntent.busy()||grabOwnerPreparation.reservation)return InventoryPoseCommit::Blocked;
    if(source.phase()==InventoryPosePhase::Bound) {
        NativeHandPressIdentity press;
        if(!readNativeHandPressIdentity(ticket,press))return reject("original-press-read");
        const auto check=source.sourceCheck(token,press,now);
        if(privatePhysicalRoundSourceFrame())log("Native production source press check: result=%u press=%lld original=%lld processed=%lld consumed=%d",
            static_cast<unsigned>(check),static_cast<long long>(press.press),static_cast<long long>(identity.physical.press),
            static_cast<long long>(press.processedPrediction),press.consumed);
        if(check==InventorySourceCheck::Waiting)return InventoryPoseCommit::Waiting;
        if(check!=InventorySourceCheck::Claimable)return reject("source-press-check");
        if(!gripEdges[side].claimProcessedSource(ticket,press.inputGeneration,press.press,now))return reject("processed-press-claim");
        // Re-read after the exact native input claim. No callback or physics
        // change occurs between these two owner-thread value observations.
        if(!readNativeHandPressIdentity(ticket,press)||!source.claimed(token,press,now))return reject("claim-acknowledgement");
    }
    if(source.phase()!=InventoryPosePhase::Claimed)return reject("phase");
    const auto old=ticket;const auto clearSteps=contactClearSteps[side];
    const bool contact=privatePhysicalRoundSourceFrame()&&handJoints[side].hasContact(),sleep=handAsleep[side];
    const auto result=rebuildNativeHandPose(ticket,fit,fingers);
    if(privatePhysicalRoundSourceFrame())log("Native production source rebuild: result=%u clearSteps=%u contact=%d autoSleepParked=%d old=%llu next=%llu",
        static_cast<unsigned>(result),clearSteps,contact,sleep,static_cast<unsigned long long>(old),static_cast<unsigned long long>(ticket));
    if(result==HandPoseCommit::Deferred)return InventoryPoseCommit::Blocked;
    if(result==HandPoseCommit::Lost)return reject("replacement-lost");
    if(!source.replaced(token,old,ticket,result==HandPoseCommit::Staged,GetTickCount64()))return reject("replacement-acknowledgement");
    gripEdges[side].reset();inventoryGripEdges[side].reset();
    return result==HandPoseCommit::Staged?InventoryPoseCommit::Staged:InventoryPoseCommit::Restored;
}
bool adoptNativeInventoryPose(InventoryPoseGrant& source,uint64_t token,const InventoryPoseBinding& binding,uint64_t ticket) {
    if(!token||source.token()!=token)return false;
    const auto now=GetTickCount64();
    if(!source.tick(now)||source.phase()!=InventoryPosePhase::Ready)return false;
    const auto identity=source.source();const unsigned side=identity.side;
    const auto prediction=source.prediction();const auto squeeze=source.squeeze();
    const auto* lease=bodyLeases.find(ticket);const auto* state=scriptLifecycle();
    if(physicsDepth||destructionDepth||side>=2||source.hand()!=ticket||!lease||!lease->warmed||
       lease->epoch!=identity.physical.epoch||lease->world!=identity.physical.world||bodyLeases.at(side)!=ticket||
       !state||state->epoch!=lease->epoch||!bvr_world_interaction_enabled(state)||
       !nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world))||
       !handRequests[side].tracked||handRequests[side].retainedSafe||
       gameplayHolds[side].body||heldGrips.at(side)||grabIntent.busy()||grabOwnerPreparation.reservation)return false;
    const auto step=nativeHandPhysicsStep(ticket);
    if(!step||!source.consume(token,binding,ticket,now))return false;
    const bool adopted=inventoryGripEdges[side].adopt(ticket,identity.physical.inputGeneration,identity.physical.press,
                                         prediction,now,step,squeeze);
    if(privatePhysicalRoundSourceFrame())log("Native production source continuity: accepted=%d hand=%llu step=%llu press=%lld prediction=%lld",
        adopted,static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(step),
        static_cast<long long>(identity.physical.press),static_cast<long long>(prediction));
    return adopted;
}
uint64_t beginNativeGrabIntent(uint64_t ticket,uint64_t step,uint64_t revision,unsigned index,void* interactionBody) {
    const auto* state=scriptLifecycle();if(!state)return 0;
    // Even an invalid nested attempt aborts the outer acquisition. There is
    // never a second body substituted beneath a native interaction callback.
    if(grabIntent.busy()){grabIntent.cancel();return 0;}
    const auto scope=scriptExecutionScope();if(!scope)return 0;
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!state||!bvr_world_interaction_enabled(state)||state->epoch!=lease->epoch||
       bvr_hands_suspended(state)||!interactionBody)return 0;
    const auto press=readNativeHandGripEdge(ticket,step);if(!press)return 0;
    const unsigned side=bodyLeases.at(0)==ticket?0:1;
    if(bodyLeases.at(side)!=ticket)return 0;
    const auto inputEpoch=gripEdges[side].inputGeneration(ticket,step,press,GetTickCount64());
    if(!inputEpoch)return 0;
    Vec3 point;void* contact=readNativeHandTouch(ticket,step,revision,index,&point);if(!contact)return 0;
    void* world=reinterpret_cast<void*>(lease->world);
    auto inspect=[&](void* body,uintptr_t& raw,uintptr_t& owner) {
        if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))return false;
        if(field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(body,0x128)!=world||
           field<void*>(body,0x2c0)!=field<void*>(world,0x240))return false;
        raw=field<uintptr_t>(body,0x2b8);
        if(!raw||bodyData(reinterpret_cast<void*>(raw))!=body)return false;
        owner=reinterpret_cast<uintptr_t>(reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(body));
        return owner!=0&&!field<uint8_t>(reinterpret_cast<void*>(owner),0x610)&&
            field<uint8_t>(reinterpret_cast<void*>(owner),0x3c9);
    };
    uintptr_t contactRaw=0,owner=0,interactionRaw=0,interactionOwner=0;
    if(!inspect(contact,contactRaw,owner)||!inspect(interactionBody,interactionRaw,interactionOwner)||owner!=interactionOwner)return 0;
    GrabIntentIdentity nomination{lease->epoch,ticket,step,revision,inputEpoch,scope,press,lease->world,
        reinterpret_cast<uintptr_t>(contact),contactRaw,reinterpret_cast<uintptr_t>(interactionBody),interactionRaw,owner,point};
    nomination.ownerID=copyEntityIdentity(reinterpret_cast<const unsigned char*>(owner)+0x140);
    if(reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&nomination.ownerID)!=
        reinterpret_cast<void*>(owner))return 0;
    auto capture=[&](uintptr_t raw,Matrix& pose,uintptr_t& collision) {
        float values[16]{};getBodyMatrix(reinterpret_cast<void*>(raw),values);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=values[c*4+r];
        collision=reinterpret_cast<uintptr_t>(bodyCollision(reinterpret_cast<void*>(raw)));
        return collision&&rigidMatrix(pose);
    };
    if(!capture(contactRaw,nomination.contactPose,nomination.contactCollision)||
       !capture(interactionRaw,nomination.interactionPose,nomination.interactionCollision))return 0;
    const auto token=grabIntent.begin(nomination);
    if(token&&!consumeNativeHandGripEdge(ticket,step,press)){grabIntent.finish(token);return 0;}
    if(token) {
        const GrabOwnerIdentity ownerIdentity{nomination.epoch,nomination.world,nomination.owner,nomination.ownerID};
        const auto reserved=grabOwners.reserve(ownerIdentity,side);
        if(!reserved.token){grabIntent.finish(token);return 0;}
        const bool interacted=field<uint8_t>(reinterpret_cast<void*>(owner),0x3f8)!=0;
        if(interacted!=(reserved.kind==GrabOwners::Begin::AdditionalHand)) {
            grabOwners.abort(reserved.token);grabIntent.finish(token);return 0;
        }
        if(reserved.kind==GrabOwners::Begin::AdditionalHand&&
           (gameplayHolds[1-side].releasePending||!grabOwners.owns(ownerIdentity,1-side))) {
            grabOwners.abort(reserved.token);grabIntent.finish(token);return 0;
        }
        grabOwnerPreparation={token,reserved.token,scope,reserved.kind};
    }
    return token;
}
// R24 #5 (user headset report on 1269: "Can't two-hand grip the revolver"; tool
// 19 never presented in the session). The support grip needed a native contact
// on the held revolver at the press, which a hand cupping Henri's support
// position (under and around the holding hand) rarely makes. Alyx-style zone
// (R17 rule: a part's zone plus a fresh grip press takes it): the free hand's
// wrist within GripTune::RevolverSupportZone of Henri's authored support wrist
// on the revolver, held in the other hand's ready authored grip, and within the
// adoption's 92 degrees, so the existing support adoption (round_recovery_
// commit.inc) always aligns it to Henri's pose. The native ownership chain is
// the same as a contact support grip (additional-hand intent, no OnInteract).
uint64_t supportZoneIntent=0;
// A fore-end-only hold can draw the receiver ahead of its Newton body.
// Nominate the touched visible stock, then hand its physical counterpart
// to the existing additional-hand transaction.
static bool caughtStockTarget(uint64_t epoch,unsigned side,void*& body,Vec3& point){
    const auto& peer=gameplayHolds[1-side];
    if(!peer.foreEndGrip||peer.epoch!=epoch||peer.releasePending||!peer.body||
       gameplayHolds[side].body||heldGrips.at(side)||!handRequests[side].tracked||
       handRequests[side].retainedSafe)return false;
    Matrix shift=identity();
    heldRenderLastCorrection(epoch,1-side,shift);
    for(const auto& assembly:weaponAssemblies){
        if(assembly.kind!=1||assembly.identity!=peer.semantic.entityID||
           assembly.world!=reinterpret_cast<void*>(peer.world)||!weaponAssemblyLive(assembly))continue;
        Matrix physical;
        if(!carrierPartPose(assembly,assembly.frame,physical))return false;
        const Matrix displayed=multiply(shift,physical);
        Vec3 palm;
        if(!rigidMatrix(displayed)||!readNativeHandPoint(epoch,side,-1,palm))return false;
        const Vec3 local=transform(inverseRigid(displayed),palm);
        HandSurfacePoint best;best.distance=.04f;
        bool found=false;
        for(const auto& face:shotgunHandleSurface){
            auto hit=nearestTriangle(local,face[0],face[1],face[2]);
            if(hit.distance<best.distance){best=hit;found=true;}
        }
        if(!found){
            // The separated hand may be stopped by its curled fingers before
            // its palm reaches the wood. Test actual contacts on this carrier
            // against the same original neck geometry in physics space.
            const auto ticket=bodyLeases.at(side);
            NativeHandTouch touches[128];unsigned count=0;
            if(!ticket||!readNativeHandTouches(ticket,nativeHandPhysicsStep(ticket),touches,count))return false;
            const Matrix toModel=inverseRigid(physical);
            for(unsigned i=0;i<count&&!found;++i){
                bool member=false;
                for(unsigned j=0;j<assembly.count;++j)member|=touches[i].body==assembly.bodies[j].wrapper;
                if(!member)continue;
                const Vec3 at=transform(toModel,touches[i].position);
                if(!onWeaponHandle(1,at,.016))continue;
                // Commit uses the stock face's physical point for the handoff.
                best.distance=.016f;
                for(const auto& face:shotgunHandleSurface){
                    auto hit=nearestTriangle(at,face[0],face[1],face[2]);
                    if(hit.distance<=best.distance){best=hit;found=true;}
                }
            }
            if(!found){
                if(log && gripEdges[side].catchPress(ticket,GetTickCount64())){
                    static unsigned misses=0;
                    if(misses++<10)log("Stock reach: side=%u touches=%u palm=(%.3f,%.3f,%.3f)",side,count,local.x,local.y,local.z);
                }
                return false;
            }
        }
        body=assembly.bodies[assembly.frame].wrapper;
        point=transform(physical,best.point);
        return body!=nullptr;
    }
    return false;
}
bool nativeSupportZoneTarget(uint64_t epoch,unsigned side,void*& frame,Vec3& point) {
    frame=nullptr;point={};
    // R24 #5: enabled for players (1302). The zone hold used to be lost one
    // frame after its grant; fixed by rigid weapon frames (1293), the
    // presentation-gap rule (1295) and near-rigid anchors (1296). `support`
    // 11/11 (r24am): grant, Henri's support pose, two-hand move, release.
    if(side>1||physicsDepth||destructionDepth)return false;
    // R29 (1327: no line was logged while the user held the hands together):
    // every refusal of a fresh press is now logged with its reason (bounded).
    const auto refuse=[&](const char* why){
        static unsigned reports=0;
        if(log&&gripEdges[side].catchPress(bodyLeases.at(side),GetTickCount64())&&reports++<24)
            log("Revolver support refused: side=%u reason=%s",side,why);
        return false;
    };
    if(gameplayHolds[1-side].foreEndGrip)return caughtStockTarget(epoch,side,frame,point);
    if(!readyRevolverHand(1-side))return false;   // no revolver held in the other hand: not a support attempt
    const auto* lease=bodyLeases.find(bodyLeases.at(side));const auto& peer=gameplayHolds[1-side];
    if(!lease||!lease->warmed||lease->epoch!=epoch||peer.epoch!=epoch||lease->world!=peer.world)return refuse("hand-not-ready");
    if(gameplayHolds[side].body||heldGrips.at(side))return refuse("hand-holds-something");
    if(nativeHandToolActive(side))return refuse("hand-has-tool");
    if(!handRequests[side].tracked||handRequests[side].retainedSafe)return refuse("not-tracked");
    const auto* body=heldBodies.find(peer.body);
    if(!body||body->epoch!=epoch||body->world!=peer.world)return false;
    float values[16]{};getBodyMatrix(reinterpret_cast<void*>(body->raw),values);Matrix object;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    Matrix handToBody,fingers[19];HandBodyState physical;
    if(!rigidMatrix(object)||!authoredSupportPoseForHand180(0,0,side,handToBody,fingers)||
       !handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose))return false;
    const auto wanted=multiply(object,inverseRigid(handToBody));
    const Vec3 centre=heldPosition(wanted);const float zone=gripTune(GripTune::RevolverSupportZone);
    // R37 U1 row 14: the support zone is on the held revolver (Newton object), drawn on it each render.
    publishFramedGripZone(epoch,static_cast<unsigned>(GripTune::RevolverSupportZone),centre,zone,side==0?GripZoneHeldRight:GripZoneHeldLeft);
    const auto gap=subtract(heldPosition(physical.pose),centre);
    const auto turn=worldRotationVector(physical.pose,wanted);
    // R29: the r24f rule "a wrist nearer this side's handle grip stays a
    // hand-over" is removed. A hand-over needs a LOOSE peer, while this path
    // requires the peer's ready authored grip, so that rule could only ever
    // block a support grip (1327: hands together, nothing happened, nothing logged).
    // R24 r24e: a wrist at Henri's support position 1 mm away but rotated 170 degrees
    // was refused. Zone grips take any orientation; the authored support pose
    // then aligns the hand (adoption skips its 92-degree test for zone grips).
    // R28 (1322 headset log: 12 support presses refused, wrist 16-28 cm from
    // Henri's support wrist position and turned 1.5-2.6 rad, against a 10 cm
    // zone; user: "I wasn't able to two-hand grip the revolver, even after
    // bringing my hands together"). The zone measured this hand's WRIST against
    // one authored wrist position, but a support hand arrives from below, the
    // side or behind. Bringing the hands together is the gesture: the support
    // hand's palm (or any fingertip) within the zone of the holding hand's
    // palm takes it too. The authored support pose then aligns the hand.
    float together=-1.f;
    if(dot(gap,gap)>zone*zone){
        Vec3 holdingPalm;HandPoints mine;
        if(readNativeHandPoint(epoch,1-side,-1,holdingPalm)&&readNativeHandPoints(epoch,side,mine)){
            float nearest=-1.f;
            if(mine.select(holdingPalm,-1,nearest)>=0)together=nearest;
        }
    }
    if(dot(gap,gap)>zone*zone&&!(together>=0&&together<=zone)){
        static unsigned refused=0;
        if(log&&gripEdges[side].catchPress(bodyLeases.at(side),GetTickCount64())&&refused++<12)
            log("Revolver support zone refused: side=%u wristGap=%.3f handsTogether=%.3f zone=%.3f turn=%.2f rad",side,std::sqrt(dot(gap,gap)),together,zone,std::sqrt(dot(turn,turn)));
        return false;
    }
    if(!readNativeHandPoint(epoch,side,-1,point))point=heldPosition(physical.pose);
    frame=reinterpret_cast<void*>(body->wrapper);return true;
}
bool supportZoneTarget(uint64_t epoch,unsigned side,EntityIdentity* out) {
    if(!out)return false;*out={};void* frame=nullptr;Vec3 point;
    if(!nativeSupportZoneTarget(epoch,side,frame,point))return false;
    *out=copyEntityIdentity(static_cast<unsigned char*>(frame)+0x30);return true;
}
uint64_t beginNativeSupportZoneIntent(uint64_t epoch,unsigned side,void* interactionBody) {
    const auto* state=scriptLifecycle();if(!state)return 0;
    if(grabIntent.busy()){grabIntent.cancel();return 0;}
    const auto scope=scriptExecutionScope();if(!scope||side>1)return 0;
    const auto ticket=bodyLeases.at(side);const auto* lease=bodyLeases.find(ticket);
    if(!lease||!bvr_world_interaction_enabled(state)||state->epoch!=lease->epoch||lease->epoch!=epoch||
       bvr_hands_suspended(state)||!interactionBody)return 0;
    void* frame=nullptr;Vec3 point;
    if(!nativeSupportZoneTarget(epoch,side,frame,point)||frame!=interactionBody)return 0;
    const auto now=GetTickCount64();
    const auto press=gripEdges[side].catchPress(ticket,now);if(press<=0)return 0;
    const auto inputEpoch=gripEdges[side].observe().generation;if(!inputEpoch)return 0;
    void* world=reinterpret_cast<void*>(lease->world);
    if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(frame))||field<uintptr_t>(frame,0)!=imageBase+bvr::retail::physics_body_vtable||
       field<void*>(frame,0x128)!=world||field<void*>(frame,0x2c0)!=field<void*>(world,0x240))return 0;
    const auto raw=field<uintptr_t>(frame,0x2b8);
    if(!raw||bodyData(reinterpret_cast<void*>(raw))!=frame)return 0;
    const auto owner=reinterpret_cast<uintptr_t>(reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(frame));
    if(!owner||field<uint8_t>(reinterpret_cast<void*>(owner),0x610)||!field<uint8_t>(reinterpret_cast<void*>(owner),0x3c9)||
       !field<uint8_t>(reinterpret_cast<void*>(owner),0x3f8))return 0;   // already held: additional hand only
    const auto step=nativeHandPhysicsStep(ticket);if(!step)return 0;
    GrabIntentIdentity nomination{lease->epoch,ticket,step,nativeHandTouchRevision(),inputEpoch,scope,press,lease->world,
        reinterpret_cast<uintptr_t>(frame),raw,reinterpret_cast<uintptr_t>(frame),raw,owner,point};
    nomination.ownerID=copyEntityIdentity(reinterpret_cast<const unsigned char*>(owner)+0x140);
    if(reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&nomination.ownerID)!=
        reinterpret_cast<void*>(owner))return 0;
    float values[16]{};getBodyMatrix(reinterpret_cast<void*>(raw),values);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)nomination.contactPose.m[r*4+c]=values[c*4+r];
    nomination.interactionPose=nomination.contactPose;
    nomination.contactCollision=nomination.interactionCollision=reinterpret_cast<uintptr_t>(bodyCollision(reinterpret_cast<void*>(raw)));
    if(!nomination.contactCollision||!rigidMatrix(nomination.contactPose))return 0;
    const auto token=grabIntent.begin(nomination);
    if(token&&!gripEdges[side].consumeCatch(ticket,press,now)){grabIntent.finish(token);return 0;}
    if(!token)return 0;
    const GrabOwnerIdentity ownerIdentity{nomination.epoch,nomination.world,nomination.owner,nomination.ownerID};
    const auto reserved=grabOwners.reserve(ownerIdentity,side);
    if(!reserved.token){grabIntent.finish(token);return 0;}
    if(reserved.kind!=GrabOwners::Begin::AdditionalHand||gameplayHolds[1-side].releasePending||!grabOwners.owns(ownerIdentity,1-side)){
        grabOwners.abort(reserved.token);grabIntent.finish(token);return 0;
    }
    grabOwnerPreparation={token,reserved.token,scope,reserved.kind};
    grabOwnerPreparation.stockContact=gameplayHolds[1-side].foreEndGrip;
    if(!grabOwnerPreparation.stockContact)supportZoneIntent=token;
    static unsigned reports=0;
    if(log&&reports++<16)log("%s zone grip: side=%u press=%lld",gameplayHolds[1-side].foreEndGrip?"Shotgun stock":"Revolver support",side,static_cast<long long>(press));
    return token;
}
bool nativeGrabIntentMatches(uint64_t token,void* interactionBody) {
    const auto* state=scriptLifecycle();if(!state)return false;
    const auto* selected=grabIntent.read(token);
    if(!selected||!state||state->epoch!=selected->epoch||!bvr_world_interaction_enabled(state)||
       bvr_hands_suspended(state)||
       selected->interaction!=reinterpret_cast<uintptr_t>(interactionBody)||
       nativeHandTouchRevision()!=selected->revision||
       nativeHandPhysicsStep(selected->hand)!=selected->step||
       !nativeHandGripHolding(selected->hand,selected->inputEpoch,selected->press))return false;
    const auto* lease=bodyLeases.find(selected->hand);
    if(!lease||lease->world!=selected->world)return false;
    // A callback can destroy and recreate an owner at the same address. The
    // saved generation must still resolve, before reading owner memory again.
    if(reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&selected->ownerID)!=
        reinterpret_cast<void*>(selected->owner))return false;
    if(!field<uint8_t>(reinterpret_cast<void*>(selected->owner),0x3c9))return false;
    void* world=reinterpret_cast<void*>(selected->world);
    auto matches=[&](uintptr_t wrapper,uintptr_t raw) {
        if(!worldContains(world,0x20,wrapper))return false;
        void* body=reinterpret_cast<void*>(wrapper);
        return field<uintptr_t>(body,0)==imageBase+bvr::retail::physics_body_vtable&&field<void*>(body,0x128)==world&&
            field<void*>(body,0x2c0)==field<void*>(world,0x240)&&field<uintptr_t>(body,0x2b8)==raw&&
            bodyData(reinterpret_cast<void*>(raw))==body&&
            reinterpret_cast<uintptr_t>(reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(body))==selected->owner;
    };
    if(!matches(selected->contact,selected->contactRaw)||!matches(selected->interaction,selected->interactionRaw)||
        field<uint8_t>(reinterpret_cast<void*>(selected->owner),0x610))return false;
    auto unchanged=[&](uintptr_t raw,const Matrix& captured,uintptr_t collision) {
        if(!collision||reinterpret_cast<uintptr_t>(bodyCollision(reinterpret_cast<void*>(raw)))!=collision)return false;
        float current[16]{};getBodyMatrix(reinterpret_cast<void*>(raw),current);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)
            if(current[c*4+r]!=captured.m[r*4+c])return false;
        return true;
    };
    // The saved contact belongs to these exact poses. Cancelling is safer than
    // interpreting a callback's teleport as a new contact at the old point.
    return unchanged(selected->contactRaw,selected->contactPose,selected->contactCollision)&&
        unchanged(selected->interactionRaw,selected->interactionPose,selected->interactionCollision);
}
bool nativeGrabAllowsOnInteract(void* scriptOwner) {
    const auto token=grabIntent.tokenForOwner(reinterpret_cast<uintptr_t>(scriptOwner));
    if(!token)return true;
    // An already-owned entity must not replay its authored pickup callback.
    if(grabOwnerPreparation.intent==token&&grabOwnerPreparation.kind==GrabOwners::Begin::AdditionalHand) {
        grabIntent.cancel();return false;
    }
    if(grabIntent.wasDispatched(token)){grabIntent.cancel();return false;}
    const auto* selected=grabIntent.read(token);
    return selected&&nativeGrabIntentMatches(token,reinterpret_cast<void*>(selected->interaction));
}
void nativeGrabPrepared(void* scriptOwner) {
    const auto token=grabIntent.tokenForOwner(reinterpret_cast<uintptr_t>(scriptOwner));
    if(!token)return;
    const auto* selected=grabIntent.read(token);
    if(!selected||!nativeGrabIntentMatches(token,reinterpret_cast<void*>(selected->interaction))) {
        grabIntent.cancel();return;
    }
    grabIntent.prepareDispatch(token);
}
// R37 U2 (dog-tag reseat): the hand side of a live grab intent (2 = none).
unsigned nativeGrabIntentSide(uint64_t token){
    const auto* selected=scriptLifecycle()?grabIntent.read(token):nullptr;
    if(!selected)return 2;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==selected->hand)return side;
    return 2;
}
uint64_t nativeGrabIntentForOwner(void* scriptOwner) {
    return scriptLifecycle()?grabIntent.tokenForOwner(reinterpret_cast<uintptr_t>(scriptOwner)):0;
}
void nativeGrabInteractionReturned(uint64_t token,void* body,bool accepted) {
    if(!token||!scriptLifecycle())return;
    if(!nativeGrabIntentMatches(token,body)){cancelNativeGrabIntent(token);return;}
    grabIntent.completeDispatch(token,accepted);
}
void cancelNativeGrabIntent(uint64_t token){if(scriptLifecycle()&&grabIntent.read(token))grabIntent.cancel();}
bool startNativePhysicalGrab(uint64_t token,void* body) {
    if(physicsDepth||destructionDepth||!nativeGrabIntentMatches(token,body)||
       grabOwnerPreparation.intent!=token||grabOwnerPreparation.kind!=GrabOwners::Begin::First||
       !grabIntent.wasDispatched(token))return false;
    const auto* selected=grabIntent.read(token);
    void* owner=reinterpret_cast<void*>(selected->owner);
    if(field<uint8_t>(owner,0x3f8)||!grabOwners.start(grabOwnerPreparation.reservation)) {
        grabIntent.cancel();return false;
    }
    // Record rollback responsibility before dirty propagation can reenter.
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::entity_set_interacted)(owner,true);
    return nativeGrabIntentMatches(token,body);
}
bool acceptNativePhysicalGrab(uint64_t token,void* body) {
    if(!nativeGrabIntentMatches(token,body)||grabOwnerPreparation.intent!=token||
       grabOwnerPreparation.kind!=GrabOwners::Begin::First)return false;
    const auto* selected=grabIntent.read(token);
    return field<uint8_t>(reinterpret_cast<void*>(selected->owner),0x3f8)&&grabIntent.acceptPhysicalSetup(token);
}
bool prepareNativeDeferredPickup(uint64_t token,void* body) {
    // The pickup script has checked its native collection permissions. This
    // authorizes physical carrying only; collection callbacks run on stow.
    // Keep the exact contacted owner, execution scope and original press.
    if(!nativeGrabIntentMatches(token,body)||grabIntent.wasDispatched(token)||
       grabOwnerPreparation.intent!=token||grabOwnerPreparation.kind!=GrabOwners::Begin::First)return false;
    return grabIntent.prepareDispatch(token)&&startNativePhysicalGrab(token,body)&&
        acceptNativePhysicalGrab(token,body)&&grabIntent.completeDispatch(token,true);
}
bool nativeGrabAdditionalHand(uint64_t token) {
    return scriptLifecycle()&&grabIntent.read(token)&&grabOwnerPreparation.intent==token&&
        grabOwnerPreparation.kind==GrabOwners::Begin::AdditionalHand;
}
bool prepareNativeAdditionalGrip(uint64_t token,void* body) {
    if(!nativeGrabAdditionalHand(token)||!nativeGrabIntentMatches(token,body))return false;
    const auto* selected=grabIntent.read(token);
    if(!field<uint8_t>(reinterpret_cast<void*>(selected->owner),0x3f8))return false;
    return grabIntent.prepareDispatch(token)&&grabIntent.acceptPhysicalSetup(token)&&grabIntent.completeDispatch(token,true);
}
void flushNativeGrabCleanup() {
    if(!scriptLifecycle()||physicsDepth||destructionDepth||grabIntent.busy())return;
    flushWeaponPickupConstruction();
    flushNativeHandReleases();
    // Bounded independently of authored callbacks. A callback may create a new
    // grip; no borrowed ledger entry or owner is reused after its execution.
    for(unsigned count=0;count<2;++count) {
        auto currentWorld=[&]() -> uintptr_t {
            // Match cLux_ID_Entity's map selection, including script override.
            // Map GetPhysicsWorld is the verified +0x378 getter. Never follow
            // the saved world pointer: it is an identity, not a live borrow.
            void* base=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
            if(!base)return 0;
            void* map=field<void*>(base,0x3f8);
            if(!map) {
                void* handler=field<void*>(base,0x178);
                if(handler)map=field<void*>(handler,0x258);
            }
            return map?reinterpret_cast<uintptr_t>(field<void*>(map,0x378)):0;
        };
        // A cached map may still own an entity. Keep that responsibility until
        // it becomes current or is destroyed, without starving cleanup for a
        // second owner in the current world.
        const auto world=currentWorld();if(!world)return;
        GrabOwners::Cleanup cleanup;if(!grabOwners.takeCleanup(cleanup,world))return;
        auto resolve=[&]() -> void* {
            // Epoch changes revoke input, but do not destroy an entity. A
            // deferred physical restore must still clear its old ownership.
            if(!scriptLifecycle()||currentWorld()!=cleanup.id.world)return nullptr;
            void* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&cleanup.id.entityID);
            if(owner!=reinterpret_cast<void*>(cleanup.id.owner)||!owner||field<uint8_t>(owner,0x610))return nullptr;
            return owner;
        };
        void* owner=resolve();
        if(owner)reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::entity_set_interacted)(owner,false);
        owner=resolve(); // setter performs native dirty propagation
        if(!grabOwners.finishCleanup(cleanup.generation))continue;
        if(owner)reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::entity_run_leave_callback)(owner);
    }
}
bool nativePhysicsCleanupComplete() {
    return scriptLifecycle()&&!physicsDepth&&!destructionDepth&&!grabIntent.busy()&&
        !fineRoundContactBodies127()&&!fineCylinderProbe118.retiring&&
        !shotgunRoundContactBodies157()&&!shotgunContact157.retiring&&
        !pumpContactProxy129.body&&!pumpContactProxy129.retiring&&
        !grabOwnerPreparation.reservation&&!weaponPickupConstruction.token&&grabOwners.empty()&&
        !gameplayHolds[0].body&&!gameplayHolds[1].body&&!bodyLeases.at(0)&&!bodyLeases.at(1);
}
bool probeNativeGrabOwnerCleanup(uint64_t epoch,void* world,void* body,void* owner) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_DEFERRED_OWNER_PROBE",option,4)!=1||option[0]!=L'1'||
       grabIntent.busy()||gameplayHolds[0].body||gameplayHolds[1].body||
       !nativeInteractionOwnerLive(epoch,world,body,owner)||!field<uint8_t>(owner,0x3c9)||field<uint8_t>(owner,0x3f8))return false;
    const GrabOwnerIdentity id{epoch,reinterpret_cast<uintptr_t>(world),reinterpret_cast<uintptr_t>(owner),
        copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140)};
    const auto first=grabOwners.reserve(id,0);
    if(!first.token)return false;
    bool began=first.kind==GrabOwners::Begin::First&&grabOwners.start(first.token);
    if(began)reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::entity_set_interacted)(owner,true);
    const bool primary=began&&grabOwners.commit(first.token);
    if(!primary)grabOwners.abort(first.token);
    const auto second=primary?grabOwners.reserve(id,1):GrabOwners::Reservation{};
    const bool shared=second.kind==GrabOwners::Begin::AdditionalHand&&grabOwners.commit(second.token);
    const bool stopBlocked=!nativePhysicsCleanupComplete();
    if(!shared)grabOwners.abort(second.token);
    GameplayHold observed;observed.world=id.world;observed.semantic=id;
    const bool generationLive=liveGameplayOwner(observed);
    // Query-only fixture: publish a temporary identity ledger entry for this
    // real native body. No physics flags, grip forces or acquisition are run.
    bool exactHeldQuery=primary&&!heldBodies.findWrapper(reinterpret_cast<uintptr_t>(body));
    if(exactHeldQuery){
        const auto queryTicket=heldBodies.admit(epoch,id.world,reinterpret_cast<uintptr_t>(body),
            field<uintptr_t>(body,0x2b8),id.owner);
        exactHeldQuery=queryTicket!=0;
        if(queryTicket){
            auto wrong=id.entityID;wrong.words[1]^=1;
            for(unsigned side=0;side<2;++side){
                GameplayHold query;query.body=queryTicket;query.epoch=epoch;query.world=id.world;query.semantic=id;
                gameplayHolds[side]=query;
                exactHeldQuery=nativePhysicallyHeldEntity(epoch,&id.entityID)&&
                    !nativePhysicallyHeldEntity(epoch,&wrong)&&!nativePhysicallyHeldEntity(epoch+1,&id.entityID)&&
                    !nativePhysicallyHeldEntity(epoch,nullptr)&&exactHeldQuery;
                gameplayHolds[side].releasePending=true;
                exactHeldQuery=!nativePhysicallyHeldEntity(epoch,&id.entityID)&&exactHeldQuery;
                gameplayHolds[side]={};
            }
            heldBodies.retireBody(reinterpret_cast<uintptr_t>(body),[](uint64_t){});
            exactHeldQuery=!nativePhysicallyHeldEntity(epoch,&id.entityID)&&exactHeldQuery;
        }
    }
    observed.semantic.entityID.words[1]^=1;
    const bool staleRejected=!liveGameplayOwner(observed);
    observed.semantic=id;
    grabOwners.released(0);flushNativeGrabCleanup();
    auto resolved=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&id.entityID);
    const bool lastOnly=shared&&resolved==owner&&!field<uint8_t>(resolved,0x610)&&field<uint8_t>(resolved,0x3f8);
    grabOwners.released(1);flushNativeGrabCleanup();
    // The authored callback is allowed to reenter or delete its owner. Resolve
    // again; never read the pre-callback pointer directly.
    resolved=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&id.entityID);
    const bool cleared=resolved==owner&&!field<uint8_t>(resolved,0x610)&&!field<uint8_t>(resolved,0x3f8);
    const bool authoredReleased=!liveGameplayOwner(observed);
    auto previousGeneration=id;previousGeneration.epoch=epoch+1;
    const auto deferred=cleared?grabOwners.reserve(previousGeneration,0):GrabOwners::Reservation{};
    bool epochCleanup=deferred.token&&grabOwners.start(deferred.token)&&grabOwners.commit(deferred.token);
    if(epochCleanup) {
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::entity_set_interacted)(owner,true);
        grabOwners.released(0);flushNativeGrabCleanup();
        resolved=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&id.entityID);
        epochCleanup=resolved==owner&&!field<uint8_t>(resolved,0x610)&&!field<uint8_t>(resolved,0x3f8)&&grabOwners.empty();
    }
    auto otherWorld=id;otherWorld.world^=uintptr_t(1);
    const auto foreign=grabOwners.reserve(otherWorld,0);
    bool worldDeferred=foreign.token&&grabOwners.start(foreign.token)&&grabOwners.commit(foreign.token);
    if(worldDeferred) {
        grabOwners.released(0);flushNativeGrabCleanup();
        worldDeferred=!grabOwners.empty();
        grabOwners.retireWorld(otherWorld.world);
    }
    const bool passed=primary&&shared&&lastOnly&&cleared&&generationLive&&staleRejected&&authoredReleased&&stopBlocked&&epochCleanup&&worldDeferred&&exactHeldQuery;
    log("Native exact held entity query: bothHands=%d passed=%d",exactHeldQuery,exactHeldQuery);
    log("Native owner semantic cleanup: primary=%d shared=%d lastOnly=%d cleared=%d passed=%d",primary,shared,lastOnly,cleared,passed);
    log("Native held owner generation: live=%d staleRejected=%d authoredReleased=%d",generationLive,staleRejected,authoredReleased);
    log("Native owner stop fence: pendingBlocked=%d",stopBlocked);
    log("Native owner transition cleanup: sameWorldEpoch=%d otherWorldDeferred=%d",epochCleanup,worldDeferred);
    return passed;
}
namespace {
// SOMA S26AT uses one completed outer physics step for free-to-held finger presentation.
bool beginHeldFingerVisual(HeldFingerVisual& visual,const HandBodyLease& hand,uint64_t body,
                          const float (&displayed)[19],unsigned side,bool mechanism) {
    if(!visual.arm(hand.epoch,body,displayed,hand.lastOuterStepSeconds))return false;
    if(log&&privatePhysicalRoundSourceFrame()){
        static unsigned reports[2][2]{};
        if(reports[side][mechanism]++<6)
            log("Private grip articulation: route=%s side=%u outerMs=%.4f",mechanism?"mechanism":"prop",side,1000.f*hand.lastOuterStepSeconds);
    }
    return true;
}
bool solveHeldFingers(GameplayHold& hold,unsigned side,const float (&input)[5],bool acquire,
                      const float* displayed) {
    const auto* id=heldBodies.find(hold.body);
    if(side>=2||!id||id->epoch!=hold.epoch||id->world!=hold.world||physicsDepth||destructionDepth)return false;
    for(float value:input)if(!std::isfinite(value)||value<0||value>1)return false;
    void* world=reinterpret_cast<void*>(id->world);void* body=reinterpret_cast<void*>(id->wrapper);
    HeldGraph graph;
    if(!captureNativeHeldGraph(world,body,reinterpret_cast<void*>(id->owner),graph))return false;
    // Do not accidentally treat a multi-body mechanism as one rigid shape.
    if(graph.count!=1||graph.joints||graph.staticAnchors)return acquire;
    const unsigned fit=appliedFits[side];
    const auto* lease=bodyLeases.find(hold.hand);
    if(!lease||lease->epoch!=hold.epoch||bodyLeases.at(side)!=hold.hand)return false;
    if(!ensureFingerQueries(side,fit,world,true))return false;
    fingerQueries[side].ticket=hold.hand;
    void* shape=field<void*>(body,0x130);
    if(!shape||field<void*>(shape,0x68)!=world||!field<void*>(shape,0x118)||
        field<uintptr_t>(body,0x2b8)!=id->raw)return false;
    float native[16]{};getBodyMatrix(reinterpret_cast<void*>(id->raw),native);Matrix object,hand;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=native[c*4+r];
    const auto& visualAnchor=hold.weaponRecovery.phase()!=RoundRecoveryPhase::Empty?
        hold.weaponRecovery.presentation():hold.roundRecovery.phase()!=RoundRecoveryPhase::Empty?
        hold.roundRecovery.presentation():hold.anchor;
    if(!visualAnchor.currentHand(hold.epoch,hold.body,object,hand))return false;
    float raw[19]{};for(unsigned i=0;i<19;++i)raw[i]=input[handJointDefinitions[side][i].finger];
    unsigned pairs=0;const unsigned limit=acquire?4096u:1024u;
    auto query=[&](uint32_t mask,const float (&curl)[19],HeldFingerSample& sample) {
        unsigned needed=0;for(unsigned i=0;i<19;++i)if(mask&(1u<<i))needed+=2;
        if(needed>limit-pairs)return false;pairs+=needed;
        const auto& cache=fingerQueries[side];
        return queryHeldFingerPose(reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision),world,fit,
            hand,curl,mask,cache.shapes,cache.guards,shape,object,sample);
    };
    if(acquire) {
        if(!displayed||!hold.fingers.seedWrap(hold.epoch,hold.body,side,raw,query,hold.fingerCurls))return false;
        float previous[19];std::copy(displayed,displayed+19,previous);
        if(!beginHeldFingerVisual(hold.fingerVisual,*lease,hold.body,previous,side,false))return false;
        hold.fingersReady=true;hold.fingerStep=0;return true;
    }
    const auto step=handPhysicsSteps[side];
    if(!hold.fingersReady||!step)return false;
    if(step==hold.fingerStep)return true;
    if(!hold.fingers.update(hold.epoch,hold.body,step,raw,query,hold.fingerCurls))return false;
    hold.fingerStep=step;return true;
}
}
uint64_t commitNativeGrabIntent(uint64_t token,void* interactionBody) {
    if(!nativeGrabIntentMatches(token,interactionBody))return 0;
    const auto* selected=grabIntent.read(token);
    if(!selected||!grabIntent.wasDispatched(token)||grabOwnerPreparation.intent!=token||
       !grabOwnerPreparation.reservation)return 0;
    const unsigned side=bodyLeases.at(0)==selected->hand?0:1;
    if(side>=2||bodyLeases.at(side)!=selected->hand||gameplayHolds[side].body||heldGrips.at(side)||
       !targetTicks[side]||GetTickCount64()-targetTicks[side]>100)return 0;
    HandBodyState hand;
    if(!handJoints[side].snapshot(hand)||!rigidMatrix(hand.pose)||!rigidMatrix(handRequests[side].target))return 0;
    float values[16]{};getBodyMatrix(reinterpret_cast<void*>(selected->interactionRaw),values);
    Matrix object;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    if(!rigidMatrix(object))return 0;
    GameplayHold next;
    next.hand=selected->hand;next.epoch=selected->epoch;next.world=selected->world;
    next.semantic={selected->epoch,selected->world,selected->owner,selected->ownerID};
    next.inputEpoch=selected->inputEpoch;next.press=selected->press;
    next.localPoint=transform(inverseRigid(object),selected->point);
    if(!finite(next.localPoint))return 0;
    GrabIntentIdentity identity;
    if(!grabIntent.commit(token,identity))return 0;
    if(!grabOwners.commit(grabOwnerPreparation.reservation))return 0;
    const bool nominatedStock=grabOwnerPreparation.stockContact;
    grabOwnerPreparation={};
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
    const bool measureGrab=log&&privatePhysicalRoundSourceFrame()&&perfEnabled();
    const auto stampGrab=[&](){LARGE_INTEGER value{};if(measureGrab)QueryPerformanceCounter(&value);return value.QuadPart;};
    const auto beginGrab=stampGrab();
#endif
    next.body=replaceNativeHeldGraph(next.epoch,side,reinterpret_cast<void*>(next.world),
        interactionBody,reinterpret_cast<void*>(identity.owner));
    if(!next.body){grabOwners.released(side);return 0;}
    float displayed[19]{};
    const bool anchor761=next.anchor.capture(next.epoch,next.body,handRequests[side].target,hand.pose,object,identity.point);
    {
        // R24: orthogonality error (largest |row dot - delta|) of the anchor inputs,
        // to locate where near-rigid frames come from. Bounded, any outcome.
        const auto ortho=[](const Matrix& m){
            float e=0;
            for(unsigned a=0;a<3;++a)for(unsigned b=a;b<3;++b){
                float d=0;
                for(unsigned k=0;k<3;++k)d+=m.m[4*a+k]*m.m[4*b+k];
                e=std::max(e,std::fabs(d-(a==b?1.f:0.f)));
            }
            return e;
        };
        static unsigned reports=0;
        const float worst=std::max({ortho(handRequests[side].target),ortho(hand.pose),ortho(object)});
        if(log&&worst>.0002f&&reports++<16)log("Held anchor input orthogonality: side=%u tracked=%g hand=%g object=%g captured=%d",side,
            ortho(handRequests[side].target),ortho(hand.pose),ortho(object),anchor761);
    }
    if(!anchor761){
        // R24 r24t: a zone support commit failed here (anchor=0); record which input.
        static unsigned reports=0;
        if(log&&reports++<12){
            const auto c2g=multiply(inverseRigid(handRequests[side].target),hand.pose),g2b=multiply(inverseRigid(hand.pose),object);
            log("Held anchor capture failed: side=%u tracked=%d hand=%d object=%d point=%d controllerToGrip=%d gripToBody=%d body=%llu",side,
                rigidMatrix(handRequests[side].target),rigidMatrix(hand.pose),rigidMatrix(object),finite(identity.point),
                rigidMatrix(c2g),rigidMatrix(g2b),static_cast<unsigned long long>(next.body));
        }
    }
    bool retained763=false;
    if(anchor761){
        unsigned tool=0;bool warming=false;
        if(nativeHandToolObservation130(next.epoch,side,tool,warming)&&!warming&&(tool==3||tool==4)&&
           nativeReleasedRoundPinch(next.epoch,side,next.hand,tool-3)){
            int profile=-1;
            if(inspectNativeRoundShape(next.epoch,reinterpret_cast<void*>(next.world),interactionBody,
                reinterpret_cast<void*>(identity.owner),false,&profile)==7&&profile==int((tool-3)*2)){
                next.acquisitionTool=static_cast<HandTool>(tool);retained763=true;
            }
        }
    }
    // A fresh press on the visible stock can arrive while the primary fingers
    // are still drawn in the preceding stock pose. They already fit this gun.
    // Only this additional-hand transaction may reuse the authored fingers.
    unsigned visibleTool=0;bool transitioning=false;
    const auto& fore=gameplayHolds[1-side];
    const bool stockPose=anchor761 && nominatedStock &&
        fore.foreEndGrip && !fore.releasePending && fore.epoch==next.epoch &&
        fore.world==next.world && fore.semantic.entityID==next.semantic.entityID &&
        nativeHandToolObservation130(next.epoch,side,visibleTool,transitioning) &&
        visibleTool==static_cast<unsigned>(HandTool::Shotgun);
    if(stockPose)next.acquisitionTool=HandTool::Shotgun;
    const bool displayed761=anchor761&&(stockPose||retained763||readNativeDisplayedCurls(next.epoch,side,next.hand,displayed));
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
    const auto beginWrap=stampGrab();
#endif
    const bool fingers761=displayed761&&(stockPose||retained763||solveHeldFingers(next,side,handRequests[side].curl,true,displayed));
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
    const auto endWrap=stampGrab();
#endif
    if(!fingers761) {
        if(privatePhysicalRoundSourceFrame()&&log)
            log("Private grab preparation761: side=%u anchor=%d displayed=%d fingers=%d tool=%u",
                side,anchor761,displayed761,fingers761,unsigned(appliedFits[side]));
        // Even failed acquisition must retain a cleanup owner if restoring
        // the native body's original properties has to be retried.
        next.releasePending=true;gameplayHolds[side]=next;
        releaseGameplayHold(side,__FILE__,__LINE__);return 0;
    }
    if(token==supportZoneIntent){
        next.supportZone=true;supportZoneIntent=0;
        const auto edge=gripEdges[side].observe();
        static unsigned reports=0;
        if(log&&reports++<8)log("Zone support commit edge: side=%u line=%d edgeBody=%d edgePress=%lld holdPress=%lld consumed=%lld pressed=%d resets=%u why=%u",
            side,__LINE__,edge.body==next.hand,static_cast<long long>(edge.press),static_cast<long long>(next.press),
            static_cast<long long>(edge.consumed),edge.pressed,edge.resets,static_cast<unsigned>(edge.resetWhy));
    }
    next.acquisitionCommitted=true;gameplayHolds[side]=next;
    // Existing contact caches must not keep the newly held object colliding
    // with its owning palm until a later broad-phase rebuild.
    invalidateNativeWeaponReleaseForGrip(reinterpret_cast<void*>(next.world),
        reinterpret_cast<void*>(next.semantic.owner),next.semantic.entityID);
    const auto& pump=gameplayHolds[1-side];
    if(pump.foreEndGrip&&pump.epoch==next.epoch&&pump.world==next.world&&pump.semantic.entityID==next.semantic.entityID){
        for(const auto& assembly:weaponAssemblies){
            if(assembly.kind!=1||assembly.identity!=next.semantic.entityID||assembly.world!=reinterpret_cast<void*>(next.world)||
               !weaponAssemblyLive(assembly)||interactionBody!=assembly.bodies[assembly.frame].wrapper)continue;
            const auto* handleGrip=heldGrips.at(side);const auto* pumpGrip=heldGrips.at(1-side);
            if(handleGrip&&pumpGrip&&onWeaponHandle(1,next.localPoint)&&heldGrips.preferCaughtHandle(side,*handleGrip,*pumpGrip)){
                gameplayHolds[side].weaponHandleChecked=true;gameplayHolds[side].weaponHandleEligible=true;
                gameplayHolds[side].caughtShotgunHandle=true;
                gameplayHolds[1-side].servo.resetDerivative();
            }
        }
    }
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
    const auto beginFlush=stampGrab();
#endif
    invalidateContacts(field<void*>(reinterpret_cast<void*>(next.world),0x240));
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
    if(measureGrab){
        const auto end=stampGrab();LARGE_INTEGER freq{};QueryPerformanceFrequency(&freq);
        const double ms=1000./double(freq.QuadPart);
        log("R77 acquire: side=%u graphAndAnchorMs=%.4f wrapMs=%.4f ownershipMs=%.4f flushMs=%.4f",
            side,(beginWrap-beginGrab)*ms,(endWrap-beginWrap)*ms,(beginFlush-endWrap)*ms,(end-beginFlush)*ms);
    }
#endif
    queueScriptHaptic(next.epoch,next.inputEpoch,side,HapticCue::Confirm);
    return next.body;
}
uint64_t beginNativeWeaponPickup(uint64_t intent) {
    const auto* selected=grabIntent.read(intent);
    if(!selected||weaponPickupConstruction.token||physicsDepth||destructionDepth||
       !nativeGrabIntentMatches(intent,reinterpret_cast<void*>(selected->interaction))||
       grabOwnerPreparation.intent!=intent||grabOwnerPreparation.kind!=GrabOwners::Begin::First)return 0;
    const unsigned side=bodyLeases.at(0)==selected->hand?0:1;
    if(bodyLeases.at(side)!=selected->hand||gameplayHolds[side].body||heldGrips.at(side))return 0;
    const auto body=copyEntityIdentity(reinterpret_cast<const unsigned char*>(selected->interaction)+0x30);
    if(weaponContactTrace246()&&log){static unsigned reports319=0;if(reports319++<8){
        const auto local=transform(inverseRigid(selected->interactionPose),selected->point);
        log("Gun contact319: phase=nomination side=%u local=(%.9g,%.9g,%.9g)",side,local.x,local.y,local.z);}}
    return weaponPickupLease.begin(*selected,body,side,GetTickCount64());
}
static uint64_t beginWeaponDraw325(uint64_t epoch,unsigned side,unsigned kind,const EntityIdentity& source,Matrix* placement,bool restored) {
    if(placement)*placement=identity();
    const auto* state=scriptLifecycle();
    const auto reject406=[&](unsigned stage,bool pressRead=false,bool consumed=false){
        static unsigned reports406=0;
        if(reports406++<8)
            log("Draw boundary406: stage=%u side=%u pressRead=%d consumed=%d restored=%d held=%llu body=%llu reservation=%llu construction=%llu scope=%llu",
                stage,side,pressRead,consumed,restored,
                static_cast<unsigned long long>(side<2&&heldGrips.at(side)!=nullptr),
                static_cast<unsigned long long>(side<2?gameplayHolds[side].body:0),
                static_cast<unsigned long long>(grabOwnerPreparation.reservation),
                static_cast<unsigned long long>(weaponPickupConstruction.token),
                static_cast<unsigned long long>(scriptExecutionScope()));
        return uint64_t{0};
    };
    if(!placement||side>1||kind>1||source.isInvalid()||!state||state->epoch!=epoch||
       !bvr_world_interaction_enabled(state)||!scriptExecutionScope()||physicsDepth||destructionDepth||
       weaponPickupConstruction.token||grabIntent.busy()||grabOwnerPreparation.reservation||
       gameplayHolds[side].body||heldGrips.at(side))return reject406(1);
    const auto hand=bodyLeases.at(side);NativeHandPressIdentity press;HandBodyState physical;
    const bool pressRead406=readNativeHandPressIdentity(hand,press);
    if(!pressRead406||press.epoch!=epoch||press.consumed!=restored||
       !handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose)||
       !targetTicks[side]||GetTickCount64()-targetTicks[side]>100){
        static unsigned details409=0;if(details409++<8){
            const auto* lease409=bodyLeases.find(hand);const auto edge409=gripEdges[side].observe();
            log("Draw input409: hand=%llu lease=%d warm=%d tracked=%d retained=%d step=%llu age=%llu edgeBody=%llu pressed=%d press=%lld inputAge=%llu private=%d",
                static_cast<unsigned long long>(hand),lease409!=nullptr,lease409&&lease409->warmed,
                handRequests[side].tracked,handRequests[side].retainedSafe,
                static_cast<unsigned long long>(nativeHandPhysicsStep(hand)),
                static_cast<unsigned long long>(GetTickCount64()-targetTicks[side]),
                static_cast<unsigned long long>(edge409.body),edge409.pressed,static_cast<long long>(edge409.press),
                static_cast<unsigned long long>(GetTickCount64()-edge409.sampleTime),privatePhysicalRoundSourceFrame());
        }
        return reject406(2,pressRead406,press.consumed);
    }
    void* map=weaponPickupCurrentMap();
    void* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&source);
    if(!map||!owner||field<void*>(owner,0x228)!=map||field<uint8_t>(owner,0x610)||
       reinterpret_cast<uintptr_t>(field<void*>(map,0x378))!=press.world)return reject406(3,true,press.consumed);
    Matrix socket;if(!weaponItemSocketForHand(kind,side,socket))return reject406(4,true,press.consumed);
    WeaponPickupLease::Identity draw;
    draw.epoch=epoch;draw.hand=hand;draw.input=press.inputGeneration;draw.scope=scriptExecutionScope();
    draw.world=press.world;draw.press=press.press;draw.side=side;draw.source=source;
    draw.point=heldPosition(physical.pose);draw.pose=multiply(physical.pose,socket);
    draw.kind=kind;draw.inventoryDraw=true;
    const auto token=weaponPickupLease.beginDraw(draw,GetTickCount64());
    if(!token)return reject406(5,true,press.consumed);
    if(!restored&&!gripEdges[side].claimAuthorizedSource(hand,press.inputGeneration,press.press,GetTickCount64()))
    {weaponPickupLease.finish(token);return reject406(6,true,press.consumed);}
    *placement=draw.pose;
    if(weaponContactTrace246()){static unsigned reports=0;if(reports++<16&&log)
        log("Gun draw251: begin token=%llu side=%u kind=%u",static_cast<unsigned long long>(token),side,kind);}
    return token;
}
uint64_t beginNativeWeaponDraw(uint64_t epoch,unsigned side,unsigned kind,const EntityIdentity& source,Matrix* placement){
    return beginWeaponDraw325(epoch,side,kind,source,placement,false);
}
uint64_t beginNativeRestoredWeaponDraw325(uint64_t epoch,unsigned side,unsigned kind,const EntityIdentity& source,
    uint64_t generation,int64_t frame,float squeeze,Matrix* placement){
    const auto* state=scriptLifecycle();
    if(side>1||kind>1||!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||
       !scriptExecutionScope()||physicsDepth||destructionDepth||gameplayHolds[side].body||heldGrips.at(side)||
       weaponPickupConstruction.token||grabIntent.busy()||grabOwnerPreparation.reservation)return 0;
    const auto hand=bodyLeases.at(side);const auto* lease=bodyLeases.find(hand);
    if(!lease||!lease->warmed||lease->epoch!=epoch||!nativeHandWorldReady(epoch,reinterpret_cast<void*>(lease->world))||
       !handRequests[side].tracked||handRequests[side].retainedSafe)return 0;
    if(!gripEdges[side].restoreConsumedHold325(hand,generation,frame,GetTickCount64(),handPhysicsSteps[side],squeeze))return 0;
    const auto token=beginWeaponDraw325(epoch,side,kind,source,placement,true);
    if(!token)gripEdges[side].reset();
    return token;
}
namespace {
void* weaponPickupCurrentMap() {
    void* base=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    if(!base)return nullptr;
    void* map=field<void*>(base,0x3f8);
    if(!map){void* handler=field<void*>(base,0x178);if(handler)map=field<void*>(handler,0x258);}
    return map;
}
unsigned physicalWeaponOwnerKind(void* owner) {
    if(!owner||field<uint8_t>(owner,0x610))return 2;
    const auto length=field<uint64_t>(owner,0x130),capacity=field<uint64_t>(owner,0x138);
    if(!length||capacity<length||capacity>1048576)return 2;
    const char* file=capacity<16?static_cast<const char*>(owner)+0x120:field<const char*>(owner,0x120);
    if(!file)return 2;
    constexpr const char* paths[]{"entities/bunker_vr/weapons/revolver_physical.ent",
        "entities/bunker_vr/weapons/shotgun_physical.ent"};
    for(unsigned kind=0;kind<2;++kind)if(length==std::strlen(paths[kind])&&
        !std::memcmp(file,paths[kind],size_t(length)))return kind;
    return 2;
}
}
void flushWeaponPickupConstruction() {
    if(weaponPickupConstruction.token&&!weaponPickupConstruction.scope&&!weaponPickupConstruction.abort&&
       !weaponPickupLease.pending(weaponPickupConstruction.token,GetTickCount64()))
        weaponPickupConstruction.abort=true;
    if(!weaponPickupConstruction.token||!weaponPickupConstruction.abort||physicsDepth||destructionDepth)return;
    const auto pending=weaponPickupConstruction;
    if(pending.recovery&&!pending.authorized){weaponPickupConstruction={};return;}
    void* map=weaponPickupCurrentMap();
    if(!map||reinterpret_cast<uintptr_t>(field<void*>(map,0x378))!=pending.world||field<uint8_t>(map,0x355))return;
    void* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&pending.owner);
    if(physicalWeaponOwnerKind(owner)>1){weaponPickupConstruction={};return;}
    // Restore only this actor's held graphs before queuing native deletion.
    for(unsigned side=0;side<2;++side){
        auto& hold=gameplayHolds[side];
        if(hold.body&&hold.world==pending.world&&hold.semantic.entityID==pending.owner){
            hold.releasePending=true;if(!releaseGameplayHold(side,__FILE__,__LINE__))return;
        }
    }
    map=weaponPickupCurrentMap();
    if(!map||reinterpret_cast<uintptr_t>(field<void*>(map,0x378))!=pending.world||field<uint8_t>(map,0x355))return;
    owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&pending.owner);
    weaponPickupConstruction={}; // Reentrant teardown must not replay cleanup.
    // Verified cLuxMap::DestroyEntity queues deletion (+610) exactly once.
    if(physicalWeaponOwnerKind(owner)<2)reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::map_queue_entity_destruction_entry)(map,owner);
}
bool bindNativeWeaponPickupCarrier(uint64_t token,const EntityIdentity& ownerID) {
    // Supported troubleshooting (R19 reload regrab): the refusing gate, bounded.
    static unsigned bindReports=0;
    auto refuse=[&](const char* gate){if(log&&bindReports<16){++bindReports;log("Weapon pickup bind refused: gate=%s",gate);}return false;};
    const auto* receipt=weaponPickupLease.read(token,scriptExecutionScope(),GetTickCount64());
    if(!receipt)return refuse("receipt");
    if(weaponPickupConstruction.token||physicsDepth||destructionDepth)return refuse("busy");
    void* map=weaponPickupCurrentMap();
    if(!map||reinterpret_cast<uintptr_t>(field<void*>(map,0x378))!=receipt->world||field<uint8_t>(map,0x355))return refuse("map");
    void* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&ownerID);
    const unsigned kind=physicalWeaponOwnerKind(owner);
    if(kind>1)return refuse("kind");
    if(field<uint8_t>(owner,0x3f8))return refuse("owner+0x3f8");
    if(receipt->inventoryDraw&&receipt->kind!=kind)return refuse("draw-kind");
    const bool recovery=ownerID==receipt->source;
    if(recovery&&!inspectNativeWeaponCarrier(receipt->epoch,ownerID,true,kind))return refuse("inspect");
    weaponPickupConstruction={token,receipt->scope,receipt->epoch,receipt->world,ownerID,false,recovery,!recovery};
    // R15 (R12 #12 across save/load): a recovery source is a VR carrier actor
    // (gun_pickup_receipt.hps: file revolver/shotgun_physical.ent), which
    // exists only after the player held and released that gun. The entity and
    // its file are saved; the in-memory release record is not. Re-record it so
    // a later grab anywhere adopts Henri's grip, as in the session it dropped.
    if(recovery)noteReleasedWeapon(receipt->epoch,ownerID);
    return true;
}
bool parkNativeWeaponDraw(uint64_t token,const EntityIdentity& owner) {
    const auto* receipt=weaponPickupLease.read(token,scriptExecutionScope(),GetTickCount64());
    auto& pending=weaponPickupConstruction;
    if(!receipt||!receipt->inventoryDraw||receipt->side>1||pending.token!=token||
       pending.owner!=owner||pending.recovery||pending.abort||!pending.authorized||
       !inspectNativeWeaponCarrier(receipt->epoch,owner,false,receipt->kind))return false;
    if(!weaponPickupLease.park(token,scriptExecutionScope(),GetTickCount64(),targetTicks[receipt->side]))return false;
    pending.scope=0;pending.parkedStep=handPhysicsSteps[receipt->side];return true;
}
bool parkNativeWeaponRecovery(uint64_t token,const EntityIdentity& owner) {
    auto& pending=weaponPickupConstruction;
    const auto* receipt=weaponPickupLease.read(token,scriptExecutionScope(),GetTickCount64());
    if(!receipt||receipt->inventoryDraw||receipt->source!=owner||receipt->side>1||
       pending.token!=token||pending.owner!=owner||!pending.recovery||!pending.authorized||
       pending.abort||pending.recoveryPrepared||physicsDepth||destructionDepth||grabIntent.busy())return false;
    const auto value=*receipt;
    auto* assembly=currentCarrierMechanism(value.epoch,owner);
    if(!assembly)assembly=currentCarrierMechanism(value.epoch,owner,1);
    if(!assembly||reinterpret_cast<uintptr_t>(assembly->world)!=value.world||
       !inspectNativeWeaponCarrier(value.epoch,owner,true,assembly->kind))return false;
    const unsigned kind=assembly->kind;
    // This can propagate native dirty state. Do it before waiting for a NEW
    // input sample, without claiming a hand or changing any body transform.
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::entity_set_interacted)(assembly->owner,true);
    assembly=currentCarrierMechanism(value.epoch,owner,kind);
    if(!assembly||reinterpret_cast<uintptr_t>(assembly->world)!=value.world||
       pending.token!=token||pending.abort||!targetTicks[value.side]||
       !weaponPickupLease.parkRecovery(token,scriptExecutionScope(),GetTickCount64(),targetTicks[value.side],kind))return false;
    pending.recoveryPrepared=true;pending.scope=0;pending.parkedStep=handPhysicsSteps[value.side];return true;
}
int resumeNativeWeaponRecovery(uint64_t token,const EntityIdentity& owner) {
    const auto now=GetTickCount64();const auto* receipt=weaponPickupLease.pending(token,now);
    auto& pending=weaponPickupConstruction;
    if(!receipt||receipt->inventoryDraw||receipt->source!=owner||pending.token!=token||
       pending.owner!=owner||pending.scope||pending.abort||!pending.recovery||!pending.authorized||
       !pending.recoveryPrepared||physicsDepth||destructionDepth||!scriptExecutionScope())return -1;
    const auto value=*receipt;const unsigned side=value.side;
    const auto* state=scriptLifecycle();const auto* hand=bodyLeases.find(value.hand);
    if(side>1||!state||state->epoch!=value.epoch||!bvr_world_interaction_enabled(state)||
       !hand||!hand->warmed||hand->epoch!=value.epoch||hand->world!=value.world||
       bodyLeases.at(side)!=value.hand||gameplayHolds[side].body||heldGrips.at(side)||
       grabIntent.busy()||grabOwnerPreparation.reservation)return -1;
    if(!weaponPickupLease.newerSample(token,now,targetTicks[side]))return 0;
    if(!nativeHandGripHolding(value.hand,value.input,value.press))return -1;
    NativeHandPressIdentity completed;
    if(!readNativeHandPressIdentity(value.hand,completed)||completed.step<=pending.parkedStep)return 0;
    auto* assembly=currentCarrierMechanism(value.epoch,owner,value.kind);
    if(!assembly||reinterpret_cast<uintptr_t>(assembly->world)!=value.world||
       !inspectNativeWeaponCarrier(value.epoch,owner,true,value.kind))return -1;
    NativeHandTouch touches[128];unsigned count=0;
    if(!readNativeHandTouches(value.hand,completed.step,touches,count))return 0;
    if(weaponContactTrace246()&&log){static unsigned reports319=0;if(reports319++<8){
        Matrix frame319;
        if(carrierPartPose(*assembly,assembly->frame,frame319))
            for(unsigned i=0;i<count;++i)for(unsigned part=0;part<assembly->count;++part){
                if(touches[i].body!=assembly->bodies[part].wrapper)continue;
                const auto local=transform(inverseRigid(frame319),touches[i].position);
                log("Gun contact319: phase=resume side=%u index=%u part=%u count=%u local=(%.9g,%.9g,%.9g)",
                    side,i,part,count,local.x,local.y,local.z);
            }
    }}
    // Revalidate real contact with this accepted source. No new input edge is
    // invented and no neighboring gun can inherit the old pickup permission.
    for(unsigned i=0;i<count;++i)for(unsigned part=0;part<assembly->count;++part){
        if(touches[i].body!=assembly->bodies[part].wrapper)continue;
        Matrix pose;if(!carrierPartPose(*assembly,part,pose))return -1;
        if(!weaponPickupLease.resumeRecovery(token,scriptExecutionScope(),GetTickCount64(),targetTicks[side],
            assembly->bodies[part].identity,pose,touches[i].position))return -1;
        pending.scope=scriptExecutionScope();return 1;
    }
    return 0; // bounded by the original lease; withdrawal never grants a hold
}
int resumeNativeWeaponDraw(uint64_t token,const EntityIdentity& source,const EntityIdentity& owner) {
    const auto reject=[&](unsigned line){
        // Supported troubleshooting (R22, bounded): the gate that refused a
        // pending holster draw (user 1239 session: ready=-1, no reason).
        static unsigned reports=0;
        if((weaponContactTrace246()||reports++<16)&&log)log("Gun resume274: reject token=%llu line=%u",static_cast<unsigned long long>(token),line);
        return -1;
    };
    const auto now=GetTickCount64();
    const auto* receipt=weaponPickupLease.pending(token,now);
    auto& pending=weaponPickupConstruction;
    if(!receipt||receipt->source!=source||pending.token!=token||pending.scope||
       pending.owner!=owner||pending.abort||pending.recovery||!pending.authorized||
       physicsDepth||destructionDepth||!scriptExecutionScope())return reject(__LINE__);
    const auto value=*receipt;const auto side=value.side;const auto* state=scriptLifecycle();
    const auto* hand=bodyLeases.find(value.hand);
    if(side>1||!state||state->epoch!=value.epoch||!bvr_world_interaction_enabled(state)||
       !hand||!hand->warmed||hand->world!=value.world||hand->epoch!=value.epoch||
       bodyLeases.at(side)!=value.hand||gameplayHolds[side].body||heldGrips.at(side)||
       grabIntent.busy()||grabOwnerPreparation.reservation)return reject(__LINE__);
    if(!weaponPickupLease.newerSample(token,now,targetTicks[side]))return 0;
    if(weaponContactTrace246()&&log)log("Gun resume274: continuation token=%llu side=%u age=%llu held=%d",static_cast<unsigned long long>(token),side,static_cast<unsigned long long>(now-targetTicks[side]),nativeHandGripHolding(value.hand,value.input,value.press));
    if(!nativeHandGripHolding(value.hand,value.input,value.press))return reject(__LINE__);
    NativeHandPressIdentity completed;
    if(!readNativeHandPressIdentity(value.hand,completed)||completed.step<=pending.parkedStep)return 0;
    void* map=weaponPickupCurrentMap();
    void* internal=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&source);
    if(!map||!internal||field<void*>(internal,0x228)!=map||field<uint8_t>(internal,0x610)||
       reinterpret_cast<uintptr_t>(field<void*>(map,0x378))!=value.world)return reject(__LINE__);
    WeaponAssembly* assembly=nullptr;
    for(auto& a:weaponAssemblies)if(a.identity==owner&&reinterpret_cast<uintptr_t>(a.world)==value.world){assembly=&a;break;}
    if(!assembly||assembly->kind!=value.kind||!weaponAssemblyLive(*assembly)||
       !inspectNativeWeaponCarrier(value.epoch,owner,false,value.kind))return reject(__LINE__);
    HandBodyState physical;Matrix socket,frame,poses[9];
    if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose)||
       !weaponItemSocketForHand(value.kind,side,socket)||!carrierPartPose(*assembly,assembly->frame,frame))return reject(__LINE__);
    const auto delta=multiply(multiply(physical.pose,socket),inverseRigid(frame));
    for(unsigned i=0;i<assembly->count;++i){
        if(!carrierPartPose(*assembly,i,poses[i]))return reject(__LINE__);
        poses[i]=multiply(delta,poses[i]);if(!rigidMatrix(poses[i]))return reject(__LINE__);
    }
    const auto module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    if(!callback||!setMatrix)return reject(__LINE__);
    for(unsigned i=0;i<assembly->count;++i)
        if(reinterpret_cast<uintptr_t>(callback(assembly->bodies[i].raw))!=imageBase+bvr::retail::physics_transform_callback)return reject(__LINE__);
    // Renew only the already-consumed inventory source. This publishes no new
    // contact edge. All matrices are validated while the entire prop is inactive.
    if(!weaponPickupLease.resume(token,scriptExecutionScope(),GetTickCount64(),targetTicks[side]))return reject(__LINE__);
    pending.scope=scriptExecutionScope();
    for(unsigned i=0;i<assembly->count;++i){
        float native[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=poses[i].m[r*4+c];
        const auto raw=assembly->bodies[i].raw;setMatrix(raw,native);callback(raw)(raw,native,0);
    }
    return weaponAssemblyLive(*assembly)?1:-1;
}
bool authorizeNativeWeaponRecovery(uint64_t token,const EntityIdentity& owner) {
    auto& pending=weaponPickupConstruction;
    const auto* receipt=weaponPickupLease.read(token,pending.scope,GetTickCount64());
    const auto* nomination=grabIntent.read(grabOwnerPreparation.intent);
    if(!receipt||receipt->source!=owner||pending.token!=token||pending.owner!=owner||
       pending.abort||!pending.recovery||pending.authorized||!scriptExecutionScope()||
       !nomination||nomination->ownerID!=owner||nomination->scriptScope!=pending.scope||
       !grabIntent.wasDispatched(grabOwnerPreparation.intent))return false;
    // Called once by the ItemHandler observer after AddItem/Copy/OnPickUp.
    // From here a failure must retire the physical duplicate; before this
    // point, native rejection must leave the original dropped actor intact.
    pending.authorized=true;
    return true;
}
bool completeNativeWeaponPickup(uint64_t token,const EntityIdentity& owner) {
    const auto pending=weaponPickupConstruction;
    if(!token||pending.token!=token||pending.owner!=owner||pending.abort||pending.scope!=scriptExecutionScope())return false;
    for(unsigned side=0;side<2;++side){
        const auto& hold=gameplayHolds[side];
        if(hold.body&&!hold.releasePending&&hold.epoch==pending.epoch&&hold.world==pending.world&&
           hold.semantic.entityID==owner&&liveGameplayOwner(hold)){
            weaponPickupConstruction={};return true;
        }
    }
    return false;
}
void finishNativeWeaponPickup(uint64_t token){
    weaponPickupLease.finish(token);
    if(token&&weaponPickupConstruction.token==token)weaponPickupConstruction.abort=true;
    flushWeaponPickupConstruction();
}
#include "weapon_draw_clearance.inc"
#include "gun_aim_space_scan.inc"
uint64_t commitNativeWeaponPickup(uint64_t token,const EntityIdentity& source,const EntityIdentity& owner) {
    const auto reject251=[&](unsigned line){
        if(weaponContactTrace246()){static unsigned reports=0;if(reports++<32&&log)
            log("Gun draw251: reject token=%llu line=%u",static_cast<unsigned long long>(token),line);}
        // R22 supported troubleshooting (user 1239 session: holster draws in
        // the bunker refused at commit with no reason recorded). Bounded.
        else {static unsigned production=0;if(production++<16&&log)
            log("Weapon pickup commit refused: line=%u token=%llu",line,static_cast<unsigned long long>(token));}
        return uint64_t{0};
    };
    const auto* receipt=weaponPickupLease.read(token,scriptExecutionScope(),GetTickCount64());
    if(!receipt||receipt->source!=source||weaponPickupConstruction.token!=token||
       weaponPickupConstruction.owner!=owner||weaponPickupConstruction.abort||
       !weaponPickupConstruction.authorized)return reject251(__LINE__);
    const auto identity=*receipt;
    // One attempt after native acceptance. No source dereference or replay of
    // its callback, including when allocation or collider handoff fails.
    weaponPickupLease.finish(token);
    const auto* state=scriptLifecycle();const unsigned side=identity.side;
    const auto* lease=bodyLeases.find(identity.hand);
    if(!state||state->epoch!=identity.epoch||!bvr_world_interaction_enabled(state)||
       physicsDepth||destructionDepth||grabIntent.busy()||grabOwnerPreparation.reservation||
       side>1||bodyLeases.at(side)!=identity.hand||!lease||!lease->warmed||
       lease->epoch!=identity.epoch||lease->world!=identity.world||
       gameplayHolds[side].body||heldGrips.at(side)||
       !nativeHandGripHolding(identity.hand,identity.input,identity.press)||
       !targetTicks[side]||GetTickCount64()-targetTicks[side]>100){
        {static unsigned boundaryReports=0;
        if((weaponContactTrace246()||boundaryReports++<8)&&side<2&&log)log("Gun draw251: hand boundary side=%u targetAge=%llu holding=%d state=%d physics=%d destruction=%d intent=%d prep=%d lease=%d warm=%d gameplay=%d grip=%d",
            side,static_cast<unsigned long long>(GetTickCount64()-targetTicks[side]),
            nativeHandGripHolding(identity.hand,identity.input,identity.press),
            state&&state->epoch==identity.epoch&&bvr_world_interaction_enabled(state),int(physicsDepth),int(destructionDepth),
            grabIntent.busy(),grabOwnerPreparation.reservation!=0,bodyLeases.at(side)==identity.hand&&lease!=nullptr,
            lease&&lease->warmed,gameplayHolds[side].body!=0,heldGrips.at(side)!=0);}
        return reject251(__LINE__);
    }
    auto* a=currentCarrierMechanism(identity.epoch,owner);
    if(!a)a=currentCarrierMechanism(identity.epoch,owner,1);
    if(!a||reinterpret_cast<uintptr_t>(a->world)!=identity.world||
       !inspectNativeWeaponCarrier(identity.epoch,owner,true,a->kind)||
       (field<uint8_t>(a->owner,0x3f8)&&!weaponPickupConstruction.recoveryPrepared))return reject251(__LINE__);
    const unsigned kind=a->kind;
    if(identity.inventoryDraw){
        // A holster is a source of an existing inventory item, not a world
        // contact. Test every actual part at its constructed pose before it
        // can acquire a hand. Ignore only this assembly and its owning palm;
        // the other hand and nearby props remain solid query obstacles.
        const auto started=GetTickCount64();
        for(unsigned i=0;i<a->count;++i){
            DrawObstacle obstacle;
            const auto clear=weaponDrawClearance(*a,i,lease->body,&obstacle);
            if(clear!=ShapeQuery::Clear){
                // Supported troubleshooting: which solid refused the drawn gun
                // (mass 0 = static world geometry), relative to the palm.
                static unsigned placementReports=0;
                if((weaponContactTrace246()||placementReports++<8)&&log){
                    HandBodyState palm;const bool palmKnown=handJoints[side].snapshot(palm);
                    const float dx=palmKnown?obstacle.position.x-palm.pose.m[3]:0,dy=palmKnown?obstacle.position.y-palm.pose.m[7]:0,dz=palmKnown?obstacle.position.z-palm.pose.m[11]:0;
                    log("Gun draw254: placement kind=%u part=%u query=%u obstacle=%d mass=%g character=%d bodyFromPalm=(%.3f,%.3f,%.3f)",
                        kind,i,unsigned(clear),obstacle.found,obstacle.mass,obstacle.character,dx,dy,dz);
                }
                return reject251(__LINE__);
            }
        }
        if(weaponContactTrace246()&&log)log("Gun draw254: clearance kind=%u milliseconds=%llu",kind,
            static_cast<unsigned long long>(GetTickCount64()-started));
    }
    if(source==owner){
        bool unchanged=false;
        for(unsigned part=0;part<a->count;++part)if(a->bodies[part].identity==identity.body){
            Matrix pose;if(!carrierPartPose(*a,part,pose))return reject251(__LINE__);
            unchanged=std::memcmp(&pose,&identity.pose,sizeof(pose))==0;break;
        }
        if(!unchanged)return reject251(__LINE__);
    }
    HandBodyState hand;Matrix object;
    if(!handJoints[side].snapshot(hand)||!rigidMatrix(hand.pose)||
       !rigidMatrix(handRequests[side].target)||!carrierPartPose(*a,a->frame,object))return reject251(__LINE__);
    GameplayHold next;next.hand=identity.hand;next.epoch=identity.epoch;next.world=identity.world;
    next.inputEpoch=identity.input;next.press=identity.press;
    // Inventory draws explicitly originate at the authored handle. Direct
    // pickups still classify their real contact before adopting that pose.
    next.weaponHandleChecked=identity.inventoryDraw;next.weaponHandleEligible=identity.inventoryDraw;
    next.semantic={identity.epoch,identity.world,reinterpret_cast<uintptr_t>(a->owner),owner};
    next.localPoint=transform(inverseRigid(object),identity.point);
    const auto reservation=grabOwners.reserve(next.semantic,side);
    if(!reservation.token)return reject251(__LINE__);
    if(reservation.kind!=GrabOwners::Begin::First||!grabOwners.start(reservation.token)){
        grabOwners.abort(reservation.token);return reject251(__LINE__);
    }
    if(!weaponPickupConstruction.recoveryPrepared)
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::entity_set_interacted)(a->owner,true);
    // Re-resolve after dirty propagation; do not reuse a borrowed registry slot
    // if a native callback retired or reused its owner/world in the meantime.
    a=currentCarrierMechanism(identity.epoch,owner,kind);
    if(!a||reinterpret_cast<uintptr_t>(a->world)!=identity.world||!liveGameplayOwner(next)||
       !nativeHandGripHolding(identity.hand,identity.input,identity.press)){
        if(weaponContactTrace246()&&log){
            const auto e=gripEdges[side].observe();const auto now=GetTickCount64();
            const auto* live=bodyLeases.find(identity.hand);const auto* lifecycle=scriptLifecycle();
            log("Gun recovery299: side=%u edgeBody=%llu expectedHand=%llu generation=%llu expectedGeneration=%llu press=%lld expectedPress=%lld consumed=%lld pressed=%d edgeAge=%llu lease=%d warm=%d tracked=%d retained=%d pause=%d inventory=%d cinematic=%d",
                side,e.body,identity.hand,e.generation,identity.input,e.press,identity.press,e.consumed,e.pressed,
                static_cast<unsigned long long>(now-e.sampleTime),live!=nullptr,live&&live->warmed,handRequests[side].tracked,handRequests[side].retainedSafe,
                lifecycle&&lifecycle->pause,lifecycle&&lifecycle->inventory,lifecycle&&lifecycle->cinematic);
        }
        if(weaponContactTrace246()&&log)log("Gun draw253: after native state assembly=%d world=%d owner=%d grip=%d age=%llu",
            a!=nullptr,a&&reinterpret_cast<uintptr_t>(a->world)==identity.world,liveGameplayOwner(next),
            nativeHandGripHolding(identity.hand,identity.input,identity.press),
            static_cast<unsigned long long>(GetTickCount64()-targetTicks[side]));
        grabOwners.abort(reservation.token);return reject251(__LINE__);
    }
    Matrix current;
    if(!carrierPartPose(*a,a->frame,current)||std::memcmp(&current,&object,sizeof(object))||
       !grabOwners.commit(reservation.token)){grabOwners.abort(reservation.token);return reject251(__LINE__);}
    next.body=replaceNativeHeldGraph(next.epoch,side,a->world,a->bodies[a->frame].wrapper,a->owner);
    if(!next.body){grabOwners.released(side);return reject251(__LINE__);}
    float displayed[19]{};
    if(!next.anchor.capture(next.epoch,next.body,handRequests[side].target,hand.pose,object,identity.point)||
       !readNativeDisplayedCurls(next.epoch,side,next.hand,displayed)||
       !solveHeldFingers(next,side,handRequests[side].curl,true,displayed)){
        next.releasePending=true;gameplayHolds[side]=next;releaseGameplayHold(side,__FILE__,__LINE__);return reject251(__LINE__);
    }
    if(token==supportZoneIntent){
        next.supportZone=true;supportZoneIntent=0;
        const auto edge=gripEdges[side].observe();
        static unsigned reports=0;
        if(log&&reports++<8)log("Zone support commit edge: side=%u line=%d edgeBody=%d edgePress=%lld holdPress=%lld consumed=%lld pressed=%d resets=%u why=%u",
            side,__LINE__,edge.body==next.hand,static_cast<long long>(edge.press),static_cast<long long>(next.press),
            static_cast<long long>(edge.consumed),edge.pressed,edge.resets,static_cast<unsigned>(edge.resetWhy));
    }
    next.acquisitionCommitted=true;gameplayHolds[side]=next;
    invalidateNativeWeaponReleaseForGrip(a->world,a->owner,next.semantic.entityID);
    invalidateContacts(field<void*>(a->world,0x240));
    queueScriptHaptic(next.epoch,next.inputEpoch,side,HapticCue::Confirm);
    return next.body;
}
uint64_t transferNativeInventoryBodyForTool(uint64_t epoch,uint64_t inputEpoch,unsigned side,HandTool tool,void* world,void* body,void* owner) {
    const auto* state=scriptLifecycle();
    const bool round=tool==HandTool::RevolverRound||tool==HandTool::ShotgunRound;
    auto reject=[&](const char* reason){
        if(round&&privatePhysicalRoundSourceFrame())log("Native production inventory handoff rejected: reason=%s",reason);
        // Bounded production troubleshooting for the burning-flare handoff (R13 #9).
        static unsigned flareReports=0;
        if(tool==HandTool::Flare&&flareReports<12){++flareReports;log("Flare inventory handoff rejected: reason=%s",reason);}
        return uint64_t{0};
    };
    // R38 A2: the burning flare goes to whichever hand held the unlit flare (the caller's side).
    if(side>=2||(tool==HandTool::Flare?false:!round)||
       !state||!scriptExecutionScope()||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||
       physicsDepth||destructionDepth||grabIntent.busy()||grabOwnerPreparation.reservation||
       gameplayHolds[side].body||heldGrips.at(side)||!nativeInteractionOwnerLive(epoch,world,body,owner))return reject("state-or-existing-owner");
    const auto handTicket=bodyLeases.at(side);const auto* lease=bodyLeases.find(handTicket);
    uint64_t generation=0;int64_t press=0;
    // R13 #9: a flare equipped by a world grab is held by the grab's own press,
    // which survived the tool rebuild without an identity (adoptContinuingPress).
    const bool continuity=lease&&(inventoryGripEdges[side].heldIdentity(handTicket,GetTickCount64(),generation,press)||
        (tool==HandTool::Flare&&inventoryGripEdges[side].adoptContinuingPress(handTicket,GetTickCount64(),generation,press)));
    if(!lease||!lease->warmed||lease->epoch!=epoch||lease->world!=reinterpret_cast<uintptr_t>(world)||
       !continuity||generation!=inputEpoch||
       !targetTicks[side]||GetTickCount64()-targetTicks[side]>100||field<uint8_t>(owner,0x3f8)||!field<uint8_t>(owner,0x3c9))return reject("lease-continuity-or-actor");
    Matrix authored[19];
    if(!toolHandPose(side,tool,authored)||std::memcmp(appliedLocal[side],authored,sizeof(authored)))return reject("authored-collider");
    HandBodyState hand;float values[16]{};Matrix object;
    if(!handJoints[side].snapshot(hand)||!rigidMatrix(hand.pose)||!rigidMatrix(handRequests[side].target))return reject("physical-hand-pose");
    void* raw=field<void*>(body,0x2b8);getBodyMatrix(raw,values);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    if(!rigidMatrix(object))return reject("round-pose");
    GameplayHold next;next.hand=handTicket;next.epoch=epoch;next.world=reinterpret_cast<uintptr_t>(world);
    next.inputEpoch=inputEpoch;next.press=press;next.inventoryOrigin=true;next.inventoryTool=tool;
    next.semantic={epoch,next.world,reinterpret_cast<uintptr_t>(owner),copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140)};
    const Vec3 grip{hand.pose.m[3],hand.pose.m[7],hand.pose.m[11]};
    next.localPoint=transform(inverseRigid(object),grip);
    const auto reserved=grabOwners.reserve(next.semantic,side);
    if(!reserved.token)return reject("owner-reservation");
    if(reserved.kind!=GrabOwners::Begin::First){grabOwners.abort(reserved.token);return reject("noninitial-owner");}
    if(!grabOwners.start(reserved.token)){grabOwners.abort(reserved.token);return reject("owner-start");}
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::entity_set_interacted)(owner,true);
    // Dirty propagation may reenter the engine. Resolve generation before any
    // subsequent borrowed-pointer access, exactly as ordinary held cleanup.
    if(!liveGameplayOwner(next)||!nativeInteractionOwnerLive(epoch,world,body,owner)||field<void*>(body,0x2b8)!=raw||
       !inventoryGripEdges[side].holding(handTicket,inputEpoch,press,GetTickCount64())){
        grabOwners.abort(reserved.token);return reject("interacted-callback");
    }
    float current[16]{};getBodyMatrix(raw,current);
    if(std::memcmp(values,current,sizeof(values))){grabOwners.abort(reserved.token);return reject("transform-changed");}
    if(!grabOwners.commit(reserved.token)){grabOwners.abort(reserved.token);return reject("owner-commit");}
    next.body=replaceNativeHeldGraph(epoch,side,world,body,owner);
    if(!next.body){grabOwners.released(side);return reject("held-graph");}
    if(!next.anchor.capture(epoch,next.body,handRequests[side].target,hand.pose,object,grip)){
        next.releasePending=true;gameplayHolds[side]=next;releaseGameplayHold(side,__FILE__,__LINE__);return reject("held-anchor");
    }
    gameplayHolds[side]=next;
    invalidateContacts(field<void*>(world,0x240));
    return next.body;
}
uint64_t transferNativeInventoryBody(uint64_t epoch,uint64_t inputEpoch,unsigned side,void* world,void* body,void* owner) {
    return side<2?transferNativeInventoryBodyForTool(epoch,inputEpoch,side,HandTool::Flare,world,body,owner):0;
}
uint64_t transferNativeRoundBody(uint64_t epoch,uint64_t inputEpoch,void* world,void* body,void* owner) {
    // Native ownership and exact source/collision validation precede transfer.
    // The caller separately owns authorization and the inventory transaction.
    int profile=-1;
    if(inspectNativeRoundShape(epoch,world,body,owner,false,&profile)!=7||
       (profile!=0&&profile!=2))return 0; // Spent cases never become live ammo.
    return transferNativeInventoryBodyForTool(epoch,inputEpoch,0,
        profile==0?HandTool::RevolverRound:HandTool::ShotgunRound,world,body,owner);
}
uint64_t transferNativeSourceRoundBody(InventoryPoseGrant& source,uint64_t token,
    const InventoryPoseBinding& binding,const EntityIdentity& expectedBody,
    uint64_t hand,void* world,void* body,void* owner) {
    sourceBlockers={};
    if(!token||source.token()!=token||source.phase()!=InventoryPosePhase::Ready)return 0;
    const auto origin=source.source();
    auto reject=[&](const char* reason){
        if(privatePhysicalRoundSourceFrame())log("Native production source transfer rejected: reason=%s phase=%u hand=%llu",
            reason,static_cast<unsigned>(source.phase()),static_cast<unsigned long long>(hand));
        return uint64_t{0};
    };
    if(origin.physical.world!=reinterpret_cast<uintptr_t>(world)||origin.side>=2||
       source.hand()!=hand||!nativeHandWorldReady(origin.physical.epoch,world))return reject("world-or-hand");
    int profile=-1;
    // This constructor-safe inspection validates current map/body membership,
    // native owner resolution, exact source path and full native polygon data
    // before either borrowed object is read below.
    if(inspectNativeRoundShape(origin.physical.epoch,world,body,owner,false,&profile)!=7||
       (profile!=0&&profile!=2))return reject("canonical-round");
    if(copyEntityIdentity(static_cast<unsigned char*>(body)+0x30)!=expectedBody||
       copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140)!=binding.owner||
       binding.tool!=unsigned(profile==0?HandTool::RevolverRound:HandTool::ShotgunRound))return reject("actor-body-tool-identity");
    const auto* lease=bodyLeases.find(hand);
    if(!lease||!lease->warmed||lease->epoch!=origin.physical.epoch||
       lease->world!=origin.physical.world||bodyLeases.at(origin.side)!=hand)return reject("current-lease");
    // The pending actor is placed at the accepted authored grip before this
    // call. Reject a spawn inside world/prop geometry before consuming input
    // or taking native held ownership. Ignore only its own palm and the native
    // player bodies with which these authored rounds do not collide.
    float values[16]{};getBodyMatrix(field<void*>(body,0x2b8),values);Matrix placement;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)placement.m[r*4+c]=values[c*4+r];
    struct SourceSpace {void* world;uintptr_t hand;bool collideCharacter=false,invalid=false;}
        space{world,lease->body,field<uint8_t>(body,0x222)!=0};
    const auto classify=[](void* raw,void* candidate) {
        auto& query=*static_cast<SourceSpace*>(raw);
        if(!worldContains(query.world,0x20,reinterpret_cast<uintptr_t>(candidate))||
           field<void*>(candidate,0x128)!=query.world){query.invalid=true;return HeldObstacle::Solid;}
        const auto key=reinterpret_cast<uintptr_t>(candidate);
        // Native overlap745220 rejects a character pair when its peer's
        // CollideCharacter222 is false. The generic shape/world query includes
        // characters independently of that body flag. Preserve the real pair
        // policy here, including the player's separate movement capsule.
        return key==query.hand||playerBodies.contains(key)||
            (!query.collideCharacter&&field<uint8_t>(candidate,0x221))?HeldObstacle::Ignore:HeldObstacle::Solid;
    };
    const auto clearance=queryHeldWorld(reinterpret_cast<NativeWorldCollision>(imageBase+bvr::retail::world_collision),
        world,field<void*>(body,0x130),placement,body,classify,&space);
    if(privatePhysicalRoundSourceFrame())log("Native production source space: invalid=%d result=%u collideCharacter=%d",space.invalid,static_cast<unsigned>(clearance.state),space.collideCharacter);
    if(privatePhysicalRoundSourceFrame()&&clearance.state==ShapeQuery::Hit) {
        const auto* state=scriptLifecycle();
        sourceBlockers.epoch=origin.physical.epoch;sourceBlockers.logicalContext=state?state->world:0;
        sourceBlockers.scope=scriptExecutionScope();
        log("Native production source space placement: count=%u mixed=%d position=(%g,%g,%g) push=(%g,%g,%g)",
            clearance.count,clearance.mixedIgnored,placement.m[3],placement.m[7],placement.m[11],
            clearance.push.x,clearance.push.y,clearance.push.z);
        for(unsigned i=0;i<clearance.count&&i<16;++i) {
            void* candidate=clearance.bodies[i];
            if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(candidate))||field<void*>(candidate,0x128)!=world)continue;
            const auto id=copyEntityIdentity(static_cast<unsigned char*>(candidate)+0x30);
            const bool ownHand=reinterpret_cast<uintptr_t>(candidate)==space.hand;
            const bool player=playerBodies.contains(reinterpret_cast<uintptr_t>(candidate));
            void* candidateShape=field<void*>(candidate,0x130);
            const int shapeKind=candidateShape&&worldContains(world,0x10,reinterpret_cast<uintptr_t>(candidateShape))?
                field<int>(candidateShape,0x1c):-1;
            log("Native production source space body: id=%u,%u,%u self=%d ownHand=%d player=%d collide=%u character=%u shape=%d",
                id.words[0],id.words[1],id.words[2],candidate==body,ownHand,player,
                unsigned(field<uint8_t>(candidate,0x2b0)),unsigned(field<uint8_t>(candidate,0x221)),shapeKind);
            if(!ownHand&&!player&&!id.isInvalid())sourceBlockers.bodies[sourceBlockers.count++]=id;
        }
    }
    if(space.invalid||clearance.state!=ShapeQuery::Clear)return reject("spawn-space");
    if(!adoptNativeInventoryPose(source,token,binding,hand))return reject("continuity-adoption");
    const auto held=transferNativeInventoryBodyForTool(origin.physical.epoch,origin.physical.inputGeneration,
        origin.side,static_cast<HandTool>(binding.tool),world,body,owner);
    if(privatePhysicalRoundSourceFrame())log("Native production source held admission: accepted=%d ticket=%llu",held!=0,static_cast<unsigned long long>(held));
    if(held&&privatePhysicalRoundSourceFrame()) {
        // Read-only acquisition evidence, before script inventory debit. The
        // original211 failure displaced MODEL-in-hand by half a round length.
        Matrix root,local,fingers[19],actual;
        const unsigned kind=unsigned(profile/2);
        const bool valid=readNativeHandRoot(origin.physical.epoch,origin.side,root)&&
            reloadGripForHand(kind,origin.side,local,fingers)&&
            readNativeHeldRoundModelPose(origin.physical.epoch,origin.side,kind,actual);
        float error=0.f;
        if(valid) {
            const auto expected=multiply(root,local);
            for(unsigned i=0;i<16;++i)error=(std::max)(error,std::abs(actual.m[i]-expected.m[i]));
        }
        log("Native source model grip211: kind=%u ticket=%llu valid=%d maximumMatrixError=%.9g",kind,
            static_cast<unsigned long long>(held),valid,error);
    }
    return held;
}
bool readPrivateSourceBlocker(uint64_t epoch,unsigned index,EntityIdentity* body) {
    if(!body)return false;*body={};
    const auto* state=scriptLifecycle();
    if(!privatePhysicalRoundSourceFrame()||!state||state->epoch!=epoch||sourceBlockers.epoch!=epoch||
       sourceBlockers.logicalContext!=state->world||!sourceBlockers.scope||
       sourceBlockers.scope!=scriptExecutionScope()||index>=sourceBlockers.count)return false;
    *body=sourceBlockers.bodies[index];return true;
}
uint64_t nativeHeldGripTicket(uint64_t epoch,unsigned side) {
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||side>=2||gameplayHolds[side].epoch!=epoch||gameplayHolds[side].releasePending)return 0;
    return heldBodies.find(gameplayHolds[side].body)?gameplayHolds[side].body:0;
}
bool nativeAnalogRolesIdle(unsigned side) {
    // Owner-thread, value-only. Transactions can hand off to either hand.
    if(side>1||physicsDepth||destructionDepth||grabIntent.busy()||
       grabOwnerPreparation.reservation||weaponPickupConstruction.token||!grabOwners.empty())return false;
    const auto& held=gameplayHolds[side];const auto* state=scriptLifecycle();
    return !held.body&&!held.releasePending&&!heldGrips.at(side)&&!releaseRequests[side]&&
        (!state||!nativePhysicalMechanismBusy139(state->epoch,side));
}
// R88ad (holdfreezesuspend :hf-box:emptyhand, 1928/1929: "Neutral barrier waiting (private): side=0 squeeze=1.00
// held=0 why=0x2"): an empty closed grip counts as neutral after a transition (script_bridge emptyGripNeutral), but
// nativeAnalogRolesIdle also refuses for every SETTLED grab owner, so a gun kept in the other hand made the empty
// fist block world interaction until it opened. For that question only, a settled owner of the other hand is not an
// action of this hand; transactions in progress (reservation, pending release, cleanup) still refuse.
bool nativeAnalogRolesIdleForEmptyGrip(unsigned side) {
    if(side>1||physicsDepth||destructionDepth||grabIntent.busy()||
       grabOwnerPreparation.reservation||weaponPickupConstruction.token||!grabOwners.idleFor(side))return false;
    const auto& held=gameplayHolds[side];const auto* state=scriptLifecycle();
    return !held.body&&!held.releasePending&&!heldGrips.at(side)&&!releaseRequests[side]&&
        (!state||!nativePhysicalMechanismBusy139(state->epoch,side));
}
bool nativeHandHoldsEntity(uint64_t epoch,unsigned side,const EntityIdentity* entity) {
    EntityIdentity held;
    return entity&&nativeHeldEntityIdentity(epoch,side,held)&&held==*entity;
}
int prepareNativeFlareProbeHand(uint64_t epoch,void* world,const Matrix& pose,unsigned phase) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_FLARE_IGNITION_PROBE",option,4)!=1||option[0]!=L'1'||phase>3)return -1;
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||!scriptExecutionScope())return -2;
    struct Fixture {uint64_t hand=0,epoch=0;int64_t frame=0;unsigned calls=0;} ;
    static Fixture fixture;
    if(phase==3) {
        if(fixture.hand)requestNativeHandRelease(fixture.hand);
        inventoryProbeHand=0;fixture={};return 1;
    }
    wchar_t saveOption[4]{};
    const bool saveProbe=GetEnvironmentVariableW(L"BUNKER_VR_FLARE_IGNITION_SAVE_PROBE",saveOption,4)==1&&saveOption[0]==L'1';
    if(!world||!rigidMatrix(pose)||++fixture.calls>(saveProbe?1200u:180u))return -3;
    if(!fixture.hand) {
        if(bodyLeases.at(0)||bodyLeases.at(1)||gameplayHolds[0].body||gameplayHolds[1].body)return -4;
        Matrix local[19];if(!toolHandPose(1,HandTool::Flare,local))return -5;
        fixture.hand=createNativeHandBody(epoch,1,world,local,pose);fixture.epoch=epoch;
        if(!fixture.hand)return -6;
        inventoryProbeHand=fixture.hand;
    }
    const auto* hand=bodyLeases.find(fixture.hand);
    if(fixture.epoch!=epoch||!hand||hand->world!=reinterpret_cast<uintptr_t>(world))return -7;
    if(!hand->warmed)return 0;
    HandIdleInput request;request.tracked=true;request.target=pose;
    if(!driveNativeHandBody(fixture.hand,request,HandServoMode::Free))return -8;
    const int64_t frame=1000000000ll+(++fixture.frame)*16666667ll;
    sampleNativeInventoryGrip(fixture.hand,UINT64_MAX,frame,true,phase==1?1.f:0.f);
    sampleNativeHandGrip(fixture.hand,UINT64_MAX,frame,false,0.f);
    uint64_t generation=0;int64_t press=0;
    if(phase!=1)return 1;
    return inventoryGripEdges[1].heldIdentity(fixture.hand,GetTickCount64(),generation,press)&&generation==UINT64_MAX?1:0;
}
int probeNativeInventoryHandoff(uint64_t epoch,void* world,void* body,void* owner) {
    wchar_t option[4]{};
    const bool round=GetEnvironmentVariableW(L"BUNKER_VR_ROUND_HANDOFF_PROBE",option,4)==1&&option[0]==L'1';
    if(!round&&(GetEnvironmentVariableW(L"BUNKER_VR_FLARE_HANDOFF_PROBE",option,4)!=1||option[0]!=L'1'))return -1;
    const unsigned side=round?0u:1u;
    if(round&&!nativeHandWorldReady(epoch,world))return 0;
    InventoryProbeInputScope syntheticInput(true);
    if(!syntheticInput.active)return -1;
    // Private real-world fixture: stages span normal native physics updates.
    // It deliberately bypasses pull/inventory authorization and tests only the
    // physical transfer contract. Never recursively advance the live world.
    struct Fixture {uint64_t epoch=0,hand=0;EntityIdentity owner{},bodyID{};Matrix start{};unsigned stage=0,calls=0,held=0;int profile=-1;int64_t frame=0;float startX=0;bool saveArmed=false;};
    static Fixture fixture;
    auto fail=[&](const char* reason){
        log("Native inventory handoff fixture: passed=0 stage=%u reason=%s",fixture.stage,reason);
        const auto* state=scriptLifecycle();
        log("Native inventory handoff gates: physics=%d world=%d interaction=%d scope=%llu epoch=%llu",physicsReady,
            nativeHandWorldReady(epoch,world),state&&bvr_world_interaction_enabled(state),
            static_cast<unsigned long long>(scriptExecutionScope()),static_cast<unsigned long long>(epoch));
        if(fixture.hand)requestNativeHandRelease(fixture.hand);
        inventoryProbeHand=0;
        fixture.stage=99;return -1;
    };
    if(fixture.stage==99)return -1;
    if(fixture.stage==6){
        // A completed diagnostic cannot certify a different actor or world.
        // Validate membership before dereferencing any supplied borrowed body.
        return fixture.epoch==epoch&&nativeInteractionOwnerLive(epoch,world,body,owner)&&
            copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140)==fixture.owner&&
            copyEntityIdentity(static_cast<unsigned char*>(body)+0x30)==fixture.bodyID?1:-1;
    }
    wchar_t saveOption[4]{};
    const bool roundSave=round&&GetEnvironmentVariableW(L"BUNKER_VR_ROUND_HANDOFF_SAVE_PROBE",saveOption,4)==1&&saveOption[0]==L'1';
    const bool saveProbe=roundSave||(GetEnvironmentVariableW(L"BUNKER_VR_FLARE_HANDOFF_SAVE_PROBE",saveOption,4)==1&&saveOption[0]==L'1');
    if(++fixture.calls>(saveProbe?900u:240u)||!nativeInteractionOwnerLive(epoch,world,body,owner))return fail("lifetime-or-timeout");
    const auto id=copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140);
    const auto bodyID=copyEntityIdentity(static_cast<unsigned char*>(body)+0x30);
    if(!fixture.stage&&round&&(inspectNativeRoundShape(epoch,world,body,owner,false,&fixture.profile)!=7||
       (fixture.profile!=0&&fixture.profile!=2)))return fail("round-source-profile");
    const unsigned tool=static_cast<unsigned>(round?(fixture.profile==0?HandTool::RevolverRound:HandTool::ShotgunRound):HandTool::Flare);
    if(!fixture.stage){
        if(bodyLeases.at(0)||bodyLeases.at(1)||gameplayHolds[0].body||gameplayHolds[1].body)return fail("occupied");
        float raw[16]{};getBodyMatrix(field<void*>(body,0x2b8),raw);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)fixture.start.m[r*4+c]=raw[c*4+r];
        fixture.startX=fixture.start.m[3];fixture.epoch=epoch;fixture.owner=id;fixture.bodyID=bodyID;
        Matrix local[19];if(!toolHandPose(side,static_cast<HandTool>(tool),local))return fail("authored-pose");
        if(round){
            Matrix grip,frame=identity();
            const auto& profile=authoredAmmunition::profiles[fixture.profile];
            if(!leftReloadGrip(profile.weaponKind,grip,local))return fail("round-frame-or-source");
            frame.m[3]=-profile.center[0];frame.m[7]=-profile.center[1];frame.m[11]=-profile.center[2];
            fixture.start=multiply(fixture.start,multiply(frame,inverseRigid(grip)));
        }
        fixture.hand=createNativeHandBody(epoch,side,world,local,fixture.start);
        if(!fixture.hand)return fail("hand-creation");
        inventoryProbeHand=fixture.hand;
        fixture.stage=1;
    }
    if(fixture.epoch!=epoch||fixture.owner!=id||fixture.bodyID!=bodyID)return fail("identity-change");
    // A new hand must complete its dormant native outer step before drive.
    const auto* warmed=bodyLeases.find(fixture.hand);
    if(!warmed)return fail("hand-retired");
    if(!warmed->warmed)return 0;
    HandIdleInput request;request.tracked=true;request.target=fixture.start;
    if(fixture.stage>=4)request.target.m[3]+=.05f;
    if(!driveNativeHandBody(fixture.hand,request,HandServoMode::Free))return fail("drive");
    const int64_t frame=1000000000ll+(++fixture.frame)*16666667ll;
    const bool pressed=fixture.stage>=2&&fixture.stage<5;
    sampleNativeInventoryGrip(fixture.hand,77,frame,true,pressed?1.f:0.f);
    sampleNativeHandGrip(fixture.hand,77,frame,false,0.f);
    if(fixture.stage==1){
        const auto* hand=bodyLeases.find(fixture.hand);
        if(hand&&hand->warmed)fixture.stage=2;
        return 0;
    }
    if(fixture.stage==2){fixture.stage=3;return 0;}
    if(fixture.stage==3){
        // Staging omits floor physics. Restore the entity's authored gravity
        // immediately before capture, with no intervening simulation, so this
        // private held-save case exercises true original -> forced false.
        if(roundSave)reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_gravity)(body,true);
        const auto acquire=[&](){return round?transferNativeRoundBody(epoch,77,world,body,owner):transferNativeInventoryBody(epoch,77,1,world,body,owner);};
        const auto acquired=acquire();
        EntityIdentity observed;
        if(!acquired||!nativePhysicallyHeldEntity(epoch,&id)||
           !nativeHeldEntityIdentity(epoch,side,observed)||observed!=id||
           nativeInventoryHandTool(epoch,side,77)!=tool||nativeInventoryHandTool(epoch,1-side,77)||nativeInventoryHandTool(epoch,side,78)||
           acquire())return fail("acquisition-or-duplicate");
        if(!setNativeHandBodyContacts(fixture.hand,true))return fail("contacts");
        fixture.stage=4;return 0;
    }
    if(fixture.stage==4){
        if(!nativePhysicallyHeldEntity(epoch,&id))return fail("lost-hold");
        const unsigned steps=saveProbe?600u:60u;
        if(roundSave&&!fixture.saveArmed&&fixture.held>=2){
            bool gravity=false,interacted=false;
            AcquireSRWLockShared(&heldSaveLock);
            if(heldSaveActive.load(std::memory_order_acquire))for(unsigned i=0;i<heldSaveCount;++i){
                const auto& value=heldSaveValues[i];
                gravity=gravity||(value.object==reinterpret_cast<uintptr_t>(body)&&value.kind==1&&value.value);
                interacted=interacted||(value.object==reinterpret_cast<uintptr_t>(owner)&&value.kind==3&&!value.value);
            }
            ReleaseSRWLockShared(&heldSaveLock);
            if(gravity&&interacted){
                fixture.saveArmed=true;
                log("Native round held save armed: originalGravity=1 serializedInteracted=0 physicallyHeld=1 published=1");
                return 2;
            }
        }
        if(++fixture.held<steps)return 0;
        float raw[16]{};getBodyMatrix(field<void*>(body,0x2b8),raw);
        const float movement=raw[12]-fixture.startX;
        if(!std::isfinite(movement)||movement<.025f||movement>.08f)return fail("body-did-not-follow");
        log("Native inventory handoff motion: moved=%f heldSteps=%u",movement,fixture.held);
        fixture.stage=5;return 0;
    }
    if(nativePhysicallyHeldEntity(epoch,&id))return 0;
    EntityIdentity retired=id;
    if(nativeHeldEntityIdentity(epoch,side,retired)||retired!=EntityIdentity{}||nativeInventoryHandTool(epoch,side,77))return fail("released-identity");
    flushNativeGrabCleanup();
    if(!nativeInteractionOwnerLive(epoch,world,body,owner)||field<uint8_t>(owner,0x3f8))return fail("release-cleanup");
    requestNativeHandRelease(fixture.hand);inventoryProbeHand=0;fixture.stage=6;
    log("Native inventory handoff fixture: passed=1 acquired=1 duplicateRejected=1 moved=1 released=1 sameEntity=1");
    if(round)log("Native round handoff fixture: passed=1 side=0 tool=%u authoredFrame=1 acquired=1 duplicateRejected=1 moved=1 released=1 sameEntity=1",tool);
    return 1;
}
bool nativePhysicallyHeldEntity(uint64_t epoch,const EntityIdentity* entity) {
    if(!epoch||!entity)return false;
    for(unsigned side=0;side<2;++side){
        EntityIdentity held;
        if(nativeHeldEntityIdentity(epoch,side,held)&&held==*entity)return true;
    }
    return false;
}
bool nativeHeldEntityIdentity(uint64_t epoch,unsigned side,EntityIdentity& entity){
    entity={};
    if(side>=2||!nativeHeldGripTicket(epoch,side)||!liveGameplayOwner(gameplayHolds[side]))return false;
    const auto& hold=gameplayHolds[side];
    const auto* body=heldBodies.find(hold.body);
    // Validate THIS hand's graph. An independently valid hold of the same
    // entity on the other hand cannot certify this body's ownership/lifetime.
    if(!hold.semantic.owner||!body||body->epoch!=epoch||body->world!=hold.world||
       body->owner!=hold.semantic.owner||
       !nativeInteractionOwnerLive(epoch,reinterpret_cast<void*>(hold.world),
           reinterpret_cast<void*>(body->wrapper),reinterpret_cast<void*>(body->owner)))return false;
    entity=hold.semantic.entityID;return true;
}
// R28 (user: "Dog tag pose grabbing air"; mechanism_grip.h MechGripSeat): the
// item this hand holds is to sit `correction` (world) from where it is now.
// Only the hold relation changes; the held drive then carries the item there.
bool nativeReseatHeld(uint64_t epoch,unsigned side,const Matrix& correction){
    EntityIdentity id;
    if(physicsDepth||destructionDepth||!rigidMatrix(correction)||!nativeHeldEntityIdentity(epoch,side,id))return false;
    auto& hold=gameplayHolds[side];
    const auto* body=heldBodies.find(hold.body);
    if(!body||!body->wrapper||hold.weaponSupport||hold.foreEndGrip)return false;
    // R29 (1327: a second hand on a held tag was reseated too and drawn ~0.3 m
    // off its controller): only the first hand brings the item into its pinch.
    {const auto& peer=gameplayHolds[1-side];
     if(peer.body&&!peer.releasePending&&peer.semantic.owner==hold.semantic.owner)return false;}
    void* raw=reinterpret_cast<void*>(field<uintptr_t>(reinterpret_cast<void*>(body->wrapper),0x2b8));
    if(!raw)return false;
    float values[16]{};getBodyMatrix(raw,values);
    Matrix object;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    Matrix moved=multiply(correction,object);
    if(!rigidMatrix(object)||!rigidifyNearRigid(moved))return false;
    const Vec3 d{moved.m[3]-object.m[3],moved.m[7]-object.m[7],moved.m[11]-object.m[11]};
    const float distance=std::sqrt(dot(d,d));
    // The dog tag's grab box is 29 cm long; nothing farther is an item in this hand.
    // Debug pass 1 (diagnostic only): the body ORIGIN travel above includes the turn into the
    // authored grip about the pinch (the dog tag origin is 14-17 cm from its plate). What the
    // player sees jump is the gripped material point (the hold's object-local point under the
    // hand) and the turn angle; both are logged with the origin travel.
    const Vec3 gripBefore=transform(object,hold.localPoint),gripAfter=transform(moved,hold.localPoint);
    const Vec3 gd=subtract(gripAfter,gripBefore);const float gripMove=std::sqrt(dot(gd,gd));
    const float turnCos=std::clamp((correction.m[0]+correction.m[5]+correction.m[10]-1.f)*.5f,-1.f,1.f);
    const float turnDeg=std::acos(turnCos)*57.29578f;
    // R88u (user on 1906: the dog tag "slightly lerps my hands", video 13:47; log 11320 v827.08: reseat accepted
    // 121.6 mm / 37.5 deg INTO the static crate it lay against, then "Held render shift blocked" 12-62 mm for 0.33 s
    // while the force drive dragged it out). User decision: the held tag stays solid against walls and crates. The
    // seat is only taken where the tag is clear of static geometry; until then the hold keeps its grab relation (the
    // tag follows the hand where it was gripped, nothing penetrates) and the caller retries next update. Only dog
    // tags use this path (MechGripSeat).
    if(distance<=.45f){
        void* world=reinterpret_cast<void*>(body->world);
        void* shape=field<void*>(reinterpret_cast<void*>(body->wrapper),0x130);
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(world&&shape&&lease){
            AssemblyQueryContext context;context.own=lease->body;context.nativePairPolicy=true;context.staticOnly=true;
            context.collideCharacter=field<uint8_t>(reinterpret_cast<void*>(body->wrapper),0x222)!=0;
            if(const auto* other=bodyLeases.find(bodyLeases.at(1-side)))context.other=other->body;
            const auto worldQuery=reinterpret_cast<NativeWorldCollision>(imageBase+bvr::retail::world_collision);
            const auto hit=queryHeldWorld(worldQuery,world,shape,moved,reinterpret_cast<void*>(body->wrapper),classifyAssemblyObstacle,&context);
            if(hit.state!=ShapeQuery::Clear){
                static unsigned waits=0;
                if(log&&waits<24){++waits;log("Held item reseat waits: side=%u state=%u bodies=%u moveMm=%.1f (pinch pose not clear of static geometry)",
                    side,unsigned(hit.state),hit.count,distance*1000.f);}
                return false;
            }
        }
    }
    const bool accepted=distance<=.45f&&hold.anchor.reseat(epoch,hold.body,object,moved);
    if(accepted){
        hold.reseated=true;
        const Vec3 point=transform(inverseRigid(moved),transform(object,hold.localPoint));
        if(finite(point))hold.localPoint=point;
        // R35 (user on 1395: the dog tag "grabs air ... doesn't play my authored hand pose";
        // log: reseat accepted 111.6 mm, then "Held seat blocked" by 3 solid bodies at the target
        // AND at its current pose, the tag wedged among the corpse parts it lay on, so the drive
        // never brought it over and the hand was drawn on a tag left on the floor). The item is
        // placed in the pinch at once (its new anchor is that pinch); the hold then carries it.
        const auto module=GetModuleHandleW(L"Newton.dll");
        using TransformCallback=void (*)(const void*,const float*,int);
        static const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
        static const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
        static const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
        static const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
        if(callback&&setMatrix&&setVelocity&&setOmega&&reinterpret_cast<uintptr_t>(callback(raw))==imageBase+bvr::retail::physics_transform_callback){
            float m[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m[c*4+r]=moved.m[r*4+c];
            const float zero[4]{};setMatrix(raw,m);callback(raw)(raw,m,0);setVelocity(raw,zero);setOmega(raw,zero);
        }
    }
    static unsigned reports=0;
    if(log&&reports<24){++reports;log("Held item reseat: side=%u accepted=%d moveMm=%.1f gripPointMm=%.1f turnDeg=%.1f",side,accepted,distance*1000.f,gripMove*1000.f,turnDeg);}
    return accepted;
}
#include "world_round_resource397.inc"
bool consumeNativeRound113(uint64_t epoch,unsigned side,uint64_t held,void* world,void* body,void* owner,
    const EntityIdentity& ownerID,const EntityIdentity& bodyID,bool commit) {
    if(side>=2||!held||!nativeAmmoOwnerReady100||physicsDepth||destructionDepth||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId()||!ammo::kernel::idle())return false;
    const auto* state=scriptLifecycle();const auto& hold=gameplayHolds[side];
    const auto* identity=heldBodies.find(held);ammo::WorldKey key;
    if(!state||state->epoch!=epoch||hold.epoch!=epoch||hold.body!=held||hold.releasePending||
       hold.semantic.entityID!=ownerID||hold.semantic.owner!=reinterpret_cast<uintptr_t>(owner)||!identity||
       identity->epoch!=epoch||identity->world!=reinterpret_cast<uintptr_t>(world)||
       identity->wrapper!=reinterpret_cast<uintptr_t>(body)||identity->owner!=reinterpret_cast<uintptr_t>(owner)||
       !currentAmmoWorld100(world,key))return false;
    auto* current=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&ownerID);
    if(!current||current!=owner||field<uint8_t>(current,0x610)||
       !worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||
       copyEntityIdentity(static_cast<unsigned char*>(body)+0x30)!=bodyID||
       field<uintptr_t>(body,0x2b8)!=identity->raw)return false;
    const auto* row=nativeAmmoResources100.committed(key,ownerID);
    if(!row||row->terminal||!row->handle||row->factory.pending.body!=bodyID||
       row->factory.pending.bodyWrapper!=reinterpret_cast<uintptr_t>(body)||
       row->factory.pending.rawBody!=identity->raw||(row->factory.pending.profile&1))return false;
    if(!commit)return true;
    nativeAmmoResources100.markTerminal(key,ownerID);
    flushTerminalNativeAmmo108(world);
    const bool retired=nativeAmmoResources100.countOwner(key,ownerID)==0;
    static unsigned reports=0;
    if(reports++<32)log("Native ammunition consumed113: world=%llu side=%u retired=%d",
        static_cast<unsigned long long>(key.serial),side,retired);
    return retired;
}
unsigned nativeInventoryHandTool(uint64_t epoch,unsigned side,uint64_t inputGeneration){
    EntityIdentity id;
    if(side>=2||gameplayHolds[side].inputEpoch!=inputGeneration||
       !nativeHeldEntityIdentity(epoch,side,id))return 0;
    const auto& hold=gameplayHolds[side];
    if(!hold.inventoryOrigin&&hold.roundRecovery.phase()!=RoundRecoveryPhase::Staged&&
       hold.roundRecovery.phase()!=RoundRecoveryPhase::Ready)return 0;
    const auto tool=gameplayHolds[side].inventoryTool;
    if((side<2&&tool==HandTool::Flare)||tool==HandTool::RevolverRound||tool==HandTool::ShotgunRound)return static_cast<unsigned>(tool);
    return 0;
}
unsigned nativeRetainedAcquisitionTool(uint64_t epoch,unsigned side,uint64_t hand){
    if(side>=2||!hand)return 0;
    const auto& hold=gameplayHolds[side];
    const auto tool=hold.acquisitionTool;
    if(hold.hand!=hand||hold.epoch!=epoch||hold.releasePending)return 0;
    const bool stock=tool==HandTool::Shotgun && hold.caughtShotgunHandle;
    if(!stock && tool!=HandTool::RevolverRound && tool!=HandTool::ShotgunRound)return 0;
    EntityIdentity id;
    return nativeHeldEntityIdentity(epoch,side,id)?static_cast<unsigned>(tool):0;
}
bool setNativeHeldTargetOverride(uint64_t epoch,unsigned side,const EntityIdentity& owner,const Matrix& bodyPose) {
    const auto* state=scriptLifecycle();
    if(side>=2||physicsDepth||destructionDepth||!state||state->epoch!=epoch||!rigidMatrix(bodyPose))return false;
    auto& hold=gameplayHolds[side];
    if(!hold.body||hold.epoch!=epoch||hold.releasePending||hold.semantic.entityID!=owner)return false;
    if(hold.scriptTargetBody!=hold.body)hold.scriptTargetSteps=0;
    hold.scriptTarget=bodyPose;hold.scriptTargetBody=hold.body;hold.scriptTargetStamp=GetTickCount64();
    return true;
}
bool releaseNativeHeldEntity(uint64_t epoch,unsigned side,const EntityIdentity* owner,uint64_t body) {
    const auto* state=scriptLifecycle();
    if(side>=2||!owner||!body||physicsDepth||destructionDepth||!state||state->epoch!=epoch)return false;
    const auto& hold=gameplayHolds[side];
    if(hold.epoch!=epoch||hold.body!=body||hold.semantic.entityID!=*owner)return false;
    return releaseGameplayHold(side,__FILE__,__LINE__);
}
bool readNativeHeldRoundModelPose(uint64_t epoch,unsigned side,unsigned kind,Matrix& pose) {
    pose=identity();
    if(side>=2||kind>=2||!getBodyMatrix)return false;
    const auto& hold=gameplayHolds[side];EntityIdentity owner;
    if((!hold.inventoryOrigin&&hold.roundRecovery.phase()!=RoundRecoveryPhase::Ready)||
       hold.inventoryTool!=static_cast<HandTool>(kind+3)||
       !nativeHeldEntityIdentity(epoch,side,owner)){traceFineHold119("round-route-or-owner",side,hold.body);return false;}
    const auto* body=heldBodies.find(hold.body);
    if(!body||body->epoch!=epoch||body->world!=hold.world||body->owner!=hold.semantic.owner||
       !nativeInteractionOwnerLive(epoch,reinterpret_cast<void*>(hold.world),
           reinterpret_cast<void*>(body->wrapper),reinterpret_cast<void*>(body->owner))){traceFineHold119("round-body",side,hold.body);return false;}
    // nativeHeldEntityIdentity has proved current membership and ownership;
    // also reject a wrapper whose raw Newton body changed since acquisition.
    auto* wrapper=reinterpret_cast<void*>(body->wrapper);
    if(field<uintptr_t>(wrapper,0x2b8)!=body->raw){traceFineHold119("round-raw",side,hold.body);return false;}
    float values[16]{};getBodyMatrix(reinterpret_cast<void*>(body->raw),values);
    Matrix physical;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)physical.m[r*4+c]=values[c*4+r];
    if(!rigidMatrix(physical)){
        HeldServoInput observed;observed.physical=physical;
        traceFineHold119("round-matrix",side,hold.body,&observed);return false;
    }
    const auto& profile=authoredAmmunition::profiles[kind*2];
    Matrix bodyToModel=identity();
    bodyToModel.m[3]=-profile.center[0];bodyToModel.m[7]=-profile.center[1];bodyToModel.m[11]=-profile.center[2];
    // This is the authored body-origin offset. Newton mass-centre displacement
    // belongs to velocity/force calculations and must not be applied again.
    pose=multiply(physical,bodyToModel);return rigidMatrix(pose);
}
bool readPrivateRoundNominalTarget175(uint64_t epoch,unsigned side,unsigned kind,Matrix& handTarget,Matrix& modelTarget) {
    handTarget=modelTarget=identity();
    if(side>=2||kind>=2||physicsDepth||destructionDepth||grabIntent.busy()||!privatePhysicalRoundSourceFrame()||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return false;
    Matrix actual,physical,request;Vec3 velocity,omega;
    // Reuse existing membership/raw-identity and fresh tracked-hand checks.
    // No reference survives this callback and neither getter writes state.
    if(!readNativeHeldRoundModelPose(epoch,side,kind,actual)||
       !readNativeHandDrive151(epoch,side,physical,request,velocity,omega))return false;
    const auto& hold=gameplayHolds[side];const auto* hand=bodyLeases.find(bodyLeases.at(side));
    if(hold.releasePending||!hand||hold.hand!=hand->id||hold.world!=hand->world)return false;
    Matrix target;Vec3 point;
    // Evaluate the actual authored-ammo policy at its nominal requested root,
    // without capturing transient actor lag or frozen acquisition displacement.
    const bool canonicalInventoryRound218=hold.inventoryOrigin&&
        (hold.inventoryTool==HandTool::RevolverRound||hold.inventoryTool==HandTool::ShotgunRound);
    const auto source=hold.roundRecovery.physicalTarget()||canonicalInventoryRound218?
        HeldTargetSource::PhysicalContact:HeldTargetSource::Tracked;
    if(!hold.anchor.target(epoch,hold.body,request,source,target,point))return false;
    const auto& profile=authoredAmmunition::profiles[kind*2];
    Matrix offset=identity();offset.m[3]=-profile.center[0];offset.m[7]=-profile.center[1];offset.m[11]=-profile.center[2];
    const auto model=multiply(target,offset);if(!rigidMatrix(model))return false;
    handTarget=request;modelTarget=model;return true;
}
#include "private_pair_capture_210.inc"
// Set by the latest readNativeHeldHandPresentation for that side: the
// displayed hand is locked onto a still-aligning gun's authored grip.
static bool weaponAligningDisplay[2]{};
static Matrix weaponAligningRoot[2]{};
static uint64_t weaponAligningEpoch[2]{};
bool nativeWeaponAligningDisplay(unsigned side){return side<2&&weaponAligningDisplay[side];}
// R37 fix pass 3 (row 19): set by the latest readNativeHeldHandPresentation for that side when the
// drawn hand is the physical body of an aligning/staged loose round (with the hold's identity);
// native_hands draws that root through HeldSettleDisplay. Value identity only.
static bool looseRoundSettleDisplay[2]{};
static uint64_t looseRoundSettleHold[2]{};
bool nativeLooseRoundSettleDisplay(unsigned side,uint64_t& hold){
    hold=side<2?looseRoundSettleHold[side]:0;
    return side<2&&looseRoundSettleDisplay[side];
}
// Private test observer (read-only): the latest displayed weapon-hand root
// (any phase) and whether it was the aligning lock.
bool readPrivateWeaponAligningDisplay(uint64_t epoch,unsigned side,Matrix& root,bool& aligning){
    aligning=false;
    if(side>=2||weaponAligningEpoch[side]!=epoch)return false;
    root=weaponAligningRoot[side];aligning=weaponAligningDisplay[side];return true;
}
bool seatNativeChairGrip(uint64_t epoch,unsigned side,uint64_t held,const Matrix* woodInBody) {
    if(side>1 || !held || !woodInBody || nativeHeldGripTicket(epoch,side)!=held)return false;
    auto& hold=gameplayHolds[side];
    Matrix handInBody;
    if(!hold.anchor.currentHand(epoch,held,identity(),handInBody))return false;
    hold.chairShiftActive=calculateChairSurfaceShift(epoch,side,hold.hand,handInBody,*woodInBody,hold.chairShiftInHand);
    return hold.chairShiftActive;
}
HeldHandPresentation readNativeHeldHandPresentation(uint64_t epoch,unsigned side,uint64_t hand,Matrix& renderCopy,bool showChairSeat) {
    if(side<2){weaponAligningDisplay[side]=false;looseRoundSettleDisplay[side]=false;}
    if(side>=2||!epoch||!hand)return HeldHandPresentation::Invalid;
    const auto& hold=gameplayHolds[side];
    looseRoundSettleHold[side]=hold.body;
    if(!hold.body)return HeldHandPresentation::Free;
    const auto* identity=heldBodies.find(hold.body);
    const auto* lease=bodyLeases.find(hand);
    const auto* grip=heldGrips.at(side);
    const bool recoveryWarming=lease&&!lease->warmed&&authoredHeldWarmStep(
        side,*lease,handPhysicsSteps[side]+1);
    if(hold.releasePending||hold.epoch!=epoch||hold.hand!=hand||!liveGameplayOwner(hold)||!identity||!lease||!getBodyMatrix||
       !grip||grip->body!=hold.body||grip->epoch!=epoch||bodyLeases.at(side)!=hand||
       identity->epoch!=epoch||identity->world!=hold.world||lease->epoch!=epoch||lease->world!=hold.world||(!lease->warmed&&!recoveryWarming)||
       !nativeInteractionOwnerLive(epoch,reinterpret_cast<void*>(hold.world),
           reinterpret_cast<void*>(identity->wrapper),reinterpret_cast<void*>(identity->owner)))return HeldHandPresentation::Invalid;
    void* wrapper=reinterpret_cast<void*>(identity->wrapper);
    if(field<uintptr_t>(wrapper,0x2b8)!=identity->raw)return HeldHandPresentation::Invalid;
    HeldGraph graph;
    if(!captureNativeHeldGraph(reinterpret_cast<void*>(hold.world),wrapper,
        reinterpret_cast<void*>(identity->owner),graph))return HeldHandPresentation::Invalid;
    // Mechanism and articulated hand presentation has its own constraints.
    // An accepted frame hold precedes authored-pose adoption. It is already
    // an attached assembly, not a free hand eligible to query its own gun.
    const unsigned ownedWeaponKind=nativeOwnedWeaponFrameKind(epoch,side,hand);
    const bool weapon=ownedWeaponKind<2||nativeForeEndGrip(epoch,side,hand);
    const unsigned weaponParts=ownedWeaponKind==0?6u:9u;
    if(graph.staticAnchors||
       (weapon?(graph.count!=weaponParts||graph.joints!=weaponParts-1):(graph.count!=1||graph.joints)))return HeldHandPresentation::Free;
    float values[16]{};getBodyMatrix(reinterpret_cast<void*>(identity->raw),values);
    Matrix object,visual;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    const auto& visualAnchor=hold.weaponRecovery.phase()!=RoundRecoveryPhase::Empty?
        hold.weaponRecovery.presentation():hold.roundRecovery.phase()!=RoundRecoveryPhase::Empty?
        hold.roundRecovery.presentation():hold.anchor;
    if(!visualAnchor.currentHand(epoch,hold.body,object,visual))return HeldHandPresentation::Invalid;
    // R18d (1180 report #12b; tr-shotguntable: a table shotgun gripped 12 cm from
    // Henri's wrist stays aligning while it is pressed on the tabletop): as Alyx
    // (vr_hand_pickup_lock_to_object 1, vr_hand_pickup_pose_slerp 1, duration
    // 0.10 s), the displayed hand locks onto the gun's authored grip at once,
    // blended over 100 ms, while the physical hand, the alignment and its
    // native rules continue unchanged underneath. Display only.
    weaponAligningDisplay[side]=false;
    if(weapon&&!hold.weaponSupport&&hold.weaponRecovery.phase()==RoundRecoveryPhase::Aligning){
        Matrix locked;
        if(hold.weaponRecovery.target().currentHand(epoch,hold.body,object,locked)&&rigidMatrix(locked)){
            const auto now=GetTickCount64(),start=hold.weaponRecovery.startedAt();
            const float t=now>start?float(now-start)/100.f:0.f;
            const Matrix blended=blendRigid(visual,locked,t);
            if(rigidMatrix(blended)){visual=blended;weaponAligningDisplay[side]=true;}
        }
    }
    if(weapon&&!hold.weaponSupport){weaponAligningRoot[side]=visual;weaponAligningEpoch[side]=epoch;}
    // R32 (tr-pumpeject drawn-hand probe; user: floor shells/rounds "spotty", authored pose):
    // while a picked-up round aligns into Henri's pinch, the PREVIOUS (grab-time) relation
    // drew the hand rotating about the round as it turned to its authored orientation:
    // the drawn hand sat up to 255 mm from its controller for ~30 renders, then snapped
    // back 251 mm in one render at Ready (when the presentation switches to the target).
    // A lock onto the round's pinch (as the weapon lock above) still darted the drawn hand
    // 5-11 cm to the round and back over the alignment (1372: 28-68 mm per render). A
    // round is small and within the fingers' reach, so the hand stays where the player's
    // hand is: drawn on its physical body (millimetres from the controller), while the
    // round, drawn at its own body, is carried up into the pinch by the held servo. At
    // Ready the target anchor (captured on this physical hand) continues it within the
    // loose-round alignment tolerance. Display only: alignment and gates are unchanged.
    if(!weapon&&(hold.roundRecovery.phase()==RoundRecoveryPhase::Aligning||hold.roundRecovery.phase()==RoundRecoveryPhase::Staged)){
        HandBodyState physicalHand;
        if(handJoints[side].snapshot(physicalHand)&&rigidMatrix(physicalHand.pose)){
            visual=physicalHand.pose;
            // R37 debug 2d (row 19, tr-pumpejectfloor r37f2m: "Hand present jump" 15-16 mm on the first
            // held render, held=1 weight=-1, after 2-6 mm free renders): the free presentation draws the
            // same physical body PLUS the SOMA contact bridge (HandContactVisual: the last contact
            // step's solver correction fading over one step), and the held presentation dropped it at
            // once, so the remaining bridge offset popped in one render when the hold began on a hand
            // pressed onto the floor. The bridge continues to its end here (it is not re-armed while
            // held); display only.
            contactVisual[side].apply(hand,lastHandDisplayTime,visual);
            // Once the authored fingers are actually published, keep the
            // visible pinch on this shell during the last warm steps too.
            // A blocked physics seat can keep the shell near its support.
            // Check the real hand at that shell's pose before displaying it.
            if(hold.roundRecovery.phase()==RoundRecoveryPhase::Staged&&lease->warmed){
                Matrix authored;
                auto* world=reinterpret_cast<void*>(lease->world);
                auto* shape=field<void*>(reinterpret_cast<void*>(lease->body),0x130);
                if(shape&&hold.roundRecovery.target().currentHand(epoch,hold.body,object,authored)&&
                   queryNativeHandShapeInternal(epoch,world,shape,authored,side,identity->wrapper)==ShapeQuery::Clear)
                    visual=authored;
            }
            looseRoundSettleDisplay[side]=true;
        }
    }
    static const bool witness205=[](){wchar_t flag[4]{};return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_HAND_PAIR_OBSERVE205",flag,4)==1&&flag[0]==L'1';}();
    if(witness205&&!physicsDepth&&!destructionDepth&&privatePhysicalRoundSourceFrame()){
        struct Budget205 {uint64_t epoch=0,held=0,stamp=0;unsigned reports=0;};static Budget205 budgets[2];auto& budget=budgets[side];
        const auto now=GetTickCount64();if(budget.epoch!=epoch||budget.held!=hold.body)budget={epoch,hold.body,0,0};
        if(budget.reports<24&&(!budget.stamp||now-budget.stamp>=500)){
            budget.stamp=now;++budget.reports;HandBodyState physical,peerPhysical;NewtonHandJoint::ContactPoints contacts;unsigned count=0,peerCount=0;
            const bool actual=handJoints[side].snapshot(physical);const auto* peer=bodyLeases.find(bodyLeases.at(1-side));
            const bool peerValid=peer&&peer->epoch==epoch&&peer->world==hold.world&&handJoints[1-side].snapshot(peerPhysical);
            const bool snapshot=handJoints[side].snapshotContactPoints(contacts,count);
            Vec3 normal{},contact{};
            if(snapshot&&peerValid)for(unsigned i=0;i<count;++i){
                // Fresh native contact body userdata is compared as an opaque
                // identity only; never dereference a cached peer wrapper.
                if(reinterpret_cast<uintptr_t>(bodyData(contacts[i].other))==peer->body){++peerCount;normal=contacts[i].normal;contact=contacts[i].position;}}
            const auto difference=actual?heldLength(subtract(heldPosition(visual),heldPosition(physical.pose))):-1.f;
            log("Private held hand205: enabled=%d side=%u held=%llu hand=%llu step=%llu actual=%d snapshot=%d peer=%d peerContacts=%u rootGap=%g proxy=(%g,%g,%g) visual=(%g,%g,%g) target=(%g,%g,%g) peerRoot=(%g,%g,%g) contact=(%g,%g,%g) normal=(%g,%g,%g)",
                handPairEnabled205(),side,static_cast<unsigned long long>(hold.body),static_cast<unsigned long long>(hand),
                static_cast<unsigned long long>(handPhysicsSteps[side]),actual,snapshot,peerValid,peerCount,difference,
                physical.pose.m[3],physical.pose.m[7],physical.pose.m[11],visual.m[3],visual.m[7],visual.m[11],
                handRequests[side].target.m[3],handRequests[side].target.m[7],handRequests[side].target.m[11],
                peerPhysical.pose.m[3],peerPhysical.pose.m[7],peerPhysical.pose.m[11],contact.x,contact.y,contact.z,normal.x,normal.y,normal.z);
            if(actual&&snapshot&&peerValid&&peerCount)capturePrivateHandPair210(epoch,side,hold.body,hand,physical,peerPhysical,visual,object,contacts,count);
        }
    }
    if(hold.fingerBalance){
        HandBodyState palm;if(!handJoints[side].snapshot(palm)||!rigidMatrix(palm.pose))return HeldHandPresentation::Invalid;
        visual=palm.pose;
    }
    if(showChairSeat && hold.chairShiftActive){
        const Vec3 position=transform(visual,hold.chairShiftInHand);
        visual.m[3]=position.x;visual.m[7]=position.y;visual.m[11]=position.z;
    }
    renderCopy=visual;return HeldHandPresentation::Attached;
}
bool readNativeHeldFingers(uint64_t epoch,unsigned side,uint64_t hand,int64_t displayTime,
                          const float (&input)[5],Matrix (&local)[19],float* displayed) {
    PerfScope perf(Perf::HeldFingers);
    Matrix root;
    if(displayTime<=0||readNativeHeldHandPresentation(epoch,side,hand,root)!=HeldHandPresentation::Attached)return false;
    auto& hold=gameplayHolds[side];
    if(!solveHeldFingers(hold,side,input,false))return false;
    float visual[19];hold.fingerVisual.apply(epoch,hold.body,displayTime,hold.fingerCurls,visual);
    if(displayed)std::copy(visual,visual+19,displayed);
    return jointHandPose(side,visual,local);
}
// 1078 headset #11, decision A-4 (SOMA parity, s26n.c h18_update_contact_joints
// on jointed grips): on a door, lever, latch or wheel handle hold the fingers
// close with the player's live curl until each touches the anchored mechanism
// body, through the same H557/H558/H560 solver and query as loose props. The
// physical root, the anchor and the mechanism drive are unchanged.
// The body is the wrapper the mechanism script publishes this step (fresh within
// 100 ms, same world as the hand lease); its shape and Newton body are re-read
// and checked against that world before any query.
struct MechanismFingers {
    uint64_t epoch=0,lease=0,step=0;uintptr_t body=0;
    HeldFingers fingers;HeldFingerVisual visual;float curls[19]{};bool ready=false;
} mechanismFingers[2];
void clearMechanismFingers(unsigned side){if(side<2)mechanismFingers[side]=MechanismFingers{};}
// Decision A-4 snap safety: is this hand's current collision shape clear of the
// world when its physical root is shifted by `shift`? The anchored mechanism
// body and an authorised latch frame are excluded by queryNativeHandShape, so
// only other geometry (a locker leaf, a wall) can refuse the shift (gripm 1104).
bool nativeHandClearAfterShift(uint64_t epoch,unsigned side,const Vec3& shift) {
    if(side>=2||physicsDepth||destructionDepth||!finite(shift))return false;
    const uint64_t ticket=bodyLeases.at(side);
    const auto* lease=ticket?bodyLeases.find(ticket):nullptr;
    if(!lease||!lease->warmed||lease->epoch!=epoch||
       !nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return false;
    void* world=reinterpret_cast<void*>(lease->world);void* body=reinterpret_cast<void*>(lease->body);
    void* shape=field<void*>(body,0x130);
    if(!shape||field<void*>(shape,0x68)!=world)return false;
    HandBodyState physical;if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose))return false;
    Matrix pose=physical.pose;pose.m[3]+=shift.x;pose.m[7]+=shift.y;pose.m[11]+=shift.z;
    return queryNativeHandShape(epoch,world,shape,pose,side)==ShapeQuery::Clear;
}
bool readNativeMechanismFingers(uint64_t epoch,unsigned side,int64_t displayTime,const float (&input)[5],
                                const float* displayed,Matrix (&local)[19]) {
    PerfScope perf(Perf::MechFingers);
    if(side>=2||displayTime<=0||physicsDepth||destructionDepth){if(side<2)clearMechanismFingers(side);return false;}
    auto& state=mechanismFingers[side];
    const uintptr_t wrapper=scriptDoorHandWrapper(side);
    const uint64_t ticket=bodyLeases.at(side);
    const auto* lease=ticket?bodyLeases.find(ticket):nullptr;
    if(!wrapper||!lease||!lease->warmed||lease->epoch!=epoch||
       !nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world))){clearMechanismFingers(side);return false;}
    for(float value:input)if(!std::isfinite(value)||value<0||value>1){clearMechanismFingers(side);return false;}
    void* world=reinterpret_cast<void*>(lease->world);void* body=reinterpret_cast<void*>(wrapper);
    void* shape=field<void*>(body,0x130);
    const uintptr_t raw=field<uintptr_t>(body,0x2b8);
    if(!shape||!raw||field<void*>(shape,0x68)!=world||!field<void*>(shape,0x118)){clearMechanismFingers(side);return false;}
    const unsigned fit=appliedFits[side];
    if(!ensureFingerQueries(side,fit,world,true)){clearMechanismFingers(side);return false;}
    HandBodyState palm;if(!handJoints[side].snapshot(palm)||!rigidMatrix(palm.pose)){clearMechanismFingers(side);return false;}
    float native[16]{};getBodyMatrix(reinterpret_cast<void*>(raw),native);Matrix object;
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=native[c*4+r];
    if(!rigidMatrix(object)){clearMechanismFingers(side);return false;}
    float rawCurl[19]{};for(unsigned i=0;i<19;++i)rawCurl[i]=input[handJointDefinitions[side][i].finger];
    const bool fresh=state.epoch!=epoch||state.body!=wrapper||state.lease!=ticket||!state.ready;
    unsigned pairs=0;const unsigned limit=fresh?4096u:1024u;
    auto query=[&](uint32_t mask,const float (&curl)[19],HeldFingerSample& sample) {
        unsigned needed=0;for(unsigned i=0;i<19;++i)if(mask&(1u<<i))needed+=2;
        if(needed>limit-pairs)return false;pairs+=needed;
        const auto& cache=fingerQueries[side];
        return queryHeldFingerPose(reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision),world,fit,
            palm.pose,curl,mask,cache.shapes,cache.guards,shape,object,sample);
    };
    if(fresh) {
        // Same-latch seed from open to the current intent (SOMA H5755DK); the
        // first frames blend from the pose that was actually displayed.
        clearMechanismFingers(side);
        if(!state.fingers.seedWrap(epoch,wrapper,side,rawCurl,query,state.curls)){clearMechanismFingers(side);return false;}
        float previous[19]{};if(displayed)std::copy(displayed,displayed+19,previous);
        if(!beginHeldFingerVisual(state.visual,*lease,wrapper,previous,side,true)){clearMechanismFingers(side);return false;}
        state.epoch=epoch;state.body=wrapper;state.lease=ticket;state.step=0;state.ready=true;
    }
    else {
        const auto step=handPhysicsSteps[side];
        if(step&&step!=state.step) {
            if(!state.fingers.update(epoch,wrapper,step,rawCurl,query,state.curls)){clearMechanismFingers(side);return false;}
            state.step=step;
        }
    }
    float visual[19];state.visual.apply(epoch,wrapper,displayTime,state.curls,visual);
    return jointHandPose(side,visual,local);
}
bool releaseNativeHeldGrip(uint64_t epoch,unsigned side) {
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||side>=2)return false;
    auto& hold=gameplayHolds[side];
    if(!hold.body)return true;
    if(hold.epoch!=epoch)return false;
    hold.releasePending=true;
    return !physicsDepth&&!destructionDepth&&releaseGameplayHold(side,__FILE__,__LINE__);
}
void finishNativeGrabIntent(uint64_t token) {
    if(!scriptLifecycle())return;
    if(token&&grabOwnerPreparation.intent==token) {
        grabOwners.abort(grabOwnerPreparation.reservation);grabOwnerPreparation={};
    }
    grabIntent.finish(token);
}
void finishNativeGrabScriptScope(uint64_t scope) {
    if(!scriptLifecycle())return;
    weaponPickupLease.finishScope(scope);
    if(scope&&weaponPickupConstruction.scope==scope)weaponPickupConstruction.abort=true;
    if(scope&&grabOwnerPreparation.scope==scope) {
        grabOwners.abort(grabOwnerPreparation.reservation);grabOwnerPreparation={};
    }
    grabIntent.finishScope(scope);
    // Execute has returned and released its context. Failed acquisitions can
    // restore semantic state now, including when a callback opened a menu.
    // Nested scopes, physics callbacks and destruction remain fenced above.
    flushNativeGrabCleanup();
}
void* readNativeHandTouch(uint64_t ticket,uint64_t step,uint64_t revision,unsigned index,Vec3* position) {
    if(position)*position={};
    if(!position||!revision||revision!=nativeHandTouchRevision()||index>=128)return nullptr;
    NativeHandTouch contacts[128];unsigned count=0;
    // Squeeze-kept bodies follow the live ones, so a live index reads the same contact as before;
    // indices past the live count exist only for the press selector (readNativeHandPressTouchCount).
    if(!readNativeHandTouches(ticket,step,contacts,count,true)||index>=count)return nullptr;
    *position=contacts[index].position;return contacts[index].body;
}
// R37 debug 2d (row 19): the loose round a press of this hand on this physics step would be offered
// under the controller pinch (offerFloorRoundUnderControllerPinch, read-only without a press), for
// the READY tick. Same freshness rules as the touch list; the identity is re-checked in this world.
void* readNativeFloorRoundReady(uint64_t ticket,uint64_t step,uint64_t revision) {
    if(!revision||revision!=nativeHandTouchRevision())return nullptr;
    NativeHandTouch contacts[128];unsigned count=0;
    if(!readNativeHandTouches(ticket,step,contacts,count))return nullptr;
    const auto* lease=bodyLeases.find(ticket);
    if(!lease)return nullptr;
    for(unsigned side=0;side<2;++side){
        const auto& r=floorRoundReady[side];
        if(r.ticket!=ticket||r.step!=step||!r.wrapper)continue;
        if(!worldContains(reinterpret_cast<void*>(lease->world),0x20,r.wrapper))return nullptr;
        return reinterpret_cast<void*>(r.wrapper);
    }
    return nullptr;
}
void* nativeHandPhysicsBody(uint64_t epoch,unsigned side) {
    const auto* state=scriptLifecycle();
    if(side>1||physicsDepth||destructionDepth||!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||
       bvr_hands_suspended(state))return nullptr;
    const auto* lease=bodyLeases.find(bodyLeases.at(side));
    if(!lease||!lease->warmed||lease->epoch!=epoch||!handRequests[side].tracked||
       !nativeHandWorldReady(epoch,reinterpret_cast<void*>(lease->world)))return nullptr;
    return reinterpret_cast<void*>(lease->body);
}
int readNativeHandTouchCount(uint64_t ticket,uint64_t step,uint64_t revision) {
    if(!revision||revision!=nativeHandTouchRevision())return -1;
    NativeHandTouch contacts[128];unsigned count=0;
    return readNativeHandTouches(ticket,step,contacts,count)?static_cast<int>(count):-1;
}
int readNativeHandPressTouchCount(uint64_t ticket,uint64_t step,uint64_t revision) {
    if(!revision||revision!=nativeHandTouchRevision())return -1;
    NativeHandTouch contacts[128];unsigned count=0;
    return readNativeHandTouches(ticket,step,contacts,count,true)?static_cast<int>(count):-1;
}
HandPoseCommit rebuildNativeHandPose(uint64_t& ticket,unsigned fit,const Matrix (&local)[19]) {
    const auto* lease=bodyLeases.find(ticket);const auto* state=scriptLifecycle();
    if(physicsDepth||destructionDepth||!lease||!state||fit>=4||bodyLeases.at(fit%2)!=ticket||
       state->epoch!=lease->epoch||!lease->warmed||!bvr_world_ready(state)||bvr_hands_suspended(state))return HandPoseCommit::Deferred;
    const unsigned side=fit%2;
    // Bounded troubleshooting: the gate that defers a pose change, logged only
    // when it changes (1103: the latch grip pose stayed deferred after the snap).
    static unsigned lastDefer[2]{};static unsigned deferReports=0;
    auto defer=[&](unsigned why){
        if(why!=lastDefer[side]&&deferReports<48&&log){++deferReports;
            log("Hand pose change deferred: side=%u reason=%u mode=%u clear=%u contact=%d",side,why,
                static_cast<unsigned>(handModes[side]),unsigned(contactClearSteps[side]),int(handJoints[side].hasContact()));}
        lastDefer[side]=why;return HandPoseCommit::Deferred;};
    if(gameplayHolds[side].body)return defer(1);
    if(handModes[side]!=HandServoMode::Free)return defer(2);
    if(contactClearSteps[side]<8||handJoints[side].hasContact())return defer(3);
    if(!targetTicks[side]||GetTickCount64()-targetTicks[side]>100||handAsleep[side])return defer(4);
    if(prepareNativeHandPose(ticket,fit,local)!=ShapeQuery::Clear)return defer(5);
    lastDefer[side]=0;
    HandBodyState physical;Matrix previousTarget;
    if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose)||!finite(physical.velocity)||!finite(physical.omega))return HandPoseCommit::Deferred;
    const auto old=*lease;const unsigned oldFit=appliedFits[side];Matrix oldLocal[19];
    const auto neutral633=gripEdges[side].neutralArming(ticket,GetTickCount64());
    const auto closing805=(!grabIntent.busy()&&!grabOwnerPreparation.reservation&&!heldGrips.at(side))?
        gripEdges[side].closingReceipt(ticket,GetTickCount64()):HandGripEdge::ClosingReceipt{};
    std::memcpy(oldLocal,appliedLocal[side],sizeof(oldLocal));
    HandGestureMotion motion;
    if(targetHistory[side].lastPose(previousTarget))motion.capture(old.epoch,old.world,previousTarget,physical);
    const auto candidate=candidates[side];
    // Consume before body creation: cleanup can no longer release this shape
    // after ownership transfers to a body. The unused margin is freed now.
    candidates[side].shape=nullptr;discardCandidate(side);
    if(!releaseNativeHandBody(ticket)) {
        reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(candidate.world,candidate.shape);
        return HandPoseCommit::Deferred;
    }
    ticket=adoptHandShape(old.epoch,fit,candidate.world,candidate.shape,candidate.extent,local,physical.pose);
    if(ticket){
        if(neutral633.generation)neutralGripReplacement633[side]={old.epoch,old.world,ticket,neutral633};
        if(closing805.generation)closingGripReplacement805[side]={old.epoch,old.world,ticket,closing805};
        motion.bind(ticket);gestureMotion[side]=motion;return HandPoseCommit::Staged;
    }
    // Restore the last applied geometry at the exact physical root. Never
    // substitute the controller target when either creation attempt fails.
    ticket=createNativeHandBody(old.epoch,oldFit,reinterpret_cast<void*>(old.world),oldLocal,physical.pose);
    return ticket?HandPoseCommit::Restored:HandPoseCommit::Lost;
}
#include "gun_index_commit.inc"
#include "pump_grip_native_136.inc"
#include "slide_release_pose.inc"
#include "weapon_hand_release.inc"
#include "free_hand_recovery.inc"

bool shiftTouchingHandPair(uint64_t epoch,const Matrix (&tracked)[2],Matrix (&drawn)[2],int& verdict){
    PerfScope profile(Perf::PeerHandPresentation);
    // Preserve the separation established at first peer contact during common travel.
    // The Newton pair may change manifold sides even when neither controller
    // moved relative to the other. Keep only numerical poses and lease identities.
    struct PairPose {
        uint64_t epoch=0,id[2]{},revision[2]{},lastFrame=0;
        Matrix relative{},orientation[2]{};
        Vec3 offset[2]{};
    };
    static PairPose anchor;
    const auto refused=[&](int reason){anchor={};verdict=reason;return false;};
    // prepareHandDrive renews recoveryHold for every persistent contact. The
    // actual contact lists below distinguish a peer-only hold from a world hit.
    if(!epoch || physicsDepth || destructionDepth)return refused(__LINE__);
    const HandBodyLease* hands[2]={bodyLeases.find(bodyLeases.at(0)),bodyLeases.find(bodyLeases.at(1))};
    if(!hands[0] || !hands[1] || hands[0]->epoch!=epoch ||
       !currentHandPair204(reinterpret_cast<void*>(hands[0]->body),reinterpret_cast<void*>(hands[1]->body)))return refused(__LINE__);
    Vec3 offset{};
    for(unsigned side=0;side<2;++side){
        if(!rigidMatrix(tracked[side]) || !rigidMatrix(drawn[side]))return refused(__LINE__);
        const void* peer=field<void*>(reinterpret_cast<void*>(hands[1-side]->body),0x2b8);
        bool hasPeer=false,obstructed=false;
        handJoints[side].visitContacts([&](const void* body,int){
            if(body==peer)hasPeer=true;else obstructed=true;
        });
        if(obstructed)return refused(20+int(side));
        if(!hasPeer){
            // A Newton pair can briefly have zero points while two touching
            // hands travel together. Both hands must have touched only each
            // other in the most recent completed step. This is display only.
            const Vec3 before=subtract(heldPosition(recentTouches648[0].target),heldPosition(recentTouches648[1].target));
            const Vec3 current=subtract(heldPosition(handRequests[0].target),heldPosition(handRequests[1].target));
            const auto now=bvrMonotonicMs();   // R88l (finding 6): recentTouches648 times are QPC ms
            for(unsigned h=0;h<2;++h){
                const auto& saved=recentTouches648[h];
                if(saved.hand!=hands[h]->id || saved.epoch!=epoch || saved.world!=hands[h]->world ||
                   saved.revision!=touchRevision || !saved.count || now<saved.time || now-saved.time>50 ||
                   !sameTouchingHandPair(handPhysicsSteps[h],saved.step,before,current))return refused(10+int(side));
                for(unsigned i=0;i<saved.count;++i)
                    if(saved.points[i].body!=reinterpret_cast<void*>(hands[1-h]->body))return refused(10+int(side));
            }
        }
        offset=heldAdd(offset,subtract(heldPosition(tracked[side]),heldPosition(drawn[side])));
    }
    offset=heldScale(offset,.5f);
    if(heldLength(offset)>=handRecoveryTravelLimit)return refused(__LINE__);
    const auto frame=GetTickCount64();
    const Matrix relative=multiply(inverseRigid(tracked[0]),tracked[1]);
    bool reuse=anchor.epoch==epoch && frame>=anchor.lastFrame && frame-anchor.lastFrame<=100 &&
        heldLength(subtract(heldPosition(relative),heldPosition(anchor.relative)))<=.004f &&
        heldLength(heldRotationVector(relative,anchor.relative))<=.07f;
    for(unsigned side=0;side<2 && reuse;++side){
        reuse=anchor.id[side]==hands[side]->id && anchor.revision[side]==hands[side]->revision &&
              heldLength(heldRotationVector(drawn[side],anchor.orientation[side]))<=.07f;
    }
    Matrix shifted[2]={drawn[0],drawn[1]};
    for(unsigned side=0;side<2;++side){
        const Vec3 target=reuse?heldAdd(heldPosition(tracked[side]),anchor.offset[side]):
                                heldAdd(heldPosition(drawn[side]),offset);
        if(heldLength(subtract(target,heldPosition(drawn[side])))>=handRecoveryTravelLimit)return refused(__LINE__);
        shifted[side].m[3]=target.x;shifted[side].m[7]=target.y;shifted[side].m[11]=target.z;
        int line=0;
        if(!freeHandRecoveryCorridor(side,*hands[side],drawn[side],shifted[side],true,&line))return refused(1000+int(side)*100+line);
    }
    if(!reuse){
        anchor.epoch=epoch;anchor.relative=relative;
        for(unsigned side=0;side<2;++side){
            anchor.id[side]=hands[side]->id;anchor.revision[side]=hands[side]->revision;
            anchor.orientation[side]=drawn[side];
            anchor.offset[side]=subtract(heldPosition(shifted[side]),heldPosition(tracked[side]));
        }
    }
    anchor.lastFrame=frame;
    verdict=1;drawn[0]=shifted[0];drawn[1]=shifted[1];
    return true;
}
#include "supported_shell_native.inc"
#include "gun_contact_capture_160.inc"
#include "round_recovery_commit.inc"
#include "private_round_recovery.inc"
bool setNativeHandBodyContacts(uint64_t ticket,bool enabled) {
    if(physicsDepth||destructionDepth)return false;
    const auto* lease=bodyLeases.find(ticket);
    const auto* state=scriptLifecycle();
    if(!lease||!state||state->epoch!=lease->epoch)return false;
    if(enabled&&(!lease->warmed||!bvr_world_ready(state)||bvr_hands_suspended(state)))return false;
    if(enabled&&!playerBodies.ready(lease->epoch,lease->world))return false;
    if(enabled)for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket&&
        (!targetTicks[side]||GetTickCount64()-targetTicks[side]>100))return false;
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(reinterpret_cast<void*>(lease->body),enabled);
    return true;
}
bool releaseNativeHandBody(uint64_t ticket) {
    PerfScope perf(Perf::BodyRelease);
    if(physicsDepth||destructionDepth||!scriptLifecycle())return false;
    const auto* lease=bodyLeases.find(ticket);
    if(!lease)return false;
    const HandBodyLease owned=*lease;
    for(auto& pending:neutralGripReplacement633)if(pending.hand==ticket)pending={};
    for(auto& pending:closingGripReplacement805)if(pending.hand==ticket)pending={};
    for(auto& shape:closingShapes805)if(shape.hand==ticket)shape={};
    for(auto& departure:handReleaseOffsets)if(departure.hand==ticket)departure={};
    for(unsigned side=0;side<2;++side)if(gameplayHolds[side].hand==ticket) {
        traceFineHold119("hand-retirement221",side,gameplayHolds[side].body);
        if(!releaseGameplayHold(side,__FILE__,__LINE__,ticket))return false;
    }
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket)contactVisual[side].reset();
    for(unsigned side=0;side<2;++side)if(candidates[side].ticket==ticket)discardCandidate(side);
    // 2026-11-10 performance: the finger query shapes depend only on the world
    // and the fit (ensureFingerQueries), not on this body. Destroying and
    // rebuilding up to 43 query shapes on every grip/release pose change cost
    // milliseconds (bodyRelease 2-7 ms). Keep them; reset only this ticket's
    // solve state. World teardown (and a fit or world change) still discards them.
    for(unsigned side=0;side<2;++side)if(fingerQueries[side].ticket==ticket){
        auto& q=fingerQueries[side];q.ticket=0;q.step=0;q.clearMask=0;q.first=0;q.pairs=0;
        for(unsigned f=0;f<5;++f){q.safe[f]=0;q.request[f]=0;}
    }
    // Clear first so callbacks during native release cannot reuse the ticket.
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket)handJoints[side].forget();
    bodyLeases.retire(ticket);
    {PerfScope destroyPerf(Perf::BodyDestroy);
     frontNativeBody(reinterpret_cast<void*>(owned.world),reinterpret_cast<void*>(owned.body));
     reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(reinterpret_cast<void*>(owned.world),reinterpret_cast<void*>(owned.body));}
    return true;
}
bool driveNativeHandBody(uint64_t ticket,const HandIdleInput& request,HandServoMode mode) {
    const auto reject259=[&](unsigned line){
        if(weaponContactTrace246()){static unsigned reports=0;if(reports++<16){
            const auto* current=bodyLeases.find(ticket);
            log("Gun hand drive259: rejected line=%u ticket=%llu lease=%d warm=%d tracked=%d retained=%d rigid=%d",
                line,static_cast<unsigned long long>(ticket),current!=nullptr,current&&current->warmed,
                request.tracked,request.retainedSafe,rigidMatrix(request.target));
        }}return false;
    };
    if(physicsDepth||destructionDepth)return reject259(__LINE__);
    const auto* lease=bodyLeases.find(ticket);const auto* state=scriptLifecycle();
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket){handJoints[side].park();targetTicks[side]=0;}
    // R87 C1 private fixture: no render/drive between the rejected step and the next held update. The
    // call is absorbed (accepted, target left cleared): r87f60 (1788) returned a refusal here, which the
    // presenter treats as a lost hand (native_hands driven318 -> releasePhysical) and the round was dropped
    // by the fixture itself, not by the rollback path.
    if(privateHeldReject.phase==2&&privateHeldReject.side<2&&bodyLeases.at(privateHeldReject.side)==ticket)return true;
    // R87 private fixture ":stall:refused": a REAL refusal (the production refusal path below).
    if(privateHeldRefusal.drives&&privateHeldRefusal.side<2&&bodyLeases.at(privateHeldRefusal.side)==ticket){
        if(!privateHeldRefusal.logged){privateHeldRefusal.logged=true;
            log("Private held drive refusal: side=%u drives=%u",privateHeldRefusal.side,privateHeldRefusal.drives);}
        if(!--privateHeldRefusal.drives)log("Private held drive refusal ended: side=%u held=%d",
            privateHeldRefusal.side,int(gameplayHolds[privateHeldRefusal.side].body!=0));
        return reject259(__LINE__);
    }
    if(!lease||!state||state->epoch!=lease->epoch||!lease->warmed||!bvr_world_ready(state)||
       bvr_hands_suspended(state))return reject259(__LINE__);
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket) {
        if(!request.tracked||request.retainedSafe||!rigidMatrix(request.target)||
           (request.trackedOmegaValid&&!finite(request.trackedOmega)))return reject259(__LINE__);
        for(float c:request.curl)if(!std::isfinite(c)||c<0||c>1)return reject259(__LINE__);
        if(handRequests[side].retainedSafe){targetHistory[side].reset();handIdle[side].reset();gestureMotion[side].reset();renderMotion[side].reset();}   // R88l
        HandIdleInput accepted=request;
        if(!drivePumpBinding136(ticket,request,accepted))return reject259(__LINE__);
        if(!driveWeaponSupportHand(side,ticket,request,accepted))return reject259(__LINE__);
        // R37 U2 row 3: the shotgun's primary hand aimed at the slide hand's controller (the gun
        // follows this hand in Henri's grip). The controller's angular velocity no longer
        // describes the aimed target, so it is not fed forward.
        if(pumpAimApplies(side,lease->epoch)){
            auto& b=pumpBinding136;b.primaryRaw=accepted.target;b.primaryRawStamp=GetTickCount64();
            Matrix aimed;if(aimPumpPrimaryTarget(side,lease->epoch,accepted.target,aimed,false)){accepted.target=aimed;accepted.trackedOmegaValid=false;}
        }
        // The script resolves the live native leaf and publishes values only.
        // Keep the hand solid; the native hinge motor follows raw input separately.
        Matrix doorTarget;
        if(!gameplayHolds[side].body&&scriptDoorHandTarget(lease->epoch,side,doorTarget)){
            accepted.target=doorTarget;accepted.trackedOmegaValid=false;
        }
        auto& departure=handReleaseOffsets[side];
        if(departure.hand){
            if(departure.hand!=ticket||departure.epoch!=lease->epoch||departure.world!=lease->world||gameplayHolds[side].body||
               nativePhysicalMechanismBusy139(lease->epoch,side))departure={};
            else {
                auto* world=reinterpret_cast<void*>(lease->world);
                auto* wrapper=reinterpret_cast<void*>(lease->body);
                auto* shape=field<void*>(wrapper,0x130);
                // Do not undo a collision-checked release by immediately servoing
                // the unchanged tracked hand back into the released object. Ordinary
                // solid contact stays enabled; offset ends as soon as the real
                // tracked target is clear or this hand/world ownership changes.
                if(shape&&queryNativeHandShape(lease->epoch,world,shape,request.target,side)==ShapeQuery::Clear){
                    if(privatePhysicalRoundSourceFrame()){
                        static unsigned reports709=0;HandBodyState actual709;
                        if(reports709++<24&&handJoints[side].snapshot(actual709))
                            log("Private release offset709: hand=%llu revision=%llu offset=(%g,%g,%g) actual=(%g,%g,%g) target=(%g,%g,%g)",
                                (unsigned long long)ticket,(unsigned long long)lease->revision,
                                departure.offset.x,departure.offset.y,departure.offset.z,
                                actual709.pose.m[3],actual709.pose.m[7],actual709.pose.m[11],
                                request.target.m[3],request.target.m[7],request.target.m[11]);
                    }
                    departure={};
                }
                else {accepted.target.m[3]+=departure.offset.x;accepted.target.m[7]+=departure.offset.y;accepted.target.m[11]+=departure.offset.z;departure.applied=departure.offset;}
            }
        }

        handRequests[side]=accepted;handModes[side]=mode;targetTicks[side]=GetTickCount64();
        // R88l (finding 3): one sample per accepted render target, stamped on the QPC timeline.
        renderMotion[side].push(ticket,lease->epoch,heldPosition(accepted.target),bvrMonotonicSeconds());
        if(side==pumpSide136())reaimPumpPrimary(lease->epoch);   // R37 U2 row 3
        return true;
    }
    return reject259(__LINE__);
}
bool nativeHandBodyRetained(uint64_t ticket) {
    const auto* lease=bodyLeases.find(ticket);const auto* state=scriptLifecycle();
    if(physicsDepth||destructionDepth||!lease||!lease->warmed||!state||state->epoch!=lease->epoch||
       bvr_hands_suspended(state)||
       !nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return false;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket)
        return handRequests[side].retainedSafe&&!handRequests[side].tracked&&targetTicks[side]&&GetTickCount64()-targetTicks[side]<=100;
    return false;
}
bool retainNativeHandBody(uint64_t ticket) {
    const auto* lease=bodyLeases.find(ticket);const auto* state=scriptLifecycle();
    if(physicsDepth||destructionDepth||!lease||!lease->warmed||!state||state->epoch!=lease->epoch||
       !bvr_world_ready(state)||bvr_hands_suspended(state)||
       !nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return false;
    for(unsigned side=0;side<2;++side)if(bodyLeases.at(side)==ticket) {
        if(gameplayHolds[side].body||handModes[side]!=HandServoMode::Free||!targetTicks[side]||GetTickCount64()-targetTicks[side]>100)return false;
        if(!handRequests[side].retainedSafe) {
            if(!handRequests[side].tracked)return false;
            HandBodyState body;if(!handJoints[side].snapshot(body)||!rigidMatrix(body.pose))return false;
            discardCandidate(side);discardFingerQueries(side);
            handRequests[side]={};handRequests[side].target=body.pose;handRequests[side].retainedSafe=true;
            targetHistory[side].reset();handIdle[side].reset();gestureMotion[side].reset();
            gripEdges[side].reset();inventoryGripEdges[side].reset();
        }
        handModes[side]=HandServoMode::Free;targetTicks[side]=GetTickCount64();
        return setNativeHandBodyContacts(ticket,true);
    }
    return false;
}
void reportShellPlanes(unsigned checked,unsigned hits){
    static std::atomic<unsigned> logged{0};
    if(log&&(hits||logged.fetch_add(1)<48))
        log("Private shell plane comparison: checked=%u hits=%u",checked,hits);
}
bool gunCompoundDiagnostic309(const void* pair) {
    if(!pair||!weaponContactAny246.load())return false;
    uintptr_t a=0,b=0;std::memcpy(&a,pair,8);std::memcpy(&b,static_cast<const char*>(pair)+8,8);
    for(unsigned i=0;i<26;++i){const auto raw=weaponContactRaw246[i].load();if(raw&&(raw==a||raw==b))return true;}
    return false;
}
void reportGunNegative320(uint64_t calls){
    if(!weaponContactTrace246())return;
    static std::atomic<unsigned> reports{0};
    if(reports.fetch_add(1)<16)log("Gun registry320: exactUnregisteredLeaves=%llu rootScoped=1",static_cast<unsigned long long>(calls));
}
bool offeredGunCompound694(const void* pair){
    if(!pair)return false;
    uintptr_t a=0,b=0;std::memcpy(&a,pair,8);std::memcpy(&b,static_cast<const char*>(pair)+8,8);
    for(unsigned i=20;i<26;++i){const auto raw=weaponContactRaw246[i].load();if(raw&&(raw==a||raw==b))return true;}
    return false;
}
void reportGunTransform693(const void* body,const float* proxy,const float* matrix){
    if(!weaponContactTrace246()||!body||!proxy||!getBodyMatrix)return;
    unsigned part=31;
    for(unsigned i=0;i<26;++i)if(weaponContactRaw246[i].load()==reinterpret_cast<uintptr_t>(body))part=i;
    for(unsigned i=0;i<2;++i)if(freeSolverHandRaw[i].load()==reinterpret_cast<uintptr_t>(body))part=26+i;
    static std::atomic<unsigned> rows[32]{};
    if(rows[part].fetch_add(1)>=3)return;
    float copied[16];
    if(!matrix){getBodyMatrix(body,copied);matrix=copied;}
    for(unsigned row=0;row<4;++row)
        log("Gun transform693: part=%u row=%u proxy=%.9g,%.9g,%.9g,%.9g body=%.9g,%.9g,%.9g,%.9g",part,row,
            proxy[4*row],proxy[4*row+1],proxy[4*row+2],proxy[4*row+3],
            matrix[4*row],matrix[4*row+1],matrix[4*row+2],matrix[4*row+3]);
}
bool gunNarrowTrace412(){return weaponContactTrace246();}
bool isFreeSolverHand(const void* raw){
    const auto key=reinterpret_cast<uintptr_t>(raw);
    return key&&(key==freeSolverHandRaw[0].load()||key==freeSolverHandRaw[1].load());
}
unsigned freeHandWeaponPart(const void* pair){
    if(!pair)return 0;
    const auto* bytes=static_cast<const unsigned char*>(pair);
    uintptr_t a=0,b=0;std::memcpy(&a,bytes,8);std::memcpy(&b,bytes+8,8);
    const auto other=isFreeSolverHand(reinterpret_cast<void*>(a))?b:
        isFreeSolverHand(reinterpret_cast<void*>(b))?a:0;
    if(!other)return 0;
    // The reload capture measured these three additional compound pairs
    // against the returning free hand. Registration is per live assembly.
    for(unsigned part:{2u,13u,10u,14u,17u})if(other==weaponContactRaw246[part].load())return part;
    // Same authored frame/cylinder geometry on the native animated offer.
    // Registration/retirement is independent of dynamic held ownership.
    if(other==weaponContactRaw246[22].load())return 2;
    if(other==weaponContactRaw246[25].load())return 5;
    return 0;
}
// separation_guard.inc: a degenerate Newton simplex search was ended (worker
// thread). Bounded; names the two collision classes by Newton vtable RVA.
void reportSeparationGuard(uintptr_t first,uintptr_t second,unsigned slot,unsigned calls){
    static std::atomic<unsigned> reports{0};
    const unsigned n=reports.fetch_add(1)+1;
    if(n<=16&&log)log("Newton degenerate separation guarded #%u: shapes vtable=newton+0x%llx,newton+0x%llx slot=%u supportCalls=%u (an unbounded Newton loop ended; was a hang)",
        n,static_cast<unsigned long long>(first),static_cast<unsigned long long>(second),slot,calls);
}
void reportGunAmmo787(unsigned count,unsigned positive,unsigned effects){
    if(!count)return;
    static std::atomic<unsigned> ordinary{0},failures{0};
    if((positive||effects?failures:ordinary).fetch_add(1)<64)
        log("Private gun/ammo787 comparison: separated=%u positive=%u changed=%u",count,positive,effects);
}
void reportAngular790(unsigned count,unsigned positive,unsigned effects,unsigned sweep,unsigned sweepPositive){
    if(!count&&!sweep)return;
    static std::atomic<unsigned> ordinary{0},failures{0};
    if((positive||effects||sweepPositive?failures:ordinary).fetch_add(1)<64)
        log("Private angular790 comparison: separated=%u positive=%u changed=%u sweep=%u sweepPositive=%u",count,positive,effects,sweep,sweepPositive);
}
void reportCylinderHand(unsigned count,unsigned positive,unsigned effects,unsigned part){
    if(!count)return;
    if(part==10||part==14||part==17){
        static std::atomic<unsigned> ordinary[3]{},failures[3]{};
        const unsigned slot=part==10?0:part==14?1:2;
        if((positive||effects?failures[slot]:ordinary[slot]).fetch_add(1)<32)
            log("Private shotgun loading hand comparison: part=%u separated=%u positive=%u changed=%u",part,count,positive,effects);
        return;
    }
    static std::atomic<unsigned> ordinary{0},failures{0};
    if((positive||effects?failures:ordinary).fetch_add(1)<32)
        log("Private %s/hand native comparison: separated=%u positive=%u changed=%u",part==13?"pump":part==2?"receiver":"cylinder",count,positive,effects);
}
void traceCylinderBounds419(unsigned queries,unsigned clear,unsigned positive,unsigned narrow,unsigned narrowPositive){
    if(!queries||(!clear&&!narrow))return;
    static std::atomic<unsigned> reports{0}, failReports{0};
    if((positive||narrowPositive?failReports:reports).fetch_add(1)<64)
        log("Cylinder bounds419: queries=%u supplementaryClear=%u supplementaryPositive=%u narrowClear=%u narrowPositive=%u",
            queries,clear,positive,narrow,narrowPositive);
}
void traceCylinderAdmission415(unsigned reason){
    if(!weaponContactTrace246())return;
    static std::atomic<unsigned> seen[6]{};
    if(reason<6&&seen[reason].fetch_add(1)<3)log("Cylinder admission415: reason=%u",reason);
}
void* revolverCylinderPeer413(const void* pair){
    if(!pair)return nullptr;
    const auto cylinder=weaponContactRaw246[5].load(std::memory_order_acquire);
    if(!cylinder)return nullptr;
    uintptr_t a=0,b=0;std::memcpy(&a,pair,8);std::memcpy(&b,static_cast<const char*>(pair)+8,8);
    if(!a||!b||a==b)return nullptr;
    return reinterpret_cast<void*>(a==cylinder?b:b==cylinder?a:0);
}
void reportGunLeaf309(const void* pair,unsigned queries,unsigned empty,unsigned positive,unsigned unsupported,const unsigned* reasons,unsigned kind,uintptr_t method,unsigned tightEmpty,unsigned tightPositive) {
    if(!weaponContactTrace246())return;
    static std::atomic<unsigned> reports{0}, failures{0};
    if(queries&&((positive||tightPositive)?failures.fetch_add(1)<16:reports.fetch_add(1)<64))
        log("Gun leaf317: queries=%u skipped=%u positive=%u unsupported=%u reasons=%u,%u,%u,%u,%u,%u,%u,%u kind=%u method=%llx thread=%lu tightEmpty412=%u tightPositive412=%u",queries,empty,positive,unsupported,reasons[0],reasons[1],reasons[2],reasons[3],reasons[4],reasons[5],reasons[6],reasons[7],kind,static_cast<unsigned long long>(method),GetCurrentThreadId(),tightEmpty,tightPositive);
    // A separate bounded quota keeps expensive later roots observable after
    // startup consumes the ordinary trace budget. Pair values are live here.
    static std::atomic<unsigned> largeReports777{0};
    if(pair&&queries>=4096&&largeReports777.fetch_add(1)<24){
        const void* a=nullptr;const void* b=nullptr;
        std::memcpy(&a,pair,8);std::memcpy(&b,static_cast<const char*>(pair)+8,8);
        log("Gun leaf777: raw=%p,%p queries=%u skipped=%u positive=%u unsupported=%u thread=%lu",a,b,queries,empty,positive,unsupported,GetCurrentThreadId());
    }
}
void traceWeaponCompoundDiagnostic246(const void* pair,bool completed,unsigned queries,unsigned skipped,unsigned unsupported,unsigned sweepClear,unsigned sweepPositive) {
    if(!pair||!weaponContactTrace246())return;
    uintptr_t first=0,second=0;
    // Exact native pair layout already verified by ownedRegistry::Scope.
    // Read the callback's live value arguments; no engine-object lookup.
    std::memcpy(&first,pair,8);std::memcpy(&second,static_cast<const char*>(pair)+8,8);
    unsigned a=31,b=31;
    for(unsigned i=0;i<26;++i){const auto raw=weaponContactRaw246[i].load();
        if(raw&&raw==first)a=i;if(raw&&raw==second)b=i;
    }
    if(a==31&&b==31)return;
    for(unsigned side=0;side<2;++side){
        const auto raw=freeSolverHandRaw[side].load();
        if(raw&&first==raw)a=26+side;
        if(raw&&second==raw)b=26+side;
    }
    if(a>b)std::swap(a,b);
    if(completed&&sweepClear){
        static std::atomic<unsigned> reports780{0},failures780{0};
        if(sweepPositive?failures780.fetch_add(1)<16:reports780.fetch_add(1)<48)
            log("Gun sweep780: pair=%u,%u clear=%u positive=%u thread=%lu",a,b,sweepClear,sweepPositive,GetCurrentThreadId());
    }
    // Private CPU56 attribution. Each value is local to this synchronous
    // native callback stack; no body lookup or reference survives the call.
    struct Timing308 {const void* pair=nullptr;LARGE_INTEGER start{};};
    static thread_local Timing308 timings308[8];static thread_local unsigned depth308=0;
    if(!completed){
        if(depth308<8){timings308[depth308].pair=pair;QueryPerformanceCounter(&timings308[depth308].start);}
        ++depth308;
    } else if(depth308){
        --depth308;
        if(depth308<8&&timings308[depth308].pair==pair){
            LARGE_INTEGER end{},frequency{};QueryPerformanceCounter(&end);QueryPerformanceFrequency(&frequency);
            const double milliseconds=1000.*double(end.QuadPart-timings308[depth308].start.QuadPart)/double(frequency.QuadPart);
            static std::atomic<unsigned> slow308{0};
            static std::atomic<unsigned> severeReports{0};
            static std::atomic<unsigned> loadingReports{0};
            const auto until=perfState().shellCaptureUntil.load(std::memory_order_relaxed);
            const bool slowLoading=milliseconds>=4&&until&&GetTickCount64()<=until&&loadingReports.fetch_add(1)<64;
            if(slowLoading||(milliseconds>=4&&slow308.fetch_add(1)<24)||(milliseconds>=40&&severeReports.fetch_add(1)<20)){
                // The pair/material are still the executing native call's
                // live inputs. Merely report custom-callback eligibility.
                const auto* bytes=static_cast<const unsigned char*>(pair);const void* material=nullptr;const void* callback=nullptr;
                std::memcpy(&material,bytes+0x18,sizeof(material));
                if(material)std::memcpy(&callback,static_cast<const unsigned char*>(material)+0xb8,sizeof(callback));
                log("Gun compound308: pair=%u,%u ms=%.4f thread=%lu customLeaf=%d",a,b,milliseconds,GetCurrentThreadId(),callback!=nullptr);
                log("Gun work778: raw=%p,%p queries=%u skipped=%u unsupported=%u thread=%lu",reinterpret_cast<const void*>(first),reinterpret_cast<const void*>(second),queries,skipped,unsupported,GetCurrentThreadId());
                // Read-only native getters on the executing callback's body
                // arguments. No worker-side HPL lookup or retained pointer.
                static const auto collision777=procedure<const void* (*)(const void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetCollision");
                static const auto user777=procedure<void* (*)(const void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetUserData");
                static const auto mass777=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
                static const auto velocity777=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetVelocity");
                if(collision777&&user777&&mass777&&velocity777)for(auto address:{first,second}){
                    const auto* body=reinterpret_cast<const void*>(address);
                    const auto* shape=collision777(body);
                    float mass=0,inertia[3]{},velocity[4]{};
                    mass777(body,&mass,&inertia[0],&inertia[1],&inertia[2]);velocity777(body,velocity);
                    unsigned kind=~0u;if(shape)std::memcpy(&kind,static_cast<const char*>(shape)+0x68,sizeof(kind));
                    log("Gun root777: raw=%p user=%p shape=%p kind=%u mass=%.8g velocity=%.8g,%.8g,%.8g thread=%lu",body,user777(body),shape,kind,mass,velocity[0],velocity[1],velocity[2],GetCurrentThreadId());
                }
            }
            timings308[depth308]={};
        }
    }
    static std::atomic<uint32_t> seen[2][32]{};
    const uint32_t bit=uint32_t(1)<<b;
    if(!(seen[completed?1:0][a].fetch_or(bit)&bit)&&log)
        log("Gun compound246: pair=%u,%u completed=%u",a,b,unsigned(completed));
}
bool beginNativePlayerBodies(uint64_t epoch,void* world,unsigned count) {
    const auto* state=scriptLifecycle();
    if(physicsDepth||destructionDepth||!state||state->epoch!=epoch||!state->entered)return false;
    playerBodyWorld=0;
    if(!world||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable){playerBodies.clear();return false;}
    playerBodyWorld=reinterpret_cast<uintptr_t>(world);
    playerBodyExpected=count;
    return playerBodies.begin(epoch,playerBodyWorld,count);
}
bool addNativePlayerBody(uint64_t epoch,void* body) {
    const auto* state=scriptLifecycle();
    if(physicsDepth||destructionDepth||!state||state->epoch!=epoch)return false;
    if(!body||field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable||
       field<uintptr_t>(body,0x128)!=playerBodyWorld){playerBodies.clear();return false;}
    return playerBodies.add(epoch,playerBodyWorld,reinterpret_cast<uintptr_t>(body));
}
bool endNativePlayerBodies(uint64_t epoch) {
    const auto* state=scriptLifecycle();
    const bool accepted=!physicsDepth&&!destructionDepth&&state&&state->epoch==epoch&&playerBodies.commit(epoch);
    if(accepted) {
        // Newton 2.36 can retain a positive manifold after its overlap callback
        // starts rejecting that pair. Flush only when the published exclusion
        // actually conflicts with a live hand contact, outside the HPL update.
        // Repeated identical publications with no conflicting contact do no work.
        bool conflict=false;
        for(unsigned side=0;side<2;++side) {
            const auto* lease=bodyLeases.find(bodyLeases.at(side));
            if(!lease||lease->world!=playerBodyWorld||lease->epoch!=epoch)continue;
            handJoints[side].visitContacts([&](const void* other,int){
                if(playerBodies.contains(reinterpret_cast<uintptr_t>(bodyData(other))))conflict=true;
            });
        }
        if(conflict) {
            invalidateContacts(field<void*>(reinterpret_cast<void*>(playerBodyWorld),0x240));
            // R88i audit (Lifecycle): this publication runs every script update and on the hand
            // recovery/teardown publications; the report is budgeted like the one below.
            static unsigned refreshReports=0;
            if(log&&refreshReports<8){++refreshReports;log("Native hand exclusion contact cache refreshed outside physics update");}
        }
    }
    if(playerBodyLogs<3){++playerBodyLogs;log("Native player body exclusions published: epoch=%llu count=%u accepted=%d",static_cast<unsigned long long>(epoch),playerBodyExpected,accepted);}
    return accepted;
}
bool moveNativeRoomscale(uint64_t epoch,void* player,void* world,const Vec3& request,Vec3& accepted) {
    accepted={};const auto* state=scriptLifecycle();
    auto rejected=[](unsigned stage){
        static unsigned reports=0;wchar_t flag[4]{};
        if(reports<12&&GetEnvironmentVariableW(L"BUNKER_VR_ROOMSCALE_PROBE",flag,4)==1&&flag[0]==L'1'&&
           GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'){
            ++reports;log("Private roomscale native rejection: stage=%u",stage);
        }
        return false;
    };
    if(!physicsReady||physicsDepth||destructionDepth||!state||state->epoch!=epoch||
       !bvr_world_ready(state)||!player||!world)return rejected(1);
    void* global=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    if(!global||player!=field<void*>(global,0x170))return rejected(2);
    void* map=field<void*>(global,0x3f8);
    if(!map){void* handler=field<void*>(global,0x178);if(handler)map=field<void*>(handler,0x258);}
    if(!map||field<void*>(map,0x378)!=world)return rejected(3);
    // Actual cLuxPlayer accessor258290, not the folded camera-shape accessor.
    void* character=field<void*>(player,0x138);
    if(!character||field<uintptr_t>(character,0)!=imageBase+bvr::retail::character_body_vtable||
       field<void*>(character,0x750)!=world)return rejected(4);
    // Qualified840 active PlayerBodyHandler route. Do not clear/translate
    // unknown native presentation histories or their owned list nodes.
    void* camera=field<void*>(player,0x130);
    if(!camera||field<void*>(character,0x1c8)!=camera||field<unsigned char>(character,0x1f8)||
       !field<EntityIdentity>(character,0x208).isInvalid()||field<void*>(character,0x200)||
       field<uint64_t>(character,0x1f0)||field<uint64_t>(character,0x2b0)||field<uint64_t>(character,0x2c8))return rejected(5);
    const Vec3 start=field<Vec3>(character,0x68),previous=field<Vec3>(character,0x74);
    const Vec3 velocity=field<Vec3>(character,0x13c),cameraStart=field<Vec3>(camera,0x10);
    if(!finite(start)||!finite(previous)||!finite(velocity)||!finite(cameraStart))return false;
    using Fits=bool(*)(void*,const Vec3*,bool,int,Vec3*);
    auto fits=reinterpret_cast<Fits>(imageBase+bvr::retail::character_fits);
    Vec3 delta;
    if(!fitRoomscale(start,request,[&](Vec3 candidate,Vec3& push){return fits(character,&candidate,false,-1,&push);},delta))return rejected(6);
    if(std::hypot(delta.x,delta.z)<=.000001f)return true;
    const Vec3 next{start.x+delta.x,start.y,start.z+delta.z};
    const Vec3 prior{previous.x+delta.x,previous.y,previous.z+delta.z};
    const Vec3 cameraNext{cameraStart.x+delta.x,cameraStart.y,cameraStart.z+delta.z};
    if(!finite(next)||!finite(prior)||!finite(cameraNext))return false;
    using SetPosition=void(*)(void*,const Vec3*,bool);
    using SetCamera=void(*)(void*,const Vec3*);
    reinterpret_cast<SetPosition>(imageBase+bvr::retail::set_character_position)(character,&next,true);
    // SetPosition is a teleport-style reset of these two values. Preserve the
    // native movement derivative; physical movement feedback is a separate
    // scripted contribution, never a force or repeated input edge.
    std::memcpy(static_cast<unsigned char*>(character)+0x74,&prior,sizeof(prior));
    std::memcpy(static_cast<unsigned char*>(character)+0x13c,&velocity,sizeof(velocity));
    reinterpret_cast<SetCamera>(imageBase+bvr::retail::set_camera_position)(camera,&cameraNext);
    // Safe recovery positions+6b0 and force velocity are intentionally intact.
    accepted=delta;return true;
}
}
