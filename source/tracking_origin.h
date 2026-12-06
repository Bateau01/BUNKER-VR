// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include "lifecycle.h"
#include "world_metric.h"
#include <cstdint>

namespace bvr {
// A menu suspends drawing, not the room reference. No native pointer is kept.
// Panel cinematic handoffs still use the authored camera when gameplay resumes;
// a stereo cinematic (R88 cutscene view, wiring, death clip) keeps its
// reference and held heading through the pause menu (bvr_menu_retains_origin).
inline bool retainMenuTrackingOrigin(const BvrLifecycle* life,bool stopping) {
    return !stopping&&life&&bvr_menu_retains_origin(life);
}
// R88l: calibrated standing eye height (XR-local metres, pivot-levelled head y)
// for a fresh room anchor. A load or recentre while crouched/seated took the
// current head height, so the standing eye was 0.3-0.5 m too high. The script
// bridge installs the source (physical_crouch_bridge.inc: standing modes only);
// without one (host tests, Seated button, no calibration) the current head is used.
using StandingHeightSource=bool(*)(uint64_t inputEpoch,float& y);
inline StandingHeightSource standingHeightSource=nullptr;
inline float anchorHeight(uint64_t inputEpoch,float head) {
    float y=0;
    return standingHeightSource&&standingHeightSource(inputEpoch,y)&&std::isfinite(y)&&std::fabs(y)<100.f?y:head;
}
inline bool yawRotation(const Matrix& pose,Matrix& rotation) {
    // Use the right axis so looking vertically does not introduce a singularity.
    float x=pose.m[0],z=pose.m[8],length=std::sqrt(x*x+z*z);
    if(!std::isfinite(length)||length<.001f)return false;
    x/=length;z/=length;rotation=identity();
    rotation.m[0]=x;rotation.m[2]=-z;rotation.m[8]=z;rotation.m[10]=x;return true;
}
// R88b (user decision "snap to the scene"): the start of a stereo authored cutscene. For
// windowMs after its first stereo frame the tracking origin re-bases onto the native camera
// every render (TrackingOrigin::transform snapToScene), so a clip that blends or cuts the
// camera into place (fade 0 to 0.3 s) ends the window facing the scene. A pause keeps the
// state (no frame is rendered); a new world or a non-eligible frame ends it.
struct CutsceneSnap {
    static constexpr uint64_t windowMs=300;
    uint64_t epoch=0,start=0;bool last=false;
    bool update(uint64_t worldEpoch,bool eligible,uint64_t now,bool& begun) {
        begun=false;
        if(worldEpoch!=epoch){epoch=worldEpoch;last=false;}
        if(!eligible){last=false;return false;}
        if(!last){last=true;start=now;begun=true;}
        return now>=start&&now-start<=windowMs;
    }
};
class TrackingOrigin {
public:
    // bodyAxis: the native character body position (world), the axis the
    // native yaw turns the body and its camera socket about. The camera socket
    // sits 0.20 m off that axis (turn1108-diag2), so a native turn swings the
    // camera on a 0.2 m arc; and the room reference is the head at the last
    // recentre, not the current head. Both made stick/snap/scripted turns orbit
    // (user report 2026-11-10). A yaw change now keeps the presented head fixed
    // in the world: the turn pivots about the user's own head, the arc is
    // removed, and ordinary native translation in the same frame still shows.
    bool transform(uint64_t worldEpoch,uint64_t inputEpoch,const Matrix& nativeCamera,
                   const Matrix& localHead,Matrix& worldFromLocal,const Vec3* bodyAxis=nullptr,
                   bool holdHeading=false,WorldMetric metric={},bool followTilt=false,bool snapToScene=false,bool followNativeTurn=false) {
        if(!rigidMatrix(nativeCamera)||!rigidMatrix(localHead))return false;
        if(!(metric.unitsPerMetre>=.5f && metric.unitsPerMetre<=2.f))return false;
        Matrix nativeYaw{},headYaw{};
        if(!yawRotation(nativeCamera,nativeYaw)||!yawRotation(localHead,headYaw))return false;
        // R88 Full 3D cutscene view: the native camera's pitch and roll about its
        // own yaw frame, T = Y^-1 R, so Y T is the full native rotation. Gameplay
        // keeps the native camera level (only yaw reaches the eyes), so T is the
        // identity when a clip begins or ends unless the clip itself is tilted.
        Matrix tilt=identity();
        if(followTilt && !holdHeading) {
            Matrix rotation=nativeCamera;rotation.m[3]=rotation.m[7]=rotation.m[11]=0;
            tilt=multiply(inverseRigid(nativeYaw),rotation);
        }
        if(!valid||worldEpoch!=epoch||inputEpoch!=generation) {
            // A flat scene (dream screen, panel cutscene) in the same world and XR input
            // generation keeps the standing height reference, as center(preserveHeight)
            // does: physical crouch drives the native camera height, so a player crouched
            // or seated on the first stereo frame would otherwise stand up into a raised
            // eye height. Heading and horizontal position re-anchor to the current head.
            // A new world or input generation (map load, save load, XR session/space
            // change) takes a fresh anchor from the current head, as before.
            const bool keepHeight=heightRetained&&worldEpoch==epoch&&inputEpoch==generation;
            referenceYaw=headYaw;
            referencePosition={localHead.m[3],keepHeight?referencePosition.y:anchorHeight(inputEpoch,localHead.m[7]),localHead.m[11]};
            epoch=worldEpoch;generation=inputEpoch;valid=true;previousValid=false;headingHeld=false;
            heightRetained=false;
        } else if(metric.unitsPerMetre!=previousMetric.unitsPerMetre) {
            // Resize about the current head. Keep the existing yaw and the
            // native socket's full translation, including a simultaneous step.
            const float ratio=previousMetric.unitsPerMetre/metric.unitsPerMetre;
            referencePosition={localHead.m[3]-(localHead.m[3]-referencePosition.x)*ratio,
                               localHead.m[7]-(localHead.m[7]-referencePosition.y)*ratio,
                               localHead.m[11]-(localHead.m[11]-referencePosition.z)*ratio};
        }
        previousMetric=metric;
        // R88b (user decision "snap to the scene"; 1819 trench opening looked back at Henri's own
        // body): while a 3D cutscene starts, the user's CURRENT facing and spot become the cutscene
        // camera's facing and position. The room is re-based once (renders during the snap window
        // follow the native camera as it settles: a cut, not a turn the user performs); heading is
        // then held (comfort) or the native motion followed (Full 3D) from there. Height keeps the
        // standing reference (crouch detection).
        if(snapToScene) {
            referenceYaw=headYaw;
            referencePosition={localHead.m[3],referencePosition.y,localHead.m[11]};
            previousValid=previousArcValid=false;
        }
        // The wiring clip owns the native camera socket. Keep its translation
        // and let the tracked head supply rotation throughout the native clip.
        if(holdHeading && previousValid)nativeYaw=previousYaw;
        if(!holdHeading && headingHeld && previousValid){
            referenceYaw=multiply(multiply(referenceYaw,inverseRigid(previousYaw)),nativeYaw);
            previousValid=previousArcValid=false;
        }
        headingHeld=holdHeading;
        const Vec3 head{localHead.m[3],localHead.m[7],localHead.m[11]};
        // Full motion is a rigid ride on the native camera: its authored turns
        // pivot about the socket (the reference point), not the user's head. The
        // yaw-only pivot below does not commute with a tilt, so it would drift
        // the room reference; it resumes on the first frame after the clip.
        const bool fullMotion=followTilt&&!holdHeading;
        // R88ae (user on 1937: after getting on a ladder from the top the view sat above/behind Henri until a recentre):
        // the head pivot and arc cancel below are for player turns (snap/stick); a NATIVE turn that re-places Henri
        // (the ladder attach, up to 180 deg) swung his camera socket 0.2 m off the body axis on an arc the pivot then
        // cancelled, leaving the view up to 0.4 m from his head with room-scale off. `followNativeTurn` turns the
        // tracked space with the native camera instead (the view stays on Henri's head).
        if(previousValid && !fullMotion && !followNativeTurn) {
            // D = Y'^-1 Y (yaw-only rotations commute with the reference yaw).
            const Matrix delta=multiply(inverseRigid(nativeYaw),previousYaw);
            if(std::fabs(delta.m[2])>1e-6f||delta.m[0]<1.f-1e-6f) {
                const Vec3 offset{head.x-referencePosition.x,0,head.z-referencePosition.z};
                const Vec3 turned=bvr::transform(delta,offset);
                Vec3 next{head.x-turned.x,referencePosition.y,head.z-turned.z};
                if(previousArcValid) {
                    // The socket's swing in world, (Y'Y^-1 - I) o, expressed back in
                    // the tracking frame (Q^-1 Y'^-1) and cancelled.
                    const Matrix swing=multiply(nativeYaw,inverseRigid(previousYaw));
                    const Vec3 moved=bvr::transform(swing,previousArc);
                    const Vec3 arc{moved.x-previousArc.x,0,moved.z-previousArc.z};
                    const Vec3 local=bvr::transform(multiply(referenceYaw,inverseRigid(nativeYaw)),arc);
                    next.x+=local.x/metric.unitsPerMetre;next.z+=local.z/metric.unitsPerMetre;
                }
                if(finite(next))referencePosition=next;
            }
        }
        previousYaw=nativeYaw;previousValid=true;
        previousArcValid=bodyAxis&&finite(*bodyAxis);
        if(previousArcValid) {
            previousArc={nativeCamera.m[3]-bodyAxis->x,0,nativeCamera.m[11]-bodyAxis->z};
            // A socket further than 1 m from its own body is not this geometry.
            if(!finite(previousArc)||previousArc.x*previousArc.x+previousArc.z*previousArc.z>1.f)previousArcValid=false;
        }
        // The tracked space is carried rigidly by the native camera: the tilt
        // turns it about the reference head point, which stays on the socket.
        Matrix result=multiply(multiply(nativeYaw,tilt),inverseRigid(referenceYaw));
        Vec3 anchor=bvr::transform(result,metric.toWorldUnits(referencePosition));
        result.m[3]=nativeCamera.m[3]-anchor.x;result.m[7]=nativeCamera.m[7]-anchor.y;
        result.m[11]=nativeCamera.m[11]-anchor.z;
        worldFromLocal=result;return true;
    }
    void reset() {valid=false;previousValid=previousArcValid=false;heightRetained=false;}
    bool center(uint64_t worldEpoch,uint64_t inputEpoch,const Matrix& nativeCamera,
                const Matrix& localHead,bool preserveHeight,Matrix& worldFromLocal,WorldMetric metric={}){
        if(!worldEpoch||!inputEpoch||!rigidMatrix(nativeCamera)||!rigidMatrix(localHead))return false;
        if(!(metric.unitsPerMetre>=.5f && metric.unitsPerMetre<=2.f))return false;
        Matrix nativeYaw{},headYaw{};
        if(!yawRotation(nativeCamera,nativeYaw)||!yawRotation(localHead,headYaw))return false;
        if(preserveHeight&&(!valid||epoch!=worldEpoch||generation!=inputEpoch))return false;
        // R88l: an explicit recentre in a standing mode re-anchors to the calibrated
        // standing height, not a crouched head (anchorHeight).
        const float y=preserveHeight?referencePosition.y:anchorHeight(inputEpoch,localHead.m[7]);
        referenceYaw=headYaw;referencePosition={localHead.m[3],y,localHead.m[11]};
        epoch=worldEpoch;generation=inputEpoch;valid=true;previousValid=previousArcValid=false;
        heightRetained=false;previousMetric=metric;
        return transform(worldEpoch,inputEpoch,nativeCamera,localHead,worldFromLocal,nullptr,false,metric);
    }
    // Not retained (flat scene, title, loading): the reference is invalid until the
    // next stereo frame re-anchors it; only its standing height survives, and only
    // for that same world and input generation (checked when it re-anchors). Called
    // every flat frame, so a height already retained stays retained.
    void suspend(bool retainReference) {
        if(retainReference)return;
        const bool keep=valid||heightRetained;
        reset();heightRetained=keep;
    }
    // Engine-side room movement is a change of reference, not an additional
    // displacement of the user's eyes/hands. Only an acknowledged native move
    // may call this; gameplay permission and collision belong to that caller.
    bool rebase(uint64_t worldEpoch,uint64_t inputEpoch,Vec3 acceptedLocal) {
        if(!valid||worldEpoch!=epoch||inputEpoch!=generation||!finite(acceptedLocal)||
           std::fabs(acceptedLocal.y)>.000001f||std::hypot(acceptedLocal.x,acceptedLocal.z)>.40001f)return false;
        const Vec3 next{referencePosition.x+acceptedLocal.x,referencePosition.y,
                        referencePosition.z+acceptedLocal.z};
        if(!finite(next))return false;
        referencePosition=next;return true;
    }
    // R88ac (user on 1922: "where I stand when I crouch down to grab the ladder … Henri retains that body position
    // when descending or ascending … Henri grabs air"): the room-scale offset the player carried onto a ladder (lean,
    // off-centre stance) is absorbed at the start of the climb. Horizontal only: the heading and the standing height
    // reference are unchanged, so physical crouch/height and turns behave as before.
    bool centerHorizontal(uint64_t worldEpoch,uint64_t inputEpoch,const Matrix& localHead) {
        if(!valid||worldEpoch!=epoch||inputEpoch!=generation||!rigidMatrix(localHead))return false;
        const Vec3 next{localHead.m[3],referencePosition.y,localHead.m[11]};
        if(!finite(next))return false;
        referencePosition=next;previousValid=previousArcValid=false;return true;
    }
    bool reference(uint64_t worldEpoch,uint64_t inputEpoch,Vec3& result)const {
        if(!valid||worldEpoch!=epoch||inputEpoch!=generation)return false;
        result=referencePosition;return true;
    }
private:
    bool valid=false;uint64_t epoch=0,generation=0;
    Matrix referenceYaw{};Vec3 referencePosition{};
    WorldMetric previousMetric{};
    bool headingHeld=false,heightRetained=false;
    bool previousValid=false,previousArcValid=false;Matrix previousYaw{};Vec3 previousArc{};
};
}
