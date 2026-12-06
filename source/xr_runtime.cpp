// SPDX-License-Identifier: GPL-3.0-or-later
#include "xr_runtime.h"
#include "xr_frame_waiter.h"
#include "xr_extensions.h"
#include "panel_pointer.h"
#include <new>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace bvr {
namespace {
constexpr GLenum ReadFramebuffer=0x8CA8, DrawFramebuffer=0x8CA9, ColorAttachment=0x8CE0;
constexpr GLenum ReadBinding=0x8CAA, DrawBinding=0x8CA6, FramebufferComplete=0x8CD5;
constexpr GLenum FramebufferSRGB=0x8DB9;
void* glFunction(const char* name) {
    auto p=reinterpret_cast<void*>(wglGetProcAddress(name));
    auto value=reinterpret_cast<intptr_t>(p);
    return value==0 || value==1 || value==2 || value==3 || value==-1 ? nullptr : p;
}
bool poseValid(const XrPosef& pose) {
    const auto& q=pose.orientation; const auto& p=pose.position;
    float n=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    return std::isfinite(n) && n>.9f && n<1.1f && std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}
}
// R88l (audit: per-frame callers (wait/begin/end frame, acquire/wait image, haptics) logged every failure,
// i.e. every frame while a runtime refuses them). Per call site (operation name): the first 8 failures are
// logged, then at most one line every 5 s with the count suppressed since. Unknown sites beyond the table share
// one slot. Owner thread only (as every caller). Lost-session handling below is unchanged.
// The name is copied (some callers pass a stack label, xr_input.cpp action/path).
struct XrFailureSite {bool used=false;char name[64]{};uint64_t failures=0,suppressed=0,lastLog=0;};
static XrFailureSite xrFailureSites[48];
static XrFailureSite& xrFailureSite(const char* operation){
    const char* key=operation?operation:"";
    for(auto& site:xrFailureSites){
        if(!site.used){site.used=true;std::snprintf(site.name,sizeof(site.name),"%s",key);return site;}
        if(std::strncmp(site.name,key,sizeof(site.name)-1)==0)return site;
    }
    return xrFailureSites[47];
}
bool XrRuntime::check(XrResult result,const char* operation) {
    if (XR_SUCCEEDED(result)) return true;
    if(log){
        auto& site=xrFailureSite(operation);const uint64_t now=GetTickCount64();++site.failures;
        if(site.failures<=8){site.lastLog=now;log("XR %s failed (%d)",operation,result);}
        else if(now-site.lastLog>=5000){
            log("XR %s failed (%d); %llu more failures of this call since the last report (%llu total)",operation,result,
                static_cast<unsigned long long>(site.suppressed),static_cast<unsigned long long>(site.failures));
            site.lastLog=now;site.suppressed=0;
        } else ++site.suppressed;
    }
    if(result==XR_ERROR_INSTANCE_LOST || result==XR_ERROR_SESSION_LOST) terminal=true;
    return false;
}
bool XrRuntime::initialize(const std::wstring& loaderPath,LogFunction logger) {
    if(instance || session) return false;
    log=logger; owner=GetCurrentThreadId(); context=wglGetCurrentContext();
    if(!context || !wglGetCurrentDC()) return false;
    loader=LoadLibraryExW(loaderPath.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if(!loader) { log("OpenXR loader failed: %lu",GetLastError()); return false; }
    get=reinterpret_cast<PFN_xrGetInstanceProcAddr>(reinterpret_cast<void*>(GetProcAddress(loader,"xrGetInstanceProcAddr")));
    if(!get) { shutdown(); return false; }
    PFN_xrEnumerateInstanceExtensionProperties enumerate=nullptr;
    PFN_xrCreateInstance create=nullptr;
    get(XR_NULL_HANDLE,"xrEnumerateInstanceExtensionProperties",reinterpret_cast<PFN_xrVoidFunction*>(&enumerate));
    get(XR_NULL_HANDLE,"xrCreateInstance",reinterpret_cast<PFN_xrVoidFunction*>(&create));
    if(!enumerate || !create) { shutdown(); return false; }
    uint32_t count=0;
    if(!check(enumerate(nullptr,0,&count,nullptr),"enumerate extensions") || count>4096) { shutdown();return false; }
    std::vector<XrExtensionProperties> extensions(count,{XR_TYPE_EXTENSION_PROPERTIES});
    if(!check(enumerate(nullptr,count,&count,extensions.data()),"read extensions")) { shutdown();return false; }
    auto supports=[&](const char* name) {return std::any_of(extensions.begin(),extensions.end(),[&](const auto& e){return std::strcmp(e.extensionName,name)==0;});};
    if(!supports(XR_KHR_OPENGL_ENABLE_EXTENSION_NAME)) { log("OpenGL OpenXR extension unavailable"); shutdown();return false; }
    std::vector<const char*> enabled;
    frameExtension=supports("XR_VALVE_frame_controller_interaction");
    handExtension=supports(XR_EXT_HAND_TRACKING_EXTENSION_NAME);
    rangeExtension=handExtension && supports(XR_EXT_HAND_JOINTS_MOTION_RANGE_EXTENSION_NAME);
    gazeExtension=supports(XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME);
    clockExtension=gazeExtension&&supports(XR_KHR_WIN32_CONVERT_PERFORMANCE_COUNTER_TIME_EXTENSION_NAME);
    waistExtension=supports(XR_HTCX_VIVE_TRACKER_INTERACTION_EXTENSION_NAME);
    XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
    std::strcpy(ci.applicationInfo.applicationName,"Bunker VR");
    std::strcpy(ci.applicationInfo.engineName,"HPL3.5");
    ci.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);
    OptionalXrExtensions optional{frameExtension,handExtension,rangeExtension,gazeExtension,clockExtension};
    optional.waist=waistExtension;
    XrResult created=XR_ERROR_RUNTIME_FAILURE;
    const bool accepted=createWithOptionalExtensions(optional,[&](const OptionalXrExtensions& attempt) {
        enabled={XR_KHR_OPENGL_ENABLE_EXTENSION_NAME};
        if(attempt.frame)enabled.push_back("XR_VALVE_frame_controller_interaction");
        if(attempt.hands)enabled.push_back(XR_EXT_HAND_TRACKING_EXTENSION_NAME);
        if(attempt.motionRange)enabled.push_back(XR_EXT_HAND_JOINTS_MOTION_RANGE_EXTENSION_NAME);
        if(attempt.gaze)enabled.push_back(XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME);
        if(attempt.clock)enabled.push_back(XR_KHR_WIN32_CONVERT_PERFORMANCE_COUNTER_TIME_EXTENSION_NAME);
        if(attempt.waist)enabled.push_back(XR_HTCX_VIVE_TRACKER_INTERACTION_EXTENSION_NAME);
        ci.enabledExtensionCount=static_cast<uint32_t>(enabled.size());ci.enabledExtensionNames=enabled.data();
        instance=XR_NULL_HANDLE;created=create(&ci,&instance);
        if(XR_SUCCEEDED(created)&&instance!=XR_NULL_HANDLE)return true;
        if(XR_SUCCEEDED(created))created=XR_ERROR_RUNTIME_FAILURE;
        log("OpenXR instance candidate rejected: result=%d Frame=%d hands=%d range=%d",created,attempt.frame,attempt.hands,attempt.motionRange);
        return false;
    });
    frameExtension=optional.frame;handExtension=optional.hands;rangeExtension=optional.motionRange;
    gazeExtension=optional.gaze;clockExtension=optional.clock;
    waistExtension=optional.waist;
    if(!accepted) {check(created,"create instance");shutdown();return false;}
#define BVR_RESOLVE(name) if(!check(get(instance,"xr" #name,reinterpret_cast<PFN_xrVoidFunction*>(&p##name)),"resolve " #name) || !p##name) {shutdown();return false;}
    BVR_XR_FUNCTIONS(BVR_RESOLVE)
#undef BVR_RESOLVE
    XrInstanceProperties ip{XR_TYPE_INSTANCE_PROPERTIES};
    steamVR=false;
    if(check(pGetInstanceProperties(instance,&ip),"runtime properties")){
        steamVR=std::strstr(ip.runtimeName,"SteamVR")!=nullptr;
        log("Runtime %s; Frame=%d hand tracking=%d motion range=%d",ip.runtimeName,frameExtension,handExtension,rangeExtension);
    }
    XrSystemGetInfo gi{XR_TYPE_SYSTEM_GET_INFO};gi.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    if(!check(pGetSystem(instance,&gi,&system),"get system")) {shutdown();return false;}
    if(gazeExtension) {
        XrSystemEyeGazeInteractionPropertiesEXT eye{XR_TYPE_SYSTEM_EYE_GAZE_INTERACTION_PROPERTIES_EXT};
        XrSystemProperties properties{XR_TYPE_SYSTEM_PROPERTIES};properties.next=&eye;
        gazeExtension=pGetSystemProperties(instance,system,&properties)==XR_SUCCESS&&eye.supportsEyeGazeInteraction;
        log("Optional gaze device support=%d; action activity also requires runtime access/calibration",gazeExtension);
    }
    if(gazeExtension&&clockExtension)
        get(instance,"xrConvertWin32PerformanceCounterToTimeKHR",reinterpret_cast<PFN_xrVoidFunction*>(&pCounterToTime));
    PFN_xrGetOpenGLGraphicsRequirementsKHR requirements=nullptr;
    if(!check(get(instance,"xrGetOpenGLGraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&requirements)),"GL requirements function") || !requirements) {shutdown();return false;}
    XrGraphicsRequirementsOpenGLKHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_KHR};
    if(!check(requirements(instance,system,&req),"GL requirements")) {shutdown();return false;}
    int major=0,minor=0;const char* version=reinterpret_cast<const char*>(glGetString(GL_VERSION));
    if(!version || std::sscanf(version,"%d.%d",&major,&minor)!=2 || XR_MAKE_VERSION(major,minor,0)<req.minApiVersionSupported || XR_MAKE_VERSION(major,minor,0)>req.maxApiVersionSupported) {log("Unsupported GL version: %s",version?version:"none");shutdown();return false;}
    gen=reinterpret_cast<GenFramebuffers>(glFunction("glGenFramebuffers"));
    del=reinterpret_cast<DeleteFramebuffers>(glFunction("glDeleteFramebuffers"));
    bind=reinterpret_cast<BindFramebuffer>(glFunction("glBindFramebuffer"));
    attach=reinterpret_cast<FramebufferTexture2D>(glFunction("glFramebufferTexture2D"));
    status=reinterpret_cast<CheckFramebufferStatus>(glFunction("glCheckFramebufferStatus"));
    blit=reinterpret_cast<BlitFramebuffer>(glFunction("glBlitFramebuffer"));
    if(!gen || !del || !bind || !attach || !status || !blit) {log("Required GL framebuffer functions unavailable");shutdown();return false;}
    XrGraphicsBindingOpenGLWin32KHR binding{XR_TYPE_GRAPHICS_BINDING_OPENGL_WIN32_KHR};
    binding.hDC=wglGetCurrentDC();binding.hGLRC=context;
    XrSessionCreateInfo sci{XR_TYPE_SESSION_CREATE_INFO};sci.next=&binding;sci.systemId=system;
    if(!check(pCreateSession(instance,&sci,&session),"create session")) {shutdown();return false;}
    XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};rs.poseInReferenceSpace.orientation.w=1;
    rs.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;
    if(!check(pCreateReferenceSpace(session,&rs,&localSpace),"local space")) {shutdown();return false;}
    rs.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_VIEW;
    if(!check(pCreateReferenceSpace(session,&rs,&viewSpace),"view space")) {shutdown();return false;}
    rs.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_STAGE;
    if(XR_FAILED(pCreateReferenceSpace(session,&rs,&floorSpace)))floorSpace=XR_NULL_HANDLE;
    if(!createActions()) {shutdown();return false;}
    count=0;
    if(!check(pEnumerateViewConfigurationViews(instance,system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,0,&count,nullptr),"count views") || count!=2) {shutdown();return false;}
    XrViewConfigurationView views[2]{{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}};
    if(!check(pEnumerateViewConfigurationViews(instance,system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,2,&count,views),"read views") || count!=2) {shutdown();return false;}
    count=0;
    if(!check(pEnumerateEnvironmentBlendModes(instance,system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,0,&count,nullptr),"count blend modes") || count>128) {shutdown();return false;}
    std::vector<XrEnvironmentBlendMode> modes(count);
    if(!check(pEnumerateEnvironmentBlendModes(instance,system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,count,&count,modes.data()),"read blend modes") || std::find(modes.begin(),modes.end(),XR_ENVIRONMENT_BLEND_MODE_OPAQUE)==modes.end()) {shutdown();return false;}
    count=0;
    if(!check(pEnumerateSwapchainFormats(session,0,&count,nullptr),"count formats") || count>4096) {shutdown();return false;}
    std::vector<int64_t> formats(count);
    if(!check(pEnumerateSwapchainFormats(session,count,&count,formats.data()),"read formats")) {shutdown();return false;}
    int64_t format=0;
    for(int64_t candidate : {int64_t(0x8C43),int64_t(0x8058)}) if(std::find(formats.begin(),formats.end(),candidate)!=formats.end()) {format=candidate;break;}
    if(!format) {log("No compatible color format");shutdown();return false;}
    for(unsigned i=0;i<2;++i) if(!createSwapchain(eyes[i],views[i].recommendedImageRectWidth,views[i].recommendedImageRectHeight,format)) {shutdown();return false;}
    // R88ad ultrawide: 3072x1536 (was 2048x2048, about the same memory). The desktop backbuffer is blitted (linear,
    // no mips) into it, so a 3440-wide 21:9 desktop was squeezed 1.68:1 horizontally and thin glyphs aliased;
    // now 1.12:1 (2560x1440: magnified). Heights up to 1536 are not reduced. A 5120-wide 32:9 desktop is 1.67:1.
    if(!createSwapchain(panel,3072,1536,format)) {shutdown();return false;}
    gen(1,&destinationFramebuffer);
    if(!destinationFramebuffer) {shutdown();return false;}
    if(handExtension) {
        get(instance,"xrCreateHandTrackerEXT",reinterpret_cast<PFN_xrVoidFunction*>(&pCreateHandTrackerEXT));
        get(instance,"xrDestroyHandTrackerEXT",reinterpret_cast<PFN_xrVoidFunction*>(&pDestroyHandTrackerEXT));
        get(instance,"xrLocateHandJointsEXT",reinterpret_cast<PFN_xrVoidFunction*>(&pLocateHandJointsEXT));
        XrSystemHandTrackingPropertiesEXT ht{XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT};
        XrSystemProperties sp{XR_TYPE_SYSTEM_PROPERTIES};sp.next=&ht;
        if(!check(pGetSystemProperties(instance,system,&sp),"hand tracking properties") || !ht.supportsHandTracking) handExtension=false;
        if(handExtension && pCreateHandTrackerEXT && pDestroyHandTrackerEXT && pLocateHandJointsEXT) for(unsigned h=0;h<2;++h) {
            XrHandTrackerCreateInfoEXT hi{XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT};
            hi.hand=h?XR_HAND_RIGHT_EXT:XR_HAND_LEFT_EXT;hi.handJointSet=XR_HAND_JOINT_SET_DEFAULT_EXT;
            check(pCreateHandTrackerEXT(session,&hi,&trackers[h]),"create hand tracker");
        }
    }
    log("XR initialized, eyes=%dx%d / %dx%d format=%lld",eyes[0].width,eyes[0].height,eyes[1].width,eyes[1].height,static_cast<long long>(format));
    return true;
}
bool XrRuntime::createSwapchain(Swapchain& swap,int width,int height,int64_t format) {
    if(width<=0 || height<=0 || width>16384 || height>16384) return false;
    XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    ci.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT|XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
    ci.format=format;ci.sampleCount=1;ci.width=width;ci.height=height;ci.faceCount=1;ci.arraySize=1;ci.mipCount=1;
    if(!check(pCreateSwapchain(session,&ci,&swap.handle),"create swapchain")) return false;
    swap.width=width;swap.height=height;
    uint32_t count=0;
    if(!check(pEnumerateSwapchainImages(swap.handle,0,&count,nullptr),"count swap images") || !count || count>1024) return false;
    swap.images.assign(count,{XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR});
    return check(pEnumerateSwapchainImages(swap.handle,count,&count,reinterpret_cast<XrSwapchainImageBaseHeader*>(swap.images.data())),"read swap images");
}
// Real input invalidation (session state, reference space, shutdown) also
// stops vibration. The per-frame sample reset must not: SOMA only stops a
// pulse when the shoulder buzz loses eligibility (1078 headset defect #1).
void XrRuntime::invalidateInput() { stopHaptics();resetInputSample(); }
bool XrRuntime::poll() {
    XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
    for(;;) {
        XrResult result=pPollEvent(instance,&event);
        if(result==XR_EVENT_UNAVAILABLE) break;
        if(!check(result,"poll events")) return false;
        if(event.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) terminal=true;
        if(event.type==XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED &&
           reinterpret_cast<const XrEventDataInteractionProfileChanged*>(&event)->session==session)
            hintBindingsDirty=true;
        if(event.type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
            const auto& change=*reinterpret_cast<const XrEventDataSessionStateChanged*>(&event);
            if(change.session==session) {
                // R88i P1 #9 (user decision 2026-11-28 "Freeze holds"): focus and visibility changes of a
                // running session (SteamVR dashboard, headset removed) keep the input generation, so a hold
                // kept through the loss (hold_freeze.h) still owns its press when input returns. Every input
                // consumer still resets on the unfocused samples (invalidateInput below, focused() false) and
                // on its own >100 ms gap rule; the neutral barrier still blocks new interactions. Starting,
                // stopping or losing the session still starts a new generation.
                const auto inSession=[](XrSessionState s){return s==XR_SESSION_STATE_SYNCHRONIZED||
                    s==XR_SESSION_STATE_VISIBLE||s==XR_SESSION_STATE_FOCUSED;};
                if(state!=change.state&&!(inSession(state)&&inSession(change.state))) ++inputEpoch;
                state=change.state;log("XR session state=%d",state);
                if(state!=XR_SESSION_STATE_FOCUSED) {
                    invalidateInput();FingerSample absent[2]{};
                    fingerReference.tick(frameState.predictedDisplayTime,false,absent);
                }
                if(state==XR_SESSION_STATE_READY && !running) {
                    XrSessionBeginInfo begin{XR_TYPE_SESSION_BEGIN_INFO};begin.primaryViewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                    running=check(pBeginSession(session,&begin),"begin session");
                    if(running) {
                        frameWaiter=new(std::nothrow) FrameWaiter;
                        if(!frameWaiter || !frameWaiter->start(session,pWaitFrame)) {
                            log("Frame timing worker unavailable");terminal=true;
                        }
                    }
                } else if(state==XR_SESSION_STATE_STOPPING && running) {
                    if(frameWaiter) {frameWaiter->stop();delete frameWaiter;frameWaiter=nullptr;}
                    if(frameOpen) endFrame(false);
                    check(pEndSession(session),"end session");running=false;
                } else if(state==XR_SESSION_STATE_EXITING || state==XR_SESSION_STATE_LOSS_PENDING) terminal=true;
            }
        }
        if(event.type==XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING) {
            const auto& change=*reinterpret_cast<const XrEventDataReferenceSpaceChangePending*>(&event);
            if(change.session==session && change.referenceSpaceType==XR_REFERENCE_SPACE_TYPE_LOCAL) {
                if(!referenceChanges.push({change.changeTime,change.poseValid!=0,change.poseInPreviousSpace})) {
                    ++inputEpoch;invalidateInput();
                    if(referenceLogs++<32)log("XR origin queue unavailable; compensation disabled for this session");
                }
            }
        }
        event={XR_TYPE_EVENT_DATA_BUFFER};
    }
    return !terminal;
}
bool XrRuntime::localFloorY(float& y) const {
    if(!floorSpace||!localSpace||!headValid()||!focused())return false;
    XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
    const auto required=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
    if(XR_FAILED(pLocateSpace(floorSpace,localSpace,displayTime(),&location))||
       (location.locationFlags&required)!=required)return false;
    const auto& q=location.pose.orientation;
    if(!(1.f-2.f*(q.x*q.x+q.z*q.z)>.999f))return false;
    y=location.pose.position.y;return std::isfinite(y);
}
void XrRuntime::applyReferenceChanges(XrTime predicted) {
    // Previous EndFrame is complete; every subsequent locate/submission reads
    // localSpace. No native camera, body or cached controller is rewritten.
    if(frameOpen||!session||GetCurrentThreadId()!=owner)return;
    ReferenceSpaceChanges::Change change;
    while(referenceChanges.take(predicted,change)) {
        XrReferenceSpaceCreateInfo info{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        info.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;
        if(!change.valid||!ReferenceSpaceChanges::compose(change.pose,localOffset,info.poseInReferenceSpace)) {
            waistCalibration.reset();
            ++inputEpoch;invalidateInput();
            if(referenceLogs++<32)log("XR origin transform unavailable; relative input history invalidated");
            continue;
        }
        XrSpace next=XR_NULL_HANDLE;
        if(!pCreateReferenceSpace||XR_FAILED(pCreateReferenceSpace(session,&info,&next))||!next) {
            waistCalibration.reset();
            ++inputEpoch;invalidateInput();
            if(referenceLogs++<32)log("XR compensated space creation failed; existing space retained");
            continue;
        }
        XrSpace previous=localSpace;localSpace=next;localOffset=info.poseInReferenceSpace;
        if(!pDestroySpace||XR_FAILED(pDestroySpace(previous))) {
            // The session still owns the retired child if explicit destruction
            // failed. Do not retry a potentially invalid handle or grow a leak.
            referenceChanges.disable();
            if(referenceLogs++<32)log("XR old space cleanup failed; further compensation disabled");
            break;
        }
        if(referenceLogs++<32)log("XR origin compensated at predicted time; application frame retained");
    }
}
bool XrRuntime::beginFrame(bool waitForPrediction) {
    if(!session || GetCurrentThreadId()!=owner || wglGetCurrentContext()!=context || frameOpen || !poll() || !running) return false;
    validViews=false;validHead=false;for(auto& eye:eyes) eye.copied=false;panel.copied=false;
    frameState={XR_TYPE_FRAME_STATE};
    XrResult timing=XR_SUCCESS;
    // Unfocused runtimes can throttle to a few frames per second. Keep native
    // menu/event processing responsive while that wait is pending. Focused VR
    // still consumes exactly one predicted frame before rendering either eye.
    if(!frameWaiter || !frameWaiter->take(focused()||waitForPrediction,frameState,timing)) return false;
    if(!check(timing,"wait frame")) return false;
    applyReferenceChanges(frameState.predictedDisplayTime);
    XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};
    const auto beginStart=GetTickCount64();
    if(!check(pBeginFrame(session,&begin),"begin frame")) return false;
    const auto locateStart=GetTickCount64();
    frameOpen=true;
    XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};locate.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    locate.displayTime=frameState.predictedDisplayTime;locate.space=localSpace;
    XrViewState vs{XR_TYPE_VIEW_STATE};uint32_t count=0;
    XrResult result=pLocateViews(session,&locate,&vs,2,&count,eyeViews);
    constexpr XrViewStateFlags flags=XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT;
    validViews=XR_SUCCEEDED(result) && count==2 && (vs.viewStateFlags&flags)==flags && poseValid(eyeViews[0].pose) && poseValid(eyeViews[1].pose);
    // View-space origin is the runtime's head centre. Averaging eye rotations
    // would be incorrect on canted displays and loses the native head reference.
    XrSpaceLocation headLocation{XR_TYPE_SPACE_LOCATION};
    result=pLocateSpace(viewSpace,localSpace,frameState.predictedDisplayTime,&headLocation);
    constexpr XrSpaceLocationFlags headFlags=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT;
    validHead=XR_SUCCEEDED(result) && (headLocation.locationFlags&headFlags)==headFlags && poseValid(headLocation.pose);
    if(validHead) head=headLocation.pose;
    const auto inputStart=GetTickCount64();
    sampleInput();
    static unsigned timingSamples=0;
    if(timingSamples++<8) log("XR begin stages ms: begin=%llu locate=%llu input=%llu head=%d views=%d",
        locateStart-beginStart,inputStart-locateStart,GetTickCount64()-inputStart,validHead,validViews);
    return true;
}
bool XrRuntime::copy(Swapchain& swap,GLuint framebuffer,int width,int height) {
    swap.copied=false;
    if(!shouldRender() || width<=0 || height<=0 || wglGetCurrentContext()!=context) return false;
    if(!multisample.prepare(framebuffer,width,height,framebuffer))return false;
    if(!swap.acquiredPending) {
        XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        if(!check(pAcquireSwapchainImage(swap.handle,&acquire,&swap.acquired),"acquire image")) return false;
        swap.acquiredPending=true;
    }
    if(!swap.waited) {
        XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wait.timeout=50'000'000;
        XrResult result=pWaitSwapchainImage(swap.handle,&wait);
        if(result==XR_TIMEOUT_EXPIRED) return false;
        if(!check(result,"wait image")) return false;
        swap.waited=true;
    }
    if(swap.acquired>=swap.images.size()) {terminal=true;return false;}
    GLint oldRead=0,oldDraw=0,oldReadBuffer=0,sourceReadBuffer=0;
    glGetIntegerv(ReadBinding,&oldRead);glGetIntegerv(DrawBinding,&oldDraw);glGetIntegerv(GL_READ_BUFFER,&oldReadBuffer);
    GLboolean scissor=glIsEnabled(GL_SCISSOR_TEST),srgb=glIsEnabled(FramebufferSRGB),discard=glIsEnabled(0x8C89);
    glDisable(GL_SCISSOR_TEST);glDisable(FramebufferSRGB);glDisable(0x8C89);
    bind(ReadFramebuffer,framebuffer);glGetIntegerv(GL_READ_BUFFER,&sourceReadBuffer);
    glReadBuffer(framebuffer?ColorAttachment:GL_BACK);
    bind(DrawFramebuffer,destinationFramebuffer);
    attach(DrawFramebuffer,ColorAttachment,GL_TEXTURE_2D,swap.images[swap.acquired].image,0);
    glDrawBuffer(ColorAttachment);
    bool complete=status(DrawFramebuffer)==FramebufferComplete;
    if(complete) {
        blit(0,0,width,height,0,0,swap.width,swap.height,GL_COLOR_BUFFER_BIT,GL_LINEAR);
        complete=glGetError()==GL_NO_ERROR;
    }
    attach(DrawFramebuffer,ColorAttachment,GL_TEXTURE_2D,0,0);
    // Read-buffer selection belongs to the framebuffer object. Restore the
    // source object's selection even when it was not previously bound.
    glReadBuffer(sourceReadBuffer);
    bind(ReadFramebuffer,oldRead);glReadBuffer(oldReadBuffer);bind(DrawFramebuffer,oldDraw);
    if(scissor) glEnable(GL_SCISSOR_TEST);if(srgb) glEnable(FramebufferSRGB);if(discard)glEnable(0x8C89);
    XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    bool released=check(pReleaseSwapchainImage(swap.handle,&release),"release image");
    if(released) {swap.acquiredPending=false;swap.waited=false;}
    swap.copied=complete && released;
    return swap.copied;
}
bool XrRuntime::copyEye(unsigned eye,GLuint framebuffer,int width,int height) {return eye<2 && copy(eyes[eye],framebuffer,width,height);}
bool XrRuntime::copyPanel(GLuint framebuffer,int width,int height) {
    panelAspect=static_cast<float>(width)/std::max(height,1);
    return copy(panel,framebuffer,width,height);
}
void XrRuntime::recenterPanel() const {
    if(GetCurrentThreadId()==owner&&validHead){
        panelReferenceValid=false;
        panelReferencePose();
    }
}
const XrPosef& XrRuntime::panelReferencePose() const {
    if(GetCurrentThreadId()==owner&&validHead&&(!panelReferenceValid||panelReferenceEpoch!=inputEpoch)) {
        const auto& q=head.orientation;
        const float yaw=std::atan2(2.f*(q.x*q.z+q.w*q.y),1.f-2.f*(q.x*q.x+q.y*q.y));
        panelReference={ {0,std::sin(yaw*.5f),0,std::cos(yaw*.5f)},head.position };
        panelReferenceValid=true;panelReferenceEpoch=inputEpoch;
    }
    return panelReference;
}
bool XrRuntime::endFrame(bool stereo) {
    if(!frameOpen || GetCurrentThreadId()!=owner) return false;
    XrCompositionLayerProjectionView projectionViews[2]{{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
    XrCompositionLayerProjection projection{XR_TYPE_COMPOSITION_LAYER_PROJECTION};projection.space=localSpace;
    projection.viewCount=2;projection.views=projectionViews;
    XrCompositionLayerQuad quad{XR_TYPE_COMPOSITION_LAYER_QUAD};quad.space=localSpace;quad.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
    quad.pose=panelReferencePose();
    const auto& q=quad.pose.orientation;
    quad.pose.position.x-=panelDistance*2.f*q.w*q.y;
    quad.pose.position.z-=panelDistance*(1.f-2.f*q.y*q.y);
    const PanelSize panelMetresWide=panelSize(panelAspect);   // R88ad: shared with panelRay (ultrawide keeps the height)
    quad.size={panelMetresWide.width,panelMetresWide.height};
    quad.subImage={panel.handle,{{0,0},{panel.width,panel.height}},0};
    const XrCompositionLayerBaseHeader* layer=nullptr;
    if(frameState.shouldRender && stereo && validViews && eyes[0].copied && eyes[1].copied) {
        for(unsigned i=0;i<2;++i) {
            projectionViews[i].pose=eyeViews[i].pose;projectionViews[i].fov=eyeViews[i].fov;
            projectionViews[i].subImage={eyes[i].handle,{{0,0},{eyes[i].width,eyes[i].height}},0};
        }
        layer=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&projection);
        panelReferenceValid=false;
    } else if(frameState.shouldRender && panel.copied&&panelReferenceValid) layer=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quad);
    XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};end.displayTime=frameState.predictedDisplayTime;end.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    end.layerCount=layer?1:0;end.layers=layer?&layer:nullptr;
    bool ok=check(pEndFrame(session,&end),"end frame");frameOpen=false;
    return ok;
}
void XrRuntime::shutdown() {
    panelReferenceValid=false;panelReferenceEpoch=0;
    stopHaptics();
    if(owner && GetCurrentThreadId()!=owner) return;
    if(frameWaiter) {frameWaiter->stop();delete frameWaiter;frameWaiter=nullptr;}
    invalidateInput();
    if(frameOpen && pEndFrame) {panel.copied=false;endFrame(false);}
    for(auto& tracker:trackers) if(tracker && pDestroyHandTrackerEXT) {pDestroyHandTrackerEXT(tracker);tracker=XR_NULL_HANDLE;}
    if(destinationFramebuffer && del && wglGetCurrentContext()==context) del(1,&destinationFramebuffer);
    destinationFramebuffer=0;
    multisample.shutdown();
    for(auto* swap:{&eyes[0],&eyes[1],&panel}) {if(swap->handle && pDestroySwapchain) pDestroySwapchain(swap->handle);*swap=Swapchain{};}
    for(auto& a:actions) {if(a.gripSpace && pDestroySpace) pDestroySpace(a.gripSpace);if(a.aimSpace && pDestroySpace) pDestroySpace(a.aimSpace);a=Actions{};}
    if(gazeSpace&&pDestroySpace)pDestroySpace(gazeSpace);gazeSpace=XR_NULL_HANDLE;gazeAction=XR_NULL_HANDLE;
    if(waistSpace&&pDestroySpace)pDestroySpace(waistSpace);waistSpace=XR_NULL_HANDLE;waistAction=XR_NULL_HANDLE;
    waistExtension=waistValid=false;waistCalibration.reset();waistYaw=0;
    if(localSpace && pDestroySpace) pDestroySpace(localSpace);localSpace=XR_NULL_HANDLE;
    if(viewSpace && pDestroySpace) pDestroySpace(viewSpace);viewSpace=XR_NULL_HANDLE;
    if(floorSpace && pDestroySpace) pDestroySpace(floorSpace);floorSpace=XR_NULL_HANDLE;
    if(session && pDestroySession) pDestroySession(session);session=XR_NULL_HANDLE;
    if(actionSet && pDestroyActionSet) pDestroyActionSet(actionSet);actionSet=XR_NULL_HANDLE;
    if(instance && pDestroyInstance) pDestroyInstance(instance);instance=XR_NULL_HANDLE;
    if(loader) FreeLibrary(loader);loader=nullptr;
    owner=0;context=nullptr;running=false;frameOpen=false;validViews=false;validHead=false;
    terminal=false;state=XR_SESSION_STATE_UNKNOWN;touchBindings=false;
    extraBound=false;for(auto& action:extraActions) action=XR_NULL_HANDLE;
    hintBindingsDirty=true;hintButtons.fill(0);
    profiles[0]=profiles[1]=XR_NULL_PATH;
    calibrationProfiles[0]=calibrationProfiles[1]=XR_NULL_PATH;++inputEpoch;
    for(auto& fallback:gripFallback)fallback.reset();
    referenceChanges={};localOffset={{0,0,0,1},{0,0,0}};referenceLogs=0;
    gazeExtension=clockExtension=gazeEnabled=false;pCounterToTime=nullptr;gazeSample={};
    frameProfile=indexProfile=touchProfile=XR_NULL_PATH;indexTouchBindings=false;fingerReference=FingerReference{};
}
}
