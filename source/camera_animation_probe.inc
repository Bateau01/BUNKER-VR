// Read-only qualification for the camera model. Never used by presentation.
// See audit/soma111/bob903-impact.json for the verified binary and ABI.
using CameraPelvisUpdate=void(__fastcall*)(void*,void*,float);
CameraPelvisUpdate originalCameraPelvisUpdate=nullptr;
void cameraPelvisUpdate(void* component,void* mesh,float step){
    // Called only by the native engine for its live mesh/component pair.
    void* first=nullptr;
    auto begin=nativeRead<uintptr_t>(mesh,0x298),end=nativeRead<uintptr_t>(mesh,0x2a0);
    if(end>begin&&end-begin<=4096*sizeof(void*))first=nativeRead<void*>(reinterpret_cast<void*>(begin),0);
    const float before=first?nativeRead<float>(first,0x58):0.f;
    originalCameraPelvisUpdate(component,mesh,step);
    static unsigned count=0;
    const float after=first?nativeRead<float>(first,0x58):0.f;
    if(first&&count<1024&&(count<8||std::fabs(after-before)>1e-6f)){
        ++count;log("Camera pelvis904: mesh=%p step=%.9g active=%u beforeY=%.9g afterY=%.9g shift=%.9g",
            mesh,step,unsigned(nativeRead<unsigned char>(component,0xf0)),before,after,nativeRead<float>(component,0x120));
    }
}
bool prepareCameraAnimationProbe(){
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_CAMERA_ANIMATION_PROBE",flag,4)!=1||flag[0]!=L'1')return true;
    void* target=reinterpret_cast<void*>(base+bvr::retail::camera_animation_event);
    return MH_CreateHook(target,reinterpret_cast<void*>(cameraPelvisUpdate),reinterpret_cast<void**>(&originalCameraPelvisUpdate))==MH_OK&&
        MH_QueueEnableHook(target)==MH_OK;
}
void cameraAnimationSampleProbe(void* state,int bone,unsigned sample,void* mesh) {
    wchar_t flag[4]{};
    if(!state||bone<0||bone>=4096||!currentExecution||!allowed()||
       GetEnvironmentVariableW(L"BUNKER_VR_CAMERA_ANIMATION_PROBE",flag,4)!=1||flag[0]!=L'1')return;
    static uint64_t epoch=0;static unsigned count=0;
    if(epoch!=lifecycle.epoch){epoch=lifecycle.epoch;count=0;}
    if(count>=1024)return;
    using GetAnimation=void*(__fastcall*)(void*);
    using GetCount=int(__fastcall*)(void*);
    using GetTrack=void*(__fastcall*)(void*,int);
    using Sample=void*(__fastcall*)(void*,void*,float,bool);
    void* animation=reinterpret_cast<GetAnimation>(base+bvr::retail::get_animation)(state);
    if(!animation)return;
    int tracks=reinterpret_cast<GetCount>(base+bvr::retail::animation_track_count)(animation);
    if(tracks<0||tracks>4096)return;
    for(int i=0;i<tracks;++i){
        void* track=reinterpret_cast<GetTrack>(base+bvr::retail::animation_track_at)(animation,i);
        if(!track||nativeRead<int>(track,0x20)!=bone)continue;
        const float time=nativeRead<float>(state,0x84);
        if(!std::isfinite(time))return;
        alignas(16) float value[8]{};
        reinterpret_cast<Sample>(base+bvr::retail::animation_track_sample)(track,value,time,nativeRead<unsigned char>(state,0x91)!=0);
        for(float v:value)if(!std::isfinite(v))return;
        ++count;
        log("Camera native animation903: sample=%u bone=%d time=%.9g weight=%.9g p=%.9g,%.9g,%.9g q=%.9g,%.9g,%.9g,%.9g rootOffset=%.9g,%.9g,%.9g adjusted=%u mesh=%p",
            sample,bone,time,nativeRead<float>(state,0x74),value[0],value[1],value[2],
            value[4],value[5],value[6],value[7],nativeRead<float>(state,0x98),
            nativeRead<float>(state,0x9c),nativeRead<float>(state,0xa0),unsigned(nativeRead<unsigned char>(state,0x96)),mesh);
        return;
    }
}
