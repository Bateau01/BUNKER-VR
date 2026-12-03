// Engine owner thread; only values cross the XR/script/presentation boundary.
PhysicalHeight physicalHeight;
unsigned physicalCrouchMode=0;
uint64_t heightGeneration=0;
struct PhysicalCrouchState {uint64_t epoch=0;bool owned=false,manual=false;} physicalCrouchState;
struct CrouchCamera {uint64_t epoch=0,stamp=0;float targetY=0;bool active=false,ready=false;} crouchCamera;
bool configureCrouch(unsigned mode){
    if(!allowed()||mode>2)return false;
    physicalCrouchMode=mode;return true;
}
unsigned crouchMode(){return physicalCrouchMode;}
float savedStandingMetres=0,localFloor=0;
bool floorKnown=false,restoreStanding=false;
uint64_t floorGeneration=0,lastFloorCheck=0;
void configureStandingMetres(float value){
    if(!allowed())return;
    if(!(value>.2f&&value<3.f))value=0;
    if(value!=savedStandingMetres){savedStandingMetres=value;restoreStanding=true;}
}
void sampleStandingFloor(const XrRuntime& xr,uint64_t now){
    if(floorGeneration!=heightGeneration||!lastFloorCheck||now-lastFloorCheck>=1000){
        float y=0;
        bool valid=xr.localFloorY(y);
        if(floorGeneration!=heightGeneration||!floorKnown||std::fabs(y-localFloor)>.001f)restoreStanding=true;
        floorKnown=valid;localFloor=y;floorGeneration=heightGeneration;lastFloorCheck=now;
    }
    if(restoreStanding&&floorKnown&&savedStandingMetres>0){
        physicalHeight.restoreStanding(localFloor+savedStandingMetres);restoreStanding=false;
    }
}
bool calibrateStandingHeight(){
    if(!allowed()||!physicalHeight.calibrate(heightGeneration,GetTickCount64()))return false;
    configureStandingMetres(floorKnown&&floorGeneration==heightGeneration?physicalHeight.standingY()-localFloor:0);
    restoreStanding=false;
    return true;
}
float standingMetres(){return allowed()?savedStandingMetres:0;}
// R88l: the room anchor's eye height (tracking_origin.h anchorHeight). Standing
// physical uses the crouch-detection standing reference (first session pose or an
// explicit/saved calibration), so the presented drop matches the native crouch
// decision; Standing button uses an explicit/saved calibration only; Seated
// button keeps the current head. Same thread as the renderer's other bridge reads.
bool trackingStandingHeight(uint64_t input,float& y){
    if(!allowed()||physicalCrouchMode==0||physicalCrouchMode>2||input!=heightGeneration)return false;
    return physicalHeight.standingReference(input,physicalCrouchMode==2,y);
}
[[maybe_unused]] const bool trackingStandingInstalled=(standingHeightSource=&trackingStandingHeight,true);
bool readPhysicalCrouch(bool* lowered){
    if(!lowered)return false;*lowered=false;
    if(!interaction())return false;
    // Switching away from physical crouch requests native release even if the
    // device is currently unavailable. Native standing permission still wins.
    if(physicalCrouchMode!=2)return true;
    return physicalHeight.read(heightGeneration,GetTickCount64(),*lowered);
}
void publishPhysicalCrouch(uint64_t epoch,bool owned,bool manual){
    if(!allowed()||epoch!=lifecycle.epoch)return;
    physicalCrouchState={epoch,owned,manual};
}
bool physicalCrouchOwned(){return allowed()&&physicalCrouchState.epoch==lifecycle.epoch&&physicalCrouchState.owned;}
bool physicalCrouchManual(){return allowed()&&physicalCrouchState.epoch==lifecycle.epoch&&physicalCrouchState.manual;}
bool crouchCameraReady(){
    const auto now=GetTickCount64();
    return allowed()&&crouchCamera.epoch==lifecycle.epoch&&crouchCamera.ready&&
        now>=crouchCamera.stamp&&now-crouchCamera.stamp<=100;
}
void publishCrouchCamera(uint64_t epoch,bool active,float target,bool ready){
    if(!allowed()||epoch!=lifecycle.epoch)return;
    crouchCamera={epoch,GetTickCount64(),target,active&&std::isfinite(target),ready&&std::isfinite(target)};
}
struct HeightProbe {
    uint64_t epoch=0,generation=0;int64_t frame=1000000000;
    bool active=false;BvrLifecycle saved{};PhysicalHeight savedHeight,provider;
} heightProbe;
bool beginHeightProbe(float y){
    wchar_t flag[4]{};
    if(!allowed()||heightProbe.active||!bvr_world_ready(&lifecycle)||!std::isfinite(y)||
       GetEnvironmentVariableW(L"BUNKER_VR_PHYSICAL_CROUCH_PROBE",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    if(heightProbe.epoch!=lifecycle.epoch){heightProbe={};heightProbe.epoch=lifecycle.epoch;}
    heightProbe.saved=lifecycle;heightProbe.generation=heightGeneration;heightProbe.savedHeight=physicalHeight;
    heightProbe.active=true;heightGeneration=UINT64_MAX-4;
    physicalHeight=heightProbe.provider;
    physicalHeight.sample(heightGeneration,++heightProbe.frame,GetTickCount64(),y,true);
    bvr_after_end_frame(&lifecycle,true);bvr_observe_neutral(&lifecycle,true,true);
    if(interaction())return true;
    // A rejected diagnostic begin must not leave an active provider behind.
    physicalHeight=heightProbe.savedHeight;heightGeneration=heightProbe.generation;
    lifecycle=heightProbe.saved;heightProbe.active=false;return false;
}
bool endHeightProbe(){
    if(!allowed()||!heightProbe.active)return false;
    heightProbe.provider=physicalHeight;physicalHeight=heightProbe.savedHeight;
    heightGeneration=heightProbe.generation;lifecycle=heightProbe.saved;heightProbe.active=false;return true;
}
bool crouchCameraProbe(float sourceY,float* finalY){
    wchar_t flag[4]{};
    if(!allowed()||!finalY||!std::isfinite(sourceY)||
       GetEnvironmentVariableW(L"BUNKER_VR_PHYSICAL_CROUCH_PROBE",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    Matrix camera=identity();camera.m[7]=sourceY;
    const bool applied=applyScriptCrouchCamera(lifecycle.epoch,camera);*finalY=camera.m[7];return applied;
}
