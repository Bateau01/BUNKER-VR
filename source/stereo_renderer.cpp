// SPDX-License-Identifier: GPL-3.0-or-later
#include "stereo_renderer.h"
#include "gui_hooks.h"
#include "native_hands.h"
#include "script_bridge.h"
#include "native_audio.h"
#include "private_opaque_scope850.h"
#include "foveation.h"
#include "smaa_region.h"
#include <algorithm>

namespace bvr {
namespace {
uint64_t movingShotStereoEpoch=0;
FoveationTiming viewportGpu,transferGpu,smaaGpu;
bool matrix(const XrPosef& pose,Matrix& result) {
    return poseMatrix({pose.orientation.x,pose.orientation.y,pose.orientation.z,pose.orientation.w},
                      {pose.position.x,pose.position.y,pose.position.z},result);
}
}
bool privateMovingShotStereoReady(uint64_t epoch) { return epoch&&movingShotStereoEpoch==epoch; }
bool StereoRenderer::prepare(void* scene,const StereoFrame& xr,bool desired,bool retainOrigin) {
    beginNativeAudioFrame();
    mirrorReady=false;
    if(!scene||!resizeGraphics||!wglGetCurrentContext())return false;
    void* graphics=nativeRead<void*>(scene,0x30);
    void* low=graphics?nativeRead<void*>(graphics,0x30):nullptr;
    if(!low)return false;
    if(graphicsOwner&&graphicsOwner!=graphics) {
        configured=false;history.reset();origin.reset();graphicsOwner=nullptr;
    }
    if(!desired) {
        scriptSmaaReadiness(false);
        vignette.reset();
        // Run even when already unconfigured: a paused menu can proceed to
        // title/load without another configured->unconfigured transition.
        origin.suspend(retainOrigin);
        if(configured) {
            int physical[2]{nativeRead<int>(low,0x10),nativeRead<int>(low,0x14)};
            resizeGraphics(graphics,physical,originalRender);
            log("Native graphics restored: render=%dx%d",originalRender[0],originalRender[1]);
            configured=false;history.reset();
        }
        return false;
    }
    if(!xr.viewsValid())return false;
    GLint limit=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&limit);limit=std::min(limit,32768);
    EyeGeometry next[2]{};
    for(unsigned i=0;i<2;++i) {
        const auto& f=xr.view(i).fov;
        if(!eyeGeometry(f.angleLeft,f.angleRight,f.angleUp,f.angleDown,xr.eyeWidth(i),xr.eyeHeight(i),limit,next[i]))return false;
    }
    int needed[2]{std::max(next[0].width,next[1].width),std::max(next[0].height,next[1].height)};
    for(unsigned eye=0;eye<2;++eye) {
        if(!resolveReady[eye])resolveReady[eye]=resolve[eye].initialize(log);
        if(!resolveReady[eye])return false;
    }
    if(!configured) {
        originalRender[0]=nativeRead<int>(low,0x738);originalRender[1]=nativeRead<int>(low,0x73c);
        if(originalRender[0]<=0||originalRender[1]<=0)return false;
    }
    if(!configured||needed[0]!=renderSize[0]||needed[1]!=renderSize[1]) {
        int physical[2]{nativeRead<int>(low,0x10),nativeRead<int>(low,0x14)};
        resizeGraphics(graphics,physical,needed);
        graphicsOwner=graphics;configured=true;history.reset();
        renderSize[0]=needed[0];renderSize[1]=needed[1];
        log("Native stereo graphics resized: physical=%dx%d render=%dx%d",physical[0],physical[1],needed[0],needed[1]);
    }
    geometry[0]=next[0];geometry[1]=next[1];
    return nativeRead<int>(low,0x738)==needed[0]&&nativeRead<int>(low,0x73c)==needed[1];
}
bool StereoRenderer::render(void* scene,void* viewport,float delta,uint32_t mask,void* playerCamera,
                            const BvrLifecycle& lifecycle,const StereoFrame& xr,uint64_t frame,RenderViewport original,bool& outputCopied) {
    outputCopied=false;
    mirrorReady=false;
    if(!configured||!resolveReady[0]||!resolveReady[1]||!xr.shouldRender()||!xr.viewsValid()||!xr.headValid()||
       !(mask&1)||!viewport||!playerCamera||nativeRead<void*>(viewport,0x18)!=playerCamera||
       nativeRead<void*>(viewport,0x90)||!nativeRead<void*>(viewport,0x20))return false;
    void* renderer=nativeRead<void*>(viewport,0x70);void* post=nativeRead<void*>(viewport,0x80);
    void* graphics=nativeRead<void*>(scene,0x30);
    if(!renderer||graphics!=graphicsOwner||nativeRead<void*>(renderer,0)!=deferredVtable)return false;
    void* settings=nativeRead<void*>(viewport,0xf0);if(!settings)return false;
    void* low=nativeRead<void*>(graphics,0x30);
    if(!low)return false;
    // prepare() sizes native buffers before xrWaitFrame. The FOV used to render
    // and crop must come from this frame's locate, not that earlier prediction.
    EyeGeometry current[2]{};
    for(unsigned i=0;i<2;++i) {
        const auto& f=xr.view(i).fov;
        mirrorBounds[i][0]=std::tan(f.angleLeft);mirrorBounds[i][1]=std::tan(f.angleDown);
        mirrorBounds[i][2]=std::tan(f.angleRight);mirrorBounds[i][3]=std::tan(f.angleUp);
        if(!eyeGeometry(f.angleLeft,f.angleRight,f.angleUp,f.angleDown,xr.eyeWidth(i),xr.eyeHeight(i),32768,current[i])||
           current[i].width>renderSize[0]||current[i].height>renderSize[1])return false;
        if(current[i].fovY!=geometry[i].fovY||current[i].aspect!=geometry[i].aspect)history.reset();
    }
    geometry[0]=current[0];geometry[1]=current[1];
    CameraLease camera;if(!camera.acquire(playerCamera,access))return false;
    Matrix head{},worldFromLocal{},worldFromEyes[2]{},localEyes[2]{},nativeYaw{};
    Matrix nativeCamera=inverseRigid(camera.originalView());
    Vec3 headBob{},handBob{};
    const bool bobAvailable=scriptCameraBobCorrection(lifecycle.epoch,headBob,handBob);
    const float rawCameraY=nativeCamera.m[7];
    nativeCamera.m[3]+=headBob.x;nativeCamera.m[7]+=headBob.y;nativeCamera.m[11]+=headBob.z;
    applyScriptCrouchCamera(lifecycle.epoch,nativeCamera);
    Vec3 roomRebase;
    if(consumeScriptRoomscaleRebase(lifecycle.epoch,xr.inputGeneration(),roomRebase))
        origin.rebase(lifecycle.epoch,xr.inputGeneration(),roomRebase);
    if(!matrix(xr.headPose(),head)||!yawRotation(nativeCamera,nativeYaw))return false;
    // R88ac: a ladder climb starts from the native ladder position, not the player's off-centre stance.
    if(consumeScriptLadderCenter(lifecycle.epoch)){origin.centerHorizontal(lifecycle.epoch,xr.inputGeneration(),head);history.reset();}
    // Invalid eye tracking must not consume an explicit centering request.
    for(unsigned i=0;i<2;++i)if(!matrix(xr.view(i).pose,localEyes[i]))return false;
    bool preserveCenterHeight=false;
    if(scriptCameraCenterPending(lifecycle.epoch,xr.inputGeneration(),preserveCenterHeight)&&
        origin.center(lifecycle.epoch,xr.inputGeneration(),nativeCamera,head,preserveCenterHeight,worldFromLocal,gameplayMetric)){
        history.reset();ambientHistory.reset();
        scriptCameraCenterApplied(lifecycle.epoch,xr.inputGeneration());
    }
    // Turns pivot about the presented head (2026-11-10 orbit report).
    Vec3 bodyAxis;const bool axis=scriptBodyAxis(lifecycle.epoch,bodyAxis);
    // R88 cutscene view: wiring/comfort clips hold the heading; Full 3D follows
    // the native camera's whole rotation (bvr_view_motion, lifecycle.c).
    const BvrViewMotion viewMotion=bvr_view_motion(&lifecycle);
    // R88b: a 3D cutscene starts facing the scene (user decision "snap to the scene").
    bool snapBegun=false;
    const bool snap=cutsceneSnap.update(lifecycle.epoch,bvr_cutscene_snap_eligible(&lifecycle)!=0,GetTickCount64(),snapBegun);
    if(snapBegun){
        history.reset();
        Matrix headYaw{};float delta=0;
        if(yawRotation(head,headYaw))delta=std::atan2(nativeYaw.m[2],nativeYaw.m[0])-std::atan2(headYaw.m[2],headYaw.m[0]);
        log("Cutscene view snap: view=%u motion=%d nativeMinusHeadYawDeg=%.1f",lifecycle.cutscene_view,int(viewMotion),
            delta*57.29578f);
    }
    if(!origin.transform(lifecycle.epoch,xr.inputGeneration(),nativeCamera,head,worldFromLocal,axis?&bodyAxis:nullptr,
                         viewMotion==BVR_VIEW_HOLD_HEADING,gameplayMetric,viewMotion==BVR_VIEW_FULL_MOTION,snap,
                         scriptLadderActive(lifecycle.epoch)))return false;   // R88ae: the ladder attach turn follows Henri
    const Matrix worldHead=multiply(worldFromLocal,gameplayMetric.trackingPose(head));
    noteRenderedHead(lifecycle.epoch,worldHead);   // R88ac: the drawn head, for the gated test probe only
    for(unsigned i=0;i<2;++i) {
        worldFromEyes[i]=multiply(worldFromLocal,gameplayMetric.trackingPose(localEyes[i]));
        if(!rigidMatrix(worldFromEyes[i]))return false;
        if(xr.privateObserveView) {
            const auto& m=worldFromEyes[i];
            log("Private eye snapshot913: eye=%u leftFirst=%d world=[%g,%g,%g,%g;%g,%g,%g,%g;%g,%g,%g,%g] fov=%g aspect=%g",
                i,xr.privateLeftFirst,m.m[0],m.m[1],m.m[2],m.m[3],m.m[4],m.m[5],m.m[6],m.m[7],
                m.m[8],m.m[9],m.m[10],m.m[11],geometry[i].fovY,geometry[i].aspect);
        }
    }
    if(xr.privateObserveView)log("Private eye vertical audit: frame=%llu nativeY=%g correctedY=%g eyeCentreY=%g bobValid=%d bobY=%g trackedHeadY=%g",
        static_cast<unsigned long long>(frame),rawCameraY,nativeCamera.m[7],
        .5f*(worldFromEyes[0].m[7]+worldFromEyes[1].m[7]),int(bobAvailable),headBob.y,head.m[7]);
    static const bool auditMovingShot=[] {
        wchar_t flag[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'&&
               GetEnvironmentVariableW(L"BUNKER_VR_MOVING_SHOT_VIEW_PROBE",flag,4)==1&&flag[0]==L'1';
    }();
    if(auditMovingShot){
        static unsigned remaining=1920;
        const unsigned gunSide=scriptGunPhysicalHand(lifecycle.epoch,0);
        const unsigned side=gunSide<2?gunSide:0;
        float trigger=0;
        if(remaining&&privateSyntheticTrigger(lifecycle.epoch,side,trigger)&&(gunSide<2||trigger>.10f)){
            --remaining;
            log("Private moving shot view: frame=%llu step=%llu side=%u trigger=%.4f nativeY=%.7f bobY=%.7f headY=%.7f leftY=%.7f rightY=%.7f centreX=%.7f centreZ=%.7f",
                static_cast<unsigned long long>(frame),static_cast<unsigned long long>(lifecycle.step),side,trigger,rawCameraY,headBob.y,head.m[7],
                worldFromEyes[0].m[7],worldFromEyes[1].m[7],.5f*(worldFromEyes[0].m[3]+worldFromEyes[1].m[3]),
                .5f*(worldFromEyes[0].m[11]+worldFromEyes[1].m[11]));
        }
    }
    const auto savedPrevious=nativeRead<Matrix>(viewport,0x2c);
    const auto savedSettingsPrevious=nativeRead<Matrix>(settings,0x70);
    const auto savedPreviousWidth=nativeRead<int>(settings,0xb0),savedPreviousHeight=nativeRead<int>(settings,0xb4);
    const auto savedDynamic=nativeRead<unsigned char>(viewport,0x2a);
    const auto savedWidth=nativeRead<int>(viewport,0xa0),savedHeight=nativeRead<int>(viewport,0xa4);
    RenderTime time(renderer,post,ssaoClock);history.begin(lifecycle.epoch,frame,viewport,xr.inputGeneration());
    const bool ambientActive=ssaoEnabled&&*ssaoEnabled&&nativeRead<unsigned char>(settings,0x14c)&&nativeRead<void*>(renderer,0x10b0);
    if(ambientActive) {
        void* temporalBuffer=nativeRead<void*>(renderer,0x1038);
        if(!temporalBuffer||!ambientHistory.initialize(log)||
           !ambientHistory.begin(nativeRead<GLuint>(temporalBuffer,0x90),!history.valid[0]||!history.valid[1])) {
            history.reset();return false;
        }
    } else ambientHistory.reset();
    Matrix handOrigin=worldFromLocal;
    handOrigin.m[3]+=handBob.x-headBob.x;handOrigin.m[7]+=handBob.y-headBob.y;handOrigin.m[11]+=handBob.z-headBob.z;
    if(xr.input)renderNativeHands(*xr.input,handOrigin,lifecycle.epoch);
    else if(!xr.retainHands)hideNativeHands();
    nativeWrite(viewport,0x2a,static_cast<unsigned char>(0));
    bool copied[2]{},aaReady[2]{};unsigned passes=0;
    const bool aaDesired=scriptSmaaDesired(),aaApply=scriptSmaaArmed();
    const unsigned comfortMode=scriptVignetteMode();
    const bool comfortEligible=xr.input&&xr.input->focused()&&bvr_world_interaction_enabled(&lifecycle);
    bool moving=false;
    if(comfortEligible) {
        const auto& left=xr.input->hand(0);const auto& right=xr.input->hand(1);
        moving=comfortStickMotion(scriptMovementRolesReady(),scriptMovementHand(),scriptSmoothTurning(),
            left.stickActive&&left.gripValid,left.stick.x,left.stick.y,
            right.stickActive&&right.gripValid,right.stick.x,right.stick.y);
    }
    const float comfortAmount=vignette.sample(comfortMode,comfortEligible,moving,
        xr.input?xr.input->displayTime():0,lifecycle.epoch,xr.inputGeneration());
    // Same full native world/post traversal for both eyes, same temporal instant.
    // Leave only the final pass's scalar time committed, as in SOMA H57.50v.
    const foveation::Frame foveationFrame(xr,lifecycle.epoch);
    publishHolsterGuideEyes(lifecycle,worldFromEyes,worldFromLocal);
    const unsigned firstEye=xr.privateLeftFirst?0u:1u;
    // Both eyes' crops of this frame: the late 2D HUD keeps cut labels inside the band both
    // eyes show (same vertical placement in each eye).
    int hudCrops[2][4]{};
    const bool hudBand=geometry[0].crop(renderSize[0],renderSize[1],hudCrops[0])&&
                       geometry[1].crop(renderSize[0],renderSize[1],hudCrops[1]);
    for(unsigned side=0;side<2;++side){
        Matrix local,world;
        const bool tracked=xr.input&&xr.input->focused()&&xr.input->hand(side).gripValid&&
            matrix(xr.input->hand(side).grip,local);
        if(tracked)world=multiply(worldFromLocal,gameplayMetric.trackingPose(local));
        guiControllerHintPose(side,tracked?&world:nullptr);
    }
    interaction_hint::LeaderEye hintEyes[2];
    for(unsigned eye=0;eye<2;++eye) {
        const auto& tan=mirrorBounds[eye];
        hintEyes[eye]={inverseRigid(worldFromEyes[eye]),xr.eyeWidth(eye)/(tan[2]-tan[0]),
                       xr.eyeHeight(eye)/(tan[3]-tan[1])};
    }
    for(unsigned eye:{firstEye,1u-firstEye}) {
        if(!camera.apply(worldFromEyes[eye],geometry[eye].fovY,geometry[eye].aspect))break;
        if(ambientActive&&!ambientHistory.select(eye))break;
        time.rewind();
        const auto& eyeView=hintEyes[eye].view;
        nativeWrite(viewport,0x2c,history.previous(eye,eyeView));
        nativeWrite(settings,0x70,history.previous(eye,eyeView));
        nativeWrite(settings,0xb0,renderSize[0]);nativeWrite(settings,0xb4,renderSize[1]);
        invalidateProjection(renderer,post);
        const bool lateHud=(mask&2u)&&guiBeginEye(scene,viewport,access.frustum(playerCamera),worldHead,lifecycle.epoch,frame,hintEyes,eye);
        if(lateHud&&hudBand)guiHudCropBand(hudCrops);
        struct ComfortPass {EyeResolve* resolve;int crop[4];float radius,amount;bool aa,apply,*ready;int w,h;float sceneFade;uint64_t epoch;unsigned eye;LogFunction logger;bool fadeApplied=false;bool smaaCrop=false;};
        // Pre-HUD passes draw into the current native FBO. Both eyes run serially
        // on this context, so their temporary SMAA textures can share storage.
        // The cropped outputs below and the temporal history remain per eye.
        // The native fade runs once. Apply its second-eye equivalent before
        // the foreground GUI so trench dream lights and text survive it.
        const float sceneFade=eye==firstEye?0.f:nativeScreenFadeAlpha();
        ComfortPass comfortPass{&resolve[0],{},comfortMode==1?.82f:.63f,comfortAmount,aaDesired,aaApply,&aaReady[eye],renderSize[0],renderSize[1],sceneFade,lifecycle.epoch,eye,log};
        // R88: SMAA only on the delivered crop plus margin (BUNKER_VR_SMAA_FULL_FRAME=1 restores full-target SMAA).
        comfortPass.smaaCrop=smaaCropEnabled();
        if(lateHud&&(aaDesired||comfortAmount>.001f||sceneFade>0)&&geometry[eye].crop(renderSize[0],renderSize[1],comfortPass.crop))
            guiBeforeHud([](void* context){auto& p=*static_cast<ComfortPass*>(context);
                if(p.aa){
                    const int ticket=smaaGpu.begin(p.apply&&perfEnabled(),p.eye,p.w,p.h,p.smaaCrop?1u:0u,p.epoch,p.logger,"Stereo GPU SMAA");
                    *p.ready=p.resolve->drawSmaa(p.w,p.h,p.apply,p.smaaCrop?p.crop:nullptr,int(p.eye));
                    smaaGpu.end(ticket);
                }
                // R88l: the eye's optical axis is the centre of the symmetric native target (eye_geometry.h); in
                // crop uv it is off-centre for an asymmetric FOV. The vignette rings are centred there.
                const float axis[2]{(.5f*float(p.w)-float(p.crop[0]))/float(p.crop[2]-p.crop[0]),
                                    (.5f*float(p.h)-float(p.crop[1]))/float(p.crop[3]-p.crop[1])};
                if(p.amount>.001f||p.sceneFade>0)
                    p.fadeApplied=p.resolve->drawComfort(p.crop,p.radius,p.amount,p.sceneFade,axis);
            },&comfortPass);
        {
            foveation::EyeScope shading(renderer,settings,access.extended(playerCamera),renderSize[0],renderSize[1],geometry[eye],xr,eye,foveationFrame);
#if defined(BUNKER_VR_PRIVATE_RENDER_PROFILE)
            opaque850::Scope scope(renderer,settings,access.extended(playerCamera),renderSize[0],renderSize[1],eye);
#endif
            if(xr.privateObserveView)privateStereoEdgeGlow(eye,true);
            const int ticket=viewportGpu.begin(perfEnabled(),eye,renderSize[0],renderSize[1],aaApply,lifecycle.epoch,log,"Stereo GPU viewport");
            original(scene,viewport,delta,lateHud?mask&~2u:mask);
            viewportGpu.end(ticket);
            if(xr.privateObserveView)privateStereoEdgeGlow(eye,false);
        }
        const bool hudComplete=guiEndEye()||!lateHud;
        ++passes;
        if(ambientActive)ambientHistory.capture(eye);
        history.finish(eye,nativeRead<Matrix>(viewport,0x2c));
        void* buffer=nativeRead<void*>(low,0x740);
        int crop[4]{};
        const int transferTicket=transferGpu.begin(perfEnabled(),eye,xr.eyeWidth(eye),xr.eyeHeight(eye),aaApply,lifecycle.epoch,log,"Stereo GPU resolve and copy");
        ControllerButtonPicture buttons[2]{};
        Matrix clipFromWorld{};
        if(lateHud&&hudComplete){
            for(unsigned side=0;side<2;++side)buttons[side]=guiDrawnControllerButton(side);
            if(buttons[0].mesh||buttons[1].mesh){
                const auto& f=xr.view(eye).fov;
                Matrix projection;
                if(perspective(f.angleLeft,f.angleRight,f.angleUp,f.angleDown,.015f,1.f,false,true,projection))
                    clipFromWorld=multiply(projection,eyeView);
            }
        }
        if(hudComplete&&buffer&&geometry[eye].crop(renderSize[0],renderSize[1],crop)&&
           resolve[eye].resolve(nativeRead<GLuint>(buffer,0x90),renderSize[0],renderSize[1],crop,
                           xr.eyeWidth(eye),xr.eyeHeight(eye),nativeRead<float>(low,0x1f8),
                           nativeRead<float>(low,0x1f4)*(comfortPass.fadeApplied?1.f:1.f-sceneFade),nativeRead<float>(low,0x1fc),buttons,&clipFromWorld)) {
            copied[eye]=xr.copyEye(eye,resolve[eye].framebuffer(),xr.eyeWidth(eye),xr.eyeHeight(eye));
        }
        transferGpu.end(transferTicket);
    }
    scriptSmaaReadiness(aaReady[0]&&aaReady[1]);
    static unsigned aaReports=0;
    if(aaDesired&&aaReports<8){++aaReports;log("SMAA eye pair: ready=%d/%d apply=%d copied=%d/%d",aaReady[0],aaReady[1],aaApply,copied[0],copied[1]);}
    ambientHistory.end();camera.restore();invalidateProjection(renderer,post);
    nativeWrite(settings,0x70,savedSettingsPrevious);
    nativeWrite(settings,0xb0,savedPreviousWidth);nativeWrite(settings,0xb4,savedPreviousHeight);
    nativeWrite(viewport,0x2c,savedPrevious);nativeWrite(viewport,0x2a,savedDynamic);
    nativeWrite(viewport,0xa0,savedWidth);nativeWrite(viewport,0xa4,savedHeight);
    if(renderCount++<8||renderCount%300==0)log("Stereo diagnostic frame=%llu copied=%d/%d render=%dx%d",static_cast<unsigned long long>(frame),copied[0],copied[1],renderSize[0],renderSize[1]);
    outputCopied=copied[0]&&copied[1];
    if(auditMovingShot&&outputCopied)movingShotStereoEpoch=lifecycle.epoch;
    if(outputCopied&&xr.input&&xr.input->focused())publishNativeAudioHead(worldHead,lifecycle.epoch,lifecycle.world,xr.inputGeneration());
    mirrorReady=outputCopied;
    if(outputCopied&&xr.input)sampleScriptControllers(*xr.input,handOrigin,std::atan2(nativeYaw.m[2],nativeYaw.m[10]));
    if(outputCopied&&xr.input){
        Vec3 reference;
        if(origin.reference(lifecycle.epoch,xr.inputGeneration(),reference))
            publishScriptRoomscale(*xr.input,head,worldFromLocal,reference);
    }
    if(!outputCopied)mirrorReady=false;
    if(passes&&!outputCopied) {
        // A failed eye or late HUD target must not submit a partial stereo
        // pair or a panel containing one eye without its UI. Restore the
        // native camera/queues and advance time exactly once for the fallback.
        time.rewind();
        hideNativeHands();
        original(scene,viewport,delta,mask);
        history.reset();
    }
    if(passes!=2)history.reset();
    return passes!=0;
}
bool StereoRenderer::presentDesktop(int width,int height) {
    const bool ready=mirrorReady;mirrorReady=false;
    return ready&&resolve[0].presentCombined(resolve[1],mirrorBounds[0],mirrorBounds[1],width,height);
}
void StereoRenderer::shutdown() {
    viewportGpu.shutdown();transferGpu.shutdown();smaaGpu.shutdown();
    scriptSmaaReadiness(false);
    clearNativeAudioHead();
    mirrorReady=false;
    for(unsigned eye=0;eye<2;++eye){resolve[eye].shutdown();resolveReady[eye]=false;}
    ambientHistory.shutdown();configured=false;graphicsOwner=nullptr;history.reset();origin.reset();vignette.reset();
}
}
