// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "reload_grip.h"
#include "health_pose.h"
#include "weapon_support_pose_180.h"
#include "mechanism_grip.h"
namespace bvr {
enum class HandTool : unsigned {Free,Revolver,Shotgun,RevolverRound,ShotgunRound,ShotgunPump,Lantern,Grenade,Flare,GrenadePin,GasGrenade,GasGrenadePin,FlarePlug,Fuel,FuelBottle,Bandage,Medkit,BandageLid,LanternCord,RevolverSupport,
    // Batch K3b: readied key items held with Henri's native idle grips.
    PuzzleKey,PuzzleWheel,PuzzleDynamite,PuzzleHandle,PuzzleFuse,
    // Batch H1: authored mechanism grips (contact-derived: the finger pose
    // closes at the hand's pinned/physical root). Bunker has no native hand
    // animation for doors, levers or valves; each uses Henri's closest grip.
    MechBar,MechWheel,KeyTurn,
    // Batch D: the native pocket watch (stopwatch_hand.ent) in Henri's hold.
    PocketWatch,
    // Batch T: the wrench and the chain cutters (append only: scripts publish
    // raw numbers). Carry holds, the wrench head/handle and the two cutter handles.
    PuzzleWrench,PuzzleCutters,WrenchHead,WrenchHandle,CuttersSecond,CuttersPrimary,
    // Batch F (fire family): bottles, petrol bombs, the lighter and the torch,
    // each in Henri's authored hold; MolotovLighter is his left lighter at the rag.
    EmptyBottle,EmptyMolotov,Molotov,Lighter,LighterLit,Torch,MolotovLighter,
    // The off hand on the canister lid or the bottle cork (Henri's left hand
    // on the canister while pouring).
    FuelLid,
    // Batch H: the bandage roll (left, tool_bandage_use_larm at 0.8 s), the
    // cloth end (right, the 2.0 s wrap), the medkit bottle (left) and cork
    // (right) from tool_medkit_use, and the gas mask carrier (Henri's T-handle
    // grip; no native hold of the loose mask exists).
    BandageRoll,BandageEnd,MedkitBottle,MedkitCork,GasMask,
    // 2026-11-13: the carried cloth piece pinched by one corner (authored in
    // Blender, assets/custom-hand-poses.json cloth_pinch; no native hold exists).
    ClothPinch,
    // R29 (user on 1327: "There's no native hand pose nor anchoring for the
    // meat item. Also, it appeared next to me, floating in the air"): the meat
    // chunk (PlayerState_UsingMeat) in Henri's own hold, tool_meat_idle.
    Meat,FuseTurn,RabbitDoll,
    // R88ad physical ladders (user 2026-12-05): a hand gripping a ladder rail, drawn pinned at its grab point in
    // Henri's own rail hold (climb_idle_left at 0 s, each arm's own curve; no mirroring).
    LadderRailLeft,LadderRailRight};
inline constexpr unsigned handToolLast=static_cast<unsigned>(HandTool::LadderRailRight);
// Scripts publish raw tool numbers (physical_ladder_patches.py uses 52/53).
static_assert(static_cast<unsigned>(HandTool::LadderRailLeft)==52&&static_cast<unsigned>(HandTool::LadderRailRight)==53);
// Tools drawn with a custom authored pose (mechanism_grip.h), else -1. The
// medkit cork: natively Henri flicks it off and never holds it, so his clip
// at 4 s showed no hold; the cork pinch is authored on the real cork size.
inline int customToolPose(HandTool tool){
    return tool==HandTool::MedkitCork?static_cast<int>(customPose_cork_pinch):
        tool==HandTool::ClothPinch?static_cast<int>(customPose_cloth_pinch):
        tool==HandTool::GasMask?static_cast<int>(customPose_gas_mask_hold):-1;
}
// Authored hold clip of a fire/health-family tool, the arm it was authored on
// and the clip time of the hold.
inline const char* fireToolClip(HandTool tool,unsigned& clipSide,float& time){
    clipSide=1;time=0;
    switch(tool){
    // R24 #9: the measured native holds (assets/health-part-grip.json bandage):
    // the left hand holds the roll's spool constant around 1.8 s, the right
    // hand holds the free cloth end around 0.9 s (were 0.8 s and 2.0 s, times
    // at which Henri's hands are not on those parts).
    case HandTool::BandageRoll:clipSide=0;time=1.8f;return "tool_bandage_use_larm";
    case HandTool::BandageEnd:time=.9f;return "tool_bandage_use_rarm";
    case HandTool::MedkitBottle:clipSide=0;time=4.5f;return "tool_medkit_use_larm";
    case HandTool::MedkitCork:time=4.f;return "tool_medkit_use_rarm";
    case HandTool::PuzzleWrench:return "tool_wrench_idle";
    // R88 (user on 1817: the head hand "goes through the wrench instead of gripping the top"): Henri's
    // left hand ON the head during the native two-hand unscrew, at 0.633 s (frame 20, before the turn).
    case HandTool::WrenchHead:clipSide=0;time=19.f/30.f;return "tool_wrench_unscrew_x2_bolt_larm";
    case HandTool::WrenchHandle:return "tool_wrench_focus_idle_rarm";
    case HandTool::KeyTurn:time=1.5f;return "tool_key_use_rarm";
    case HandTool::FuseTurn:time=2.60f;return "tool_fuse_use_rarm";
    case HandTool::EmptyBottle:return "tool_bottle_idle";
    case HandTool::EmptyMolotov:return "tool_empty_molotov_idle";
    case HandTool::Molotov:return "tool_molotov_idle";
    case HandTool::Lighter:return "tool_lighter_idle";
    case HandTool::LighterLit:return "tool_lighter_idle_lit";
    case HandTool::Torch:return "tool_torch_idle";
    case HandTool::MolotovLighter:clipSide=0;return "tool_molotov_focus_idle_larm";
    case HandTool::FuelLid:clipSide=0;return "tool_fuel_focus_idle_larm";
    case HandTool::Meat:return "tool_meat_idle";
    case HandTool::RabbitDoll:return "tool_rabbit_idle";
    case HandTool::LadderRailLeft:clipSide=0;return "climb_idle_left_larm";
    case HandTool::LadderRailRight:return "climb_idle_left_rarm";
    default:return nullptr;
    }
}
// The item axis reflected when a fire/health-family hold is drawn on the hand it was
// not authored on (transferReflectedItemFrame). R18g: the lighter, torch, temporary
// lighter and gas mask reflect X (their up axis is Y). R38 A1, from the native
// meshes: the empty bottle is round about Y (X: 0.1% asymmetry, neck kept up); the
// petrol bomb and empty petrol bomb bottle reflect Z (the rag hangs at z ~0.7 mm,
// x 4 mm); the meat chunk is most symmetric about Z (4.5%; X 45%). Others keep the
// axial (Y) transfer they had.
inline unsigned fireToolMirrorAxis(HandTool tool){
    switch(tool){
    case HandTool::Lighter:case HandTool::LighterLit:case HandTool::MolotovLighter:case HandTool::Torch:case HandTool::GasMask:
    case HandTool::RabbitDoll:case HandTool::EmptyBottle:case HandTool::FuseTurn:return 0;
    case HandTool::WrenchHead:case HandTool::WrenchHandle:
    case HandTool::EmptyMolotov:case HandTool::Molotov:case HandTool::Meat:return 2;
    default:return 1;
    }
}
// R27: tools whose item is DRAWN BY A SCRIPT from the hand root (no physics
// hold): the lantern, throwables before the throw, fuel, the bandage tin and
// medkit bag, readied key items, the watch, wrench and cutters carry/handle
// holds, bottles, lighter, torch, gas mask, cloth, the bandage roll and end and
// the medkit bottle. Not the hands placed on a part by contact or by a script
// display root (plugs, lid, cord, pump, support, mechanism grips, key turn,
// wrench head, second cutter handle, cork, fuel lid), nor guns and rounds.
inline bool scriptCarriedHandTool(HandTool tool){
    const unsigned k=static_cast<unsigned>(tool);
    if(k==6||k==7||k==8||k==10||(k>=13&&k<=16))return true;
    if(k>=static_cast<unsigned>(HandTool::PuzzleKey)&&k<=static_cast<unsigned>(HandTool::PuzzleFuse))return true;
    switch(tool){
    case HandTool::PocketWatch:case HandTool::PuzzleWrench:case HandTool::PuzzleCutters:case HandTool::WrenchHandle:
    case HandTool::CuttersPrimary:case HandTool::EmptyBottle:case HandTool::EmptyMolotov:case HandTool::Molotov:
    case HandTool::Lighter:case HandTool::LighterLit:case HandTool::Torch:case HandTool::MolotovLighter:
    case HandTool::BandageRoll:case HandTool::BandageEnd:case HandTool::MedkitBottle:case HandTool::GasMask:
    case HandTool::ClothPinch:return true;
    // R29 (user on 1327: "The hand anchoring for the gas canister lid didn't
    // work"): the cap is now drawn in this hand from its item pose.
    case HandTool::RabbitDoll:case HandTool::FuelLid:case HandTool::Meat:return true;
    default:return false;
    }
}
inline constexpr unsigned handToolPuzzleFirst=static_cast<unsigned>(HandTool::PuzzleKey);
inline constexpr unsigned handToolPuzzleLast=static_cast<unsigned>(HandTool::PuzzleFuse);
inline constexpr unsigned handToolMechFirst=static_cast<unsigned>(HandTool::MechBar);
// Native right-arm hold clip of a readied key item (player_bunker.ent), kind 0..6.
inline const char* puzzleHandClipName(unsigned kind) {
    static const char* const names[]{"tool_key_idle","tool_wheel_idle","tool_dynamite_idle","tool_detonator_handle_idle","tool_fuse_idle",
        "tool_wrench_idle","tool_cutter_idle"};
    return kind<7?names[kind]:nullptr;
}
// Readied pose kind -> hand tool number (kinds 5/6 follow PocketWatch).
inline unsigned puzzleToolForKind(unsigned kind){return kind<5?static_cast<unsigned>(HandTool::PuzzleKey)+kind:static_cast<unsigned>(HandTool::PuzzleWrench)+(kind-5);}
inline bool validHandTool(unsigned side,unsigned kind) {
    // Weapon, ammunition and forend roles are assigned independently from
    // native logical equip slots. Admission/ownership remains a host check.
    if(side<2&&kind>=1&&kind<=5)return true;
    if(side<2&&kind==static_cast<unsigned>(HandTool::RevolverSupport))return true;
    // Readied key items: either display hand (the bag's off-hand).
    if(side<2&&kind>=handToolPuzzleFirst&&kind<=handToolLast)return true;
    // Batch D-b: the lantern and its pull cord in either hand.
    if(side<2&&(kind==static_cast<unsigned>(HandTool::Lantern)||kind==static_cast<unsigned>(HandTool::LanternCord)))return true;
    // R38 A1/A2 (left-handed parity): the native right-slot families (grenades, flare,
    // fuel, fuel bottle, bandage tin, medkit) are held by the hand that took them, and
    // their work-hand parts (pins, flare cap, bandage lid) by the other hand, so both
    // roles are valid on either side. Ownership/admission remains the host's check.
    if(side<2&&kind>=7&&kind<=17)return true;
    return side<2 && kind<=handToolLast && (!kind || (side==0 ? (kind>=3&&kind<=6)||kind==9||kind==11||kind==12||kind==17 : kind<=2||kind==7||kind==8||kind==10||kind==18||(kind>=13&&kind<=16)));
}
inline bool contactDerivedHandTool(HandTool tool) {
    return tool==HandTool::FlarePlug||tool==HandTool::BandageLid||tool==HandTool::LanternCord||
        tool==HandTool::ShotgunPump||tool==HandTool::RevolverSupport||
        tool==HandTool::MechBar||tool==HandTool::MechWheel||tool==HandTool::KeyTurn;
}
inline bool controllerRootHandTool(HandTool tool) {
    // Native equipped tools use the calibrated controller frame. Ammunition
    // is acquired by a Free hand and must preserve THAT coordinate source
    // through source staging/recovery and release, like other contact poses.
    // Authored fingers alone are not permission to retire a held hand lease.
    return tool!=HandTool::Free&&tool!=HandTool::RevolverRound&&tool!=HandTool::ShotgunRound&&
        tool!=HandTool::GrenadePin&&tool!=HandTool::GasGrenadePin&&!contactDerivedHandTool(tool);
}
inline bool toolHandPose(unsigned side,HandTool tool,Matrix (&fingers)[19]) {
    if(!validHandTool(side,static_cast<unsigned>(tool)))return false;
    if(customToolPose(tool)>=0){Matrix socket;return customHandPose(static_cast<unsigned>(customToolPose(tool)),side,fingers,socket);}
    if(tool==HandTool::RevolverSupport) {
        Matrix grip;return authoredSupportPoseForHand180(0,0,side,grip,fingers);
    }
    if(tool==HandTool::LanternCord) {
        const int clip=findAuthoredHandClip("player_magnetlampe_chargeup_pull_1_rarm",1);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    // R38 A1/A2: the right-arm holds and the left-arm work poses on either hand through
    // the generated rig transfer (authoredPoseForHand: identical to authoredHandPose on
    // the authored side).
    if(tool==HandTool::BandageLid)return side==0?healthLidFingerPose(fingers):healthLidFingerPoseForHand(side,fingers);
    if(tool==HandTool::Bandage||tool==HandTool::Medkit)return healthFingerPose(tool==HandTool::Bandage?0:1,side,fingers);
    if(tool==HandTool::Fuel||tool==HandTool::FuelBottle) {
        const int clip=fuelHandClip(tool==HandTool::Fuel?0:1);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::GrenadePin||tool==HandTool::GasGrenadePin||tool==HandTool::FlarePlug) {
        const int clip=findAuthoredHandClip(tool==HandTool::GrenadePin?"tool_grenade_throw_larm":
            tool==HandTool::FlarePlug?"tool_flare_throw_larm":"tool_gas_grenade_throw_larm",0);
        // Native pin-pull starting pose. Alignment requires rendered validation.
        return side<2&&clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::Grenade||tool==HandTool::Flare||tool==HandTool::GasGrenade) {
        const int clip=throwableHandClip(tool==HandTool::Grenade?0:tool==HandTool::Flare?1:2);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::Lantern) {
        const int clip=findAuthoredHandClip("tool_magnetlampe_idle_larm",0);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::ShotgunPump) {
        const int clip=findAuthoredHandClip("player_shotgun_aim_idle_larm",0);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::Revolver||tool==HandTool::Shotgun) {
        const int clip=weaponHandClip(tool==HandTool::Revolver?0:1);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::MechBar||tool==HandTool::MechWheel||tool==HandTool::KeyTurn) {
        // Bar (lever, handle): Henri's wrench-handle hold. Valve rim: his hold
        // of the lockdown wheel. Key turn: tool_key_use mid-turn (his wrist
        // turns ~0.7-2.2 s; the native unlock fires at 1.75 s).
        const char* name=tool==HandTool::MechBar?"tool_wrench_idle":tool==HandTool::MechWheel?"tool_wheel_idle":"tool_key_use_rarm";
        const int clip=findAuthoredHandClip(name,1);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,tool==HandTool::KeyTurn?1.5f:0.f,fingers);
    }
    if(static_cast<unsigned>(tool)>=handToolPuzzleFirst&&static_cast<unsigned>(tool)<=handToolPuzzleLast) {
        // Henri's authored right-hand hold, transferred to the left rig when needed.
        const int clip=findAuthoredHandClip(puzzleHandClipName(static_cast<unsigned>(tool)-handToolPuzzleFirst),1);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::PuzzleWrench||tool==HandTool::PuzzleCutters) {
        const bool leftCutter=tool==HandTool::PuzzleCutters&&side==0;
        const int clip=findAuthoredHandClip(tool==HandTool::PuzzleWrench?"tool_wrench_idle":
            leftCutter?"tool_cutter_focus_idle_larm":"tool_cutter_idle",leftCutter?0u:1u);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::CuttersSecond||tool==HandTool::CuttersPrimary) {
        // Each physical hand always wraps its native handle, whichever
        // hand currently owns the tool. Switching the owner changes the
        // driven anchor, not the side of the authored grip.
        const int clip=findAuthoredHandClip(side==0?"tool_cutter_focus_idle_larm":"tool_cutter_focus_idle_rarm",side);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::WrenchHead||tool==HandTool::WrenchHandle) {
        // Henri's two-hand ready holds; larm clips for the head and the second
        // cutter handle, rarm for the handle and the first cutter handle,
        // transferred to the other rig when that hand holds the role.
        const bool left=tool==HandTool::WrenchHead;
        // R88: the head hand uses the native unscrew hold (see fireToolClip), consistent with its socket.
        const char* name=left?"tool_wrench_unscrew_x2_bolt_larm":"tool_wrench_focus_idle_rarm";
        const int clip=findAuthoredHandClip(name,left?0:1);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,left?19.f/30.f:0.f,fingers);
    }
    {
        unsigned clipSide=1;float time=0;const char* name=fireToolClip(tool,clipSide,time);
        if(name){const int clip=findAuthoredHandClip(name,clipSide);
            return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,time,fingers);}
    }
    if(tool==HandTool::PocketWatch) {
        // Henri's native hold of the equipped stopwatch (tool_stopwatch_idle).
        const int clip=findAuthoredHandClip("tool_stopwatch_idle",1);
        return clip>=0&&authoredPoseForHand(static_cast<unsigned>(clip),side,0,fingers);
    }
    if(tool==HandTool::RevolverRound||tool==HandTool::ShotgunRound) {
        Matrix round;
        return reloadGripForHand(tool==HandTool::RevolverRound?0:1,side,round,fingers);
    }
    return false;
}
}
