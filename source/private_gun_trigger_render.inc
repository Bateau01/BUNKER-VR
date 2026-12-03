// SPDX-License-Identifier: GPL-3.0-or-later
// Value-only expectation; engine objects are resolved afresh at observation.
struct GunTriggerRenderCapture {
    EntityIdentity item{};
    Matrix local{},weapon{};
    uint64_t epoch=0,generation=0,step=0,hand=0,serial=0;
    unsigned kind=2;bool pressed=false,weaponValid=false,valid=false;
} gunTriggerCapture;
unsigned gunTriggerIdle=0,gunTriggerPressed=0,gunTriggerMismatch=0,gunTriggerInvalid=0,gunTriggerStale=0;
uint64_t gunTriggerSerial=0,gunTriggerObserved=0;
float gunTriggerMeshIdle=0,gunTriggerMeshPressed=0;
unsigned gunTriggerImageMask=0;
int gunTriggerImagePending=-1;
Matrix gunTriggerInspectCamera=identity();uint64_t gunTriggerInspectEpoch=0;
bool gunTriggerInspectRetained=false;unsigned gunTriggerInspectKind=2;
uint64_t gunTriggerInspectSerial=0,gunTriggerInspectRenderedSerial=0;
unsigned gunTriggerViewLeases=0,gunTriggerViewFailures=0;
Matrix gunTriggerLastLeasedCamera=identity();uint64_t gunTriggerLastLeaseEpoch=0,gunTriggerLastLeaseStep=0;
EntityIdentity gunTriggerExpectedRetirement{};uint64_t gunTriggerRetirementEpoch=0;
unsigned gunTriggerRetired=0;
unsigned gunTriggerCancelled=0;
void probeNativeEntityIdentity(const EntityIdentity&);
void clearGunTriggerRenderCapture(){gunTriggerCapture.valid=false;gunTriggerInspectEpoch=0;gunTriggerInspectRetained=false;gunTriggerInspectSerial=0;}
bool gunTriggerRenderProbe() {
    static const bool enabled=[] {
        wchar_t value[4]{};
        for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_GUN_INDEX_INPUT_PROBE",L"BUNKER_VR_GUN_TRIGGER_RENDER_PROBE"})
            if(GetEnvironmentVariableW(name,value,4)!=1||value[0]!=L'1')return false;
        return true;
    }();return enabled;
}
bool gunTriggerInspectView() {
    static const bool requested=[] {wchar_t value[4]{};return GetEnvironmentVariableW(L"BUNKER_VR_GUN_TRIGGER_INSPECT_VIEW",value,4)==1&&value[0]==L'1';}();
    return requested&&gunTriggerRenderProbe();
}
void probeNativeEntityIdentity(const EntityIdentity& source) {
    static bool done=false;
    wchar_t option[4]{};
    if(done||!gunTriggerRenderProbe()||source.isInvalid()||
       GetEnvironmentVariableW(L"BUNKER_VR_ENTITY_ID_ABI_PROBE",option,4)!=1||option[0]!=L'1')return;
    done=true;
    const EntityIdentity invalid{{255,UINT32_MAX,UINT32_MAX}};
    EntityIdentity left[6]{source,source,source,source,invalid,source};
    EntityIdentity right[6]{source,source,source,source,invalid,invalid};
    right[0].words[0]^=0xffffff00u;right[1].words[0]^=1;
    right[2].words[1]^=1;right[3].words[2]^=1;right[4].words[0]^=0xffffff00u;
    const auto nativeEqual=reinterpret_cast<bool (*)(const EntityIdentity*,const EntityIdentity*)>(base+bvr::retail::entity_id_native_equals);
    unsigned mismatches=0;
    for(unsigned i=0;i<6;++i)if(nativeEqual(&left[i],&right[i])!=(left[i]==right[i]))++mismatches;
    EntityIdentity registered;std::memcpy(&registered,reinterpret_cast<const void*>(base+bvr::retail::entity_id_invalid_constant),sizeof(registered));
    log("Native entity ID ABI: cases=6 mismatches=%u invalidConstant=%d sentinel=%d nativePadding=%d",mismatches,
        std::memcmp(&registered,&invalid,sizeof(invalid))==0,invalid.isInvalid()&&right[4].isInvalid()&&!source.isInvalid(),
        nativeEqual(&left[0],&right[0])&&nativeEqual(&left[4],&right[4]));
}
void expectGunTriggerRetirement(uint64_t epoch,const EntityIdentity* item) {
    if(!gunTriggerRenderProbe()||!allowed()||!item||epoch!=lifecycle.epoch||weaponTrigger.epoch!=epoch||weaponTrigger.item!=*item)return;
    gunTriggerExpectedRetirement=*item;gunTriggerRetirementEpoch=epoch;
    probeNativeEntityIdentity(*item);
    log("Native gun trigger retirement marked: kind=%u fullID=1",weaponTrigger.kind);
    log("Native gun trigger retirement identity: epoch=%llu id=(%u,%u,%u)",static_cast<unsigned long long>(epoch),item->words[0],item->words[1],item->words[2]);
}
bool prepareRetainedGunInspectCamera();
bool readGunTriggerInspectCamera(Matrix& camera) {
    // Graphics input sampling may cancel action captures after the script
    // attachment callback. Re-resolve display-only provenance at render time.
    if(gunTriggerInspectView()&&allowed())prepareRetainedGunInspectCamera();
    if(!gunTriggerInspectView()||!allowed()||gunTriggerInspectEpoch!=lifecycle.epoch)return false;
    if(!interaction()){
        NativeGunDisplay display;
        if(!gunDisplayContext(lifecycle.epoch,gunTriggerInspectKind)||
           !readNativeGunDisplay(lifecycle.epoch,gunTriggerInspectKind,display)||!display.positioned)return false;
    }
    camera=gunTriggerInspectCamera;return true;
}
void captureGunTriggerRender(uint64_t epoch,unsigned kind,bool pressed,const Matrix& local) {
    if(!gunTriggerRenderProbe()||!allowed()||weaponTrigger.epoch!=epoch||weaponTrigger.kind!=kind)return;
    GunTriggerRenderCapture next;
    next.item=weaponTrigger.item;next.local=local;next.epoch=epoch;next.kind=kind;next.pressed=pressed;
    next.generation=controllerGeneration;next.step=lifecycle.step;next.hand=nativeGunIndexTicket(epoch,kind);
    next.serial=++gunTriggerSerial;next.weaponValid=weaponDisplayPose(epoch,kind,&next.weapon);
    next.valid=next.hand!=0;gunTriggerCapture=next;
}
template<class T>T triggerValue(const void* object,size_t offset) {
    T value{};std::memcpy(&value,static_cast<const unsigned char*>(object)+offset,sizeof(value));return value;
}
float triggerMatrixError(const Matrix& a,const Matrix& b) {
    float result=0;
    for(unsigned i=0;i<16;++i){if(!std::isfinite(a.m[i])||!std::isfinite(b.m[i]))return 999.f;result=std::max(result,std::fabs(a.m[i]-b.m[i]));}
    return result;
}
bool setGunTriggerInspectCamera(uint64_t epoch,unsigned kind,const Matrix& meshWorld,const Matrix& boneWorld,bool retained,uint64_t serial=0) {
    if(!gunTriggerInspectView())return false;
    Vec3 right{meshWorld.m[0],meshWorld.m[4],meshWorld.m[8]};
    Vec3 up{meshWorld.m[1],meshWorld.m[5],meshWorld.m[9]};
    Vec3 back{meshWorld.m[2],meshWorld.m[6],meshWorld.m[10]};
    if(!unit(right)||!unit(up)||!unit(back))return false;
    const Vec3 target{boneWorld.m[3],boneWorld.m[7],boneWorld.m[11]};
    // Verified muzzle is model -X; model Z gives a side view of the trigger.
    const Vec3 position{target.x+.02f*right.x+.04f*up.x+.18f*back.x,
        target.y+.02f*right.y+.04f*up.y+.18f*back.y,target.z+.02f*right.z+.04f*up.z+.18f*back.z};
    Vec3 z=subtract(position,target),x,y;
    if(!unit(z))return false;x=cross(up,z);if(!unit(x))return false;y=cross(z,x);
    Matrix view=identity();
    view.m[0]=x.x;view.m[4]=x.y;view.m[8]=x.z;view.m[1]=y.x;view.m[5]=y.y;view.m[9]=y.z;
    view.m[2]=z.x;view.m[6]=z.y;view.m[10]=z.z;view.m[3]=position.x;view.m[7]=position.y;view.m[11]=position.z;
    if(!rigidMatrix(view))return false;
    gunTriggerInspectCamera=view;gunTriggerInspectEpoch=epoch;gunTriggerInspectKind=kind;
    gunTriggerInspectRetained=retained;gunTriggerInspectSerial=serial;return true;
}
#include "private_gun_attachment.inc"
void observeGunTriggerRender() {
    observeGunAttachment();
    if(!gunTriggerRenderProbe()||!allowed()||!interaction()||weaponTrigger.epoch!=lifecycle.epoch||
       weaponTrigger.generation!=controllerGeneration||weaponTrigger.kind>1)return;
    GunTriggerRenderCapture capture;
    capture.epoch=lifecycle.epoch;capture.generation=controllerGeneration;capture.kind=weaponTrigger.kind;
    capture.item=weaponTrigger.item;capture.step=lifecycle.step;capture.hand=nativeGunIndexTicket(capture.epoch,capture.kind);
    if(capture.item.isInvalid()){
        ++gunTriggerCancelled;gunTriggerCapture.valid=false;gunTriggerInspectEpoch=0;return;
    }
    bool pressed=false;
    if(!capture.hand||!readNativeGunIndexState(capture.epoch,capture.kind,pressed)||!gunTriggerBonePose(capture.kind,pressed,capture.local)) {
        ++gunTriggerStale;gunTriggerCapture.valid=false;return;
    }
    capture.pressed=pressed;capture.serial=++gunTriggerObserved;
    capture.weaponValid=weaponDisplayPose(capture.epoch,capture.kind,&capture.weapon);
    auto invalid=[&](const char* reason){if(gunTriggerInvalid++<8)log("Native gun trigger render invalid: kind=%u reason=%s",capture.kind,reason);};
    auto* entity=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(&capture.item);
    if(!entity||triggerValue<uint8_t>(entity,0x610)||!triggerValue<uint8_t>(entity,0x3c9)||!triggerValue<uint8_t>(entity,0x3f8)){
        if(gunTriggerInvalid<8)log("Native gun trigger retired identity check: epoch=%llu expectedEpoch=%llu id=(%u,%u,%u) expected=(%u,%u,%u) resolved=%d",
            static_cast<unsigned long long>(capture.epoch),static_cast<unsigned long long>(gunTriggerRetirementEpoch),
            capture.item.words[0],capture.item.words[1],capture.item.words[2],gunTriggerExpectedRetirement.words[0],gunTriggerExpectedRetirement.words[1],gunTriggerExpectedRetirement.words[2],entity!=nullptr);
        if(gunTriggerRetirementEpoch==capture.epoch&&gunTriggerExpectedRetirement==capture.item){
            ++gunTriggerRetired;gunTriggerInspectEpoch=0;gunTriggerCapture.valid=false;return;
        }
        invalid("entity");return;
    }
    auto* mesh=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::entity_mesh_accessor_thunk)(entity);
    if(!mesh){invalid("mesh");return;}
    NativeString name("j_trigger");
    auto* bone=reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&name);
    if(!bone){invalid("bone");return;}
    const Matrix local=triggerValue<Matrix>(bone,0x3c),world=triggerValue<Matrix>(bone,0x7c);
    auto* parent=triggerValue<void*>(bone,0x178);
    Matrix expectedWorld=capture.local;
    if(parent)expectedWorld=multiply(triggerValue<Matrix>(parent,0x7c),capture.local);
    else if(triggerValue<void*>(bone,0x180)){invalid("entity-parent-unmapped");return;}
    const float localError=triggerMatrixError(local,capture.local),worldError=triggerMatrixError(world,expectedWorld);
    // Separately report actual mesh placement versus the physical item target.
    // Authored mesh offsets/scale must be resolved before treating a nonzero
    // value as a gameplay defect; the bone checks do not certify alignment.
    const auto* meshWorld=reinterpret_cast<const Matrix* (*)(void*)>(base+bvr::retail::entity3d_world_matrix)(mesh);
    const float itemError=capture.weaponValid&&meshWorld?triggerMatrixError(*meshWorld,capture.weapon):999.f;
    if(meshWorld)setGunTriggerInspectCamera(capture.epoch,capture.kind,*meshWorld,world,false);
    if(capture.pressed)gunTriggerMeshPressed=std::max(gunTriggerMeshPressed,itemError);
    else gunTriggerMeshIdle=std::max(gunTriggerMeshIdle,itemError);
    const bool mismatch=localError>.0002f||worldError>.0002f;
    const unsigned imageIndex=capture.kind*4+(capture.pressed?1u:0u)+(mismatch?2u:0u);
    const bool currentView=gunTriggerLastLeaseEpoch==capture.epoch&&gunTriggerLastLeaseStep==lifecycle.step;
    if((!gunTriggerInspectView()||currentView)&&gunTriggerImagePending<0&&!(gunTriggerImageMask&(1u<<imageIndex))) {
        gunTriggerImageMask|=1u<<imageIndex;gunTriggerImagePending=static_cast<int>(imageIndex);
    }
    if(mismatch){
        ++gunTriggerMismatch;
        if(gunTriggerMismatch<=8){
            const auto& attachment=gunAttachmentObservation;
            NativeGunDisplay display;const bool physical=readNativeGunDisplay(capture.epoch,capture.kind,display);
            Matrix cameraHand=identity();if(physical)cameraHand=multiply(inverseRigid(gunTriggerLastLeasedCamera),display.root);
            log("Native gun render handoff: kind=%u item=(%u,%u,%u) hand=%llu bodyStep=%llu triggerCallbackValid=%d triggerSameItem=%d triggerHand=%llu triggerStep=%llu attachmentValid=%d attachmentSameItem=%d attachmentAccepted=%d attachmentStep=%llu attachmentScene=%g visibilityFlags=%d cameraEpoch=%llu cameraStep=%llu cameraHand=(%g,%g,%g)",
                capture.kind,capture.item.words[0],capture.item.words[1],capture.item.words[2],static_cast<unsigned long long>(capture.hand),
                static_cast<unsigned long long>(display.step),gunTriggerCapture.valid,gunTriggerCapture.item==capture.item,
                static_cast<unsigned long long>(gunTriggerCapture.hand),static_cast<unsigned long long>(gunTriggerCapture.step),
                attachment.valid,attachment.item==capture.item,attachment.accepted,static_cast<unsigned long long>(attachment.scriptStep),
                meshWorld?triggerMatrixError(*meshWorld,attachment.scriptWorld):999.f,readNativeGunVisibilityProbe(capture.epoch,capture.kind),
                static_cast<unsigned long long>(gunTriggerLastLeaseEpoch),static_cast<unsigned long long>(gunTriggerLastLeaseStep),
                cameraHand.m[3],cameraHand.m[7],cameraHand.m[11]);
        }
    }
    if(capture.pressed)++gunTriggerPressed;else ++gunTriggerIdle;
    const unsigned samples=gunTriggerIdle+gunTriggerPressed;
    if(samples<=8||(mismatch&&gunTriggerMismatch<=8))
        log("Native gun trigger render sample: kind=%u pressed=%d localError=%g worldError=%g itemError=%g parent=%d step=%llu serial=%llu",
            capture.kind,capture.pressed,localError,worldError,itemError,parent!=nullptr,
            static_cast<unsigned long long>(capture.step),static_cast<unsigned long long>(capture.serial));
}
void reportGunTriggerRender() {
    if(!gunTriggerRenderProbe()||!allowed())return;
    reportGunAttachment();
    log("Native gun trigger render summary: idle=%u pressed=%u mismatch=%u invalid=%u stale=%u captures=%llu",
        gunTriggerIdle,gunTriggerPressed,gunTriggerMismatch,gunTriggerInvalid,gunTriggerStale,static_cast<unsigned long long>(gunTriggerSerial));
    log("Native gun trigger mesh placement: idleMax=%g pressedMax=%g",gunTriggerMeshIdle,gunTriggerMeshPressed);
    log("Native gun trigger expected retirements: count=%u",gunTriggerRetired);
    log("Native gun trigger cancelled owners: count=%u",gunTriggerCancelled);
    log("Native retained weapon display: samples=%u",retainedWeaponDisplaySamples);
    if(gunTriggerInspectView())log("Native gun trigger inspect camera: leases=%u failures=%u",gunTriggerViewLeases,gunTriggerViewFailures);
    gunTriggerCapture.valid=false;
}
