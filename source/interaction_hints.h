// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <iterator>

namespace bvr::interaction_hint {
struct Rules {
    double delay=.75, timeout=0;
    unsigned successes=2, displays=0;
};
enum class Id : unsigned {
    FragPin, FragThrow, GasPin, FlarePull, FlareThrow, FuelCap, FuelPour,
    MedkitOpen, MedkitCork, MedkitDrink, BandageLid, BandageUnroll, BandageApply,
    TorchLight, TorchLightHeld, MolotovLight, MolotovThrow, LighterUse, LanternCord,
    DetonatorPush, WrenchBolt, WrenchTurn, CuttersGrip, RevolverLoad, RevolverOpen,
    RevolverClose, ShotgunLoad, ShotgunRack, KeyInsert, KeyTurn, DoorLock, PlaceSlot,
    WheelTurn, GasmaskOn, DogtagRead, PlaceDynamite, PlaceDetonator, FuseSeat, FuseTwist, LockDigits,
    JournalButton, ResetButton, StorageButton, CrouchButton, JumpButton, RunButton, RunToggleButton,
    FuelBottleCork, GeneratorFunnel, FuelCapRefill,
    // Persisted per SAVE as script global variables BVR_IHint_<n>_D/_S (R88t, user decision 2026-12-01; before:
    // per profile in the user config as IHint_<n>): append only, never reorder.
    HolsterPlace,
    // R87 (user): the soldier-quarters radio's button (Joubert's code message).
    RadioButton,
    // R88h (user): the opening trench's brick (gate) and wooden door (grenades).
    BrickSmash, BreachExplosives,
    // R88s (user 2026-11-30): the trench's first revolver ammo boxes (storing at the shoulder), the opening
    // rags tutorial (store both, take out the bag, craft a bandage) and a one-time view re-center lesson.
    AmmoStow, ClothStow, BagOpen, BagCraft, CenterButton,
    // R88ad (user on R26MV): a live shell the pump ejected, and a live round a hand let go of; the round pulses.
    LiveShellEject, DroppedRound,
    // R88ag (user 2026-12-06): on a ladder with "Physical ladders" on, until the first hand grab.
    LadderClimb,
    // R88ag (user decision "Bound check only"): Pause has no physical button on this controller; the sticks pulse.
    PauseChord,
    // R88ag (user "Yes, one lesson"): the same pause lesson when Pause IS bound: its routed button pulses.
    PauseButton, Count
};
struct Definition {
    std::string_view key;
    std::wstring_view message;
    std::wstring_view leftHanded;
    Rules rules;
    bool pulse=false;
    bool dot=false;
};
inline constexpr Definition definitions[] = {
    {"frag_pin", L"Pull the pin to ready\nthe grenade", {}, {.75,15,2,0}, true},
    {"frag_throw", L"Throw it before\nit goes off", {}, {.75,0,1,0}},
    {"gas_pin", L"Pull the pin to ready\nthe gas grenade", {}, {}, true},
    {"flare_pull", L"Pull the cord to light\nthe flare", {}, {}, true},
    {"flare_throw", L"Throw the flare to\nlight up the area", {}, {.75,6,1,0}},
    {"fuel_cap", L"Pull off the cap", {}, {}, true},
    {"fuel_pour", L"Tilt and flick the can\nto pour", {}, {.75,0,1,0}},
    {"medkit_open", L"Open the kit and\ntake out the bottle", {}, {.75,0,1,0}, true},
    {"medkit_cork", L"Pull the cork out\nof the bottle", {}, {.75,0,1,0}, true},
    {"medkit_drink", L"Bring the bottle to\nyour mouth to drink", {}, {.75,0,1,0}},
    {"bandage_lid", L"Pull off the lid", {}, {.75,0,1,0}, true},
    {"bandage_unroll", L"Pull the end to\nunroll the bandage", {}, {.75,0,1,0}, true},
    {"bandage_apply", L"Bring the bandage\nto your body", {}, {.75,0,1,0}},
    {"torch_light", L"Take the lighter from\nyour left shoulder", L"Take the lighter from\nyour right shoulder", {}, true},
    {"torch_light_held", L"Light the lighter and\nhold it to the cloth", {}, {}, true},
    {"molotov_light", L"Take the lighter from\nyour left shoulder", L"Take the lighter from\nyour right shoulder", {}, true},
    {"molotov_throw", L"Throw it", {}, {.75,6,1,0}},
    {"lighter_use", L"Press the trigger\nto light it", {}, {.75,0,1,0}},
    {"lantern_cord", L"Pull the cord to\ncharge the flashlight", {}, {}, true},
    {"detonator_push", L"Push the handle down", {}, {0,0,1,0}, true},
    {"wrench_bolt", L"Put the wrench head\non the bolt", {}, {0,0,2,0}, true},
    {"wrench_turn", L"Turn the handle to loosen.\nUse either hand for support", {}, {}},
    {"cutters_grip", L"Grip both handles.\nSpread, then squeeze", {}, {0,0,2,0}, true},
    {"revolver_load", L"Take a round from your\nleft shoulder and seat it", L"Take a round from your\nright shoulder and seat it", {}, false, true},
    {"revolver_open", L"Flick your wrist to\nopen the cylinder", {}, {.75,0,1,0}},
    {"revolver_close", L"Flick to close the revolver", {}, {.75,0,1,0}},
    {"shotgun_load", L"Take a shell from your\nleft shoulder and load it", L"Take a shell from your\nright shoulder and load it", {}, false, true},
    {"shotgun_rack", L"Pull the slide back\nand push it forward", {}, {}, true},   // R88ad: the slide pulses
    {"key_insert", L"Insert the key, then turn\nit clockwise to unlock", {}, {0,0,2,0}, false, true},
    {"key_turn", L"Turn the key clockwise", {}, {}},   // user decision 2026-11-29: clockwise only
    // R88o (user 2026-11-29): at the first usable door lock, locked or not; the lock's button pulses
    // (hint_door_lock_button); the first lock/unlock retires it.
    {"door_lock", L"Grip the lock to lock\nand unlock the door", {}, {0,0,1,0}, true},
    {"place_slot", L"Fit the wheel\ninto the socket", {}, {0,0,1,0}, false, true},
    {"wheel_turn", L"Turn the wheel", {}, {0,0,1,0}},
    {"gasmask_on", L"Bring the mask to\nyour face to put it on", {}, {.75,0,1,0}},
    {"dogtag_read", L"Turn the tag over\nto read the code", {}, {.75,0,1,0}},
    {"place_dynamite", L"Place the dynamite here", {}, {0,0,1,0}, false, true},
    {"place_detonator", L"Fit the handle into\nthe detonator", {}, {0,0,1,0}, false, true},
    {"fuse_seat", L"Fit the fuse into\nthe empty socket", {}, {.5,0,2,0}, false, true},
    {"fuse_twist", L"Twist the fuse to install it.\nRelease and regrip to keep turning", {}, {.5,0,2,0}},
    {"lock_digits", L"Swipe a dial up or down", {}, {.3,0,2,0}},
    {"journal_button", L"Press to open your journal", {}, {0,0,1,0}, true},
    {"reset_button", L"Hold to reset your hands", {}, {1.75,0,1,0}, true},
    {"storage_button", L"Press to open the item box", {}, {.5,0,1,0}, true},
    // R88l: true in every crouch mode (the default Seated button and Standing button modes ignore physical
    // height); the Standing physical alternative ("or crouch down") needs the mode in gui_hooks.
    {"crouch_button", L"Press to crouch", {}, {0,0,1,0}, true},
    {"jump_button", L"Press to jump", {}, {0,0,1,0}, true},
    {"run_button", L"Press while moving\nto sprint", {}, {0,0,1,0}, true},
    {"run_toggle_button", L"Press to start sprinting.\nPress again to stop", {}, {0,0,1,0}, true},
    {"fuel_bottle_cork", L"Pull out the cork", {}, {0,0,2,0}, true},
    {"generator_funnel", L"Tilt it over the funnel\nto pour the fuel in", {}, {0,0,0,0}, true},
    // R86: the canister's cap at the generator (as fuel_bottle_cork).
    {"fuel_cap_refill", L"Pull off the cap, then\ntilt it over the funnel", {}, {0,0,2,0}, true},
    // Holster placement prompt (user-started, never retired). The drawn text
    // names the routed save/cancel buttons (gui_hooks drawInteractionHints).
    {"holster_place", L"Hold your hand where\nthe holster should be", {}, {0,0,0,0}, true},
    // R87 (user): shown near the powered radio until its button has been pressed once (as door_lock).
    {"radio_button", L"Press the radio's button\nto listen to the message", {}, {0,0,1,0}},
    // R88h (user 2026-11-28): the trench brick, pulsing until held; retired when it breaks the gate.
    // Native WoodenBreakable: a hit by a body of >= 20 kg (the brick is 25 kg) breaks wooden doors and
    // padlocks; the user confirmed a held brick smashed a wooden door in the headset.
    {"brick_smash", L"Throw or swing a brick to smash\nwooden doors and padlocks", {}, {.75,0,1,0}, true},
    // R88h (user): one-time, at the trench's grenade door; never while a grenade is in hand (its pin and
    // throw lessons). Only wooden doors carry the breakable component (metal doors do not).
    {"breach_explosives", L"Explosives and gunfire can break\nwooden doors and other weak objects", {}, {.75,0,1,1}},
    // R88s (user 2026-11-30). ammo_stow: the trench's revolver ammo boxes pulse; the first stow retires it.
    {"ammo_stow", L"Grab items and release them over\nyour left shoulder to store them",
                  L"Grab items and release them over\nyour right shoulder to store them", {.75,0,1,0}, true},
    // The opening rags: pulse until both are stored; then the bag; then the bandage craft in the bag.
    {"cloth_stow", L"Grab both rags and release them over\nyour left shoulder to store them",
                   L"Grab both rags and release them over\nyour right shoulder to store them", {.75,0,1,0}, true},
    {"bag_open", L"Reach over your left shoulder and\ngrip to take out your bag",
                 L"Reach over your right shoulder and\ngrip to take out your bag", {.5,0,1,0}},
    {"bag_craft", L"Take a rag out of the bag and bring\nit to the other rag to make a bandage", {}, {.5,0,1,0}},
    // One-time: shown once (12 s) after ~90 s of play, or retired by a re-center; the routed Center camera
    // button pulses on the controller model.
    // R88u (user 2026-12-01): the lesson also names animations that look wrong and collisions that do not line up.
    {"center_button", L"Press to re-center if movement, holsters,\nanimations or collisions feel off", {}, {1.,12,1,1}, true},
    // R88ad (user on R26MV): one-time each (the first pickup retires it); the loose round pulses (hint_round_*.msh).
    {"live_shell_eject", L"That shell was still live.\nPick it up to keep it", {}, {.25,0,1,0}, true},
    {"dropped_round", L"You dropped a round.\nPick it up to keep it", {}, {.5,0,1,0}, true},
    // R88ag (user 2026-12-06): text only, above the main hand (the rungs are static level geometry: no pulse).
    {"ladder_climb", L"Grip a rung and pull to climb.\nThe stick works too", {}, {.5,0,1,0}},
    // R88ag: once per save (12 s, one display), only when the routed Pause role has no bound source; a chord pause
    // retires it. On the left controller, its thumbstick pulsing (the right one as a second part where available).
    {"pause_chord", L"Click both thumbsticks\ntogether to pause", {}, {1.,12,1,1}, true},
    // R88ag: one pause lesson, two forms; the script shares their counts (either learned or shown = both).
    {"pause_button", L"Press to pause", {}, {1.,12,1,1}, true}
};
inline bool controllerLesson(Id id){return (id>=Id::JournalButton&&id<=Id::RunToggleButton)||id==Id::HolsterPlace||id==Id::CenterButton||
    id==Id::PauseChord||id==Id::PauseButton;}
inline bool movementLesson(Id id){return id>=Id::CrouchButton&&id<=Id::RunToggleButton;}
static_assert(std::size(definitions)==static_cast<unsigned>(Id::Count));
inline const Definition* definition(Id id){
    const auto index=static_cast<unsigned>(id);
    return index<std::size(definitions)?&definitions[index]:nullptr;
}
inline std::wstring_view message(const Definition& def,bool leftHanded) {
    return leftHanded&&!def.leftHanded.empty()?def.leftHanded:def.message;
}
inline unsigned priority(Id id) {
    switch(id) {
    case Id::HolsterPlace:return 100;
    case Id::GeneratorFunnel:return 3;
    case Id::JournalButton:return 98;
    case Id::ResetButton:return 99;
    case Id::StorageButton:case Id::CrouchButton:case Id::JumpButton:case Id::RunButton:case Id::RunToggleButton:return 97;
    case Id::CenterButton:return 96;   // R88s: below every other controller lesson
    case Id::PauseChord:case Id::PauseButton:return 96;   // R88ag: offered before center_button by the script
    case Id::FragThrow: case Id::FlareThrow: case Id::FuelPour:
    case Id::MedkitCork: case Id::BandageUnroll: case Id::TorchLightHeld:
    case Id::MolotovThrow: case Id::WrenchTurn: case Id::RevolverLoad:
    case Id::RevolverClose: case Id::KeyTurn:
        return 1;
    case Id::MedkitDrink: case Id::BandageApply: case Id::ShotgunRack:
        return 2;
    default:
        return 0;
    }
}
inline bool prefers(Id candidate,float distance,Id current,float currentDistance) {
    if(current==Id::Count)return true;
    const unsigned a=priority(candidate),b=priority(current);
    return a>b||(a==b&&distance<currentDistance);
}

struct Counts {
    unsigned successes=0, displays=0;
    bool retired(const Rules& r)const{
        return (r.successes&&successes>=r.successes)||(r.displays&&displays>=r.displays);
    }
};
inline bool refreshAfterAbsence(unsigned today,unsigned lastActiveDay) {
    return lastActiveDay>0&&today>lastActiveDay&&today-lastActiveDay>=15;
}
struct Observation {
    // General UI/world departures clear the lease externally. A suppression
    // here is the native hint for the same action taking precedence.
    bool eligible=false, engaged=false, suppressed=false, success=false;
};
struct Visual {float panel=0,line=0,pulse=0,scale=1;};
struct ControllerColors {float body[4],button[4];};
inline ControllerColors controllerColors(const Visual& sample){
    const float p=sample.pulse;
    return {{.55f,.60f,.62f,.48f*sample.panel},
            {1.f,.36f+.39f*p,.07f+.23f*p,sample.panel*(.38f+.62f*p)}};
}
class Lesson {
public:
    // Update time for dwell/timeout. Real time is used only for the visual
    // envelope sampled by the stereo renderer after update.
    void update(const Rules& rules,const Observation& input,Counts& counts,double dt,double now) {
        if(!std::isfinite(dt)||dt<0||!std::isfinite(now))return;
        if(input.success) {
            if(!done&&!counts.retired(rules)&&counts.successes<65535)
                ++counts.successes;
            done=true;
            qualified=0;
            hide(now);
            return;
        }
        const bool learned=rules.successes&&counts.successes>=rules.successes;
        const bool spent=rules.displays&&counts.displays>=rules.displays;
        const bool available=input.eligible&&!input.suppressed&&!done&&!learned&&(showing||!spent);
        if(!input.eligible){
            done=false;
            expired=false;
        }
        if(!available) {
            qualified=0;
            hide(now);
            return;
        }
        if(showing) {
            activeClock+=dt;
            if(rules.timeout>0&&duration>=rules.timeout) {
                expired=true;
                hide(now);
                return;
            }
            if(input.engaged)wasEngaged=true;
            else if(wasEngaged){wasEngaged=false;resumePulseAt=now+.50;}
            return;
        }
        if(expired)return;
        qualified+=dt;
        if(qualified<.25+rules.delay||now<reshowAt)return;
        showing=true;recorded=false;wasEngaged=input.engaged;shownAt=now;duration=0;fullShown=0;
        // R88l: a display counts after 1.5 s at full opacity; a lesson whose timeout ends it sooner
        // counts once it has been fully visible for all of its timeout after the .30 s fade-in.
        fullRequired=rules.timeout>0?std::min(kFullVisible,std::max(0.,rules.timeout-.30)):kFullVisible;
        activeClock=lastDrawClock=0;lastDrawFrame=0;resumePulseAt=now;vanishAt=-1;
    }
    bool noteDrawn(Counts& counts,double now,uint64_t frame) {
        if(!showing||!frame||frame==lastDrawFrame)return false;
        const float panel=sample(now).panel;
        if(panel<=0)return false;
        // Credit simulation time only across adjacent presented frames. A
        // skipped frame can belong to another lesson or a hidden HUD.
        // R88l (audit: a one-frame glimpse at any fade-in opacity spent a one-display lesson such as
        // breach_explosives for good): the display is recorded only after it was presented at full
        // opacity for fullRequired seconds (adjacent frames), not on its first drawn frame.
        if(lastDrawFrame&&frame==lastDrawFrame+1){
            const double step=activeClock-lastDrawClock;
            duration+=step;
            if(panel>=1.f)fullShown+=step;
        }
        lastDrawClock=activeClock;lastDrawFrame=frame;
        if(recorded||fullShown+1e-9<fullRequired)return false;
        recorded=true;
        ++counts.displays;
        return true;
    }
    Visual sample(double now)const {
        if(showing){
            const auto t=std::clamp(static_cast<float>((now-shownAt)/.30),0.f,1.f);
            const auto opacity=t*t*(3.f-2.f*t);
            const auto pulse=wasEngaged||now<resumePulseAt ? 0.f :
                .20f+.35f*static_cast<float>(1-std::cos(6.283185307179586*(now-shownAt)));
            return {opacity,opacity,pulse,.85f+.15f*opacity};
        }
        if(vanishAt<0)return {};
        const auto elapsed=std::max(0.,now-vanishAt);
        return {beforeFade.panel*static_cast<float>(std::max(0.,1-elapsed/.20)),
                beforeFade.line*static_cast<float>(std::max(0.,1-elapsed/.10)),0,beforeFade.scale};
    }
    void reset(){*this=Lesson{};}
private:
    void hide(double now) {
        if(!showing)return;
        beforeFade=sample(now);showing=false;vanishAt=now;reshowAt=now+1.;
    }
    Visual beforeFade{};
    bool showing=false,recorded=false,wasEngaged=false,done=false,expired=false;
    double qualified=0,duration=0,shownAt=0,resumePulseAt=0,vanishAt=-1,reshowAt=0;
    double activeClock=0,lastDrawClock=0;
    static constexpr double kFullVisible=1.5;   // R88l: seconds at full opacity before a display counts
    double fullShown=0,fullRequired=kFullVisible;
    uint64_t lastDrawFrame=0;
};
struct Facing {
    Vec3 normal{};
    bool basis(Vec3 anchor,Vec3 head,Vec3 initial,Vec3& right) {
        if(!finite(anchor)||!finite(head))return false;
        Vec3 direction{head.x-anchor.x,0,head.z-anchor.z};
        float length=std::hypot(direction.x,direction.z);
        if(length>=.025f)normal={direction.x/length,0,direction.z/length};
        else if(normal.x==0&&normal.z==0){
            length=std::hypot(initial.x,initial.z);
            if(!std::isfinite(length)||length<1e-5f)return false;
            normal={initial.x/length,0,initial.z/length};
        }
        right={normal.z,0,-normal.x};
        return true;
    }
};
inline Vec3 plus(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 minus(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 times(Vec3 a,float k){return {a.x*k,a.y*k,a.z*k};}
inline float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(Vec3 v){return std::sqrt(dot(v,v));}
inline Matrix surface(Vec3 right,Vec3 up,Vec3 normal,Vec3 origin) {
    return Matrix{{right.x,up.x,normal.x,origin.x,right.y,up.y,normal.y,origin.y,
                   right.z,up.z,normal.z,origin.z,0,0,0,1}};
}
struct Panel {
    Matrix placement=identity();
    Vec3 bottom{};
    float width=0;
};
inline bool panelAt(Facing& facing,Vec3 bottom,Vec3 head,Vec3 headFacing,float scale,Panel& out,
                    bool faceElevation=false) {
    Vec3 up{0,1,0};
    if(!std::isfinite(scale)||scale<=0||scale>2)return false;
    Vec3 right;
    if(!facing.basis(bottom,head,headFacing,right))return false;
    Vec3 normal=facing.normal;
    if(faceElevation) {
        // A player looking down into the generator sees a vertical caption edge-on.
        // Preserve roll and the cached heading at the vertical singularity.
        const Vec3 offset=minus(head,bottom);
        const float horizontal=std::hypot(offset.x,offset.z);
        const float distance=std::hypot(horizontal,offset.y);
        if(distance<.001f)return false;
        normal=plus(times(normal,horizontal/distance),{0,offset.y/distance,0});
        up=cross(normal,right);
    }
    const float width=.30f*scale;
    const Vec3 origin=plus(minus(bottom,times(right,width*.5f)),times(up,width*.25f));
    out={surface(right,up,normal,origin),bottom,width};
    return true;
}
inline bool panel(Facing& facing,Vec3 base,Vec3 head,Vec3 headFacing,bool hand,float scale,Panel& out) {
    return panelAt(facing,plus(base,{0,hand?.203f:.15f,0}),head,headFacing,scale,out);
}
struct Leader {
    Matrix placement=identity();
    float length=0,height=0;
};
struct LeaderEye {
    Matrix view=identity();
    float focalX=0,focalY=0;
};

// Width of a unit world-space stroke measured across the screen-space line.
// A pixel floor is needed for distant and low-resolution views, where a
// narrow quad otherwise disappears between pixel centres every few rows.
inline float leaderPixelsPerMetre(Vec3 from,Vec3 target,Vec3 up,const LeaderEye& eye) {
    if(!(eye.focalX>0.f&&eye.focalY>0.f))return 0;
    const auto a=transform(eye.view,from),b=transform(eye.view,target);
    const Vec3 u{
        eye.view.m[0]*up.x+eye.view.m[1]*up.y+eye.view.m[2]*up.z,
        eye.view.m[4]*up.x+eye.view.m[5]*up.y+eye.view.m[6]*up.z,
        eye.view.m[8]*up.x+eye.view.m[9]*up.y+eye.view.m[10]*up.z,
    };
    const float za=-a.z,zb=-b.z;
    if(!(za>.032f&&zb>.032f))return 0;
    const float dx=eye.focalX*(b.x/zb-a.x/za),dy=eye.focalY*(b.y/zb-a.y/za);
    const float span=std::hypot(dx,dy);
    if(!(span>=1.f))return 0;
    const auto width=[&](Vec3 at,float depth) {
        const float x=eye.focalX*(u.x*depth+at.x*u.z)/(depth*depth);
        const float y=eye.focalY*(u.y*depth+at.y*u.z)/(depth*depth);
        return std::fabs((dx*y-dy*x)/span);
    };
    return std::min(width(a,za),width(b,zb));
}
inline bool leader(Vec3 from,Vec3 target,Vec3 head,Leader& out,const LeaderEye* eyes=nullptr) {
    const Vec3 axis=minus(target,from);
    const float span=length(axis);
    if(!(span>.002f&&span<3.f))return false;
    const Vec3 right=times(axis,1.f/span),toHead=minus(head,from);
    const auto perpendicular=minus(toHead,times(right,dot(toHead,right)));
    const float distance=length(perpendicular);
    if(!(distance>1e-4f))return false;
    const auto normal=times(perpendicular,1.f/distance);
    const auto up=cross(normal,right);
    float thickness=.0015f;
    if(eyes)for(unsigned i=0;i<2;++i) {
        const float pixels=leaderPixelsPerMetre(from,target,up,eyes[i]);
        if(pixels>0.f)thickness=std::clamp(1.75f/pixels,thickness,.05f);
    }
    out={surface(right,up,normal,plus(from,times(up,thickness*.5f))),span,thickness};
    return true;
}
}
