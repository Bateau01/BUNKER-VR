// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R16 (user request 2026-11-11): live grip-zone tuning. Every threshold that
// decides whether a grip performs an action (take a pin, catch a cord, open a
// lid, seat a round, hold the pump, deposit at a body slot) reads its value here
// instead of a literal. Defaults are the previously baked literals, so with no
// override the behaviour is bit-identical. The VR settings page adjusts values
// live (scripts/grip_tuning_menu.hps), the profile keeps them, and the user's
// exported values become the new defaults (audit/.../grip-tuning-R16-plan.md).
#include "hand_frame.h"
#include <cmath>
#include <cstdint>
namespace bvr {
// R17 (user 2026-11-11, "If any part of my finger or hand is in the grip
// radius/zone, if I press grip, it should grip that part"): each grippable part
// has ONE zone, a sphere of this radius around the part where it currently is
// (exactly the sphere "Show grip zones" draws). A grip press with the palm or
// any fingertip inside it takes the part (hand_points.h). The 1178 split into
// a fingertip "reach" plus a separate "grab" distance is gone; those keys are
// not reused, because their meaning changed.
enum class GripTune : unsigned {
    GrenadePinZone,GasPinZone,PinLateral,
    FlareCapZone,LanternCordZone,HealthCapZone,
    ShotgunPortLateral,RevolverChamberLateral,RoundTravelLateral,RoundPullOut,
    KeyInsertLateral,KeyInsertPullOut,
    PumpZone,PumpRailSlack,CylinderReleaseReach,RevolverSupportZone,
    // Script grip zones (R17, scripts read them by key: VR_GripZoneRadius).
    FuelCapZone,FuelCorkZone,FuelSupportZone,FireHandoverZone,
    BandageRollZone,BandageClothZone,MedkitFlapZone,MedkitBottleZone,MedkitCorkZone,GasMaskPutOnZone,
    GasMaskFilterZone,WrenchHeadZone,CutterHandleReach,DetonatorZone,KeypadZone,
    BodySlotScale,
    // R38 A3: appended (indices of the earlier keys unchanged).
    ItemHoldZone,RoundSeatFraction,
    Count
};
struct GripTuneInfo {const char* key;const char* label;float def,min,max,step;};
// key: profile attribute suffix (GripTune_<key>); label: VR menu text.
inline constexpr GripTuneInfo gripTuneInfo[static_cast<unsigned>(GripTune::Count)]{
    // Ring/plug centre: 6 cm, the old grab distance (the binding one of the pair).
    {"GrenadePinZone","Grenade pin: grip zone",.06f,.02f,.20f,.005f},
    {"GasPinZone","Gas grenade pin: grip zone",.06f,.02f,.20f,.005f},
    {"PinLateral","Pins and cords: sideways slack while pulling",.07f,.02f,.20f,.005f},
    // R18: the user's tuned value (profile GripTune_FlareCapZone=0.075, 2026-11-12).
    {"FlareCapZone","Flare cap: grip zone",.075f,.02f,.20f,.005f},
    // Around the lantern body. 18 cm was calibrated for the palm point only;
    // with every hand point counting (R17) that reached a grip 23 cm away
    // (1184a lanternright far-grip history). 12 cm keeps the nearest point
    // about where the old palm limit put the fingertips.
    {"LanternCordZone","Flashlight ripcord: grip zone",.12f,.05f,.30f,.01f},
    // Lid centre: the lid's own 4.5 cm radius plus 3.5 cm.
    {"HealthCapZone","Bandage/medkit cap: grip zone",.08f,.03f,.20f,.005f},
    // R88b (user 2026-11-27: bake the test-range launcher tuning into every launcher): the user's
    // values from profile BunkerVR_TestRange (ShotgunPortLateral .085, RevolverChamberLateral .07,
    // PumpZone .125, RevolverSupportZone .135, RoundSeatFraction .95; FlareCapZone .075 and
    // RoundTravelLateral .07 already were the defaults). A value saved in a profile still wins.
    {"ShotgunPortLateral","Shotgun port: sideways capture",.085f,.02f,.12f,.005f},
    {"RevolverChamberLateral","Revolver chamber: sideways capture",.07f,.015f,.10f,.005f},
    {"RoundTravelLateral","Rounds: sideways slack while inserting",.07f,.02f,.15f,.005f},
    {"RoundPullOut","Rounds: pull-out cancel distance",.05f,.02f,.12f,.005f},
    // R37 U4 row 5 (user on 1421: the key insertion cancels on a slight sideways move; decision:
    // the rounds' tolerance): once a key is aligned at its keyhole it rides the lock axis while the
    // CONTROLLER stays within this sideways distance of where it was at the alignment (and the
    // blade within 45 deg); it cancels after pulling back this far (scripts/key_lock.hps).
    {"KeyInsertLateral","Keys: sideways slack while inserting",.06f,.02f,.12f,.005f},
    {"KeyInsertPullOut","Keys: pull-out cancel distance",.05f,.02f,.12f,.005f},
    // The live pump grant (pump_grip_native_136.inc): 9 cm around the authored
    // pump grip at the slide's current travel, or touching the slide.
    // R27: measured from the slide's long axis (a tube), not from its centre.
    {"PumpZone","Shotgun pump: grip zone",.125f,.03f,.20f,.005f},
    // R37 U2 row 3: distance of the pump controller from the slide's RAIL LINE before the
    // grip lets go (was "PumpLateral", 15 cm from the grant position: a new key because the
    // meaning changed, so a saved old value is not applied to the new rule).
    {"PumpRailSlack","Shotgun pump: distance allowed while attaching",.25f,.05f,.40f,.005f},
    // A trigger press with the off-hand index fingertip on the latch (a button
    // press, not a grip); unchanged by R17.
    {"CylinderReleaseReach","Revolver cylinder release: press reach",.025f,.01f,.08f,.005f},
    // R24 (user: "Can't two-hand grip the revolver"): any hand point within this of
    // Henri's support-hand wrist on the held revolver plus a fresh grip press takes
    // the support grip (native_physics.cpp beginNativeSupportZoneIntent).
    {"RevolverSupportZone","Revolver: support hand grip zone",.135f,.03f,.20f,.005f},
    // Script zones: defaults are the literals each script used (measured then
    // from the controller grip point; now the nearest of controller, palm and
    // fingertips, with the 200 ms curl catch).
    {"FuelCapZone","Fuel canister cap",.06f,.02f,.20f,.005f},                    // fire_items BunkerVRFuelLid
    {"FuelCorkZone","Fuel bottle cork",.045f,.02f,.15f,.005f},
    {"FuelSupportZone","Fuel canister: support hand",.24f,.08f,.35f,.01f},     // body centre 15 cm up
    {"FireHandoverZone","Lighter/torch: other hand takes it",.09f,.03f,.20f,.005f},
    {"BandageRollZone","Bandage: pull the roll out",.07f,.02f,.20f,.005f},      // health_items tin mouth
    {"BandageClothZone","Bandage: cloth end",.08f,.02f,.20f,.005f},
    {"MedkitFlapZone","Medkit flap",.07f,.02f,.20f,.005f},
    {"MedkitBottleZone","Medkit bottle",.07f,.02f,.20f,.005f},
    {"MedkitCorkZone","Medkit cork",.045f,.02f,.15f,.005f},
    // R37 U5 (rows 6b, 13): "MedkitPickupZone" is retired (decision 2026-11-16: the kit leaves the hand at
    // the bottle take, so there is nothing to pick back up). The gas mask zones moved onto the mask: the
    // put-on zone is drawn on the carried mask's rim (the eyes entering it put the mask on); the take-off
    // zone (was "GasMaskZone", a 15 cm sphere 6 cm in front of the eyes, which the eyes were inside) is a
    // 7.5 cm sphere on the worn mask's front face piece (asset FK: 9.5 cm below and 9.2 cm in front of the
    // eyes, 13.2 cm away). New keys: a saved value of an old key is not applied to the new rule.
    {"GasMaskPutOnZone","Gas mask: put on (rim to the eyes)",.16f,.08f,.30f,.01f},
    {"GasMaskFilterZone","Gas mask: take off at the filter",.075f,.04f,.12f,.005f},
    {"WrenchHeadZone","Wrench: second hand on the head",.06f,.02f,.20f,.005f},  // tool_use
    // R37 U4 row 7 (was "CutterHandleZone", 12 cm around ONE point midway between the handles,
    // ~5 cm from each): the second hand's nearest point within this of its HANDLE (the handle's
    // grip segment, live bones) takes it; one zone is shown on each handle. A new key because the
    // meaning changed (a saved value of the old key is not applied to the new rule).
    {"CutterHandleReach","Bolt cutters: second hand from its handle",.07f,.03f,.20f,.005f},
    {"DetonatorZone","Detonator plunger bar",.10f,.03f,.20f,.005f},             // from the bar axis
    {"KeypadZone","Keypad/combination lock face",.07f,.02f,.20f,.005f},        // touch_selection
    // The slot gestures refuse radii above 0.30 m (body_slot_gesture.h); the
    // largest authored slot radius is 0.125 m (body_slots.h), 0.25 m at x2.
    {"BodySlotScale","Holsters/shoulders/chest: zone size (x)",1.f,.5f,2.f,.05f},
    // R38 A3 (hand-over decision 2026-11-17): the other hand gripping a held grenade, flare, bandage tin or
    // medkit ELSEWHERE than its work part (outside the work-part zone) holds it with both hands; the
    // item transfers to that hand when the main hand lets go (fire_items BunkerVRUpdateWorkHold).
    {"ItemHoldZone","Held items: other hand holds it too",.10f,.04f,.25f,.005f},
    {"RoundSeatFraction","Ammunition insertion depth",.95f,.50f,.95f,.01f},
};
struct GripTuneState {
    float value[static_cast<unsigned>(GripTune::Count)]{};
    bool show=false;
    GripTuneState(){reset();}
    void reset(){for(unsigned i=0;i<static_cast<unsigned>(GripTune::Count);++i)value[i]=gripTuneInfo[i].def;}
};
inline GripTuneState& gripTuneState(){static GripTuneState state;return state;}
inline float gripTune(GripTune id){
    const unsigned i=static_cast<unsigned>(id);
    return i<static_cast<unsigned>(GripTune::Count)?gripTuneState().value[i]:0.f;
}
// Clamped to the entry's range; a non-finite value is refused.
inline bool setGripTune(unsigned index,float value){
    if(index>=static_cast<unsigned>(GripTune::Count)||!std::isfinite(value))return false;
    const auto& info=gripTuneInfo[index];
    gripTuneState().value[index]=value<info.min?info.min:(value>info.max?info.max:value);
    return true;
}
// Zones published by the consumers that evaluated them this frame (world space,
// metres). Display only: publishing never changes a decision.
// R37 U1 row 14 (user on 1421: "the grip zones appear to lerp"): the frame a zone
// belongs to. The zone is published at its world centre (decisions are unchanged)
// plus its position `local` in that frame at publication; the render places the
// zone mesh on the frame as DRAWN that render (native_hands.cpp).
enum GripZoneFrame : unsigned {
    GripZoneWorld=0,
    GripZoneHandLeft=1,GripZoneHandRight=2,   // on an item carried by that hand (its drawn hand root)
    GripZoneHeldLeft=3,GripZoneHeldRight=4,   // on the item physically held by that hand (Newton body, held render shift)
    GripZoneOrigin=5,                          // body slots: the tracking origin
    GripZoneHead=6,                            // R37 U5 row 13: the headset as drawn (worn gas mask); local given by the publisher
    GripZoneFrameCount=7
};
struct GripZone {unsigned id=0;Vec3 centre{};float radius=0;uint64_t stamp=0;unsigned part=0;unsigned frame=GripZoneWorld;Vec3 local{};};
struct GripZones {
    static constexpr unsigned capacity=16;
    GripZone zone[capacity]{};unsigned next=0;
    // `part` (R29): a zone shown as several spheres (the pump slide's tube)
    // keeps one live entry per part; part 0 keeps the near-position rule.
    void publish(GripTune id,Vec3 centre,float radius,uint64_t now,unsigned part=0,unsigned frame=GripZoneWorld,Vec3 local={}){
        if(!gripTuneState().show||!finite(centre)||!std::isfinite(radius)||radius<=0||radius>2.f)return;
        if(frame>=GripZoneFrameCount||!finite(local))frame=GripZoneWorld;
        const unsigned key=static_cast<unsigned>(id);
        // One live entry per (id, near position): replace instead of filling the ring.
        for(auto& z:zone)if(z.stamp&&z.id==key&&z.part==part){
            const Vec3 d{z.centre.x-centre.x,z.centre.y-centre.y,z.centre.z-centre.z};
            if(part||d.x*d.x+d.y*d.y+d.z*d.z<.15f*.15f){z={key,centre,radius,now,part,frame,local};return;}
        }
        zone[next++%capacity]={key,centre,radius,now,part,frame,local};
    }
    // R37 U1: publish with an owning frame. `resolver` (set by the runtime,
    // native_hands.cpp) gives that frame's pose at publication; without it, or when
    // the frame is not available, the zone is a world zone (as before).
    using FrameResolver=bool (*)(unsigned frame,Matrix& reference);
    FrameResolver resolver=nullptr;
    void publishFramed(GripTune id,Vec3 centre,float radius,uint64_t now,unsigned part,unsigned frame){
        Matrix ref=identity();
        if(frame==GripZoneWorld||frame>=GripZoneFrameCount||!resolver||!resolver(frame,ref)){publish(id,centre,radius,now,part);return;}
        publish(id,centre,radius,now,part,frame,transform(inverseRigid(ref),centre));
    }
    // Fresh (<= 150 ms) zones only.
    bool read(unsigned index,uint64_t now,GripZone& out)const{
        if(index>=capacity)return false;const auto& z=zone[index];
        if(!z.stamp||now<z.stamp||now-z.stamp>150)return false;
        out=z;return true;
    }
    void clear(){for(auto& z:zone)z=GripZone{};next=0;}
};
inline GripZones& gripZones(){static GripZones zones;return zones;}
// R38 A3 (hand-over decision 2026-11-17: a grip of the other hand ON an item's work part performs
// that action; a grip elsewhere on the item is a SOMA two-hand hold): the work-part zone the pin,
// flare-cap and health-lid consumers evaluated this frame. Decision data (never display-gated),
// read by the script's two-hand hold so it never takes a press made on the work part.
struct WorkPartZone {Vec3 centre{};float radius=0;uint64_t stamp=0;};
inline WorkPartZone& workPartZone(){static WorkPartZone z;return z;}
inline void noteWorkPartZone(Vec3 centre,float radius,uint64_t now){
    if(finite(centre)&&std::isfinite(radius)&&radius>0&&radius<1.f)workPartZone()={centre,radius,now};
}
}
