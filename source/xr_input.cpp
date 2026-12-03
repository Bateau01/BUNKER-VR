// SPDX-License-Identifier: GPL-3.0-or-later
// Frame contact grouping, extra buttons and extension fallback follow SOMA
// S26DG/DL/DM/DN/EB. Inactive input is unknown, never proof of release.
#include "xr_runtime.h"
#include "hand_tracking.h"
#include "controller_release.h"
#include "frame_bindings.h"
#include "hold_freeze.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>

namespace bvr {
XrPath XrRuntime::path(const char* text) {
    XrPath value=XR_NULL_PATH;
    return check(pStringToPath(instance,text,&value),text)?value:XR_NULL_PATH;
}
XrAction XrRuntime::action(const char* name,XrActionType type) {
    XrActionCreateInfo ci{XR_TYPE_ACTION_CREATE_INFO};
    std::snprintf(ci.actionName,sizeof(ci.actionName),"%s",name);
    std::snprintf(ci.localizedActionName,sizeof(ci.localizedActionName),"%s",name);
    ci.actionType=type;
    XrAction result=XR_NULL_HANDLE;
    return check(pCreateAction(actionSet,&ci,&result),name)?result:XR_NULL_HANDLE;
}
bool XrRuntime::createActions() {
    XrActionSetCreateInfo ci{XR_TYPE_ACTION_SET_CREATE_INFO};
    std::strcpy(ci.actionSetName,"bunker_vr");std::strcpy(ci.localizedActionSetName,"Bunker VR");
    if(!check(pCreateActionSet(instance,&ci,&actionSet),"create action set")) return false;
    const char* handNames[]={"left","right"};
    const char* buttonNames[]={"stick_click","primary","secondary","menu","recenter","bumper"};
    for(unsigned h=0;h<2;++h) {
        auto& a=actions[h];
        auto make=[&](const char* name,XrActionType type) {
            char label[64];std::snprintf(label,sizeof(label),"%s_%s",handNames[h],name);return action(label,type);
        };
        a.grip=make("grip",XR_ACTION_TYPE_POSE_INPUT);a.aim=make("aim",XR_ACTION_TYPE_POSE_INPUT);
        a.trigger=make("trigger",XR_ACTION_TYPE_FLOAT_INPUT);a.squeeze=make("squeeze",XR_ACTION_TYPE_FLOAT_INPUT);
        a.stick=make("stick",XR_ACTION_TYPE_VECTOR2F_INPUT);a.haptic=make("haptic",XR_ACTION_TYPE_VIBRATION_OUTPUT);
        if(!a.grip || !a.aim || !a.trigger || !a.squeeze || !a.stick || !a.haptic) return false;
        for(unsigned i=0;i<6;++i) {a.buttons[i]=make(buttonNames[i],XR_ACTION_TYPE_BOOLEAN_INPUT);if(!a.buttons[i]) return false;}
        for(unsigned i=0;i<3;++i) {char name[32];std::snprintf(name,sizeof(name),"touch_%u",i);a.touch[i]=make(name,XR_ACTION_TYPE_BOOLEAN_INPUT);if(!a.touch[i]) return false;}
        a.triggerTouch=make("trigger_touch",XR_ACTION_TYPE_BOOLEAN_INPUT);if(!a.triggerTouch) return false;
        char user[64];std::snprintf(user,sizeof(user),"/user/hand/%s",handNames[h]);userPaths[h]=path(user);
    }
    const char* extraNames[]={"left_shoulder","right_shoulder","dpad_down","dpad_right","right_x","right_y","view_button","menu_button"};
    const char* extraPaths[]={"/user/hand/left/input/bumper/click","/user/hand/right/input/bumper/click",
        "/user/hand/left/input/dpad_down/click","/user/hand/left/input/dpad_right/click",
        "/user/hand/right/input/x/click","/user/hand/right/input/y/click",
        "/user/hand/left/input/view/click","/user/hand/right/input/menu/click"};
    for(unsigned i=0;i<8;++i) {extraActions[i]=action(extraNames[i],XR_ACTION_TYPE_BOOLEAN_INPUT);if(!extraActions[i]) return false;}
    auto bindings=[&](bool frame,bool index,const char* shoulder=nullptr,bool frameExtras=false) {
        std::vector<XrActionSuggestedBinding> result;
        for(unsigned h=0;h<2;++h) {
            auto& a=actions[h];
            auto add=[&](XrAction action,const char* suffix) {
                char name[128];std::snprintf(name,sizeof(name),"/user/hand/%s/%s",handNames[h],suffix);
                XrPath p=path(name);if(p) result.push_back({action,p});
            };
            add(a.grip,"input/grip/pose");add(a.aim,"input/aim/pose");add(a.trigger,"input/trigger/value");
            add(a.squeeze,"input/squeeze/value");add(a.stick,"input/thumbstick");add(a.haptic,"output/haptic");
            add(a.buttons[0],"input/thumbstick/click");
            if(h || index) {add(a.buttons[1],"input/a/click");add(a.buttons[2],"input/b/click");}
            else if(!frame) {add(a.buttons[1],"input/x/click");add(a.buttons[2],"input/y/click");}
            if(frame) {
                // The left Frame controller has a d-pad, not A/B. Supply the
                // same logical hand actions used by either-hand weapons.
                // Keep these optional paths out of the reduced fallback.
                if(!h&&frameExtras){add(a.buttons[1],"input/dpad_down/click");add(a.buttons[2],"input/dpad_right/click");}
                if(shoulder){char suffix[64];std::snprintf(suffix,sizeof(suffix),"input/%s/click",shoulder);add(a.buttons[5],suffix);}
                if(!h) {add(a.buttons[3],"input/dpad_left/click");add(a.buttons[4],"input/dpad_up/click");}
            } else if(!h && !index) add(a.buttons[3],"input/menu/click");
            // R88l: the Index system button is runtime-reserved and its A/B already carry Journal and
            // Centre camera, so the default Pause source (3) had no Index binding and Index players could
            // not open the pause menu. Left trackpad press (force; the runtime thresholds it) is source 3.
            else if(!h && index) add(a.buttons[3],"input/trackpad/force");
        }
        return result;
    };
    auto suggest=[&](const char* profile,std::vector<XrActionSuggestedBinding>& b) {
        XrInteractionProfileSuggestedBinding info{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        info.interactionProfile=path(profile);info.countSuggestedBindings=static_cast<uint32_t>(b.size());info.suggestedBindings=b.data();
        return info.interactionProfile && XR_SUCCEEDED(pSuggestInteractionProfileBindings(instance,&info));
    };
    auto touch=bindings(false,false);
    touchProfile=path("/interaction_profiles/oculus/touch_controller");
    // Optional capacitive trigger touch (gunslinging gate). A runtime that
    // rejects it keeps the unchanged core Touch bindings.
    const size_t touchCore=touch.size();
    auto addTriggerTouch=[&](std::vector<XrActionSuggestedBinding>& b){
        for(unsigned h=0;h<2;++h){
            char name[128];std::snprintf(name,sizeof(name),"/user/hand/%s/input/trigger/touch",handNames[h]);
            if(XrPath p=path(name))b.push_back({actions[h].triggerTouch,p});
        }
    };
    addTriggerTouch(touch);
    bool any=suggest("/interaction_profiles/oculus/touch_controller",touch);
    if(!any){touch.resize(touchCore);any=suggest("/interaction_profiles/oculus/touch_controller",touch);}
    log("Touch binding accepted=%d trigger touch=%d",any,any&&touch.size()>touchCore);
    auto index=bindings(false,true);
    indexProfile=path("/interaction_profiles/valve/index_controller");
    const size_t indexCore=index.size();
    const char* indexSensors[]={"thumbstick","trackpad","a","b","trigger"};
    for(unsigned h=0;h<2;++h)for(unsigned i=0;i<5;++i) {
        char name[128];std::snprintf(name,sizeof(name),"/user/hand/%s/input/%s/touch",handNames[h],indexSensors[i]);
        index.push_back({actions[h].touch[i==4?1:0],path(name)});
    }
    addTriggerTouch(index);
    bool indexAccepted=suggest("/interaction_profiles/valve/index_controller",index);
    indexTouchBindings=indexAccepted;
    if(!indexAccepted){index.resize(indexCore);indexAccepted=suggest("/interaction_profiles/valve/index_controller",index);}
    log("Index binding accepted=%d grouped touch=%d",indexAccepted,indexTouchBindings);
    any=indexAccepted || any;
    if(frameExtension) {
        frameProfile=path("/interaction_profiles/valve/frame_controller_valve");
        const auto result=negotiateFrameBindings([&](const char* shoulder,FrameBindingLevel level) {
            auto frame=bindings(true,false,shoulder,level!=FrameBindingLevel::Core);
            for(unsigned i=level==FrameBindingLevel::Core?6:0;i<8;++i) {
                if(i<2){char name[128];std::snprintf(name,sizeof(name),"/user/hand/%s/input/%s/click",handNames[i],shoulder);frame.push_back({extraActions[i],path(name)});}
                else frame.push_back({extraActions[i],path(extraPaths[i])});
            }
            if(level==FrameBindingLevel::Touch) {
                const char* sensors[2][10]={{"squeeze","trigger",shoulder,"thumbstick","dpad_up","dpad_down","dpad_left","dpad_right","view","system"},
                                          {"squeeze","trigger",shoulder,"thumbstick","a","b","x","y","menu","system"}};
                for(unsigned h=0;h<2;++h)for(unsigned i=0;i<10;++i) {
                    char name[128];std::snprintf(name,sizeof(name),"/user/hand/%s/input/%s/touch",handNames[h],sensors[h][i]);
                    frame.push_back({actions[h].touch[i==0?2:(i<3?1:0)],path(name)});
                }
                addTriggerTouch(frame);
            }
            const bool accepted=suggest("/interaction_profiles/valve/frame_controller_valve",frame);
            log("Frame binding candidate: shoulder=%s level=%u accepted=%d",shoulder?shoulder:"omitted",static_cast<unsigned>(level),accepted);
            return accepted;
        });
        touchBindings=result.touch;extraBound=result.extra;
        log("Frame binding accepted=%d grouped touch=%d extra buttons=%d",result.accepted,touchBindings,extraBound);
        any=result.accepted || any;
    }
    if(!any) {log("No controller bindings accepted");return false;}
    if(gazeExtension) {
        gazeAction=action("eye_gaze",XR_ACTION_TYPE_POSE_INPUT);
        const XrPath profile=path("/interaction_profiles/ext/eye_gaze_interaction");
        const XrPath input=path("/user/eyes_ext/input/gaze_ext/pose");
        XrActionSuggestedBinding binding{gazeAction,input};
        XrInteractionProfileSuggestedBinding suggestion{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        suggestion.interactionProfile=profile;suggestion.countSuggestedBindings=1;suggestion.suggestedBindings=&binding;
        if(!gazeAction||!profile||!input||pSuggestInteractionProfileBindings(instance,&suggestion)!=XR_SUCCESS) {
            gazeAction=XR_NULL_HANDLE;log("Optional gaze binding unavailable; controller bindings retained");
        }
    }
    if(waistExtension) {
        waistAction=action("waist_heading",XR_ACTION_TYPE_POSE_INPUT);
        const XrPath profile=path("/interaction_profiles/htc/vive_tracker_htcx");
        const XrPath input=path("/user/vive_tracker_htcx/role/waist/input/grip/pose");
        XrActionSuggestedBinding binding{waistAction,input};
        XrInteractionProfileSuggestedBinding suggestion{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        suggestion.interactionProfile=profile;suggestion.countSuggestedBindings=1;suggestion.suggestedBindings=&binding;
        if(!waistAction||!profile||!input||pSuggestInteractionProfileBindings(instance,&suggestion)!=XR_SUCCESS) {
            waistAction=XR_NULL_HANDLE;log("Optional waist binding unavailable; controller bindings retained");
        }
    }
    XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};attach.countActionSets=1;attach.actionSets=&actionSet;
    if(!check(pAttachSessionActionSets(session,&attach),"attach actions")) return false;
    for(auto& a:actions) {
        XrActionSpaceCreateInfo space{XR_TYPE_ACTION_SPACE_CREATE_INFO};space.poseInActionSpace.orientation.w=1;
        space.action=a.grip;if(!check(pCreateActionSpace(session,&space,&a.gripSpace),"grip space")) return false;
        space.action=a.aim;if(!check(pCreateActionSpace(session,&space,&a.aimSpace),"aim space")) return false;
    }
    if(gazeAction) {
        XrActionSpaceCreateInfo space{XR_TYPE_ACTION_SPACE_CREATE_INFO};space.poseInActionSpace.orientation.w=1;space.action=gazeAction;
        if(pCreateActionSpace(session,&space,&gazeSpace)!=XR_SUCCESS)gazeSpace=XR_NULL_HANDLE;
        log("Optional gaze space ready=%d; sampling stays off until a consumer enables it",gazeSpace!=XR_NULL_HANDLE);
    }
    if(waistAction) {
        XrActionSpaceCreateInfo space{XR_TYPE_ACTION_SPACE_CREATE_INFO};space.poseInActionSpace.orientation.w=1;space.action=waistAction;
        if(pCreateActionSpace(session,&space,&waistSpace)!=XR_SUCCESS)waistSpace=XR_NULL_HANDLE;
        log("Optional waist space ready=%d; assign tracker role Waist in runtime",waistSpace!=XR_NULL_HANDLE);
    }
    return true;
}
void XrRuntime::sampleWaist() {
    waistValid=false;
    if(!focused()||!waistAction||!waistSpace||!localSpace||frameState.predictedDisplayTime<=0)return;
    XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};info.action=waistAction;
    XrActionStatePose active{XR_TYPE_ACTION_STATE_POSE};
    if(pGetActionStatePose(session,&info,&active)!=XR_SUCCESS||!active.isActive)return;
    XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
    constexpr auto flags=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
    if(pLocateSpace(waistSpace,localSpace,frameState.predictedDisplayTime,&location)!=XR_SUCCESS||(location.locationFlags&flags)!=flags)return;
    waistValid=waistCalibration.sample(location.pose.orientation,validHead?&head.orientation:nullptr,waistYaw);
}
void XrRuntime::sampleGaze() {
    gazeSample={};
    if(!gazeEnabled||!focused()||!gazeAction||!gazeSpace||!viewSpace||!localSpace||frameState.predictedDisplayTime<=0)return;
    XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};info.action=gazeAction;
    XrActionStatePose active{XR_TYPE_ACTION_STATE_POSE};
    if(pGetActionStatePose(session,&info,&active)!=XR_SUCCESS||!active.isActive)return;
    XrEyeGazeSampleTimeEXT sampleTime{XR_TYPE_EYE_GAZE_SAMPLE_TIME_EXT};
    XrSpaceLocation eye{XR_TYPE_SPACE_LOCATION};eye.next=&sampleTime;
    constexpr XrSpaceLocationFlags required=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|
        XR_SPACE_LOCATION_POSITION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
    const auto predicted=frameState.predictedDisplayTime;
    if(pLocateSpace(gazeSpace,localSpace,predicted,&eye)!=XR_SUCCESS||(eye.locationFlags&required)!=required||!GazeSample::poseValid(eye.pose))return;
    XrTime now=predicted,converted=0;LARGE_INTEGER counter{};
    if(pCounterToTime&&QueryPerformanceCounter(&counter)&&pCounterToTime(instance,&counter,&converted)==XR_SUCCESS&&converted>0)now=converted;
    if(sampleTime.time&&!GazeSample::fresh(sampleTime.time,now))return;
    XrSpaceLocation headAtSample{XR_TYPE_SPACE_LOCATION};
    const XrTime headTime=sampleTime.time?sampleTime.time:predicted;
    constexpr auto headRequired=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
    if(pLocateSpace(viewSpace,localSpace,headTime,&headAtSample)!=XR_SUCCESS||(headAtSample.locationFlags&headRequired)!=headRequired||
       !GazeSample::poseValid(headAtSample.pose)||!GazeSample::originsMatch(eye.pose,headAtSample.pose))return;
    gazeSample={eye.pose,headAtSample.pose,sampleTime.time?sampleTime.time:now,true,sampleTime.time!=0};
    gazeSample.evaluatedAt=now;
}
void XrRuntime::resetInputSample() {
    gazeSample={};waistValid=false;hands[0]=HandInput{};hands[1]=HandInput{};
    for(unsigned i=0;i<8;++i) extraValues[i]=extraActive[i]=false;
}
void XrRuntime::resolveHintBindings() {
    hintButtons.fill(0);
    std::array<bool,DigitalSources::Count> ambiguous{};
    auto collect=[&](unsigned slot,XrAction action){
        if(!action)return;
        XrBoundSourcesForActionEnumerateInfo info{XR_TYPE_BOUND_SOURCES_FOR_ACTION_ENUMERATE_INFO};
        info.action=action;
        XrPath bound[16]{};
        uint32_t count=0;
        if(pEnumerateBoundSourcesForAction(session,&info,16,&count,bound)!=XR_SUCCESS||count>16){
            ambiguous[slot]=true;
            return;
        }
        for(unsigned j=0;j<count;++j){
            char path[XR_MAX_PATH_LENGTH]{};
            uint32_t size=0;
            const unsigned button=pPathToString(instance,bound[j],sizeof(path),&size,path)==XR_SUCCESS
                ?hintButtonPath(path):0;
            if(!button||(hintButtons[slot]&&hintButtons[slot]!=button))ambiguous[slot]=true;
            else hintButtons[slot]=button;
        }
    };
    for(unsigned side=0;side<2;++side)for(unsigned b=0;b<6;++b)
        collect(DigitalSources::handSources[side][b],actions[side].buttons[b]);
    for(unsigned i=0;i<8;++i)collect(DigitalSources::extraSources[i],extraActions[i]);
    for(unsigned i=0;i<hintButtons.size();++i)if(ambiguous[i])hintButtons[i]=0;
    hintBindingsDirty=false;
}
void XrRuntime::sampleInput() {
    // Clears the previous sample only; active haptic pulses keep running.
    resetInputSample();
    FingerSample samples[2]{};
    if(!focused()) {for(auto& fallback:gripFallback)fallback.reset();fingerReference.tick(frameState.predictedDisplayTime,false,samples);return;}
    XrActiveActionSet active{actionSet,XR_NULL_PATH};
    XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};sync.countActiveActionSets=1;sync.activeActionSets=&active;
    if(pSyncActions(session,&sync)!=XR_SUCCESS) {for(auto& fallback:gripFallback)fallback.reset();fingerReference.tick(frameState.predictedDisplayTime,true,samples);return;}
    sampleGaze();
    sampleWaist();
    auto boolean=[&](XrAction action,bool& value,bool& known) {
        XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};gi.action=action;
        XrActionStateBoolean v{XR_TYPE_ACTION_STATE_BOOLEAN};
        known=pGetActionStateBoolean(session,&gi,&v)==XR_SUCCESS && v.isActive;
        value=known && v.currentState;
    };
    for(unsigned h=0;h<2;++h) {
        auto& a=actions[h];auto& hand=hands[h];
        XrInteractionProfileState profile{XR_TYPE_INTERACTION_PROFILE_STATE};
        const bool profileKnown=pGetCurrentInteractionProfile(session,userPaths[h],&profile)==XR_SUCCESS;
        if(profileKnown && profile.interactionProfile!=profiles[h]) {
            hintBindingsDirty=true;
            // R88i P1 #9 gap (a) (hold_freeze.h profileTransitionStartsInputGeneration): a controller that drops
            // and comes back with the profile it last had keeps the generation, as a focus loss does; a first or
            // different profile still starts a new one.
            if(profileTransitionStartsInputGeneration(calibrationProfiles[h],profile.interactionProfile))++inputEpoch;
            profiles[h]=profile.interactionProfile;
            // Revoke input ownership on every profile transition, but retain
            // learned rest through a temporary missing profile (SOMA S26U).
            if(profile.interactionProfile && profile.interactionProfile!=calibrationProfiles[h]) {
                calibrationProfiles[h]=profile.interactionProfile;
                fingerReference.profileChanged(h);
            }
            char name[XR_MAX_PATH_LENGTH]{};uint32_t size=0;
            if(profile.interactionProfile) pPathToString(instance,profile.interactionProfile,sizeof(name),&size,name);
            log("Controller %u profile: %s",h,name[0]?name:"inactive");
        }
        XrSpaceVelocity aimVelocity{XR_TYPE_SPACE_VELOCITY};
        auto pose=[&](XrAction action,XrSpace space,XrPosef& result,bool grip) {
            XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};gi.action=action;
            XrActionStatePose ap{XR_TYPE_ACTION_STATE_POSE};
            if(pGetActionStatePose(session,&gi,&ap)!=XR_SUCCESS || !ap.isActive) return false;
            XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
            XrSpaceVelocity velocity{XR_TYPE_SPACE_VELOCITY};
            location.next=&velocity;
            constexpr XrSpaceLocationFlags required=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
            if(pLocateSpace(space,localSpace,frameState.predictedDisplayTime,&location)!=XR_SUCCESS || (location.locationFlags&required)!=required) return false;
            if(!handTracking::orientationValid(location.pose.orientation)||!handTracking::positionValid(location.pose.position))return false;
            if(grip&&(velocity.velocityFlags&XR_SPACE_VELOCITY_LINEAR_VALID_BIT)&&
               std::isfinite(velocity.linearVelocity.x)&&std::isfinite(velocity.linearVelocity.y)&&
               std::isfinite(velocity.linearVelocity.z)) {
                hand.gripLinearVelocity=velocity.linearVelocity;
                hand.gripLinearVelocityValid=true;
            }
            if(grip&&(velocity.velocityFlags&XR_SPACE_VELOCITY_ANGULAR_VALID_BIT)&&
               std::isfinite(velocity.angularVelocity.x)&&std::isfinite(velocity.angularVelocity.y)&&
               std::isfinite(velocity.angularVelocity.z)) {
                hand.gripAngularVelocity=velocity.angularVelocity;
                hand.gripAngularVelocityValid=true;
            }
            if(!grip)aimVelocity=velocity;
            result=location.pose;return true;
        };
        hand.gripValid=pose(a.grip,a.gripSpace,hand.grip,true);hand.aimValid=pose(a.aim,a.aimSpace,hand.aim,false);
        XrPosef recovered;
        if(gripFallback[h].sample(inputEpoch,frameState.predictedDisplayTime,
            profileKnown&&profile.interactionProfile!=XR_NULL_PATH,
            hand.gripValid?&hand.grip:nullptr,hand.aimValid?&hand.aim:nullptr,recovered)) {
            hand.grip=recovered;hand.gripValid=hand.gripFromAim=true;
            const auto w=aimVelocity.angularVelocity,v=aimVelocity.linearVelocity;
            hand.gripAngularVelocityValid=(aimVelocity.velocityFlags&XR_SPACE_VELOCITY_ANGULAR_VALID_BIT)&&
                std::isfinite(w.x)&&std::isfinite(w.y)&&std::isfinite(w.z);
            if(hand.gripAngularVelocityValid)hand.gripAngularVelocity=w;
            hand.gripLinearVelocityValid=hand.gripAngularVelocityValid&&
                (aimVelocity.velocityFlags&XR_SPACE_VELOCITY_LINEAR_VALID_BIT)&&
                std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
            if(hand.gripLinearVelocityValid){
                const XrVector3f r{recovered.position.x-hand.aim.position.x,recovered.position.y-hand.aim.position.y,recovered.position.z-hand.aim.position.z};
                hand.gripLinearVelocity={v.x+w.y*r.z-w.z*r.y,v.y+w.z*r.x-w.x*r.z,v.z+w.x*r.y-w.y*r.x};
            }
        }
        auto analog=[&](XrAction action,float& value,bool& known) {
            XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};gi.action=action;
            XrActionStateFloat v{XR_TYPE_ACTION_STATE_FLOAT};
            known=pGetActionStateFloat(session,&gi,&v)==XR_SUCCESS && v.isActive && std::isfinite(v.currentState) && v.currentState>=0 && v.currentState<=1;
            if(known) value=v.currentState;
        };
        analog(a.trigger,hand.trigger,hand.triggerActive);analog(a.squeeze,hand.squeeze,hand.squeezeActive);
        hand.physicalAnalog={hand.trigger,hand.squeeze,hand.triggerActive,hand.squeezeActive};
        hand.physicalAnalogSample=true;
        XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};gi.action=a.stick;
        XrActionStateVector2f stick{XR_TYPE_ACTION_STATE_VECTOR2F};
        if(pGetActionStateVector2f(session,&gi,&stick)==XR_SUCCESS && stick.isActive && std::isfinite(stick.currentState.x) && std::isfinite(stick.currentState.y)) {
            hand.stickActive=true;
            hand.stick.x=std::clamp(stick.currentState.x,-1.f,1.f);hand.stick.y=std::clamp(stick.currentState.y,-1.f,1.f);
        }
        for(unsigned i=0;i<6;++i) boolean(a.buttons[i],hand.buttons[i],hand.buttonActive[i]);
        boolean(a.triggerTouch,hand.triggerTouch,hand.triggerTouchActive);
        bool frameRelease=touchBindings&&profileKnown&&frameProfile&&profiles[h]==frameProfile;
        bool indexRelease=indexTouchBindings&&profileKnown&&indexProfile&&profiles[h]==indexProfile;
        ContactAction contact[3]{};
        if(frameRelease||indexRelease)for(unsigned group=0;group<3;++group)
            if(!(indexRelease&&group==2))boolean(a.touch[group],contact[group].touched,contact[group].active);
        const auto evidence=controllerRelease(frameRelease?ReleaseProfile::Frame:indexRelease?ReleaseProfile::Index:ReleaseProfile::Unknown,
            frameRelease||indexRelease,contact,hand.triggerActive,hand.trigger,hand.squeezeActive,hand.squeeze);
        hand.touchKnown=evidence.known;hand.touched=evidence.touched;hand.released=evidence.released;
        if(fingerTrackingEnabled && profileKnown && profile.interactionProfile && trackers[h] && pLocateHandJointsEXT) {
            XrHandJointsLocateInfoEXT locate{XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT};locate.baseSpace=localSpace;locate.time=frameState.predictedDisplayTime;
            XrHandJointsMotionRangeInfoEXT range{XR_TYPE_HAND_JOINTS_MOTION_RANGE_INFO_EXT};range.handJointsMotionRange=XR_HAND_JOINTS_MOTION_RANGE_UNOBSTRUCTED_EXT;
            if(rangeExtension) locate.next=&range;
            XrHandJointLocationsEXT locations{XR_TYPE_HAND_JOINT_LOCATIONS_EXT};locations.jointCount=XR_HAND_JOINT_COUNT_EXT;locations.jointLocations=hand.joints;
            if(pLocateHandJointsEXT(trackers[h],&locate,&locations)==XR_SUCCESS) {
                hand.skeletonValid=handTracking::positionsValid(locations);
                hand.jointPosesValid=handTracking::posesValid(locations);
                hand.fingerCurlValid=handTracking::curls(locations,h,hand.fingerCurl);
            }
        }
        auto& sample=samples[h];std::copy(hand.fingerCurl,hand.fingerCurl+5,sample.raw);
        sample.valid=hand.fingerCurlValid;sample.trigger=hand.trigger;sample.squeeze=hand.squeeze;
        sample.triggerKnown=hand.triggerActive;sample.squeezeKnown=hand.squeezeActive;
        sample.touchKnown=hand.touchKnown;sample.touched=hand.touched;sample.released=hand.released;
        sample.verifiedReleaseProfile=evidence.verified;
    }
    fingerReference.tick(frameState.predictedDisplayTime,true,samples);
    for(unsigned h=0;h<2;++h)for(unsigned f=0;f<5;++f)
        hands[h].correctedFingerCurl[f]=fingerReference.correct(h,f,frameState.predictedDisplayTime,samples[h]);
    for(unsigned h=0;h<2;++h){
        auto& hand=hands[h];
        const auto logical=analogRoles.sample(h,inputEpoch,frameState.predictedDisplayTime,hand.physicalAnalog,
            hand.gripValid&&analogIdle&&analogIdle(h));
        hand.trigger=logical.trigger;hand.squeeze=logical.grip;
        hand.triggerActive=logical.triggerValid;hand.squeezeActive=logical.gripValid;
    }
    // Unbound actions report inactive. Core-only Frame bindings still carry
    // View/Menu, so they must not depend on optional extra-button acceptance.
    for(unsigned i=0;i<8;++i) boolean(extraActions[i],extraValues[i],extraActive[i]);
    if(hintBindingsDirty)resolveHintBindings();
}
void XrRuntime::haptic(unsigned h,float strength,XrDuration duration) {
    if(GetCurrentThreadId()!=owner||h>=2||!running||!session||!focused()||!actions[h].haptic||!pApplyHapticFeedback||
       !std::isfinite(strength)||strength<=0||(duration<=0&&duration!=XR_MIN_HAPTIC_DURATION))return;
    XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};info.action=actions[h].haptic;
    XrHapticVibration vibration{XR_TYPE_HAPTIC_VIBRATION};vibration.amplitude=std::clamp(strength,0.f,1.f);
    vibration.duration=std::min<XrDuration>(duration,500'000'000);vibration.frequency=XR_FREQUENCY_UNSPECIFIED;
    const auto result=pApplyHapticFeedback(session,&info,reinterpret_cast<const XrHapticBaseHeader*>(&vibration));
    static unsigned reports=0;
    if(reports<12){++reports;log("OpenXR haptic output: side=%u amplitude=%g duration=%lld result=%d",h,vibration.amplitude,static_cast<long long>(vibration.duration),int(result));}
    if(check(result,"haptic"))hapticActive[h]=true;
}
void XrRuntime::stopHaptics(unsigned hands) {
    if(GetCurrentThreadId()!=owner)return;
    for(unsigned side=0;side<2;++side)if((hands&(1u<<side))&&hapticActive[side]) {
        hapticActive[side]=false;
        if(session&&running&&actions[side].haptic&&pStopHapticFeedback) {
            XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};info.action=actions[side].haptic;
            check(pStopHapticFeedback(session,&info),"stop haptic");
        }
    }
}
}
