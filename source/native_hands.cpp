// SPDX-License-Identifier: GPL-3.0-or-later
#include "bunker_native_addresses.h"
#include "cylinder_push_pose_181.h"
#include "native_hands.h"
#include "gameplay_mode.h"
#include "private_input_timing_143.h"
#include "native_mouse.h"
#include "script_bridge.h"
#include "render_state.h"
#include "hand_frame.h"
#include "hand_reference.generated.h"
#include "hand_pose.h"
#include "authored_hand_pose.h"
#include "native_physics.h"
#include "hand_gesture.h"
#include "tracked_pose_fallback.h"
#include "hand_root_source.h"
#include "controller_hand_reference.generated.h"
#include "hand_surface.h"
#include "chair_surface.h"
#include "held_finger_visual.h"
#include "hand_tool_pose.h"
#include "carried_item_grip.h"
#include "gun_index_pose.h"
#include "shotgun_trigger_stroke.h"
#include "pull_contact.h"
#include "private_gun_render_input.h"
#include "hand_tracking.h"
#include "inventory_pose_grant.h"
#include "round_source_worlds.h"
#include "entity_identity.h"
#include "mechanism_grip.h"
#include "roller_pad_clearance.h"
#include "display_latch.h"
#include "render_coherence.h"
#include "grip_tuning.h"
#include "trigger_index.h"
#include "insertion_probe.h"
#include "held_settle_display.h"
#include <cstring>
#include <algorithm>
namespace bvr {
namespace {
uintptr_t base=0;LogFunction log=nullptr;
bool enabled=false,probe=false;uint64_t generation=0;
bool physicalDiagnostic=false;
uint64_t physicalReportTick[2]{};
unsigned* privateRendererPublications=nullptr;
struct PhysicalHand {
    void* world=nullptr;unsigned fit=0;uint64_t ticket=0;
    HandGestureSelector gestures;
    HandGesture stagedPose{};bool staged=false,visualValid=false;
    Matrix visualRoot=identity(),visualFingers[19]{};
    float visualCurls[5]{};
    float displayedJoints[19]{};
    bool displayedHeld=false;
    HeldFingerVisual releaseVisual;
    HandTool tool=HandTool::Free;
    bool toolTransitionWarm=false;
    bool indexTransitionWarm=false,indexAccepted=false;
    bool retained=false; // Physical/display ownership only, no input authority.
    HandRootSourceState rootSource;
    EntityIdentity gunOwner{};bool gunOwnerBound=false;
    bool gunDisplayPositioned=false;
    bool gunLogicAligned=false;
    bool cylinderPalm181=false,cylinderPalmRestore181=false;
    float cylinderPalmSqueeze181=0,cylinderPalmIndex181=0;Matrix cylinderPalmGoal181[19]{};
    bool pumpRestorePose151=false;float pumpRestoreSqueeze151=0,pumpRestoreIndex151=0;
    Matrix pumpRestoreFingers151[19]{};
};
PhysicalHand physicalHands[2];
// Keep nonce and replay history outside PhysicalHand: retiring/rebinding a
// presenter body must not reset a source grant's identities in the same epoch.
struct InventorySourcePresenter {
    InventoryPoseGrant grant;
    EntityIdentity body{};
    RoundSourceWorlds worlds;
};
InventorySourcePresenter inventorySources[2];
bool gunIndexInputProbe=false;
struct GunIndexInputFixture {
    PhysicalHand hand;
    uint64_t epoch=0;unsigned kind=2,ticks=0,presented=0,staged=0,waiting=0,ready=0,denied=0,errors=0;
    bool active=false;
    EntityIdentity renderMesh{};
    bool renderRegistered=false,renderPending=false;
    uint64_t renderTicket=0,renderStep=0;
    Matrix renderRoot{},renderFingers[19]{};
    unsigned renderIdle=0,renderPressed=0,renderHidden=0,renderInvalid=0,renderMismatch=0;
    float renderRootError=0,renderLocalError=0,renderWorldError=0;
    Matrix renderBeforeWorld[19]{};
    float renderBeforeSceneError=0,renderModelError=0;
    unsigned renderSceneParents=0,renderOtherParents=0,renderPeakLogs=0;
    unsigned retainedFrames=0,retainedEntries=0,retainedRecovered=0,retainedErrors=0,renderRetained=0;
    unsigned rootIncidental=0,rootChanges=0,rootRetirements=0;
    Matrix rendererOrigin=identity();float rendererTrigger=0;bool rendererTracked=false;
    uint64_t rendererInput=0,rendererPresented=0;
    TrackedPoseFallback rendererGrip,rendererPalm;
    unsigned rendererFrames=0,rendererPublished=0,rendererErrors=0,rendererJointChanges=0;
    bool rendererHadJoints=false,rendererLastJoints=false;
    EntityIdentity originalBody{};unsigned originalArms=0,originalHand=0;bool originalBodyValid=false;
} gunIndexInput;
unsigned gunIndexInputDepth=0;
bool gunIndexProbeOwned(uint64_t epoch,unsigned kind) {
    return gunIndexInputProbe&&gunIndexInput.active&&gunIndexInput.epoch==epoch&&gunIndexInput.kind==kind;
}
bool gunProductionFrameProbe(){
    static const bool requested=[]{wchar_t value[4]{};return
        GetEnvironmentVariableW(L"BUNKER_VR_GUN_PRODUCTION_FRAME",value,4)==1&&value[0]==L'1';}();
    return gunIndexInputProbe&&requested;
}
bool gunOwnerPolicyRequired(uint64_t epoch,unsigned kind){
    if(!gunIndexProbeOwned(epoch,kind))return true;
    static const bool requested=[]{wchar_t value[4]{};return
        GetEnvironmentVariableW(L"BUNKER_VR_GUN_DISPLAY_OWNER_POLICY",value,4)==1&&value[0]==L'1';}();
    return requested; // Historical private fixtures retain their explicit path.
}
unsigned physicalGunSide(uint64_t epoch,unsigned kind){
    // Old private fixtures explicitly own the right presenter. Production
    // never infers a hand from the native logical equip slot.
    if(gunIndexProbeOwned(epoch,kind)&&!gunOwnerPolicyRequired(epoch,kind))return 1;
    return scriptGunPhysicalHand(epoch,kind);
}
bool currentGunDisplayBinding(uint64_t epoch,unsigned kind,const PhysicalHand& hand){
    if(!gunOwnerPolicyRequired(epoch,kind))return true;
    unsigned ownerKind=2;EntityIdentity item;
    const unsigned side=&hand==&physicalHands[0]?0:(&hand==&physicalHands[1]?1:2);
    return side<2&&physicalGunSide(epoch,kind)==side&&hand.gunOwnerBound&&
        scriptGunDisplayOwner(epoch,ownerKind,item)&&ownerKind==kind&&item==hand.gunOwner;
}
bool currentHandDisplayBinding(uint64_t epoch,unsigned side,const PhysicalHand& hand){
    if(side>1)return false;
    if(hand.tool!=HandTool::Revolver&&hand.tool!=HandTool::Shotgun)return true;
    const unsigned kind=static_cast<unsigned>(hand.tool)-1;
    return currentGunDisplayBinding(epoch,kind,hand)&&
        ((gunIndexProbeOwned(epoch,kind)&&!gunProductionFrameProbe())||hand.gunDisplayPositioned);
}
bool gunDisplayPositioned(uint64_t epoch,unsigned kind,const PhysicalHand& hand){
    return (gunIndexProbeOwned(epoch,kind)&&!gunProductionFrameProbe())||hand.gunDisplayPositioned;
}
struct GunIndexInputScope {
    bool oldEnabled=enabled,oldPhysical=physicalDiagnostic;uint64_t oldGeneration=generation;
    PhysicalHand previous=physicalHands[1];
    GunIndexInputScope(){++gunIndexInputDepth;physicalHands[1]=gunIndexInput.hand;enabled=physicalDiagnostic=true;generation=gunIndexInput.epoch;}
    ~GunIndexInputScope(){gunIndexInput.hand=physicalHands[1];physicalHands[1]=previous;generation=oldGeneration;physicalDiagnostic=oldPhysical;enabled=oldEnabled;--gunIndexInputDepth;}
};
void clearGunIndexInput(const char* reason) {
    reportScriptGunTriggerRender();
    reportNativeMouseFocus();
    const auto old=gunIndexInput;gunIndexInput={};
    if(old.renderRegistered)log("Native gun hand render summary: idle=%u pressed=%u hidden=%u invalid=%u mismatch=%u rootMax=%g localMax=%g worldMax=%g",
        old.renderIdle,old.renderPressed,old.renderHidden,old.renderInvalid,old.renderMismatch,old.renderRootError,old.renderLocalError,old.renderWorldError);
    if(old.renderRegistered)log("Native gun hand render spaces: beforeSceneMax=%g modelMax=%g sceneParents=%u otherParents=%u",old.renderBeforeSceneError,old.renderModelError,old.renderSceneParents,old.renderOtherParents);
    if(old.active)log("Native gun retained hand: entries=%u frames=%u recovered=%u errors=%u rendered=%u",old.retainedEntries,old.retainedFrames,old.retainedRecovered,old.retainedErrors,old.renderRetained);
    if(old.rootIncidental)log("Native gun root source: incidentalChanges=%u physicalRetirements=%u",old.rootChanges,old.rootRetirements);
    if(old.rendererFrames)log("Native production hand renderer: frames=%u published=%u jointChanges=%u errors=%u",old.rendererFrames,old.rendererPublished,old.rendererJointChanges,old.rendererErrors);
    if(old.hand.ticket)requestNativeHandRelease(old.hand.ticket);
    if(old.epoch)cancelNativeHandCandidate(old.epoch,1);
    if(old.active)log("Native gun index input cleanup: reason=%s kind=%u presented=%u staged=%u waiting=%u ready=%u denied=%u",reason,old.kind,old.presented,old.staged,old.waiting,old.ready,old.denied);
}
TrackedPoseFallback gripFallback[2],palmFallback[2];
void releasePhysical(unsigned side,unsigned caller=0) {
    auto& hand=physicalHands[side];
    inventorySources[side].grant.cancel();inventorySources[side].body={};inventorySources[side].worlds={};
    if(hand.ticket&&log)log("Native physical presentation release: side=%u ticket=%llu caller=%u tool=%u ownerBound=%d",side,static_cast<unsigned long long>(hand.ticket),caller,static_cast<unsigned>(hand.tool),hand.gunOwnerBound);
    requestNativeHandRelease(hand.ticket);hand.ticket=0;
    cancelNativeHandCandidate(generation,side);
    hand.gestures.reset();hand.staged=hand.visualValid=false;
    hand.displayedHeld=false;hand.releaseVisual.reset();
    hand.toolTransitionWarm=false;
    hand.indexTransitionWarm=hand.indexAccepted=false;
    hand.retained=false;
    hand.gunOwnerBound=false;hand.gunOwner={};
    hand.gunDisplayPositioned=false;
    hand.gunLogicAligned=false;
}
// Shared by the actual renderer and the explicitly selected native fixture.
// A fresh native owner may adopt only a live tracked hand; an untracked new
// item cannot inherit an old item's body, articulation or action tickets.
bool preparePhysicalGunOwner(uint64_t epoch,unsigned kind,bool tracked){
    if(!gunOwnerPolicyRequired(epoch,kind))return true;
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return false;
    auto& hand=physicalHands[side];unsigned ownerKind=2;EntityIdentity item;
    if(!scriptGunDisplayOwner(epoch,ownerKind,item)||ownerKind!=kind){
        if(hand.tool==HandTool::Revolver||hand.tool==HandTool::Shotgun||hand.gunOwnerBound)releasePhysical(side,__LINE__);
        return false;
    }
    if(nativeHeldGripTicket(epoch,side)&&
       !nativeWeaponGripPresented(epoch,side,hand.ticket,item,kind))return false;
    if(hand.gunOwnerBound&&hand.gunOwner!=item){
        if(nativeHeldGripTicket(epoch,side))return false;
        releasePhysical(side,__LINE__);
    }
    return tracked||hand.gunOwnerBound;
}
bool bindPhysicalGunOwner(uint64_t epoch,unsigned kind){
    if(!gunOwnerPolicyRequired(epoch,kind))return true;
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return false;
    auto& hand=physicalHands[side];unsigned ownerKind=2;EntityIdentity item;
    if(!hand.ticket||!hand.visualValid||static_cast<unsigned>(hand.tool)!=kind+1||
       !scriptGunDisplayOwner(epoch,ownerKind,item)||ownerKind!=kind)return false;
    if(nativeHeldGripTicket(epoch,side)&&
       !nativeWeaponGripPresented(epoch,side,hand.ticket,item,kind))return false;
    hand.gunOwner=item;hand.gunOwnerBound=true;return true;
}
void* meshes[2]{};Matrix inverseReference[2]{};unsigned samples=0;
void* fingerNodes[2][19]{};
bool poseProbe=false;
int authoredProbe[2]{-1,-1};
void* itemProbeMesh=nullptr;
unsigned itemProbeSamples=0;
using SetVisible=void (*)(void*,bool);
using SetMatrix=void (*)(void*,const Matrix*);
struct Name {char text[16]{};uint64_t length=0,capacity=15;};
bool ready() {
    const auto* state=scriptLifecycle();
    return enabled&&scriptMotionInputEnabled()&&state&&bvr_world_ready(state)&&!bvr_hands_suspended(state);
}
void visible(void* mesh,bool value) {if(mesh)reinterpret_cast<SetVisible>(base+bvr::retail::mesh_set_visible)(mesh,value);}
// Shared production publication: only resolved live nodes, no pose inference.
void publishNativeHandRoot(void* mesh,const Matrix& model,bool refreshHierarchy) {
    reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(mesh);
    Matrix drawn=model;
    const float factor=mesh==meshes[0]?metricHandFits.scale[0]:(mesh==meshes[1]?metricHandFits.scale[1]:1.f);
    if(factor!=1.f)for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)drawn.m[4*row+col]*=factor;
    reinterpret_cast<SetMatrix>(base+bvr::retail::entity_set_matrix)(mesh,&drawn);
    if(refreshHierarchy) {
        auto* root=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root)(mesh);
        // Native Mesh.PostUpdateLogic uses this world-only refresh. Unlike
        // Node.UpdateMatrix it does not consume pending local motion; the
        // native function restores the root's original update flag itself.
        if(root)reinterpret_cast<void (*)(void*)>(base+bvr::retail::node_force_world_refresh)(root);
        reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(mesh);
    }
}
void publishNativeHandMeshPose(void* mesh,void* const* nodes,const Matrix& model,const Matrix (&fingers)[19],bool refreshHierarchy=true) {
    if(privateRendererPublications)++*privateRendererPublications;
    using SetNodeMatrix=void (*)(void*,const Matrix*,bool);
    for(unsigned i=0;i<19;++i)reinterpret_cast<SetNodeMatrix>(base+bvr::retail::node_set_matrix)(nodes[i],&fingers[i],true);
    publishNativeHandRoot(mesh,model,refreshHierarchy);
}
Vec3 point(const XrVector3f& value){return {value.x,value.y,value.z};}
// R13 (user, 1142 report #3: "Held items still lerp when held, including
// holstered items, and doesn't properly anchor to my hands"). Item displays
// placed by scripts in the game update use the previous controller sample;
// the hands are placed here at render time with the current one, so the
// items trail the hands by a frame (holstered items trail locomotion and
// turning). A display registered in the update before this render is moved
// rigidly with its anchor's change since the previous render: anchor 0/1 =
// that hand's mesh model, 2 = the tracking origin (body-slot displays).
// Meshes are resolved by ID at render (native ID_MeshEntity, never a retained
// pointer); parented meshes, other epochs and anchors without a previous
// render are skipped.
//
// R29 row 5 (user on 1327: carried items "lagging behind character and hand
// movement"). Measured on the lighter walk (r29d1, AGENTS: instrument first):
// the engine updates at 60 Hz and the headset renders at ~120 Hz, so every
// update is followed by TWO renders, and the scripts read a carried tool's
// root and place its item BEFORE the native player/camera move of the same
// update (camera 0.0 mm before the read, ~40 mm after it while walking). The
// latch moved the item for ONE render only, against the hand drawn at the
// previous render instead of the root the script used, and the tool hand was
// drawn at the previous render's root: item and hand trailed the body by one
// update (44.9 mm walking, probe r29d2) and the hand left its item on every
// second render.
//  - A hand latch registered while that hand carries a script tool references
//    the root SERVED to the script; the hand is drawn on this render's tool
//    root and the item is moved by (this render's root x served^-1).
//  - Every latch persists over the renders until the next update (unchanged
//    lifecycle step), each render moving it by its anchor's change since the
//    last. One the next update does not register again, or whose mesh was
//    moved by anything else since this module wrote it, is dropped.
struct AnchorServe {Matrix root=identity();uint64_t renders=0,ticket=0;bool rootValid=false;};
static AnchorServe anchorServed[2];
static uint64_t anchorRenders=0;static bool anchorRendering=false;
static Matrix renderHeadWorld=identity();static uint64_t renderHeadRender=0;   // R37 U5: the headset as drawn (render count)
static uint64_t lifecycleStep(){const auto* state=scriptLifecycle();return state?state->step:0;}
struct DisplayLatch {uint64_t epoch=0;unsigned anchor=3;EntityIdentity id{};Matrix reference{},expected{};
    uint64_t registered=0,applied=0,appliedStep=0;bool tool=false,hasExpected=false;
    Matrix baseReference{};bool baseSet=false;};   // debug pass 1: the reference the script placed the display from
DisplayLatch displayLatches[24];unsigned displayLatchCount=0;
Matrix latchAnchor[3]{};uint64_t latchAnchorEpoch[3]{};
uint64_t latchAnchorRender[3]{},latchAnchorTick[3]{};   // R37 U1: the render / tick that set latchAnchor
Matrix toolLatchRoot[2]{};uint64_t toolLatchFrame[2]{};
unsigned latchApplied=0,latchSkipped=0,latchCarried=0,latchDropped=0,latchReports=0;
// R30: skips by reason: 0 tool hand not drawn on this render's root, 1 no anchor
// this render, 2 mesh unresolved or parented, 3 anchor change not rigid / mesh not affine.
unsigned latchSkipWhy[4]{};
inline bool affineMatrix(const Matrix& m){
    for(float v:m.m)if(!std::isfinite(v))return false;
    return std::fabs(m.m[12])+std::fabs(m.m[13])+std::fabs(m.m[14])+std::fabs(m.m[15]-1)<=.0001f;
}
void* resolveMeshEntity(const EntityIdentity& id) {
    if(!base||id.isInvalid())return nullptr;
    EntityIdentity copy=id;
    return reinterpret_cast<void* (*)(void*)>(base+bvr::retail::current_map_mesh_id_resolver)(&copy);
}
// Registered by the update before this render, or applied at the previous
// render with no update since (display_latch.h).
static bool latchLive(const DisplayLatch& latch,uint64_t step){
    return displayLatchLive(latch.registered,latch.applied,latch.appliedStep,anchorRenders,step);
}
static bool sameMatrix(const Matrix& a,const Matrix& b){for(unsigned i=0;i<16;++i)if(std::fabs(a.m[i]-b.m[i])>1e-5f)return false;return true;}
static bool latchableMesh(void* mesh){
    return mesh&&!*reinterpret_cast<void**>(static_cast<unsigned char*>(mesh)+0xf8)&&
        !*reinterpret_cast<void**>(static_cast<unsigned char*>(mesh)+0x110);
}
struct FuelDisplayRestore {
    EntityIdentity id{};
    void* mesh=nullptr;
    void* parent=nullptr;
    Matrix local{},presented{};
};
FuelDisplayRestore fuelDisplayRestore[2];
// R88i (user: "With a torch ... when moving the torch around, my hand jitters"): the held torch's display
// (torch_lit_hand.ent: 9 bones and 2 bodies, like the canister's fuel_medium_hand.ent) is entity-parented,
// so latchableMesh refuses it and the torch and its hand stayed at the 60 Hz update pose while the head
// moved per render (headset logs: "Display latch ... skipped (tool)" +1 per update only while tool 40 is
// held). The R38 fuel admission (below) now covers the torch too; every guard is unchanged.
static bool parentedToolDisplay(HandTool tool){return tool==HandTool::Fuel||tool==HandTool::Torch;}
static void* fuelDisplayParent(unsigned side,const DisplayLatch& latch,void* mesh,Matrix& world){
    if(!mesh||side>=2||!latch.tool||!parentedToolDisplay(physicalHands[side].tool))return nullptr;
    const auto* entity=static_cast<unsigned char*>(mesh);
    if(*reinterpret_cast<void* const*>(entity+0xf8))return nullptr;
    auto* parent=*reinterpret_cast<unsigned char* const*>(entity+0x110);
    if(!parent||parent==entity)return nullptr;
    std::memcpy(&world,parent+0x88,sizeof(world));
    return rigidMatrix(world)?parent:nullptr;
}
// The hand may be drawn on this render's root only if its item will be moved
// with it: a live tool latch whose mesh resolves and is not parented.
bool toolDisplayLatched(unsigned side,uint64_t epoch){
    const uint64_t step=lifecycleStep();
    for(unsigned i=0;i<displayLatchCount;++i){
        const auto& latch=displayLatches[i];
        if(!latch.tool||latch.anchor!=side||latch.epoch!=epoch||!latchLive(latch,step))continue;
        void* mesh=resolveMeshEntity(latch.id);Matrix parentWorld;
        if(latchableMesh(mesh)||fuelDisplayParent(side,latch,mesh,parentWorld))return true;
    }
    return false;
}
static void refreshLatchedTree(void* node,unsigned depth){
    if(!node||depth>32)return;
    reinterpret_cast<void (*)(void*)>(base+bvr::retail::node_force_world_refresh)(node);
    auto* head=*reinterpret_cast<void***>(static_cast<unsigned char*>(node)+0x198);if(!head)return;
    unsigned guard=0;
    for(auto* entry=static_cast<void**>(*head);entry&&entry!=head&&guard<64;entry=static_cast<void**>(*entry),++guard)
        refreshLatchedTree(entry[2],depth+1);
}
// R37 debug pass 1 (r37d BVR_REMOTE_SHOWN, keycarrycadence: the readied key prop, its body and its
// one submesh were at the hand, (-32.27, 7.68, 2.18); its MESH ENTITY at (-22.10, -11.12, -22.57)).
// A display prop with a physics body (readied keys/items, tool displays, lantern, health parts...)
// draws its submeshes on the BODY: cLuxProp::SetMatrix moves the body and the body moves the
// submeshes, while the cMeshEntity node is left where it was spawned. The latch moved only that
// node (and every probe read it back), so the key was drawn at its per-update pose on every render:
// row 1, "held keys still lerp". Ghidra: cMeshEntity +0x208/+0x210 = vector<cSubMeshEntity*>
// (GetSubMeshEntity 0x14032e0e0); cSubMeshEntity's iEntity3D is at +0x78 (script registration
// 0x140707be0 binds every iEntity3D method with this-adjustment 0x78); iEntity3D +0x48 local,
// +0x88 world, +0xf8 parent node, +0x110 parent entity (GetEntityParent 0x140363580);
// SetWorldMatrix 0x140363b30 (local from the parent entity's world), SetMatrix 0x1403639a0.
// A submesh that is not a child of the mesh entity and has no parent node is placed on THIS
// render's anchor from where the script left it (absolute: anchor now x registration anchor^-1 x
// its update-time world) and its local matrix is restored after the frame is drawn
// (restoreNativeLatchedSubmeshes, from endScriptGunDisplayFrame), resolved again by mesh ID.
namespace {
struct LatchedSubmesh {EntityIdentity mesh{};unsigned index=0;void* entity=nullptr;Matrix local{},base{};uint64_t step=0,epoch=0;bool moved=false,used=false;};
LatchedSubmesh latchedSubmeshes[32];
unsigned latchedSubmeshMoves=0,latchedSubmeshRestores=0,latchedSubmeshMismatch=0;
unsigned char* submeshEntity3D(void* mesh,unsigned index,unsigned& count){
    count=0;if(!mesh)return nullptr;
    auto* const* begin=*reinterpret_cast<void* const* const*>(static_cast<unsigned char*>(mesh)+0x208);
    auto* const* end=*reinterpret_cast<void* const* const*>(static_cast<unsigned char*>(mesh)+0x210);
    if(!begin||end<begin||end-begin>64)return nullptr;
    count=unsigned(end-begin);
    if(index>=count||!begin[index])return nullptr;
    return static_cast<unsigned char*>(begin[index])+0x78;
}
// True when the submesh does not follow the mesh entity node (a body draws it).
bool detachedSubmesh(void* mesh,const unsigned char* e){
    return e&&*reinterpret_cast<void* const*>(e+0x110)!=mesh&&!*reinterpret_cast<void* const*>(e+0xf8);
}
}
// What the player sees of a latched display: its first detached submesh's world matrix, else the
// mesh entity's own matrix (fixture probes read this, not the mesh node alone).
static bool drawnDisplayMatrix(void* mesh,Matrix& out){
    if(!mesh)return false;
    unsigned count=0;unsigned char* e=submeshEntity3D(mesh,0,count);
    if(e&&detachedSubmesh(mesh,e)){std::memcpy(&out,e+0x88,sizeof(out));return affineMatrix(out);}
    std::memcpy(&out,static_cast<unsigned char*>(mesh)+0x48,sizeof(out));return affineMatrix(out);
}
static void moveLatchedSubmeshes(const EntityIdentity& id,void* mesh,const Matrix& total,bool fresh,uint64_t epoch,uint64_t step){
    unsigned count=0;submeshEntity3D(mesh,0,count);
    const auto setWorld=reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_world_matrix);
    for(unsigned i=0;i<count&&i<8;++i){
        unsigned n=0;unsigned char* e=submeshEntity3D(mesh,i,n);
        if(!detachedSubmesh(mesh,e))continue;
        LatchedSubmesh* r=nullptr;
        for(auto& s:latchedSubmeshes)if(s.used&&s.mesh==id&&s.index==i){r=&s;break;}
        if(!r)for(auto& s:latchedSubmeshes)if(!s.used){r=&s;*r=LatchedSubmesh{};r->used=true;r->mesh=id;r->index=i;break;}
        if(!r)return;
        if(fresh||r->epoch!=epoch||r->step!=step||r->entity!=e){
            // The update-time pose the script (through the body) left it at.
            std::memcpy(&r->base,e+0x88,sizeof(r->base));r->epoch=epoch;r->step=step;r->entity=e;
        }
        if(!affineMatrix(r->base))continue;
        if(!r->moved)std::memcpy(&r->local,e+0x48,sizeof(r->local));
        const Matrix world=multiply(total,r->base);
        setWorld(e,&world);r->moved=true;++latchedSubmeshMoves;
    }
}
void restoreLatchedSubmeshesImpl(){
    if(!base)return;
    const auto setLocal=reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_matrix);
    for(auto& r:latchedSubmeshes){
        if(!r.used||!r.moved)continue;
        r.moved=false;
        void* mesh=resolveMeshEntity(r.mesh);unsigned count=0;
        unsigned char* e=submeshEntity3D(mesh,r.index,count);
        if(!e||e!=r.entity){++latchedSubmeshMismatch;r.used=false;continue;}   // never touch a pointer the ID no longer yields
        setLocal(e,&r.local);++latchedSubmeshRestores;
    }
}
void applyDisplayLatches(unsigned anchor,const Matrix& now,uint64_t epoch) {
    if(anchor>2)return;
    const uint64_t step=lifecycleStep();
    if(rigidMatrix(now)) {
        const auto reset=reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated);
        const auto setMesh=reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_matrix);
        const auto rootOf=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root);
        for(unsigned i=0;i<displayLatchCount;++i) {
            auto& latch=displayLatches[i];
            if(latch.anchor!=anchor||latch.epoch!=epoch)continue;
            const bool fresh=latch.registered+1>=anchorRenders;
            if(!latchLive(latch,step)){latch.anchor=3;++latchDropped;continue;}
            const Matrix* anchorNow=&now;
            // R30: skip reasons counted separately (1334 equipdrop: 184 unexplained skips).
            if(latch.tool){
                if(anchor>1||toolLatchFrame[anchor]!=anchorRenders||!rigidMatrix(toolLatchRoot[anchor])){latch.anchor=3;++latchSkipped;++latchSkipWhy[0];continue;}
                anchorNow=&toolLatchRoot[anchor];
            } else if(fresh&&latchAnchorEpoch[anchor]!=epoch){latch.anchor=3;++latchSkipped;++latchSkipWhy[1];continue;}
            void* mesh=resolveMeshEntity(latch.id);
            Matrix parentWorld;
            void* parent=fuelDisplayParent(anchor,latch,mesh,parentWorld);
            if(!parent&&!latchableMesh(mesh)){latch.anchor=3;++latchSkipped;++latchSkipWhy[2];continue;}
            Matrix current;std::memcpy(&current,static_cast<unsigned char*>(mesh)+0x48,sizeof(current));
            // A carried latch moves only the pose this module wrote last render.
            if(!fresh&&(!latch.hasExpected||!sameMatrix(current,latch.expected))){latch.anchor=3;++latchDropped;continue;}
            // The reference is the anchor the mesh's current pose followed. R30: the
            // anchor's change must be rigid; the mesh matrix may carry the item's
            // authored scale (it was refused as non-rigid), so it must only be affine.
            const Matrix delta=multiply(*anchorNow,inverseRigid(latch.reference));
            if(!rigidMatrix(delta)||!affineMatrix(current)){latch.anchor=3;++latchSkipped;++latchSkipWhy[3];continue;}
            if(parent){
                auto& restore=fuelDisplayRestore[anchor];
                const Matrix moved=multiply(delta,multiply(parentWorld,current));
                if(restore.mesh||!affineMatrix(moved)){latch.anchor=3;++latchSkipped;++latchSkipWhy[3];continue;}
                // The native fuel display belongs to an entity parent. SetWorldMatrix
                // converts into that parent's local space without changing ownership.
                reset(mesh);
                reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_world_matrix)(mesh,&moved);
                if(auto* root=rootOf(mesh))refreshLatchedTree(root,0);
                reset(mesh);
                restore.id=latch.id;restore.mesh=mesh;restore.parent=parent;restore.local=current;
                std::memcpy(&restore.presented,static_cast<unsigned char*>(mesh)+0x48,sizeof(Matrix));
                // Restore the script-local matrix after rendering. The next render
                // still starts at the same update's pose and reference.
                latch.expected=current;latch.hasExpected=true;latch.applied=anchorRenders;latch.appliedStep=step;
                ++latchApplied;if(!fresh)++latchCarried;
                continue;
            }
            const Matrix moved=multiply(delta,current);
            if(fresh||!latch.baseSet){latch.baseReference=latch.reference;latch.baseSet=true;}
            // Debug pass 1: the body-drawn submeshes on this render's anchor (see moveLatchedSubmeshes).
            {const Matrix total=multiply(*anchorNow,inverseRigid(latch.baseReference));
             if(rigidMatrix(total))moveLatchedSubmeshes(latch.id,mesh,total,fresh,epoch,step);}
            reset(mesh);setMesh(mesh,&moved);
            // R36 (tr-wrenchcarry eye capture: the carried wrench not in the hand; its bounding centre
            // 33-65 cm from the controller and moving): 0x140317e90 refreshes a node and only those
            // children already flagged dirty. A skinned display whose clip is paused (the wrench, R36)
            // or stopped has clean bones, which kept their old world matrices after the mesh moved.
            // Every node of the tree is refreshed, parents first (the native child list at +0x198).
            if(auto* root=rootOf(mesh))refreshLatchedTree(root,0);
            reset(mesh);
            std::memcpy(&latch.expected,static_cast<unsigned char*>(mesh)+0x48,sizeof(latch.expected));
            latch.hasExpected=affineMatrix(latch.expected);
            latch.reference=*anchorNow;latch.applied=anchorRenders;latch.appliedStep=step;
            ++latchApplied;if(!fresh)++latchCarried;
        }
    }
    latchAnchor[anchor]=now;latchAnchorEpoch[anchor]=epoch;latchAnchorRender[anchor]=anchorRenders;latchAnchorTick[anchor]=GetTickCount64();
}
void endDisplayLatchRender() {
    // The first renders, then the running totals every ~10 s (bounded).
    static uint64_t lastTotalsTick=0;static unsigned lastTotal=0;
    const auto tick=GetTickCount64();const unsigned total=latchApplied+latchSkipped+latchDropped;
    if(latchReports<66&&total&&(latchReports<6||(tick-lastTotalsTick>=10000&&total!=lastTotal))){
        ++latchReports;lastTotalsTick=tick;lastTotal=total;
        log("Display latch: applied=%u carried=%u skipped=%u (tool=%u anchor=%u mesh=%u matrix=%u) dropped=%u registered=%u bodySubmeshMoves=%u restores=%u mismatch=%u",latchApplied,latchCarried,latchSkipped,
            latchSkipWhy[0],latchSkipWhy[1],latchSkipWhy[2],latchSkipWhy[3],latchDropped,displayLatchCount,latchedSubmeshMoves,latchedSubmeshRestores,latchedSubmeshMismatch);
    }
    // Keep only what this render moved: it may be moved again before the next
    // update (see latchLive); anything else waits for a new registration.
    unsigned kept=0;
    for(unsigned i=0;i<displayLatchCount;++i)
        if(displayLatches[i].anchor<3&&displayLatches[i].applied==anchorRenders)displayLatches[kept++]=displayLatches[i];
    displayLatchCount=kept;
}
}
void restoreNativeLatchedSubmeshes(){
    restoreLatchedSubmeshesImpl();
    if(!base)return;
    const auto setLocal=reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_matrix);
    const auto rootOf=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root);
    const auto reset=reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated);
    for(auto& restore:fuelDisplayRestore){
        if(!restore.mesh)continue;
        auto* mesh=static_cast<unsigned char*>(resolveMeshEntity(restore.id));
        if(mesh&&mesh==restore.mesh&&*reinterpret_cast<void**>(mesh+0x110)==restore.parent){
            Matrix current;std::memcpy(&current,mesh+0x48,sizeof(current));
            if(sameMatrix(current,restore.presented)){
                reset(mesh);setLocal(mesh,&restore.local);
                if(auto* root=rootOf(mesh))refreshLatchedTree(root,0);
                reset(mesh);
            }
        }
        restore={};
    }
}
// R29 row 5 probe (read-only): a hand-latched item's mesh AS DRAWN and the hand
// as drawn, each relative to this render's tracked controller. An item carried
// rigidly in the hand keeps both relations constant while the player walks or
// turns; the controller (OpenXR) and the native mesh matrix are independent of
// the latch arithmetic.
struct CarriedProbe {uint64_t epoch=0;EntityIdentity id{};unsigned measured=0;float lo[9]{},hi[9]{};};
CarriedProbe carriedProbe[2];
struct PumpControllerPair { uint64_t epoch=0,render=0; Vec3 line{}; } pumpControllers;
Matrix renderController[2]{};uint64_t renderControllerFrame[2]{};
static void resetCarriedProbe(unsigned side){
    auto& p=carriedProbe[side];p.measured=0;
    for(unsigned i=0;i<9;++i){p.lo[i]=1e9f;p.hi[i]=-1e9f;}
}
// R36: a skinned item is drawn from its bones: the first child bone of the mesh's root node, as
// cached for drawing (r36f: the wrench's entity matrix followed the hand, its bones did not).
static bool drawnFirstChildBone(void* mesh,Vec3& point){
    auto* root=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root)(mesh);if(!root)return false;
    auto* head=*reinterpret_cast<void***>(static_cast<unsigned char*>(root)+0x198);
    if(!head||static_cast<void**>(*head)==head)return false;
    void* child=static_cast<void**>(*head)[2];if(!child)return false;
    Matrix world;std::memcpy(&world,static_cast<unsigned char*>(child)+0x7c,sizeof(world));
    point={world.m[3],world.m[7],world.m[11]};return finite(point);
}
static void measureCarriedProbe(unsigned side,const Matrix& drawnHand,uint64_t epoch,uint64_t frame){
    auto& p=carriedProbe[side];
    if(side>1||p.epoch!=epoch||p.id.isInvalid()||renderControllerFrame[side]!=frame||!rigidMatrix(renderController[side]))return;
    void* mesh=resolveMeshEntity(p.id);
    if(!mesh||*reinterpret_cast<void**>(static_cast<unsigned char*>(mesh)+0xf8)||
       *reinterpret_cast<void**>(static_cast<unsigned char*>(mesh)+0x110))return;
    // Debug pass 1: the display as DRAWN (a body-drawn submesh, else the mesh node; drawnDisplayMatrix).
    Matrix item;if(!drawnDisplayMatrix(mesh,item))return;
    if(!rigidMatrix(item)||!rigidMatrix(drawnHand))return;
    const Matrix toController=inverseRigid(renderController[side]);
    const Matrix relItem=multiply(toController,item),relHand=multiply(toController,drawnHand);
    Vec3 bone{};const bool skinned=drawnFirstChildBone(mesh,bone);
    const Vec3 relBone=skinned?transform(toController,bone):Vec3{relItem.m[3],relItem.m[7],relItem.m[11]};
    const float v[9]{relItem.m[3],relItem.m[7],relItem.m[11],relHand.m[3],relHand.m[7],relHand.m[11],relBone.x,relBone.y,relBone.z};
    for(unsigned i=0;i<9;++i){p.lo[i]=std::min(p.lo[i],v[i]);p.hi[i]=std::max(p.hi[i],v[i]);}
    ++p.measured;
}
// R30 row 4 probe (read-only; user on 1327: "hand ghosting ... when moving,
// holding an item, moving my hand"): every render, whether each hand was drawn
// and where, as its root in THIS render's controller frame (OpenXR, independent
// of the presenter). A hand drawn on its controller keeps that offset still;
// ghosting shows as renders without the hand or a jump of the offset between
// consecutive renders. `bodies` counts physical-body replacements seen
// (gesture/tool rebuilds), so a history can prove it exercised them.
struct PresentSample {
    unsigned tool=0;
    int held=-1;
    char path='?';
    bool shifted=false,settling=false,limited=false;
};
struct PresentProbe {
    uint64_t epoch=0,ticket=0;
    unsigned renders=0,hidden=0,bodies=0,logged=0;
    float jump=0,offset=0;
    Vec3 last{};
    PresentSample prior{};
    bool have=false,armed=false,reportedLimit=false;
};
PresentProbe presentProbe[2];
static bool presentShown[2]{};static Matrix presentRoot[2]{};
static Matrix presentController[2]{};
static uint64_t presentControllerFrame[2]{},presentControllerEpoch[2]{},presentControllerTicket[2]{};
// R30 DIAGNOSTIC: how the hand was drawn this render (path g/w/m, an unwarmed
// replacement body shown with its last visual, the free-hand anchor weight).
static char presentPath[2]{};static bool presentUnwarmed[2]{};static float presentWeight[2]{-1,-1};
// R33 diagnostic: the held presentation (0 Free, 1 Attached, 2 Invalid, -1 not read) and whether it was shifted.
static int presentHeld[2]{-1,-1};static bool presentShifted[2]{};
static bool presentSettling[2]{},presentLimited[2]{};
extern int nativeHandFreeReason[2];   // native_physics.cpp nativeHandFreeAtPose
void reportFreeHandStuck(uint64_t epoch,unsigned side,uint64_t hand,float lagMm,uint64_t stuckMs);   // native_physics.cpp, R87 diagnostic
static uint64_t presentTick[2]{};
static int pairVerdict;
static float pairRequestedMm=0,pairAppliedMm=0;
static void notePresented(unsigned side,const Matrix& root,char path='m'){if(side<2){presentShown[side]=true;presentRoot[side]=root;presentPath[side]=path;presentTick[side]=GetTickCount64();}}
static void measurePresentProbe(uint64_t epoch,uint64_t frame,const uint64_t (&tickets)[2]){
    for(unsigned side=0;side<2;++side){
        auto& p=presentProbe[side];
        if(p.epoch!=epoch){p=PresentProbe{};p.epoch=epoch;}
        if(renderControllerFrame[side]!=frame||!rigidMatrix(renderController[side]))continue;
        ++p.renders;
        if(tickets[side]!=p.ticket){if(p.ticket&&tickets[side])++p.bodies;p.ticket=tickets[side];}
        if(!presentShown[side]||!rigidMatrix(presentRoot[side])){++p.hidden;p.have=false;continue;}
        presentController[side]=renderController[side];
        presentControllerFrame[side]=frame;
        presentControllerEpoch[side]=epoch;
        presentControllerTicket[side]=tickets[side];
        const Matrix rel=multiply(inverseRigid(renderController[side]),presentRoot[side]);
        const Vec3 v{rel.m[3],rel.m[7],rel.m[11]};
        const PresentSample current{unsigned(physicalHands[side].tool),presentHeld[side],
            presentPath[side]?presentPath[side]:'?',presentShifted[side],presentSettling[side],presentLimited[side]};
        p.offset=std::max(p.offset,std::sqrt(dot(v,v))*1000.f);
        if(p.have){const Vec3 d=subtract(v,p.last);const float jump=std::sqrt(dot(d,d))*1000.f;
            if(p.armed && log && jump>5.f && jump>p.jump+1.f){
                static unsigned contactRecords=0;
                if(contactRecords<96){++contactRecords;
                    log("Private hand peak: side=%u frame=%llu render=%u jumpMm=%.2f path=%c/%c peer=%d requestMm=%.2f appliedMm=%.2f",
                        side,(unsigned long long)frame,p.renders,jump,p.prior.path,current.path,pairVerdict,pairRequestedMm,pairAppliedMm);
                }
            }
            p.jump=std::max(p.jump,jump);
            // Keep an independent record of the first failed acquisition window.
            // The smaller normal changes can exhaust the regular log first.
            static unsigned limitReports=0;
            if(jump>10.f&&p.armed&&!p.reportedLimit&&limitReports<64&&log) {
                p.reportedLimit=true;
                ++limitReports;
                log("Hand present over limit: side=%u render=%u frame=%llu ticket=%llu jumpMm=%.3f prior=(%.4f,%.4f,%.4f path=%c tool=%u held=%d shift=%d settle=%d limit=%d) current=(%.4f,%.4f,%.4f path=%c tool=%u held=%d shift=%d settle=%d limit=%d)",
                    side,p.renders,static_cast<unsigned long long>(frame),static_cast<unsigned long long>(tickets[side]),jump,
                    p.last.x,p.last.y,p.last.z,p.prior.path,p.prior.tool,p.prior.held,int(p.prior.shifted),int(p.prior.settling),int(p.prior.limited),
                    v.x,v.y,v.z,current.path,current.tool,current.held,int(current.shifted),int(current.settling),int(current.limited));
            }
            // R37 debug 2d: bounded per probe window (12) as well as in total (240): the old global cap of
            // 40 was spent before the windows the histories assert on (tr-pumpeject release: no line).
            static unsigned reports=0;
            if(jump>2.f&&p.armed&&p.logged<12&&reports<240&&log){++reports;++p.logged;
                log("Hand present jump: side=%u jumpMm=%.2f offsetMm=%.2f path=%c unwarmed=%d weight=%.2f tool=%u ticket=%llu bodies=%u render=%u held=%d shifted=%d freeReason=%d warm=%d peerVerdict=%d",
                    side,jump,std::sqrt(dot(v,v))*1000.f,presentPath[side]?presentPath[side]:'?',presentUnwarmed[side],presentWeight[side],
                    unsigned(physicalHands[side].tool),static_cast<unsigned long long>(tickets[side]),p.bodies,p.renders,presentHeld[side],int(presentShifted[side]),
                    nativeHandFreeReason[side],int(physicalHands[side].toolTransitionWarm),pairVerdict);}}
        p.last=v;p.prior=current;p.have=true;
    }
}
// R30 row 6 probe (read-only; user on 1327: "The shotgun pump still lerps
// behind"): with one hand on the gun and the other on the slide, the slide AS
// DRAWN (the j_pump bone after this render's pin) against the PUMP HAND'S
// CONTROLLER of the same render, in the slide's own frame. A slide that follows
// the hand keeps that offset constant through strokes and swings (extent ~0);
// a slide trailing the hand along the barrel spreads it. slideTravel: the slide
// in the gun hand's controller frame (proves the stroke moved it).
struct PumpProbe {uint64_t epoch=0;unsigned renders=0,gunShifted=0,renderTravel=0,count=0;float lo[6]{},hi[6]{};Vec3 hand[512],slide[512];};
PumpProbe pumpProbe;
uint64_t nativeHandRenderCount(){return anchorRenders;}
static void resetPumpProbe(uint64_t epoch){pumpProbe=PumpProbe{};pumpProbe.epoch=epoch;for(unsigned i=0;i<6;++i){pumpProbe.lo[i]=1e9f;pumpProbe.hi[i]=-1e9f;}}
static void measurePumpProbe(uint64_t epoch,uint64_t frame){
    if(pumpProbe.epoch!=epoch)resetPumpProbe(epoch);
    for(unsigned side=0;side<2;++side){
        if(!physicalHands[side].ticket||!nativePumpGripInput136(epoch,side,physicalHands[side].ticket))continue;
        if(renderControllerFrame[side]!=frame||renderControllerFrame[1-side]!=frame)continue;
        Matrix bone;if(!readScriptPumpDrawnBone(epoch,frame,bone))continue;
        const Matrix hand=multiply(inverseRigid(bone),renderController[side]);
        const Matrix slide=multiply(inverseRigid(renderController[1-side]),bone);
        const float v[6]{hand.m[3],hand.m[7],hand.m[11],slide.m[3],slide.m[7],slide.m[11]};
        for(unsigned i=0;i<6;++i){pumpProbe.lo[i]=std::min(pumpProbe.lo[i],v[i]);pumpProbe.hi[i]=std::max(pumpProbe.hi[i],v[i]);}
        ++pumpProbe.renders;
        {Matrix correction;if(nativeHeldRenderCorrection(epoch,1-side,correction))++pumpProbe.gunShifted;}
        // Both in the gun hand's controller frame: the pump controller and the drawn slide.
        if(pumpProbe.count<512){
            const Matrix pumpInGun=multiply(inverseRigid(renderController[1-side]),renderController[side]);
            pumpProbe.hand[pumpProbe.count]={pumpInGun.m[3],pumpInGun.m[7],pumpInGun.m[11]};
            pumpProbe.slide[pumpProbe.count]={slide.m[3],slide.m[7],slide.m[11]};++pumpProbe.count;
        }
    }
}
bool readNativePumpProbe(uint64_t epoch,bool reset,unsigned* renders,float* handOnSlideMm,float* slideTravelMm){
    if(epoch!=generation||!renders||!handOnSlideMm||!slideTravelMm)return false;
    const auto& p=pumpProbe;
    const auto extent=[&](unsigned o){float s=0;for(unsigned i=o;i<o+3;++i){const float d=p.hi[i]-p.lo[i];s+=d>0?d*d:0;}return std::sqrt(s)*1000.f;};
    *renders=p.epoch==epoch?p.renders:0;*slideTravelMm=*renders?extent(3):0;
    // R30: the slide's own direction of travel in the gun hand's frame (from its two
    // farthest-apart samples) splits the pump controller's offset from the drawn
    // slide into ALONG the rail (the slide trailing or leading the hand: what is
    // checked) and ACROSS it (the hand's path leaving the rail, which the slide
    // cannot follow and the drawn hand stays on the rail for).
    float alongLo=1e9f,alongHi=-1e9f,acrossMax=0;
    if(p.count>=2){
        unsigned farthest=0;float best=0;
        for(unsigned i=1;i<p.count;++i){const Vec3 d=subtract(p.slide[i],p.slide[0]);const float s=dot(d,d);if(s>best){best=s;farthest=i;}}
        Vec3 u=subtract(p.slide[farthest],p.slide[0]);const float len=std::sqrt(dot(u,u));
        if(len>.005f){u={u.x/len,u.y/len,u.z/len};
            const Vec3 e0=subtract(p.hand[0],p.slide[0]);const float a0=dot(e0,u);const Vec3 c0=subtract(e0,{u.x*a0,u.y*a0,u.z*a0});
            for(unsigned i=0;i<p.count;++i){
                const Vec3 e=subtract(p.hand[i],p.slide[i]);const float a=dot(e,u);
                alongLo=std::min(alongLo,a);alongHi=std::max(alongHi,a);
                const Vec3 c=subtract(subtract(e,{u.x*a,u.y*a,u.z*a}),c0);acrossMax=std::max(acrossMax,std::sqrt(dot(c,c)));
            }
        }
    }
    *handOnSlideMm=*renders&&alongHi>=alongLo?(alongHi-alongLo)*1000.f:(*renders?extent(0):0);
    // R30 DIAGNOSTIC: the extent per axis (hand in the slide frame; slide in the gun
    // hand's controller frame), and renders on which the gun was drawn on its hand.
    if(reset&&*renders&&log){static unsigned reports=0;if(reports++<16)
        log("Pump probe: renders=%u gunShifted=%u renderTravel=%u alongRailMm=%.2f acrossRailMm=%.2f handOnSlideMm=(%.1f,%.1f,%.1f) slideInGunHandMm=(%.1f,%.1f,%.1f)",*renders,p.gunShifted,p.renderTravel,
            alongHi>=alongLo?(alongHi-alongLo)*1000.f:-1.f,acrossMax*1000.f,
            (p.hi[0]-p.lo[0])*1000.f,(p.hi[1]-p.lo[1])*1000.f,(p.hi[2]-p.lo[2])*1000.f,(p.hi[3]-p.lo[3])*1000.f,(p.hi[4]-p.lo[4])*1000.f,(p.hi[5]-p.lo[5])*1000.f);}
    if(reset)resetPumpProbe(epoch);
    return true;
}
bool readNativePresentProbe(uint64_t epoch,unsigned side,bool reset,unsigned* renders,unsigned* hidden,unsigned* bodies,float* jumpMm,float* offsetMm){
    if(side>1||epoch!=generation||!renders||!hidden||!bodies||!jumpMm||!offsetMm)return false;
    auto& p=presentProbe[side];
    *renders=p.renders;*hidden=p.hidden;*bodies=p.bodies;*jumpMm=p.jump;*offsetMm=p.offset;
    if(reset){const auto ticket=p.ticket;p=PresentProbe{};p.epoch=epoch;p.ticket=ticket;p.armed=true;}
    return true;
}
// R36 fixture probe (read-only; user: physically held items "don't properly anchor nor follow my
// hand nor body movements"): a PHYSICALLY held item (gameplay hold: keys and props from the world,
// bottles, guns) as drawn this render (its body's HPL matrix after the held render shift) and the
// drawn hand, each in this render's controller frame. A rigidly carried item keeps both relations
// constant while the player walks, turns and moves the hand: the extents are the lerp.
CarriedProbe heldDrawnProbe[2];
static void resetHeldDrawnProbe(unsigned side){
    auto& p=heldDrawnProbe[side];p.measured=0;
    for(unsigned i=0;i<6;++i){p.lo[i]=1e9f;p.hi[i]=-1e9f;}
}
static void measureHeldDrawnProbe(unsigned side,const Matrix& drawnHand,uint64_t epoch,uint64_t frame){
    auto& p=heldDrawnProbe[side];
    if(side>1||p.epoch!=epoch||renderControllerFrame[side]!=frame||!rigidMatrix(renderController[side])||!rigidMatrix(drawnHand))return;
    Matrix item;if(!readNativeHeldDrawnItem(epoch,side,item))return;
    const Matrix toController=inverseRigid(renderController[side]);
    const Matrix relItem=multiply(toController,item),relHand=multiply(toController,drawnHand);
    const float v[6]{relItem.m[3],relItem.m[7],relItem.m[11],relHand.m[3],relHand.m[7],relHand.m[11]};
    for(unsigned i=0;i<6;++i){p.lo[i]=std::min(p.lo[i],v[i]);p.hi[i]=std::max(p.hi[i],v[i]);}
    ++p.measured;
}
bool readNativeHeldDrawnProbe(uint64_t epoch,unsigned side,bool reset,float* itemExtent,float* handExtent,unsigned* measured){
    if(side>1||epoch!=generation||!itemExtent||!handExtent||!measured)return false;
    auto& p=heldDrawnProbe[side];
    if(p.epoch!=epoch){p.epoch=epoch;resetHeldDrawnProbe(side);}
    const auto extent=[&](unsigned o){float s=0;for(unsigned i=o;i<o+3;++i){const float d=p.hi[i]-p.lo[i];s+=d>0?d*d:0;}return std::sqrt(s);};
    *measured=p.measured;*itemExtent=p.measured?extent(0):0;*handExtent=p.measured?extent(3):0;
    if(reset)resetHeldDrawnProbe(side);
    return true;
}
bool readNativeCarriedProbe(uint64_t epoch,unsigned side,bool reset,float* itemExtent,float* handExtent,unsigned* measured){
    if(side>1||epoch!=generation||!itemExtent||!handExtent||!measured)return false;
    const auto& p=carriedProbe[side];
    const auto extent=[&](unsigned o){float s=0;for(unsigned i=o;i<o+3;++i){const float d=p.hi[i]-p.lo[i];s+=d>0?d*d:0;}return std::sqrt(s);};
    // R36: the item extent is the worse of its entity matrix and (skinned) its drawn bones.
    *measured=p.measured;*itemExtent=p.measured?std::max(extent(0),extent(6)):0;*handExtent=p.measured?extent(3):0;
    if(reset)resetCarriedProbe(side);
    return true;
}
bool latchNativeDisplay(uint64_t epoch,unsigned anchor,const EntityIdentity& id) {
    if(anchor<2&&epoch==generation&&!id.isInvalid()){
        auto& p=carriedProbe[anchor];
        if(p.epoch!=epoch||!(p.id==id)){p.epoch=epoch;p.id=id;resetCarriedProbe(anchor);}
    }
    if(anchor>2||epoch!=generation||id.isInvalid()||anchorRendering)return false;
    // R29: a hand carrying a script tool references the root its script was
    // served in this update (the item was just placed from it).
    bool tool=false;Matrix reference=identity();
    if(anchor<2){
        const auto& served=anchorServed[anchor];const auto& hand=physicalHands[anchor];
        tool=served.rootValid&&served.renders==anchorRenders&&hand.ticket&&served.ticket==hand.ticket&&scriptCarriedHandTool(hand.tool);
        if(tool)reference=served.root;
    }
    if(!tool){
        if(latchAnchorEpoch[anchor]!=epoch)return false;
        reference=latchAnchor[anchor];
    }
    DisplayLatch* latch=nullptr;
    for(unsigned i=0;i<displayLatchCount&&!latch;++i)if(displayLatches[i].id==id)latch=&displayLatches[i];
    if(!latch){
        if(displayLatchCount>=std::size(displayLatches))return false;
        latch=&displayLatches[displayLatchCount++];*latch=DisplayLatch{};latch->id=id;
    }
    latch->epoch=epoch;latch->anchor=anchor;latch->reference=reference;latch->tool=tool;
    latch->registered=anchorRenders;latch->hasExpected=false;latch->baseSet=false;return true;
}
static bool gripZoneResolver(unsigned frame,Matrix& ref);
void initializeNativeHands(uintptr_t imageBase,LogFunction logger) {
    base=imageBase;log=logger;wchar_t option[4]{};
    gripZones().resolver=gripZoneResolver;   // R37 U1 row 14: zones keep their owning frame
    enabled=GetEnvironmentVariableW(L"BUNKER_VR_HAND_DIAGNOSTIC",option,4)==1&&option[0]==L'1';
    physicalDiagnostic=gameplayRequested()||(GetEnvironmentVariableW(L"BUNKER_VR_PHYSICAL_HAND_DIAGNOSTIC",option,4)==1&&option[0]==L'1');
    gunIndexInputProbe=GetEnvironmentVariableW(L"BUNKER_VR_GUN_INDEX_INPUT_PROBE",option,4)==1&&option[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)==1&&option[0]==L'1';
    enabled=enabled||physicalDiagnostic;
    probe=GetEnvironmentVariableW(L"BUNKER_VR_HAND_PROBE",option,4)==1&&option[0]==L'1';
    poseProbe=GetEnvironmentVariableW(L"BUNKER_VR_FINGER_PROBE",option,4)==1&&option[0]==L'1';
    char authored[128]{};
    DWORD length=GetEnvironmentVariableA("BUNKER_VR_AUTHORED_POSE_PROBE",authored,sizeof(authored));
    if(probe&&length&&length<sizeof(authored)) {
        // Authored tool sockets require their matching authored finger pose.
        // The free-hand physics diagnostic must never silently replace it.
        if(physicalDiagnostic) {
            enabled=false;
            log("Native hand diagnostic rejected: authored tool pose and free-hand physical probe are incompatible");
            return;
        }
        for(unsigned side=0;side<2;++side)authoredProbe[side]=findAuthoredHandClip(authored,side);
        if(authoredProbe[0]<0&&authoredProbe[1]<0)log("Unknown authored hand probe: %s",authored);
        else log("Authored hand pose probe: %s; static time=0; no gameplay events",authored);
    }
    for(unsigned side=0;side<2;++side) {
        const auto* p=nativeHandLandmarks[side];Matrix frame;
        if(!palmFrame(p[0],p[1],p[2],p[3],frame)){enabled=false;return;}
        inverseReference[side]=inverseRigid(frame);
    }
    if(enabled)log("Native hand mesh diagnostic enabled: %s; finger probe=%d; physical diagnostic=%d",probe?"synthetic head-relative probe":"tracked anatomical frame",poseProbe,physicalDiagnostic);
}
bool nativeHandsEnabled(){return ready();}
bool nativePhysicalToolsEnabled(){return ready()&&physicalDiagnostic;}
void refreshPrivateNativeHandInput145(const XrRuntime& frame,uint64_t epoch){
    if(!privatePhysicalRoundSourceFrame()||!nativePhysicalToolsEnabled()||epoch!=generation||
       frame.inputGeneration()!=UINT64_MAX||!frame.focused()||!frame.shouldRender()||!frame.headValid())return;
    for(unsigned side=0;side<2;++side){
        const auto& input=frame.hand(side);const auto& hand=physicalHands[side];
        if(!hand.ticket||hand.retained||!hand.visualValid||
           (!currentHandDisplayBinding(epoch,side,hand)&&!nativeWeaponGripInput(epoch,side,hand.ticket)&&
            nativeRetainedAcquisitionTool(epoch,side,hand.ticket)!=static_cast<unsigned>(HandTool::Shotgun)&&
            !nativeForeEndGrip(epoch,side,hand.ticket))||
           !nativeHandWorldReady(epoch,hand.world)||input.jointPosesValid||input.fingerCurlValid||
           (!hand.rootSource.matches(epoch,frame.inputGeneration(),4)&&!hand.rootSource.matches(epoch,frame.inputGeneration(),6)))continue;
        const bool tracked=input.gripValid&&input.triggerActive&&input.squeezeActive;
        if(!tracked){
            // R87 S1: as the presenter's pose-gap route, a grip opened with the input live releases.
            if(input.triggerActive&&input.squeezeActive&&std::isfinite(input.squeeze))
                releaseNativeHeldGripWithoutPose(hand.ticket,frame.inputGeneration(),frame.displayTime(),stickyGripSqueeze(side,input.squeeze));
            sampleNativeHandGrip(hand.ticket,frame.inputGeneration(),frame.displayTime(),false,input.squeeze);
            sampleNativeInventoryGrip(hand.ticket,frame.inputGeneration(),frame.displayTime(),false,input.squeeze);continue;
        }
        HandBodyState body;Matrix applied[19],grip;bool warmed=false;
        if(!readNativeHandBody(hand.ticket,body,applied,warmed)||!warmed||!rigidMatrix(body.pose)||
           !poseMatrix({input.grip.orientation.x,input.grip.orientation.y,input.grip.orientation.z,input.grip.orientation.w},
               point(input.grip.position),grip))continue;
        // This fixture has no anatomical joints or learned calibration. These
        // are exactly the renderer's authored controller-only source4/6 frames,
        // in its explicit identity tracking origin. Never infer another route.
        HandIdleInput request;request.tracked=true;
        request.target=multiply(grip,multiply(controllerHandReference[side],inverseReference[side]));
        request.curl[1]=input.anatomicalTrigger();request.curl[2]=request.curl[3]=request.curl[4]=input.anatomicalGrip();
        if(input.gripAngularVelocityValid){request.trackedOmega=point(input.gripAngularVelocity);request.trackedOmegaValid=finite(request.trackedOmega);}
        if(!driveNativeHandBody(hand.ticket,request,HandServoMode::Free))continue;
        recordInput143(epoch,InputInterval143::HandTargetSampling,GetTickCount64(),(hand.ticket<<1)|side);
        // The normal renderer samples the REQUESTED tool's input role, even
        // while collision-safe presentation still retains the old pinch.
        // Sampling the applied ammo pose here reset a fresh world-grab edge
        // during release/regrab in synthetic sessions only. No pose or held
        // ownership is assigned by this input refresh.
        // R37 (tr-health range roll take, 2 of 4 runs): the same holds for EVERY released tool, not
        // only ammo. A lid pinch whose press had no contact rebuilt the hand into the lid shape; after
        // the lid drop the change back to Free stays deferred while the hand touches the hollow tin
        // (rebuildNativeHandPose reason 3), so this refresh sampled the lid pinch as inactive and reset
        // the edge every frame: no press, no curl catch, the roll was never taken. The renderer (the
        // only sampler in a headset session) samples the requested tool, Free. A tool the script no
        // longer requests, with no held body, inventory grant or gun presentation on this hand, is
        // sampled as Free here too, as there.
        unsigned gunKind=2;EntityIdentity gunItem;
        const bool gunShown=hand.gunOwnerBound||(scriptGunDisplayOwner(epoch,gunKind,gunItem)&&physicalGunSide(epoch,gunKind)==side);
        const bool released=hand.tool!=HandTool::Free&&!gunShown&&
            !nativeHeldGripTicket(epoch,side)&&!inventorySources[side].grant.token()&&scriptHandTool(epoch,side)==0;
        if(released&&hand.tool!=HandTool::RevolverRound&&hand.tool!=HandTool::ShotgunRound){
            static unsigned reports=0;static HandTool reported[2]{HandTool::Free,HandTool::Free};
            if(log&&reported[side]!=hand.tool&&reports<16){++reports;reported[side]=hand.tool;
                log("Private input refresh: side=%u applied tool=%u (pose change pending) sampled as Free",side,static_cast<unsigned>(hand.tool));}
        }
        const auto tool=released?HandTool::Free:hand.tool;
        sampleNativeHandGrip(hand.ticket,frame.inputGeneration(),frame.displayTime(),
            tool==HandTool::Free||nativeForeEndGrip(epoch,side,hand.ticket)||nativePumpGripInput136(epoch,side,hand.ticket)||nativeRecoveredRoundGripInput(epoch,side,hand.ticket)||nativeWeaponGripInput(epoch,side,hand.ticket)||
            (tool==HandTool::Shotgun && nativeRetainedAcquisitionTool(epoch,side,hand.ticket)==unsigned(HandTool::Shotgun)),stickyGripSqueeze(side,input.squeeze),input.balanceTrigger());
        sampleNativeFlourish(side,frame,identity());
        sampleNativeInventoryGrip(hand.ticket,frame.inputGeneration(),frame.displayTime(),
            tool==HandTool::Flare||tool==HandTool::RevolverRound||tool==HandTool::ShotgunRound,stickyGripSqueeze(side,input.squeeze));
    }
}
bool nativeGunIndexRequired(uint64_t epoch,unsigned kind) {
    const auto* state=scriptLifecycle();
    return state&&state->epoch==epoch&&kind<2&&(nativePhysicalToolsEnabled()||gunIndexProbeOwned(epoch,kind));
}
uint64_t nativeGunIndexTicket(uint64_t epoch,unsigned kind) {
    if(!nativeGunIndexRequired(epoch,kind))return 0;
    if(!gunIndexInputDepth&&gunIndexProbeOwned(epoch,kind)) {
        if(physicalHands[1].ticket)return 0;
        GunIndexInputScope scope;return nativeGunIndexTicket(epoch,kind);
    }
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return 0;
    const auto& hand=physicalHands[side];
    return generation==epoch&&!hand.retained&&static_cast<unsigned>(hand.tool)==kind+1&&currentGunDisplayBinding(epoch,kind,hand)&&gunDisplayPositioned(epoch,kind,hand)?hand.ticket:0;
}
GunIndexCommit requestNativeGunIndex(uint64_t epoch,unsigned kind,bool pressed) {
    const auto* state=scriptLifecycle();if(!state||state->epoch!=epoch)return GunIndexCommit::Invalid;
    if(!gunIndexInputDepth&&gunIndexProbeOwned(epoch,kind)) {
        if(physicalHands[1].ticket)return GunIndexCommit::Invalid;
        GunIndexInputScope scope;return requestNativeGunIndex(epoch,kind,pressed);
    }
    if(!nativePhysicalToolsEnabled()||epoch!=generation||kind>1)return GunIndexCommit::Invalid;
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return GunIndexCommit::Invalid;
    auto& hand=physicalHands[side];
    if(!hand.ticket||hand.retained||!hand.visualValid||static_cast<unsigned>(hand.tool)!=kind+1||!currentGunDisplayBinding(epoch,kind,hand)||!gunDisplayPositioned(epoch,kind,hand)){static unsigned reports=0;static uint64_t last=0;const auto now=GetTickCount64();if(reports<24&&now-last>=1000){++reports;last=now;log("Gun index 423: ticket=%llu retained=%d visual=%d tool=%u bound=%d positioned=%d",static_cast<unsigned long long>(hand.ticket),hand.retained,hand.visualValid,static_cast<unsigned>(hand.tool),currentGunDisplayBinding(epoch,kind,hand),gunDisplayPositioned(epoch,kind,hand));}return GunIndexCommit::Invalid;}
    const auto result=stageNativeGunIndex(hand.ticket,kind,pressed);
    if(result==GunIndexCommit::Staged)hand.indexTransitionWarm=true;
    if(result==GunIndexCommit::Ready){hand.indexTransitionWarm=false;hand.indexAccepted=pressed;}
    if(gunIndexProbeOwned(epoch,kind)) {
        if(result==GunIndexCommit::Staged)++gunIndexInput.staged;
        else if(result==GunIndexCommit::Ready)++gunIndexInput.ready;
        else if(result==GunIndexCommit::Waiting)++gunIndexInput.waiting;
        else ++gunIndexInput.denied;
    }
    return result;
}
static bool readAppliedGunIndex(PhysicalHand& hand,unsigned kind,bool& pressed){
    HandBodyState body;Matrix applied[19],expected[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,body,applied,warmed)||!rigidMatrix(body.pose))return false;
    if(warmed&&nativeGunIndexPoseValidated(hand.ticket)) {
        if(!gunIndexPoseForHand(kind,true,hand.fit%2,expected))return false;
        if(!std::memcmp(applied,expected,sizeof(applied)))hand.indexAccepted=true;
        else {
            if(!gunIndexPoseForHand(kind,false,hand.fit%2,expected)||(std::memcmp(applied,expected,sizeof(applied))&&
               !intermediateShotgunIndex(kind,hand.fit%2,applied)))return false;
            hand.indexAccepted=false;
        }
    }else if(!hand.indexTransitionWarm||!hand.visualValid)return false;
    pressed=hand.indexAccepted;return true;
}
bool readNativeGunIndexState(uint64_t epoch,unsigned kind,bool& pressed) {
    pressed=false;
    const auto* state=scriptLifecycle();if(!state||state->epoch!=epoch)return false;
    if(!gunIndexInputDepth&&gunIndexProbeOwned(epoch,kind)) {
        if(physicalHands[1].ticket)return false;
        GunIndexInputScope scope;return readNativeGunIndexState(epoch,kind,pressed);
    }
    if(!nativePhysicalToolsEnabled()||epoch!=generation||kind>1)return false;
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return false;
    auto& hand=physicalHands[side];
    if(!hand.ticket||hand.retained||static_cast<unsigned>(hand.tool)!=kind+1||!currentGunDisplayBinding(epoch,kind,hand)||!gunDisplayPositioned(epoch,kind,hand))return false;
    return readAppliedGunIndex(hand,kind,pressed);
}
// R27 (user: items "not properly anchoring to my hand and lerping"): a script
// draws its carried item (lantern, lighter, bandage, medkit, key items, watch,
// tools, bottles ...) from the hand root it reads during the update, which was
// the PHYSICAL hand body (a servo 13-60 mm behind the controller in motion,
// stepping at 60 Hz). For those tools the root given to scripts, and the root
// the hand is then drawn at, is the hand's controller pose of the last render
// (when the hand is free there, native_physics nativeHandFreeAtPose; eased
// over 60 ms at a contact). Hand and item use the same root, so they stay
// rigid to each other; what remains is one render frame of latency.
struct ToolAnchor {uint64_t ticket=0,tick=0;Matrix root=identity();float weight=0;int64_t time=0;bool valid=false;unsigned refusals=0;};
static ToolAnchor toolAnchors[2];
static bool toolAnchorRoot(unsigned side,uint64_t ticket,Matrix& root){
    const auto& a=toolAnchors[side];
    if(!a.valid||!ticket||GetTickCount64()-a.tick>100||!rigidMatrix(a.root))return false;   // R29: per hand, not per body
    root=a.root;return true;
}
// Render count for the carried-tool latch (DisplayLatch); reads made during a
// render (tool switching) are not reads by the update's scripts.
struct AnchorRenderScope {
    AnchorRenderScope(){anchorRendering=true;++anchorRenders;}
    ~AnchorRenderScope(){anchorRendering=false;}
};
bool readNativeHandRoot(uint64_t epoch,unsigned side,Matrix& root) {
    if(!nativePhysicalToolsEnabled()||epoch!=generation||side>1)return false;
    const auto& hand=physicalHands[side];
    if(!hand.ticket||hand.retained||!hand.visualValid||!currentHandDisplayBinding(epoch,side,hand)||!nativeHandWorldReady(epoch,hand.world))return false;
    HandBodyState state;Matrix fingers[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,state,fingers,warmed)||!warmed||!rigidMatrix(state.pose))return false;
    root=state.pose;return true;
}
bool readNativeToolRoot(uint64_t epoch,unsigned side,unsigned kind,Matrix& root) {
    if(!gunIndexInputDepth&&side==1&&kind>=1&&kind<=2&&scriptLifecycle()&&gunIndexProbeOwned(epoch,kind-1)) {
        if(physicalHands[1].ticket)return false;
        GunIndexInputScope scope;return readNativeToolRoot(epoch,side,kind,root);
    }
    if(!nativePhysicalToolsEnabled()||epoch!=generation||!kind||!validHandTool(side,kind))return false;
    const auto& hand=physicalHands[side];
    if(static_cast<unsigned>(hand.tool)!=kind||hand.retained||!hand.ticket||!nativeHandWorldReady(epoch,hand.world))return false;
    if(kind<=2&&(!currentGunDisplayBinding(epoch,kind-1,hand)||!gunDisplayPositioned(epoch,kind-1,hand)))return false;
    HandBodyState state;Matrix fingers[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,state,fingers,warmed)||!rigidMatrix(state.pose))return false;
    const bool gun=kind<=2;
    if(!warmed||(gun&&hand.indexTransitionWarm&&!nativeGunIndexPoseValidated(hand.ticket))) {
        if(gun&&hand.indexTransitionWarm&&hand.visualValid&&rigidMatrix(hand.visualRoot)) {
            root=hand.visualRoot;return true;
        }
        return false;
    }
    root=state.pose;
    if(scriptCarriedHandTool(hand.tool)){
        Matrix anchored;if(toolAnchorRoot(side,hand.ticket,anchored))root=anchored;
        if(!anchorRendering){
            auto& s=anchorServed[side];
            s.root=root;s.rootValid=rigidMatrix(root);s.ticket=hand.ticket;s.renders=anchorRenders;
        }
    }
    return true;
}
bool readNativePullRoot(uint64_t epoch,unsigned side,Matrix& root) {
    if(!nativePhysicalToolsEnabled()||epoch!=generation||side>1)return false;
    const auto& hand=physicalHands[side];
    if(!hand.ticket||hand.retained||!hand.visualValid||!currentHandDisplayBinding(epoch,side,hand)||!nativeHandWorldReady(epoch,hand.world))return false;
    HandBodyState state;Matrix fingers[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,state,fingers,warmed)||!rigidMatrix(state.pose)||
       (!warmed&&!hand.toolTransitionWarm))return false;
    root=state.pose;return true;
}
bool readNativeFreeHandPoint(uint64_t epoch,unsigned side,int finger,Vec3& point) {
    if(side>=2||physicalHands[side].tool!=HandTool::Free||physicalHands[side].toolTransitionWarm)return false;
    return readNativeHandPoint(epoch,side,finger,point);
}
bool nativeHandCollisionFit129(uint64_t epoch,unsigned side,unsigned& fit) {
    if(epoch!=generation||side>=2)return false;
    fit=physicalHands[side].fit;
    return fit<4&&fit%2==side;
}
bool nativeHandToolObservation130(uint64_t epoch,unsigned side,unsigned& tool,bool& warming) {
    tool=0;warming=false;
    if(epoch!=generation||side>=2||!physicalHands[side].ticket)return false;
    tool=static_cast<unsigned>(physicalHands[side].tool);warming=physicalHands[side].toolTransitionWarm;
    return true;
}
bool nativeFreeHandRecoveryReady(uint64_t epoch,unsigned side,uint64_t ticket){
    if(epoch!=generation||side>=2||!ticket)return false;
    const auto& hand=physicalHands[side];
    return hand.ticket==ticket&&hand.tool==HandTool::Free&&!hand.retained&&
        !hand.staged&&!hand.toolTransitionWarm&&!hand.indexTransitionWarm&&
        !hand.displayedHeld&&!hand.cylinderPalm181&&!hand.cylinderPalmRestore181&&!hand.pumpRestorePose151;
}
// R38 A3c (defect 3): a hand carrying a script-drawn tool (scriptCarriedHandTool: no physics hold, the item is
// placed from this hand's root every render) may be reseated by the runaway rule like a free hand.
bool nativeCarriedHandRunawayReady(uint64_t epoch,unsigned side,uint64_t ticket){
    if(epoch!=generation||side>=2||!ticket)return false;
    const auto& hand=physicalHands[side];
    return hand.ticket==ticket&&hand.tool!=HandTool::Free&&scriptCarriedHandTool(hand.tool)&&!hand.retained&&
        !hand.staged&&!hand.toolTransitionWarm&&!hand.displayedHeld&&!nativeHeldGripTicket(epoch,side);
}
// R88i diagnostic (carryTorch 120 Hz: the right torch hand reseated ~260 ms late): which
// nativeCarriedHandRunawayReady term failed (bit set = failed).
unsigned nativeCarriedHandRunawayBits(uint64_t epoch,unsigned side,uint64_t ticket){
    if(epoch!=generation||side>=2||!ticket)return 1u;
    const auto& hand=physicalHands[side];
    return (hand.ticket!=ticket?2u:0u)|(hand.tool==HandTool::Free?4u:0u)|(!scriptCarriedHandTool(hand.tool)?8u:0u)|
        (hand.retained?16u:0u)|(hand.staged?32u:0u)|(hand.toolTransitionWarm?64u:0u)|(hand.displayedHeld?128u:0u)|
        (nativeHeldGripTicket(epoch,side)?256u:0u);
}
unsigned nativeCylinderPalmProbe181(uint64_t epoch,uint64_t& ticket,uint64_t& step){
    ticket=step=0;if(epoch!=generation||!nativePhysicalToolsEnabled())return 0;
    const auto& hand=physicalHands[0];
    if(!hand.ticket||hand.retained||hand.tool!=HandTool::Free||!nativeHandWorldReady(epoch,hand.world))return 0;
    HandBodyState body;Matrix applied[19],expected[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,body,applied,warmed)||!cylinderPushPose181(0,expected))return 0;
    ticket=hand.ticket;step=nativeHandPhysicsStep(ticket);
    return (hand.cylinderPalm181?1u:0u)|(hand.cylinderPalmRestore181?2u:0u)|
        (!std::memcmp(applied,expected,sizeof(expected))?4u:0u)|(warmed?8u:0u)|
        (hand.cylinderPalmSqueeze181>=.5f&&!std::memcmp(applied,hand.cylinderPalmGoal181,sizeof(applied))?16u:0u);
}
// R24 #15: a script-published display root for one hand (visual only: the
// physical hand, its collision, grip input and ownership are unchanged). It
// is used only by renders within 50 ms of publication, in the same epoch, and
// only while within 30 cm of the tracked hand, so a stale or far value never
// moves the hand.
// R37 U1 row 17: `onHeld` roots were published in the frame of the gun held by `gunSide`
// (`local` = relative to its Newton body) and are recomposed on the gun as drawn.
struct ScriptHandDisplayRoot {uint64_t epoch=0,stamp=0;Matrix root=identity();bool set=false;int pose=-1;float weight=0;
    bool onHeld=false;unsigned gunSide=2;Matrix local=identity();uint64_t finalStep=0;
    // R38 A3b: a root fixed on a mesh entity AS DRAWN (drawnDisplayMatrix), relation taken once.
    bool onMesh=false;EntityIdentity mesh{};Matrix meshLocal=identity();};
// R37 U1 fixture counters (read-only): renders on which a set root was refused (stale
// or too far) and the hand fell back to its own pose, per side.
static unsigned scriptRootRefusedRenders[2]{},scriptRootDrawnRenders[2]{};
static ScriptHandDisplayRoot scriptHandDisplayRoots[2];
bool setNativeHandDisplayRoot(uint64_t epoch,unsigned side,const Matrix& root) {
    if(side>1||!epoch||epoch!=generation||!rigidMatrix(root))return false;
    scriptHandDisplayRoots[side]={epoch,GetTickCount64(),root,true,-1,0};return true;
}
// 2026-11-13 insertion push: the same visual-only root, plus the custom pose the
// displayed fingers blend toward (weight 0..1) this render.
bool setNativeHandDisplayPose(uint64_t epoch,unsigned side,const Matrix& root,int pose,float weight) {
    if(!setNativeHandDisplayRoot(epoch,side,root))return false;
    if(pose>=0&&static_cast<unsigned>(pose)<customHandPoseCount&&std::isfinite(weight)){
        scriptHandDisplayRoots[side].pose=pose;scriptHandDisplayRoots[side].weight=std::clamp(weight,0.f,1.f);
    }
    return true;
}
// R37 debug 2c row 17 (gun-shell at cadence 2, r37e2g: 6 renders "handRefused" right after the commit):
// the loading hand's travel root stayed live up to 100 ms after the shell committed, while the hand was
// rebuilt as a free hand, so for those renders the hand was either drawn at the stale push pose or
// refused it. A travel that ends marks its root final (it lives only until the next update starts) or
// clears it at once (cancel); the hand is then drawn on its own pose, which is what it is.
bool endNativeHandDisplayRootAfterUpdate(uint64_t epoch,unsigned side) {
    if(side>1)return false;auto& r=scriptHandDisplayRoots[side];
    if(!r.set||r.epoch!=epoch)return false;
    r.finalStep=lifecycleStep()?lifecycleStep():1;return true;
}
void clearNativeHandDisplayRoot(uint64_t epoch,unsigned side) {
    if(side<2&&scriptHandDisplayRoots[side].epoch==epoch)scriptHandDisplayRoots[side].set=false;
}
bool setNativeHandDisplayPoseOnHeld(uint64_t epoch,unsigned side,unsigned gunSide,const Matrix& root,int pose,float weight) {
    if(gunSide>1||anchorRendering||!setNativeHandDisplayPose(epoch,side,root,pose,weight))return false;
    Matrix gun;auto& r=scriptHandDisplayRoots[side];
    if(readNativeHeldNewton(epoch,gunSide,gun)){
        Matrix local=multiply(inverseRigid(gun),root);
        if(rigidifyNearRigid(local)){r.onHeld=true;r.gunSide=gunSide;r.local=local;}
    }
    return true;
}
// R38 A3b (keyleftwobble r38b1/r38b2: the hand on the riding world-carried key moved 29-44 mm in the
// drawn key's frame with a root on the ride target, on the key entity and on its Newton body alike;
// the key is drawn by its body-drawn submesh, drawnDisplayMatrix): the hand is drawn on that mesh as
// drawn on every render, at the relation it had when this root was first published (kept while the
// script keeps publishing it for the same mesh, 100 ms). Visual only, VR_HandDisplayRoot rules.
bool setNativeHandDisplayRootOnMesh(uint64_t epoch,unsigned side,const EntityIdentity& meshId,const Matrix& root){
    if(side>1||!epoch||epoch!=generation||!rigidMatrix(root)||meshId.isInvalid())return false;
    auto& r=scriptHandDisplayRoots[side];const auto now=GetTickCount64();
    if(r.set&&r.onMesh&&r.epoch==epoch&&r.mesh==meshId&&now>=r.stamp&&now-r.stamp<=100){r.stamp=now;return true;}
    void* mesh=resolveMeshEntity(meshId);Matrix drawn;
    if(!mesh||!drawnDisplayMatrix(mesh,drawn))return setNativeHandDisplayRoot(epoch,side,root);
    // The placed key mesh can be scaled. Only the recomposed world hand
    // is rigid; the local relation must preserve the inverse instance scale.
    Matrix local=multiply(inverseAffine(drawn),root);
    if(!affineMatrix(local))return setNativeHandDisplayRoot(epoch,side,root);
    r={epoch,now,root,true,-1,0};r.onMesh=true;r.mesh=meshId;r.meshLocal=local;return true;
}
void clearNativeHandDisplayRootOnMesh(uint64_t epoch,unsigned side,const EntityIdentity& mesh){
    if(side>1)return;
    auto& root=scriptHandDisplayRoots[side];
    if(root.set&&root.onMesh&&root.epoch==epoch&&root.mesh==mesh)root.set=false;
}
static bool meshDisplayRoot(const ScriptHandDisplayRoot& r,Matrix& out){
    if(!r.onMesh)return false;void* mesh=resolveMeshEntity(r.mesh);Matrix drawn;
    if(!mesh||!drawnDisplayMatrix(mesh,drawn))return false;
    out=multiply(drawn,r.meshLocal);return rigidifyNearRigid(out);
}
// This render's root of an onHeld display root: on the gun as drawn now. `final`: the gun
// side has rendered (its correction this render is known); otherwise the last render's.
static bool heldDisplayRoot(uint64_t epoch,const ScriptHandDisplayRoot& r,bool final,Matrix& out){
    Matrix gun;if(!r.onHeld||r.gunSide>1||!readNativeHeldNewton(epoch,r.gunSide,gun))return false;
    bool applied=false;Matrix c=nativeHeldDrawnCorrection(epoch,r.gunSide,&applied);
    if(!applied&&!final)c=nativeHeldLastCorrection(epoch,r.gunSide);
    out=multiply(c,multiply(gun,r.local));return rigidifyNearRigid(out);
}
// R35 (user on 1395: the hand does not anchor on the fuel cap it pulls): a script-published
// display OFFSET for one hand, applied to that hand's drawn root on every render (so it is
// not one update late like an absolute root). Visual only; used within 50 ms of publication.
struct ScriptHandDisplayOffset {uint64_t epoch=0,stamp=0;Matrix offset=identity();bool set=false;};
static ScriptHandDisplayOffset scriptHandDisplayOffsets[2];
bool setNativeHandDisplayOffset(uint64_t epoch,unsigned side,const Matrix& offset) {
    if(side>1||!epoch||epoch!=generation||!rigidMatrix(offset))return false;
    const Vec3 d{offset.m[3],offset.m[7],offset.m[11]};
    if(dot(d,d)>.15f*.15f)return false;
    scriptHandDisplayOffsets[side]={epoch,GetTickCount64(),offset,true};return true;
}
static bool readScriptHandDisplayOffset(uint64_t epoch,unsigned side,Matrix& offset){
    if(side>1)return false;auto& o=scriptHandDisplayOffsets[side];const auto now=GetTickCount64();
    if(!o.set||o.epoch!=epoch||now<o.stamp||now-o.stamp>50){o.set=false;return false;}
    offset=o.offset;return true;
}
struct ScriptRootDrawn {bool set=false;Matrix root=identity();Matrix fingers[19]{};};
static ScriptRootDrawn scriptRootDrawn[2];   // R30: this render's script-drawn hand root (moved with its tool's latch)
static bool readScriptHandDisplayRoot(uint64_t epoch,unsigned side,const Matrix& tracked,Matrix& out,Matrix (*fingers)[19]=nullptr) {
    if(side>1)return false;
    auto& r=scriptHandDisplayRoots[side];const auto now=GetTickCount64();
    if(r.set&&r.finalStep&&lifecycleStep()!=r.finalStep){r.set=false;return false;}   // its travel ended (R37 2c): not a fallback
    // R37 U1 row 17 (user on 1421: the insertion pose "flickers"): a root on the held gun is
    // recomposed on the drawn gun every render, so it is never stale within an update; it is
    // kept for 100 ms (two missed updates) and measured against THIS render's controller, so
    // a lagging physical hand or a hitch does not drop the hand to its carry pose for a render.
    const unsigned limit=(r.onHeld||r.onMesh)?100u:50u;
    // R38 A3 (keyleft r38a3b: the left readied key's ride root refused on every render, 9 cm from the
    // controller): bounded, the reason (1 stale, 2 beyond 30 cm of the drawn hand) and its measure.
    static unsigned refusalReports=0;
    if(!r.set||r.epoch!=epoch||now<r.stamp||now-r.stamp>limit){
        if(r.set&&r.epoch==epoch){++scriptRootRefusedRenders[side];
            if(refusalReports<24){++refusalReports;log("Script hand root refused: side=%u reason=stale ageMs=%llu limit=%u",side,
                static_cast<unsigned long long>(now>=r.stamp?now-r.stamp:0),limit);}}
        r.set=false;return false;}
    Matrix root=r.root;
    if(r.onMesh&&!meshDisplayRoot(r,root)){r.set=false;return false;}
    const Matrix* against=&tracked;
    if(r.onHeld){
        Matrix moved;if(heldDisplayRoot(epoch,r,false,moved))root=moved;
        if(renderControllerFrame[side]==anchorRenders&&rigidMatrix(renderController[side]))against=&renderController[side];
    }
    const Vec3 d{root.m[3]-against->m[3],root.m[7]-against->m[7],root.m[11]-against->m[11]};
    // R88ac (user on 1922: "the cutters still persist … if my controller that's gripping the handles drifts too far
    // away while still gripping the handle, the mod releases that VR hand"; log 48640 2:17 "Script hand root refused:
    // reason=far distance=0.30-0.38", the second hand dropped to its controller while the grip was held): the
    // second hand of a two-hand tool (cutters' second handle, wrench head) stays on its handle while that tool grip
    // is published; the tool's own grip rule (squeeze/tracking, tool_use.hps) ends it. Every other script root
    // keeps the 30 cm limit.
    const int scriptTool=scriptHandTool(epoch,side);
    const bool twoHandToolSecond=scriptTool==static_cast<int>(HandTool::CuttersSecond)||scriptTool==static_cast<int>(HandTool::WrenchHead);
    if(!r.onMesh&&!twoHandToolSecond&&dot(d,d)>.30f*.30f){++scriptRootRefusedRenders[side];
        if(refusalReports<24){++refusalReports;log("Script hand root refused: side=%u reason=far distance=%.3f root=(%.3f,%.3f,%.3f) against=(%.3f,%.3f,%.3f) onHeld=%d",
            side,std::sqrt(dot(d,d)),root.m[3],root.m[7],root.m[11],against->m[3],against->m[7],against->m[11],r.onHeld);}
        return false;}
    if(fingers&&r.pose>=0&&r.weight>0){
        Matrix authored[19],socket;
        if(customHandPose(static_cast<unsigned>(r.pose),side,authored,socket))blendHandPoses(*fingers,authored,r.weight,*fingers);
    }
    ++scriptRootDrawnRenders[side];
    out=root;return true;
}
static bool handPointLocal(unsigned side,int finger,Vec3& local);
bool readNativeHandPoint(uint64_t epoch,unsigned side,int finger,Vec3& point) {
    if(!nativePhysicalToolsEnabled()||epoch!=generation||side>1||finger< -1||finger>4)return false;
    const auto& hand=physicalHands[side];
    if(!hand.ticket||hand.retained||!hand.visualValid||!nativeHandWorldReady(epoch,hand.world))return false;
    if(!currentHandDisplayBinding(epoch,side,hand)){
        // The stock hand can touch the slide-held prop while Newton waits for
        // clearance to replace its shape. Only the actual palm is eligible.
        if(finger!=-1||hand.tool!=HandTool::Shotgun||hand.gunOwnerBound||
           nativeHeldGripTicket(epoch,side)||!nativeForeEndGrip(epoch,1-side,physicalHands[1-side].ticket))return false;
    }
    HandBodyState body;Matrix applied[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,body,applied,warmed)||!warmed||!rigidMatrix(body.pose))return false;
    Vec3 local{};
    if(!handPointLocal(side,finger,local))return false;
    point=transform(body.pose,local);return finite(point);
}
// R37 U1 row 1: the same hand point in hand MODEL space (the displayed fingers on
// the hand root), so a caller can put it on the root the hand is DRAWN with
// instead of the physical body (which trails the controller).
bool readNativeHandLocalPoint(uint64_t epoch,unsigned side,int finger,Vec3& local) {
    if(!nativePhysicalToolsEnabled()||epoch!=generation||side>1||finger< -1||finger>4)return false;
    const auto& hand=physicalHands[side];
    if(!hand.ticket||hand.retained||!hand.visualValid||!currentHandDisplayBinding(epoch,side,hand)||!nativeHandWorldReady(epoch,hand.world))return false;
    return handPointLocal(side,finger,local);
}
static bool handPointLocal(unsigned side,int finger,Vec3& local) {
    const auto& hand=physicalHands[side];
    const auto& fit=metricHandFits[hand.fit];local={};
    if(finger<0) {
        for(const auto& palm:fit.palms){local.x+=palm.matrix.m[3]*.2f;local.y+=palm.matrix.m[7]*.2f;local.z+=palm.matrix.m[11]*.2f;}
    } else {
        HandCollisionPose valid;if(!handCollisionPose(hand.fit,hand.visualFingers,valid))return false;
        Matrix joints[19];bool found=false;
        for(unsigned i=0;i<19;++i) {
            const auto& link=fit.fingers[i];
            joints[i]=multiply(link.parent<0?fit.wrist:joints[link.parent],hand.visualFingers[i]);
            if(handJointDefinitions[side][i].finger==static_cast<unsigned>(finger)&&link.next<0){local=transform(joints[i],link.tip);found=true;}
        }
        if(!found)return false;
    }
    return finite(local);
}
// R37 U1: the root this hand was DRAWN on at the last render (the display latch's
// anchor for this hand: hand mesh model), same epoch only. Script displays that
// follow a hand through the latch (pins, the flare cord) are placed from it, so the
// latch carries them rigidly with the drawn hand.
bool readNativeLatchRoot(uint64_t epoch,unsigned side,Matrix& root) {
    if(!nativePhysicalToolsEnabled()||epoch!=generation||side>1||latchAnchorEpoch[side]!=epoch||!rigidMatrix(latchAnchor[side])||
       GetTickCount64()-latchAnchorTick[side]>100||latchAnchorRender[side]!=anchorRenders)return false;   // the LAST render drew it
    root=latchAnchor[side];return true;
}
// R35 (user on 1395: the bag inventory needs "my hand/finger at a certain angle in
// order to select an item"): the point the player SEES, i.e. the hand as the last
// render drew it (presentRoot, controller-anchored) with its drawn fingers, not
// the physical body that trails the controller by centimetres. Also available
// while a replacement body warms (the drawn hand is still shown then).
// R36 fixture probe (read-only; user on 1404: door grips drawn with the forearm tilted and not
// thumb-up): the hand MODEL matrix as drawn by the last render (<= 100 ms old). Right-hand
// model axes: +X toward the wrist, palm +Y, little finger +Z.
bool readNativeDrawnHandRoot(uint64_t epoch,unsigned side,Matrix& root) {
    if(!nativePhysicalToolsEnabled()||epoch!=generation||side>1)return false;
    if(!presentShown[side]||!rigidMatrix(presentRoot[side])||GetTickCount64()-presentTick[side]>100)return false;
    root=presentRoot[side];return true;
}
// Mean of the distal 2 mm of skin weighted at least 95% to j_[LR]_Index_4
// in bone-local units, independently measured on both shipped hand models.
static constexpr Vec3 indexPads[]={{-.07404f,-.30930f,2.94084f},{.01561f,.10115f,-2.95143f},
                                  {-.05198f,-.21063f,2.94326f},{.01529f,.12449f,-2.94666f}};
struct RollerCaseSample {uint64_t epoch=0,stamp=0;Matrix frame{},inverse{};};
static RollerCaseSample rollerCases[2];
bool setNativeRollerCase(uint64_t epoch,unsigned side,const Matrix& frame){
    if(epoch!=generation || side>=2 || !affineMatrix(frame))return false;
    const Vec3 x{frame.m[0],frame.m[4],frame.m[8]},y{frame.m[1],frame.m[5],frame.m[9]},z{frame.m[2],frame.m[6],frame.m[10]};
    if(std::abs(dot(x,cross(y,z)))<1e-8f)return false;
    const Matrix inverse=inverseAffine(frame);
    if(!affineMatrix(inverse))return false;
    rollerCases[side]={epoch,GetTickCount64(),frame,inverse};
    return true;
}
static void clearDrawnRollerPad(uint64_t epoch,unsigned side,unsigned fitIndex,const Matrix (&fingers)[19],
                               const Matrix& controller,Matrix& model){
    const auto& sample=rollerCases[side];
    if(!sample.epoch || sample.epoch!=epoch || fitIndex>=4 || fitIndex%2!=side)return;
    const auto now=GetTickCount64();
    if(now<sample.stamp || now-sample.stamp>50)return;
    const auto& fit=metricHandFits[fitIndex];
    Matrix index=multiply(model,fit.wrist);
    for(unsigned i=0;i<19;++i){
        if(handJointDefinitions[side][i].finger!=1)continue;
        index=multiply(index,fingers[i]);
        if(fit.fingers[i].next>=0)continue;
        const Vec3 local=transform(sample.inverse,transform(index,indexPads[fitIndex]));
        const float depth=rollerPadClearance(local,transform(sample.inverse,transform(controller,{})).z);
        model.m[3]+=sample.frame.m[2]*depth;
        model.m[7]+=sample.frame.m[6]*depth;
        model.m[11]+=sample.frame.m[10]*depth;
        return;
    }
}
bool readNativeDrawnIndexPad(uint64_t epoch,unsigned side,Vec3& point) {
    Matrix wrist;
    if(!readNativeDrawnHandRoot(epoch,side,wrist))return false;
    const auto& hand=physicalHands[side];
    if(!hand.ticket || !hand.visualValid || hand.fit>=4 || hand.fit%2!=side)return false;
    const auto& fit=metricHandFits[hand.fit];
    for(unsigned i=0;i<19;++i){
        if(handJointDefinitions[side][i].finger!=1 || fit.fingers[i].next>=0)continue;
        if(!fingerNodes[side][i])return false;
        Matrix bone;
        std::memcpy(&bone,static_cast<const char*>(fingerNodes[side][i])+0x7c,sizeof(bone));
        if(!affineMatrix(bone))return false;
        point=transform(bone,indexPads[hand.fit]);
        return finite(point);
    }
    return false;
}
bool readNativeDrawnHandPoint(uint64_t epoch,unsigned side,int finger,Vec3& point) {
    if(!nativePhysicalToolsEnabled()||epoch!=generation||side>1||finger< -1||finger>4)return false;
    const auto& hand=physicalHands[side];
    if(!hand.ticket||!hand.visualValid||!presentShown[side]||!rigidMatrix(presentRoot[side])||GetTickCount64()-presentTick[side]>100)return false;
    const auto& fit=metricHandFits[hand.fit];Vec3 local{};
    if(finger<0) {
        for(const auto& palm:fit.palms){local.x+=palm.matrix.m[3]*.2f;local.y+=palm.matrix.m[7]*.2f;local.z+=palm.matrix.m[11]*.2f;}
    } else {
        Matrix joints[19];bool found=false;
        for(unsigned i=0;i<19;++i) {
            const auto& link=fit.fingers[i];
            joints[i]=multiply(link.parent<0?fit.wrist:joints[link.parent],hand.visualFingers[i]);
            if(handJointDefinitions[side][i].finger==static_cast<unsigned>(finger)&&link.next<0){local=transform(joints[i],link.tip);found=true;}
        }
        if(!found)return false;
    }
    point=transform(presentRoot[side],local);return finite(point);
}
// R17: the palm and the five fingertips of one hand from a single body read
// (HandPoints indices: 0 palm, 1..5 fingers 0..4), as readNativeHandPoint.
bool readNativeHandPoints(uint64_t epoch,unsigned side,HandPoints& out) {
    out={};
    if(!nativePhysicalToolsEnabled()||epoch!=generation||side>1)return false;
    const auto& hand=physicalHands[side];
    if(!hand.ticket||hand.retained||!hand.visualValid||!currentHandDisplayBinding(epoch,side,hand)||!nativeHandWorldReady(epoch,hand.world))return false;
    HandBodyState body;Matrix applied[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,body,applied,warmed)||!warmed||!rigidMatrix(body.pose))return false;
    const auto& fit=metricHandFits[hand.fit];
    Vec3 palm{};
    for(const auto& p:fit.palms){palm.x+=p.matrix.m[3]*.2f;palm.y+=p.matrix.m[7]*.2f;palm.z+=p.matrix.m[11]*.2f;}
    out.point[HandPoints::palm]=transform(body.pose,palm);out.valid[HandPoints::palm]=finite(out.point[HandPoints::palm]);
    HandCollisionPose valid;
    if(handCollisionPose(hand.fit,hand.visualFingers,valid)) {
        Matrix joints[19];
        for(unsigned i=0;i<19;++i) {
            const auto& link=fit.fingers[i];
            joints[i]=multiply(link.parent<0?fit.wrist:joints[link.parent],hand.visualFingers[i]);
            const unsigned finger=handJointDefinitions[side][i].finger;
            if(link.next<0&&finger<5) {
                const Vec3 tip=transform(body.pose,transform(joints[i],link.tip));
                out.point[1+finger]=tip;out.valid[1+finger]=finite(tip);
            }
        }
    }
    return out.any();
}
bool nativeItemProbeEnabled() {
    return ready()&&probe&&authoredProbe[1]>=0&&
        !std::strcmp(authoredHandClips[authoredProbe[1]].name,"tool_gun_relaxed_idle");
}
bool bindNativeItemProbe(uint64_t epoch,void* mesh) {
    auto state=scriptLifecycle();
    if(!state||!state->entered||state->epoch!=epoch)return false;
    if(!mesh){itemProbeMesh=nullptr;return true;}
    if(!nativeItemProbeEnabled())return false;
    if(mesh&&(mesh==meshes[0]||mesh==meshes[1]))return false;
    if(mesh!=itemProbeMesh) {
        itemProbeSamples=0;
        log("Native item pose mesh bound: epoch=%llu mesh=%p",static_cast<unsigned long long>(epoch),mesh);
    }
    itemProbeMesh=mesh;visible(mesh,false);return true;
}
bool bindNativeHand(uint64_t epoch,int side,void* mesh) {
    auto state=scriptLifecycle();
    if(!enabled||!state||!state->entered||state->epoch!=epoch||side<0||side>1)return false;
    if(generation!=epoch){clearNativeHands();generation=epoch;}
    if(!mesh){releasePhysical(side,__LINE__);meshes[side]=nullptr;std::memset(fingerNodes[side],0,sizeof(fingerNodes[side]));return true;}
    if(mesh==meshes[side])return true;
    if(mesh==meshes[1-side])return false;
    Name name;const char* wrist=side==0?"j_L_Wrist":"j_R_Wrist";
    std::strcpy(name.text,wrist);name.length=std::strlen(wrist);
    using BoneNamed=void* (*)(void*,const Name*);
    void* bone=reinterpret_cast<BoneNamed>(base+bvr::retail::mesh_bone_by_name)(mesh,&name);
    if(!bone){log("Native hand mesh rejected: missing %s",wrist);return false;}
    void* nodes[19]{};
    for(unsigned i=0;i<19;++i) {
        Name joint;const auto& definition=handJointDefinitions[side][i];
        std::strcpy(joint.text,definition.name);joint.length=std::strlen(definition.name);
        nodes[i]=reinterpret_cast<BoneNamed>(base+bvr::retail::mesh_bone_by_name)(mesh,&joint);
        if(!nodes[i]){log("Native hand rejected: missing %s",definition.name);return false;}
        Matrix nativeBind;std::memcpy(&nativeBind,static_cast<char*>(nodes[i])+0x3c,sizeof(nativeBind));
        for(unsigned k=0;k<16;++k)
            if(!std::isfinite(nativeBind.m[k])||std::fabs(nativeBind.m[k]-definition.bind.m[k])>2e-5f) {
                log("Native hand rejected: unexpected bind transform for %s",definition.name);return false;
            }
    }
    std::memcpy(fingerNodes[side],nodes,sizeof(nodes));
    meshes[side]=mesh;visible(mesh,false);
    log("Script-owned native hand bound: epoch=%llu side=%d mesh=%p wrist=%p",static_cast<unsigned long long>(epoch),side,mesh,bone);
    return true;
}
bool poseNativeGuideHand(uint64_t epoch,unsigned side,unsigned pose,const EntityIdentity& id,
    const Matrix& grip,Matrix& socket){
    const auto* state=scriptLifecycle();
    if(!state||!state->entered||epoch!=state->epoch||side>1||!rigidMatrix(grip))return false;
    void* mesh=resolveMeshEntity(id);
    if(!mesh||mesh==meshes[0]||mesh==meshes[1])return false;
    Matrix fingers[19];
    if(!customHandPose(pose,side,fingers,socket))return false;
    void* nodes[19]{};
    using BoneNamed=void* (*)(void*,const Name*);
    const auto findBone=reinterpret_cast<BoneNamed>(base+bvr::retail::mesh_bone_by_name);
    for(unsigned i=0;i<19;++i){
        Name joint;
        const char* name=handJointDefinitions[side][i].name;
        joint.length=std::strlen(name);
        std::memcpy(joint.text,name,joint.length+1);
        nodes[i]=findBone(mesh,&joint);
        if(!nodes[i])return false;
    }
    publishNativeHandMeshPose(mesh,nodes,multiply(grip,inverseRigid(socket)),fingers);
    return true;
}
void clearNativeHands() {
    if(gunIndexInput.active)clearGunIndexInput("clear");
    for(unsigned side=0;side<2;++side){releasePhysical(side,__LINE__);physicalHands[side]={};}
    for(unsigned side=0;side<2;++side){gripFallback[side].reset();palmFallback[side].reset();physicalHands[side].rootSource.reset();}
    // Depart can precede or follow script reset; invalidate borrowed identities
    // without touching objects whose owning world may already be going away.
    meshes[0]=meshes[1]=nullptr;generation=0;
    itemProbeMesh=nullptr;
    std::memset(fingerNodes,0,sizeof(fingerNodes));
}
bool bindNativeHandPhysics(uint64_t epoch,unsigned fit,void* world) {
    if(!physicalDiagnostic||fit>=4||epoch!=generation||!nativeHandWorldReady(epoch,world))return false;
    auto& hand=physicalHands[fit%2];
    if(hand.world!=world||hand.fit!=fit){
        releasePhysical(fit%2,__LINE__);hand.world=world;hand.fit=fit;
        log("Native physical hand world bound: epoch=%llu fit=%u world=%p",static_cast<unsigned long long>(epoch),fit,world);
    }
    return true;
}
void retireNativeHandWorld(void* world) {
    // Native destruction owns the body and joint. Retire the fixture's value
    // identities before native memory can be reused; do not query it here.
    if(gunIndexInput.hand.world==world)gunIndexInput={};
    for(auto& source:inventorySources)if(source.grant.source().physical.world==reinterpret_cast<uintptr_t>(world)) {
        source.grant.cancel();source.body={};source.worlds={};
    }
    for(unsigned side=0;side<2;++side)if(physicalHands[side].world==world) {
        // The native world destructor owns remaining bodies. Forget borrowed
        // visual identities too; no callback may touch a retiring world's mesh.
        physicalHands[side]={};meshes[side]=nullptr;
        std::memset(fingerNodes[side],0,sizeof(fingerNodes[side]));
    }
}
uint64_t nativePhysicalHandTicket(uint64_t epoch,unsigned side) {
    if(!ready()||side>=2||epoch!=generation)return 0;
    const auto& hand=physicalHands[side];
    return !hand.retained&&currentHandDisplayBinding(epoch,side,hand)&&nativeHandWorldReady(epoch,hand.world)?hand.ticket:0;
}
int progressNativeRecoveredRoundGrip(uint64_t epoch,unsigned side,uint64_t body,
    const EntityIdentity& owner,unsigned kind) {
    if(side>=2||kind>=2||!ready()||!physicalDiagnostic||epoch!=generation||
       inventorySources[side].grant.token())return -1;
    auto& hand=physicalHands[side];
    if(!hand.ticket||!hand.visualValid||hand.retained||
       (hand.tool!=HandTool::Free&&hand.tool!=static_cast<HandTool>(kind+3))||
       !currentHandDisplayBinding(epoch,side,hand))return -1;
    const int result=stageNativeRecoveredRoundGrip(epoch,side,hand.ticket,body,owner,kind);
    if(result==1){hand.tool=static_cast<HandTool>(kind+3);hand.staged=false;hand.toolTransitionWarm=true;}
    return result;
}
int progressNativeWeaponGrip(uint64_t epoch,unsigned side,uint64_t body,
    const EntityIdentity& owner,unsigned kind) {
    if(side>=2||kind>=2||!ready()||!physicalDiagnostic||epoch!=generation||
       inventorySources[side].grant.token())return -1;
    auto& hand=physicalHands[side];
    // R31: a promoted support hand aligning into the handle grip keeps showing tool 19
    // until the handle grip is staged (then tool kind+1, below).
    EntityIdentity promotionOwner;
    const bool promoted=kind==0&&nativeWeaponPromoted(epoch,side,hand.ticket)&&
        nativeHeldEntityIdentity(epoch,side,promotionOwner)&&promotionOwner==owner;
    const bool promotedAligning=kind==0&&nativeWeaponPromotedAligning(epoch,side,hand.ticket)&&
        nativeHeldEntityIdentity(epoch,side,promotionOwner)&&promotionOwner==owner;
    EntityIdentity retainedOwner;
    const bool caughtStock=kind==1 && hand.tool==HandTool::Shotgun &&
        nativeRetainedAcquisitionTool(epoch,side,hand.ticket)==unsigned(HandTool::Shotgun) &&
        nativeHeldEntityIdentity(epoch,side,retainedOwner) && retainedOwner==owner;
    if(!hand.ticket||!hand.visualValid||hand.retained||
       (hand.tool!=HandTool::Free&&hand.tool!=static_cast<HandTool>(kind+1)&&hand.tool!=HandTool::RevolverSupport)||
       (!promoted&&!promotedAligning&&(hand.tool==HandTool::RevolverSupport?!nativeWeaponSupportGripInput(epoch,side,hand.ticket):
        hand.tool!=HandTool::Free&&!caughtStock&&!nativeWeaponGripPresented(epoch,side,hand.ticket,owner,kind)))){
        // R24 r24q: the zone support hand was never staged into Henri's support
        // pose. Record why progression is refused before staging (bounded).
        static unsigned refusals=0;
        if(log&&refusals++<16)log("Weapon grip progression refused: side=%u kind=%u ticket=%llu visual=%d retained=%d tool=%u supportInput=%d",
            side,kind,static_cast<unsigned long long>(hand.ticket),hand.visualValid,hand.retained,static_cast<unsigned>(hand.tool),
            hand.ticket?nativeWeaponSupportGripInput(epoch,side,hand.ticket):0);
        return -1;
    }
    // R31: a support hand that survived its primary takes the handle grip.
    if(promoted){
        const int restaged=restageNativeWeaponHandle(epoch,side,hand.ticket,body,owner,kind);
        if(restaged==1){hand.tool=static_cast<HandTool>(kind+1);hand.staged=false;hand.toolTransitionWarm=true;}
        return restaged;
    }
    const int result=stageNativeWeaponGrip(epoch,side,hand.ticket,body,owner,kind);
    if(result==1&&promotedAligning){finishNativeWeaponPromotion(side);
        static unsigned done=0;if(log&&done++<16)log("Weapon promoted handle grip staged: side=%u kind=%u",side,kind);}
    if(result==1){hand.tool=nativeWeaponSupportGripInput(epoch,side,hand.ticket)?
        HandTool::RevolverSupport:static_cast<HandTool>(kind+1);hand.staged=false;hand.toolTransitionWarm=true;
        static unsigned reports=0;
        if(log&&reports++<16)log("Weapon grip staged: side=%u kind=%u tool=%u ticket=%llu",side,kind,static_cast<unsigned>(hand.tool),
            static_cast<unsigned long long>(hand.ticket));}
    return result;
}
uint64_t offerNativeInventoryPoseSource(const InventoryPoseSource& source) {
    if(!ready()||!physicalDiagnostic||source.side>=2||source.scriptScope!=scriptExecutionScope()||
       !source.scriptScope||source.physical.epoch!=generation)return 0;
    auto& hand=physicalHands[source.side];auto& pending=inventorySources[source.side];
    if(hand.tool!=HandTool::Free||!hand.ticket||!hand.visualValid||hand.retained||
       hand.ticket!=source.physical.hand||hand.world!=reinterpret_cast<void*>(source.physical.world)||
       nativeHeldGripTicket(generation,source.side)||
       !currentHandDisplayBinding(generation,source.side,hand))return 0;
    NativeHandPressIdentity actual;
    if(!readNativeHandPressIdentity(hand.ticket,actual)||actual.epoch!=source.physical.epoch||
       actual.world!=source.physical.world||actual.hand!=source.physical.hand||
       actual.step!=source.physical.step||actual.inputGeneration!=source.physical.inputGeneration||
       actual.press!=source.physical.press||actual.processedPrediction!=source.physical.processedPrediction||
       actual.consumed!=source.physical.consumed)return 0;
    const auto token=pending.grant.offer(source,GetTickCount64());
    if(token){pending.body={};pending.worlds={scriptLifecycle()->world,source.physical.world};}return token;
}
bool bindNativeInventoryPoseSource(unsigned side,uint64_t token,
    const InventoryPoseBinding& binding,const EntityIdentity& body) {
    if(side>=2||body.isInvalid()||!validHandTool(side,binding.tool)||!scriptExecutionScope())return false;
    auto& pending=inventorySources[side];
    const auto* state=scriptLifecycle();
    if(!state||!pending.worlds.matchesContext(state->world))return false;
    if(!pending.grant.bind(token,scriptExecutionScope(),binding,GetTickCount64()))return false;
    pending.body=body;return true;
}
void observeNativeInventoryPoseSource(unsigned side,uint64_t epoch,uint64_t logicalContext,
    uint64_t input,uint64_t publication,int64_t prediction,bool tracked,float squeeze) {
    if(side>=2)return;
    auto& pending=inventorySources[side];
    if(!pending.grant.token())return;
    const auto* state=scriptLifecycle();const auto& hand=physicalHands[side];
    // Validate both domains before asking anything of the native world. The
    // sampler's logical generation is not the grant's physical hand world.
    if(!state||state->epoch!=epoch||generation!=epoch||state->world!=logicalContext||
       !pending.worlds.matches(logicalContext,reinterpret_cast<uintptr_t>(hand.world))||
       pending.worlds.physicsWorld!=pending.grant.source().physical.world||
       !nativeHandWorldReady(epoch,hand.world)) {
        if(privatePhysicalRoundSourceFrame())log("Native production source observation rejected: context=%llu expected=%llu physics=%llu expectedPhysics=%llu epoch=%llu presenterEpoch=%llu",
            static_cast<unsigned long long>(logicalContext),static_cast<unsigned long long>(pending.worlds.logicalContext),
            static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(hand.world)),static_cast<unsigned long long>(pending.worlds.physicsWorld),
            static_cast<unsigned long long>(epoch),static_cast<unsigned long long>(generation));
        pending.grant.cancel();pending.body={};pending.worlds={};return;
    }
    const auto previousPrediction=pending.grant.prediction();
    if(!pending.grant.observe(epoch,pending.worlds.physicsWorld,input,publication,prediction,
        GetTickCount64(),tracked,squeeze)){
        if(privatePhysicalRoundSourceFrame())log("Native production source observation ended: tracked=%d squeeze=%g publication=%llu prediction=%lld previousPrediction=%lld",
            tracked,squeeze,static_cast<unsigned long long>(publication),static_cast<long long>(prediction),static_cast<long long>(previousPrediction));
        pending.body={};pending.worlds={};
    }
}
InventoryPosePhase nativeInventoryPoseSourcePhase(unsigned side,uint64_t token) {
    if(side>=2||!token)return InventoryPosePhase::Empty;
    auto& pending=inventorySources[side];
    if(pending.grant.token()!=token)return InventoryPosePhase::Empty;
    const auto* state=scriptLifecycle();
    if(!state||!pending.worlds.matchesContext(state->world)) {
        pending.grant.cancel();pending.body={};pending.worlds={};return InventoryPosePhase::Empty;
    }
    if(!pending.grant.tick(GetTickCount64())){pending.body={};pending.worlds={};return InventoryPosePhase::Empty;}
    return pending.grant.phase();
}
bool cancelNativeInventoryPoseSource(unsigned side,uint64_t token) {
    if(side>=2||!token||inventorySources[side].grant.token()!=token)return false;
    inventorySources[side].grant.cancel();inventorySources[side].body={};inventorySources[side].worlds={};return true;
}
void cancelNativeInventoryPoseSources() {
    for(auto& pending:inventorySources){pending.grant.cancel();pending.body={};pending.worlds={};}
}
bool nativePresenterAnalogRolesIdle(unsigned side){
    // R88u (headset log 11320 on 1906: after a save retired the hands, a hand that had held the lantern or a gun kept
    // its last authored tool; releasePhysical clears the ticket but not the tool, and no presentation runs while world
    // interaction waits for the neutral barrier, so an empty closed grip never counted as neutral). A hand with no
    // body ticket presents no tool: the stale tool value is ignored (it is still the next presentation's comparison).
    return side<2&&!inventorySources[side].grant.token()&&
        (physicalHands[side].tool==HandTool::Free||!physicalHands[side].ticket)&&!physicalHands[side].retained;
}
uint64_t acquireNativeInventoryPoseSource(uint64_t epoch,unsigned side,uint64_t token,
    void* world,void* body,void* owner) {
    if(side>=2||!ready()||epoch!=generation||!token||!scriptExecutionScope())return 0;
    auto& pending=inventorySources[side];auto& hand=physicalHands[side];
    if(nativeInventoryPoseSourcePhase(side,token)!=InventoryPosePhase::Ready||
       pending.grant.source().physical.epoch!=epoch||hand.ticket!=pending.grant.hand()||
       hand.world!=world||!pending.worlds.matches(scriptLifecycle()->world,reinterpret_cast<uintptr_t>(world)))return 0;
    const auto binding=pending.grant.binding(); // consume clears the grant.
    const auto acquired=transferNativeSourceRoundBody(pending.grant,token,binding,
        pending.body,hand.ticket,world,body,owner);
    if(!pending.grant.token()){pending.body={};pending.worlds={};}
    return acquired;
}
bool readNativeDisplayedCurls(uint64_t epoch,unsigned side,uint64_t ticket,float (&curls)[19]) {
    if(!ready()||epoch!=generation||side>=2||!ticket)return false;
    const auto& hand=physicalHands[side];
    if(hand.ticket!=ticket||!hand.visualValid||hand.tool!=HandTool::Free)return false;
    std::copy(hand.displayedJoints,hand.displayedJoints+19,curls);return true;
}
bool nativeReleasedRoundPinch(uint64_t epoch,unsigned side,uint64_t ticket,unsigned kind) {
    if(!ready()||epoch!=generation||side>=2||kind>=2||!ticket)return false;
    const auto& hand=physicalHands[side];
    if(hand.ticket!=ticket||!hand.visualValid||hand.retained||hand.toolTransitionWarm||
       hand.tool!=static_cast<HandTool>(kind+3)||inventorySources[side].grant.token()||
       scriptHandTool(epoch,side)!=0||!currentHandDisplayBinding(epoch,side,hand))return false;
    HandBodyState body;Matrix applied[19],expected[19];bool warmed=false;
    return readNativeHandBody(ticket,body,applied,warmed)&&warmed&&
        toolHandPose(side,hand.tool,expected)&&!std::memcmp(applied,expected,sizeof(applied));
}
float nativeHandTouchSurfaceGap(uint64_t ticket,uint64_t step,uint64_t revision,unsigned index) {
    if(!ready()||!ticket)return -1.f;
    unsigned side=0;
    while(side<2&&physicalHands[side].ticket!=ticket)++side;
    if(side==2||!physicalHands[side].visualValid||!meshes[side]||
       !nativeHandWorldReady(generation,physicalHands[side].world))return -1.f;
    Vec3 contact;
    if(!readNativeHandTouch(ticket,step,revision,index,&contact))return -1.f;
    HandBodyState body;Matrix applied[19],local[19];bool warmed=false;
    if(!readNativeHandBody(ticket,body,applied,warmed)||!warmed)return -1.f;
    // Use the actual displayed articulation, but the current physical root.
    // Render-only root interpolation must never move acquisition authority.
    for(unsigned joint=0;joint<19;++joint) {
        if(!fingerNodes[side][joint])return -1.f;
        std::memcpy(&local[joint],static_cast<char*>(fingerNodes[side][joint])+0x3c,sizeof(Matrix));
    }
    HandSurfacePoint hit;
    if(!nearestWorldHandSurface(physicalHands[side].fit,local,body.pose,contact,hit))return -1.f;
    return hit.distance;
}
bool calculateChairSurfaceShift(uint64_t epoch,unsigned side,uint64_t ticket,const Matrix& handInBody,
                               const Matrix& woodInBody,Vec3& shiftInHand) {
    LARGE_INTEGER start{},end{},frequency{};
    const bool measure=log && privatePhysicalRoundSourceFrame();
    if(measure)QueryPerformanceCounter(&start);
    shiftInHand={};
    if(side>1 || epoch!=generation || !ticket || physicalHands[side].ticket!=ticket ||
       !rigidMatrix(handInBody) || !affineMatrix(woodInBody))return false;
    const Matrix woodInHand=multiply(inverseRigid(handInBody),woodInBody);
    const Matrix handInWood=inverseAffine(woodInHand);
    if(!affineMatrix(handInWood))return false;
    Matrix local[19];
    for(unsigned joint=0;joint<19;++joint){
        if(!fingerNodes[side][joint])return false;
        std::memcpy(&local[joint],static_cast<const char*>(fingerNodes[side][joint])+0x3c,sizeof(Matrix));
    }
    Vec3 points[2048];unsigned count=0;
    const unsigned fit=physicalHands[side].fit;
    if(!skinHandSurface(fit,local,points,count))return false;
    for(unsigned i=0;i<count;++i)points[i]=transform(handInWood,points[i]);
    float squaredScale=0;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){
        const float v=handInWood.m[4*r+c];squaredScale+=v*v;
    }
    // The Frobenius bound accounts for instance scale. A distant hand must not snap across a prop.
    auto gap=chair_surface::closest(fit,points,.04f*std::sqrt(squaredScale));
    if(!gap.found)return false;
    const Vec3 offset=chair_surface::minus(transform(woodInHand,gap.toward),transform(woodInHand,{}));
    const float distance=std::sqrt(chair_surface::inner(offset,offset));
    if(!finite(offset)||distance>.040f)return false;
    if(distance>.0005f)shiftInHand=chair_surface::plus({},offset,(distance-.0005f)/distance);
    if(measure){
        QueryPerformanceCounter(&end);QueryPerformanceFrequency(&frequency);
        log("Chair seat: side=%u gapMM=%.3f shiftMM=%.3f usec=%.1f",side,distance*1000.f,
            std::max(0.f,distance-.0005f)*1000.f,1e6*double(end.QuadPart-start.QuadPart)/double(frequency.QuadPart));
    }
    return true;
}
void suspendNativePhysicalHands() {
    if(!scriptLifecycle())return;
    for(unsigned side=0;side<2;++side){releasePhysical(side,__LINE__);physicalHands[side].rootSource.reset();}
}
// R88i P1 #9 (user decision 2026-11-28 "Freeze holds"; hold_freeze.h): during a headset input loss (session
// focus, head pose, frame not rendered, an inactive controller) a hand whose native hold the freeze kept keeps
// its body lease, owned press and hold (hidden and undriven; stepGameplayHolds freezes the hold until the
// input returns). Every other hand is retired exactly as suspendNativePhysicalHands does. Without an active
// freeze this IS suspendNativePhysicalHands.
// R88j: likewise the hand of a mechanism grip the freeze kept (door/lever/wheel/drawer/push/tear anchor, pump
// slide, plunger; script_bridge.h holdFreezeMechanismFrozen): its lease stays, hidden and undriven.
static bool inputGapRetainsHand(uint64_t epoch,unsigned side){
    return side<2&&!probe&&epoch&&epoch==generation&&holdFreezeActive(epoch)&&physicalHands[side].ticket&&
        (nativeHeldGripTicket(epoch,side)!=0||holdFreezeMechanismFrozen(epoch,side));
}
void suspendNativePhysicalHandsForInputGap() {
    const auto* state=scriptLifecycle();
    if(!state)return;
    for(unsigned side=0;side<2;++side){
        if(inputGapRetainsHand(state->epoch,side)){
            static unsigned reports=0;static uint64_t last[2]{};const auto now=GetTickCount64();
            if(log&&reports<24&&now-last[side]>=1000){++reports;last[side]=now;
                log("Held input gap: side=%u tool=%u hand and hold kept (headset input lost)",side,static_cast<unsigned>(physicalHands[side].tool));}
            continue;
        }
        releasePhysical(side,__LINE__);physicalHands[side].rootSource.reset();
    }
}
static int inventorySourceHandTool(unsigned side,int requested) {
    auto& pending=inventorySources[side];
    if(!pending.grant.token())return requested;
    if(!pending.grant.tick(GetTickCount64())||requested<0||
       (requested>0&&unsigned(requested)!=pending.grant.binding().tool)) {
        pending.grant.cancel();pending.body={};pending.worlds={};return requested;
    }
    // Before the actual source claim, keep the original Free hand, including
    // its ordinary contact input. A request alone cannot destroy that lease.
    return static_cast<int>(physicalHands[side].tool);
}
// R29 (1327 headset "hand ghosting"): while a replacement hand body is created
// and warmed (1-2+ renders at 108-120 Hz), the hand used to be hidden or drawn
// frozen at its previous root. The caller now draws it at this render's
// controller pose with the requested fingers instead (display only: no contacts,
// grip edges or actions are taken from a body that has not warmed).
// R30: a hand body that exists but has not completed its warm-up step (a gesture
// or tool replacement). Its contacts and free-at-pose test are not available yet.
static bool replacementWarming(uint64_t ticket){
    if(!ticket)return false;
    HandBodyState body;Matrix applied[19];bool warmed=false;
    return readNativeHandBody(ticket,body,applied,warmed)&&!warmed;
}
static bool presentationWarming[2]{};
static Matrix presentationWarmFingers[2][19];
static bool physicalPresentation(unsigned side,uint64_t epoch,float squeeze,float index,const float* liveCurls,
                                 const Vec3* trackedOmega,HandTool tool,Matrix& model,Matrix (&fingers)[19]) {
    auto& hand=physicalHands[side];
    presentationWarming[side]=false;
    // A passive Free-hand appearance owns no restoration across a different
    // authored tool, pending source or accepted held item. Retire values only;
    // that real owner retains its hand/body/input and existing cleanup path.
    if(tool!=HandTool::Free||inventorySources[side].grant.token()||nativeHeldGripTicket(epoch,side)){
        hand.cylinderPalm181=false;hand.cylinderPalmRestore181=false;
    }
    if(!nativePumpGripInput136(epoch,side,hand.ticket))hand.pumpRestorePose151=false;
    const bool pullTransition=hand.ticket&&!nativeHeldGripTicket(epoch,side)&&
        ((hand.tool==HandTool::Free&&contactDerivedHandTool(tool))||
         ((contactDerivedHandTool(hand.tool)||hand.tool==HandTool::RevolverRound||
           hand.tool==HandTool::ShotgunRound||
           (hand.tool==HandTool::Shotgun&&nativeForeEndGrip(epoch,1-side,physicalHands[1-side].ticket)))&&tool==HandTool::Free));
    // R35 (r35b tr-pumpflick): the display-only slide grip leaves the collision shape Free; when
    // it becomes the one-hand fore-end hold (a held grip) the requested pump tool is not a new
    // body shape (releasing here destroyed the hand and dropped the gun).
    const bool displayForeEnd=hand.tool==HandTool::Free&&tool==HandTool::ShotgunPump&&
        nativeDisplayForeEndHand353(hand.ticket)&&nativeForeEndGrip(epoch,side,hand.ticket);
    if(hand.tool!=tool&&!pullTransition&&!displayForeEnd){releasePhysical(side,__LINE__);hand.tool=tool;}
    const bool authored=tool!=HandTool::Free;
    const auto now=GetTickCount64();
    const bool report=now-physicalReportTick[side]>=5000;
    if(report)physicalReportTick[side]=now;
    if(report)log("Native physical presentation: side=%u epoch=%llu world=%p ready=%d ticket=%llu target=(%g,%g,%g)",side,static_cast<unsigned long long>(epoch),hand.world,nativeHandWorldReady(epoch,hand.world),static_cast<unsigned long long>(hand.ticket),model.m[3],model.m[7],model.m[11]);
    if(!nativeHandWorldReady(epoch,hand.world)){releasePhysical(side,__LINE__);return false;}
    if(!hand.ticket) {
        if(!authored) {
            if(!hand.gestures.initialize(squeeze,index))return false;
            float curls[5];hand.gestures.current().curls(curls);
            if(!freeHandPose(side,curls,fingers))return false;
        }
        InputIntervalScope143 trace318(epoch,InputInterval143::ClearHandCreation318,side);
        hand.ticket=createClearNativeHandBody(epoch,hand.fit,hand.world,fingers,model);
        // No contacts before the complete warm-up step; the caller draws it.
        if(hand.ticket){presentationWarming[side]=true;std::memcpy(presentationWarmFingers[side],fingers,sizeof(fingers));}
        return false;
    }
    HandBodyState body;Matrix applied[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,body,applied,warmed)){releasePhysical(side,__LINE__);return false;}
    if(!warmed) {
        // R29: not frozen at the previous root while the controller moves on.
        if(!hand.visualValid){
            presentationWarming[side]=true;
            std::memcpy(presentationWarmFingers[side],authored?fingers:applied,sizeof(fingers));
            return false;
        }
        std::memcpy(fingers,authored?fingers:hand.visualFingers,sizeof(fingers));presentUnwarmed[side]=true;return true;
    }
    hand.toolTransitionWarm=false;
    if(hand.staged){hand.gestures.commit(hand.stagedPose);hand.staged=false;}
    HandIdleInput request;request.tracked=true;request.target=model;
    if(trackedOmega&&finite(*trackedOmega)){request.trackedOmega=*trackedOmega;request.trackedOmegaValid=true;}
    // Idle detection observes live input, not the last accepted collider pose.
    // Otherwise a curled-finger request cannot wake a stationary parked hand,
    // and the asleep replacement gate can defer that request indefinitely.
    // Skeletal fingers can move independently of the controller squeeze action.
    // Preserve all five current inputs even while the coarse proxy is unchanged.
    for(unsigned f=0;f<5;++f)request.curl[f]=liveCurls[f];
    bool driven318=false;
    {InputIntervalScope143 trace318(epoch,InputInterval143::HandDrive318,side);
        driven318=driveNativeHandBody(hand.ticket,request,HandServoMode::Free)&&setNativeHandBodyContacts(hand.ticket,true);}
    if(!driven318) {
        // R87 (r87f60 on 1788): a refused drive on a HOLDING hand is a stale target, not a lost hand.
        // The hand is kept and drawn where it was; the hold waits in stepGameplayHolds (heldStep) and the
        // grip keeps being sampled, so letting go, the slide/support continuity rules and every authority
        // ending still apply. An empty hand or a genuine authority loss is retired as before.
        if(nativeHeldDriveRefusalKeepsHand(epoch,side,hand.ticket)){
            static unsigned reports=0;static uint64_t last[2]{};const auto refusedNow=GetTickCount64();
            if(log&&reports<48&&refusedNow-last[side]>=500){++reports;last[side]=refusedNow;
                log("Held hand drive refused: side=%u tool=%u hand kept (stale target; the hold waits)",side,static_cast<unsigned>(tool));}
            if(hand.visualValid){model=hand.visualRoot;std::memcpy(fingers,hand.visualFingers,sizeof(fingers));}
            else {model=body.pose;if(!authored)std::memcpy(fingers,applied,sizeof(fingers));}
            return true;
        }
        releasePhysical(side,__LINE__);return false;
    }
    hand.retained=false;
    if(nativeForeEndGrip(epoch,side,hand.ticket)){
        model=body.pose;std::memcpy(fingers,applied,sizeof(fingers));
        // R35: a hand that took the gun from the display-only slide grip keeps its free collision
        // shape; it is drawn with Henri's pump fingers (its hold is anchored on the slide grip).
        {Matrix authored[19];if(displayForeEnd&&toolHandPose(side,HandTool::ShotgunPump,authored))std::memcpy(fingers,authored,sizeof(fingers));}
        hand.visualRoot=model;std::memcpy(hand.visualFingers,fingers,sizeof(fingers));hand.visualValid=true;
        return true;
    }
    // Fore-end ownership can transfer without changing the logical tool enum.
    // Follow the captured physical release ticket even on that route.
    if(tool==HandTool::Free&&openReleasedPumpFingers(hand.ticket,hand.fit,fingers)){
        model=body.pose;std::memcpy(fingers,applied,sizeof(fingers));
        hand.visualRoot=model;std::memcpy(hand.visualFingers,fingers,sizeof(fingers));hand.visualValid=true;
        return true;
    }
    if(nativePumpGripInput136(epoch,side,hand.ticket)&&nativePumpDisplayGrip353()) {
        // R35 (user: the slide grip must "instantly teleport my hand to the
        // authored grip zone"): display-only. The physical hand keeps its free
        // shape on its controller (out of collision with this gun); the hand is
        // drawn with Henri's pump fingers, and the render pass draws it on the
        // slide (renderNativePumpPresentation). No shape sweep, no restoration.
        cancelNativeHandCandidate(epoch,side);
        if(tool!=HandTool::ShotgunPump)releaseNativePumpDisplayGrip353("presenter-tool-change");
        Matrix authored[19];
        model=body.pose;
        if(tool==HandTool::ShotgunPump&&toolHandPose(side,HandTool::ShotgunPump,authored))std::memcpy(fingers,authored,sizeof(fingers));
        else std::memcpy(fingers,applied,sizeof(fingers));
        // hand.tool stays as the collision shape is (Free): releasing the slide
        // needs no rebuild (Free -> ShotgunPump is a pull transition, no release).
        hand.visualRoot=model;std::memcpy(hand.visualFingers,fingers,sizeof(fingers));hand.visualValid=true;
        return true;
    }
    if(nativePumpGripInput136(epoch,side,hand.ticket)) {
        cancelNativeHandCandidate(epoch,side);
        if(tool==HandTool::Free){
            // Restore one canonical Free collision pose, then let the normal
            // six-step selector process any later curl. A competing press
            // cannot change the endpoint of a partly committed shape sweep.
            if(!hand.pumpRestorePose151){
                hand.pumpRestoreSqueeze151=.5f*HandGestureSelector::level(0,squeeze);
                hand.pumpRestoreIndex151=.5f*HandGestureSelector::level(0,index);
                HandGesture goal{HandGestureSelector::level(0,hand.pumpRestoreSqueeze151),HandGestureSelector::level(0,hand.pumpRestoreIndex151)};
                float curls[5];goal.curls(curls);
                if(!freeHandPose(side,curls,hand.pumpRestoreFingers151)){releasePhysical(side,__LINE__);return false;}
                hand.pumpRestorePose151=true;
            }
            std::memcpy(fingers,hand.pumpRestoreFingers151,sizeof(fingers));
        }
        const auto result=stageNativePumpPose136(hand.ticket,hand.fit,tool==HandTool::ShotgunPump,fingers);
        if(result==PumpPoseCommit136::Invalid){releasePhysical(side,__LINE__);return false;}
        if(result==PumpPoseCommit136::Partial||result==PumpPoseCommit136::Complete)hand.toolTransitionWarm=true;
        if(result==PumpPoseCommit136::Complete||result==PumpPoseCommit136::Ready) {
            hand.tool=tool;hand.staged=false;
            if(tool==HandTool::Free){
                hand.gestures.reset();hand.gestures.initialize(hand.pumpRestoreSqueeze151,hand.pumpRestoreIndex151);
                hand.gestures.current().curls(hand.visualCurls);
            }
        }
        // Show only the previously accepted warmed articulation. Requested
        // tool5 and an aligning mechanism lease are not an authored pose yet.
        model=body.pose;std::memcpy(fingers,applied,sizeof(fingers));
        hand.visualRoot=model;std::memcpy(hand.visualFingers,fingers,sizeof(fingers));hand.visualValid=true;
        return true;
    }
    auto& pending=inventorySources[side];
    if(pending.grant.token()) {
        // No free-hand curl replacement may retire the offered source hand.
        // The presenter passes its REAL ticket by reference to the existing
        // collision-tested transaction and owns every resulting warm-up step.
        cancelNativeHandCandidate(epoch,side);
        const auto token=pending.grant.token();
        const auto phaseBefore=pending.grant.phase();const auto handBefore=hand.ticket;
        const auto boundTool=static_cast<HandTool>(pending.grant.binding().tool);
        const auto result=pending.grant.phase()==InventoryPosePhase::Offered?
            InventoryPoseCommit::Waiting:stageNativeInventoryPose(pending.grant,token,hand.ticket,hand.fit);
        if(privatePhysicalRoundSourceFrame()) {
            static unsigned reports=0;
            if(reports++<40)log("Native production source presenter: phaseBefore=%u phaseAfter=%u result=%u handBefore=%llu handAfter=%llu",
                static_cast<unsigned>(phaseBefore),static_cast<unsigned>(pending.grant.phase()),static_cast<unsigned>(result),
                static_cast<unsigned long long>(handBefore),static_cast<unsigned long long>(hand.ticket));
        }
        if(result==InventoryPoseCommit::Invalid){releasePhysical(side,__LINE__);return false;}
        if(result==InventoryPoseCommit::Staged) {
            hand.tool=boundTool;hand.staged=false;hand.toolTransitionWarm=true;
        }
        model=body.pose;std::memcpy(fingers,applied,sizeof(fingers));
        hand.visualRoot=model;std::memcpy(hand.visualFingers,fingers,sizeof(fingers));hand.visualValid=true;
        return true;
    }
    if(pullTransition) {
        // Reuse the collision-tested replacement transaction at the current
        // physical root. Blocked candidates retain the applied shape/pose.
        const auto result=rebuildNativeHandPose(hand.ticket,hand.fit,fingers);
        if(result==HandPoseCommit::Lost){releasePhysical(side,__LINE__);return false;}
        if(result==HandPoseCommit::Staged) {
            hand.tool=tool;hand.staged=false;hand.toolTransitionWarm=true;
            if(tool==HandTool::Free){hand.gestures.reset();hand.gestures.initialize(squeeze,index);}
        } else if(result==HandPoseCommit::Restored)hand.toolTransitionWarm=true;
        // R12 #11 (lever grip shows free articulation on the first grab): the
        // collision shape of an authored mechanism grip waits for 8 contact-
        // free steps, and a hand closed on a lever is in contact. SOMA's
        // mechanism-owned hand shows the authored pose at once; do the same
        // for the DISPLAY while only the collision rebuild stays deferred.
        // Release back to Free keeps the accepted shape (no stale pose).
        const bool showRequested=result==HandPoseCommit::Deferred&&tool!=HandTool::Free&&contactDerivedHandTool(tool);
        model=body.pose;if(!showRequested)std::memcpy(fingers,applied,sizeof(fingers));
        hand.visualRoot=model;std::memcpy(hand.visualFingers,fingers,sizeof(fingers));hand.visualValid=true;
        return true;
    }
    if(authored) {
        const bool gun=tool==HandTool::Revolver||tool==HandTool::Shotgun;
        if(tool==HandTool::ShotgunRound)presentSupportedShell(epoch,side,hand.ticket);
        if(gun&&hand.indexTransitionWarm&&!nativeGunIndexPoseValidated(hand.ticket)) {
            if(!hand.visualValid)return false;
            model=hand.visualRoot;std::memcpy(fingers,hand.visualFingers,sizeof(fingers));return true;
        }
        if(gun) {
            bool accepted=false;
            // Internal accepted articulation is not an input grant. The new
            // body's presentation must warm before its native owner binds.
            if(!readAppliedGunIndex(hand,static_cast<unsigned>(tool)-1,accepted))return false;
            hand.indexTransitionWarm=false;
        }
        // This lease was built with the fixed authored articulation. Publish
        // the shape actually accepted by physics, never a free-hand proxy.
        cancelNativeHandCandidate(epoch,side);
        model=body.pose;std::memcpy(fingers,applied,sizeof(fingers));
        hand.visualRoot=model;std::memcpy(hand.visualFingers,fingers,sizeof(fingers));hand.visualValid=true;
        return true;
    }
    Matrix heldRoot;
    const auto held=readNativeHeldHandPresentation(epoch,side,hand.ticket,heldRoot);
    if(held==HeldHandPresentation::Invalid)return false;
    if(held==HeldHandPresentation::Attached) {
        // Keep driving the physical palm from tracking, while the held solver
        // owns the displayed fingers. Free-world queries must not overwrite it.
        model=body.pose;std::memcpy(fingers,hand.visualFingers,sizeof(fingers));return true;
    }
    // Passive authored Free-hand articulation. Keep ordinary native grabbing
    // and both hands' ownership paths intact; no new HandTool/action role.
    const bool palm181=squeeze<.28f&&index<.28f&&!hand.cylinderPalmRestore181&&
        nativeCylinderPalmRequested181(epoch,hand.ticket,hand.cylinderPalm181);
    if(palm181||hand.cylinderPalm181){
        Matrix goal181[19];float goalSqueeze181=0,goalIndex181=0;
        if(!palm181&&!hand.cylinderPalmRestore181){
            hand.cylinderPalmSqueeze181=.5f*HandGestureSelector::level(0,squeeze);
            hand.cylinderPalmIndex181=.5f*HandGestureSelector::level(0,index);
            HandGesture goal{HandGestureSelector::level(0,hand.cylinderPalmSqueeze181),HandGestureSelector::level(0,hand.cylinderPalmIndex181)};
            float curls[5];goal.curls(curls);
            if(!freeHandPose(side,curls,hand.cylinderPalmGoal181)){releasePhysical(side,__LINE__);return false;}
            hand.cylinderPalmRestore181=true;
        }
        if(hand.cylinderPalmRestore181){
            std::memcpy(goal181,hand.cylinderPalmGoal181,sizeof(goal181));
            goalSqueeze181=hand.cylinderPalmSqueeze181;goalIndex181=hand.cylinderPalmIndex181;
        }else if(!cylinderPushPose181(side,goal181)){releasePhysical(side,__LINE__);return false;}
        const bool same181=!std::memcmp(applied,goal181,sizeof(goal181));
        if(same181){
            const bool changed181=!hand.cylinderPalm181||hand.cylinderPalmRestore181;
            const bool restored181=hand.cylinderPalmRestore181;
            hand.cylinderPalm181=!restored181;hand.cylinderPalmRestore181=false;
            hand.gestures.reset();hand.gestures.initialize(goalSqueeze181,goalIndex181);hand.staged=false;
            hand.gestures.current().curls(hand.visualCurls);
            if(changed181&&privatePhysicalRoundSourceFrame()){
                static unsigned reports=0;if(reports++<24)log("Native cylinder palm accepted181: hand=%llu step=%llu restored=%d",
                    static_cast<unsigned long long>(hand.ticket),static_cast<unsigned long long>(nativeHandPhysicsStep(hand.ticket)),restored181);
            }
        }else{
            const auto result=rebuildNativeCylinderPalm181(hand.ticket,hand.fit,goal181);
            if(result==HandPoseCommit::Lost){releasePhysical(side,__LINE__);return false;}
            if(result==HandPoseCommit::Staged){hand.cylinderPalm181=true;hand.staged=false;hand.toolTransitionWarm=true;}
            else if(result==HandPoseCommit::Restored)hand.toolTransitionWarm=true;
        }
        model=body.pose;std::memcpy(fingers,applied,sizeof(fingers));
        hand.visualRoot=model;std::memcpy(hand.visualFingers,fingers,sizeof(fingers));hand.visualValid=true;
        return true;
    }
    float seed[5],input[5],safe[5];
    hand.gestures.current().curls(seed);
    if(hand.visualValid)std::copy(hand.visualCurls,hand.visualCurls+5,seed);
    std::copy(liveCurls,liveCurls+5,input);
    bool fingers318=false;
    {InputIntervalScope143 trace318(epoch,InputInterval143::FingerContacts318,side);
        unsigned clearFingers=0;
        if(readNativeHandFingers(hand.ticket,input,seed,safe,&clearFingers)){
            PerfScope poseCost(Perf::FingerPose);
            fingers318=freeHandPose(side,safe,hand.visualFingers,clearFingers,input);
        }}
    if(!fingers318) {
        releasePhysical(side,__LINE__);return false;
    }
    std::copy(safe,safe+5,hand.visualCurls);
    hand.visualRoot=body.pose;hand.visualValid=true;
    hand.gestures.observe(nativeHandPhysicsStep(hand.ticket),squeeze,index);
    HandGesture next;
    if(hand.gestures.request(next)) {
        float curls[5];next.curls(curls);Matrix candidate[19];
        if(!freeHandPose(side,curls,candidate)){releasePhysical(side,__LINE__);return false;}
        InputIntervalScope143 trace318(epoch,InputInterval143::FreeHandRebuild318,side);
        const auto result=rebuildNativeHandPose(hand.ticket,hand.fit,candidate);
        if(result==HandPoseCommit::Staged){hand.staged=true;hand.stagedPose=next;}
        else if(result==HandPoseCommit::Restored)hand.gestures.commit(hand.gestures.current());
        else if(result==HandPoseCommit::Lost){releasePhysical(side,__LINE__);return false;}
    } else cancelNativeHandCandidate(epoch,side);
    model=hand.visualRoot;std::memcpy(fingers,hand.visualFingers,sizeof(fingers));return true;
}
static bool retainedGunDisplayState(uint64_t epoch,unsigned kind,Matrix& root,bool* pressed,uint64_t* step) {
    if(!gunIndexInputDepth&&gunIndexProbeOwned(epoch,kind)) {
        if(physicalHands[1].ticket)return false;
        GunIndexInputScope scope;return retainedGunDisplayState(epoch,kind,root,pressed,step);
    }
    if(!nativePhysicalToolsEnabled()||epoch!=generation||kind>1)return false;
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return false;
    const auto& hand=physicalHands[side];
    if(!hand.retained||!hand.ticket||!hand.visualValid||static_cast<unsigned>(hand.tool)!=kind+1||!currentGunDisplayBinding(epoch,kind,hand)||
       !nativeHandWorldReady(epoch,hand.world)||!nativeHandBodyRetained(hand.ticket))return false;
    HandBodyState body;Matrix applied[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,body,applied,warmed)||!warmed||!rigidMatrix(body.pose))return false;
    if(pressed){
        Matrix expected[19];if(!gunIndexPoseForHand(kind,true,side,expected))return false;
        if(!std::memcmp(expected,applied,sizeof(applied)))*pressed=true;
        else {
            if(!gunIndexPoseForHand(kind,false,side,expected)||(std::memcmp(expected,applied,sizeof(applied))&&
               !intermediateShotgunIndex(kind,side,applied)))return false;
            *pressed=false;
        }
    }
    if(step)*step=nativeHandPhysicsStep(hand.ticket);
    root=body.pose;return true;
}
bool readNativeRetainedGunRoot(uint64_t epoch,unsigned kind,Matrix& root){return retainedGunDisplayState(epoch,kind,root,nullptr,nullptr);}
bool readNativeRetainedGunDisplay(uint64_t epoch,unsigned kind,Matrix& root,bool& pressed,uint64_t& step){
    pressed=false;step=0;return retainedGunDisplayState(epoch,kind,root,&pressed,&step);
}
bool readNativeGunDisplay(uint64_t epoch,unsigned kind,NativeGunDisplay& display) {
    display={};
    if(!gunIndexInputDepth&&gunIndexProbeOwned(epoch,kind)) {
        if(physicalHands[1].ticket)return false;
        GunIndexInputScope scope;return readNativeGunDisplay(epoch,kind,display);
    }
    if(!nativePhysicalToolsEnabled()||epoch!=generation||kind>1)return false;
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return false;
    const auto& hand=physicalHands[side];
    if(!hand.ticket||!hand.visualValid||static_cast<unsigned>(hand.tool)!=kind+1||!currentGunDisplayBinding(epoch,kind,hand)||!nativeHandWorldReady(epoch,hand.world)||
       (hand.retained&&!nativeHandBodyRetained(hand.ticket)))return false;
    HandBodyState body;Matrix local[19],expected[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,body,local,warmed))return false;
    display.pending=!warmed||(hand.indexTransitionWarm&&!nativeGunIndexPoseValidated(hand.ticket));
    display.root=display.pending?hand.visualRoot:body.pose;
    if(display.pending)std::memcpy(local,hand.visualFingers,sizeof(local));
    if(!rigidMatrix(display.root)||!gunIndexPoseForHand(kind,true,side,expected))return false;
    if(!std::memcmp(local,expected,sizeof(local)))display.pressed=true;
    else if(!gunIndexPoseForHand(kind,false,side,expected)||(std::memcmp(local,expected,sizeof(local))&&
        !intermediateShotgunIndex(kind,side,local)))return false;
    display.side=side;
    display.retained=hand.retained;display.positioned=gunDisplayPositioned(epoch,kind,hand);
    display.step=nativeHandPhysicsStep(hand.ticket);return true;
}
bool nativeGunLogicAligned(uint64_t epoch,unsigned kind){
    if(!gunIndexInputDepth&&gunIndexProbeOwned(epoch,kind)){
        if(physicalHands[1].ticket)return false;
        GunIndexInputScope scope;return nativeGunLogicAligned(epoch,kind);
    }
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return false;
    const auto& hand=physicalHands[side];
    return kind<2&&epoch==generation&&hand.ticket&&hand.gunLogicAligned&&
        static_cast<unsigned>(hand.tool)==kind+1&&currentGunDisplayBinding(epoch,kind,hand)&&gunDisplayPositioned(epoch,kind,hand);
}
bool acknowledgeNativeGunLogic(uint64_t epoch,unsigned kind,const EntityIdentity* item){
    if(!gunIndexInputDepth&&gunIndexProbeOwned(epoch,kind)){
        if(physicalHands[1].ticket)return false;
        GunIndexInputScope scope;return acknowledgeNativeGunLogic(epoch,kind,item);
    }
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return false;
    auto& hand=physicalHands[side];
    if(!item||kind>1||epoch!=generation||!hand.ticket||!hand.visualValid||
       static_cast<unsigned>(hand.tool)!=kind+1||!currentGunDisplayBinding(epoch,kind,hand)||
       (gunOwnerPolicyRequired(epoch,kind)&&hand.gunOwner!=*item)||!gunDisplayPositioned(epoch,kind,hand))return false;
    hand.gunLogicAligned=true;return true;
}
static bool retainPhysicalGunPresentation(uint64_t epoch,unsigned kind) {
    const unsigned side=physicalGunSide(epoch,kind);if(side>1)return false;
    auto& hand=physicalHands[side];
    if(kind>1||!hand.ticket||!hand.visualValid||static_cast<unsigned>(hand.tool)!=kind+1||!currentGunDisplayBinding(epoch,kind,hand)||
       nativeHeldGripTicket(epoch,side)||!nativeHandWorldReady(epoch,hand.world))return false;
    if(!hand.retained){bool pressed=false;if(!nativeGunIndexPoseValidated(hand.ticket)||!readNativeGunIndexState(epoch,kind,pressed))return false;}
    if(!retainNativeHandBody(hand.ticket))return false;
    HandBodyState body;Matrix applied[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,body,applied,warmed)||!warmed)return false;
    hand.retained=true;hand.visualRoot=body.pose;std::memcpy(hand.visualFingers,applied,sizeof(applied));return true;
}
#include "private_gun_index_input.inc"
static bool runPrivateGunProductionFrame(void* mesh,void* const* nodes);
int probeNativeGunDisplayPhysical(uint64_t epoch,unsigned kind){
    if(!gunIndexProbeOwned(epoch,kind)||!gunOwnerPolicyRequired(epoch,kind)||physicalHands[1].ticket)return -1;
    GunIndexInputScope scope;const auto& hand=physicalHands[1];
    if(!hand.ticket)return 0;
    HandBodyState body;Matrix fingers[19];bool warm=false;
    if(!nativeHandWorldReady(epoch,hand.world)||!readNativeHandBody(hand.ticket,body,fingers,warm))return -1;
    if(!currentGunDisplayBinding(epoch,kind,hand))return 3;
    return hand.retained?2:1;
}
#include "private_gun_hand_render.inc"
int probeNativeGunOriginalBody(uint64_t epoch,unsigned kind,const EntityIdentity* body,unsigned arms,unsigned hand){
    if(!gunRenderHandProbeEnabled()||!gunIndexProbeOwned(epoch,kind)||!body||body->isInvalid()||arms>512||hand>512)return -1;
    gunIndexInput.originalBody=*body;gunIndexInput.originalArms=arms;gunIndexInput.originalHand=hand;
    gunIndexInput.originalBodyValid=true;
    const int flags=readNativeGunVisibilityProbe(epoch,kind);
    static unsigned parityLogs=0;
    if(parityLogs++<2)log("Native original arms visibility parity: flags=%d scriptHidden=1",flags);
    if(flags<0||(flags&3)){++gunIndexInput.rendererErrors;return -1;}
    return 1;
}
int readNativeGunVisibilityProbe(uint64_t epoch,unsigned kind){
    if(!gunIndexProbeOwned(epoch,kind)||!gunIndexInput.originalBodyValid)return -1;
    auto* handMesh=resolveGunRenderHandMesh();if(!handMesh)return -1;
    auto* body=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(&gunIndexInput.originalBody);
    if(!body||gunHandValue<uint8_t>(body,0x610))return -1;
    auto* mesh=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::entity_mesh_accessor_thunk)(body);if(!mesh)return -1;
    // Native Mesh.SetVisible336730 iterates this vector and calls44cbf0;
    // that verified child setter stores visibility at child+0x38.
    const uintptr_t begin=gunHandValue<uintptr_t>(mesh,0x208),end=gunHandValue<uintptr_t>(mesh,0x210);
    if(!begin||end<begin||(end-begin)%sizeof(void*)||(end-begin)/sizeof(void*)>512)return -1;
    const auto count=(end-begin)/sizeof(void*);
    if(gunIndexInput.originalArms>=count||gunIndexInput.originalHand>=count)return -1;
    auto* arms=gunHandValue<void*>(reinterpret_cast<void*>(begin),gunIndexInput.originalArms*sizeof(void*));
    auto* fingers=gunHandValue<void*>(reinterpret_cast<void*>(begin),gunIndexInput.originalHand*sizeof(void*));
    if(!arms||!fingers)return -1;
    int flags=(gunHandValue<uint8_t>(arms,0x38)?1:0)|(gunHandValue<uint8_t>(fingers,0x38)?2:0)|
        (gunHandValue<uint8_t>(handMesh,0x148)?4:0);
    return flags;
}
int probeNativeFlareGrip(uint64_t epoch,void* world,const Matrix* pose,const EntityIdentity* source) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_FLARE_GRIP_PROBE",option,4)!=1||option[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||
       !pose||!source||!rigidMatrix(*pose)||!nativeHandWorldReady(epoch,world))return -1;
    struct Fixture {unsigned stage=0,ticks=0,replacements=0;uint64_t epoch=0;PullContact contact;PhysicalHand hand;};static Fixture fixture;
    if(fixture.stage==99)return 1;
    if(fixture.stage==98)return -1;
    const unsigned side=fixture.stage>=5&&fixture.stage<8?1u:0u;
    if(physicalHands[side].ticket)return -1; // Never borrow a renderer-owned hand.
    // This tests the actual physical presentation transaction without an XR
    // session or meshes. Restore discovery flags before returning to rendering.
    struct Scope {
        bool oldEnabled=enabled,oldPhysical=physicalDiagnostic;uint64_t oldGeneration=generation;
        unsigned side;PhysicalHand previous;PhysicalHand& owned;
        Scope(uint64_t epoch,unsigned which,PhysicalHand& saved):side(which),previous(physicalHands[which]),owned(saved){
            physicalHands[side]=owned;enabled=physicalDiagnostic=true;generation=epoch;
        }
        ~Scope(){owned=physicalHands[side];physicalHands[side]=previous;
            enabled=oldEnabled;physicalDiagnostic=oldPhysical;generation=oldGeneration;}
    } scope(epoch,side,fixture.hand);
    auto fail=[&](const char* reason){log("Native flare grip transition: passed=0 stage=%u reason=%s",fixture.stage,reason);
        releasePhysical(side,__LINE__);fixture.stage=98;return -1;};
    auto& hand=physicalHands[side];
    if(!fixture.epoch||((fixture.stage==5||fixture.stage==8)&&!hand.world)){
        if(hand.ticket||nativeHeldGripTicket(epoch,side))return fail("occupied");
        fixture.epoch=epoch;hand.world=world;hand.fit=side;hand.tool=HandTool::Free;
    }
    if(epoch!=fixture.epoch||++fixture.ticks>180)return fail("epoch-or-timeout");
    Matrix root=*pose;root.m[3]+=.001f*float(fixture.ticks);
    const HandTool requested=fixture.stage==1?HandTool::FlarePlug:
        fixture.stage==3?HandTool::BandageLid:fixture.stage==6?HandTool::LanternCord:
        fixture.stage==9?HandTool::ShotgunPump:HandTool::Free;
    Matrix fingers[19];float curls[5]{};
    if(!(requested==HandTool::Free?freeHandPose(side,curls,fingers):toolHandPose(side,requested,fingers)))return fail("profile");
    const uint64_t previousTicket=hand.ticket;
    HandBodyState previousBody;Matrix previousFingers[19];bool previousWarm=false;
    const bool previousValid=previousTicket&&readNativeHandBody(previousTicket,previousBody,previousFingers,previousWarm);
    const bool presented=physicalPresentation(side,epoch,0,0,curls,nullptr,requested,root,fingers);
    if(previousValid&&hand.ticket!=previousTicket) {
        HandBodyState replacement;Matrix replacementFingers[19];bool replacementWarm=false;
        if(readNativeHandBody(previousTicket,replacement,replacementFingers,replacementWarm)||
           !readNativeHandBody(hand.ticket,replacement,replacementFingers,replacementWarm)||
           replacementWarm)return fail("replacement-lifetime");
        for(unsigned k=0;k<16;++k)
            if(std::fabs(replacement.pose.m[k]-previousBody.pose.m[k])>.000001f)return fail("replacement-root");
        Matrix premature;
        if(requested!=HandTool::Free&&readNativeToolRoot(epoch,side,static_cast<unsigned>(requested),premature))
            return fail("premature-tool-root");
        ++fixture.replacements;
    }
    if(!presented)return 0;
    Matrix physical;
    if(!readNativePullRoot(epoch,side,physical))return fail("physical-root");
    const EntityIdentity owner{1,77,9};const auto now=GetTickCount64();
    const Vec3 local{.03f,.01f,-.02f};Vec3 contact;
    if(!fixture.contact.active()) {
        if(!fixture.contact.acquire(epoch,1,owner,now,physical,transform(physical,local)))return fail("anchor");
    }
    if(!fixture.contact.sample(epoch,1,owner,now,physical,contact))return fail("anchor-continuity");
    const Vec3 expected=transform(physical,local),delta=subtract(contact,expected);
    if(dot(delta,delta)>1e-10f)return fail("anchor-articulation");
    HandBodyState body;Matrix applied[19];bool warmed=false;
    if(!readNativeHandBody(hand.ticket,body,applied,warmed))return fail("body");
    if(hand.tool!=requested||!warmed)return 0;
    if(fixture.stage==0&&fixture.ticks<12)return 0;
    if(fixture.stage==0&&!probeNativeFlareContact(epoch,*source,physical))return fail("contact-lifetime");
    if(fixture.stage==1||fixture.stage==3||fixture.stage==6||fixture.stage==9) {
        Matrix authored[19];if(!toolHandPose(side,requested,authored))return fail("authored");
        for(unsigned j=0;j<19;++j)for(unsigned k=0;k<16;++k)
            if(std::fabs(applied[j].m[k]-authored[j].m[k])>.000001f)return fail("applied-articulation");
    }
    if(fixture.stage==6) {
        if(!probeScriptLanternGrip(epoch))return fail("lantern-ring-production-path");
        log("Native lantern ring grip: passed=1 physicalRoot=1 authoredFrame=1 stationaryNoCharge=1 releaseContinuous=1 regrab=1");
    }
    log("Native flare grip transition stage: stage=%u passed=1 ticket=%llu",fixture.stage,static_cast<unsigned long long>(hand.ticket));
    if(++fixture.stage==5) {
        if(fixture.replacements!=4)return fail("left-replacement-count");
        releasePhysical(side,__LINE__);hand=PhysicalHand{};fixture.contact.clear();
        log("Native health lid grip transition: passed=1 authored=1 anchor=1 retiredTickets=4 physicalRoot=1 freeRestored=1");
        return 0;
    }
    if(fixture.stage==8) {
        if(fixture.replacements!=6)return fail("right-replacement-count");
        releasePhysical(side,__LINE__);hand=PhysicalHand{};fixture.contact.clear();
        log("Native lantern cord grip transition: passed=1 authored=1 anchor=1 retiredTickets=2 physicalRoot=1 freeRestored=1");
        return 0;
    }
    if(fixture.stage<11)return 0;
    if(fixture.replacements!=8)return fail("replacement-count");
    releasePhysical(side,__LINE__);fixture.stage=99;
    log("Native shotgun pump grip transition: passed=1 authored=1 anchor=1 retiredTickets=2 physicalRoot=1 freeRestored=1");
    log("Native flare grip transition: passed=1 authored=1 anchor=1 freeRestored=1");return 1;
}
// Per-joint blend between the open free-hand pose and an authored pose, by
// the live curl of that joint's finger (nlerp of rotation, lerp of offset).
static void blendMechanismFingers(unsigned side,const float* curls,Matrix (&authored)[19]){
    if(side>1||!curls)return;
    const float open[5]{};Matrix relaxed[19];
    if(!freeHandPose(side,open,relaxed))return;
    auto quat=[](const Matrix& m,Quat& q){
        const float tr=m.m[0]+m.m[5]+m.m[10];
        if(tr>0){const float s=std::sqrt(tr+1.f)*2;q={(m.m[9]-m.m[6])/s,(m.m[2]-m.m[8])/s,(m.m[4]-m.m[1])/s,.25f*s};}
        else if(m.m[0]>m.m[5]&&m.m[0]>m.m[10]){const float s=std::sqrt(1+m.m[0]-m.m[5]-m.m[10])*2;q={.25f*s,(m.m[1]+m.m[4])/s,(m.m[2]+m.m[8])/s,(m.m[9]-m.m[6])/s};}
        else if(m.m[5]>m.m[10]){const float s=std::sqrt(1+m.m[5]-m.m[0]-m.m[10])*2;q={(m.m[1]+m.m[4])/s,.25f*s,(m.m[6]+m.m[9])/s,(m.m[2]-m.m[8])/s};}
        else{const float s=std::sqrt(1+m.m[10]-m.m[0]-m.m[5])*2;q={(m.m[2]+m.m[8])/s,(m.m[6]+m.m[9])/s,.25f*s,(m.m[4]-m.m[1])/s};}
    };
    Matrix blended[19];
    for(unsigned i=0;i<19;++i){
        float t=curls[handJointDefinitions[side][i].finger];
        if(!std::isfinite(t))return;
        t=std::clamp(t,0.f,1.f);
        Quat a,b;quat(relaxed[i],a);quat(authored[i],b);
        if(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0){b.x=-b.x;b.y=-b.y;b.z=-b.z;b.w=-b.w;}
        const Quat q{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t};
        const Vec3 p{relaxed[i].m[3]+(authored[i].m[3]-relaxed[i].m[3])*t,
                     relaxed[i].m[7]+(authored[i].m[7]-relaxed[i].m[7])*t,
                     relaxed[i].m[11]+(authored[i].m[11]-relaxed[i].m[11])*t};
        if(!poseMatrix(q,p,blended[i]))return;
    }
    for(unsigned i=0;i<19;++i)authored[i]=blended[i];
}
// R37 U3 row 8 (trigger_index.h): the drawn index of a gun grip or a trigger tool follows the
// trigger of THIS render. Display only; collision shape and fire gates unchanged.
static bool blendIndexJoints(unsigned side,const Matrix (&from)[19],const Matrix (&to)[19],float t,Matrix (&fingers)[19]){
    if(side>1||!std::isfinite(t))return false;t=std::clamp(t,0.f,1.f);
    auto quat=[](const Matrix& m,Quat& q){
        const float tr=m.m[0]+m.m[5]+m.m[10];
        if(tr>0){const float s=std::sqrt(tr+1.f)*2;q={(m.m[9]-m.m[6])/s,(m.m[2]-m.m[8])/s,(m.m[4]-m.m[1])/s,.25f*s};}
        else if(m.m[0]>m.m[5]&&m.m[0]>m.m[10]){const float s=std::sqrt(1+m.m[0]-m.m[5]-m.m[10])*2;q={.25f*s,(m.m[1]+m.m[4])/s,(m.m[2]+m.m[8])/s,(m.m[9]-m.m[6])/s};}
        else if(m.m[5]>m.m[10]){const float s=std::sqrt(1+m.m[5]-m.m[0]-m.m[10])*2;q={(m.m[1]+m.m[4])/s,.25f*s,(m.m[6]+m.m[9])/s,(m.m[2]-m.m[8])/s};}
        else{const float s=std::sqrt(1+m.m[10]-m.m[0]-m.m[5])*2;q={(m.m[2]+m.m[8])/s,(m.m[6]+m.m[9])/s,.25f*s,(m.m[4]-m.m[1])/s};}
    };
    Matrix out[19];std::memcpy(out,fingers,sizeof(out));
    for(unsigned i=0;i<19;++i){
        if(handJointDefinitions[side][i].finger!=1)continue;
        Quat a,b;quat(from[i],a);quat(to[i],b);
        if(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0){b.x=-b.x;b.y=-b.y;b.z=-b.z;b.w=-b.w;}
        const Quat q{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t};
        const Vec3 p{from[i].m[3]+(to[i].m[3]-from[i].m[3])*t,from[i].m[7]+(to[i].m[7]-from[i].m[7])*t,from[i].m[11]+(to[i].m[11]-from[i].m[11])*t};
        if(!poseMatrix(q,p,out[i]))return false;
    }
    std::memcpy(fingers,out,sizeof(out));return true;
}
// Read-only fixture probe of the same render (VR_IndexProbe*): what the index was drawn as,
// measured from the DRAWN finger bones (+0x7c node world matrices refreshed at publication)
// against the two authored endpoint poses (fit chain), independent of the blend above.
struct TriggerIndexDraw {uint64_t frame=0;unsigned kind=3;float expected=0,trigger=0;bool applied=false;Matrix from[19]{},to[19]{};};
static TriggerIndexDraw triggerIndexDraw[2];
struct IndexProbeSide {bool configured=false;unsigned eligible=0,applied=0,full=0,fullOk=0,rest=0,restOk=0,kind=3,tool=0;
    float errMax=0,drawnMax=-1,drawnMin=2,lastDrawn=0,lastExpected=0,overMax=0,beyondMax=-1000;};
static IndexProbeSide indexProbe[2];static uint64_t indexProbeEpoch=0;
static unsigned triggerIndexKind(uint64_t epoch,unsigned side,HandTool tool,uint64_t ticket){
    if(tool==HandTool::Revolver||tool==HandTool::Shotgun)return static_cast<unsigned>(tool)-1;
    if(nativeWeaponAligningDisplay(side)){const unsigned k=nativeOwnedWeaponFrameKind(epoch,side,ticket);if(k<2)return k;}
    if(triggerIndexTool(tool))return 2;
    return 3;
}
static void drawTriggerIndex(uint64_t epoch,unsigned side,HandTool tool,uint64_t ticket,const HandInput& input,uint64_t frame,Matrix (&fingers)[19]){
    if(side>1)return;
    auto& d=triggerIndexDraw[side];d.frame=frame;d.applied=false;
    d.kind=triggerIndexKind(epoch,side,tool,ticket);if(d.kind>2)return;
    d.trigger=input.triggerActive?input.trigger:0.f;
    if(d.kind<2){
        if(!gunIndexPoseForHand(d.kind,false,side,d.from)||!gunIndexPoseForHand(d.kind,true,side,d.to))return;
        d.expected=gunIndexDrawWeight(d.trigger);
    }else{
        const float open[5]{};
        if(!freeHandPose(side,open,d.from))return;std::memcpy(d.to,fingers,sizeof(d.to));
        d.expected=toolIndexDrawWeight(d.trigger,input.triggerTouchActive&&input.triggerTouch);
    }
    d.applied=blendIndexJoints(side,d.from,d.to,d.expected,fingers);
    static unsigned reports=0;
    if(log&&reports<8&&d.applied&&d.expected>=.99f){++reports;log("Trigger index drawn: side=%u kind=%u tool=%u trigger=%.2f",side,d.kind,unsigned(tool),d.trigger);}
}
static bool indexTipLocal(unsigned side,const Matrix (&fingers)[19],Vec3& tip){
    const auto& fit=metricHandFits[physicalHands[side].fit];Matrix joints[19];bool found=false;
    for(unsigned i=0;i<19;++i){const auto& link=fit.fingers[i];
        joints[i]=multiply(link.parent<0?fit.wrist:joints[link.parent],fingers[i]);
        if(handJointDefinitions[side][i].finger==1&&link.next<0){tip=transform(joints[i],link.tip);found=true;}}
    return found&&finite(tip);
}
static void measureIndexProbe(uint64_t epoch,unsigned side,const Matrix& drawnHand,uint64_t frame){
    if(side>1)return;
    if(indexProbeEpoch!=epoch){indexProbeEpoch=epoch;for(auto& p:indexProbe)p=IndexProbeSide{};}
    auto& p=indexProbe[side];const auto& d=triggerIndexDraw[side];
    if(!p.configured||d.frame!=frame||d.kind>2||!rigidMatrix(drawnHand))return;
    ++p.eligible;p.kind=d.kind;p.tool=static_cast<unsigned>(physicalHands[side].tool);
    if(!d.applied)return;
    Vec3 a,b,drawn{};bool bone=false;
    if(!indexTipLocal(side,d.from,a)||!indexTipLocal(side,d.to,b))return;
    const auto& fit=metricHandFits[physicalHands[side].fit];
    for(unsigned i=0;i<19;++i){const auto& link=fit.fingers[i];
        if(handJointDefinitions[side][i].finger!=1||link.next>=0||!fingerNodes[side][i])continue;
        Matrix world;std::memcpy(&world,static_cast<unsigned char*>(fingerNodes[side][i])+0x7c,sizeof(world));
        if(affineMatrix(world)){drawn=transform(inverseRigid(drawnHand),transform(world,link.tip));bone=finite(drawn);}}
    if(!bone)return;
    const Vec3 ab=subtract(b,a);const float span=dot(ab,ab);if(span<1e-8f)return;
    const float t=dot(subtract(drawn,a),ab)/span;
    // Off the endpoint line (a drawn tip beyond the authored pair would be a finger in the item).
    const Vec3 foot{a.x+ab.x*t,a.y+ab.y*t,a.z+ab.z*t};const Vec3 off=subtract(drawn,foot);
    if(!std::isfinite(t))return;
    ++p.applied;p.lastDrawn=t;p.lastExpected=d.expected;
    p.errMax=std::max(p.errMax,std::fabs(t-d.expected));p.drawnMax=std::max(p.drawnMax,t);p.drawnMin=std::min(p.drawnMin,t);
    p.overMax=std::max(p.overMax,std::sqrt(dot(off,off))*1000.f);
    // Never past the pressed / authored endpoint: the drawn tip no farther from the idle (open) tip\r
    // than the endpoint tip is (mm; <= 0 when inside the authored travel).
    {const Vec3 fromIdle=subtract(drawn,a);p.beyondMax=std::max(p.beyondMax,(std::sqrt(dot(fromIdle,fromIdle))-std::sqrt(span))*1000.f);}
    if(d.expected>=.99f){++p.full;p.fullOk+=t>=.9f?1u:0u;}
    if(d.expected<=.01f){++p.rest;p.restOk+=t<=.1f?1u:0u;}
}
bool resetNativeIndexProbe(uint64_t epoch,unsigned side){
    if(side>1||epoch!=generation)return false;
    if(indexProbeEpoch!=epoch){indexProbeEpoch=epoch;for(auto& p:indexProbe)p=IndexProbeSide{};}
    auto& p=indexProbe[side];
    if(log&&p.configured&&p.eligible){static unsigned reports=0;if(reports++<48)
        log("Index probe: side=%u kind=%u tool=%u eligible=%u applied=%u errMax=%.3f drawn=%.3f..%.3f full=%u/%u rest=%u/%u offLineMm=%.2f beyondMm=%.2f",
            side,p.kind,p.tool,p.eligible,p.applied,p.errMax,p.drawnMin,p.drawnMax,p.fullOk,p.full,p.restOk,p.rest,p.overMax,p.beyondMax);}
    p=IndexProbeSide{};p.configured=true;return true;
}
// Fields: 0 eligible renders (gun grip / trigger tool drawn), 1 measured renders with the
// trigger index applied, 2 max |drawn - expected| (0..1 along idle->pressed / open->authored),
// 3 drawn max, 4 drawn min, 5 renders expecting a full press, 6 of those drawn >= .9,
// 7 renders expecting rest, 8 of those drawn <= .1, 9 kind (0 revolver, 1 shotgun, 2 tool),
// 10 hand tool, 11 drawn tip's max distance off the endpoint line (mm), 12 last drawn, 13 last expected.
float readNativeIndexProbe(uint64_t epoch,unsigned side,unsigned field){
    if(side>1||epoch!=generation||indexProbeEpoch!=epoch)return -1.f;
    const auto& p=indexProbe[side];
    switch(field){
        case 0:return float(p.eligible);case 1:return float(p.applied);case 2:return p.errMax;case 3:return p.drawnMax;
        case 4:return p.drawnMin;case 5:return float(p.full);case 6:return float(p.fullOk);case 7:return float(p.rest);
        case 8:return float(p.restOk);case 9:return float(p.kind);case 10:return float(p.tool);case 11:return p.overMax;
        case 12:return p.lastDrawn;case 13:return p.lastExpected;case 14:return p.beyondMax;default:return -1.f;
    }
}
// User request 2026-11-13 (authored grips, src/mechanism_grip.h): a script
// publishes, each update while it lasts, the authored grip of the part this
// hand holds: a door/drawer/locker handle, lever, latch tab, ring pull or knob
// the hand is anchored on, or a held dog tag. The renderer then draws the hand
// in that authored pose ON the part. Visual only: the physical hand, anchor,
// mechanism drive, held body and native callbacks are untouched. The fingers
// still follow the live curl toward the authored endpoint (decision A-4).
// R37 U1 row 10 / L11 (user on 1421: the dog tag's authored grip "grabs air"; items jump
// 16-18 cm on reseat): an ITEM grip frame is published by the script from the item's
// physics pose at the update and was applied at render to the hand already moved by
// the held render shift. It is now also kept relative to the held body (`local`, from
// the body's Newton pose at publication) and recomposed every render on the body AS
// DRAWN (post-shift HPL matrix); the reseat uses the body's current Newton pose.
struct ScriptMechanismGrip {uint64_t epoch=0,stamp=0;int pose=-1;Matrix frame=identity();float lo=0,hi=0,roll=0;unsigned flags=0;
    Matrix local=identity();bool bodyRelative=false;};
static ScriptMechanismGrip scriptMechanismGrips[2];
// Bounded per pose (3 shown + 3 refused lines each), so an early mechanism in
// a session cannot use up the record for later ones.
static unsigned char mechanismGripShown[2][64]{},mechanismGripRefused[64]{};
struct CarriedThrowableGrip {
    uint64_t epoch=0,ticket=0;
    bool seated=false;
    Matrix itemLocal{},socket{};
    Matrix fingers[19]{};
};
static CarriedThrowableGrip carriedThrowable[2];
// R88 (user on 1817: a bottle carried by the left hand while the flare held the right slot never
// took Henri's grip): every carried item type in carriedGripRows (src/carried_item_grip.h) gets the
// authored grip; the grenade rows keep the R71 composition exactly.
bool setCarriedItemGrip(uint64_t epoch,unsigned side,uint64_t ticket,unsigned item,unsigned submeshCount,const Matrix* pickupLocal) {
    const CarriedGripRow* row=carriedGripRow(item);
    const char* reason=nullptr;
    CarriedThrowableGrip grip;
    if(side>=2||!ticket||!pickupLocal||!row)reason="arguments";
    else if(nativeHeldGripTicket(epoch,side)!=ticket)reason="ticket";
    else if(submeshCount!=row->submeshCount)reason="mesh";
    else if(!carriedItemSocketForHand(*row,side,grip.socket)||!toolHandPose(side,row->tool,grip.fingers))reason="pose";
    else if(!carriedItemLocal(*row,side,*pickupLocal,grip.socket,grip.itemLocal))reason="pickup-frame";
    static unsigned reports=0;
    if(log&&reports<24){++reports;log("Carried authored grip: side=%u item=%s submeshes=%u %s",side,row?row->type:"?",submeshCount,reason?reason:"published");}
    if(reason)return false;
    grip.epoch=epoch;grip.ticket=ticket;carriedThrowable[side]=grip;
    return true;
}
bool setCarriedThrowableGrip(uint64_t epoch,unsigned side,uint64_t ticket,bool gas,const Matrix* pickupLocal) {
    const auto row=static_cast<unsigned>(gas?CarriedGripItem::GasGrenade:CarriedGripItem::Grenade);
    return setCarriedItemGrip(epoch,side,ticket,row,carriedGripRows[row].submeshCount,pickupLocal);
}
static bool drawCarriedThrowableGrip(uint64_t epoch,unsigned side,const Matrix& heldRoot,Matrix& shown,Matrix (&fingers)[19]) {
    auto& grip=carriedThrowable[side];
    if(!grip.ticket)return false;
    if(grip.epoch!=epoch||nativeHeldGripTicket(epoch,side)!=grip.ticket){grip={};return false;}
    if(nativeHeldPassive(epoch,side))return false;
    Matrix body;
    if(!grip.seated){
        if(!rigidMatrix(heldRoot)||!readNativeHeldNewton(epoch,side,body))return false;
        Matrix correction=multiply(multiply(heldRoot,grip.socket),inverseRigid(multiply(body,grip.itemLocal)));
        if(!rigidifyNearRigid(correction)||!nativeReseatHeld(epoch,side,correction))return false;
        grip.seated=true;
    }
    if(!readNativeHeldDrawnItem(epoch,side,body))return false;
    shown=multiply(multiply(body,grip.itemLocal),inverseRigid(grip.socket));
    if(!rigidifyNearRigid(shown))return false;
    std::memcpy(fingers,grip.fingers,sizeof(fingers));
    return true;
}
bool setNativeMechanismGrip(uint64_t epoch,unsigned side,int pose,const Matrix& frame,float lo,float hi,float roll,unsigned flags) {
    if(side>1)return false;
    if(pose<0){scriptMechanismGrips[side]=ScriptMechanismGrip{};return true;}
    if(static_cast<unsigned>(pose)>=customHandPoseCount||!rigidMatrix(frame)||!std::isfinite(lo)||!std::isfinite(hi)||
       !std::isfinite(roll)||lo>hi||hi-lo>1.f||flags>2047)return false; // R88p: MechGripRim is 256 (arena wheels: 257); R88t: MechGripSignCoupled 512; R88u: MechGripViewChoice 1024
    scriptMechanismGrips[side]={epoch,GetTickCount64(),pose,frame,lo,hi,roll,flags};
    Matrix body;
    if((flags&MechGripItem)&&!anchorRendering&&readNativeHeldNewton(epoch,side,body)){
        Matrix local=multiply(inverseRigid(body),frame);
        if(rigidifyNearRigid(local)){scriptMechanismGrips[side].local=local;scriptMechanismGrips[side].bodyRelative=true;}
    }
    return true;
}
// The item grip frame for this render: on the held body as drawn (bodyRelative), else as published.
static Matrix mechanismGripFrame(uint64_t epoch,unsigned side,const ScriptMechanismGrip& g,bool physics){
    Matrix body;
    if(g.bodyRelative&&(physics?readNativeHeldNewton(epoch,side,body):readNativeHeldDrawnItem(epoch,side,body))){
        Matrix f=multiply(body,g.local);if(rigidifyNearRigid(f))return f;
    }
    return g.frame;
}
// The live curl drives each finger toward the authored endpoint: the thumb and
// the gripping fingers close with the grip; the index follows its own curl.
struct ItemGripProbe {unsigned renders=0,curlRenders=0;float maxDiff=0;};
static ItemGripProbe itemGripProbe[2];
bool readNativeItemGripProbe(uint64_t epoch,unsigned side,bool reset,unsigned* renders,unsigned* curlRenders,float* maxDiff){
    if(side>1||epoch!=generation||!renders||!curlRenders||!maxDiff)return false;
    auto& p=itemGripProbe[side];*renders=p.renders;*curlRenders=p.curlRenders;*maxDiff=p.maxDiff;
    if(reset)p=ItemGripProbe{};
    return true;
}
static bool readScriptMechanismGrip(uint64_t epoch,unsigned side,const HandInput& input,bool probe,const Matrix& tracked,
                                    const Matrix& heldRoot,Matrix& shown,Matrix (&fingers)[19]) {
    if(side>1)return false;
    auto& g=scriptMechanismGrips[side];const auto now=GetTickCount64();
    if(g.pose<0||g.epoch!=epoch||now<g.stamp||now-g.stamp>100)return false;
    const bool pressPose=g.pose==static_cast<int>(customPose_prison_switch_pinch)||
        g.pose==static_cast<int>(customPose_button_index_press)||g.pose==static_cast<int>(customPose_door_lock_curled_press);
    if(pressPose&&(!input.gripValid||!input.squeezeActive||input.squeeze<.45f))return false;
    // A handle grip needs this hand's live mechanism anchor, an item grip a held body.
    static unsigned char skipped[64]{};
    const bool noteSkip=log&&g.pose<64&&skipped[g.pose]<3;
    if(!(g.flags&MechGripFree)&&((g.flags&MechGripItem)?nativeHeldGripTicket(epoch,side)==0:scriptDoorHandWrapper(side)==0)){
        if(noteSkip){++skipped[g.pose];log("Authored grip skipped: side=%u pose=%d flags=%u reason=no-anchor",side,g.pose,g.flags);}
        return false;
    }
    // R37 U2 row 12 (user decision: the off-hand on a held item is a SOMA two-hand hold; 1421: the
    // second hand on the dog tag was drawn in the pinch 0.36 m from its controller): an item's
    // authored grip belongs to the hand that drives the item. The passive second hand keeps its
    // own contact pose on the item; when the driving hand lets go it becomes the driver and its
    // once-per-hold seat below performs the authored grip.
    if((g.flags&MechGripItem)&&nativeHeldPassive(epoch,side)){
        static unsigned passiveReports=0;static uint64_t passiveNoted[2]{};const auto passiveTicket=nativeHeldGripTicket(epoch,side);
        if(log&&passiveReports<16&&passiveNoted[side]!=passiveTicket){++passiveReports;passiveNoted[side]=passiveTicket;log("Authored grip on the driving hand only: side=%u pose=%d (passive second hand keeps its contact)",side,g.pose);}
        return false;
    }
    Matrix socket;Vec3 palm{};
    const bool palmKnown=readNativeHandPoint(epoch,side,-1,palm);
    // R28: a seated item (dog tag) is brought into the authored grip once per
    // hold; until the held drive has carried it over, the placement below
    // still shows the hand on it (or is refused beyond 25 cm).
    if((g.flags&MechGripSeat)&&(g.flags&MechGripItem)&&!probe){
        static uint64_t seated[2]{};
        const auto ticket=nativeHeldGripTicket(epoch,side);
        Matrix seatFingers[19],seatSocket,correction;
        // Both frames must be in Newton space. Reseating preserves the contact
        // hand used by the hold anchor. Using the already shifted display
        // hand here bakes that shift into the grip when tracking takes over.
        if(ticket&&seated[side]!=ticket&&customHandPose(static_cast<unsigned>(g.pose),side,seatFingers,seatSocket)){
            Matrix handle=mechanismGripFrame(epoch,side,g,true);
            unsigned seatFlags=g.flags;
            // R88u (user on 1906: "The dogtag still isn't rightside-up", video 13:47.6-13:48.8: right hand, front
            // "STAFFORD" rotated 180 deg). R88t fixed one variant pair per hand from a UV reading of text-up = plate
            // -Z; the dogtag DDS use DirectX V (down), so text-up is plate +Z on both faces, and which pair reads
            // upright depends on how the player holds the hand anyway. The variant is now chosen once per hold
            // from the player's view at the seat: the front (name) faces the eyes (1908: not the face seen at the grab),
            // and its text-up (+Z = X x Y) is turned toward the view's up. Each axis sign is fixed and passed as the only
            // variant; the per-render placement below then finds this seated variant as the closest one.
            // 1909 (dogtagupright: the left hand seated case-dependent variants, the right hand one): why a view
            // choice was or was not made, once per hold and side (bounded).
            unsigned viewWhy=0;float viewSx=0,viewSy=0;
            if(!(g.flags&MechGripViewChoice))viewWhy=1;else if(!renderHeadRender)viewWhy=2;else if(!rigidMatrix(handle))viewWhy=3;
            if(!viewWhy){
                Matrix grip=multiply(heldRoot,seatSocket);
                viewWhy=4;
                if(rigidifyNearRigid(grip)){
                    viewWhy=5;
                    const Vec3 eye=matrixOrigin(renderHeadWorld),up=matrixAxis(renderHeadWorld,1);
                    Vec3 plateToEye=subtract(eye,matrixOrigin(handle)),pinchToEye=subtract(eye,matrixOrigin(grip));
                    if(unit(plateToEye)&&unit(pinchToEye)){
                        const Vec3 hx=matrixAxis(handle,0),hy=matrixAxis(handle,1);
                        // 1908 r88u-1908 dogtagupright (case c, tag lying face down): keeping the face seen at the grab
                        // put the BACK toward the eyes and the native code was recorded at the grab, before any turn. The
                        // brief: the code is recorded "only when the player physically turns the tag so its back faces
                        // them". The seat now always presents the FRONT (+Y, the name) to the eyes, text-up (+Z) toward
                        // the view's up; turning the tag over then reads the code.
                        const float sy=dot(matrixAxis(grip,1),pinchToEye)>=0.f?1.f:-1.f;
                        // 1910 (left crate case: text upside-down in view at the grab, -0.54): "up" is judged as SEEN,
                        // both directions projected across the line of sight (looking down at a tag on a crate, the raw
                        // 3D comparison picked the flip that reads upside-down).
                        const Vec3 gz=matrixAxis(grip,2);
                        const Vec3 gzSeen=subtract(gz,scaled(pinchToEye,dot(gz,pinchToEye)));
                        const Vec3 upSeen=subtract(up,scaled(pinchToEye,dot(up,pinchToEye)));
                        const float sx=(dot(gzSeen,upSeen)>=0.f?1.f:-1.f)*sy;   // seated +Z = sx*sy*grip Z
                        const Vec3 x=scaled(hx,sx),y=scaled(hy,sy);
                        handle=matrixFromAxes(x,y,cross(x,y),matrixOrigin(handle));
                        seatFlags&=~unsigned(MechGripXSignFree|MechGripYSignFree|MechGripSignCoupled);
                        viewWhy=0;viewSx=sx;viewSy=sy;
                    }
                }
            }
            {
                static unsigned viewReports=0;static uint64_t viewNoted[2]{};
                if(log&&viewReports<32&&viewNoted[side]!=ticket&&(g.flags&MechGripViewChoice)){
                    ++viewReports;viewNoted[side]=ticket;
                    log("Item view choice: side=%u pose=%d made=%d why=%u sx=%.0f sy=%.0f",side,g.pose,int(viewWhy==0),viewWhy,viewSx,viewSy);
                }
            }
            if(itemSeatCorrection(handle,heldRoot,seatSocket,seatFlags,correction)&&nativeReseatHeld(epoch,side,correction))
                seated[side]=ticket;
        }
        // R88u (dog tag hand lerp): while the seat waits for a pinch pose clear of static geometry (nativeReseatHeld),
        // the tag stays in its grab relation and this hand is drawn as tracked, not in a pinch on the unseated tag.
        if(ticket&&seated[side]!=ticket)return false;
    }
    // R37 U1: an item grip is placed on the item as drawn this render.
    const Matrix gripFrame=mechanismGripFrame(epoch,side,g,false);
    if(!customHandPose(static_cast<unsigned>(g.pose),side,fingers,socket)||
       !placeMechanismGrip(gripFrame,tracked,socket,g.lo,g.hi,g.roll,g.flags,shown,palmKnown?&palm:nullptr)){
        if(noteSkip){++skipped[g.pose];log("Authored grip skipped: side=%u pose=%d flags=%u reason=placement",side,g.pose,g.flags);}
        return false;
    }
    const Vec3 d{shown.m[3]-tracked.m[3],shown.m[7]-tracked.m[7],shown.m[11]-tracked.m[11]};
    // 1911 (dogtagupright 120 Hz, intermittent: the drawn hand popped 8 cm for 3 frames right after a delayed seat on a
    // crate): the item grip's placement for the first 40 renders of each seated hold, bounded (troubleshooting).
    if((g.flags&MechGripSeat)&&(g.flags&MechGripItem)&&log){
        static uint64_t traceTicket[2]{};static unsigned traceCount[2]{},traceHolds=0;static Vec3 lastGrip[2]{};
        const auto ticket=nativeHeldGripTicket(epoch,side);
        if(ticket&&traceTicket[side]!=ticket&&traceHolds<24){traceTicket[side]=ticket;traceCount[side]=0;++traceHolds;lastGrip[side]=matrixOrigin(gripFrame);}
        if(ticket&&traceTicket[side]==ticket&&traceCount[side]<40){
            ++traceCount[side];const Vec3 gm=subtract(matrixOrigin(gripFrame),lastGrip[side]);lastGrip[side]=matrixOrigin(gripFrame);
            log("Item grip trace: side=%u n=%u shownToTrackedMm=%.1f itemStepMm=%.1f shown=(%.3f,%.3f,%.3f) tracked=(%.3f,%.3f,%.3f)",side,traceCount[side],
                1000.f*std::sqrt(dot(d,d)),1000.f*std::sqrt(dot(gm,gm)),shown.m[3],shown.m[7],shown.m[11],tracked.m[3],tracked.m[7],tracked.m[11]);
        }
    }
    // R29 (user: "If there's a distance threshold for how close my hands need
    // to be for the authored hand grip to work when gripping something, I don't
    // want that"): the 0.25 m refusal is removed. A large shift is only logged.
    if(dot(d,d)>.25f*.25f&&log&&g.pose<64&&mechanismGripRefused[g.pose]<3){++mechanismGripRefused[g.pose];
        log("Authored grip far: side=%u pose=%d shift=%.3f m (shown)",side,g.pose,std::sqrt(dot(d,d)));}
    float blend[5]{1,1,1,1,1};
    // A held, seated item has already been aligned to its authored contact.
    // Analog squeeze still controls release, but it must not open the pinch
    // while the seat and the grip ticket are both live.
    const bool seatedItem=(g.flags&(MechGripItem|MechGripSeat))==(MechGripItem|MechGripSeat);
    if(!probe&&!seatedItem&&!pressPose){
        const float grip=std::clamp(input.squeezeActive?input.anatomicalGrip():1.f,0.f,1.f);
        for(unsigned f=0;f<5;++f)blend[f]=grip;
        // R29 (1327 dog tag: "air grab", screenshot with a pointing index): a
        // HELD ITEM's authored grip is closed by the grip; a finger's own curl can
        // only close it further, never open it (with finger tracking the index
        // followed its own curl and stood straight off the pinch).
        // R30 (user 2026-11-14: "When gripping something, like doors, levers,
        // switches, props ... my index finger doesn't articulate, and I'd have to
        // hold both grip and trigger ... This happens even with the authored hand
        // poses"): the same rule for EVERY authored grip (doors, levers, switches,
        // items): the grip closes all five fingers; a finger's own curl or the
        // trigger only closes it further. (Before, a door/lever index followed only
        // its own curl or the trigger and stayed straight under a plain grip.)
        if(input.fingerCurlValid)for(unsigned f=0;f<5;++f)blend[f]=std::max(grip,std::clamp(input.correctedFingerCurl[f],0.f,1.f));
        else if(input.triggerActive)blend[1]=std::max(grip,std::max(std::clamp(input.anatomicalTrigger(),0.f,1.f),input.triggerTouch?.6f:0.f));
    }
    Matrix open[19];std::memcpy(open,fingers,sizeof(open));
    blendMechanismFingers(side,blend,fingers);
    // R30 probe (read-only; dog tag "air grab" with a pointing index; doors/levers
    // with a straight index): an authored grip as drawn against the same grip fully
    // closed, per render (with the grip fully held the two must agree).
    {
        Matrix closed[19];std::memcpy(closed,open,sizeof(closed));const float full[5]{1,1,1,1,1};
        blendMechanismFingers(side,full,closed);
        float diff=0;for(unsigned j=0;j<19;++j)for(unsigned k=0;k<12;++k)diff=std::max(diff,std::fabs(fingers[j].m[k]-closed[j].m[k]));
        auto& p=itemGripProbe[side];++p.renders;p.maxDiff=std::max(p.maxDiff,diff);if(input.fingerCurlValid)++p.curlRenders;
    }
    if(log&&g.pose<64&&mechanismGripShown[side][g.pose]<3){++mechanismGripShown[side][g.pose];
        log("Authored grip shown: side=%u pose=%d flags=%u shift=%.3f m",side,g.pose,g.flags,std::sqrt(dot(d,d)));}
    return true;
}

static bool applyRevolverSupportPreview(uint64_t epoch,unsigned side,const Matrix& tracked,
                                        Matrix& drawn,Matrix (&fingers)[19],bool& fullProximity) {
    auto& probe=presentProbe[side];
    const bool trace=probe.armed&&probe.epoch==epoch&&probe.renders<58;
    EntityIdentity revolver;
    const auto ticket=physicalHands[side].ticket;
    const bool accepted=nativeAcceptedRevolverSupport(epoch,side,ticket,revolver);
    if(!accepted&&(nativeHeldGripTicket(epoch,side)||!scriptRevolverSupportReady(epoch,side,revolver))){
        if(trace)log("Private revolver support preview: render=%u stage=permission",probe.renders);
        return false;
    }
    const unsigned primary=1-side;
    if(!nativeWeaponGripPresented(epoch,primary,physicalHands[primary].ticket,revolver,0)){
        if(trace)log("Private revolver support preview: render=%u stage=primary",probe.renders);
        return false;
    }
    Matrix item;
    if(!readNativeHeldDrawnItem(epoch,primary,item))return false;
    Matrix handToItem,authored[19];
    if(!authoredSupportPoseForHand180(0,0,side,handToItem,authored))return false;
    Matrix support=multiply(item,inverseRigid(handToItem));
    if(!rigidifyNearRigid(support))return false;
    const Vec3 gap=subtract(matrixOrigin(support),matrixOrigin(tracked));
    const float radius=gripTune(GripTune::RevolverSupportZone);
    const float distance=std::sqrt(dot(gap,gap));
    struct VisibleSupport {uint64_t epoch=0,hand=0,primaryHand=0,render=0;EntityIdentity owner{};Matrix pose{};Vec3 primaryLocalGrip{};};
    static VisibleSupport last[2];
    auto& prior=last[side];
    const auto primaryTicket=physicalHands[primary].ticket;
    const bool continuous=!accepted&&prior.epoch==epoch&&prior.hand==ticket&&
        prior.primaryHand==primaryTicket&&prior.owner==revolver&&prior.render+1==anchorRenders;
    float admissionGap=distance;
    const bool primaryTracked=renderControllerFrame[primary]==anchorRenders;
    if(continuous&&primaryTracked){
        // A blocked gun can stop even as both real controllers move together.
        // Preserve a previously wrapped hand while their relative grip holds.
        // The visible hand still goes through the world-clearance test below.
        const Vec3 expected=transform(renderController[primary],prior.primaryLocalGrip);
        const Vec3 relativeGap=subtract(matrixOrigin(tracked),expected);
        admissionGap=std::min(distance,std::sqrt(dot(relativeGap,relativeGap)));
    }
    const float weight=accepted?1.f:revolverSupportPoseWeight(admissionGap,radius,continuous);
    if(weight<=0){
        if(trace)log("Private revolver support preview: render=%u stage=zone gap=%.4f radius=%.4f",
                     probe.renders,distance,radius);
        return false;
    }
    // The blend is between two poses from this render. An intermittent
    // contact can change the free-hand render route underneath the preview,
    // but cannot change either endpoint of an otherwise safe support pose.
    const Matrix posed=blendRigid(tracked,support,weight);
    Matrix blended[19];
    // Once fully supported, the hand moves from last render's visible pose.
    // Re-sweeping the unused free-hand pose cost a 13 cm sweep each render
    // while sprinting. A discontinuity or tracking/owner change starts afresh.
    const Matrix& start=continuous?prior.pose:drawn;
    // The collision sweep enforces the 25 cm limit from its actual start.
    // Testing the unused free wrist as well rejected a 3 cm support grip
    // when sprinting displaced that free wrist by 26 cm.
    const bool clear=rigidMatrix(posed)&&(accepted||
        nativeHandFreeAtPose(epoch,side,ticket,start,posed,false,&revolver));
    if(trace){
        const Vec3 offset=subtract(matrixOrigin(posed),matrixOrigin(drawn));
        const Vec3 turn=worldRotationVector(drawn,posed);
        log("Private revolver support preview: render=%u stage=sweep gap=%.4f radius=%.4f travel=%.4f weight=%.3f clear=%d reason=%d turnDeg=%.2f",
            probe.renders,distance,radius,std::sqrt(dot(offset,offset)),weight,clear,nativeHandFreeReason[side],
            std::sqrt(dot(turn,turn))*57.29578f);
    }
    if(!clear||
       !blendHandPoses(fingers,authored,weight,blended))return false;
    drawn=posed;
    std::memcpy(fingers,blended,sizeof(fingers));
    fullProximity=!accepted&&weight>=.99f;
    if((fullProximity||continuous)&&primaryTracked){
        const Vec3 grip=continuous?prior.primaryLocalGrip:
            transform(inverseRigid(renderController[primary]),matrixOrigin(support));
        prior={epoch,ticket,primaryTicket,anchorRenders,revolver,posed,grip};
    }
    return true;
}
bool nativeHandToolActive(unsigned side){return side<2&&physicalHands[side].tool!=HandTool::Free;}
unsigned nativeHandToolKind(unsigned side){return side<2?static_cast<unsigned>(physicalHands[side].tool):0;}
void hideNativeHands() {
    auto state=scriptLifecycle();
    if(!state||state->epoch!=generation)return;
    for(auto mesh:meshes)visible(mesh,false);
    visible(itemProbeMesh,false);
}
// R37 U0 fixture probe (read-only; TEST HARNESS): what the player sees on EVERY
// render, per side, against references a presenter cannot move:
//  - the controller pose this render was given (renderController: the grip pose
//    x the authored controller-hand reference, before any physical, anchor,
//    held or latch correction);
//  - the drawn hand (the root and fingers just published to the mesh);
//  - the drawn item (the hand's latched script display, else its physically
//    held body as drawn), at a script-chosen item-local point;
//  - the physical hand body (how far the servo trails this render's controller).
// The hand reference point (0 hand root, 1 thumb-index pinch, 2 palm) is
// expressed with the DRAWN fingers both on the drawn root and on the controller
// pose, so "drawn item within N mm of the drawn pinch / of the controller-derived
// pinch on every render" can be asserted, plus the render cadence that produced
// it (renders sharing an update, controller travel between two renders of one
// update). Values are min/max/mean accumulators between resets.
struct RenderTraceSide {
    bool configured=false;Vec3 itemLocal{};unsigned reference=0;bool drawnSubmesh=false;EntityIdentity mesh{};
    unsigned renders=0,measured=0,repeat=0,updates=0,unmeasured=0,carried=0,heldRoute=0,over=0,lagOver=0,lagRenders=0;
    uint64_t lastStep=0,lastCtlStep=0;int64_t lastTime=0;bool haveStep=false,haveCtl=false,measuredNow=false;Vec3 lastCtl{};
    float itemDrawnMax=0,itemDrawnSum=0,itemCtlMax=0,handCtlMax=0,lagMax=0,lagSum=0,ctlIntraMax=0,speedMax=0,lo[3]{},hi[3]{};
    float intraSpeedMax=0;
    float handLo[3]{},handHi[3]{};   // R37 U1: the item point in the DRAWN hand's frame (field 18)
    unsigned diagnostics=0;          // debug pass 1: pinch reference logs since the configure
    int peakHandReason=-1;
    Vec3 refInItem{};                // debug pass 1: the drawn hand reference in the drawn item's frame (fields 19-21, mm)
};
static RenderTraceSide renderTrace[2];static uint64_t renderTraceEpoch=0;
static Matrix renderPhysical[2]{};static uint64_t renderPhysicalFrame[2]{};
static void resetRenderTrace(unsigned side){
    auto& t=renderTrace[side];const bool configured=t.configured;const Vec3 local=t.itemLocal;const unsigned reference=t.reference;
    const bool drawnSubmesh=t.drawnSubmesh;const EntityIdentity mesh=t.mesh;
    t=RenderTraceSide{};t.configured=configured;t.itemLocal=local;t.reference=reference;
    t.drawnSubmesh=drawnSubmesh;t.mesh=mesh;
    for(unsigned i=0;i<3;++i){t.lo[i]=t.handLo[i]=1e9f;t.hi[i]=t.handHi[i]=-1e9f;}
}
static void renderTraceEpochCheck(uint64_t epoch){
    if(renderTraceEpoch==epoch)return;
    renderTraceEpoch=epoch;for(auto& t:renderTrace)t=RenderTraceSide{};
}
// The hand reference point in hand MODEL space from the drawn fingers (the
// readNativeDrawnHandPoint chain).
static bool renderTraceHandLocal(unsigned side,const Matrix (&fingers)[19],unsigned reference,Vec3& local){
    local={};if(side>1||reference>2)return false;if(reference==0)return true;
    const auto& fit=metricHandFits[physicalHands[side].fit];
    if(reference==2){for(const auto& palm:fit.palms){local.x+=palm.matrix.m[3]*.2f;local.y+=palm.matrix.m[7]*.2f;local.z+=palm.matrix.m[11]*.2f;}return finite(local);}
    Matrix joints[19];Vec3 tip[2]{};bool found[2]{};
    for(unsigned i=0;i<19;++i){
        const auto& link=fit.fingers[i];
        joints[i]=multiply(link.parent<0?fit.wrist:joints[link.parent],fingers[i]);
        const unsigned finger=handJointDefinitions[side][i].finger;
        if(finger<2&&link.next<0){tip[finger]=transform(joints[i],link.tip);found[finger]=true;}
    }
    if(!found[0]||!found[1])return false;
    local={(tip[0].x+tip[1].x)*.5f,(tip[0].y+tip[1].y)*.5f,(tip[0].z+tip[1].z)*.5f};return finite(local);
}
// One-shot private render captures, consumed immediately after mesh publication.
struct ChairCapture {uint64_t epoch=0;unsigned phase=0;EntityIdentity mesh{};};
static ChairCapture chairCapture[2];
static ChairCapture lastChairCapture;
bool requestPrivateChairCapture(uint64_t epoch,unsigned phase,const EntityIdentity* mesh){
    if(!privatePhysicalRoundSourceFrame() || !mesh || epoch!=generation || !phase || (phase>4 && phase!=7))return false;
    for(auto& request:chairCapture)request={epoch,phase,*mesh};
    lastChairCapture={epoch,phase,*mesh};
    return true;
}
static void captureChairRender(uint64_t epoch,unsigned side,void* hand){
    const auto request=chairCapture[side];chairCapture[side]={};
    if(!log || request.epoch!=epoch)return;
    void* chair=resolveMeshEntity(request.mesh);
    if(!chair || !hand)return;
    auto record=[&](const char* kind,unsigned index,const Matrix& m){
        log("Chair surface capture: phase=%u side=%u type=%s index=%u m=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g",
            request.phase,side,kind,index,m.m[0],m.m[1],m.m[2],m.m[3],m.m[4],m.m[5],m.m[6],m.m[7],m.m[8],m.m[9],m.m[10],m.m[11]);
    };
    for(unsigned i=0;i<14;++i){
        unsigned count=0;const auto* sub=submeshEntity3D(chair,i,count);
        if(!sub||count!=14)return;
        Matrix m;std::memcpy(&m,sub+0x88,sizeof(m));record("wood",i,m);
    }
    const char* extras[2][5]={{"j_L_Arm_5","j_L_Arm_6","j_L_Wrist","j_L_Wrist_Spur_Dwn","j_L_Wrist_Spur_Up"},
                               {"j_R_Arm_5","j_R_Arm_6","j_R_Wrist","j_R_Wrist_Spur_Dwn","j_R_Wrist_Spur_Up"}};
    for(unsigned i=0;i<24;++i){
        const char* name=i<19?handJointDefinitions[side][i].name:extras[side][i-19];
        Matrix m;if(readNativeMeshBoneWorld(hand,name,m))record(name,i,m);
    }
}
static void measureRenderTrace(unsigned side,const Matrix& drawnHand,const Matrix (&fingers)[19],uint64_t epoch,uint64_t frame){
    if(side>1)return;renderTraceEpochCheck(epoch);auto& t=renderTrace[side];
    if(!t.configured||renderControllerFrame[side]!=frame||!rigidMatrix(renderController[side])||!rigidMatrix(drawnHand))return;
    Matrix item;bool haveItem=false,carriedRoute=false;
    const auto& p=carriedProbe[side];
    // R37 U1: only a display the latch moved THIS render (a stale carried id from an earlier
    // item must not stand in for a physically held one).
    bool latchedNow=false,freshFuelDisplay=false;
    const bool fuel=parentedToolDisplay(physicalHands[side].tool);   // R88i: the torch's parented display too
    for(unsigned i=0;i<displayLatchCount;++i){
        const auto& latch=displayLatches[i];
        if(latch.epoch!=epoch||!(latch.id==p.id))continue;
        latchedNow|=latch.applied==anchorRenders;
        freshFuelDisplay|=fuel&&latch.registered+2>=anchorRenders;
    }
    if(p.epoch==epoch&&!p.id.isInvalid()&&(latchedNow||freshFuelDisplay)){
        void* mesh=resolveMeshEntity(p.id);
        if(mesh&&fuel){
            // The skinned canister's body is drawn from this bone, not the
            // display entity matrix. Observe it even if placement was refused.
            // R88i: the torch (torch_lit_hand.ent) is drawn from its own root bone, j_torch.
            haveItem=readNativeMeshBoneWorld(mesh,physicalHands[side].tool==HandTool::Torch?"j_torch":"j_fuel_cannister",item)&&
                affineMatrix(item);
            static unsigned fuelReports=0;
            if(log&&fuelReports<12&&t.measured<2){
                ++fuelReports;
                log("Fuel cadence display: side=%u bone=%d latched=%d parentF8=%d parent110=%d toolFrame=%d",
                    side,int(haveItem),int(latchedNow),int(bool(*reinterpret_cast<void**>(static_cast<unsigned char*>(mesh)+0xf8))),
                    int(bool(*reinterpret_cast<void**>(static_cast<unsigned char*>(mesh)+0x110))),int(toolLatchFrame[side]==anchorRenders));
            }
        }else if(latchedNow&&latchableMesh(mesh)){
            haveItem=drawnDisplayMatrix(mesh,item);
        }
        carriedRoute=haveItem;
    }
    if(t.drawnSubmesh){
        // LP3 is the first stock dog-tag submesh. The renderable's world
        // matrix getter reads Entity3D +0x88 on the audited Steam executable.
        void* mesh=resolveMeshEntity(t.mesh);
        unsigned count=0;
        const auto* part=submeshEntity3D(mesh,0,count);
        if(!part)return;
        std::memcpy(&item,part+0x88,sizeof(item));
        haveItem=affineMatrix(item);
        carriedRoute=false;
    }else if(!haveItem)haveItem=readNativeHeldDrawnItem(epoch,side,item)&&affineMatrix(item);
    Vec3 local;
    if(!haveItem||!renderTraceHandLocal(side,fingers,t.reference,local))return;
    // R37 debug pass 1 (r37a: the key bow measured 32776 mm from the "drawn pinch", constant,
    // while rigid on the controller): the pinch reference is now read from the DRAWN BONES (the
    // finger nodes' world matrices the engine just refreshed at publication, +0x7c, as the gun
    // hand render probe verifies) with each fingertip's offset, i.e. what the player sees, not
    // the fit chain. The chain value is logged beside it (first renders after a configure).
    if(t.reference==1){
        const auto& fit=metricHandFits[physicalHands[side].fit];Vec3 tip[2]{};bool found[2]{};
        for(unsigned i=0;i<19;++i){
            const auto& link=fit.fingers[i];const unsigned finger=handJointDefinitions[side][i].finger;
            if(finger>=2||link.next>=0||!fingerNodes[side][i])continue;
            Matrix world;std::memcpy(&world,static_cast<unsigned char*>(fingerNodes[side][i])+0x7c,sizeof(world));
            if(affineMatrix(world)){tip[finger]=transform(world,link.tip);found[finger]=true;}
        }
        const Vec3 pinch{(tip[0].x+tip[1].x)*.5f,(tip[0].y+tip[1].y)*.5f,(tip[0].z+tip[1].z)*.5f};
        const Vec3 boneLocal=transform(inverseRigid(drawnHand),pinch);
        static unsigned pinchLogs=0;
        if(log&&t.diagnostics<3&&pinchLogs<40){++t.diagnostics;++pinchLogs;
            const Vec3 chainWorld=transform(drawnHand,local),itemPoint=transform(item,t.itemLocal);
            log("Render trace pinch: side=%u fit=%u bones=%d chainLocal=(%.4f,%.4f,%.4f) boneLocal=(%.4f,%.4f,%.4f) chainWorld=(%.3f,%.3f,%.3f) boneWorld=(%.3f,%.3f,%.3f) item=(%.3f,%.3f,%.3f) hand=(%.3f,%.3f,%.3f)",
                side,physicalHands[side].fit,found[0]&&found[1],local.x,local.y,local.z,boneLocal.x,boneLocal.y,boneLocal.z,chainWorld.x,chainWorld.y,chainWorld.z,
                pinch.x,pinch.y,pinch.z,itemPoint.x,itemPoint.y,itemPoint.z,drawnHand.m[3],drawnHand.m[7],drawnHand.m[11]);
            // r37b: the key's +0x48 point was 33 m from the drawn hand while rigid on it. The item
            // matrix in full, the mesh's world matrix (+0x88) and its root bone's first child.
            log("Render trace item: carried=%d m=(%.3f %.3f %.3f %.3f | %.3f %.3f %.3f %.3f | %.3f %.3f %.3f %.3f)",int(carriedRoute),
                item.m[0],item.m[1],item.m[2],item.m[3],item.m[4],item.m[5],item.m[6],item.m[7],item.m[8],item.m[9],item.m[10],item.m[11]);
            if(carriedRoute){void* mesh=resolveMeshEntity(p.id);
                if(mesh){Matrix w;std::memcpy(&w,static_cast<unsigned char*>(mesh)+0x88,sizeof(w));Vec3 bone{};const bool skinned=drawnFirstChildBone(mesh,bone);
                    log("Render trace item mesh: world88=(%.3f,%.3f,%.3f) skinned=%d bone=(%.3f,%.3f,%.3f) f8=%p f110=%p",w.m[3],w.m[7],w.m[11],int(skinned),bone.x,bone.y,bone.z,
                        *reinterpret_cast<void**>(static_cast<unsigned char*>(mesh)+0xf8),*reinterpret_cast<void**>(static_cast<unsigned char*>(mesh)+0x110));}}}
        if(!found[0]||!found[1]||!finite(boneLocal))return;
        local=boneLocal;
    }
    const Vec3 itemPoint=transform(item,t.itemLocal),drawnRef=transform(drawnHand,local),ctlRef=transform(renderController[side],local);
    const auto distance=[](Vec3 a,Vec3 b){const float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return std::sqrt(x*x+y*y+z*z)*1000.f;};
    const float itemDrawn=distance(itemPoint,drawnRef),itemCtl=distance(itemPoint,ctlRef),handCtl=distance(drawnRef,ctlRef);
    if(!std::isfinite(itemDrawn)||!std::isfinite(itemCtl)||!std::isfinite(handCtl))return;
    const Vec3 inController=transform(inverseRigid(renderController[side]),itemPoint);
    const float v[3]{inController.x,inController.y,inController.z};
    for(unsigned i=0;i<3;++i){t.lo[i]=std::min(t.lo[i],v[i]);t.hi[i]=std::max(t.hi[i],v[i]);}
    {const Vec3 inHand=transform(inverseRigid(drawnHand),itemPoint);const float w[3]{inHand.x,inHand.y,inHand.z};
     for(unsigned i=0;i<3;++i){t.handLo[i]=std::min(t.handLo[i],w[i]);t.handHi[i]=std::max(t.handHi[i],w[i]);}}
    {const Vec3 r=transform(inverseAffine(item),drawnRef);if(finite(r))t.refInItem=r;}
    t.itemDrawnMax=std::max(t.itemDrawnMax,itemDrawn);t.itemDrawnSum+=itemDrawn;t.over+=itemDrawn>3.f?1u:0u;
    t.itemCtlMax=std::max(t.itemCtlMax,itemCtl);
    if(handCtl>t.handCtlMax){t.handCtlMax=handCtl;t.peakHandReason=nativeHandFreeReason[side];}
    ++t.measured;t.measuredNow=true;if(carriedRoute)++t.carried;else ++t.heldRoute;
}
// R38 A3c item 10 (fixture probe, read-only; R38 A3b design): the DRAWN finger bones of one hand (the node local
// matrices the engine draws, +0x3c, after publication) against the OTHER hand's authored pose for the same tool
// (toolHandPose(other)), compared without reloadFingerTransfer: per joint the rotation relative to that rig's own
// bind (bind^-1 * local) is compared by its angle (invariant under any basis change, mirror included) and by its
// axis up to per-component sign (a mirrored rig differs from the other by axis sign flips in each joint frame).
// Configured only by the fixture (VR_MirrorBonesConfigure); production never runs it.
namespace {
struct MirrorBonesTool {unsigned renders=0,ok=0;float worstAngle=0,worstAxis=0,bestAngle=1e9f;int worstJoint=-1;};
struct MirrorBonesProbe {bool on=false;uint64_t epoch=0;unsigned side=0;MirrorBonesTool tools[128];} mirrorBones;   // [side*64+tool]
bool jointDelta(const Matrix& bind,const Matrix& local,float& angle,Vec3& axis){
    Matrix b=bind,l=local;b.m[3]=b.m[7]=b.m[11]=0;l.m[3]=l.m[7]=l.m[11]=0;
    // Orthonormalise the 3x3 parts' columns (bind rows carry 0.9999999 scale).
    for(Matrix* m:{&b,&l})for(unsigned c=0;c<3;++c){const float n=std::sqrt(m->m[c]*m->m[c]+m->m[4+c]*m->m[4+c]+m->m[8+c]*m->m[8+c]);
        if(!(n>1e-6f))return false;m->m[c]/=n;m->m[4+c]/=n;m->m[8+c]/=n;}
    const Matrix d=multiply(inverseRigid(b),l);
    const float c=std::clamp((d.m[0]+d.m[5]+d.m[10]-1.f)*.5f,-1.f,1.f);
    angle=std::acos(c)*57.29578f;
    axis={d.m[9]-d.m[6],d.m[2]-d.m[8],d.m[4]-d.m[1]};const float n=std::sqrt(dot(axis,axis));
    if(n>1e-6f)axis={axis.x/n,axis.y/n,axis.z/n};else axis={};
    return std::isfinite(angle);
}
}
bool configureNativeMirrorBones(uint64_t epoch,unsigned side){
    if(side>1||epoch!=generation)return false;
    mirrorBones={};mirrorBones.on=true;mirrorBones.epoch=epoch;mirrorBones.side=side;return true;
}
void resetNativeMirrorBones(uint64_t epoch){if(epoch==mirrorBones.epoch)for(auto& t:mirrorBones.tools)t={};}
float readNativeMirrorBones(uint64_t epoch,unsigned tool,unsigned field){
    if(!mirrorBones.on||epoch!=mirrorBones.epoch||tool>=128)return -1.f;const auto& t=mirrorBones.tools[tool];
    switch(field){case 0:return float(t.renders);case 1:return float(t.ok);case 2:return t.worstAngle;case 3:return t.worstAxis;
        case 4:return t.renders?t.bestAngle:-1.f;case 5:return float(t.worstJoint);default:return -1.f;}
}
static void measureMirrorBones(uint64_t epoch,uint64_t frame){
    if(!mirrorBones.on||epoch!=mirrorBones.epoch||epoch!=generation)return;
    // Both hands (r38c2: the left flare hold differed on most renders; the right hand is its control).
    for(unsigned side=0;side<2;++side){const unsigned other=1-side;
    const auto& hand=physicalHands[side];
    const unsigned tool=static_cast<unsigned>(hand.tool);
    if(tool==0||tool>=64||hand.toolTransitionWarm||!meshes[side])continue;
    Matrix reference[19];
    const bool cutter=hand.tool==HandTool::CuttersPrimary||hand.tool==HandTool::CuttersSecond;
    const unsigned referenceSide=cutter?side:other;
    if(cutter){
        // These grips are deliberately asymmetric. Compare against Henri's
        // actual focus clip on this side, independent of the tool resolver.
        const int clip=findAuthoredHandClip(side==0?"tool_cutter_focus_idle_larm":"tool_cutter_focus_idle_rarm",side);
        if(clip<0||!authoredHandPose(static_cast<unsigned>(clip),side,0,reference))continue;
    }else if(!toolHandPose(other,hand.tool,reference))continue;
    const auto& index=triggerIndexDraw[side];
    const bool flareIndex=hand.tool==HandTool::Flare&&index.frame==frame&&index.applied;
    Matrix openReference[19];
    const float openCurls[5]{};
    const bool openIndex=flareIndex&&index.expected<=.001f;
    if(openIndex&&!freeHandPose(other,openCurls,openReference))continue;
    float renderWorst=0,renderAxis=0;int joint=-1;bool valid=true;
    for(unsigned i=0;i<19&&valid;++i){
        if(!fingerNodes[side][i]){valid=false;break;}
        Matrix drawn;std::memcpy(&drawn,static_cast<char*>(fingerNodes[side][i])+0x3c,sizeof(Matrix));
        float aL=0,aR=0;Vec3 xL,xR;
        const bool indexJoint=handJointDefinitions[side][i].finger==1;
        // Intermediate trigger travel is observed by the drawn fingertip probe.
        if(flareIndex&&indexJoint&&!openIndex&&index.expected<.999f)continue;
        const Matrix& expected=openIndex&&indexJoint?openReference[i]:reference[i];
        if(!jointDelta(handJointDefinitions[side][i].bind,drawn,aL,xL)||!jointDelta(handJointDefinitions[referenceSide][i].bind,expected,aR,xR)){valid=false;break;}
        const float e=std::fabs(aL-aR);
        float axisErr=0;
        if(aL>5.f&&aR>5.f){const float c=std::clamp(std::fabs(xL.x*xR.x)+std::fabs(xL.y*xR.y)+std::fabs(xL.z*xR.z),0.f,1.f);axisErr=std::acos(c)*57.29578f;}
        if(e>renderWorst){renderWorst=e;joint=int(i);}
        renderAxis=std::max(renderAxis,axisErr);
    }
    if(!valid)continue;
    auto& t=mirrorBones.tools[side*64+tool];++t.renders;
    if(renderWorst<=3.f&&renderAxis<=6.f)++t.ok;
    if(renderWorst>t.worstAngle){t.worstAngle=renderWorst;t.worstJoint=joint;}
    t.worstAxis=std::max(t.worstAxis,renderAxis);t.bestAngle=std::min(t.bestAngle,renderWorst);
    }
}
// Per render, both sides: cadence (renders sharing an update), controller motion
// between renders, physical lag. Called once at the end of renderNativeHands.
static void traceRenderCadence(uint64_t epoch,uint64_t frame,int64_t displayTime){
    renderTraceEpochCheck(epoch);const uint64_t step=lifecycleStep();
    for(unsigned side=0;side<2;++side){
        auto& t=renderTrace[side];const bool measured=t.measuredNow;t.measuredNow=false;
        if(!t.configured||renderControllerFrame[side]!=frame||!rigidMatrix(renderController[side]))continue;
        ++t.renders;if(!measured)++t.unmeasured;
        if(t.haveStep&&step==t.lastStep)++t.repeat;else ++t.updates;
        t.lastStep=step;t.haveStep=true;
        const Vec3 at{renderController[side].m[3],renderController[side].m[7],renderController[side].m[11]};
        if(t.haveCtl){
            const float dx=at.x-t.lastCtl.x,dy=at.y-t.lastCtl.y,dz=at.z-t.lastCtl.z,d=std::sqrt(dx*dx+dy*dy+dz*dz);
            if(step==t.lastCtlStep)t.ctlIntraMax=std::max(t.ctlIntraMax,d*1000.f);
            if(displayTime>t.lastTime&&displayTime-t.lastTime<100000000LL){
                const float speed=d/(float(displayTime-t.lastTime)*1e-9f);
                t.speedMax=std::max(t.speedMax,speed);
                if(step==t.lastCtlStep)t.intraSpeedMax=std::max(t.intraSpeedMax,speed);
            }
        }
        t.lastCtl=at;t.lastCtlStep=step;t.lastTime=displayTime;t.haveCtl=true;
        if(renderPhysicalFrame[side]==frame&&rigidMatrix(renderPhysical[side])){
            const float lx=renderPhysical[side].m[3]-at.x,ly=renderPhysical[side].m[7]-at.y,lz=renderPhysical[side].m[11]-at.z;
            const float lag=std::sqrt(lx*lx+ly*ly+lz*lz)*1000.f;
            if(std::isfinite(lag)){t.lagMax=std::max(t.lagMax,lag);t.lagSum+=lag;++t.lagRenders;t.lagOver+=lag>=15.f?1u:0u;}
        }
    }
}
bool configureNativeRenderTrace(uint64_t epoch,unsigned side,Vec3 itemLocal,unsigned reference,const EntityIdentity* mesh){
    if(side>1||epoch!=generation||reference>2||!finite(itemLocal))return false;
    renderTraceEpochCheck(epoch);auto& t=renderTrace[side];
    t.configured=true;t.itemLocal=itemLocal;t.reference=reference;t.drawnSubmesh=mesh!=nullptr;
    if(mesh)t.mesh=*mesh;
    resetRenderTrace(side);return true;
}
// Fields (mm, m/s or counts): 0 renders, 1 measured, 2 repeat renders (same update
// as the previous render), 3 updates, 4 item-to-drawn-reference max, 5 its mean,
// 6 item-to-controller-reference max, 7 drawn-to-controller reference max, 8 item
// extent in the controller frame, 9 physical lag max, 10 its mean, 11 renders with
// lag >= 15 mm, 12 controller travel between two renders of one update (max),
// 13 controller speed max, 14 carried-route renders, 15 held-route renders,
// 16 renders with item-to-drawn > 3 mm, 17 renders without a measurement.
float readNativeRenderTrace(uint64_t epoch,unsigned side,unsigned field){
    if(side>1||epoch!=generation)return -1.f;
    renderTraceEpochCheck(epoch);const auto& t=renderTrace[side];
    const auto extent=[&]{float s=0;for(unsigned i=0;i<3;++i){const float d=t.hi[i]-t.lo[i];s+=d>0?d*d:0;}return std::sqrt(s)*1000.f;};
    switch(field){
        case 0:return float(t.renders);case 1:return float(t.measured);case 2:return float(t.repeat);case 3:return float(t.updates);
        case 4:return t.itemDrawnMax;case 5:return t.measured?t.itemDrawnSum/float(t.measured):0.f;
        case 6:return t.itemCtlMax;case 7:return t.handCtlMax;case 8:return t.measured?extent():0.f;
        case 9:return t.lagMax;case 10:return t.lagRenders?t.lagSum/float(t.lagRenders):0.f;case 11:return float(t.lagOver);
        case 12:return t.ctlIntraMax;case 13:return t.speedMax;case 14:return float(t.carried);case 15:return float(t.heldRoute);
        case 16:return float(t.over);case 17:return float(t.unmeasured);
        case 18:{float s=0;for(unsigned i=0;i<3;++i){const float d=t.handHi[i]-t.handLo[i];s+=d>0?d*d:0;}return t.measured?std::sqrt(s)*1000.f:0.f;}
        // Debug pass 1: the drawn hand reference (e.g. the pinch) in the drawn item's frame at the last
        // measured render (mm), so a history can test it against the item's asset geometry.
        case 19:return t.measured?t.refInItem.x*1000.f:0.f;case 20:return t.measured?t.refInItem.y*1000.f:0.f;case 21:return t.measured?t.refInItem.z*1000.f:0.f;
        case 22:return t.intraSpeedMax;
        default:return -1.f;
    }
}
bool resetNativeRenderTrace(uint64_t epoch,unsigned side){
    if(side>1||epoch!=generation)return false;
    renderTraceEpochCheck(epoch);
    const auto& t=renderTrace[side];
    if(log&&t.configured&&t.renders){static unsigned reports=0;if(reports++<48)
        log("Render trace: side=%u renders=%u repeat=%u updates=%u measured=%u itemDrawnMaxMm=%.2f itemCtlMaxMm=%.2f handCtlMaxMm=%.2f lagMaxMm=%.1f lagMeanMm=%.1f lagOver15=%u ctlIntraMm=%.1f speed=%.2f peakHandReason=%d",
            side,t.renders,t.repeat,t.updates,t.measured,t.itemDrawnMax,t.itemCtlMax,t.handCtlMax,t.lagMax,
            t.lagRenders?t.lagSum/float(t.lagRenders):0.f,t.lagOver,t.ctlIntraMax,t.speedMax,t.peakHandReason);}
    resetRenderTrace(side);return true;
}
// ---- R37 U1 render coherence ----
// Row 17 (user on 1421: the aligned round "almost penetrates the cylinder"): the aligned
// and seating round/shell meshes are graphics-only entities placed by the gun script from
// the gun's UNSHIFTED bones once per update, while the gun is drawn on the controller
// every render (held render shift, R36). A held latch records the mesh relative to the
// holding hand's Newton body at registration and recomposes it every render on that body
// as drawn (render_coherence.h recomposeOnDrawnFrame). Resolved by ID at render; a latch
// not registered again by the next update, or whose mesh something else moved, is dropped.
namespace {
// R88j (1851a tr-insertroundleft: the seating round drawn 0.53 mm into the bore while walking): a latch
// may instead be held on a named bone of a mesh (the revolver chamber the round is seating into),
// recomposed every render on that bone AS DRAWN (+0x7c, already carrying the held render shift), so the
// round follows the drawn chamber, not the gun body's Newton pose placed once per update.
struct HeldLatch {uint64_t epoch=0,step=0,applied=0;unsigned side=2;EntityIdentity id{},frameMesh{};char bone[32]{};Matrix local=identity(),expected=identity();bool live=false,hasExpected=false,onBone=false;};
HeldLatch heldLatches[6];
bool drawnFrameOf(const EntityIdentity& id,unsigned mode,const char* bone,Matrix& out);   // defined below
// R37 debug 2d: the round/shell display mesh as drawn by a held latch this render, per gun side.
struct HeldLatchDrawn {uint64_t render=0;Matrix matrix=identity();bool set=false;} heldLatchDrawn[2];
unsigned heldLatchApplied=0,heldLatchDropped=0;
// Production trace (bounded), one line per aligned travel: the drawn round's lateral drift off
// its own axis in the frame of the gun body as drawn, the loading hand's drawn root spread in
// the round's frame, and renders on which that hand's display root was refused (fallbacks).
struct HeldLatchTrace {EntityIdentity id{};unsigned renders=0,refusedAt=0,hand=2;bool have=false;Vec3 origin{},axis{};float lateral=0,lo[3]{},hi[3]{};};
HeldLatchTrace heldLatchTrace;
void endHeldLatchTrace(){
    auto& t=heldLatchTrace;
    if(t.renders>=10&&log){static unsigned reports=0;if(reports++<24){
        float s=0;for(unsigned i=0;i<3;++i){const float d=t.hi[i]-t.lo[i];s+=d>0?d*d:0;}
        log("Held display trace: renders=%u lateralMm=%.2f handSpreadMm=%.2f handRefused=%u",t.renders,t.lateral*1000.f,
            t.hi[0]>=t.lo[0]?std::sqrt(s)*1000.f:0.f,t.hand<2?scriptRootRefusedRenders[t.hand]-t.refusedAt:0u);}}
    t=HeldLatchTrace{};
}
const auto setEntityMatrix=[](void* entity,const Matrix& m){
    reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(entity);
    reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_matrix)(entity,&m);
};
}
bool latchNativeHeldDisplay(uint64_t epoch,unsigned side,const EntityIdentity& id) {
    if(side>1||epoch!=generation||id.isInvalid()||anchorRendering)return false;
    void* mesh=resolveMeshEntity(id);Matrix gun;
    if(!latchableMesh(mesh)||!readNativeHeldNewton(epoch,side,gun))return false;
    Matrix current;std::memcpy(&current,static_cast<unsigned char*>(mesh)+0x48,sizeof(current));
    if(!affineMatrix(current))return false;
    HeldLatch* latch=nullptr;
    for(auto& l:heldLatches)if(l.live&&l.id==id){latch=&l;break;}
    if(!latch)for(auto& l:heldLatches)if(!l.live){latch=&l;break;}
    if(!latch)return false;
    *latch=HeldLatch{};latch->epoch=epoch;latch->step=lifecycleStep();latch->side=side;latch->id=id;
    latch->local=multiply(inverseRigid(gun),current);latch->live=true;
    return true;
}
bool latchNativeHeldBoneDisplay(uint64_t epoch,unsigned side,const EntityIdentity& id,const EntityIdentity& frameMesh,const char* bone,size_t length) {
    if(side>1||epoch!=generation||id.isInvalid()||frameMesh.isInvalid()||!bone||!length||length>31||anchorRendering)return false;
    char name[32]{};std::memcpy(name,bone,length);
    void* mesh=resolveMeshEntity(id);Matrix frame;
    // At registration (script update) the bone holds the world matrix the script just placed the mesh from.
    if(!latchableMesh(mesh)||!drawnFrameOf(frameMesh,0,name,frame))return false;
    Matrix current;std::memcpy(&current,static_cast<unsigned char*>(mesh)+0x48,sizeof(current));
    if(!affineMatrix(current))return false;
    HeldLatch* latch=nullptr;
    for(auto& l:heldLatches)if(l.live&&l.id==id){latch=&l;break;}
    if(!latch)for(auto& l:heldLatches)if(!l.live){latch=&l;break;}
    if(!latch)return false;
    *latch=HeldLatch{};latch->epoch=epoch;latch->step=lifecycleStep();latch->side=side;latch->id=id;
    latch->frameMesh=frameMesh;std::memcpy(latch->bone,name,sizeof(name));latch->onBone=true;
    latch->local=multiply(inverseAffine(frame),current);latch->live=true;
    return true;
}
static void applyNativeHeldLatches(uint64_t epoch) {
    const uint64_t step=lifecycleStep();
    for(auto& l:heldLatches){
        if(!l.live)continue;
        if(l.epoch!=epoch||l.step!=step){l.live=false;++heldLatchDropped;continue;}
        void* mesh=resolveMeshEntity(l.id);Matrix gun;
        if(!latchableMesh(mesh)||(l.onBone?!drawnFrameOf(l.frameMesh,0,l.bone,gun):!readNativeHeldNewton(epoch,l.side,gun))){l.live=false;++heldLatchDropped;continue;}
        Matrix current;std::memcpy(&current,static_cast<unsigned char*>(mesh)+0x48,sizeof(current));
        if(l.hasExpected&&!sameMatrix(current,l.expected)){l.live=false;++heldLatchDropped;continue;}
        // A bone latch's frame is the drawn bone itself (no further held correction).
        const Matrix moved=l.onBone?multiply(gun,l.local):multiply(nativeHeldDrawnCorrection(epoch,l.side),multiply(gun,l.local));
        if(!affineMatrix(moved)){l.live=false;++heldLatchDropped;continue;}
        setEntityMatrix(mesh,moved);
        if(auto* root=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root)(mesh))refreshLatchedTree(root,0);
        reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(mesh);
        std::memcpy(&l.expected,static_cast<unsigned char*>(mesh)+0x48,sizeof(l.expected));
        l.hasExpected=affineMatrix(l.expected);l.applied=anchorRenders;++heldLatchApplied;
        heldLatchDrawn[l.side<2?l.side:0]={anchorRenders,moved,true};   // R37 debug 2d insertion probe (read-only)
        // Trace (read-only): the round in the drawn gun body's frame; the loading hand in the round's.
        Matrix drawnGun;
        if(readNativeHeldDrawnItem(epoch,l.side,drawnGun)){
            auto& t=heldLatchTrace;
            if(!(t.id==l.id)){endHeldLatchTrace();t.id=l.id;t.hand=1-l.side;t.refusedAt=scriptRootRefusedRenders[t.hand];
                for(unsigned i=0;i<3;++i){t.lo[i]=1e9f;t.hi[i]=-1e9f;}}
            const Matrix inGun=multiply(inverseRigid(drawnGun),moved);
            const Vec3 o{inGun.m[3],inGun.m[7],inGun.m[11]},x{inGun.m[0],inGun.m[4],inGun.m[8]};
            if(!t.have){t.origin=o;t.axis=x;t.have=true;}
            float along=0,lateral=0;if(axisSplit(t.origin,t.axis,o,along,lateral))t.lateral=std::max(t.lateral,lateral);
            const auto& r=scriptHandDisplayRoots[t.hand];
            if(scriptRootDrawn[t.hand].set&&r.set&&r.weight>=1.f){
                const Vec3 h=transform(inverseAffine(moved),Vec3{scriptRootDrawn[t.hand].root.m[3],scriptRootDrawn[t.hand].root.m[7],scriptRootDrawn[t.hand].root.m[11]});
                const float w[3]{h.x,h.y,h.z};for(unsigned i=0;i<3;++i){t.lo[i]=std::min(t.lo[i],w[i]);t.hi[i]=std::max(t.hi[i],w[i]);}
            }
            ++t.renders;
        }
    }
    {bool any=false;for(const auto& l:heldLatches)any=any||l.live;if(!any&&heldLatchTrace.renders)endHeldLatchTrace();}
    static uint64_t lastTick=0;static unsigned reports=0;const auto now=GetTickCount64();
    if(log&&reports<24&&heldLatchApplied&&now-lastTick>=10000){++reports;lastTick=now;
        log("Held display latch: applied=%u dropped=%u",heldLatchApplied,heldLatchDropped);}
}
// Row 14: zones published with their owning frame (grip_tuning.h GripZoneFrame).
// The reference is what the publishing code computed the centre from at publication:
// a carried item's hand -> the root served to the script this update (else the root the
// hand was last drawn on); a held item -> the held body's Newton pose; a body slot -> the
// tracking origin of the last render.
static bool gripZoneReference(uint64_t epoch,unsigned frame,Matrix& ref){
    if(frame==GripZoneHandLeft||frame==GripZoneHandRight){
        const unsigned s=frame-GripZoneHandLeft;const auto& served=anchorServed[s];
        if(served.rootValid&&served.renders==anchorRenders&&served.ticket&&served.ticket==physicalHands[s].ticket){ref=served.root;return true;}
        return latchAnchorEpoch[s]==epoch&&latchAnchorRender[s]==anchorRenders&&rigidMatrix(latchAnchor[s])&&(ref=latchAnchor[s],true);
    }
    if(frame==GripZoneHeldLeft||frame==GripZoneHeldRight)return readNativeHeldNewton(epoch,frame-GripZoneHeldLeft,ref);
    if(frame==GripZoneOrigin)return latchAnchorEpoch[2]==epoch&&rigidMatrix(latchAnchor[2])&&(ref=latchAnchor[2],true);
    return false;
}
static bool gripZoneResolver(unsigned frame,Matrix& ref){
    return !anchorRendering&&nativePhysicalToolsEnabled()&&gripZoneReference(generation,frame,ref);
}
void publishFramedGripZone(uint64_t epoch,unsigned key,Vec3 centre,float radius,unsigned frame,unsigned part){
    if(key>=static_cast<unsigned>(GripTune::Count))return;
    gripZones().resolver=gripZoneResolver;
    gripZones().publishFramed(static_cast<GripTune>(key),centre,radius,GetTickCount64(),part,epoch==generation?frame:GripZoneWorld);
}
// R37 U5 row 13: a zone fixed in the head frame (the worn gas mask's filter). `local` is in the
// camera frame the script computed `centre` from (x right, y up, z back: the OpenXR head axes);
// each render draws it on the headset as drawn.
void publishNativeHeadGripZone(uint64_t epoch,unsigned key,Vec3 centre,Vec3 local,float radius){
    if(key>=static_cast<unsigned>(GripTune::Count)||epoch!=generation)return;
    gripZones().publish(static_cast<GripTune>(key),centre,radius,GetTickCount64(),0,GripZoneHead,local);
}
namespace {
struct ZoneMesh {uint64_t epoch=0,step=0;EntityIdentity id{};unsigned zone=0,key=0,part=0;float unit=0;bool live=false;};
ZoneMesh zoneMeshes[16];
unsigned zoneMeshPlaced=0,zoneMeshFramed=0;
}
bool registerNativeGripZoneMesh(uint64_t epoch,unsigned slot,const EntityIdentity& mesh,unsigned zone,float unitRadius){
    if(slot>=std::size(zoneMeshes)||epoch!=generation||mesh.isInvalid()||!(unitRadius>0)||anchorRendering)return false;
    GripZone z;if(!gripZones().read(zone,GetTickCount64(),z))return false;
    zoneMeshes[slot]={epoch,lifecycleStep(),mesh,zone,z.id,z.part,unitRadius,true};return true;
}
bool nativeGripZoneMeshFor(uint64_t epoch,unsigned key,unsigned part,EntityIdentity& mesh){
    for(const auto& m:zoneMeshes)if(m.live&&m.epoch==epoch&&m.key==key&&m.part==part){mesh=m.id;return true;}
    return false;
}
static void renderNativeGripZoneMeshes(uint64_t epoch,const Matrix& worldFromLocal){
    const uint64_t step=lifecycleStep();const auto now=GetTickCount64();
    for(auto& m:zoneMeshes){
        if(!m.live)continue;
        if(m.epoch!=epoch||m.step!=step){m.live=false;continue;}
        GripZone z;if(!gripZones().read(m.zone,now,z)||z.id!=m.key||z.part!=m.part){m.live=false;continue;}
        void* mesh=resolveMeshEntity(m.id);if(!latchableMesh(mesh))continue;
        Vec3 at=z.centre;bool framed=false;
        if(z.frame==GripZoneHandLeft||z.frame==GripZoneHandRight){
            const unsigned s=z.frame-GripZoneHandLeft;
            if(latchAnchorEpoch[s]==epoch&&latchAnchorRender[s]==anchorRenders&&rigidMatrix(latchAnchor[s])){at=transform(latchAnchor[s],z.local);framed=true;}
        } else if(z.frame==GripZoneHeldLeft||z.frame==GripZoneHeldRight){
            const unsigned s=z.frame-GripZoneHeldLeft;Matrix body;
            if(readNativeHeldNewton(epoch,s,body)){at=transform(nativeHeldDrawnCorrection(epoch,s),transform(body,z.local));framed=true;}
        } else if(z.frame==GripZoneOrigin&&rigidMatrix(worldFromLocal)){at=transform(worldFromLocal,z.local);framed=true;}
        else if(z.frame==GripZoneHead&&renderHeadRender==anchorRenders){at=transform(renderHeadWorld,z.local);framed=true;}
        if(!finite(at))continue;
        const float s=z.radius/m.unit;if(!std::isfinite(s)||s<=0)continue;
        Matrix placed=identity();placed.m[0]=placed.m[5]=placed.m[10]=s;placed.m[3]=at.x;placed.m[7]=at.y;placed.m[11]=at.z;
        setEntityMatrix(mesh,placed);reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(mesh);
        ++zoneMeshPlaced;if(framed)++zoneMeshFramed;
    }
}
// Fixture probe (read-only): a drawn subject in a drawn reference frame, every render.
namespace {
struct DrawnPairProbe {
    bool configured=false,reticle=false;EntityIdentity subject{},reference{};unsigned mode=0,hand=2;Vec3 origin{},axis{1,0,0};
    unsigned renders=0,measured=0,fallbacks=0;float lateralMax=0,alongMin=0,alongMax=0,lo[3]{},hi[3]{},handLo[3]{},handHi[3]{};unsigned refusedAt=0;
    Vec3 firstSubject{},firstReference{},lastSubject{},lastReference{};   // debug pass 1: world positions (log only)
    bool zone=false;unsigned zoneKey=0,zonePart=0;   // debug pass 1: a grip-zone subject, re-resolved every render
    // R37 U4: drawn bones as frames, a subject-local point and axis (setNativeDrawnPairLocal).
    char subjectBone[32]{},referenceBone[32]{};Vec3 subjectPoint{},subjectAxis{};bool hasSubjectAxis=false;
    float angleMax=0,angleMin=0;unsigned angled=0;
    // R38 A3b diagnostic (log only): the hand root in the subject frame at the first/last measured render,
    // and on how many renders the hand's script root was an on-held root / its held body was readable.
    Vec3 handFirst{},handLast{};unsigned handN=0,onHeldN=0,heldOkN=0;
    float peakHandStepSq=0;
    float wristSegmentMin=1e9f,wristSegmentMax=0;
    Vec3 firstPointInHand{};float worldPointMaxSq=0,handPointMaxSq=0;
};
DrawnPairProbe pairProbes[4];uint64_t pairProbeEpoch=0;
void resetPair(DrawnPairProbe& p){
    p.renders=p.measured=p.fallbacks=0;p.lateralMax=0;p.alongMin=1e9f;p.alongMax=-1e9f;
    for(unsigned i=0;i<3;++i){p.lo[i]=p.handLo[i]=1e9f;p.hi[i]=p.handHi[i]=-1e9f;}
    p.refusedAt=p.hand<2?scriptRootRefusedRenders[p.hand]:0;
    p.angleMax=0;p.angleMin=1e9f;p.angled=0;
    p.handFirst=p.handLast=Vec3{};p.handN=p.onHeldN=p.heldOkN=0;
    p.peakHandStepSq=0;
    p.wristSegmentMin=1e9f;p.wristSegmentMax=0;
    p.firstPointInHand={};p.worldPointMaxSq=p.handPointMaxSq=0;
}
// R37 U4: a frame from a named drawn bone (+0x7c, as refreshed for drawing), its axes normalised
// (bone matrices carry the model's 0.01 import scale), or the entity as DRAWN (a body-drawn
// submesh, else the mesh node: drawnDisplayMatrix), or the world (mode 2).
bool drawnFrameOf(const EntityIdentity& id,unsigned mode,const char* bone,Matrix& out){
    if(mode==2){out=identity();return true;}
    if(bone&&bone[0]){
        void* mesh=resolveMeshEntity(id);if(!mesh||!readNativeMeshBoneWorld(mesh,bone,out))return false;
        for(unsigned c=0;c<3;++c){
            const float n=std::sqrt(out.m[c]*out.m[c]+out.m[4+c]*out.m[4+c]+out.m[8+c]*out.m[8+c]);
            if(!(n>1e-6f)||!std::isfinite(n))return false;
            out.m[c]/=n;out.m[4+c]/=n;out.m[8+c]/=n;
        }
        return affineMatrix(out);
    }
    if(mode==0){void* mesh=resolveMeshEntity(id);return latchableMesh(mesh)&&drawnDisplayMatrix(mesh,out);}
    return false;
}
bool drawnEntityMatrix(const EntityIdentity& id,unsigned mode,Matrix& out){
    void* mesh=resolveMeshEntity(id);if(!mesh)return false;
    if(mode==1){
        // Debug pass 1 (r37b positions log: the skeleton ROOT node's +0x7c stayed at
        // (0.00,0.00,-0.02)..(0.04,0.04,0.66) while the gun was held at (-32.7,7.8,2.9): it is not
        // the drawn gun frame). The gun FRAME bone (as the R36 gun probes read it: j_trench_shotgun /
        // j_revolver), whose world matrix the held render shift moves with the drawn gun.
        if(!readNativeMeshBoneWorld(mesh,"j_trench_shotgun",out)&&!readNativeMeshBoneWorld(mesh,"j_revolver",out))return false;
        // r37c: the bone world matrix carries the model's scale (0.01: along-axis distances read
        // 100x); the reference frame is its rigid part (unit axes, same origin).
        for(unsigned c=0;c<3;++c){
            const float n=std::sqrt(out.m[c]*out.m[c]+out.m[4+c]*out.m[4+c]+out.m[8+c]*out.m[8+c]);
            if(!(n>1e-6f)||!std::isfinite(n))return false;
            out.m[c]/=n;out.m[4+c]/=n;out.m[8+c]/=n;
        }
    } else {
        if(!latchableMesh(mesh))return false;
        std::memcpy(&out,static_cast<unsigned char*>(mesh)+0x48,sizeof(out));
    }
    return affineMatrix(out);
}
}

// R88t (user on 1898: the trench world lessons - ammo box, brick, rags - were offered and counted as shown but never
// seen; trenchworld r88t60 on 1901 reproduced it: target and pulsing shell at the world origin, 70-150 m away, while
// the props stood at e.g. (-14.7,0.37,-29.5)). These pickups are (re)spawned and placed through their bodies: a
// prop with a physics body draws its submesh on the BODY and leaves the cMeshEntity node where it was created
// (drawnDisplayMatrix, R37), here identity. trenchstore/trenchhints moved the props first, which hid it.
// A static part published with bone "#<part>" anchors on the prop's drawn frame instead: its body-drawn first
// submesh's world matrix times the inverse of that submesh's model transform (the .msh matrix the shell generator
// bakes, tools/build_interaction_hint_parts.py BAKED), i.e. the mesh frame the shell and its centre are built in.
// The first build of this fix (1902) used the drawn submesh for every boneless part: the grenade door's first
// submesh is a broken-piece body off the map (-128,1.6,-156.8), so other boneless targets keep the node.
namespace {
struct DrawnPartFrame {const char* name;float inverse[16];};
// Inverses of the row-major .msh submesh matrices (brick: x0.01 with X and Z flipped; ammo: -90 deg about X).
constexpr DrawnPartFrame drawnPartFrames[]{
    {"#trench_brick",{-100.f,0,0,0, 0,100.f,0,0, 0,0,-100.f,0, 0,0,0,1}},
    {"#trench_ammo",{1,0,0,0, 0,0,-1,0, 0,1,0,0, 0,0,0,1}},
    {"#trench_rag",{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}},
};
}
bool readNativeHintTargetFrame(uint64_t epoch,const EntityIdentity& mesh,const char* bone,Matrix& out) {
    if(!epoch||epoch!=generation||!nativePhysicalToolsEnabled())return false;
    if(bone&&bone[0]=='#'){
        const DrawnPartFrame* part=nullptr;
        for(const auto& p:drawnPartFrames)if(std::strcmp(p.name,bone)==0){part=&p;break;}
        auto* source=part?resolveMeshEntity(mesh):nullptr;
        unsigned count=0;const unsigned char* drawn=source?submeshEntity3D(source,0,count):nullptr;
        if(!drawn)return false;
        Matrix submesh,inverse;
        if(detachedSubmesh(source,drawn))std::memcpy(&submesh,drawn+0x88,sizeof(submesh));
        else {   // a node-drawn submesh: the node is current; its own frame is the mesh frame
            const auto world=reinterpret_cast<const Matrix* (*)(void*)>(base+bvr::retail::entity3d_world_matrix);
            out=*world(source);return affineMatrix(out);
        }
        std::memcpy(inverse.m,part->inverse,sizeof(inverse.m));
        out=multiply(submesh,inverse);
        return affineMatrix(out)&&rigidifyNearRigid(out);
    }
    if(bone&&bone[0])return drawnFrameOf(mesh,0,bone,out);
    auto* source=resolveMeshEntity(mesh);
    if(!source)return false;
    const auto world=reinterpret_cast<const Matrix* (*)(void*)>(base+bvr::retail::entity3d_world_matrix);
    out=*world(source);
    return affineMatrix(out);
}
bool readNativeHintBonePoint(uint64_t epoch,const EntityIdentity& mesh,const char* bone,Vec3 local,Vec3& point) {
    if(!epoch||epoch!=generation||!nativePhysicalToolsEnabled())return false;
    void* source=resolveMeshEntity(mesh);
    Matrix drawn;
    if(!source||!readNativeMeshBoneWorld(source,bone,drawn)||!affineMatrix(drawn))return false;
    // Local coordinates are in the native bone's units. Keep the import and entity scale.
    point=transform(drawn,local);
    return finite(point);
}
bool placeNativeHintOverlay(uint64_t epoch,const EntityIdentity& overlay,const Matrix& pose,const float (&color)[4]) {
    if(!epoch||epoch!=generation||!rigidMatrix(pose))return false;
    auto* mesh=resolveMeshEntity(overlay);
    if(!latchableMesh(mesh))return false;
    // Typed cMeshEntity calls registered by FUN_1406fa490. The mesh is
    // a mod-owned unlit copy with no collision, bones or animation.
    reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_world_matrix)(mesh,&pose);
    reinterpret_cast<void (*)(void*,const float*)>(base+bvr::retail::mesh_color)(mesh,color);
    reinterpret_cast<void (*)(void*,bool)>(base+bvr::retail::mesh_set_visible)(mesh,true);
    return true;
}
bool placeNativeHintSkin(uint64_t epoch,const EntityIdentity& source,const EntityIdentity& overlay,const float (&color)[4]) {
    if(!epoch||epoch!=generation||source==overlay)return false;
    auto* mesh=resolveMeshEntity(source);
    auto* copy=resolveMeshEntity(overlay);
    if(!mesh||!latchableMesh(copy))return false;
    // The generated asset has the original skeleton and weight indices.
    // Resolve both entities in this render and keep no node pointers.
    const auto count=reinterpret_cast<int (*)(void*)>(base+bvr::retail::mesh_bone_count);
    const auto at=reinterpret_cast<void* (*)(void*,int)>(base+bvr::retail::mesh_bone_at);
    const auto set=reinterpret_cast<void (*)(void*,const Matrix*,bool)>(base+bvr::retail::node_set_matrix);
    const int n=count(mesh);
    if(n<=0||n>128||count(copy)!=n)return false;
    Matrix local[128],world;
    void* dst[128]{};
    if(!readNativeHintTargetFrame(epoch,source,"",world)||!rigidMatrix(world))return false;
    for(int i=0;i<n;++i) {
        auto* node=at(mesh,i);
        dst[i]=at(copy,i);
        if(!node||!dst[i])return false;
        std::memcpy(&local[i],static_cast<unsigned char*>(node)+0x3c,sizeof(Matrix));
        if(!affineMatrix(local[i]))return false;
    }
    reinterpret_cast<void (*)(void*,const Matrix*)>(base+bvr::retail::entity_set_world_matrix)(copy,&world);
    for(int i=0;i<n;++i)set(dst[i],&local[i],false);
    auto* root=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root)(copy);
    if(root)reinterpret_cast<void (*)(void*)>(base+bvr::retail::node_force_world_refresh)(root);
    reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(copy);
    reinterpret_cast<void (*)(void*,const float*)>(base+bvr::retail::mesh_color)(copy,color);
    reinterpret_cast<void (*)(void*,bool)>(base+bvr::retail::mesh_set_visible)(copy,true);
    return true;
}
void hideNativeHintOverlay(uint64_t epoch,const EntityIdentity& overlay) {
    if(!epoch||epoch!=generation)return;
    if(auto* mesh=resolveMeshEntity(overlay))
        reinterpret_cast<void (*)(void*,bool)>(base+bvr::retail::mesh_set_visible)(mesh,false);
}

bool configureNativeDrawnPairProbe(uint64_t epoch,unsigned slot,const EntityIdentity& subject,bool reticle,
    const EntityIdentity& reference,unsigned referenceMode,Vec3 axisOrigin,Vec3 axisDirection,unsigned handSide){
    if(slot>=std::size(pairProbes)||epoch!=generation||referenceMode>3||!finite(axisOrigin)||!finite(axisDirection))return false;
    if(pairProbeEpoch!=epoch){pairProbeEpoch=epoch;for(auto& p:pairProbes)p=DrawnPairProbe{};}
    auto& p=pairProbes[slot];p=DrawnPairProbe{};
    // The axis is given in WORLD space at configuration (script time: every matrix unshifted)
    // and kept in the reference's own frame. R37 U4: mode 2 = the world itself. R37 U5: mode 3 =
    // the headset as drawn (the last render's head at configuration, each render's head after).
    Matrix ref=identity();
    if(referenceMode==3){if(!renderHeadRender)return false;ref=renderHeadWorld;}
    else if(referenceMode!=2&&!drawnEntityMatrix(reference,referenceMode,ref))return false;
    const Matrix toLocal=inverseAffine(ref);
    const Vec3 tip=transform(toLocal,Vec3{axisOrigin.x+axisDirection.x,axisOrigin.y+axisDirection.y,axisOrigin.z+axisDirection.z});
    p.configured=true;p.reticle=reticle;p.subject=subject;p.reference=reference;p.mode=referenceMode;
    // Debug pass 1 (r37c: the revolver "support zone" ended 0.7 m off the gun while walking): the
    // script assigns zone meshes to live zones in order every update, so a mesh ID taken once can
    // show ANOTHER zone later. A zone-mesh subject is followed by its zone (key, part) instead.
    for(const auto& m:zoneMeshes)if(!reticle&&m.live&&m.epoch==epoch&&m.id==subject){p.zone=true;p.zoneKey=m.key;p.zonePart=m.part;}
    p.origin=transform(toLocal,axisOrigin);p.axis=subtract(tip,p.origin);p.hand=handSide>1?2u:handSide;resetPair(p);return true;
}
static void measureDrawnPairProbes(uint64_t epoch){
    if(pairProbeEpoch!=epoch)return;
    for(auto& p:pairProbes){
        if(!p.configured)continue;
        ++p.renders;
        Matrix ref=identity();
        if(p.mode==3){if(renderHeadRender!=anchorRenders)continue;ref=renderHeadWorld;}
        else if(p.referenceBone[0]||p.mode==2){if(!drawnFrameOf(p.reference,p.mode,p.referenceBone,ref))continue;}
        else if(!drawnEntityMatrix(p.reference,p.mode,ref))continue;
        Vec3 subject{};Matrix subjectFrame=identity();bool frame=false;
        if(p.reticle){if(!scriptAimReticleDrawn(epoch,anchorRenders,subject))continue;}
        else{
            EntityIdentity id=p.subject;
            if(p.zone&&!nativeGripZoneMeshFor(epoch,p.zoneKey,p.zonePart,id))continue;   // the zone not shown this render
            // R37 U4: a body-backed display is drawn on its body's submesh (drawnDisplayMatrix), and a
            // skinned one from its bones (subjectBone); graphics-only meshes are unchanged (+0x48).
            if(p.subjectBone[0]){if(!drawnFrameOf(id,0,p.subjectBone,subjectFrame))continue;}
            else if(!drawnFrameOf(id,0,nullptr,subjectFrame))continue;
            subject=transform(subjectFrame,p.subjectPoint);frame=true;}
        const Matrix toRef=inverseAffine(ref);
        const Vec3 local=transform(toRef,subject);
        float along=0,lateral=0;if(!axisSplit(p.origin,p.axis,local,along,lateral))continue;
        if(frame&&p.hasSubjectAxis){
            const Vec3 s{subjectFrame.m[0]*p.subjectAxis.x+subjectFrame.m[1]*p.subjectAxis.y+subjectFrame.m[2]*p.subjectAxis.z,
                         subjectFrame.m[4]*p.subjectAxis.x+subjectFrame.m[5]*p.subjectAxis.y+subjectFrame.m[6]*p.subjectAxis.z,
                         subjectFrame.m[8]*p.subjectAxis.x+subjectFrame.m[9]*p.subjectAxis.y+subjectFrame.m[10]*p.subjectAxis.z};
            const Vec3 sLocal{toRef.m[0]*s.x+toRef.m[1]*s.y+toRef.m[2]*s.z,toRef.m[4]*s.x+toRef.m[5]*s.y+toRef.m[6]*s.z,
                              toRef.m[8]*s.x+toRef.m[9]*s.y+toRef.m[10]*s.z};
            Vec3 u=sLocal,v=p.axis;
            if(unit(u)&&unit(v)){
                const float a=std::acos(std::clamp(dot(u,v),-1.f,1.f))*57.2957795f;
                p.angleMax=std::max(p.angleMax,a);p.angleMin=std::min(p.angleMin,a);++p.angled;
            }
        }
        {const Vec3 r{ref.m[3],ref.m[7],ref.m[11]};if(!p.measured){p.firstSubject=subject;p.firstReference=r;}p.lastSubject=subject;p.lastReference=r;}
        ++p.measured;
        p.lateralMax=std::max(p.lateralMax,lateral);p.alongMin=std::min(p.alongMin,along);p.alongMax=std::max(p.alongMax,along);
        const Vec3 worldTravel=subtract(subject,p.firstSubject);
        p.worldPointMaxSq=std::max(p.worldPointMaxSq,dot(worldTravel,worldTravel));
        const float v[3]{local.x,local.y,local.z};
        for(unsigned i=0;i<3;++i){p.lo[i]=std::min(p.lo[i],v[i]);p.hi[i]=std::max(p.hi[i],v[i]);}
        if(frame&&p.hand<2&&presentShown[p.hand]&&rigidMatrix(presentRoot[p.hand])){
            if(p.referenceBone[0]){
                // Measure the visible wrist and the two asset endpoints in
                // the SAME render; the stock bone axes have been normalized.
                const Vec3 a=transform(ref,p.origin);
                const Vec3 end{p.origin.x+p.axis.x,p.origin.y+p.axis.y,p.origin.z+p.axis.z};
                const Vec3 span=subtract(transform(ref,end),a);
                const float lengthSq=dot(span,span);
                if(lengthSq>1e-8f){
                    const Matrix& root=presentRoot[p.hand];
                    const Vec3 reach=subtract({root.m[3],root.m[7],root.m[11]},a);
                    const float t=std::clamp(dot(reach,span)/lengthSq,0.f,1.f);
                    const Vec3 off{reach.x-t*span.x,reach.y-t*span.y,reach.z-t*span.z};
                    const float gap=std::sqrt(dot(off,off));
                    p.wristSegmentMin=std::min(p.wristSegmentMin,gap);
                    p.wristSegmentMax=std::max(p.wristSegmentMax,gap);
                }
            }
            const Vec3 h=transform(inverseAffine(subjectFrame),Vec3{presentRoot[p.hand].m[3],presentRoot[p.hand].m[7],presentRoot[p.hand].m[11]});
            const Vec3 inHand=transform(inverseRigid(presentRoot[p.hand]),subject);
            if(!p.handN)p.firstPointInHand=inHand;
            const Vec3 handTravel=subtract(inHand,p.firstPointInHand);
            p.handPointMaxSq=std::max(p.handPointMaxSq,dot(handTravel,handTravel));
            const float w[3]{h.x,h.y,h.z};
            for(unsigned i=0;i<3;++i){p.handLo[i]=std::min(p.handLo[i],w[i]);p.handHi[i]=std::max(p.handHi[i],w[i]);}
            if(!p.handN)p.handFirst=h;
            else{
                const Vec3 expected=transform(subjectFrame,p.handLast);
                const Matrix& shown=presentRoot[p.hand];
                const Vec3 slip{shown.m[3]-expected.x,shown.m[7]-expected.y,shown.m[11]-expected.z};
                p.peakHandStepSq=std::max(p.peakHandStepSq,dot(slip,slip));
            }
            p.handLast=h;++p.handN;
            {const auto& r=scriptHandDisplayRoots[p.hand];if(r.set&&r.onHeld&&r.epoch==epoch)++p.onHeldN;
             Matrix hb;if(readNativeHeldNewton(epoch,p.hand,hb))++p.heldOkN;}
        }
    }
}
// Fields (mm or counts): 0 renders, 1 measured, 2 lateral max off the axis, 3 along min, 4 along
// max, 5 subject extent in the reference frame, 6 hand root extent in the subject frame, 7 renders
// on which the hand's script display root was refused since the reset (hand fallback).
float readNativeDrawnPairProbe(uint64_t epoch,unsigned slot,unsigned field){
    if(slot>=std::size(pairProbes)||epoch!=generation||pairProbeEpoch!=epoch)return -1.f;
    const auto& p=pairProbes[slot];
    const auto extent=[](const float* lo,const float* hi){float s=0;for(unsigned i=0;i<3;++i){const float d=hi[i]-lo[i];s+=d>0?d*d:0;}return std::sqrt(s)*1000.f;};
    switch(field){
        case 0:return float(p.renders);case 1:return float(p.measured);case 2:return p.lateralMax*1000.f;
        case 3:return p.measured?p.alongMin*1000.f:0.f;case 4:return p.measured?p.alongMax*1000.f:0.f;
        case 5:return p.measured?extent(p.lo,p.hi):0.f;case 6:return p.handHi[0]>=p.handLo[0]?extent(p.handLo,p.handHi):0.f;
        case 7:return p.hand<2?float(scriptRootRefusedRenders[p.hand]-p.refusedAt):0.f;
        // R37 U4: the subject axis against the reference axis (degrees), renders measured for it.
        case 8:return p.angled?p.angleMax:-1.f;case 9:return p.angled?p.angleMin:-1.f;case 10:return float(p.angled);
        // R37 U5: the subject's position in the reference frame, min (11..13) and max (14..16) per axis (mm).
        case 11:case 12:case 13:return p.measured?p.lo[field-11]*1000.f:0.f;
        case 14:case 15:case 16:return p.measured?p.hi[field-14]*1000.f:0.f;
        case 17:return float(p.handN);
        case 18:return std::sqrt(p.peakHandStepSq)*1000.f;
        case 19:return p.wristSegmentMin<1e9f?p.wristSegmentMin*1000.f:-1.f;
        case 20:return p.wristSegmentMin<1e9f?p.wristSegmentMax*1000.f:-1.f;
        case 21:return p.measured?std::sqrt(p.worldPointMaxSq)*1000.f:-1.f;
        case 22:return p.handN?std::sqrt(p.handPointMaxSq)*1000.f:-1.f;
        default:return -1.f;
    }
}
bool setNativeDrawnPairLocal(uint64_t epoch,unsigned slot,const char* subjectBone,const char* referenceBone,
    bool axisLocal,Vec3 refOrigin,Vec3 refAxis,Vec3 subjectPoint,Vec3 subjectAxis){
    if(slot>=std::size(pairProbes)||epoch!=generation||pairProbeEpoch!=epoch)return false;
    auto& p=pairProbes[slot];if(!p.configured||!finite(subjectPoint)||!finite(subjectAxis))return false;
    const auto copy=[](char (&to)[32],const char* from){std::memset(to,0,sizeof(to));if(from)for(unsigned i=0;i<31&&from[i];++i)to[i]=from[i];};
    copy(p.subjectBone,subjectBone);copy(p.referenceBone,referenceBone);
    if(axisLocal){if(!finite(refOrigin)||!finite(refAxis))return false;p.origin=refOrigin;p.axis=refAxis;}
    p.subjectPoint=subjectPoint;p.subjectAxis=subjectAxis;
    p.hasSubjectAxis=dot(subjectAxis,subjectAxis)>1e-8f;
    resetPair(p);return true;
}
// R37 U2 row 3 fixture probe (read-only): the DRAWN shotgun frame (gun frame bone) against the
// line between this render's two controllers. The reference is taken on the first measured
// render after configuration: the line's direction in the drawn gun frame. Every render: the
// angle between that direction now and the reference (0 = the barrel follows primary ->
// support exactly; roll about the line does not count). Preconditions: the primary
// controller's own turn and the line's turn since the reference.
namespace {
struct AimPairProbe {
    bool configured=false,refSet=false;EntityIdentity gun{};unsigned primary=2,support=2;
    Vec3 ref{},refLine{},refSupport{},drawnBore{},trackedLine{};Matrix refPrimary=identity();
    unsigned renders=0,measured=0,pumpHeld=0,noController=0;float devMax=0,devSum=0,primaryTurnMax=0,lineTurnMax=0,supportTravelMax=0,publishMismatch=0;
} aimProbe;uint64_t aimProbeEpoch=0;
float angleBetweenDeg(Vec3 a,Vec3 b){if(!unit(a)||!unit(b))return -1.f;return std::acos(std::clamp(dot(a,b),-1.f,1.f))*57.2957795f;}
void resetAimWindow(AimPairProbe& p){p.renders=p.measured=p.pumpHeld=p.noController=0;p.devMax=p.devSum=p.primaryTurnMax=p.lineTurnMax=p.supportTravelMax=p.publishMismatch=0;}
}
bool nativePumpControllerLine(uint64_t epoch,unsigned primary,Vec3& line){
    if(primary>1||!epoch||pumpControllers.epoch!=epoch||pumpControllers.render!=anchorRenders)return false;
    const Vec3 v=pumpControllers.line;
    line=primary==0?v:Vec3{-v.x,-v.y,-v.z};
    return true;
}
bool configureNativeAimPairProbe(uint64_t epoch,const EntityIdentity& gun,unsigned primary,unsigned support){
    if(epoch!=generation||primary>1||support>1||primary==support)return false;
    Matrix frame;if(!drawnEntityMatrix(gun,1,frame))return false;
    aimProbeEpoch=epoch;aimProbe=AimPairProbe{};aimProbe.configured=true;aimProbe.gun=gun;aimProbe.primary=primary;aimProbe.support=support;return true;
}
bool resetNativeAimPairProbe(uint64_t epoch){
    if(epoch!=generation||aimProbeEpoch!=epoch||!aimProbe.configured)return false;
    auto& p=aimProbe;
    if(log&&p.renders){static unsigned reports=0;if(reports++<32)
        log("Aim pair probe: renders=%u measured=%u pumpHeld=%u devMaxDeg=%.2f devMeanDeg=%.2f primaryTurnDeg=%.1f lineTurnDeg=%.1f supportTravelMm=%.0f noController=%u publishMismatchMm=%.2f",
            p.renders,p.measured,p.pumpHeld,p.devMax,p.measured?p.devSum/p.measured:0.f,p.primaryTurnMax,p.lineTurnMax,p.supportTravelMax*1000.f,p.noController,p.publishMismatch*1000.f);}
    resetAimWindow(p);return true;
}
float readNativeAimPairProbe(uint64_t epoch,unsigned field){
    if(epoch!=generation||aimProbeEpoch!=epoch||!aimProbe.configured)return -1.f;
    const auto& p=aimProbe;
    switch(field){
        case 0:return float(p.renders);case 1:return float(p.measured);case 2:return p.devMax;case 3:return p.measured?p.devSum/p.measured:0.f;
        case 4:return float(p.pumpHeld);case 5:return p.primaryTurnMax;case 6:return p.lineTurnMax;case 7:return p.supportTravelMax*1000.f;
        case 8:return float(p.noController);case 9:return p.publishMismatch*1000.f;case 10:return p.refSet?1.f:0.f;
        case 11:return p.drawnBore.x;case 12:return p.drawnBore.y;case 13:return p.drawnBore.z;
        case 14:return p.trackedLine.x;case 15:return p.trackedLine.y;case 16:return p.trackedLine.z;
        default:return -1.f;
    }
}
static void measureAimPairProbe(uint64_t epoch,const Matrix* published,unsigned publishedSide){
    if(aimProbeEpoch!=epoch||!aimProbe.configured)return;
    auto& p=aimProbe;++p.renders;
    if(nativePumpDisplayGrip353())++p.pumpHeld;
    if(published&&publishedSide==p.support&&renderControllerFrame[p.support]==anchorRenders){
        const Vec3 d{published->m[3]-renderController[p.support].m[3],published->m[7]-renderController[p.support].m[7],published->m[11]-renderController[p.support].m[11]};
        p.publishMismatch=std::max(p.publishMismatch,std::sqrt(dot(d,d)));
    }
    if(renderControllerFrame[p.primary]!=anchorRenders||renderControllerFrame[p.support]!=anchorRenders){++p.noController;return;}
    Matrix frame;if(!drawnEntityMatrix(p.gun,1,frame))return;
    const Matrix& a=renderController[p.primary];const Matrix& b=renderController[p.support];
    Vec3 line;
    if(!nativePumpControllerLine(epoch,p.primary,line)||!unit(line))return;
    p.trackedLine=line;
    p.drawnBore={-frame.m[0],-frame.m[4],-frame.m[8]};
    const Vec3 local{frame.m[0]*line.x+frame.m[4]*line.y+frame.m[8]*line.z,frame.m[1]*line.x+frame.m[5]*line.y+frame.m[9]*line.z,
                     frame.m[2]*line.x+frame.m[6]*line.y+frame.m[10]*line.z};
    if(!p.refSet){p.ref=local;p.refLine=line;p.refSupport={b.m[3],b.m[7],b.m[11]};p.refPrimary=a;p.refSet=true;}
    const float dev=angleBetweenDeg(local,p.ref);if(dev<0)return;
    ++p.measured;p.devMax=std::max(p.devMax,dev);p.devSum+=dev;
    p.lineTurnMax=std::max(p.lineTurnMax,angleBetweenDeg(line,p.refLine));
    {const Vec3 s{b.m[3]-p.refSupport.x,b.m[7]-p.refSupport.y,b.m[11]-p.refSupport.z};p.supportTravelMax=std::max(p.supportTravelMax,std::sqrt(dot(s,s)));}
    // The primary controller's own rotation since the reference (any axis).
    float tr=0;for(unsigned i=0;i<3;++i)for(unsigned k=0;k<3;++k)tr+=a.m[i*4+k]*p.refPrimary.m[i*4+k];
    p.primaryTurnMax=std::max(p.primaryTurnMax,std::acos(std::clamp((tr-1.f)*.5f,-1.f,1.f))*57.2957795f);
}
// R37 debug 2a item 7 fixture probe (read-only; decision "shots leave from the drawn gun"): while
// armed, every render keeps the gun's frame bone AS DRAWN (j_trench_shotgun / j_revolver, unit
// axes) and the aim reticle billboard as placed that render. The bridge freezes the latest one at
// the moment a shot is permitted (weaponFirePermitted, the native OnUse) and compares the shot's
// projectile rays with it: an independent reference (the drawn skeleton), not the correction the
// shot code itself applies.
namespace {
struct ShotFrameProbe {uint64_t epoch=0;EntityIdentity gun{};bool armed=false,frameOk=false,reticleOk=false;Matrix frame=identity();Vec3 reticle{};uint64_t render=0;} shotFrameProbe;
struct ShotMotionProbe {
    uint64_t epoch=0,start=0;
    unsigned side=0,samples=0,returned=0;
    Matrix neutral=identity(),head=identity();
    float peakAngle=0,returnAngle=0,headAngle=0;
} shotMotionProbe;
float probeAngle(const Matrix& a,const Matrix& b){
    const Matrix d=multiply(inverseRigid(a),b);
    return std::acos(std::clamp((d.m[0]+d.m[5]+d.m[10]-1.f)*.5f,-1.f,1.f))*57.29578f;
}
}
void startShotMotionProbe(uint64_t epoch,unsigned side){
    auto& p=shotMotionProbe;p={};
    if(side>=2||epoch!=generation||!shotFrameProbe.frameOk||!renderHeadRender||
       renderControllerFrame[side]!=shotFrameProbe.render)return;
    p.epoch=epoch;p.side=side;p.start=GetTickCount64();p.head=renderHeadWorld;
    p.neutral=multiply(inverseRigid(renderController[side]),shotFrameProbe.frame);
}
float shotMotionProbeValue(uint64_t epoch,unsigned field){
    const auto& p=shotMotionProbe;
    if(!p.start||p.epoch!=epoch)return -1.f;
    switch(field){
        case 17:return float(p.samples);case 18:return p.peakAngle;
        case 19:return float(p.returned);case 20:return p.returnAngle;
        case 21:return p.headAngle;default:return -1.f;
    }
}
bool armNativeShotProbeFrame(uint64_t epoch,const EntityIdentity& gun){
    if(epoch!=generation)return false;
    shotFrameProbe=ShotFrameProbe{};shotFrameProbe.epoch=epoch;shotFrameProbe.gun=gun;shotFrameProbe.armed=true;return true;
}
static void measureShotProbeFrame(uint64_t epoch){
    auto& p=shotFrameProbe;if(!p.armed||p.epoch!=epoch)return;
    Matrix frame;if(drawnEntityMatrix(p.gun,1,frame)){p.frame=frame;p.frameOk=true;p.render=anchorRenders;}
    auto& motion=shotMotionProbe;
    if(motion.start&&motion.epoch==epoch&&p.render==anchorRenders&&renderControllerFrame[motion.side]==anchorRenders){
        const auto ms=GetTickCount64()-motion.start;
        if(ms<=280){
            const Matrix relative=multiply(inverseRigid(renderController[motion.side]),p.frame);
            const float angle=probeAngle(motion.neutral,relative);
            if(ms<160){++motion.samples;motion.peakAngle=std::max(motion.peakAngle,angle);}
            if(ms>=180){++motion.returned;motion.returnAngle=std::max(motion.returnAngle,angle);}
            if(renderHeadRender==anchorRenders)motion.headAngle=std::max(motion.headAngle,probeAngle(motion.head,renderHeadWorld));
        }
    }
    Vec3 r;p.reticleOk=scriptAimReticleDrawn(epoch,anchorRenders,r);if(p.reticleOk)p.reticle=r;
}
bool readNativeShotProbeFrame(uint64_t epoch,Matrix& frame,Vec3& reticle,bool& reticleOk,uint64_t& age){
    const auto& p=shotFrameProbe;if(!p.armed||p.epoch!=epoch||!p.frameOk)return false;
    frame=p.frame;reticle=p.reticle;reticleOk=p.reticleOk;age=anchorRenders-p.render;return true;
}
// R37 debug 2d row 17 fixture probe (read-only; user on 1421: the round "almost penetrates the
// cylinder for a millisecond", the insertion pose flickers). Every render, the round AS DRAWN (the
// aligned/seating display mesh a held latch drew this render, else the round held by the loading hand
// at its drawn model pose: physics x this render's held correction) in the frame of the gun's DRAWN
// bone (j_cylinder, unit axes) against chamber axes, hole radii and the cylinder solid the fixture
// derives from the gun's mesh (insertion_probe.h). Counts: renders, measured, on a latch (aligned),
// lateral and angle on aligned renders, penetration on every measured render.
namespace {
struct InsertionProbe {
    uint64_t epoch=0;EntityIdentity gun{};char bone[32]{};unsigned gunSide=2,roundSide=2,kind=0;bool configured=false;
    InsertionAxis axes[8];unsigned axisCount=0;Vec3 cylCentre{},cylAxis{1,0,0};float cylOuter=0;
    Vec3 roundOrigin{},roundAxis{1,0,0};InsertionSample samples[12];unsigned sampleCount=0;
    unsigned renders=0,measured=0,aligned=0,free=0,noReference=0,penetrating=0,alignedPenetrating=0;int lastAxis=-1;
    float lateralMax=0,angleMax=0,penetrationMax=0,alignedPenetrationMax=0,alongMin=1e9f,alongMax=-1e9f,freePenetrationMax=0;
    Matrix worstRender{};
} insertionProbe;
void resetInsertionWindow(InsertionProbe& p){
    p.renders=p.measured=p.aligned=p.free=p.noReference=p.penetrating=p.alignedPenetrating=0;p.lastAxis=-1;
    p.lateralMax=p.angleMax=p.penetrationMax=p.alignedPenetrationMax=p.freePenetrationMax=0;p.alongMin=1e9f;p.alongMax=-1e9f;
}
}
bool configureNativeInsertionProbe(uint64_t epoch,unsigned gunSide,unsigned roundSide,unsigned kind,const EntityIdentity& gun,const char* bone){
    if(epoch!=generation||gunSide>1||roundSide>1||kind>1||gun.isInvalid()||!bone||!bone[0])return false;
    auto& p=insertionProbe;p=InsertionProbe{};p.epoch=epoch;p.gun=gun;p.gunSide=gunSide;p.roundSide=roundSide;p.kind=kind;
    for(unsigned i=0;i<31&&bone[i];++i)p.bone[i]=bone[i];
    p.configured=true;resetInsertionWindow(p);return true;
}
bool addNativeInsertionProbeAxis(uint64_t epoch,Vec3 origin,Vec3 dir,Vec3 params){
    auto& p=insertionProbe;
    if(!p.configured||p.epoch!=epoch||p.axisCount>=8||!finite(origin)||!finite(dir)||!finite(params))return false;
    p.axes[p.axisCount++]={origin,dir,params.x,params.y,params.z};return true;
}
bool setNativeInsertionProbeShape(uint64_t epoch,Vec3 cylCentre,Vec3 cylAxis,float cylOuter,Vec3 roundOrigin,Vec3 roundAxis){
    auto& p=insertionProbe;
    if(!p.configured||p.epoch!=epoch||!finite(cylCentre)||!finite(cylAxis)||!std::isfinite(cylOuter)||!finite(roundOrigin)||!finite(roundAxis))return false;
    p.cylCentre=cylCentre;p.cylAxis=cylAxis;p.cylOuter=cylOuter;p.roundOrigin=roundOrigin;p.roundAxis=roundAxis;return true;
}
bool addNativeInsertionProbeSample(uint64_t epoch,float s,float r){
    auto& p=insertionProbe;
    if(!p.configured||p.epoch!=epoch||p.sampleCount>=12||!std::isfinite(s)||!std::isfinite(r))return false;
    p.samples[p.sampleCount++]={s,r};return true;
}
static void measureInsertionProbe(uint64_t epoch){
    auto& p=insertionProbe;
    if(!p.configured||p.epoch!=epoch||!p.axisCount||!p.sampleCount)return;
    ++p.renders;
    Matrix ref;if(!drawnFrameOf(p.gun,0,p.bone,ref)){++p.noReference;return;}
    Matrix round;bool latched=false;
    const auto& d=heldLatchDrawn[p.gunSide];
    if(d.set&&d.render==anchorRenders&&affineMatrix(d.matrix)){round=d.matrix;latched=true;}
    else{
        Matrix model;
        if(!readNativeHeldRoundModelPose(epoch,p.roundSide,p.kind,model))return;
        round=multiply(nativeHeldDrawnCorrection(epoch,p.roundSide),model);
    }
    // The round mesh's own frame may carry a unit scale; take its rigid part (unit axes).
    for(unsigned c=0;c<3;++c){
        const float n=std::sqrt(round.m[c]*round.m[c]+round.m[4+c]*round.m[4+c]+round.m[8+c]*round.m[8+c]);
        if(!(n>1e-6f)||!std::isfinite(n))return;
        round.m[c]/=n;round.m[4+c]/=n;round.m[8+c]/=n;
    }
    const Matrix toRef=inverseAffine(ref);
    const Matrix inRef=multiply(toRef,round);
    const Vec3 o=transform(inRef,p.roundOrigin);
    const Vec3 a{inRef.m[0]*p.roundAxis.x+inRef.m[1]*p.roundAxis.y+inRef.m[2]*p.roundAxis.z,
                 inRef.m[4]*p.roundAxis.x+inRef.m[5]*p.roundAxis.y+inRef.m[6]*p.roundAxis.z,
                 inRef.m[8]*p.roundAxis.x+inRef.m[9]*p.roundAxis.y+inRef.m[10]*p.roundAxis.z};
    const auto m=measureInsertion(p.axes,p.axisCount,p.cylCentre,p.cylAxis,p.cylOuter,o,a,p.samples,p.sampleCount);
    if(!m.valid)return;
    if(latched && (!p.aligned || m.penetration>p.alignedPenetrationMax))p.worstRender=inRef;
    ++p.measured;
    p.penetrationMax=std::max(p.penetrationMax,m.penetration);
    if(m.penetration>.0005f)++p.penetrating;
    if(latched){
        ++p.aligned;p.lastAxis=m.axis;
        p.lateralMax=std::max(p.lateralMax,m.lateral);p.angleMax=std::max(p.angleMax,m.angleDeg);
        p.alignedPenetrationMax=std::max(p.alignedPenetrationMax,m.penetration);if(m.penetration>.0005f)++p.alignedPenetrating;
        p.alongMin=std::min(p.alongMin,m.along);p.alongMax=std::max(p.alongMax,m.along);
    } else {++p.free;p.freePenetrationMax=std::max(p.freePenetrationMax,m.penetration);}
}
// Fields: 0 renders, 1 measured, 2 aligned (latched display) renders, 3 lateral max on aligned
// renders (mm), 4 angle max on aligned renders (deg), 5 penetration max (mm, every measured render),
// 6 renders with penetration > 0.5 mm, 7 penetration max on aligned renders (mm), 8 renders on the
// held round (not yet aligned), 9 chamber of the last aligned render, 10/11 along min/max on aligned
// renders (mm), 12 renders without the reference bone, 13 penetration max on held-round renders (mm),
// 14 aligned renders with penetration > 0.5 mm.
float readNativeInsertionProbe(uint64_t epoch,unsigned field){
    const auto& p=insertionProbe;if(!p.configured||p.epoch!=epoch)return -1.f;
    switch(field){
        case 0:return float(p.renders);case 1:return float(p.measured);case 2:return float(p.aligned);
        case 3:return p.lateralMax*1000.f;case 4:return p.angleMax;case 5:return p.penetrationMax*1000.f;
        case 6:return float(p.penetrating);case 7:return p.alignedPenetrationMax*1000.f;case 8:return float(p.free);
        case 9:return float(p.lastAxis);case 10:return p.aligned?p.alongMin*1000.f:0.f;case 11:return p.aligned?p.alongMax*1000.f:0.f;
        case 12:return float(p.noReference);case 13:return p.freePenetrationMax*1000.f;case 14:return float(p.alignedPenetrating);
        default:return -1.f;
    }
}
bool resetNativeInsertionProbe(uint64_t epoch){
    auto& p=insertionProbe;if(!p.configured||p.epoch!=epoch)return false;
    if(log&&p.renders){static unsigned reports=0;if(reports++<24){
        log("Insertion probe: renders=%u measured=%u aligned=%u lateralMaxMm=%.3f angleMaxDeg=%.3f penetrationMaxMm=%.3f penetrating=%u alignedPenetrationMm=%.3f free=%u freePenetrationMm=%.3f chamber=%d noReference=%u",
            p.renders,p.measured,p.aligned,p.lateralMax*1000.f,p.angleMax,p.penetrationMax*1000.f,p.penetrating,p.alignedPenetrationMax*1000.f,
            p.free,p.freePenetrationMax*1000.f,p.lastAxis,p.noReference);
        if(p.aligned){
            const auto& m=p.worstRender.m;
            log("Insertion probe worst aligned render: measured=%u boundMm=%.6f local=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g",
                p.aligned,p.alignedPenetrationMax*1000.f,m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[8],m[9],m[10],m[11]);
        }
    }}
    resetInsertionWindow(p);return true;
}
// R37 U2 row 9 fixture probe (read-only; user on 1421: "hands phase through the chair"): the DRAWN
// finger links (each phalanx origin and tip from the drawn bones, +0x7c) of both hands against a
// dynamic body's authored collision boxes (given by the fixture from the .ent, body-local) at the
// body's DRAWN matrix (HPL +0x48, including any held render shift), every render. Reports the
// deepest penetration per hand, split by whether that hand holds a body at the time.
namespace {
struct InsideBox {Vec3 centre{},half{},x{1,0,0},y{0,1,0},z{0,0,1};};
struct InsideProbe {
    struct Steady {
        bool have=false,capturedRelease=false;unsigned samples=0;float maxStep=0;
        Matrix chair{},controller{},physical{};Vec3 wrist{};
    } steady[2];
    uint64_t epoch=0;void* body=nullptr;InsideBox boxes[16];unsigned count=0;
    bool trackObject=false,haveObject=false;Matrix objectStart{};float objectExcursion=0;
    unsigned renders[2]{},measured[2]{},deep[2]{},deepHeld[2]{},deepFree[2]{};float maxFree[2]{},maxHeld[2]{},minGap[2]{9.f,9.f};int worstLink[2]{-1,-1};
} insideProbe;
}
bool configureNativeInsideProbe(uint64_t epoch,void* body){
    if(epoch!=generation)return false;
    insideProbe=InsideProbe{};if(!body)return true;
    insideProbe.epoch=epoch;insideProbe.body=body;return true;
}
bool addNativeInsideProbeBox(uint64_t epoch,Vec3 centre,Vec3 half,Vec3 x,Vec3 y){
    auto& p=insideProbe;if(epoch!=generation||p.epoch!=epoch||!p.body||p.count>=16||!finite(centre)||!finite(half)||!unit(x))return false;
    y=subtract(y,Vec3{x.x*dot(y,x),x.y*dot(y,x),x.z*dot(y,x)});if(!unit(y))return false;
    p.boxes[p.count++]={centre,half,x,y,cross(x,y)};return true;
}
float readNativeInsideProbe(uint64_t epoch,unsigned side,unsigned field,bool reset){
    auto& p=insideProbe;if(epoch!=generation||p.epoch!=epoch||side>1)return -1.f;
    float v=-1.f;
    if(field==10){
        if(reset){p.trackObject=true;p.haveObject=false;p.objectExcursion=0;}
        return p.haveObject?p.objectExcursion*1000.f:-1.f;
    }
    if(field==11)return float(p.steady[side].samples);
    if(field==12)return p.steady[side].maxStep*1000.f;
    switch(field){
        case 0:v=float(p.renders[side]);break;case 1:v=float(p.measured[side]);break;case 2:v=p.maxFree[side]*1000.f;break;
        case 3:v=p.maxHeld[side]*1000.f;break;case 4:v=float(p.deep[side]);break;case 5:v=float(p.deepFree[side]);break;
        case 6:v=float(p.deepHeld[side]);break;case 7:v=float(p.worstLink[side]);break;case 8:v=float(p.count);break;case 9:v=p.minGap[side]*1000.f;break;default:break;
    }
    if(reset){
        if(log&&p.renders[side]){static unsigned reports=0;if(reports++<48)log("Drawn hand inside probe: side=%u renders=%u measured=%u maxFreeMm=%.1f maxHeldMm=%.1f deep=%u (free %u, held %u) worstLink=%d closestOutsideMm=%.1f boxes=%u",
            side,p.renders[side],p.measured[side],p.maxFree[side]*1000.f,p.maxHeld[side]*1000.f,p.deep[side],p.deepFree[side],p.deepHeld[side],p.worstLink[side],p.minGap[side]*1000.f,p.count);}
        p.renders[side]=p.measured[side]=p.deep[side]=p.deepHeld[side]=p.deepFree[side]=0;p.maxFree[side]=p.maxHeld[side]=0;p.minGap[side]=9.f;p.worstLink[side]=-1;
        p.steady[side]={};
    }
    return v;
}
static void measureInsideProbe(uint64_t epoch){
    auto& p=insideProbe;if(p.epoch!=epoch||!p.body||!p.count||epoch!=generation)return;
    Matrix body;std::memcpy(&body,static_cast<unsigned char*>(p.body)+0x48,sizeof(body));
    // tr-twohandprop on 1432: no render measured. The chair body's matrix carries its authored
    // body scale (0.75 in the .ent); the box data are in the body's rigid frame: normalise the axes.
    for(unsigned c=0;c<3;++c){
        const float n=std::sqrt(body.m[c]*body.m[c]+body.m[4+c]*body.m[4+c]+body.m[8+c]*body.m[8+c]);
        if(!(n>1e-6f)||!std::isfinite(n))return;
        body.m[c]/=n;body.m[4+c]/=n;body.m[8+c]/=n;
    }
    if(!rigidifyNearRigid(body)){static unsigned reports=0;if(log&&reports++<4)log("Drawn hand inside probe: body matrix not rigid");return;}
    const Matrix toBody=inverseRigid(body);
    if(p.trackObject){
        if(!p.haveObject){p.objectStart=body;p.haveObject=true;}
        for(unsigned i=0;i<p.count;++i){
            const auto point=p.boxes[i].centre;
            const auto travel=subtract(transform(body,point),transform(p.objectStart,point));
            p.objectExcursion=std::max(p.objectExcursion,std::sqrt(dot(travel,travel)));
        }
    }
    for(unsigned side=0;side<2;++side){
        ++p.renders[side];
        if(!presentShown[side]||!meshes[side])continue;
        const auto& fit=metricHandFits[physicalHands[side].fit];
        float depth=0;int link=-1;bool any=false;
        for(unsigned i=0;i<19;++i){
            if(!fingerNodes[side][i])continue;
            Matrix world;std::memcpy(&world,static_cast<unsigned char*>(fingerNodes[side][i])+0x7c,sizeof(world));
            if(!affineMatrix(world))continue;any=true;
            const Vec3 points[2]{Vec3{world.m[3],world.m[7],world.m[11]},transform(world,fit.fingers[i].tip)};
            for(const Vec3& w:points){
                const Vec3 q=transform(toBody,w);
                for(unsigned b=0;b<p.count;++b){
                    const auto& box=p.boxes[b];const Vec3 r=subtract(q,box.centre);
                    const float dx=box.half.x-std::fabs(dot(r,box.x)),dy=box.half.y-std::fabs(dot(r,box.y)),dz=box.half.z-std::fabs(dot(r,box.z));
                    const float d=std::min(dx,std::min(dy,dz));
                    if(d>depth){depth=d;link=int(i);}
                    // positive control: the closest approach of any link point to the boxes from outside
                    const float ox=std::max(0.f,-dx),oy=std::max(0.f,-dy),oz=std::max(0.f,-dz);
                    p.minGap[side]=std::min(p.minGap[side],std::sqrt(ox*ox+oy*oy+oz*oz));
                }
            }
        }
        if(!any)continue;
        ++p.measured[side];
        const bool held=nativeHeldGripTicket(epoch,side)!=0;
        auto& steady=p.steady[side];
        if(held || renderControllerFrame[side]!=anchorRenders || !rigidMatrix(renderPhysical[side]))steady.have=false;
        else {
            auto still=[](const Matrix& a,const Matrix& b){
                const Vec3 refs[]={{0,0,0},{.15f,0,0},{0,.15f,0}};
                for(const auto ref:refs){const auto d=subtract(transform(a,ref),transform(b,ref));if(dot(d,d)>.0005f*.0005f)return false;}
                return true;
            };
            const auto wrist=transform(presentRoot[side],{});
            const auto clearance=subtract(wrist,transform(renderPhysical[side],{}));
            if(side==0 && !steady.capturedRelease && dot(clearance,clearance)>.035f*.035f &&
               lastChairCapture.epoch==epoch && lastChairCapture.phase==3){
                chairCapture[side]={epoch,6,lastChairCapture.mesh};
                captureChairRender(epoch,side,meshes[side]);steady.capturedRelease=true;
            }
            if(steady.have && still(steady.chair,body) && still(steady.controller,renderController[side]) &&
               still(steady.physical,renderPhysical[side])){
                const auto d=subtract(wrist,steady.wrist);
                ++steady.samples;steady.maxStep=std::max(steady.maxStep,std::sqrt(dot(d,d)));
            }
            steady.have=true;steady.chair=body;steady.controller=renderController[side];steady.physical=renderPhysical[side];steady.wrist=wrist;
        }
        float& worst=held?p.maxHeld[side]:p.maxFree[side];
        if(depth>worst){
            if(!held && depth>.015f && worst<=.015f && lastChairCapture.epoch==epoch && lastChairCapture.phase){
                chairCapture[side]={epoch,5,lastChairCapture.mesh};
                captureChairRender(epoch,side,meshes[side]);
                if(log)log("Chair release depth: side=%u link=%d depthMM=%.2f render=%llu",side,link,depth*1000.f,anchorRenders);
            }
            if(log && depth>.002f && (worst<=.002f || depth>worst+.005f)){
                log("Chair pressure sample: side=%u depthMm=%.2f link=%d path=%c weight=%.3f reason=%d drawn=%.3f,%.3f,%.3f physical=%.3f,%.3f,%.3f",
                    side,depth*1000.f,link,presentPath[side],presentWeight[side],nativeHandFreeReason[side],
                    presentRoot[side].m[3],presentRoot[side].m[7],presentRoot[side].m[11],
                    renderPhysical[side].m[3],renderPhysical[side].m[7],renderPhysical[side].m[11]);
            }
            worst=depth;p.worstLink[side]=link;
        }
        if(depth>.015f){++p.deep[side];++(held?p.deepHeld[side]:p.deepFree[side]);}
    }
}
bool resetNativeDrawnPairProbe(uint64_t epoch,unsigned slot){
    if(slot>=std::size(pairProbes)||epoch!=generation||pairProbeEpoch!=epoch)return false;
    auto& p=pairProbes[slot];
    if(log&&p.configured&&p.renders){static unsigned reports=0;if(reports++<48)
        log("Drawn pair probe: slot=%u reticle=%d renders=%u measured=%u lateralMaxMm=%.2f alongMm=%.1f..%.1f extentMm=%.2f handExtentMm=%.2f refused=%.0f angleDeg=%.2f..%.2f",
            slot,int(p.reticle),p.renders,p.measured,p.lateralMax*1000.f,p.measured?p.alongMin*1000.f:0.f,p.measured?p.alongMax*1000.f:0.f,
            readNativeDrawnPairProbe(epoch,slot,5),readNativeDrawnPairProbe(epoch,slot,6),readNativeDrawnPairProbe(epoch,slot,7),
            readNativeDrawnPairProbe(epoch,slot,9),readNativeDrawnPairProbe(epoch,slot,8));
        // Debug pass 1 (r37a: zone "drift" 264-1188 mm): which of subject / reference moved.
        if(p.measured&&reports<=48){Matrix held;const bool h=readNativeHeldNewton(epoch,1,held);
            log("Drawn pair probe positions: slot=%u subject=(%.3f,%.3f,%.3f)->(%.3f,%.3f,%.3f) reference=(%.3f,%.3f,%.3f)->(%.3f,%.3f,%.3f) heldRight=%d (%.3f,%.3f,%.3f)",
                slot,p.firstSubject.x,p.firstSubject.y,p.firstSubject.z,p.lastSubject.x,p.lastSubject.y,p.lastSubject.z,
                p.firstReference.x,p.firstReference.y,p.firstReference.z,p.lastReference.x,p.lastReference.y,p.lastReference.z,
                int(h),h?held.m[3]:0.f,h?held.m[7]:0.f,h?held.m[11]:0.f);
            if(p.handN)log("Drawn pair probe hand: slot=%u hand=%u renders=%u onHeld=%u heldReadable=%u first=(%.4f,%.4f,%.4f) last=(%.4f,%.4f,%.4f)",
                slot,p.hand,p.handN,p.onHeldN,p.heldOkN,p.handFirst.x,p.handFirst.y,p.handFirst.z,p.handLast.x,p.handLast.y,p.handLast.z);}}
    resetPair(p);return true;
}
// A published hint or passive proximity preview cannot resize an ungripped
// hand. Use the ownership and the actual pose chosen by the last presentation.
static uint64_t authoredScaleEpoch[2]{},authoredScaleRender[2]{};
float observedHandMeshScale(uint64_t epoch,unsigned side){
    if(epoch!=generation||side>1||!meshes[side]||!presentShown[side])return 0;
    Matrix drawn;std::memcpy(&drawn,static_cast<const char*>(meshes[side])+0x88,sizeof(drawn));
    const Vec3 axis{drawn.m[0],drawn.m[4],drawn.m[8]};
    return std::sqrt(dot(axis,axis));
}
bool authoredScaleHand(uint64_t epoch,unsigned side){
    return side<2 && epoch && generation==epoch && (nativeHandToolActive(side)||
        (authoredScaleEpoch[side]==epoch && authoredScaleRender[side]==anchorRenders));
}
void renderNativeHands(const XrRuntime& xr,const Matrix& worldFromLocal,uint64_t epoch) {
    PerfScope perf(Perf::RenderHands);
    AnchorRenderScope anchorScope;
    setNativeHandDisplayTime(xr.shouldRender()?xr.displayTime():0);
    // R88i P1 #9 (hold_freeze.h): while a headset input loss keeps holds (also while the returned input still
    // waits for its neutral observation, world interaction off), nothing is sampled, driven or presented;
    // the hands of kept holds stay leased (hidden), every other hand is retired as before.
    const bool inputGap=!probe&&ready()&&epoch==generation&&holdFreezeActive(epoch);
    if(!ready()||epoch!=generation||!xr.shouldRender()||!xr.headValid()||(!probe&&!xr.focused())||inputGap) {
        for(unsigned side=0;side<2;++side){
            if(inputGap&&inputGapRetainsHand(epoch,side))continue;
            gripFallback[side].reset();palmFallback[side].reset();physicalHands[side].rootSource.reset();
        }
        for(auto& anchorEpoch:latchAnchorEpoch)anchorEpoch=0;
        endDisplayLatchRender();
        if(inputGap)suspendNativePhysicalHandsForInputGap();else suspendNativePhysicalHands();
        hideNativeHands();return;
    }
    const float probeCurl=poseProbe?float((GetTickCount64()/2000)%3)*.5f:0.f;
    // R37 U5 row 13: the headset as drawn this render (head-framed grip zones, fixture probes).
    {const auto& h=xr.headPose();Matrix head;
     if(poseMatrix({h.orientation.x,h.orientation.y,h.orientation.z,h.orientation.w},point(h.position),head)){
         renderHeadWorld=multiply(worldFromLocal,gameplayMetric.trackingPose(head));if(rigidMatrix(renderHeadWorld))renderHeadRender=anchorRenders;}}
    visible(itemProbeMesh,false);
    // R23b: the hand driving a two-hand item renders first; the other hand on
    // that item then reuses its held render correction.
    const unsigned firstSide=nativeHeldRenderFirstSide(epoch);
    bool pairCandidate[2]{};
    Matrix pairTargets[2]{};
    unsigned revolverPreviewSide=2;
    Matrix revolverPreviewFingers[19]{};
    // R37 U2 row 3: the slide hand renders after the gun hand, but the gun is drawn aimed at the
    // slide hand's controller THIS render: its controller-root pose (the authored-tool route the
    // pump hand uses below: grip x controller reference) is published first.
    pumpControllers={};
    if(!probe && (nativeHeldGripTicket(epoch,0)||nativeHeldGripTicket(epoch,1))){
        const auto& l=xr.hand(0);const auto& r=xr.hand(1);
        if(l.gripValid && r.gripValid){
            const Vec3 delta=subtract(point(r.grip.position),point(l.grip.position));
            const Vec3 line=rotateVector(worldFromLocal,gameplayMetric.toWorldUnits(delta));
            if(finite(line))pumpControllers={epoch,anchorRenders,line};
        }
    }
    Matrix aimSupport;bool aimSupportValid=false,comparableSupport=false;
    {const unsigned s=nativePumpDisplaySide();
     if(s<2&&!probe&&meshes[s]){
         const auto& input=xr.hand(s);Matrix grip;
         if(input.gripValid&&poseMatrix({input.grip.orientation.x,input.grip.orientation.y,input.grip.orientation.z,input.grip.orientation.w},
                point(input.grip.position),grip)){
             aimSupport=multiply(worldFromLocal,multiply(gameplayMetric.trackingPose(grip),multiply(controllerHandReference[s],inverseReference[s])));
             aimSupportValid=rigidMatrix(aimSupport);
             if(aimSupportValid)setNativeTwoHandAimSupport(epoch,aimSupport);
         }
     }}
    for(unsigned pass=0;pass<2;++pass) {
        const unsigned side=pass^firstSide;
        presentShown[side]=false;presentUnwarmed[side]=false;presentWeight[side]=-1;presentPath[side]=0;scriptRootDrawn[side].set=false;
        presentHeld[side]=-1;presentShifted[side]=false;
        presentSettling[side]=presentLimited[side]=false;
        void* mesh=meshes[side];if(!mesh)continue;
        const bool traceSegments278=privatePhysicalRoundSourceFrame();
        uint64_t segmentStart278=GetTickCount64();
        const auto segment278=[&](const char* label){
            if(!traceSegments278)return;
            const auto now=GetTickCount64();static unsigned reports=0;
            if(now>=segmentStart278&&now-segmentStart278>20&&reports++<32)
                log("Hand render segment278: side=%u phase=%s milliseconds=%llu tool=%u held=%llu",side,label,
                    static_cast<unsigned long long>(now-segmentStart278),static_cast<unsigned>(physicalHands[side].tool),
                    static_cast<unsigned long long>(nativeHeldGripTicket(epoch,side)));
            segmentStart278=now;
        };
        Matrix localFrame{};bool valid=false;unsigned source=0;
        if(probe) {
            Matrix head{};const auto& pose=xr.headPose();
            if(poseMatrix({pose.orientation.x,pose.orientation.y,pose.orientation.z,pose.orientation.w},point(pose.position),head)) {
                float x=side==0?-.18f:.18f;
                float across=side==0?.025f:-.025f;
                // Explicit synthetic probe, never used as a tracking fallback.
                valid=palmFrame(transform(head,{x,-.18f,-.4f}),transform(head,{x+across,-.18f,-.46f}),
                                transform(head,{x,-.18f,-.47f}),transform(head,{x-across,-.18f,-.46f}),localFrame);
            }
        } else {
            const auto& hand=xr.hand(side);
            Matrix grip,aim,effectiveGrip,anatomical;bool viaAim=false,viaGrip=false;
            const auto asMatrix=[&](const XrPosef& pose,Matrix& result){return poseMatrix(
                {pose.orientation.x,pose.orientation.y,pose.orientation.z,pose.orientation.w},point(pose.position),result);};
            const bool gripValid=hand.gripValid&&asMatrix(hand.grip,grip);
            const bool aimValid=hand.aimValid&&asMatrix(hand.aim,aim);
            const bool effective=gripFallback[side].sample(xr.inputGeneration(),xr.displayTime(),xr.focused(),
                gripValid?&grip:nullptr,aimValid?&aim:nullptr,effectiveGrip,viaAim);
            viaAim=viaAim||hand.gripFromAim;
            bool anatomicalValid=false;
            if(hand.jointPosesValid) {
                anatomicalValid=palmFrame(point(hand.joints[XR_HAND_JOINT_WRIST_EXT].pose.position),
                                point(hand.joints[XR_HAND_JOINT_INDEX_PROXIMAL_EXT].pose.position),
                                point(hand.joints[XR_HAND_JOINT_MIDDLE_PROXIMAL_EXT].pose.position),
                                point(hand.joints[XR_HAND_JOINT_LITTLE_PROXIMAL_EXT].pose.position),anatomical);
            }
            // Prefer simultaneous skeletal observations. Controller-only startup
            // uses S26FM's authored alignment transferred through each rig's
            // anatomical landmarks, without copying Simon's mesh orientation.
            // Do not let reconstructed aim poses update anatomical calibration.
            valid=palmFallback[side].sample(xr.inputGeneration(),xr.displayTime(),xr.focused(),
                anatomicalValid?&anatomical:nullptr,(effective&&(!anatomicalValid||!viaAim))?&effectiveGrip:nullptr,
                localFrame,viaGrip,&controllerHandReference[side]);
            source=valid?(viaGrip?(palmFallback[side].observedCalibration()?(viaAim?3u:2u):(viaAim?5u:4u)):1u):0u;
        }
        Matrix model=multiply(worldFromLocal,gameplayMetric.trackingPose(multiply(localFrame,inverseReference[side])));
        Matrix heldSeatRoot{};
        valid=valid&&rigidMatrix(model);
        // R87 (user on 1783: tracking hiccups and lag dropped held objects): a missing tracked pose
        // while this hand owns a native hold of a non-gun item is a gap. The hand body, its owned
        // press and the hold are kept: nothing is sampled, driven, presented anew or released here,
        // and the hold waits in stepGameplayHolds (freezeHeldGap) until the pose returns. A sampled
        // open grip or native authority (epoch, interaction, owner) still ends it.
        // R87 S3 (audit of 1787): a PHYSICALLY held gun (primary grip) takes the same wait. The
        // retained-source route below requires no native hold (retainPhysicalGunPresentation), so a
        // held gun reached the !valid releasePhysical at the end of this loop and was dropped. The
        // two-hand support grips (revolver support, shotgun slide) keep their own continuity release.
        // R87 S1: with the analog input still live, a grip opened during the gap is the player letting
        // go (releaseNativeHeldGripWithoutPose; sticky holds stay closed).
        if(!valid&&!probe&&physicalHands[side].ticket&&nativeHeldGripTicket(epoch,side)!=0&&
           physicalHands[side].tool!=HandTool::RevolverSupport&&physicalHands[side].tool!=HandTool::ShotgunPump){
            static unsigned gapReports=0;static uint64_t gapLast[2]{};
            const auto gapNow=GetTickCount64();
            if(log&&gapReports<24&&gapNow-gapLast[side]>=1000){++gapReports;gapLast[side]=gapNow;
                log("Held tracking gap: side=%u tool=%u ownerBound=%d hold kept (no pose sample)",side,
                    static_cast<unsigned>(physicalHands[side].tool),int(physicalHands[side].gunOwnerBound));}
            const auto& gapInput=xr.hand(side);
            if(xr.focused()&&gapInput.squeezeActive&&gapInput.triggerActive&&std::isfinite(gapInput.squeeze))
                releaseNativeHeldGripWithoutPose(physicalHands[side].ticket,xr.inputGeneration(),xr.displayTime(),
                    stickyGripSqueeze(side,gapInput.squeeze));
            continue;
        }
        int requestedTool=probe?0:scriptHandTool(epoch,side);
        unsigned displayKind=2;EntityIdentity displayItem;
        const bool foreignHeld=nativeHeldGripTicket(epoch,side)!=0;
        const bool displayGun=!probe&&scriptGunDisplayOwner(epoch,displayKind,displayItem)&&
            physicalGunSide(epoch,displayKind)==side&&(!foreignHeld||
                nativeWeaponGripPresented(epoch,side,physicalHands[side].ticket,displayItem,displayKind));
        if(displayGun)requestedTool=static_cast<int>(displayKind+1);
        else if(physicalHands[side].gunOwnerBound||requestedTool==1||requestedTool==2){
            if(foreignHeld){
                // A missing script publication is not a release edge. Keep
                // sampling/driving the original hand while the owner resumes.
                // This does not publish a gun or grant its actions.
                const auto retainedTool=physicalHands[side].tool;
                requestedTool=nativeWeaponGripInput(epoch,side,physicalHands[side].ticket)&&
                    (retainedTool==HandTool::Revolver||retainedTool==HandTool::Shotgun)?
                    static_cast<int>(retainedTool):static_cast<int>(HandTool::Free);
            }
            else if(valid && physicalHands[side].tool==HandTool::Shotgun &&
                    nativeForeEndGrip(epoch,1-side,physicalHands[1-side].ticket)){
                // The stock was released into a live hold on the fore-end.
                // Newton has already moved this hand out of the receiver.
                // Drop its display ownership and let the free-hand shape
                // replace the old shape at that collision-tested location.
                auto& released=physicalHands[side];
                released.gunOwnerBound=false;released.gunOwner={};
                released.gunDisplayPositioned=released.gunLogicAligned=false;
                requestedTool=static_cast<int>(HandTool::Free);
            }else {releasePhysical(side,__LINE__);physicalHands[side].rootSource.reset();visible(mesh,false);continue;}
        }
        if(foreignHeld&&nativeWeaponGripInput(epoch,side,physicalHands[side].ticket)&&
           (physicalHands[side].tool==HandTool::Revolver||physicalHands[side].tool==HandTool::Shotgun||
            physicalHands[side].tool==HandTool::RevolverSupport))
            requestedTool=static_cast<int>(physicalHands[side].tool);
        if(requestedTool<0&&valid&&foreignHeld&&!inventorySources[side].grant.token()) {
            // A pausing native hint stops script pose publications. Expiry
            // cannot retire the original physical grip before authored-pose
            // adoption has completed. Retain only the already accepted tool;
            // this does not publish a gun, adopt articulation or grant actions.
            const auto* state=scriptLifecycle();
            if(state&&state->epoch==epoch&&bvr_world_interaction_enabled(state)&&
               nativeOwnedWeaponFrameKind(epoch,side,physicalHands[side].ticket)<2)
                requestedTool=static_cast<int>(physicalHands[side].tool);
        }
        // R88j (hold_freeze.h mechanism records): the first renders after a headset input loss, before the owning script
        // republishes this hand's tool (its publication is older than the loss), a mechanism grip the freeze kept keeps
        // its tool (the slide its pump grip, a wheel or plunger hand its bar grip) instead of reading the stale
        // publication as a release (releasePhysical below). Bounded by the settling window.
        // (r88k1855a: the loss's controller-snapshot clear resets toolFrames, so the stale publication reads 0, not -1.)
        if(requestedTool<=0&&!probe&&!foreignHeld&&holdFreezeMechanismSettling(epoch,side))
            requestedTool=nativePumpGripInput136(epoch,side,physicalHands[side].ticket)?static_cast<int>(HandTool::ShotgunPump):
                static_cast<int>(physicalHands[side].tool);
        if(nativeForeEndGrip(epoch,side,physicalHands[side].ticket))requestedTool=static_cast<int>(HandTool::ShotgunPump);
        // R35: the slide grip is display-only. A pump tool still requested for a frame after
        // that grip ended (the script's last sample) must not rebuild the free hand into the
        // pump shape (r35a tr-pumpflick: a new body was leased at the release).
        else if(requestedTool==static_cast<int>(HandTool::ShotgunPump)&&nativePumpDisplayCarrier353()&&
                !nativePumpGripInput136(epoch,side,physicalHands[side].ticket))requestedTool=static_cast<int>(HandTool::Free);
        requestedTool=inventorySourceHandTool(side,requestedTool);
        const auto retained=foreignHeld&&requestedTool==0 ?
            nativeRetainedAcquisitionTool(epoch,side,physicalHands[side].ticket):0u;
        if(retained)requestedTool=static_cast<int>(retained);
        if(privatePhysicalRoundSourceFrame()){
            static bool wasHeld579[2]{};static unsigned reports579[2]{};
            if(wasHeld579[side]&&!foreignHeld&&(physicalHands[side].tool==HandTool::RevolverRound||physicalHands[side].tool==HandTool::ShotgunRound))reports579[side]=12;
            wasHeld579[side]=foreignHeld;
            if(reports579[side]){
                --reports579[side];
                log("Ammo release presenter579: side=%u requested=%d applied=%u pending=%llu phase=%u foreign=%d valid=%d",
                    side,requestedTool,unsigned(physicalHands[side].tool),static_cast<unsigned long long>(inventorySources[side].grant.token()),
                    unsigned(inventorySources[side].grant.phase()),foreignHeld,valid);
            }
        }

        const HandTool tool=requestedTool>0?static_cast<HandTool>(requestedTool):HandTool::Free;
        if(requestedTool<0){releasePhysical(side,__LINE__);physicalHands[side].rootSource.reset();visible(mesh,false);continue;}
        // A physical weapon inherits its acquisition palm frame. Changing to
        // controller-only source6 here would retire the very lease just staged.
        // Actual tracking-source changes still follow normal cancellation.
        const bool authoredGrip=controllerRootHandTool(tool)&&retained!=static_cast<unsigned>(HandTool::Shotgun)&&
            !nativeWeaponGripInput(epoch,side,physicalHands[side].ticket);
        if(authoredGrip) {
            // A pin is acquired by the free hand's current contact frame.
            // Retain that root source when adopting its authored pinch pose.
            // Tool and fingers share the controller's calibrated frame. A
            // reconstructed aim or independently moving skeleton cannot own it.
            const auto& input=xr.hand(side);Matrix grip;
            valid=input.gripValid&&poseMatrix({input.grip.orientation.x,input.grip.orientation.y,input.grip.orientation.z,input.grip.orientation.w},
                point(input.grip.position),grip);
            if(valid){
                Matrix hand=multiply(gameplayMetric.trackingPose(grip),multiply(controllerHandReference[side],inverseReference[side]));
                model=multiply(worldFromLocal,hand);
            }
        }
        // Keep velocity eligibility from the selected live palm route; source
        // normalization must not broaden tracked angular velocity injection.
        const bool gripVelocitySource=source==2||source==4;
        const unsigned actualSource=probe?7u:handRootSource(source,authoredGrip,valid);
        const bool retainedSource=displayGun&&!valid&&physicalHands[side].rootSource.matches(epoch,xr.inputGeneration(),6);
        // R87 S2: a hand that owns a native hold keeps its body across a skeletal <-> controller root
        // change (same controller, new calibrated root); the hold re-anchors through its servo.
        auto unheldRoot=physicalHands[side].rootSource;   // the 1787 rule, for the bounded log below
        const bool unheldRetire=!retainedSource&&unheldRoot.sample(epoch,xr.inputGeneration(),actualSource);
        if(!retainedSource&&physicalHands[side].rootSource.sample(epoch,xr.inputGeneration(),actualSource,
                foreignHeld&&physicalHands[side].ticket!=0)){
            releasePhysical(side,__LINE__);
            log("Native hand tracking source changed: side=%u source=%u; physical lease and grip edge reset",side,actualSource);
        }
        else if(unheldRetire){static unsigned reports=0;if(log&&reports++<24)
            log("Held hand root source changed: side=%u source=%u; lease kept, the hold re-anchors",side,actualSource);}
        if(displayGun&&!preparePhysicalGunOwner(epoch,displayKind,valid)){visible(mesh,false);continue;}
        if(displayGun&&!valid&&retainedSource&&physicalDiagnostic&&retainPhysicalGunPresentation(epoch,displayKind)){
            auto& hand=physicalHands[side];hand.gunDisplayPositioned=publishScriptGunDisplay(epoch,displayKind);
            if(!hand.gunDisplayPositioned){visible(mesh,false);continue;}
            publishNativeHandMeshPose(mesh,fingerNodes[side],hand.visualRoot,hand.visualFingers);
            visible(mesh,true);notePresented(side,hand.visualRoot,'g');continue;
        }
        segment278("selection");
        if(valid) {
            Matrix fingers[19];float synthetic[5]{};
            const float* curls=nullptr;
            if(probe) {
                for(float& curl:synthetic)curl=probeCurl;
                curls=synthetic;
            } else if(xr.hand(side).fingerCurlValid) {
                const auto& input=xr.hand(side);
                curls=input.correctedFingerCurl;
                if(tool==HandTool::Free&&input.triggerActive&&input.squeezeActive) {
                    freeHandButtonCurls(input.anatomicalGrip(),input.anatomicalTrigger(),curls,synthetic);
                    curls=synthetic;
                }
            }
            else {
                const auto& input=xr.hand(side);
                // Visual approximation only. Never feed this into skeletal rest
                // calibration or promote a pose/analog fallback into an action.
                if(input.triggerActive&&input.squeezeActive) {
                    freeHandButtonCurls(input.anatomicalGrip(),input.anatomicalTrigger(),nullptr,synthetic);
                    curls=synthetic;
                }
            }
            valid=tool!=HandTool::Free?toolHandPose(side,tool,fingers):probe&&authoredProbe[side]>=0?
                authoredHandPose(static_cast<unsigned>(authoredProbe[side]),side,0,fingers):
                curls&&freeHandPose(side,curls,fingers);
            if(!valid){releasePhysical(side,__LINE__);visible(mesh,false);continue;}
            if(physicalDiagnostic) {
                const auto& input=xr.hand(side);
                const float squeeze=probe?probeCurl:(input.squeezeActive?stickyGripSqueeze(side,input.squeeze):0.f);
                const float toolCurls[5]{};
                if(!curls)curls=toolCurls;
                const float index=curls[1];
                Vec3 omega{};const Vec3* feed=nullptr;
                // Velocity is expressed in local tracking space. Rotate into
                // the game world without translation. A reconstructed aim or
                // an independently moving anatomical palm has no grip feed.
                if(!probe&&gripVelocitySource&&input.gripValid&&input.gripAngularVelocityValid) {
                    const auto v=point(input.gripAngularVelocity);
                    omega={worldFromLocal.m[0]*v.x+worldFromLocal.m[1]*v.y+worldFromLocal.m[2]*v.z,
                           worldFromLocal.m[4]*v.x+worldFromLocal.m[5]*v.y+worldFromLocal.m[6]*v.z,
                           worldFromLocal.m[8]*v.x+worldFromLocal.m[9]*v.y+worldFromLocal.m[10]*v.z};
                    if(finite(omega))feed=&omega;
                }
                segment278("pose-input");
                // R27: this render's CONTROLLER hand pose. physicalPresentation
                // replaces `model` with the physical hand body (a servo chasing
                // the previous render's request), so the pose taken after it
                // (1269's "trackedModel") was the lagging body, not the hand.
                const Matrix controllerModel=model;
                renderController[side]=controllerModel;renderControllerFrame[side]=anchorRenders;
                // Source 4 is the same uncalibrated grip frame used for aimSupport.
                // Observed XR joints and calibrated palm fallbacks have their own wrist origins.
                if(side==nativePumpDisplaySide())comparableSupport=(source==4 || authoredGrip);
                {PerfScope rh(Perf::RenderPresentation);valid=physicalPresentation(side,epoch,squeeze,index,curls,feed,tool,model,fingers);}
                segment278("physical-presentation");
                if(valid&&tool==HandTool::Free){
                    const auto applied=physicalHands[side].gestures.current().squeeze;
                    publishNativeHandClosing(physicalHands[side].ticket,applied,HandGestureSelector::level(applied,squeeze));
                }
                if(valid&&displayGun&&!bindPhysicalGunOwner(epoch,displayKind)){releasePhysical(side,__LINE__);valid=false;}
                if(valid&&displayGun){
                    {PerfScope rh(Perf::RenderGunDisplay);physicalHands[side].gunDisplayPositioned=publishScriptGunDisplay(epoch,displayKind);}
                    if(!physicalHands[side].gunDisplayPositioned)valid=false;
                }
                if(valid&&displayGun&&gunProductionFrameProbe())
                    probeNativeGunSelfRay(epoch,displayKind,physicalHands[side].ticket);
                // R24 r24ad (zone support lost one frame into staging): the tool
                // switch to Henri's support pose can leave this render without a
                // valid presentation. Feeding that as an INACTIVE grip sample reset
                // the held press (HandGripEdge: a missing pose is cancellation,
                // never a drop). Skip the sample instead; the edge ages normally
                // (fresh <= 100 ms), so a lasting loss still releases.
                const bool heldPresentationGap=!valid&&!probe&&xr.focused()&&input.squeezeActive&&
                    nativeHeldGripTicket(epoch,side)!=0&&tool!=HandTool::Free;
                if(heldPresentationGap){
                    static unsigned reports=0;
                    if(log&&reports++<12)log("Held grip presentation gap: side=%u tool=%u sample skipped",side,static_cast<unsigned>(tool));
                }
                const bool caughtStock=tool==HandTool::Shotgun && nativeRetainedAcquisitionTool(epoch,side,physicalHands[side].ticket)==unsigned(HandTool::Shotgun);
                if(tool!=HandTool::Free&&!caughtStock&&valid&&input.squeezeActive&&nativeHeldGripTicket(epoch,side)&&
                   !nativeWeaponGripInput(epoch,side,physicalHands[side].ticket)&&!nativePumpGripInput136(epoch,side,physicalHands[side].ticket)&&
                   !nativeForeEndGrip(epoch,side,physicalHands[side].ticket)&&!nativeRecoveredRoundGripInput(epoch,side,physicalHands[side].ticket)){
                    // R24 support zone: a held hand whose tool is not Free and no
                    // input predicate holds samples as inactive and loses its press.
                    static unsigned reports=0;
                    if(log&&reports++<12)log("Held grip sample inactive: side=%u tool=%u requested=%d supportInput=%d",side,
                        static_cast<unsigned>(tool),requestedTool,nativeWeaponSupportGripInput(epoch,side,physicalHands[side].ticket));
                }
                if(!heldPresentationGap)sampleNativeHandGrip(physicalHands[side].ticket,xr.inputGeneration(),xr.displayTime(),
                    (tool==HandTool::Free||caughtStock||nativePumpGripInput136(epoch,side,physicalHands[side].ticket)||
                     nativeForeEndGrip(epoch,side,physicalHands[side].ticket)||nativeRecoveredRoundGripInput(epoch,side,physicalHands[side].ticket)||
                     nativeWeaponGripInput(epoch,side,physicalHands[side].ticket))&&
                    !probe&&valid&&xr.focused()&&input.squeezeActive,stickyGripSqueeze(side,input.squeeze),input.balanceTrigger());
                if(!heldPresentationGap)sampleNativeFlourish(side,xr,worldFromLocal);
                sampleNativeInventoryGrip(physicalHands[side].ticket,xr.inputGeneration(),xr.displayTime(),
                      (tool==HandTool::Flare||tool==HandTool::RevolverRound||tool==HandTool::ShotgunRound)&&!probe&&valid&&xr.focused()&&input.squeezeActive,stickyGripSqueeze(side,input.squeeze));
                if(!valid){
                    // A rolled-back finger solver can omit one update while
                    // the original attached prop and its grip are still live.
                    // Draw that attachment for both eyes without sampling a
                    // new grip or authorizing a trigger action.
                    auto& attached=physicalHands[side];
                    Matrix root,shifted;
                    if(heldPresentationGap&&tool==HandTool::Revolver&&attached.visualValid&&input.gripValid&&
                       readNativeHeldHandPresentation(epoch,side,attached.ticket,root,true)==HeldHandPresentation::Attached){
                        if(applyNativeHeldRenderShift(epoch,side,attached.ticket,root,controllerModel,shifted,
                                                     nullptr,nullptr,nullptr))root=shifted;
                        publishNativeHandMeshPose(mesh,fingerNodes[side],root,attached.visualFingers);
                        visible(mesh,true);notePresented(side,root,'g');continue;
                    }
                    // The seated fuse and wrench publish a scoped mesh
                    // attachment. Present the authored grip even when the
                    // collider cannot enter the panel or reach the bolt head.
                    // Only the script's accepted use controls the mechanism.
                    const bool seatedTool=tool==HandTool::KeyTurn||tool==HandTool::FuseTurn||
                        tool==HandTool::WrenchHead||tool==HandTool::WrenchHandle||tool==HandTool::PuzzleWrench;
                    Matrix attachedHand;
                    if(seatedTool&&!probe&&scriptHandDisplayRoots[side].onMesh&&
                       !nativeHeldGripTicket(epoch,side)&&
                       readScriptHandDisplayRoot(epoch,side,controllerModel,attachedHand)){
                        publishNativeHandMeshPose(mesh,fingerNodes[side],attachedHand,fingers);
                        visible(mesh,true);notePresented(side,attachedHand,'s');
                        continue;
                    }
                    // R29: a hand body being replaced (tool change, gesture
                    // re-pose) is drawn on the controller, not hidden.
                    if(presentationWarming[side]&&!probe&&rigidMatrix(controllerModel)&&!nativeHeldGripTicket(epoch,side)){
                        // Tool collision is still warming. Keep an active visual
                        // attachment on the mechanism through that frame.
                        Matrix warmRoot=controllerModel,warmFingers[19];
                        std::memcpy(warmFingers,presentationWarmFingers[side],sizeof(warmFingers));
                        if(readScriptHandDisplayRoot(epoch,side,controllerModel,warmRoot,&warmFingers)){
                            scriptRootDrawn[side].set=true;
                            scriptRootDrawn[side].root=warmRoot;
                            std::memcpy(scriptRootDrawn[side].fingers,warmFingers,sizeof(warmFingers));
                        }
                        publishNativeHandMeshPose(mesh,fingerNodes[side],warmRoot,warmFingers);
                        visible(mesh,true);notePresented(side,warmRoot,'w');
                        static unsigned reports=0;static uint64_t since=0;static unsigned frames=0;
                        ++frames;const auto tick=GetTickCount64();if(!since)since=tick;
                        if(tick-since>=5000){if(log&&reports++<40)log("Hand warm-up drawn on controller: renders=%u in 5 s",frames);frames=0;since=tick;}
                        continue;
                    }
                    visible(mesh,false);continue;
                }
                const Matrix physicalModel=model;const Matrix& trackedModel=controllerModel;
                renderPhysical[side]=physicalModel;renderPhysicalFrame[side]=anchorRenders;   // R37 U0 trace (read-only)
                // R27: a script-carried tool hand (see ToolAnchor). Prepare the
                // root the next update is served. R29 row 5 (see DisplayLatch):
                // a hand whose item is latched is drawn on this render's root and
                // the item is moved with it; otherwise the hand is drawn on the
                // root its item was placed from (both renders of the update).
                toolLatchFrame[side]=0;
                if(tool!=HandTool::Free&&scriptCarriedHandTool(tool)&&!probe&&!nativeHeldGripTicket(epoch,side)){
                    auto& a=toolAnchors[side];const auto ticket=physicalHands[side].ticket;
                    Matrix shown;const bool had=toolAnchorRoot(side,ticket,shown);
                    const bool freeNow=nativeHandFreeAtPose(epoch,side,ticket,physicalModel,controllerModel,true);
                    // R37 U1 row 1 / L3 (render_coherence.h stepCarriedAnchor): a single refused render
                    // no longer drops the weight; the step per render is capped at one 60 Hz frame; a
                    // free hand after a gap starts on its controller. R29 (a replaced body keeps the
                    // hand anchored) and R30 (a warming replacement holds the weight) are kept.
                    const float dt=a.time&&xr.displayTime()>a.time?float(xr.displayTime()-a.time)*1e-9f:(a.time?0.f:-1.f);
                    {CarriedAnchorEase ease{a.weight,a.refusals};const float before=a.weight;
                     stepCarriedAnchor(ease,freeNow,dt,replacementWarming(ticket));a.weight=ease.weight;a.refusals=ease.refusals;
                     // Production diagnostic (bounded): every render whose weight falls below 0.5, and
                     // every render drawing a carried tool hand > 12 cm off its controller (1421:
                     // bandage roll 331 mm, reason 31); the log could not tell the cause.
                     const float lx=physicalModel.m[3]-controllerModel.m[3],ly=physicalModel.m[7]-controllerModel.m[7],lz=physicalModel.m[11]-controllerModel.m[11];
                     const float lagMm=std::sqrt(lx*lx+ly*ly+lz*lz)*1000.f;
                     static unsigned dipReports=0;
                     if(log&&dipReports<60&&((a.weight<.5f&&before>=.5f)||(a.weight<.5f&&lagMm>120.f&&a.refusals==2))){++dipReports;
                         log("Tool anchor dip: side=%u tool=%u weight=%.2f->%.2f dtMs=%.1f refusals=%u reason=%d lagMm=%.1f warming=%d ticket=%llu",
                             side,unsigned(tool),before,a.weight,dt*1000.f,a.refusals,nativeHandFreeReason[side],lagMm,int(replacementWarming(ticket)),
                             static_cast<unsigned long long>(ticket));}}
                    a.ticket=ticket;a.time=xr.displayTime();a.tick=GetTickCount64();
                    a.root=a.weight>0?blendRigid(physicalModel,controllerModel,a.weight):physicalModel;
                    a.valid=a.weight>0&&rigidMatrix(a.root);
                    const auto& served=anchorServed[side];
                    if(rigidMatrix(a.root)&&toolDisplayLatched(side,epoch)){
                        model=a.root;toolLatchRoot[side]=a.root;toolLatchFrame[side]=anchorRenders;
                    } else if(served.rootValid&&served.ticket==ticket&&anchorRenders-served.renders<=2)model=served.root;
                    else if(had)model=shown;
                    // R35: weight and reasons (1395: the log could not tell whether the key was anchored).
                    struct Report {uint64_t since=0;unsigned frames=0,anchored=0,reports=0,full=0,lastReason=0;float lag=0,minWeight=1;};static Report reports[2];auto& r=reports[side];
                    const auto tick=GetTickCount64();if(!r.since)r.since=tick;
                    const float lx=physicalModel.m[3]-controllerModel.m[3],ly=physicalModel.m[7]-controllerModel.m[7],lz=physicalModel.m[11]-controllerModel.m[11];
                    ++r.frames;r.anchored+=had?1u:0u;r.lag=std::max(r.lag,std::sqrt(lx*lx+ly*ly+lz*lz)*1000.f);
                    r.full+=a.weight>=1.f?1u:0u;r.minWeight=std::min(r.minWeight,a.weight);if(!freeNow)r.lastReason=unsigned(nativeHandFreeReason[side]);
                    if(tick-r.since>=2000){
                        if(log&&r.reports<200&&r.lag>2.f&&r.full<r.frames){++r.reports;log("Tool hand anchor: side=%u tool=%u frames=%u anchored=%u full=%u minWeight=%.2f reason=%u physicalLagMm=%.1f",side,unsigned(tool),r.frames,r.anchored,r.full,r.minWeight,r.lastReason,r.lag);}
                        const unsigned n=r.reports;r=Report{};r.reports=n;
                    }
                }else toolAnchors[side].valid=false;
                // R27: the two-hand pump hand rides the gun the other hand holds;
                // when that gun was redrawn on its controller this render, the
                // pump hand is redrawn with it (it rendered second, see firstSide).
                if(nativePumpGripInput136(epoch,side,physicalHands[side].ticket)){
                    Matrix gunCorrection;
                    // R35: the display-only grip's physical body is the free hand on its
                    // controller, not a hand on the gun: never move it with the gun.
                    Matrix displayHand;
                    if(nativePumpDisplayGrip353()&&readNativePumpDisplayHand353(displayHand)&&rigidMatrix(displayHand))model=displayHand;
                    else if(!nativePumpDisplayGrip353()&&nativeHeldRenderCorrection(epoch,1-side,gunCorrection)){
                        const Matrix moved=multiply(gunCorrection,model);
                        if(rigidMatrix(moved))model=moved;
                    }
                    // R30 row 6: the slide and this hand at the travel of THIS render's
                    // controller on the gun as drawn (no 60 Hz trail along the rail).
                    Matrix pumpHand;Vec3 slidePosition;
                    if(renderNativePumpPresentation(epoch,side,controllerModel,pumpHand,slidePosition)){
                        if(placeScriptPumpPin(epoch,slidePosition)){model=pumpHand;++pumpProbe.renderTravel;}
                        else{static unsigned reports=0;if(log&&reports++<8)log("Pump render travel: visible slide position refused");}
                    }
                }
                HeldHandPresentation held;{PerfScope rh(Perf::RenderHeldRoot);held=readNativeHeldHandPresentation(epoch,side,physicalHands[side].ticket,model,true);}
                segment278("held-root");
                // R23 diagnostic (user: held items "keep lerping with my hand
                // movements"): the displayed held hand (from the held body's
                // physics pose) against this render's tracked hand. Bounded.
                // R23b: an exactly seated one-hand hold is drawn on this render's
                // tracked hand (native_physics applyNativeHeldRenderShift; visual
                // only, restored from Newton at the end of the render frame).
                const Matrix heldModel=model;bool heldShifted=false;
                if(held==HeldHandPresentation::Attached)heldSeatRoot=heldModel;
                // These roots describe the same visible sample. Use the pair
                // for both parts of the loose-round presentation handoff.
                uint64_t settleHold=0;
                const bool settling=held==HeldHandPresentation::Attached&&nativeLooseRoundSettleDisplay(side,settleHold);
                const bool preceding=presentControllerEpoch[side]==epoch&&presentControllerFrame[side]+1==anchorRenders;
                const auto age=GetTickCount64()-presentTick[side];
                const Vec3 controllerTravel{trackedModel.m[3]-presentController[side].m[3],
                    trackedModel.m[7]-presentController[side].m[7],trackedModel.m[11]-presentController[side].m[11]};
                // A brief stall has no intervening draw. Resume the small
                // pickup correction from the previous local sample if it
                // still belongs to the same hand and world.
                const bool resumed=settling&&preceding&&age<=200&&
                    presentControllerTicket[side]==physicalHands[side].ticket&&dot(controllerTravel,controllerTravel)<=.01f;
                const bool previousOk=rigidMatrix(presentRoot[side])&&(age<=100||resumed);
                const bool paired=previousOk&&preceding;
                if(held==HeldHandPresentation::Attached){
                    Matrix shifted;
                    const Matrix* drawnPeer=pass==1&&presentShown[1-side]?&presentRoot[1-side]:nullptr;
                    if(applyNativeHeldRenderShift(epoch,side,physicalHands[side].ticket,model,trackedModel,shifted,
                        paired?&presentRoot[side]:nullptr,paired?&presentController[side]:nullptr,drawnPeer)){model=shifted;heldShifted=true;}
                }
                // R37 fix pass 3 (row 19): a loose round aligning into the pinch is drawn on the physical
                // body; its settle steps (the hand dropping off the shell, the pinch shape staging) are
                // drawn at a bounded rate on top of this render's controller motion (held_settle_display.h).
                {
                    static HeldSettleDisplay settle[2];
                    if(held==HeldHandPresentation::Attached&&(settling||settle[side].active())){
                        bool limited=false;
                        model=settle[side].apply(physicalHands[side].ticket,settleHold,settling,xr.displayTime(),trackedModel,model,&limited,
                            previousOk?&presentRoot[side]:nullptr,paired?&presentController[side]:nullptr);
                        presentSettling[side]=true;
                        presentLimited[side]=limited;
                        static unsigned limitedRenders=0,reports=0;static uint64_t since=0;
                        if(limited)++limitedRenders;
                        const auto tick=GetTickCount64();if(!since)since=tick;
                        if(tick-since>=2000){if(log&&limitedRenders&&reports<40){++reports;log("Held settle display: side=%u limitedRenders=%u in 2 s",side,limitedRenders);}limitedRenders=0;since=tick;}
                    }else settle[side].reset();
                }
                presentHeld[side]=int(held);presentShifted[side]=heldShifted;
                if(displayGun&&displayKind==1)reportScriptShotgunPumpPresented(epoch);
                if(held==HeldHandPresentation::Attached){
                    struct Gap {uint64_t since=0,seen=0;unsigned frames=0,reports=0,shifted=0;float sum=0,peak=0,speed=0,residual=0,hand=0;int64_t time=0;Vec3 last{};};
                    static Gap gaps[2];auto& g=gaps[side];const auto now=GetTickCount64();
                    // R87 (tr-stallrollback on 1790: a window opened by the previous history's hold was
                    // reported 5.7 s later inside the next grab, "frames=274 residualMm=94.13"): a window
                    // never spans renders without an attached hold; it restarts after a 100 ms absence.
                    if(g.seen&&now-g.seen>100){const unsigned reports=g.reports;g=Gap{};g.reports=reports;}
                    g.seen=now;
                    // R27: all against the CONTROLLER pose. gap = the held hand as
                    // physics has it; residual = what is drawn; hand = the physical
                    // hand body (how far the servo trails the controller).
                    const float dx=heldModel.m[3]-trackedModel.m[3],dy=heldModel.m[7]-trackedModel.m[7],dz=heldModel.m[11]-trackedModel.m[11];
                    const float rx=model.m[3]-trackedModel.m[3],ry=model.m[7]-trackedModel.m[7],rz=model.m[11]-trackedModel.m[11];
                    const float px=physicalModel.m[3]-trackedModel.m[3],py=physicalModel.m[7]-trackedModel.m[7],pz=physicalModel.m[11]-trackedModel.m[11];
                    g.hand=std::max(g.hand,std::sqrt(px*px+py*py+pz*pz)*1000.f);
                    const float gap=std::sqrt(dx*dx+dy*dy+dz*dz)*1000.f;
                    // Tracked hand speed from consecutive renders (synthetic input has no velocity).
                    const Vec3 at{trackedModel.m[3],trackedModel.m[7],trackedModel.m[11]};
                    float v=0;
                    if(g.time&&xr.displayTime()>g.time){const Vec3 d=subtract(at,g.last);v=std::sqrt(dot(d,d))/(float(xr.displayTime()-g.time)*1e-9f);}
                    g.time=xr.displayTime();g.last=at;
                    if(!g.since)g.since=now;
                    if(std::isfinite(gap)&&std::isfinite(v)){++g.frames;g.sum+=gap;g.peak=std::max(g.peak,gap);g.speed=std::max(g.speed,v);
                        g.shifted+=heldShifted?1u:0u;g.residual=std::max(g.residual,std::sqrt(rx*rx+ry*ry+rz*rz)*1000.f);}
                    if(now-g.since>=500&&g.frames){
                        if(g.reports<160){++g.reports;log("Held render gap: side=%u tool=%u frames=%u gapMm avg=%.1f max=%.1f peakSpeed=%.2f shifted=%u residualMm=%.2f handMm=%.1f target=controller",
                            side,unsigned(tool),g.frames,g.sum/g.frames,g.peak,g.speed,g.shifted,g.residual,g.hand);}
                        const unsigned reports=g.reports;const int64_t time=g.time;const Vec3 last=g.last;
                        g=Gap{};g.reports=reports;g.time=time;g.last=last;
                    }
                }
                if(held==HeldHandPresentation::Invalid){
                    // R27 (user: "my hand jitters when I press trigger while
                    // holding an item"): count renders in which a holding hand
                    // is hidden because its held presentation is not available
                    // (e.g. a hand collision shape warming after a trigger press).
                    static unsigned hidden[2]{},reports=0;static uint64_t since[2]{};
                    const auto tick=GetTickCount64();
                    if(nativeHeldGripTicket(epoch,side)){
                        if(!since[side])since[side]=tick;
                        ++hidden[side];
                    }
                    if(since[side]&&tick-since[side]>=2000){
                        if(log&&reports<40&&hidden[side]){++reports;log("Held hand hidden: side=%u tool=%u renders=%u in 2 s",side,unsigned(tool),hidden[side]);}
                        hidden[side]=0;since[side]=0;
                    }
                    visible(mesh,false);continue;
                }
                // StereoRenderer publishes these meshes once before both eyes.
                // Never smooth a held root away from its object or feed the
                // render-only attachment back into the physical hand request.
                auto& presentation=physicalHands[side];
                // R27: an empty hand that nothing holds back is drawn on the
                // controller (native_physics nativeHandFreeAtPose); a hand
                // in contact keeps its physical pose. The change between
                // the two is spread over 60 ms of display time so a contact
                // starting or ending never pops the hand. Display only: the
                // physical body, its request and every grip test are unchanged.
                struct Anchor {float weight=0;int64_t time=0;uint64_t ticket=0;};static Anchor anchors[2];
                // R33 (1373 tr-dropround/tr-pumpeject, VR_HandPresentProbe: releasing a held
                // round at the shoulder drew the hand 25 mm off its controller for ~4 renders):
                // a hold drawn on its controller (held render shift) ended, and the next renders
                // drew the hand on its trailing physical body, because (a) the released pinch
                // pose (tool 3/4) stays until the Free body replaces it and was never anchored,
                // and (b) the anchor restarted at weight 0 after the hold. The hand now leaves
                // a controller-drawn hold anchored (weight 1) and an empty hand still showing a
                // non-carried tool pose is anchored like a Free one; contact still lets it go.
                static bool heldOnController[2]{},heldTogether[2]{};static int64_t releasedAt[2]{};
                const bool heldEnded=held==HeldHandPresentation::Free&&heldOnController[side];
                heldOnController[side]=held==HeldHandPresentation::Attached&&heldShifted;
                if(heldEnded&&!probe){
                    // A shared prop can still be solidly held against the departing
                    // hand. Its contact is current, even on the release render.
                    anchors[side].weight=heldTogether[side]?0.f:1.f;
                    anchors[side].time=xr.displayTime();anchors[side].ticket=presentation.ticket;
                    releasedAt[side]=heldTogether[side]?0:xr.displayTime();
                }
                if(held==HeldHandPresentation::Attached)
                    heldTogether[side]=nativeHeldPassive(epoch,side)||nativeHeldPassive(epoch,1-side);
                // R34 (1394 r34q: one release drawn 20 mm off): for 250 ms after such a release the
                // hand's contact hold and contact dwell (free reasons 6-8) are the released item
                // leaving the fingers, not an obstacle; they no longer pull the anchor down. Any
                // other reason (beyond 12 cm, physical control, not warmed) still does.
                const bool releaseGrace=releasedAt[side]&&xr.displayTime()>=releasedAt[side]&&xr.displayTime()-releasedAt[side]<250000000LL;
                const auto anchorFreeHand=[&]{
                     auto& a=anchors[side];
                     // Raw tracking drives the mechanism's motor. The pinned palm follows
                     // the moving leaf or drawer even between physics updates.
                     Matrix destination=controllerModel;
                     if(tool==HandTool::Free && scriptDoorHandWrapper(side)){
                         Matrix surface;
                         if(scriptDoorHandTarget(epoch,side,surface))destination=surface;
                     }
                     const bool freeNow=!probe&&!nativePumpGripInput136(epoch,side,presentation.ticket)&&
                         nativeHandFreeAtPose(epoch,side,presentation.ticket,physicalModel,destination,false,nullptr,
                             tool==HandTool::FlarePlug && requestedTool==static_cast<int>(HandTool::FlarePlug),
                             tool==HandTool::Free && requestedTool==0 && !scriptDoorHandWrapper(side));
                     float dt=a.time&&xr.displayTime()>a.time?float(xr.displayTime()-a.time)*1e-9f:0.f;
                     // A long frame invalidates interpolation time. Use the current
                     // swept contact result before presenting the first frame back.
                     if(dt>.25f){a.weight=freeNow?1.f:0.f;dt=0;}
                     // R30 (1339 probe, CONFIRMED: every free-hand jump of 3-13 mm was the
                     // first render of a gesture rebuild): a replacement body is never "free
                     // at pose" before it warms, so the anchor fell to .72 for that render and
                     // the hand was drawn part way to the lagging body. A warming replacement
                     // keeps the anchor as it was (SOMA keeps the old presentation until the
                     // new body is armed).
                     if(replacementWarming(presentation.ticket))dt=0;
                     if(!freeNow&&releaseGrace&&nativeHandFreeReason[side]>=6&&nativeHandFreeReason[side]<=8)dt=0;
                     a.ticket=presentation.ticket;a.time=xr.displayTime();
                     a.weight=std::clamp(a.weight+(freeNow?dt:-dt)/.060f,0.f,1.f);
                     // A confirmed physical contact makes the controller-to-hand
                     // segment obstructed immediately. Fading through it draws the
                     // fingers on the other side of thin furniture for several frames.
                     if(!freeNow && !releaseGrace && (nativeHandFreeReason[side]==6 || nativeHandFreeReason[side]==30))
                         a.weight=0;
                     presentWeight[side]=a.weight;
                     if(a.weight>0){const Matrix anchored=blendRigid(model,destination,a.weight);if(rigidMatrix(anchored))model=anchored;}
                     struct Report {uint64_t since=0;unsigned frames=0,free=0,reports=0;int peakReason=0;float lag=0;};static Report reports[2];auto& r=reports[side];
                     const auto tick=GetTickCount64();if(!r.since)r.since=tick;
                     const float lx=physicalModel.m[3]-controllerModel.m[3],ly=physicalModel.m[7]-controllerModel.m[7],lz=physicalModel.m[11]-controllerModel.m[11];
                     ++r.frames;r.free+=freeNow?1u:0u;
                     const float lag=std::sqrt(lx*lx+ly*ly+lz*lz)*1000.f;
                     if(lag>r.lag){r.lag=lag;r.peakReason=nativeHandFreeReason[side];}
                     // R87 diagnostic (tr-stallrollback on 1790): once per episode in which the empty
                     // hand's physical body stays more than 100 mm from its controller for 250 ms.
                     {static uint64_t stuckSince[2]{};static bool stuckReported[2]{};
                      if(lag>100.f&&!probe){
                          if(!stuckSince[side])stuckSince[side]=tick;
                          if(!stuckReported[side]&&tick-stuckSince[side]>=250){
                              stuckReported[side]=true;reportFreeHandStuck(epoch,side,presentation.ticket,lag,tick-stuckSince[side]);}
                      }else if(lag<50.f){stuckSince[side]=0;stuckReported[side]=false;}}
                     if(tick-r.since>=2000){
                         if(log&&r.reports<60&&r.lag>2.f){++r.reports;log("Free hand anchor: side=%u frames=%u free=%u physicalLagMm=%.1f weight=%.2f peakReason=%d",side,r.frames,r.free,r.lag,a.weight,r.peakReason);}
                         const unsigned n=r.reports;r=Report{};r.reports=n;
                     }
                };
                if(tool!=HandTool::Free||presentation.toolTransitionWarm||presentation.tool!=tool) {
                    // A reverse plug-pose transition still displays its last
                    // accepted articulation until the replacement warms.
                    presentation.displayedHeld=false;presentation.releaseVisual.reset();
                    std::fill(presentation.displayedJoints,presentation.displayedJoints+19,0.f);
                    // R33: an empty hand still showing a released item's (non-carried) tool pose
                    // (1375: the requested tool is already Free while the drawn pose, presentation.tool,
                    // is still the round pinch until its Free body warms).
                    // 1379 regression (gun-cylinder-controls-0, 3 of 3): the wider rule also anchored a
                    // hand holding a natively equipped revolver (no gameplay hold, tool Revolver) and
                    // moved the drawn gun the flick reads. Only an empty hand drawing a loose round/shell
                    // pinch (the first render after the release still requests it, 1380), or one whose
                    // requested tool is already Free while it still draws the released pose, qualifies.
                    // R37 U1 row 1: a hand holding a pulled pin or the flare cord (display-only items,
                    // no physics hold: tools 9, 11, 12) is anchored like an empty hand too: drawn on its
                    // controller unless contact holds it back. The pin/cord display is placed from the
                    // root this hand was drawn on (readNativeLatchRoot) and latched to it.
                    const bool pinchTool=tool==HandTool::RevolverRound||tool==HandTool::ShotgunRound||
                        tool==HandTool::GrenadePin||tool==HandTool::GasGrenadePin||tool==HandTool::FlarePlug;
                    // R37 debug 2d (tr-pumpeject release hop, 11.10 mm in r37f2k AND r37f2m, 0.67 in r37f2l; floor
                    // runs "Hand present jump ... tool=0 weight=-1" for one render after the release): the render
                    // on which the released pinch body is rebuilt to the Free shape (physicalPresentation pull
                    // transition: hand.tool becomes Free with toolTransitionWarm set, model = the physical body)
                    // matched none of these rules, so that one render drew the empty hand on its trailing
                    // physical body (11 mm behind its controller) between controller-drawn renders. An empty
                    // hand whose Free shape is still warming is anchored like any Free hand (contact still
                    // lets it go, nativeHandFreeAtPose).
                    const bool freeWarming=tool==HandTool::Free&&presentation.tool==HandTool::Free&&presentation.toolTransitionWarm;
                    if(held==HeldHandPresentation::Free&&!nativeHeldGripTicket(epoch,side)&&
                       (pinchTool||(tool==HandTool::Free&&presentation.tool!=HandTool::Free)||freeWarming)&&!scriptCarriedHandTool(presentation.tool))
                        anchorFreeHand();
                }
                else if(held==HeldHandPresentation::Free) {
                    applyNativeHandContactVisual(physicalHands[side].ticket,xr.displayTime(),model);
                    anchorFreeHand();
                    pairCandidate[side]=!probe && tool==HandTool::Free && presentation.tool==HandTool::Free &&
                        requestedTool==0 && (nativeHandFreeReason[side]==6 || nativeHandFreeReason[side]==7) &&
                        !scriptRootDrawn[side].set;
                    pairTargets[side]=controllerModel;
                    if(presentation.displayedHeld) {
                        const float stepSeconds=nativeHandStepSeconds(epoch,presentation.ticket);
                        if(stepSeconds>0.f){
                            presentation.releaseVisual.arm(epoch,presentation.ticket,presentation.displayedJoints,stepSeconds);
                            if(log && privatePhysicalRoundSourceFrame()){
                                static unsigned reports[2]{};
                                if(reports[side]++<4)log("Private grip articulation: route=release side=%u outerMs=%.4f",side,1000.f*stepSeconds);
                            }
                        }
                        presentation.displayedHeld=false;
                    }
                    float solved[19];
                    for(unsigned i=0;i<19;++i)solved[i]=presentation.visualCurls[handJointDefinitions[side][i].finger];
                    if(presentation.releaseVisual.apply(epoch,presentation.ticket,xr.displayTime(),solved,presentation.displayedJoints) &&
                       !jointHandPose(side,presentation.displayedJoints,fingers)){visible(mesh,false);continue;}
                }
                else if(nativeOwnedWeaponFrameKind(epoch,side,presentation.ticket)<2) {
                    // Before authored adoption, display the collision pose
                    // already read by physicalPresentation. Generic single-
                    // prop finger fitting cannot represent this assembly.
                    presentation.displayedHeld=false;presentation.releaseVisual.reset();
                }
                else {
                    float inputCurls[5];std::copy(curls,curls+5,inputCurls);
                    // R30 (user: gripping a prop, "my index finger doesn't articulate, and
                    // I'd have to hold both grip and trigger"): the grip closes every finger;
                    // a finger's own curl/trigger only closes it further.
                    {const auto& held=xr.hand(side);
                     const float floor=held.squeezeActive?std::clamp(stickyGripSqueeze(side,held.squeeze)>=1.f?1.f:held.anatomicalGrip(),0.f,1.f):0.f;
                     for(float& c:inputCurls)c=std::max(std::isfinite(c)?c:0.f,floor);}
                    // R23: a sticky item (e.g. a world gun before its handle
                    // grip) stays gripped with the hand open: the fingers
                    // stay closed on it (the solver stops each at contact).
                    if(stickyGripSqueeze(side,0.f)>=1.f)for(float& c:inputCurls)c=1.f;
                    bool fingersAccepted278=false;{PerfScope rh(Perf::RenderHeldFingers);fingersAccepted278=readNativeHeldFingers(epoch,side,presentation.ticket,xr.displayTime(),inputCurls,fingers,presentation.displayedJoints);}
                    segment278("held-fingers");
                    if(!fingersAccepted278) {
                        visible(mesh,false);continue;
                    }
                    presentation.displayedHeld=true;presentation.releaseVisual.reset();
                }
                // R18d: the root above is locked onto a still-aligning gun's
                // authored grip (Alyx pickup pose); show Henri's fingers with it.
                if(nativeWeaponAligningDisplay(side)){
                    const unsigned aligningKind=nativeOwnedWeaponFrameKind(epoch,side,presentation.ticket);
                    Matrix authoredFingers[19];
                    if(aligningKind<2&&toolHandPose(side,static_cast<HandTool>(aligningKind+1),authoredFingers))
                        std::memcpy(fingers,authoredFingers,sizeof(fingers));
                }
                // 1078 headset defect #11 (SOMA parity, decision A-4): on door,
                // lever, latch and wheel handles the displayed fingers follow
                // the player's live curl instead of jumping to one canned fist.
                // Henri's authored handle pose is the full-flexion endpoint, so
                // each finger closes with the player's finger up to the wrapped
                // handle grip and never past it. Visual only: the physical hand,
                // anchor, mechanism drive and native callbacks are unchanged.
                // Decision A-4: the fingers close with the live curl until each one
                // touches the anchored mechanism body (SOMA contact joints). If that
                // solve is unavailable this frame, the blended wrap above is shown.
                if((tool==HandTool::MechBar||tool==HandTool::MechWheel)&&curls) {
                    float input[5],seed[19];
                    // R30: the grip closes every finger (index included); own curl/trigger only closes further.
                    const auto& held=xr.hand(side);
                    const float floor=held.squeezeActive?std::clamp(held.anatomicalGrip(),0.f,1.f):0.f;
                    for(unsigned f=0;f<5;++f)input[f]=std::max(std::isfinite(curls[f])?std::clamp(curls[f],0.f,1.f):0.f,floor);
                    for(unsigned i=0;i<19;++i)seed[i]=input[handJointDefinitions[side][i].finger];
                    Matrix contact[19];
                    if(readNativeMechanismFingers(epoch,side,xr.displayTime(),input,seed,contact))
                        std::memcpy(fingers,contact,sizeof(contact));
                    else blendMechanismFingers(side,input,fingers);
                }
                else clearMechanismFingers(side);
                // R23: this hand keeps its item and also pulls the flashlight
                // ripcord: Henri's pull fingers (his gun pull with the revolver,
                // PlayerState_UsingLantern bHoldingGun; the plain pull otherwise).
                // Display only: the item's tool, collision fit and grip stay.
                bool cordShown=false;
                {unsigned cordClip=0;
                 if(tool!=HandTool::Free&&scriptItemHandCordPose(epoch,side,cordClip)){
                     const int clip=findAuthoredHandClip(cordClip==1?"player_magnetlampe_chargeup_gun_pull_1_rarm":
                         "player_magnetlampe_chargeup_pull_1_rarm",1);
                     Matrix cord[19];
                     if(clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,cord)){std::memcpy(fingers,cord,sizeof(cord));cordShown=true;}
                 }}
                std::memcpy(presentation.visualFingers,fingers,sizeof(fingers));
                // R37 U3 row 8: after the accepted pose is recorded (visualFingers stays the collision /
                // authored pose the gun-index logic compares against), the DRAWN index follows the trigger.
                if(!cordShown&&!probe)drawTriggerIndex(epoch,side,tool,presentation.ticket,input,anchorRenders,fingers);
                else triggerIndexDraw[side].frame=0;
            }
            // User request 2026-11-13: an authored grip published for this hand
            // (handle, lever, latch, knob, ring pull, held dog tag) draws the
            // hand in that pose on the part. Visual only.
            bool poseInUse=false;
            {Matrix shown,authored[19];
             if((!probe&&drawCarriedThrowableGrip(epoch,side,heldSeatRoot,shown,authored))||
                readScriptMechanismGrip(epoch,side,xr.hand(side),probe,model,heldSeatRoot,shown,authored)){
                 model=shown;std::memcpy(fingers,authored,sizeof(fingers));
                 poseInUse=true;
             }}
            // R24 #15: a script tool step may draw this hand on its part this
            // render (the chain cutters' second handle). Visual only.
            {Matrix offset;if(readScriptHandDisplayOffset(epoch,side,offset)){const Matrix moved=multiply(model,offset);if(rigidMatrix(moved)){model=moved;poseInUse=true;}}}
            {Matrix shown;if(readScriptHandDisplayRoot(epoch,side,model,shown,&fingers)){model=shown;
                scriptRootDrawn[side].set=true;scriptRootDrawn[side].root=shown;std::memcpy(scriptRootDrawn[side].fingers,fingers,sizeof(fingers));}}
            if(!probe&&physicalDiagnostic&&
               !scriptRootDrawn[side].set&&renderControllerFrame[side]==anchorRenders){
                EntityIdentity revolver;
                const bool free=tool==HandTool::Free&&requestedTool==0&&!foreignHeld&&!poseInUse;
                if(nativeAcceptedRevolverSupport(epoch,side,physicalHands[side].ticket,revolver)||
                   (free&&scriptRevolverSupportReady(epoch,side,revolver))){
                    revolverPreviewSide=side;
                    std::memcpy(revolverPreviewFingers,fingers,sizeof(fingers));
                }
            }
            if(!probe && tool==HandTool::Free && requestedTool==0 && !foreignHeld && !poseInUse && !scriptRootDrawn[side].set){
                clearFreeHandPropOverlap(epoch,side,physicalHands[side].ticket,anchorRenders,fingers,model);
                if(renderControllerFrame[side]==anchorRenders)
                    clearDrawnRollerPad(epoch,side,physicalHands[side].fit,fingers,renderController[side],model);
            }
            if(tool!=HandTool::Free||poseInUse||scriptRootDrawn[side].set){
                authoredScaleEpoch[side]=epoch;authoredScaleRender[side]=anchorRenders;
            }
            {PerfScope rh(Perf::RenderMesh);publishNativeHandMeshPose(mesh,fingerNodes[side],model,fingers);notePresented(side,model);
            applyDisplayLatches(side,model,epoch);
            measureCarriedProbe(side,model,epoch,anchorRenders);
            measureHeldDrawnProbe(side,model,epoch,anchorRenders);
            if(chairCapture[side].phase)captureChairRender(epoch,side,mesh);
            measureRenderTrace(side,model,fingers,epoch,anchorRenders);
            measureIndexProbe(epoch,side,model,anchorRenders);}
            segment278("mesh-publication");
            if(side==1&&itemProbeMesh&&nativeItemProbeEnabled()) {
                Matrix socket;
                if(authoredItemSocket(static_cast<unsigned>(authoredProbe[side]),side,0,true,socket)) {
                    Matrix item=multiply(model,socket);
                    reinterpret_cast<void (*)(void*)>(base+bvr::retail::mesh_reset_graphics_updated)(itemProbeMesh);
                    reinterpret_cast<SetMatrix>(base+bvr::retail::entity_set_matrix)(itemProbeMesh,&item);
                    visible(itemProbeMesh,true);
                    if(itemProbeSamples++<2)log("Native item pose placed: world=(%g,%g,%g) socket=(%g,%g,%g)",item.m[3],item.m[7],item.m[11],socket.m[3],socket.m[7],socket.m[11]);
                }
            }
            if(samples++<4)log("Native hand diagnostic placed: side=%u world=(%g,%g,%g) synthetic=%d",side,model.m[3],model.m[7],model.m[11],probe);
        }
        if(!valid){releasePhysical(side,__LINE__);latchAnchorEpoch[side]=0;presentShown[side]=false;}
        visible(mesh,valid);
    }
    pairVerdict=-(1+int(pairCandidate[0])+2*int(pairCandidate[1])+4*int(presentShown[0])+8*int(presentShown[1]));
    pairRequestedMm=pairAppliedMm=0;
    if(pairCandidate[0] && pairCandidate[1] && presentShown[0] && presentShown[1]){
        Matrix pair[2]={presentRoot[0],presentRoot[1]};
        const bool inspectPair=presentProbe[0].armed || presentProbe[1].armed;
        if(inspectPair){
            const Vec3 gap{(pairTargets[0].m[3]-pair[0].m[3]+pairTargets[1].m[3]-pair[1].m[3])*.5f,
                           (pairTargets[0].m[7]-pair[0].m[7]+pairTargets[1].m[7]-pair[1].m[7])*.5f,
                           (pairTargets[0].m[11]-pair[0].m[11]+pairTargets[1].m[11]-pair[1].m[11])*.5f};
            pairRequestedMm=std::sqrt(dot(gap,gap))*1000.f;
        }
        if(shiftTouchingHandPair(epoch,pairTargets,pair,pairVerdict)){
            if(inspectPair){
                const Vec3 moved{pair[0].m[3]-presentRoot[0].m[3],pair[0].m[7]-presentRoot[0].m[7],pair[0].m[11]-presentRoot[0].m[11]};
                pairAppliedMm=std::sqrt(dot(moved,moved))*1000.f;
                if(log && pairRequestedMm>200.f){
                    static unsigned longMoves=0;
                    if(longMoves<8){++longMoves;log("Private cleared paired hand travel: requestedMm=%.2f appliedMm=%.2f",pairRequestedMm,pairAppliedMm);}
                }
            }
            for(unsigned side=0;side<2;++side){
                publishNativeHandRoot(meshes[side],pair[side],true);
                notePresented(side,pair[side],'p');
            }
        }
    }
    // The weapon and its support use this render's shared frame. Preserve
    // normal hand processing order through grip admission and physical drive.
    bool fullRevolverProximity=false;
    if(revolverPreviewSide<2&&presentShown[revolverPreviewSide]){
        const unsigned side=revolverPreviewSide;
        Matrix drawn=presentRoot[side];
        if(applyRevolverSupportPreview(epoch,side,renderController[side],drawn,revolverPreviewFingers,fullRevolverProximity)){
            if(fullRevolverProximity){authoredScaleEpoch[side]=epoch;authoredScaleRender[side]=anchorRenders;}
            publishNativeHandMeshPose(meshes[side],fingerNodes[side],drawn,revolverPreviewFingers);
            notePresented(side,drawn);
        }
    }
    // R30 row 5: a hand the script drew on a two-hand tool (VR_HandDisplayRoot: the
    // cutters' second handle) was placed in the tool's frame from the primary hand's
    // served root; when the primary's tool latch moved the tool this render, the
    // hand is moved by the same (this render's root x served root^-1).
    for(unsigned s=0;s<2;++s){
        const unsigned p=1-s;auto& drawn=scriptRootDrawn[s];
        if(!drawn.set||!meshes[s]||toolLatchFrame[p]!=anchorRenders||!anchorServed[p].rootValid)continue;
        const Matrix delta=multiply(toolLatchRoot[p],inverseRigid(anchorServed[p].root));
        const Matrix moved=multiply(delta,drawn.root);
        if(!rigidMatrix(delta)||!rigidMatrix(moved))continue;
        publishNativeHandMeshPose(meshes[s],fingerNodes[s],moved,drawn.fingers);
        if(presentShown[s])presentRoot[s]=moved;
    }
    // R37 U1 row 17: a hand drawn on a root on the held gun (the loading hand during the
    // aligned travel) is redrawn on the gun with THIS render's correction once the gun's
    // hand has rendered (it may have rendered first, with the last render's correction).
    for(unsigned s=0;s<2;++s){
        auto& drawn=scriptRootDrawn[s];const auto& r=scriptHandDisplayRoots[s];
        if(!drawn.set||!meshes[s]||!r.set||!(r.onHeld||r.onMesh)||r.epoch!=epoch)continue;
        Matrix moved;if(r.onMesh?!meshDisplayRoot(r,moved):!heldDisplayRoot(epoch,r,true,moved))continue;
        drawn.root=moved;
        publishNativeHandMeshPose(meshes[s],fingerNodes[s],moved,drawn.fingers);
        if(presentShown[s])presentRoot[s]=moved;
    }
    applyNativeHeldLatches(epoch);           // R37 U1 row 17: round/shell meshes on the drawn gun
    renderScriptAimReticle(epoch);           // R37 U1 row 2: the reticle on the drawn muzzle
    renderNativeGripZoneMeshes(epoch,worldFromLocal);   // R37 U1 row 14: zones on their drawn frames
    measureDrawnPairProbes(epoch);           // R37 U1 fixture probe (read-only)
    measureAimPairProbe(epoch,comparableSupport&&aimSupportValid?&aimSupport:nullptr,nativePumpDisplaySide());   // R37 U2 fixture probe (read-only)
    measureInsideProbe(epoch);               // R37 U2 row 9 fixture probe (read-only)
    measureShotProbeFrame(epoch);            // R37 debug 2a item 7 fixture probe (read-only)
    measureInsertionProbe(epoch);            // R37 debug 2d row 17 fixture probe (read-only)
    // R37 U2 row 3: the support controller published before the gun hand rendered must be the
    // one the slide hand then rendered from (bounded diagnostic).
    {const unsigned s=nativePumpDisplaySide();
     if(comparableSupport&&aimSupportValid&&s<2&&renderControllerFrame[s]==anchorRenders){
         const Vec3 d{aimSupport.m[3]-renderController[s].m[3],aimSupport.m[7]-renderController[s].m[7],aimSupport.m[11]-renderController[s].m[11]};
         static unsigned reports=0;
         if(dot(d,d)>.001f*.001f&&log&&reports<16){++reports;log("Two-hand aim support mismatch: side=%u mm=%.2f (published vs drawn controller)",s,std::sqrt(dot(d,d))*1000.f);}
     }}
    {const uint64_t tickets[2]{physicalHands[0].ticket,physicalHands[1].ticket};measurePresentProbe(epoch,anchorRenders,tickets);}
    measurePumpProbe(epoch,anchorRenders);
    traceRenderCadence(epoch,anchorRenders,xr.displayTime());   // R37 U0 fixture probe (read-only)
    measureMirrorBones(epoch,anchorRenders);                     // R38 mirror fixture probe (read-only)
    sampleNativeShotgunDrawnParts(epoch);   // R36 fixture probe (read-only)
    samplePrivateRevolverDrawnParts(epoch,fullRevolverProximity,renderController);
    applyDisplayLatches(2,worldFromLocal,epoch);
    endDisplayLatchRender();
}
static bool runPrivateGunProductionFrame(void* mesh,void* const* nodes){
    auto& fixture=gunIndexInput;
    if(!gunProductionFrameProbe()||!fixture.rendererInput||fixture.rendererInput==fixture.rendererPresented)return false;
    if(probe||poseProbe||physicalHands[0].ticket||privateRendererPublications){++fixture.rendererErrors;return false;}
    fixture.rendererPresented=fixture.rendererInput;
    HandInput hand;
    hand.gripValid=hand.aimValid=fixture.rendererTracked;
    hand.triggerActive=hand.squeezeActive=true;hand.trigger=fixture.rendererTrigger;
    const bool joints=fixture.rendererTracked&&(fixture.rendererInput/240)%2==0;
    hand.jointPosesValid=joints;
    if(fixture.rendererHadJoints&&joints!=fixture.rendererLastJoints)++fixture.rendererJointChanges;
    fixture.rendererHadJoints=true;fixture.rendererLastJoints=joints;
    if(joints){
        Matrix item,model;
        if(!controllerWeaponPose(fixture.kind,identity(),item,model)){++fixture.rendererErrors;return false;}
        const auto wrist=transform(model,nativeHandLandmarks[1][0]);
        // This fixture exercises only the four palm landmarks. Unused joints
        // repeat the wrist with valid sample metadata; they are not claimed
        // as an anatomical skeleton and never generate finger curl/actions.
        for(auto& joint:hand.joints){
            joint.pose.orientation.w=1;joint.pose.position={wrist.x,wrist.y,wrist.z};joint.radius=.005f;
            joint.locationFlags=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
        }
        constexpr unsigned indices[4]{XR_HAND_JOINT_WRIST_EXT,XR_HAND_JOINT_INDEX_PROXIMAL_EXT,
            XR_HAND_JOINT_MIDDLE_PROXIMAL_EXT,XR_HAND_JOINT_LITTLE_PROXIMAL_EXT};
        for(unsigned i=0;i<4;++i){
            const auto point=transform(model,nativeHandLandmarks[1][i]);
            auto& joint=hand.joints[indices[i]];joint.pose.orientation.w=1;
            joint.pose.position={point.x,point.y,point.z};
        }
        XrHandJointLocationsEXT locations{XR_TYPE_HAND_JOINT_LOCATIONS_EXT,nullptr,XR_TRUE,XR_HAND_JOINT_COUNT_EXT,hand.joints};
        if(!handTracking::posesValid(locations)){++fixture.rendererErrors;return false;}
    }
    XrRuntime input;XrInputFixture::populateGunFrame(input,hand,1000000000+static_cast<XrTime>(fixture.rendererInput)*16666667);
    struct Scope {
        void* savedMeshes[2]{meshes[0],meshes[1]};void* savedNodes[19]{};
        TrackedPoseFallback savedGrip=gripFallback[1],savedPalm=palmFallback[1];
        TrackedPoseFallback savedLeftGrip=gripFallback[0],savedLeftPalm=palmFallback[0];
        PhysicalHand savedLeft=physicalHands[0];
        unsigned publications=0;GunIndexInputFixture& fixture;
        Scope(void* mesh,void* const* nodes,GunIndexInputFixture& f):fixture(f){
            std::memcpy(savedNodes,fingerNodes[1],sizeof(savedNodes));meshes[0]=nullptr;meshes[1]=mesh;
            std::memcpy(fingerNodes[1],nodes,sizeof(savedNodes));
            gripFallback[1]=fixture.rendererGrip;palmFallback[1]=fixture.rendererPalm;
            privateRendererPublications=&publications;
        }
        ~Scope(){
            privateRendererPublications=nullptr;
            fixture.rendererGrip=gripFallback[1];fixture.rendererPalm=palmFallback[1];
            meshes[0]=savedMeshes[0];meshes[1]=savedMeshes[1];
            std::memcpy(fingerNodes[1],savedNodes,sizeof(savedNodes));
            gripFallback[1]=savedGrip;palmFallback[1]=savedPalm;
            gripFallback[0]=savedLeftGrip;palmFallback[0]=savedLeftPalm;physicalHands[0]=savedLeft;
        }
    } scope(mesh,nodes,fixture);
    const bool wasRetained=physicalHands[1].retained;
    renderNativeHands(input,fixture.rendererOrigin,fixture.epoch);
    ++fixture.rendererFrames;
    if(scope.publications){++fixture.rendererPublished;if(!physicalHands[1].retained)++fixture.presented;}
    if(physicalHands[1].retained){
        ++fixture.retainedFrames;if(!wasRetained)++fixture.retainedEntries;
        Matrix root;Vec3 point{};bool pressed=false;NativeHandTouch touches[128]{};unsigned count=0;
        const auto ticket=physicalHands[1].ticket;
        if(nativeGunIndexTicket(fixture.epoch,fixture.kind)||readNativeGunIndexState(fixture.epoch,fixture.kind,pressed)||
           readNativeToolRoot(fixture.epoch,1,fixture.kind+1,root)||readNativeHandRoot(fixture.epoch,1,root)||
           readNativeHandPoint(fixture.epoch,1,-1,point)||readNativeHandGripEdge(ticket,nativeHandPhysicsStep(ticket))||
           readNativeHandTouches(ticket,nativeHandPhysicsStep(ticket),touches,count)||count)++fixture.retainedErrors;
        if(!scope.publications)++fixture.rendererErrors;
    }else if(wasRetained&&physicalHands[1].ticket)++fixture.retainedRecovered;
    return scope.publications!=0;
}
// R37 U5 row 18 fixture probe (read-only): a skinned display AS DRAWN. Sampled once the frame is
// drawn (endScriptGunDisplayFrame), from the skin palette the renderer used. Ghidra (build 1421
// exe): palette build 0x140338720 = for skeleton bone i (skeleton *(*(mesh+0x400)+200), bones at
// +0x18, inverse bind = bone+0xd0 via 0x1404a6210), palette[i] at *(mesh+0x300)+i*0x40 =
// inverse(mesh world, cached +0x1b8) x boneState[i] world (+0x298[i] +0x7c) x inverse bind; rebuilt
// only when mesh+0x1b0 is set or the mesh node's transform counter (+0xe0) differs from +0x1b4.
// The drawn bone = mesh world (+0x88) x palette[i] x bind (inverse of +0xd0), origin. Compared with
// the bone states' own world matrices (what the script reads) and between bones (independent
// reference: the strip length the script asked for is reported by the history).
namespace {
struct SkinProbe {
    bool configured=false;uint64_t epoch=0;EntityIdentity id{};int bone[3]{-1,-1,-1};
    Vec3 spoolLocal{},firstSpool{};
    float spoolTravel=0.f;
    unsigned samples=0,current=0,unresolved=0,diverged=0,cpuSkinned=0,logs=0,flag=0,shown=0;   // shown: field 23
    float drawn[2][3]{},state[2][3]{},err[3]{};   // [0 max / 1 last][pair 0 tip-spool, 1 far-spool]
    float scaleMax[3]{},scaleLast[3]{};            // the matrix palette's scale at each bone (W x palette, max column norm)
    float dqLoss=0;                                // max |dual-quaternion drawn - matrix palette| over the bones (mm)
};
SkinProbe skinProbe;
inline float skinDist(Vec3 a,Vec3 b){const Vec3 d=subtract(a,b);return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);}
int skinBoneIndex(void* mesh,const char* name){
    Matrix ignored;if(!mesh||!name||!readNativeMeshBoneWorld(mesh,name,ignored))return -1;
    // The bone state the name resolves to, located in the skeleton-ordered state vector.
    const size_t length=std::strlen(name);if(!length||length>=64)return -1;
    struct ShortName{char text[16];uint64_t length,capacity;};struct LongName{const char* pointer;char pad[8];uint64_t length,capacity;};
    ShortName s{};LongName l{name,{},length,63};const void* text=nullptr;
    if(length<16){std::memcpy(s.text,name,length);s.length=length;s.capacity=15;text=&s;}else text=&l;
    void* state=reinterpret_cast<void* (*)(void*,const void*)>(base+bvr::retail::mesh_bone_by_name)(mesh,text);if(!state)return -1;
    auto* const* begin=*reinterpret_cast<void* const* const*>(static_cast<unsigned char*>(mesh)+0x298);
    auto* const* end=*reinterpret_cast<void* const* const*>(static_cast<unsigned char*>(mesh)+0x2a0);
    if(!begin||end<begin||end-begin>512)return -1;
    for(long i=0;i<end-begin;++i)if(begin[i]==state)return int(i);
    return -1;
}
bool skinDrawnBone(void* mesh,int index,Vec3& drawn,Vec3& state,float& scale,Vec3& drawnMatrix,Vec3 local){
    auto* m=static_cast<unsigned char*>(mesh);
    auto* const* begin=*reinterpret_cast<void* const* const*>(m+0x298);
    auto* const* end=*reinterpret_cast<void* const* const*>(m+0x2a0);
    if(index<0||!begin||end-begin<=index||!begin[index])return false;
    Matrix world;std::memcpy(&world,static_cast<unsigned char*>(begin[index])+0x7c,sizeof(world));
    state=transform(world,local);
    void* holder=*reinterpret_cast<void**>(m+0x400);if(!holder)return false;
    void* skeleton=*reinterpret_cast<void**>(static_cast<unsigned char*>(holder)+200);if(!skeleton)return false;
    auto* const* bones=*reinterpret_cast<void* const* const*>(static_cast<unsigned char*>(skeleton)+0x18);
    auto* const* bonesEnd=*reinterpret_cast<void* const* const*>(static_cast<unsigned char*>(skeleton)+0x20);
    const auto* palette=*reinterpret_cast<const unsigned char* const*>(m+0x300);
    if(!bones||bonesEnd-bones<=index||!bones[index]||!palette)return false;
    const auto* inverseBind=reinterpret_cast<const unsigned char* (*)(void*)>(base+bvr::retail::bone_inverse_bind)(bones[index]);
    Matrix ib,p,meshWorld;std::memcpy(&ib,inverseBind,sizeof(ib));std::memcpy(&p,palette+size_t(index)*0x40,sizeof(p));
    std::memcpy(&meshWorld,m+0x88,sizeof(meshWorld));
    if(!affineMatrix(ib)||!affineMatrix(p)||!affineMatrix(meshWorld))return false;
    const Matrix wp=multiply(meshWorld,p);scale=0;
    for(unsigned c=0;c<3;++c)scale=std::max(scale,std::sqrt(wp.m[c]*wp.m[c]+wp.m[4+c]*wp.m[4+c]+wp.m[8+c]*wp.m[8+c]));
    const Matrix d=multiply(wp,inverseAffine(ib));
    drawnMatrix=transform(d,local);
    // R37 U5: the GPU skins with DUAL QUATERNIONS (core/shaders/hpsl/deferred_base_vtx.hpsl avDualQuatBones,
    // dqmul = rotate(q, p) + translation), built by 0x140338720 at mesh+0x318 (0x20 per bone: rotation
    // quaternion x,y,z,w from the palette matrix, then 0.5 t q). A palette's SCALE is lost there. The drawn
    // bone = mesh world x (rotate(q, bind position) + palette translation).
    const auto* dq=*reinterpret_cast<const float* const*>(m+0x318);
    if(!dq)return false;
    const float* q=dq+size_t(index)*8;const float qn=std::sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);
    if(!(qn>1e-6f)||!std::isfinite(qn))return false;
    const Vec3 u{q[0]/qn,q[1]/qn,q[2]/qn};const float w=q[3]/qn;
    const Vec3 b=transform(inverseAffine(ib),local);
    // rotate(q, b) = b + 2 u x (u x b + w b)
    const Vec3 c1{u.y*b.z-u.z*b.y+w*b.x,u.z*b.x-u.x*b.z+w*b.y,u.x*b.y-u.y*b.x+w*b.z};
    const Vec3 r{b.x+2*(u.y*c1.z-u.z*c1.y),b.y+2*(u.z*c1.x-u.x*c1.z),b.z+2*(u.x*c1.y-u.y*c1.x)};
    drawn=transform(meshWorld,Vec3{r.x+p.m[3],r.y+p.m[7],r.z+p.m[11]});
    return finite(drawn)&&finite(state)&&finite(drawnMatrix);
}
}
bool configureNativeSkinProbe(uint64_t epoch,const EntityIdentity& id,const char* tip,const char* farBone,const char* spool,
                              Vec3 spoolLocal){
    skinProbe=SkinProbe{};
    void* mesh=resolveMeshEntity(id);if(!mesh||epoch!=generation)return false;
    const char* names[3]{tip,farBone,spool};
    for(unsigned i=0;i<3;++i)skinProbe.bone[i]=skinBoneIndex(mesh,names[i]);
    if(skinProbe.bone[0]<0||skinProbe.bone[1]<0||skinProbe.bone[2]<0||!finite(spoolLocal))return false;
    skinProbe.configured=true;skinProbe.epoch=epoch;skinProbe.id=id;
    skinProbe.spoolLocal=spoolLocal;
    log("Skin probe: configured bones=%d,%d,%d",skinProbe.bone[0],skinProbe.bone[1],skinProbe.bone[2]);
    return true;
}
void sampleNativeSkinProbe(){
    auto& p=skinProbe;if(!p.configured||!base)return;
    if(p.epoch!=generation){p.configured=false;return;}
    void* mesh=resolveMeshEntity(p.id);if(!mesh){++p.unresolved;return;}
    auto* m=static_cast<unsigned char*>(mesh);
    Vec3 drawn[3],state[3],drawnMatrix[3];float scale[3]{};
    for(unsigned i=0;i<3;++i)
        if(!skinDrawnBone(mesh,p.bone[i],drawn[i],state[i],scale[i],drawnMatrix[i],i==2?p.spoolLocal:Vec3{})){
            ++p.unresolved;return;
        }
    ++p.samples;
    if(p.samples==1)p.firstSpool=drawn[2];
    p.spoolTravel=std::max(p.spoolTravel,skinDist(drawn[2],p.firstSpool)*1000.f);
    for(unsigned i=0;i<3;++i){p.scaleLast[i]=scale[i];p.scaleMax[i]=p.samples==1?scale[i]:std::max(p.scaleMax[i],scale[i]);}
    // "shown": bone 0 drawn (dual quaternion) within 0.25 m of bone 2 (e.g. a tin lid on its tin).
    if(skinDist(drawn[0],drawn[2])<=.25f)++p.shown;
    for(unsigned i=0;i<3;++i)p.dqLoss=std::max(p.dqLoss,skinDist(drawn[i],drawnMatrix[i])*1000.f);
    const bool current=*reinterpret_cast<const int*>(m+0x1b4)==*reinterpret_cast<const int*>(m+0xe0);if(current)++p.current;
    p.flag=*(m+0x1b0);
    {unsigned count=0;submeshEntity3D(mesh,0,count);unsigned cpu=0;
     for(unsigned i=0;i<count&&i<8;++i){unsigned n=0;unsigned char* e=submeshEntity3D(mesh,i,n);if(e&&*reinterpret_cast<void* const*>(e-0x78+0x1d8))++cpu;}
     p.cpuSkinned=cpu;}
    const float dTip=skinDist(drawn[0],drawn[2])*1000.f,dFar=skinDist(drawn[1],drawn[2])*1000.f;
    const float sTip=skinDist(state[0],state[2])*1000.f,sFar=skinDist(state[1],state[2])*1000.f;
    p.drawn[1][0]=dTip;p.drawn[1][1]=dFar;p.state[1][0]=sTip;p.state[1][1]=sFar;
    if(p.samples==1){p.drawn[0][0]=dTip;p.drawn[0][1]=dFar;p.state[0][0]=sTip;p.state[0][1]=sFar;}
    p.drawn[0][0]=std::max(p.drawn[0][0],dTip);p.drawn[0][1]=std::max(p.drawn[0][1],dFar);
    p.state[0][0]=std::max(p.state[0][0],sTip);p.state[0][1]=std::max(p.state[0][1],sFar);
    for(unsigned i=0;i<3;++i)p.err[i]=std::max(p.err[i],skinDist(drawn[i],state[i])*1000.f);
    if(std::fabs(dTip-sTip)>20.f||std::fabs(dFar-sFar)>20.f)++p.diverged;
    if(p.logs<24&&(p.samples<=6||std::fabs(dFar-sFar)>20.f)){++p.logs;
        log("Skin probe: sample=%u drawnTipMm=%.1f drawnFarMm=%.1f stateTipMm=%.1f stateFarMm=%.1f current=%d flag=%u cpuSkinned=%u scale=%.4f/%.4f/%.4f",
            p.samples,dTip,dFar,sTip,sFar,current?1:0,p.flag,p.cpuSkinned,scale[0],scale[1],scale[2]);}
}
// Fields: 0 samples, 1 palette current, 2 unresolved, 3 diverged (> 20 mm between drawn and state
// spacing), 4/5 drawn tip-spool max/last (mm), 6/7 drawn far-spool max/last, 8/9 state tip-spool
// max/last, 10/11 state far-spool max/last, 12..14 drawn-vs-state error max per bone (mm), 15 CPU
// skinned submeshes, 16 configured, 17..19 skin scale max per bone (1 = as authored, ~0 =
// collapsed in the matrix palette; the GPU's dual quaternions drop it), 20..22 last, 23 renders with
// bone 0 drawn within 0.25 m of bone 2, 24 max dual-quaternion vs matrix-palette difference (mm).
float readNativeSkinProbe(uint64_t epoch,unsigned field){
    const auto& p=skinProbe;if(epoch!=generation)return -1.f;
    switch(field){
    case 0:return float(p.samples);case 1:return float(p.current);case 2:return float(p.unresolved);case 3:return float(p.diverged);
    case 4:return p.drawn[0][0];case 5:return p.drawn[1][0];case 6:return p.drawn[0][1];case 7:return p.drawn[1][1];
    case 8:return p.state[0][0];case 9:return p.state[1][0];case 10:return p.state[0][1];case 11:return p.state[1][1];
    case 12:return p.err[0];case 13:return p.err[1];case 14:return p.err[2];case 15:return float(p.cpuSkinned);
    case 16:return p.configured?1.f:0.f;
    case 17:case 18:case 19:return p.scaleMax[field-17];case 20:case 21:case 22:return p.scaleLast[field-20];
    case 23:return float(p.shown);case 24:return p.dqLoss;case 25:return p.spoolTravel;
    default:return -1.f;}
}
bool resetNativeSkinProbe(uint64_t epoch){
    auto& p=skinProbe;if(epoch!=generation||!p.configured)return false;
    p.samples=p.current=p.unresolved=p.diverged=p.shown=0;p.dqLoss=p.spoolTravel=0;for(auto& a:p.drawn)for(auto& v:a)v=0;for(auto& a:p.state)for(auto& v:a)v=0;for(auto& v:p.err)v=0;for(auto& v:p.scaleMax)v=0;
    return true;
}
}
