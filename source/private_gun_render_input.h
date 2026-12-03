// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include "vr_math.h"
namespace bvr {
// Existing test friend, used only with a separate never-initialized value
// object. No live runtime/session, graphics resource or function is borrowed.
struct XrInputFixture {
    static void populateSourceFrame(XrRuntime& frame,Vec3 head,Vec3 left,Vec3 right,
                                    float leftSqueeze,float rightSqueeze,XrTime prediction,
                                    Quat leftRotation={},Quat rightRotation={},
                                    bool leftAngularVelocityValid=true,bool rightAngularVelocityValid=true,
                                    bool rightSecondary=false,bool leftTracked=true,bool rightTracked=true,
                                    float leftTrigger=0,float rightTrigger=0) {
        frame.inputEpoch=UINT64_MAX;frame.frameOpen=true;frame.validHead=true;
        frame.state=XR_SESSION_STATE_FOCUSED;frame.frameState.shouldRender=XR_TRUE;
        frame.frameState.predictedDisplayTime=prediction;
        frame.head.position={head.x,head.y,head.z};
        const Vec3 positions[2]{left,right};const float squeeze[2]{leftSqueeze,rightSqueeze};
        const Quat rotations[2]{leftRotation,rightRotation};
        const float trigger[2]{leftTrigger,rightTrigger};
        const bool angularValid[2]{leftAngularVelocityValid,rightAngularVelocityValid};
        const bool tracked[2]{leftTracked,rightTracked};
        for(unsigned side=0;side<2;++side) {
            auto& hand=frame.hands[side];hand.grip.position={positions[side].x,positions[side].y,positions[side].z};
            hand.grip.orientation={rotations[side].x,rotations[side].y,rotations[side].z,rotations[side].w};
            hand.aim=hand.grip;hand.gripValid=hand.aimValid=tracked[side];
            hand.triggerActive=hand.squeezeActive=true;hand.squeeze=squeeze[side];
            hand.stickActive=true; // Explicit neutral synthetic sticks for digital remap admission.
            hand.trigger=trigger[side];
            hand.buttonActive[2]=true;hand.buttons[2]=side==1&&rightSecondary;
            // This base pose fixture does not estimate angular rates. A
            // rotating producer must publish its explicit synthetic rate;
            // physical hand motion cannot stand in for controller intent.
            hand.gripLinearVelocityValid=true;hand.gripAngularVelocityValid=angularValid[side];
        }
    }
    // R30: private synthetic per-finger curls (thumb..little), as Index-class
    // controllers report them (fingerCurlValid). Input only, like the squeeze.
    static void sourceFingerCurls(XrRuntime& frame,unsigned side,const float (&curls)[5]){
        if(side>=2)return;
        auto& hand=frame.hands[side];hand.fingerCurlValid=true;
        for(unsigned i=0;i<5;++i)hand.correctedFingerCurl[i]=curls[i];
    }
    // R87 S2 (stallskeleton): private synthetic hand-joint poses for the four palm landmarks the
    // presenter reads (wrist, index/middle/little proximal), rigid on the source grip, so a history can
    // switch a held hand between the skeletal palm root (1) and the controller-grip root (4).
    static void sourceSkeleton(XrRuntime& frame,unsigned side){
        if(side>=2)return;
        auto& hand=frame.hands[side];Matrix grip;
        if(!hand.gripValid||!poseMatrix({hand.grip.orientation.x,hand.grip.orientation.y,hand.grip.orientation.z,hand.grip.orientation.w},
            {hand.grip.position.x,hand.grip.position.y,hand.grip.position.z},grip))return;
        const float across=side==0?1.f:-1.f;
        const struct {XrHandJointEXT joint;Vec3 local;} marks[4]{
            {XR_HAND_JOINT_WRIST_EXT,{0,-.01f,.06f}},{XR_HAND_JOINT_INDEX_PROXIMAL_EXT,{.02f*across,0,-.03f}},
            {XR_HAND_JOINT_MIDDLE_PROXIMAL_EXT,{0,0,-.035f}},{XR_HAND_JOINT_LITTLE_PROXIMAL_EXT,{-.035f*across,-.005f,-.02f}}};
        for(const auto& m:marks){
            const Vec3 p=transform(grip,m.local);
            hand.joints[m.joint].pose.position={p.x,p.y,p.z};hand.joints[m.joint].pose.orientation=hand.grip.orientation;
            hand.joints[m.joint].locationFlags=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|
                XR_SPACE_LOCATION_POSITION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
        }
        hand.jointPosesValid=true;
    }
    // R24: private synthetic head orientation (look-at fixtures).
    static void sourceHeadOrientation(XrRuntime& frame,Quat rotation){frame.head.orientation={rotation.x,rotation.y,rotation.z,rotation.w};}
    static void sourceAngularMotion200(XrRuntime& frame,unsigned side,const Vec3* omega){
        if(side>=2)return;
        auto& hand=frame.hands[side];hand.gripAngularVelocityValid=omega&&finite(*omega);
        hand.gripAngularVelocity=hand.gripAngularVelocityValid?XrVector3f{omega->x,omega->y,omega->z}:XrVector3f{};
    }
    // R37 U0 (cadence mode): the continuous synthetic trajectory's linear velocity.
    static void sourceLinearVelocity(XrRuntime& frame,unsigned side,Vec3 velocity){
        if(side>=2||!finite(velocity))return;
        auto& hand=frame.hands[side];hand.gripLinearVelocityValid=true;
        hand.gripLinearVelocity={velocity.x,velocity.y,velocity.z};
    }
    static void sourceSecondary255(XrRuntime& frame,unsigned side,bool down){
        for(unsigned i=0;i<2;++i){frame.hands[i].buttonActive[2]=true;frame.hands[i].buttons[2]=i==side&&down;}
    }
    static void sourceLocomotion(XrRuntime& frame,unsigned moving,float forward,bool crouch){
        if(moving>1||!std::isfinite(forward))return;
        frame.hands[moving].stick={0.f,forward};
        frame.hands[0].buttonActive[0]=true;
        frame.hands[0].buttons[0]=crouch;
    }
    // R88i P1 #9 (VR_PrivateSourceFocus): the session lost focus (SteamVR dashboard, headset removed) /
    // this controller's actions are inactive (switched off, out of range), as an OpenXR runtime reports them.
    static void sourceUnfocused(XrRuntime& frame){frame.state=XR_SESSION_STATE_VISIBLE;}
    static void sourceInactive(XrRuntime& frame,unsigned side){
        if(side>=2)return;
        auto& hand=frame.hands[side];hand.triggerActive=hand.squeezeActive=hand.stickActive=false;
        for(auto& active:hand.buttonActive)active=false;
    }
    static void sourceResetHands(XrRuntime& frame,bool down){
        frame.hands[1].buttonActive[0]=true;frame.hands[1].buttons[0]=down;
    }
    static void populateGunFrame(XrRuntime& frame,const HandInput& right,XrTime prediction){
        frame.inputEpoch=UINT64_MAX;frame.frameOpen=true;frame.validHead=true;
        frame.state=XR_SESSION_STATE_FOCUSED;
        frame.frameState.shouldRender=XR_TRUE;frame.frameState.predictedDisplayTime=prediction;
        frame.hands[1]=right;
    }
};
}
