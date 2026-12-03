// SPDX-License-Identifier: GPL-3.0-or-later
#include "bunker_native_addresses.h"
#include "bunker_render_addresses.h"
#include "save_schema_probe.h"
#include "gameplay_mode.h"
#include "script_type_id.h"
#include "xr_runtime.h"
#include "win_util.h"
#include "isolated_configuration.h"
#include "target_profile.generated.h"
#include "script_bridge.h"
#include "camera_lease.h"
#include "stereo_renderer.h"
#include "background_stereo.h"
#include "gui_hooks.h"
#include "native_hands.h"
#include "native_physics.h"
#include "native_mouse.h"
#include "native_texture_budget.h"
#include "native_audio.h"
#include "foveation.h"
#include "run_log.h"
#include "async_run_log.h"
#include "private_crash_probe.h"
#include "crash_trace.h"
#include "perf_profile.h"
#include "foveation_timing.h"
#include "cpu_sampler.h"
#include "texture_storage_hooks.h"
#include "perf_mesh_stream.h"
#include "private_input_timing_143.h"
#include "private_atlas_profile797.h"
#include "private_render_cadence.h"
#if defined(BUNKER_VR_PRIVATE_RENDER_PROFILE)
#include "private_render_profile828.h"
#include "private_opaque_scope850.h"
#endif
#if defined(BUNKER_VR_PRIVATE_STREAM_PROFILE)
#include "private_stream_profile820.h"
#endif
#include <MinHook.h>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cmath>
#include <string>
#include <vector>

