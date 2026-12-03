// SPDX-License-Identifier: GPL-3.0-or-later
// Bunker-specific OpenXR runtime. SOMA 1.06-S26FM is the reference baseline.
#pragma once
#define XR_NO_PROTOTYPES
#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_OPENGL
#include <windows.h>
#include <GL/gl.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <array>
#include <vector>
#include <string>
#include "finger_reference.h"
#include "multisample_stage.h"
#include "reference_space.h"
#include "gaze_sample.h"
#include "waist_heading.h"
#include "xr_grip_fallback.h"
#include "analog_roles.h"
#include "digital_bindings.h"

#define BVR_XR_FUNCTIONS(X) \
 X(DestroyInstance) X(GetSystem) X(GetSystemProperties) X(GetInstanceProperties) \
 X(CreateSession) X(DestroySession) X(CreateReferenceSpace) X(DestroySpace) \
 X(EnumerateViewConfigurationViews) X(EnumerateEnvironmentBlendModes) \
 X(EnumerateSwapchainFormats) X(CreateSwapchain) X(DestroySwapchain) \
 X(EnumerateSwapchainImages) X(AcquireSwapchainImage) X(WaitSwapchainImage) X(ReleaseSwapchainImage) \
 X(BeginSession) X(EndSession) X(WaitFrame) X(BeginFrame) X(EndFrame) X(LocateViews) X(PollEvent) \
 X(StringToPath) X(PathToString) X(CreateActionSet) X(DestroyActionSet) X(CreateAction) \
 X(SuggestInteractionProfileBindings) X(AttachSessionActionSets) X(CreateActionSpace) X(SyncActions) \
 X(GetActionStatePose) X(GetActionStateFloat) X(GetActionStateBoolean) X(GetActionStateVector2f) \
 X(LocateSpace) X(GetCurrentInteractionProfile) X(EnumerateBoundSourcesForAction) X(ApplyHapticFeedback) X(StopHapticFeedback)

