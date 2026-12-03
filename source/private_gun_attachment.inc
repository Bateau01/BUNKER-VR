// SPDX-License-Identifier: GPL-3.0-or-later
// Value-only provenance from the existing body attachment callback. Never
// retain entity/mesh/node pointers between script update and presentation.
struct GunAttachmentObservation {
    EntityIdentity item{};uint64_t epoch=0,serial=0,observed=0,scriptStep=0;
    unsigned kind=2;bool accepted=false,hadAccepted=false,valid=false;
    Matrix scriptWorld{},lastPhysical{};
    unsigned acceptedCount=0,rejectedCount=0,renderedRejected=0,invalid=0;
    float lastPhysicalDelta=0,scriptSceneDelta=0;
    bool retained=false,retainedPressed=false;
    Matrix retainedTrigger{},retainedItem{};uint64_t retainedStep=0;
    unsigned retainedSamples=0,retainedMismatch=0,retainedInvalid=0;
    float retainedLocalError=0,retainedWorldError=0,retainedItemError=0,latestItemError=0;
    unsigned latestMismatch=0,recoveredDisplaySamples=0;
    float recoveredDisplayError=0,recoveredSnapshotError=0;
    bool recoverySnapshotValid=false;Matrix recoverySnapshot{};
    unsigned recoveredSnapshotMismatch=0;
} gunAttachmentObservation;
struct GunNativePoseObservation {
    uint64_t epoch=0;unsigned samples=0,mismatch=0,invalid=0;float maximum=0;
} gunNativePoseObservation;
// Read-only local-chain composition avoids treating an animation's stale
// world cache as a fresh camera target. Accept only this mesh's own tree.
bool retainedGunInspectCamera(uint64_t epoch,unsigned kind,const EntityIdentity& item,uint64_t serial,bool retained=true) {
    if(!gunTriggerInspectView())return false;
    auto* entity=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(&item);
    if(!entity||triggerValue<uint8_t>(entity,0x610)||!triggerValue<uint8_t>(entity,0x3c9)||!triggerValue<uint8_t>(entity,0x3f8))return false;
    auto* mesh=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::entity_mesh_accessor_thunk)(entity);
    if(!mesh)return false;
    NativeString name("j_trigger");void* node=reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&name);
    Matrix local=identity();
    for(unsigned depth=0;node&&depth<64;++depth){
        local=multiply(triggerValue<Matrix>(node,0x3c),local);
        if(auto* parent=triggerValue<void*>(node,0x178)){node=parent;continue;}
        if(triggerValue<void*>(node,0x180)!=mesh){
            static unsigned failures=0;
            if(failures++<2){
                auto* root=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root)(mesh);
                const Matrix localRoot=triggerValue<Matrix>(node,0x3c),worldRoot=triggerValue<Matrix>(node,0x7c),worldMesh=triggerValue<Matrix>(mesh,0x88);
                log("Native retained camera root rejected: kind=%u depth=%u isBoneRoot=%d parentEntity=%p mesh=%p rootLocal=(%g,%g,%g) rootWorld=(%g,%g,%g) meshWorld=(%g,%g,%g)",
                    kind,depth,node==root,triggerValue<void*>(node,0x180),mesh,localRoot.m[3],localRoot.m[7],localRoot.m[11],worldRoot.m[3],worldRoot.m[7],worldRoot.m[11],worldMesh.m[3],worldMesh.m[7],worldMesh.m[11]);
            }
            return false;
        }
        const Matrix world=triggerValue<Matrix>(mesh,0x88);
        return setGunTriggerInspectCamera(epoch,kind,world,multiply(world,local),retained,serial);
    }
    return false;
}
bool gunAttachmentProbeEnabled() {
    static const bool requested=[]{wchar_t value[4]{};return
        GetEnvironmentVariableW(L"BUNKER_VR_GUN_ATTACHMENT_PROBE",value,4)==1&&value[0]==L'1';}();
    return requested&&gunTriggerRenderProbe();
}
bool prepareRetainedGunInspectCamera(){
    const auto& state=gunAttachmentObservation;unsigned kind=2;EntityIdentity item;NativeGunDisplay display;
    if(!gunTriggerInspectView()||!scriptGunDisplayOwner(lifecycle.epoch,kind,item)||
       !readNativeGunDisplay(lifecycle.epoch,kind,display)||!display.positioned)return false;
    const uint64_t serial=state.valid&&state.epoch==lifecycle.epoch&&state.item==item?state.serial:0;
    return retainedGunInspectCamera(lifecycle.epoch,kind,item,serial,display.retained);
}
void captureGunAttachment(uint64_t epoch,unsigned kind,const EntityIdentity* item,uint64_t poseTicket,const Matrix* actual) {
    if(!gunAttachmentProbeEnabled()||!allowed()||epoch!=lifecycle.epoch||kind>1||!item||!actual||!rigidMatrix(*actual))return;
    auto& native=gunNativePoseObservation;
    if(native.epoch!=epoch){native={};native.epoch=epoch;}
    auto* entity=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(item);
    auto* mesh=entity&&!triggerValue<uint8_t>(entity,0x610)?reinterpret_cast<void* (*)(void*)>(base+bvr::retail::entity_mesh_accessor_thunk)(entity):nullptr;
    if(!mesh)++native.invalid;
    else {
        const float error=triggerMatrixError(triggerValue<Matrix>(mesh,0x88),*actual);
        ++native.samples;native.maximum=std::max(native.maximum,error);
        if(error>.0002f&&native.mismatch++<4)log("Native gun script pose divergence: kind=%u accepted=%d error=%g step=%llu",kind,poseTicket!=0,error,static_cast<unsigned long long>(lifecycle.step));
    }
    auto& state=gunAttachmentObservation;
    if(state.epoch!=epoch||state.kind!=kind||state.item!=*item){state={};state.epoch=epoch;state.kind=kind;state.item=*item;}
    state.scriptWorld=*actual;state.accepted=poseTicket!=0;state.valid=true;state.scriptStep=lifecycle.step;++state.serial;
    state.retained=false;state.recoverySnapshotValid=false;
    if(!state.accepted){
        Matrix root,socket;
        const int clip=weaponHandClip(kind);
        state.retained=clip>=0&&readNativeRetainedGunDisplay(epoch,kind,root,state.retainedPressed,state.retainedStep)&&
            authoredItemSocket(static_cast<unsigned>(clip),1,0,true,socket)&&gunTriggerBonePose(kind,state.retainedPressed,state.retainedTrigger);
        if(state.retained){
            state.retainedItem=multiply(root,socket);
            retainedGunInspectCamera(epoch,kind,*item,state.serial);
        }
        else {
            NativeGunDisplay display;
            state.recoverySnapshotValid=clip>=0&&readNativeGunDisplay(epoch,kind,display)&&!display.retained&&
                authoredItemSocket(static_cast<unsigned>(clip),1,0,true,socket);
            if(state.recoverySnapshotValid)state.recoverySnapshot=multiply(display.root,socket);
        }
    }
    if(state.accepted){state.lastPhysical=*actual;state.hadAccepted=true;++state.acceptedCount;}
    else if(state.hadAccepted)++state.rejectedCount;
}
void observeGunAttachment() {
    auto& state=gunAttachmentObservation;
    if(!gunAttachmentProbeEnabled()||!allowed()||!state.valid||state.epoch!=lifecycle.epoch||state.serial==state.observed)return;
    state.observed=state.serial;
    if(state.accepted||!state.hadAccepted)return;
    auto* entity=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::entity_resolve_id)(&state.item);
    if(!entity||triggerValue<uint8_t>(entity,0x610)||!triggerValue<uint8_t>(entity,0x3c9)||!triggerValue<uint8_t>(entity,0x3f8)){
        ++state.invalid;return;
    }
    auto* mesh=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::entity_mesh_accessor_thunk)(entity);
    const auto* world=mesh?reinterpret_cast<const Matrix* (*)(void*)>(base+bvr::retail::entity3d_world_matrix)(mesh):nullptr;
    if(!world||!rigidMatrix(*world)){++state.invalid;return;}
    const float prior=triggerMatrixError(*world,state.lastPhysical),script=triggerMatrixError(*world,state.scriptWorld);
    state.lastPhysicalDelta=std::max(state.lastPhysicalDelta,prior);
    state.scriptSceneDelta=std::max(state.scriptSceneDelta,script);
    if(!state.retained){
        NativeGunDisplay display;Matrix socket;
        if(readNativeGunDisplay(state.epoch,state.kind,display)&&!display.retained&&
           authoredItemSocket(static_cast<unsigned>(weaponHandClip(state.kind)),1,0,true,socket)){
            const float error=triggerMatrixError(*world,multiply(display.root,socket));
            if(state.recoveredDisplaySamples++<8)log("Native gun tracked display after rejected pose: kind=%u error=%g step=%llu pending=%d inputReady=%d",
                state.kind,error,static_cast<unsigned long long>(display.step),display.pending,interaction());
            state.recoveredDisplayError=std::max(state.recoveredDisplayError,error);
            const float snapshot=state.recoverySnapshotValid?triggerMatrixError(*world,state.recoverySnapshot):999.f;
            state.recoveredSnapshotError=std::max(state.recoveredSnapshotError,snapshot);
            if(snapshot>.0002f)++state.recoveredSnapshotMismatch;
        }
    }
    if(state.retained){
        NativeString name("j_trigger");auto* bone=reinterpret_cast<void* (*)(void*,const NativeString*)>(base+bvr::retail::mesh_bone_by_name)(mesh,&name);
        auto* parent=bone?triggerValue<void*>(bone,0x178):nullptr;
        if(!bone||!parent){++state.retainedInvalid;return;}
        const float local=triggerMatrixError(triggerValue<Matrix>(bone,0x3c),state.retainedTrigger);
        const float worldError=triggerMatrixError(triggerValue<Matrix>(bone,0x7c),multiply(triggerValue<Matrix>(parent,0x7c),state.retainedTrigger));
        const float itemError=triggerMatrixError(*world,state.retainedItem);
        state.retainedLocalError=std::max(state.retainedLocalError,local);state.retainedWorldError=std::max(state.retainedWorldError,worldError);
        state.retainedItemError=std::max(state.retainedItemError,itemError);
        Matrix socket;NativeGunDisplay latestDisplay;float latest=999.f;
        if(readNativeGunDisplay(state.epoch,state.kind,latestDisplay)&&
           authoredItemSocket(static_cast<unsigned>(weaponHandClip(state.kind)),1,0,true,socket))latest=triggerMatrixError(*world,multiply(latestDisplay.root,socket));
        state.latestItemError=std::max(state.latestItemError,latest);
        if(latest>.0002f&&state.latestMismatch++<8)log("Native retained latest root mismatch: kind=%u error=%g captureStep=%llu latestStep=%llu retained=%d pending=%d inputReady=%d",
            state.kind,latest,static_cast<unsigned long long>(state.retainedStep),static_cast<unsigned long long>(latestDisplay.step),latestDisplay.retained,latestDisplay.pending,interaction());
        const bool mismatch=local>.0002f||worldError>.0002f||itemError>.0002f;
        if(mismatch&&state.retainedMismatch++<8)log("Native retained trigger mismatch: kind=%u pressed=%d local=%g world=%g itemSnapshot=%g latestItem=%g captureStep=%llu latestStep=%llu latestRetained=%d pending=%d inputReady=%d",
            state.kind,state.retainedPressed,local,worldError,itemError,latest,static_cast<unsigned long long>(state.retainedStep),static_cast<unsigned long long>(latestDisplay.step),latestDisplay.retained,latestDisplay.pending,interaction());
        ++state.retainedSamples;
        if(gunTriggerInspectView()&&gunTriggerInspectRetained&&gunTriggerInspectEpoch==state.epoch&&
           gunTriggerInspectRenderedSerial==state.serial){
            const unsigned imageIndex=8+state.kind*4+(state.retainedPressed?1u:0u)+(mismatch?2u:0u);
            if(gunTriggerImagePending<0&&!(gunTriggerImageMask&(1u<<imageIndex))){
                gunTriggerImageMask|=1u<<imageIndex;gunTriggerImagePending=static_cast<int>(imageIndex);
            }
        }
    }
    if(state.renderedRejected++<8)log("Native gun attachment rejected pose: kind=%u scriptSceneDelta=%g lastPhysicalDelta=%g",state.kind,script,prior);
}
void reportGunAttachment() {
    const auto& state=gunAttachmentObservation;
    if(gunAttachmentProbeEnabled()&&state.epoch==lifecycle.epoch){
        const auto& native=gunNativePoseObservation;
        log("Native gun script pose summary: samples=%u mismatch=%u invalid=%u max=%g",native.samples,native.mismatch,native.invalid,native.maximum);
        log("Native gun attachment summary: kind=%u accepted=%u rejected=%u renderedRejected=%u invalid=%u scriptSceneMax=%g lastPhysicalMax=%g",
            state.kind,state.acceptedCount,state.rejectedCount,state.renderedRejected,state.invalid,state.scriptSceneDelta,state.lastPhysicalDelta);
        log("Native retained trigger summary: samples=%u mismatch=%u invalid=%u localMax=%g worldMax=%g itemSnapshotMax=%g latestItemMax=%g",
            state.retainedSamples,state.retainedMismatch,state.retainedInvalid,state.retainedLocalError,state.retainedWorldError,state.retainedItemError,state.latestItemError);
        log("Native rejected gun display recovery: samples=%u latestMismatch=%u trackedRootMax=%g snapshotMismatch=%u snapshotMax=%g",state.recoveredDisplaySamples,state.latestMismatch,state.recoveredDisplayError,state.recoveredSnapshotMismatch,state.recoveredSnapshotError);
    }
}