// R88l: defined in script_bridge.cpp (session-loss gun record; declared here, script_bridge.h is not changed).
namespace bvr {void recordScriptSessionLossGuns();}
namespace {
HMODULE self=nullptr;
SRWLOCK logLock=SRWLOCK_INIT;
FILE* logFile=nullptr;
unsigned logLines=0;
bvr::AsyncRunLog asyncLog;
bool asyncOwnsFile=false; // protected by logLock during handover
using NativeGameCleanup=void (*)(void*);
NativeGameCleanup originalGameCleanup=nullptr;
std::atomic<bool> started{false},stopRequested{false};
std::atomic<bool> startupSucceeded{false};
std::atomic<bool> presentationSuspended{false};
bool presentationWasSuspended=false;
bool bridgeStopped=false;
bvr::XrRuntime xr;
bvr::StereoRenderer stereo;
bvr::FoveationTiming shellSceneTiming;
bool stereoDiagnostic=false,stereoReady=false,stereoCopied=false;
bool grabDiagnostic=false;
uint64_t stereoEpoch=0,stereoInputGeneration=0;
uint64_t sceneFrame=0;
bool xrReady=false;
bool backgroundTest=false;
bool isolatedProfile=false;
bool backgroundOpenXR=false,backgroundXRCaptured=false;
bool backgroundXRLeftFirst=false;
unsigned backgroundXRCaptureAttempts=0,backgroundXRRendered=0,backgroundXRSubmitted=0;
bool backgroundStereoEnabled=false,backgroundStereoHands=false;
bvr::BackgroundStereo backgroundStereo;
int backgroundRenderSize[2]{};
ULONGLONG backgroundWorldSince=0;
// R37 U0 (TEST HARNESS ONLY): headset-like render cadence of the private
// synthetic-source session (private_render_cadence.h). 0 = off (unchanged).
unsigned cadenceRenders=0;
bvr::RenderCadencePacer cadencePacer;
bool cadenceRunWhenLate=false;
bool frameStarted=false;
ULONGLONG nextAttempt=0;
uint64_t frames=0;
uint64_t nativeFrames=0;
ULONGLONG beginMilliseconds=0,renderMilliseconds=0;
std::wstring loaderPath;
using SwapWindow=void (*)(void*);
using DeleteContext=void (*)(void*);
using DrawableSize=void (*)(void*,int*,int*);
SwapWindow originalSwap=nullptr;
DeleteContext originalDelete=nullptr;
DrawableSize drawableSize=nullptr;
using RenderAll=void (*)(void*,float,float,float,uint32_t);
using RenderViewport=void (*)(void*,void*,float,uint32_t);
RenderAll originalRenderAll=nullptr;
RenderViewport originalRenderViewport=nullptr;
bvr::CameraAccess cameraAccess{};
void log(const char* format,...) {
    va_list args;va_start(args,format);
    {va_list crumb;va_copy(crumb,args);bvr::crash::breadcrumb(format,crumb);va_end(crumb);}
    if(asyncLog.active()&&asyncLog.append(format,args)) {va_end(args);return;}
    AcquireSRWLockExclusive(&logLock);
    if(asyncOwnsFile) asyncLog.append(format,args);
    else if(logFile && logLines<50000) {
        std::fprintf(logFile,"[%llu t%lu] ",static_cast<unsigned long long>(GetTickCount64()),GetCurrentThreadId());
        std::vfprintf(logFile,format,args);std::fputc('\n',logFile);std::fflush(logFile);++logLines;
    }
    ReleaseSRWLockExclusive(&logLock);
    va_end(args);
}
using WantLogicUpdate = unsigned char (*)(void*, int);
WantLogicUpdate originalWantLogicUpdate = nullptr;
using LogicClock = int64_t (*)();
LogicClock logicClock = nullptr;
unsigned char wantLogicUpdate(void* timer, int minimumSteps) {
    static int64_t iterationStart = -1;
    if (minimumSteps <= 1 || !timer) {
        iterationStart = -1;
        return originalWantLogicUpdate(timer, minimumSteps);
    }
    // The engine loop and viewport presentation run on the same thread.
    // HPL supplies a desktop-derived minimum in addition to the actual clock.
    // In 120 Hz stereo, keep the native clock, timestep and backlog limit
    // authoritative on every iteration, including native catch-up steps.
    const bool vr = stereoReady && !stopRequested.load(std::memory_order_acquire) &&
        !presentationSuspended.load(std::memory_order_acquire) &&
        (xrReady || (backgroundStereoEnabled && cadencePacer.active()));
    const auto* state = vr ? bvr::scriptLifecycle() : nullptr;
    if (state && bvr_world_ready(state) && !state->pause &&
        bvr_scene_allows_stereo(state) && !bvr_inventory_blocks_stereo(state)) {
        int hz = 0;
        std::memcpy(&hz, static_cast<const char*>(timer) + 0x28, sizeof(hz));
        const int selected = hz == 120 ? 1 : minimumSteps;
        if (hz == 120) {
            // Snapshot the amount of due work before any physics in this
            // iteration. A slow step cannot repeatedly add more work to the
            // same render. The native timer retains and repays elapsed time.
            int completed = 0;
            int64_t nextUpdate = 0;
            std::memcpy(&completed, static_cast<const char*>(timer) + 0x3c, sizeof(completed));
            std::memcpy(&nextUpdate, timer, sizeof(nextUpdate));
            if (!completed) iterationStart = logicClock();
            else if (iterationStart >= 0 && nextUpdate >= iterationStart) return 0;
        } else iterationStart = -1;
        if (bvr::perfEnabled()) {
            static int reportedHz = 0, reportedMinimum = 0;
            if (hz != reportedHz || minimumSteps != reportedMinimum) {
                reportedHz = hz;
                reportedMinimum = minimumSteps;
                log("VR logic cadence: physicsHz=%d desktopMinimum=%d effectiveMinimum=%d",hz,minimumSteps,selected);
            }
        }
        minimumSteps = selected;
    } else iterationStart = -1;
    return originalWantLogicUpdate(timer, minimumSteps);
}
void gameCleanup(void* game) {
#if defined(BUNKER_VR_PRIVATE_RENDER_PROFILE)
    bvr::render828::report(log);
#endif
    bvr::reportNativeAudio();
    bvr::atlas797::report(log);
#if defined(BUNKER_VR_PRIVATE_STREAM_PROFILE)
    bvr::stream820::report(log);
#endif
    bvr::textureStorage::report();
    bvr::crash::stop();
    log("Native game cleanup entered; draining asynchronous log before module/config teardown");
    AcquireSRWLockExclusive(&logLock);
    if(asyncOwnsFile&&asyncLog.stop())asyncOwnsFile=false;
    // A timed-out writer retains exclusive ownership; never race it with
    // synchronous writes or wait from DllMain. Native cleanup always proceeds.
    ReleaseSRWLockExclusive(&logLock);
    originalGameCleanup(game);
    log("Native game cleanup returned");
}
// SOMA H57.50a (R36) parity: while OpenXR is active, xrWaitFrame is the pacing
// authority, so the desktop swap interval is 0. Restored when VR presentation
// stops. Unlike SOMA it is re-checked every 2 s: Bunker's graphics menu and
// quality presets can re-apply Vsync mid-session (MenuHandler 8621-8670).
struct DesktopSwapPacing {
    using Set=BOOL(WINAPI*)(int);using Get=int(WINAPI*)();
    Set set=nullptr;Get get=nullptr;HGLRC context=nullptr;
    int saved=1;bool savedValid=false,disabled=false,resolved=false;uint64_t lastCheck=0;
    void update(bool xrActive){
        const HGLRC current=wglGetCurrentContext();
        if(!current)return;
        if(current!=context){*this=DesktopSwapPacing{};context=current;} // context-specific proc addresses
        if(!resolved){
            resolved=true;
            set=reinterpret_cast<Set>(reinterpret_cast<void*>(wglGetProcAddress("wglSwapIntervalEXT")));
            get=reinterpret_cast<Get>(reinterpret_cast<void*>(wglGetProcAddress("wglGetSwapIntervalEXT")));
            if(!set)log("Desktop swap pacing: wglSwapIntervalEXT unavailable");
        }
        if(!set)return;
        const auto now=GetTickCount64();
        if(xrActive){
            if(disabled&&now-lastCheck<2000)return;
            lastCheck=now;
            const int value=get?get():(disabled?0:1);
            if(disabled&&value==0)return;
            if(!savedValid||value!=0){saved=value>0?value:1;savedValid=true;}
            if(set(0)){if(!disabled)log("Desktop swap pacing: wglSwapIntervalEXT %d -> 0 while OpenXR is active; xrWaitFrame is the pacing authority",saved);disabled=true;}
        }else if(disabled){
            if(set(savedValid?saved:1)){disabled=false;log("Desktop swap pacing: restored interval %d",savedValid?saved:1);}
        }
    }
} desktopSwapPacing;
void beginGraphicsFrame(bool waitForPrediction=false) {
    const auto before=GetTickCount64();
    bvr::flushSaveSchemaProbe();
    bvr::flushScriptTypeIdRepairs();
    if(stopRequested.load(std::memory_order_acquire)&&!bridgeStopped) {
        // Hide borrowed live meshes on their owning thread before the bridge
        // stops accepting calls. A remote stop request must never dereference
        // engine objects or prevent this final visibility cleanup.
        bvr::hideNativeHands();
        bvr::finishScriptFrame(false);
        bvr::suspendNativePhysicalHands();
        bvr::flushNativeGrabCleanup();
        // Failed native flag restoration retains its owner for a later
        // engine-thread retry. Stopping the bridge first would strand it.
        if(bvr::nativePhysicsCleanupComplete()) {
            bvr::stopScriptBridge();bridgeStopped=true;
            log("VR bridge stopped after native ownership cleanup");
        }
    }
    const bool suspended=presentationSuspended.load(std::memory_order_acquire);
    if(suspended!=presentationWasSuspended) {
        if(suspended) {
            bvr::recordScriptSessionLossGuns();   // R88l: a held gun is holstered at its release, not dropped
            bvr::suspendNativePhysicalHands();
            bvr::stepNativeTextureBudget(false);
            if(xrReady){xr.shutdown();xrReady=false;frameStarted=false;}
            bvr::finishScriptFrame(false);
        } else nextAttempt=0;
        presentationWasSuspended=suspended;
        log("VR presentation %s on graphics thread; script lifecycle retained",suspended?"suspended":"resumed");
    }
    if(suspended){desktopSwapPacing.update(false);bvr::sampleScriptMenuInput(nullptr);bvr::stepNativeTextureBudget(false);return;}
    if((!backgroundTest||backgroundOpenXR) && !stopRequested.load(std::memory_order_acquire) && wglGetCurrentContext()) {
        if(!xrReady && GetTickCount64()>=nextAttempt) {
            xrReady=xr.initialize(loaderPath,log);nextAttempt=GetTickCount64()+10000;
        }
        if(xrReady && !frameStarted) {
            {bvr::PerfScope perfWait(bvr::Perf::Wait);const bool sampling=bvr::perfSamplerEnabled();
                if(sampling)bvr::sampler::waiting.fetch_add(1,std::memory_order_acq_rel);
                frameStarted=xr.beginFrame(waitForPrediction);   // xrWaitFrame pacing
                if(sampling)bvr::sampler::waiting.fetch_sub(1,std::memory_order_acq_rel);}
            stereoCopied=false;stereoEpoch=stereoInputGeneration=0;
            if(!frameStarted)bvr::finishScriptFrame(false);
        }
    }
    desktopSwapPacing.update(!stopRequested.load(std::memory_order_acquire)&&xrReady);
    // The lease follows the VR session, not each frame's shouldRender: that flag
    // drops for single frames and toggled the streaming threshold every frame
    // (1134 headset log: 819 changes in 22 min). Suspend, stop, loss and
    // teardown still release it explicitly above and below.
    bvr::stepNativeTextureBudget(!stopRequested.load(std::memory_order_acquire)&&xrReady);
    bvr::sampleScriptMenuInput(!stopRequested.load(std::memory_order_acquire)&&xrReady&&frameStarted?&xr:nullptr);
    bvr::flushScriptHaptics(xrReady?&xr:nullptr);
    beginMilliseconds+=GetTickCount64()-before;
}
// R37 U0 (TEST HARNESS ONLY): a paced render waits for its slot on the
// N x 60 Hz grid, as xrWaitFrame paces a headset, and its synthetic controller is
// evaluated at the slot plus one slot (its predicted display time). The engine
// loop (FUN_1403a3c20) renders once per loop iteration only when LimitFPS
// (cEngine+0x88) is off; with it on, a render follows only an update, so the
// runner turns it off for cadence sets (--uncapped-frames). Test-only spin, as
// the native LimitFPS wait spins.
void paceCadenceRender() {
    if(!cadenceRenders||!cadencePacer.active())return;
    const double slot=cadencePacer.next(bvr::privateCadenceClock(),cadenceRunWhenLate);
    {
        bvr::PerfScope wait(bvr::Perf::RunnerWait);
        const bool sampling=bvr::perfSamplerEnabled();
        if(sampling)bvr::sampler::waiting.fetch_add(1,std::memory_order_acq_rel);
        while(bvr::privateCadenceClock()<slot)SwitchToThread();
        if(sampling)bvr::sampler::waiting.fetch_sub(1,std::memory_order_acq_rel);
    }
    bvr::beginPrivateCadenceRender(slot+cadencePacer.period());
}
void renderPrivateScene(void* scene,float delta,float scaleX,float scaleY,uint32_t mask) {
    int ticket=-1;
    if(bvr::perfEnabled() && GetTickCount64()<=bvr::perfState().shellCaptureUntil.load(std::memory_order_relaxed))
        ticket=shellSceneTiming.begin(true,0,0,0,0,0,log,"Shell scene",bvr::perfState().frames+1);
    originalRenderAll(scene,delta,scaleX,scaleY,mask);
    shellSceneTiming.end(ticket);
}
void renderAll(void* scene,float delta,float scaleX,float scaleY,uint32_t mask) {
    struct GunDisplayScope {
        bool active=bvr::beginScriptGunDisplayFrame();
        ~GunDisplayScope(){if(active)bvr::endScriptGunDisplayFrame();}
    } gunDisplayScope;
    if(!backgroundStereoHands)bvr::hideNativeHands();
    const auto lifecycle=bvr::scriptLifecycle();
    if(backgroundStereoEnabled) {
        if(lifecycle&&bvr_world_ready(lifecycle)&&!backgroundWorldSince)backgroundWorldSince=GetTickCount64();
        unsigned imagePairs=1;
        if(const unsigned label=bvr::consumeStereoImageRequest(imagePairs))backgroundStereo.request(L"request"+std::to_wstring(label),imagePairs);
        // R37 debug pass 1: continuous synthetic eyes render from the synthetic source head.
        if(backgroundStereo.continuous){bvr::Vec3 p{};bvr::Quat q{0,0,0,1};backgroundStereo.headSet=bvr::privateSyntheticHeadPose(&p,&q);
            if(backgroundStereo.headSet){backgroundStereo.headPosition=p;backgroundStereo.headRotation=q;}}
        const bool desired=backgroundStereo.wanted()&&lifecycle&&bvr_world_ready(lifecycle)&&
            backgroundWorldSince&&GetTickCount64()-backgroundWorldSince>=35000&&
            !lifecycle->pause&&bvr_scene_allows_stereo(lifecycle)&&!bvr_inventory_blocks_stereo(lifecycle)&&!stopRequested.load();
        auto graphics=*reinterpret_cast<unsigned char**>(static_cast<unsigned char*>(scene)+0x30);
        auto low=graphics?*reinterpret_cast<unsigned char**>(graphics+0x30):nullptr;
        if(desired&&low&&!backgroundRenderSize[0])std::memcpy(backgroundRenderSize,low+0x738,sizeof(backgroundRenderSize));
        const bool checkRestoration=backgroundStereo.needsRestoration()&&low&&backgroundRenderSize[0]>0;
        // Continuous private eyes also need a genuine release of the native
        // render buffers to prove restoration. Preserve their tracking origin
        // across this one startup frame, then resume the cadence test.
        const bool keepOrigin=(checkRestoration&&desired)||bvr::retainMenuTrackingOrigin(lifecycle,stopRequested.load());
        stereoReady=stereo.prepare(scene,backgroundStereo.frame(),desired&&!checkRestoration,keepOrigin);
        if(checkRestoration)backgroundStereo.restoredGraphics(
            std::memcmp(backgroundRenderSize,low+0x738,sizeof(backgroundRenderSize))==0);
        // R37 U0: in cadence mode this render's input sample (and the hands it
        // poses) is taken now, before the world/eye render, not at the swap after it.
        if(cadenceRenders){
            paceCadenceRender();
            if(bvr::privatePhysicalRoundSourcePresentation()){
                beginGraphicsFrame(false);
                if(!backgroundStereoHands)bvr::hideNativeHands();
            }
            bvr::endPrivateCadenceRender();
        }
        ++sceneFrame;
        renderPrivateScene(scene,delta,scaleX,scaleY,mask);
        return;
    }
    // This isolated synthetic-input session owns the actual presenter through
    // the native owner loop. It has no XR eye frame: ordinary flat fallback
    // would retire its bodies before they can warm. Retain only this explicit
    // private session, preserving every native/stop/suspension guard. Input
    // freshness still gates sampling/interaction, not presentation ownership.
    if(backgroundTest&&!backgroundOpenXR&&!stopRequested.load(std::memory_order_acquire)&&
       !presentationSuspended.load(std::memory_order_acquire)&&bvr::privatePhysicalRoundSourcePresentation()) {
        paceCadenceRender();   // R37 U0: no-op unless the cadence mode was requested
        beginGraphicsFrame(false);bvr::endPrivateCadenceRender();++sceneFrame;
        renderPrivateScene(scene,delta,scaleX,scaleY,mask);return;
    }
    bool desired=stereoDiagnostic&&xrReady&&!presentationSuspended.load(std::memory_order_acquire)&&
        !stopRequested.load(std::memory_order_acquire)&&lifecycle&&bvr_world_ready(lifecycle)&&
        !lifecycle->pause&&bvr_scene_allows_stereo(lifecycle)&&!bvr_inventory_blocks_stereo(lifecycle);
    // R88u (user on 1906: the held revolver dropped at a save; holstered items left floating copies; a held grip froze
    // the hands until released; headset log 11320: every save-lamp save logged "release ... caller=1716" for both
    // hands): a gameplay frame that leaves stereo in the same world (save-lamp fade, pause menu, item box/journal, a
    // flat cutscene frame) keeps the hands of the current holds and mechanism grips (hold freeze, hidden, undriven)
    // and retires the others as before. Not when stopping, suspended by the launcher or with no world (departs).
    if(!desired){
        const bool keep=!stopRequested.load(std::memory_order_acquire)&&!presentationSuspended.load(std::memory_order_acquire)&&
            lifecycle&&bvr_world_ready(lifecycle)&&bvr::beginSuspensionHoldFreeze();
        if(keep)bvr::suspendNativePhysicalHandsForInputGap();else bvr::suspendNativePhysicalHands();
    }
    // The previous frame ended at SDL swap. Resize all engine graphics owners
    // here, before acquiring the next frame, never just the low-level buffers.
    if(!frameStarted)stereoReady=stereo.prepare(scene,xr,desired,
        bvr::retainMenuTrackingOrigin(lifecycle,stopRequested.load(std::memory_order_acquire)));
    ++sceneFrame;
    // Wait/locate before scene rendering. Loading-screen swaps, which do not
    // traverse the scene, still begin their frame in swap().
    beginGraphicsFrame(stereoReady);
    // R88i P1 #9 ("Freeze holds"): a frame not begun or not rendered (unfocused throttling, headset off) keeps
    // the hands of holds a headset input loss kept; otherwise identical to suspendNativePhysicalHands.
    if(!frameStarted||!xr.shouldRender())bvr::suspendNativePhysicalHandsForInputGap();
    const auto before=GetTickCount64();
    originalRenderAll(scene,delta,scaleX,scaleY,mask);
    renderMilliseconds+=GetTickCount64()-before;
}
void renderViewport(void* scene,void* viewport,float delta,uint32_t mask) {
    const auto* traceLife143=bvr::privateInputTiming143()?bvr::scriptLifecycle():nullptr;
    bvr::InputIntervalScope143 traceRender143(traceLife143?traceLife143->epoch:0,bvr::InputInterval143::RenderViewport,mask);
    auto bytes=static_cast<unsigned char*>(viewport);
    void* camera=*reinterpret_cast<void**>(bytes+0x18);
    struct PrivateHandRenderScope {
        bool active=false;
        ~PrivateHandRenderScope(){if(active)bvr::endNativeGunIndexRenderHand();}
    } privateHandRender{camera&&camera==bvr::scriptPlayerCamera()&&(mask&1u)&&bvr::beginNativeGunIndexRenderHand()};
    bvr::Matrix previewCamera;
    static unsigned previewCameraSamples=0;
    if(backgroundTest&&camera&&previewCameraSamples<8&&bvr::scriptWeaponPreviewCamera(previewCamera)) {
        auto view=static_cast<const bvr::Matrix*>(cameraAccess.view(camera));
        if(view&&bvr::rigidMatrix(*view)) {
            const auto actual=bvr::inverseRigid(*view);
            float error=0;for(unsigned i=0;i<16;++i)error=std::fmax(error,std::fabs(actual.m[i]-previewCamera.m[i]));
            log("Weapon preview render camera: player=%d mask=%u error=%g expected=(%g,%g,%g) actual=(%g,%g,%g)",
                camera==bvr::scriptPlayerCamera(),mask,error,previewCamera.m[3],previewCamera.m[7],previewCamera.m[11],actual.m[3],actual.m[7],actual.m[11]);
            ++previewCameraSamples;
        }
    }
    if(camera&&camera==bvr::scriptPlayerCamera())bvr::guiPrepareViewport(viewport);
    static unsigned observations=0;
    if(camera && camera==bvr::scriptPlayerCamera() && observations<6) {
        auto cam=static_cast<unsigned char*>(camera);
        float nearClip=*reinterpret_cast<float*>(cam+0x34),farClip=*reinterpret_cast<float*>(cam+0x30);
        log("Player viewport observed: viewport=%p camera=%p world=%p target=%p near=%g far=%g clipMode=%d rotationMode=%d fov=%g aspect=%g mask=%u dt=%g",viewport,camera,*reinterpret_cast<void**>(bytes+0x20),*reinterpret_cast<void**>(bytes+0x90),nearClip,farClip,*reinterpret_cast<int*>(cam+0x44),*reinterpret_cast<int*>(cam+0x70),*reinterpret_cast<float*>(cam+0x28),*reinterpret_cast<float*>(cam+0x2c),mask,delta);
        ++observations;
        bvr::CameraLease lease;
        if(lease.acquire(camera,cameraAccess)) {
            const auto savedView=lease.originalView();
            const float fov=*reinterpret_cast<float*>(cam+0x28),aspect=*reinterpret_cast<float*>(cam+0x2c);
            bool applied=lease.apply(bvr::inverseRigid(savedView),fov,aspect);
            lease.restore();
            log("Native camera lease identity probe: applied=%d restoredView=%d",applied,
                std::memcmp(cam+0x78,&savedView,sizeof(savedView))==0);
        } else log("Native camera lease identity probe: unavailable");
    }
    const auto lifecycle=bvr::scriptLifecycle();
    if(backgroundStereoEnabled&&stereoReady&&camera&&camera==bvr::scriptPlayerCamera()&&
       (mask&1)&&lifecycle&&bvr_world_ready(lifecycle)) {
        cameraAccess.view(camera);cameraAccess.projection(camera);
        auto cam=static_cast<unsigned char*>(camera);
        unsigned char pose[12],lens[8],view[64];
        std::memcpy(pose,cam+0x10,sizeof(pose));std::memcpy(lens,cam+0x28,sizeof(lens));std::memcpy(view,cam+0x78,sizeof(view));
        backgroundStereo.begin(lifecycle->step,sceneFrame);bool copied=false;
        const bool rendered=stereo.render(scene,viewport,delta,mask,camera,*lifecycle,backgroundStereo.frame(),sceneFrame,originalRenderViewport,copied);
        backgroundStereo.finish(rendered,copied,std::memcmp(pose,cam+0x10,sizeof(pose))==0&&
            std::memcmp(lens,cam+0x28,sizeof(lens))==0&&std::memcmp(view,cam+0x78,sizeof(view))==0);
        if(rendered)return;
    }
    if(stereoReady&&frameStarted&&lifecycle&&bvr_world_ready(lifecycle)&&!lifecycle->pause&&
       bvr_scene_allows_stereo(lifecycle)&&!bvr_inventory_blocks_stereo(lifecycle)) {
        bool copied=false;
        const auto epoch=lifecycle->epoch,input=xr.inputGeneration();
        bvr::StereoFrame frame=bvr::StereoFrame::capture(xr);
        frame.privateLeftFirst=backgroundOpenXR&&backgroundXRLeftFirst;
        struct Capture {bvr::XrRuntime* runtime;unsigned attempt;bool eyes[2]{};};
        Capture observation{&xr,backgroundXRCaptureAttempts,{}};
        // Bounded private startup observations include the early fade and two
        // later gameplay samples. One early black image cannot certify output.
        const bool capture=backgroundOpenXR&&backgroundXRCaptureAttempts<3&&
            backgroundXRRendered>=30+600*backgroundXRCaptureAttempts;
        frame.privateObserveView=capture;
        if(capture) {
            ++backgroundXRCaptureAttempts;
            frame.transport=&observation;
            frame.copy=[](void* value,unsigned eye,GLuint source,int width,int height) {
                auto& state=*static_cast<Capture*>(value);
                const bool sent=state.runtime->copyEye(eye,source,width,height);
                if(eye<2)state.eyes[eye]=backgroundStereo.captureEye(state.attempt,eye,source,width,height);
                return sent;
            };
        }
        const bool rendered=stereo.render(scene,viewport,delta,mask,bvr::scriptPlayerCamera(),*lifecycle,frame,sceneFrame,originalRenderViewport,copied);
        if(backgroundOpenXR&&rendered&&copied)++backgroundXRRendered;
        if(capture) {
            backgroundXRCaptured=backgroundXRCaptured||(rendered&&copied&&observation.eyes[0]&&observation.eyes[1]);
            log("Background OpenXR capture: attempt=%u complete=%d eyes=%d/%d",observation.attempt,backgroundXRCaptured,observation.eyes[0],observation.eyes[1]);
        }
        if(rendered) {
            stereoCopied=copied;
            stereoEpoch=copied?epoch:0;stereoInputGeneration=copied?input:0;
            return;
        }
    }
    // Resource inspection only: render from the exact camera used to place the
    // disposable meshes. Native body-camera updates run after the map fixture.
    // Borrow and restore the player camera; never affect auxiliary viewports.
    if(backgroundTest&&camera&&camera==bvr::scriptPlayerCamera()&&
       bvr::scriptWeaponPreviewCamera(previewCamera)) {
        bvr::CameraLease lease;
        if(lease.acquire(camera,cameraAccess)) {
            const auto saved=lease.originalView();
            auto cam=static_cast<unsigned char*>(camera);
            if(lease.apply(previewCamera,*reinterpret_cast<float*>(cam+0x28),
                           *reinterpret_cast<float*>(cam+0x2c))) {
                originalRenderViewport(scene,viewport,delta,mask);
                lease.restore();
                const bool restored=std::memcmp(cam+0x78,&saved,sizeof(saved))==0;
                bvr::observeScriptGunTriggerCameraLease(restored);
                static unsigned leaseLogs=0;
                if(leaseLogs++<8||!restored)log("Weapon preview camera lease: restored=%d",restored);
                return;
            }
        }
    }
    originalRenderViewport(scene,viewport,delta,mask);
}
void swap(void* window) {
    bvr::crash::beat();
    bvr::observeScriptGunTriggerRender();
    ++nativeFrames;
    ULONGLONG copyMilliseconds=0,endMilliseconds=0;
    beginGraphicsFrame();
    if(backgroundTest&&bvr::consumeScriptMenuImage()) {
        int width=0,height=0;drawableSize(window,&width,&height);
        log("Background menu image: passed=%d",backgroundStereo.captureMenu(width,height));
    }
    if(backgroundTest) {
        const int shellStage=bvr::consumeShellLoadingImage();
        if(shellStage>=0){
            int width=0,height=0;drawableSize(window,&width,&height);
            log("Background shell loading image: stage=%d saved=%d",shellStage,
                backgroundStereo.captureMenu(width,height,L"shotgun-loading-"+std::to_wstring(shellStage)));
        }
        const int trigger=bvr::consumeScriptGunTriggerImage();
        if(trigger>=0) {
            int width=0,height=0;drawableSize(window,&width,&height);
            log("Background gun trigger image: state=%d passed=%d",trigger,
                backgroundStereo.captureMenu(width,height,L"gun-trigger-"+std::to_wstring(trigger)));
        }
        const int fuel=bvr::consumeScriptFuelImage();
        if(fuel>=0) {
            int width=0,height=0;drawableSize(window,&width,&height);
            log("Background fuel image: kind=%d passed=%d",fuel,
                backgroundStereo.captureMenu(width,height,L"fuel-"+std::to_wstring(fuel)));
        }
    }
    if(!stopRequested.load(std::memory_order_acquire)) {
        if(xrReady) {
            if(frameStarted) {
                int width=0,height=0;drawableSize(window,&width,&height);
                auto before=GetTickCount64();
                bool copied=stereoCopied||xr.copyPanel(0,width,height);
                copyMilliseconds=GetTickCount64()-before;before=GetTickCount64();
                const auto* lifecycle=bvr::scriptLifecycle();
                const bool currentStereo=stereoCopied&&lifecycle&&stereoEpoch==lifecycle->epoch&&
                    stereoInputGeneration==xr.inputGeneration();
                const bool tracked=xr.shouldRender()&&xr.viewsValid()&&xr.headValid()&&xr.focused();
                bool submitted=xr.endFrame(currentStereo);
                bvr::finishNativeAudioFrame(currentStereo&&tracked&&submitted,
                    stereoEpoch,stereoInputGeneration);
                endMilliseconds=GetTickCount64()-before;
                // Own resolved eye textures survive xrEndFrame; no released
                // swapchain image is read. Failed/stale pairs never mirror.
                if(currentStereo&&submitted&&bvr::scriptDesktopMirrorEnabled())stereo.presentDesktop(width,height);
                if(backgroundOpenXR&&currentStereo&&tracked&&submitted) {
                    ++backgroundXRSubmitted;
                    if(backgroundXRSubmitted==1||(backgroundXRCaptured&&backgroundXRSubmitted%120==0))
                        log("Background OpenXR submitted: pairs=%u capture=%d",backgroundXRSubmitted,backgroundXRCaptured);
                }
                frameStarted=false;
                // Contact dispatch is opt-in until the full gameplay port and
                // headset validation are complete. Authority follows a whole
                // submitted pair from this map/input generation, never a panel
                // frame, failed eye copy or a pre-transition receipt.
                bvr::finishScriptFrame(grabDiagnostic&&currentStereo&&tracked&&submitted);
                if(!currentStereo||!tracked||!submitted)bvr::suspendNativePhysicalHandsForInputGap();   // R88i P1 #9
                if((frames++%300)==0) log("Presentation frame %llu: stereo=%d nativeFrames=%llu drawable=%dx%d copied=%d submitted=%d focus=%d",static_cast<unsigned long long>(frames),stereoCopied,static_cast<unsigned long long>(nativeFrames),width,height,copied,submitted,xr.focused());
                stereoCopied=false;stereoEpoch=stereoInputGeneration=0;
            }
            // R88l: a lost session records each physically held gun for the pause route (holstered at its release,
            // restored after the return) and retires the hands now, before the next script update can see the old
            // hold (stickyOwnerKey would end that record); the next render would retire them anyway (no stereo).
            if(xr.lost()) {bvr::recordScriptSessionLossGuns();bvr::suspendNativePhysicalHands();bvr::stepNativeTextureBudget(false);xr.shutdown();xrReady=false;frameStarted=false;nextAttempt=GetTickCount64()+10000;}
        }
    } else if(xrReady) {bvr::stepNativeTextureBudget(false);xr.shutdown();xrReady=false;frameStarted=false;log("VR stopped on graphics thread");}
    // BUNKER_VR_PERF_PROFILE only (perf_profile.h; =2 adds cpu_sampler.h).
    if(const auto closed=bvr::perfFrame(log);closed.closed&&bvr::perfSamplerEnabled()){
        bvr::sampler::start(log);bvr::sampler::endFrame(closed.frame,closed.busyUs);
    }
    const auto beforeSwap=GetTickCount64();
    {const auto* traceLife143=bvr::privateInputTiming143()?bvr::scriptLifecycle():nullptr;
        bvr::InputIntervalScope143 traceSwap143(traceLife143?traceLife143->epoch:0,bvr::InputInterval143::DesktopSwap);
        bvr::PerfScope perfWait(bvr::Perf::Wait);const bool sampling=bvr::perfSamplerEnabled();
        if(sampling)bvr::sampler::waiting.fetch_add(1,std::memory_order_acq_rel);
        originalSwap(window);
        if(sampling)bvr::sampler::waiting.fetch_sub(1,std::memory_order_acq_rel);}
    if(nativeFrames<12 || nativeFrames%300==0) log("Frame timing ms: begin=%llu scene=%llu copy=%llu end=%llu swap=%llu",beginMilliseconds,renderMilliseconds,copyMilliseconds,endMilliseconds,GetTickCount64()-beforeSwap);
    beginMilliseconds=0;renderMilliseconds=0;
}
void deleteContext(void* context) {
    if(reinterpret_cast<HGLRC>(context)==wglGetCurrentContext()){shellSceneTiming.shutdown();bvr::foveation::shutdown();}
    if(reinterpret_cast<HGLRC>(context)==wglGetCurrentContext())stereo.shutdown();
    if(xrReady && reinterpret_cast<HGLRC>(context)==wglGetCurrentContext()) {bvr::stepNativeTextureBudget(false);xr.shutdown();xrReady=false;frameStarted=false;log("GL context destroyed; XR released first");}
    originalDelete(context);
}
#if defined(BUNKER_VR_EPIC)
bool prepareBackgroundCloudGuards(uintptr_t) {
    if(backgroundTest || isolatedProfile)log("Isolated Epic profile: retail executable has no Steam Cloud operations");
    return true;
}
#else
void testSkipCloudLoad(void*) {log("Background test blocked cloud profile download");}
void testSkipCloudCleanup(void*) {log("Background test blocked cloud settings upload and pruning");}
void testSkipCloudSave(void*,void*,void*) {log("Background test blocked cloud save upload");}
void testSkipCloudRemove(void*,void*) {log("Background test blocked cloud save deletion");}
bool prepareBackgroundCloudGuards(uintptr_t base) {
    if(!backgroundTest&&!isolatedProfile)return true;
    struct Guard { uintptr_t rva; void* replacement; };
    const Guard guards[]{
        {0xe8c20,reinterpret_cast<void*>(testSkipCloudLoad)},
        {0xf5270,reinterpret_cast<void*>(testSkipCloudCleanup)},
        {0x2a5580,reinterpret_cast<void*>(testSkipCloudSave)},
        {0x28d490,reinterpret_cast<void*>(testSkipCloudRemove)}};
    // These four functions are void, cloud-only operations, independently
    // decompiled and fingerprinted. Normal gameplay never installs these hooks.
    for(const auto& guard:guards) {
        void* address=reinterpret_cast<void*>(base+guard.rva);
        if(MH_CreateHook(address,guard.replacement,nullptr)!=MH_OK||MH_QueueEnableHook(address)!=MH_OK)return false;
    }
    return true;
}
#endif
bool verifyTarget() {
    if(bvr::sha256File(bvr::modulePath(nullptr))!=bvr::targetSha256) {log("Executable hash mismatch; no hooks installed");return false;}
    auto base=reinterpret_cast<const unsigned char*>(GetModuleHandleW(nullptr));
    for(const auto& fingerprint:bvr::fingerprints) {
        if(std::memcmp(base+fingerprint.rva,fingerprint.bytes,fingerprint.count)!=0) {log("Mapped code mismatch: %s",fingerprint.name);return false;}
    }
    cameraAccess={reinterpret_cast<bvr::CameraAccess::Getter>(const_cast<unsigned char*>(base)+bvr::renderRva::cameraView),
        reinterpret_cast<bvr::CameraAccess::Getter>(const_cast<unsigned char*>(base)+bvr::renderRva::cameraProjection),
        reinterpret_cast<bvr::CameraAccess::Getter>(const_cast<unsigned char*>(base)+bvr::renderRva::cameraFrustum),
        reinterpret_cast<bvr::CameraAccess::Getter>(const_cast<unsigned char*>(base)+bvr::renderRva::cameraExtendedFrustum)};
    stereo.configure(cameraAccess,reinterpret_cast<bvr::StereoRenderer::Resize>(const_cast<unsigned char*>(base)+bvr::renderRva::resize),
        const_cast<unsigned char*>(base)+bvr::renderRva::deferredVtable,reinterpret_cast<float*>(const_cast<unsigned char*>(base)+bvr::renderRva::ambientClock),base+bvr::renderRva::ambientEnabled,log);
    return true;
}
}
extern "C" __declspec(dllexport) DWORD WINAPI BvrStart(void*) {
    // A prior failed/unfinished startup is not an active runtime. Hooks may
    // have been partly prepared, so retries require a fresh game process.
    if(started.exchange(true)) return startupSucceeded.load(std::memory_order_acquire)?1:0;
    std::wstring directory=bvr::parentPath(bvr::modulePath(self));
    // R88l (installer audit: a protected install, e.g. under Program Files, cannot create or write
    // BunkerVR\logs, and BvrStart failed). Candidates in order: BUNKER_VR_LOG_DIR (set by the launcher when it
    // chose a log folder), the module's logs folder (unchanged default), %LOCALAPPDATA%\BunkerVR\logs. The first
    // folder in which the run log opens is used for every log of this run (run log, rotations, crash trace).
    std::wstring logDirectory;
    {
        std::vector<std::wstring> candidates;
        std::vector<wchar_t> value(32768);
        DWORD n=GetEnvironmentVariableW(L"BUNKER_VR_LOG_DIR",value.data(),32768);
        if(n&&n<32768)candidates.emplace_back(value.data(),n);
        candidates.push_back(directory+L"\\logs");
        n=GetEnvironmentVariableW(L"LOCALAPPDATA",value.data(),32768);
        if(n&&n<32768){const std::wstring base(value.data(),n);CreateDirectoryW((base+L"\\BunkerVR").c_str(),nullptr);candidates.push_back(base+L"\\BunkerVR\\logs");}
        for(const auto& candidate:candidates){
            if(candidate.empty())continue;
            std::wstring folder=candidate;
            while(folder.size()>3&&(folder.back()==L'\\'||folder.back()==L'/'))folder.pop_back();
            if(!CreateDirectoryW(folder.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)continue;
            logFile=bvr::openRunLog(folder,GetCurrentProcessId());
            if(logFile){logDirectory=folder;break;}
        }
    }
    if(!logFile) return 0;
    log("Bunker VR development runtime starting; presentation and interaction modes follow below");
    log("Runtime log folder: %ls%s",logDirectory.c_str(),logDirectory==directory+L"\\logs"?"":" (fallback: the module's logs folder was not writable or BUNKER_VR_LOG_DIR was set)");   // R88l
    if(!verifyTarget()) return 0;
    bvr::crash::install(logDirectory,"Bunker VR development runtime");
    log("Crash/hang trace: logs\\bunker-vr-%lu-crash.log (SOMA H5755AP exception trace + main-thread stall watchdog)",GetCurrentProcessId());
    wchar_t diagnostic[8]{};
    backgroundTest=GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",diagnostic,8)==1&&diagnostic[0]==L'1';
    isolatedProfile=GetEnvironmentVariableW(L"BUNKER_VR_ISOLATED_PROFILE",diagnostic,8)==1&&diagnostic[0]==L'1';
    if(isolatedProfile) {
        if(backgroundTest||!bvr::isolatedTestConfiguration(bvr::parentPath(bvr::modulePath(nullptr)))) {
            log("Isolated normal launch rejected: incompatible test mode or profile");return 0;
        }
        log("Isolated normal launch: cloud isolation only; production presentation, tracking and logging");
    }
    backgroundOpenXR=backgroundTest&&GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_OPENXR",diagnostic,8)==1&&diagnostic[0]==L'1';
    backgroundXRLeftFirst=backgroundOpenXR&&GetEnvironmentVariableW(L"BUNKER_VR_PRIVATE_LEFT_FIRST",diagnostic,8)==1&&diagnostic[0]==L'1';
    if(backgroundTest)log("Background engine test: OpenXR session creation %s",backgroundOpenXR?"explicitly enabled":"disabled");
    backgroundStereoEnabled=backgroundTest&&GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_STEREO",diagnostic,8)==1&&diagnostic[0]==L'1';
    if(backgroundOpenXR&&backgroundStereoEnabled){log("Conflicting synthetic/actual XR fixtures rejected");return 0;}
    if(backgroundTest)backgroundStereo.initialize(log,logDirectory);
    if(backgroundStereoEnabled)log("Background native stereo fixture enabled");
    // R13 #2 (x-ray hand): keep the physical hand meshes the synthetic source
    // already posed (renderNativeHands) visible in the synthetic eye pairs.
    backgroundStereoHands=backgroundStereoEnabled&&GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_STEREO_HANDS",diagnostic,8)==1&&diagnostic[0]==L'1';
    backgroundStereo.keepHands=backgroundStereoHands;
    // R37 debug pass 1: synthetic eyes on every frame (subtitle follow histories; private test only).
    {wchar_t flag[4]{};backgroundStereo.continuous=backgroundTest&&GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_STEREO_CONTINUOUS",flag,4)==1&&flag[0]==L'1';
     if(backgroundStereo.continuous)log("Background stereo continuous: synthetic eyes rendered every frame (private test)");}
    if(backgroundStereoHands)log("Background native stereo fixture: hands shown");
    // R37 U0 (test harness only): privateRenderCadence() is 0 outside an isolated
    // background synthetic-source session without OpenXR.
    cadenceRenders=backgroundTest&&!backgroundOpenXR?bvr::privateRenderCadence():0;
    if(cadenceRenders){
        const auto rates=bvr::privateCadenceRates();
        cadencePacer.configure(1.0/rates.displayHz);
        wchar_t lateMode[2]{};
        cadenceRunWhenLate=GetEnvironmentVariableW(L"BUNKER_VR_PRIVATE_PACE_OVERRUN",lateMode,2)==1 && lateMode[0]==L'1';
        if(cadenceRunWhenLate)log("Private render cadence: expired deadlines run immediately");
        if(rates.displayHz==rates.physics*cadenceRenders)
            log("Private render cadence requested: %u renders per %u Hz physics update, %u Hz operator (slot %.3f ms)",
                cadenceRenders,rates.physics,rates.operatorHz,cadencePacer.period()*1000);
        else
            log("Private display cadence requested: %u Hz display, %u Hz physics, %u Hz operator (slot %.3f ms)",
                rates.displayHz,rates.physics,rates.operatorHz,cadencePacer.period()*1000);
    }
    stereoDiagnostic=bvr::gameplayRequested()||(GetEnvironmentVariableW(L"BUNKER_VR_STEREO_DIAGNOSTIC",diagnostic,8)==1&&diagnostic[0]==L'1');
    grabDiagnostic=bvr::gameplayRequested()||(GetEnvironmentVariableW(L"BUNKER_VR_GRAB_DIAGNOSTIC",diagnostic,8)==1&&diagnostic[0]==L'1');
    if(grabDiagnostic)log("Physical grab diagnostic requested: authority requires a complete focused stereo submission and neutral controls; unsupported item families remain disabled");
    if(stereoDiagnostic)log("Stereo presentation enabled; interaction request=%u, subject to tracked/focused frame and native permissions",unsigned(grabDiagnostic));
    loaderPath=directory+L"\\openxr_loader.dll";
    HMODULE sdl=GetModuleHandleW(L"SDL2.dll");
    if(!sdl) {log("SDL2 not loaded");return 0;}
    void* swapAddress=reinterpret_cast<void*>(GetProcAddress(sdl,"SDL_GL_SwapWindow"));
    void* deleteAddress=reinterpret_cast<void*>(GetProcAddress(sdl,"SDL_GL_DeleteContext"));
    drawableSize=reinterpret_cast<DrawableSize>(reinterpret_cast<void*>(GetProcAddress(sdl,"SDL_GL_GetDrawableSize")));
    if(!swapAddress || !deleteAddress || !drawableSize || MH_Initialize()!=MH_OK) {log("Hook prerequisites unavailable");return 0;}
    auto imageBase=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    bvr::initializeNativeHands(imageBase,log);
    bvr::installPrivateCrashProbe(backgroundTest,log);
    bvr::initializeNativeTextureBudget(imageBase,log);
    if(!bvr::prepareNativeAudio(imageBase,log)){MH_Uninitialize();log("Audio hook profile rejected");return 0;}
    void* renderAddress=reinterpret_cast<void*>(imageBase+bvr::renderRva::sceneRender);
    void* viewportAddress=reinterpret_cast<void*>(imageBase+bvr::renderRva::sceneViewport);
#if defined(BUNKER_VR_PRIVATE_RENDER_PROFILE)
    if(!bvr::render828::prepare(imageBase)){MH_Uninitialize();log("Private render profile rejected");return 0;}
    if(!bvr::opaque850::prepare(imageBase,log)){MH_Uninitialize();log("Private opaque scope rejected");return 0;}
    if(!bvr::opaque850::enabled&&!bvr::foveation::prepare(imageBase,log)){MH_Uninitialize();log("Foveation native profile rejected");return 0;}
#else
    if(!bvr::foveation::prepare(imageBase,log)){MH_Uninitialize();log("Foveation native profile rejected");return 0;}
#endif
#if defined(BUNKER_VR_PRIVATE_STREAM_PROFILE)
    if(!bvr::stream820::prepare(imageBase)){MH_Uninitialize();log("Private streaming profile rejected");return 0;}
#endif
    auto* timerAddress=reinterpret_cast<void*>(imageBase+bvr::retail::logic_timer_wants_update);
    logicClock=reinterpret_cast<LogicClock>(imageBase+bvr::retail::logic_clock_microseconds);
    if(MH_CreateHook(timerAddress,reinterpret_cast<void*>(wantLogicUpdate),reinterpret_cast<void**>(&originalWantLogicUpdate))!=MH_OK ||
       MH_QueueEnableHook(timerAddress)!=MH_OK ||
       MH_CreateHook(swapAddress,reinterpret_cast<void*>(swap),reinterpret_cast<void**>(&originalSwap))!=MH_OK ||
       MH_CreateHook(deleteAddress,reinterpret_cast<void*>(deleteContext),reinterpret_cast<void**>(&originalDelete))!=MH_OK ||
       MH_CreateHook(renderAddress,reinterpret_cast<void*>(renderAll),reinterpret_cast<void**>(&originalRenderAll))!=MH_OK ||
       MH_CreateHook(viewportAddress,reinterpret_cast<void*>(renderViewport),reinterpret_cast<void**>(&originalRenderViewport))!=MH_OK ||
       MH_CreateHook(reinterpret_cast<void*>(imageBase+bvr::retail::game_cleanup_before_config_and_engine_shutdown),reinterpret_cast<void*>(gameCleanup),reinterpret_cast<void**>(&originalGameCleanup))!=MH_OK ||
       MH_QueueEnableHook(reinterpret_cast<void*>(imageBase+bvr::retail::game_cleanup_before_config_and_engine_shutdown))!=MH_OK ||
       MH_QueueEnableHook(renderAddress)!=MH_OK || MH_QueueEnableHook(viewportAddress)!=MH_OK ||
       MH_QueueEnableHook(swapAddress)!=MH_OK || MH_QueueEnableHook(deleteAddress)!=MH_OK ||
       !prepareBackgroundCloudGuards(imageBase) || !bvr::atlas797::prepare(imageBase) || !bvr::prepareScriptTypeIdRepair(imageBase,log) || !bvr::prepareSaveSchemaProbe(imageBase,log) || !bvr::prepareScriptBridge(imageBase,log) || !bvr::prepareNativeMouseFocus(imageBase,backgroundTest,log) || !bvr::prepareGuiHooks(imageBase,&stereoDiagnostic,log) || !bvr::textureStorage::prepare(imageBase,log) || !bvr::perfMeshStream::prepare(imageBase) || MH_ApplyQueued()!=MH_OK) {
        MH_DisableHook(MH_ALL_HOOKS);MH_Uninitialize();log("Hook installation failed");return 0;
    }
    HMODULE pinned=nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCWSTR>(&BvrStart),&pinned);
    const bool asyncRequested=!backgroundTest||
        (GetEnvironmentVariableW(L"BUNKER_VR_ASYNC_LOG",diagnostic,8)==1&&diagnostic[0]==L'1');
    if(asyncRequested&&pinned) {
        AcquireSRWLockExclusive(&logLock);
        const bool ready=asyncLog.start(logFile,logDirectory+L"\\bunker-vr-"+std::to_wstring(GetCurrentProcessId())+L".log");
        asyncOwnsFile=ready;
        ReleaseSRWLockExclusive(&logLock);
        log(ready?"Asynchronous logging active: bounded 2048-record queue, 4 MiB segments, three prior segments; final queued records may be lost on termination":
            "Asynchronous logger unavailable; synchronous startup logger retained");
    }
    startupSucceeded.store(true,std::memory_order_release);
    log("Executable verified; SDL graphics hooks installed");return 1;
}
extern "C" __declspec(dllexport) DWORD WINAPI BvrStop(void*) {stopRequested.store(true,std::memory_order_release);return 1;}
extern "C" __declspec(dllexport) DWORD WINAPI BvrSuspendPresentation(void* value) {
    if(stopRequested.load(std::memory_order_acquire))return 0;
    presentationSuspended.store(value!=nullptr,std::memory_order_release);return 1;
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {self=module;DisableThreadLibraryCalls(module);}
    return TRUE;
}