namespace bvr {
class FrameWaiter;
using LogFunction = void (*)(const char*, ...);
struct HandInput {
    XrPosef grip{{0,0,0,1},{0,0,0}};
    XrPosef aim{{0,0,0,1},{0,0,0}};
    XrVector3f gripAngularVelocity{};
    XrVector3f gripLinearVelocity{};
    bool gripAngularVelocityValid=false;
    bool gripLinearVelocityValid=false;
    XrVector2f stick{};
    bool stickActive=false;
    float trigger=0, squeeze=0;
    AnalogPair physicalAnalog{};
    bool physicalAnalogSample=false;
    float anatomicalTrigger()const{return physicalAnalogSample?physicalAnalog.trigger:trigger;}
    float anatomicalGrip()const{return physicalAnalogSample?physicalAnalog.grip:squeeze;}
    bool gripValid=false, aimValid=false, triggerActive=false, squeezeActive=false;
    bool gripFromAim=false; // Current calibrated pose, never stale-pose retention.
    bool buttons[6]{}; // stick, primary, secondary, menu, recenter, bumper
    bool buttonActive[6]{};
    uint32_t touchKnown=0, touched=0, released=0;
    // Capacitive trigger touch (Touch/Index/Frame /input/trigger/touch). Used
    // only by the revolver balance (gunslinging) gate: a resting finger reads
    // ~0 analog, so a touched, unpressed trigger is that gate's light touch.
    bool triggerTouch=false, triggerTouchActive=false;
    // R28 (user's 1322 session: "hands kept losing grip", the revolver's
    // authored pose "kept breaking"; 28% of held frames were in a relation the
    // render correction refuses, in unbroken runs of 40-60 s): a finger merely
    // RESTING on the trigger counted as the balance gate's light pull (0.10),
    // so letting go of a sticky revolver with a finger on the trigger entered
    // the index-finger spin instead of dropping it, and stayed there. The
    // gate now needs a real analog pull (0.06-0.55); touch alone is not one.
    float balanceTrigger()const{return trigger;}
    bool skeletonValid=false, jointPosesValid=false, fingerCurlValid=false;
    float fingerCurl[5]{}; // normalized geometric flexion, never a gameplay action
    float correctedFingerCurl[5]{};
    XrHandJointLocationEXT joints[XR_HAND_JOINT_COUNT_EXT]{};
};
class XrRuntime {
public:
    bool initialize(const std::wstring& loaderPath, LogFunction logger);
    // All methods, including destruction, belong to the GL/game render thread.
    void shutdown();
    bool beginFrame(bool waitForPrediction=false);
    bool copyEye(unsigned eye, GLuint sourceFramebuffer, int width, int height);
    bool copyPanel(GLuint sourceFramebuffer, int width, int height);
    bool setPanelDistance(float metres) {
        if(GetCurrentThreadId()!=owner||!std::isfinite(metres)||metres<.75f||metres>4.f)return false;
        panelDistance=metres;return true;
    }
    bool endFrame(bool stereo);
    bool focused() const { return state==XR_SESSION_STATE_FOCUSED; }
    bool shouldRender() const { return frameOpen && frameState.shouldRender; }
    bool viewsValid() const { return validViews; }
    bool headValid() const { return frameOpen && validHead; }
    bool localFloorY(float& y) const;
    const XrPosef& headPose() const { return head; }
    // Shared fixed reference for menu submission and controller hit testing.
    // Re-anchor on menu entry/session input reset, never on ordinary head motion.
    const XrPosef& panelReferencePose() const;
    void recenterPanel() const;
    bool lost() const { return terminal; }
    bool usesSteamVR() const { return steamVR; }
    const XrView& view(unsigned eye) const { return eyeViews[eye]; }
    const HandInput& hand(unsigned index) const { return hands[index]; }
    unsigned hintButton(unsigned source) const {
        return focused()&&source<DigitalSources::Count&&!hintBindingsDirty?hintButtons[source]:0;
    }
    int eyeWidth(unsigned eye) const { return eyes[eye].width; }
    int eyeHeight(unsigned eye) const { return eyes[eye].height; }
    float panelRatio() const { return panelAspect; }
    float panelMetres() const { return panelDistance; }
    XrTime displayTime() const { return frameState.predictedDisplayTime; }
    uint64_t inputGeneration() const { return inputEpoch; }
    bool extraButton(unsigned index) const { return index<8 && extraValues[index]; }
    bool extraButtonActive(unsigned index) const { return index<8 && extraActive[index]; }
    unsigned controllerLabelFamily(unsigned side)const{
        if(side>1||!profiles[side])return 0;
        return profiles[side]==touchProfile?1:profiles[side]==indexProfile?2:profiles[side]==frameProfile?3:0;
    }
    void setGazeEnabled(bool enabled) {if(GetCurrentThreadId()==owner){gazeEnabled=enabled;if(!enabled)gazeSample={};}}
    const GazeSample& gaze() const {return gazeSample;}
    bool waistHeading(float& yaw) const {yaw=waistYaw;return frameOpen&&waistValid;}
    void resetWaistCalibration(){if(GetCurrentThreadId()==owner){waistCalibration.reset();waistValid=false;}}
    void haptic(unsigned hand, float strength, XrDuration duration);
    void stopHaptics(unsigned hands=3);
    void requestFingerReset() {fingerReference.request(frameState.predictedDisplayTime);}
    void cancelFingerReset() {fingerReference.cancel();}
    void setFingerTracking(bool enabled) {
        if(GetCurrentThreadId()!=owner||fingerTrackingEnabled==enabled)return;
        fingerTrackingEnabled=enabled;fingerReference.cancel();
        if(!enabled)for(auto& hand:hands)hand.skeletonValid=hand.jointPosesValid=hand.fingerCurlValid=false;
    }
    FingerReference::State fingerResetState() const {return fingerReference.state();}
    unsigned fingerResetCountdown() const {return fingerReference.countdown();}
    void setAnalogRoles(unsigned mask,bool (*idle)(unsigned)) {
        if(GetCurrentThreadId()==owner&&analogRoles.request(mask))analogIdle=idle;
    }
    unsigned appliedAnalogRoles()const{return analogRoles.applied();}
private:
    AnalogRoles analogRoles;
    bool (*analogIdle)(unsigned)=nullptr;
    friend struct XrInputFixture;
    struct Swapchain {
        XrSwapchain handle=XR_NULL_HANDLE;
        int width=0,height=0;
        std::vector<XrSwapchainImageOpenGLKHR> images;
        uint32_t acquired=0;
        bool acquiredPending=false, waited=false, copied=false;
    };
    struct Actions {
        XrAction grip{},aim{},trigger{},squeeze{},stick{},haptic{};
        XrAction buttons[6]{};
        XrAction touch[3]{};
        XrAction triggerTouch{}; // gunslinging light-touch gate only
        XrSpace gripSpace{},aimSpace{};
    };
    bool check(XrResult result, const char* operation);
    bool createSwapchain(Swapchain& swap, int width, int height, int64_t format);
    bool copy(Swapchain& swap, GLuint framebuffer, int width, int height);
    bool createActions();
    void sampleInput();
    void resolveHintBindings();
    bool hintBindingsDirty=true;
    std::array<unsigned,DigitalSources::Count> hintButtons{};
    void sampleGaze();
    void sampleWaist();
    bool poll();
    void applyReferenceChanges(XrTime predicted);
    void invalidateInput();
    void resetInputSample();
    XrPath path(const char* text);
    XrAction action(const char* name, XrActionType type);
    HMODULE loader=nullptr;
    LogFunction log=nullptr;
    DWORD owner=0;
    HGLRC context=nullptr;
    PFN_xrGetInstanceProcAddr get=nullptr;
#define BVR_MEMBER(name) PFN_xr##name p##name=nullptr;
    BVR_XR_FUNCTIONS(BVR_MEMBER)
#undef BVR_MEMBER
    PFN_xrCreateHandTrackerEXT pCreateHandTrackerEXT=nullptr;
    PFN_xrDestroyHandTrackerEXT pDestroyHandTrackerEXT=nullptr;
    PFN_xrLocateHandJointsEXT pLocateHandJointsEXT=nullptr;
    PFN_xrConvertWin32PerformanceCounterToTimeKHR pCounterToTime=nullptr;
    bool gazeExtension=false,clockExtension=false,gazeEnabled=false;
    XrAction gazeAction=XR_NULL_HANDLE;
    XrSpace gazeSpace=XR_NULL_HANDLE;
    GazeSample gazeSample;
    bool waistExtension=false,waistValid=false;
    float waistYaw=0;
    WaistHeading waistCalibration;
    XrAction waistAction=XR_NULL_HANDLE;
    XrSpace waistSpace=XR_NULL_HANDLE;
    XrInstance instance=XR_NULL_HANDLE;
    XrSystemId system=XR_NULL_SYSTEM_ID;
    XrSession session=XR_NULL_HANDLE;
    FrameWaiter* frameWaiter=nullptr;
    XrSpace localSpace=XR_NULL_HANDLE, viewSpace=XR_NULL_HANDLE, floorSpace=XR_NULL_HANDLE;
    XrActionSet actionSet=XR_NULL_HANDLE;
    XrAction extraActions[8]{};
    bool extraValues[8]{},extraActive[8]{},extraBound=false;
    uint64_t inputEpoch=1;
    ReferenceSpaceChanges referenceChanges;
    XrPosef localOffset{{0,0,0,1},{0,0,0}};
    unsigned referenceLogs=0;
    XrHandTrackerEXT trackers[2]{};
    XrPath userPaths[2]{}, profiles[2]{}, calibrationProfiles[2]{};
    XrPath frameProfile=XR_NULL_PATH,indexProfile=XR_NULL_PATH,touchProfile=XR_NULL_PATH;
    bool indexTouchBindings=false;
    FingerReference fingerReference;
    XrGripFallback gripFallback[2];
    bool fingerTrackingEnabled=true;
    bool frameExtension=false, handExtension=false, rangeExtension=false, touchBindings=false;
    bool running=false, frameOpen=false, terminal=false, validViews=false;
    bool validHead=false;
    bool steamVR=false;
    XrPosef head{{0,0,0,1},{0,0,0}};
    XrSessionState state=XR_SESSION_STATE_UNKNOWN;
    XrFrameState frameState{XR_TYPE_FRAME_STATE};
    XrView eyeViews[2]{{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
    Actions actions[2];
    bool hapticActive[2]{};
    HandInput hands[2];
    Swapchain eyes[2],panel;
    float panelAspect=16.f/9.f;
    float panelDistance=2.f;
    mutable XrPosef panelReference{{0,0,0,1},{0,0,0}};
    mutable bool panelReferenceValid=false;
    mutable uint64_t panelReferenceEpoch=0;
    GLuint destinationFramebuffer=0;
    MultisampleStage multisample;
    using GenFramebuffers = void (APIENTRY*)(GLsizei, GLuint*);
    using DeleteFramebuffers = void (APIENTRY*)(GLsizei, const GLuint*);
    using BindFramebuffer = void (APIENTRY*)(GLenum, GLuint);
    using FramebufferTexture2D = void (APIENTRY*)(GLenum, GLenum, GLenum, GLuint, GLint);
    using CheckFramebufferStatus = GLenum (APIENTRY*)(GLenum);
    using BlitFramebuffer = void (APIENTRY*)(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum);
    GenFramebuffers gen=nullptr;
    DeleteFramebuffers del=nullptr;
    BindFramebuffer bind=nullptr;
    FramebufferTexture2D attach=nullptr;
    CheckFramebufferStatus status=nullptr;
    BlitFramebuffer blit=nullptr;
};
}
