// SPDX-License-Identifier: GPL-3.0-or-later
// Registry stores only a full mesh tID and epoch. All engine pointers below
// are freshly resolved, owner-thread borrowed values within one callback.
template<class T>T gunHandValue(const void* p,size_t offset){T value{};std::memcpy(&value,static_cast<const unsigned char*>(p)+offset,sizeof(value));return value;}
bool gunRenderHandProbeEnabled(){
    static const bool enabled=[] {wchar_t value[4]{};
        for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_GUN_INDEX_INPUT_PROBE",L"BUNKER_VR_GUN_INDEX_RENDER_HAND_PROBE"})
            if(GetEnvironmentVariableW(name,value,4)!=1||value[0]!=L'1')return false;
        return true;
    }();return enabled;
}
bool gunRenderHandRefreshProbe(){
    static const bool requested=[] {wchar_t value[4]{};return GetEnvironmentVariableW(L"BUNKER_VR_GUN_HAND_REFRESH_PROBE",value,4)==1&&value[0]==L'1';}();
    return gunRenderHandProbeEnabled()&&requested;
}
void* resolveGunRenderHandMesh() {
    const auto* state=scriptLifecycle();
    if(!gunRenderHandProbeEnabled()||!state||!gunIndexInput.active||state->epoch!=gunIndexInput.epoch||
       !gunIndexInput.renderRegistered||!bvr_world_ready(state))return nullptr;
    auto* game=gunHandValue<void*>(reinterpret_cast<void*>(base+bvr::retail::game_root),0);if(!game)return nullptr;
    auto* map=gunHandValue<void*>(game,0x3f8);
    if(!map){auto* handler=gunHandValue<void*>(game,0x178);if(handler)map=gunHandValue<void*>(handler,0x258);}
    if(!map||gunHandValue<void*>(map,0x378)!=gunIndexInput.hand.world)return nullptr;
    const auto lookup=reinterpret_cast<void* (*)(const EntityIdentity*)>(base+bvr::retail::current_map_mesh_id_resolver);
    void* mesh=lookup(&gunIndexInput.renderMesh);
    const EntityIdentity invalid{{0xffffffffu,0xffffffffu,0xffffffffu}};
    // The native manager has a default-object fallback. Never publish to it,
    // even if a retired ID happens to resolve to a typed placeholder.
    return mesh&&mesh!=lookup(&invalid)?mesh:nullptr;
}
bool gunRenderHandNodes(void* mesh,void* (&nodes)[19],bool bind) {
    using Lookup=void* (*)(void*,const Name*);
    for(unsigned i=0;i<19;++i){
        Name name;const auto& definition=handJointDefinitions[1][i];
        std::strcpy(name.text,definition.name);name.length=std::strlen(definition.name);
        nodes[i]=reinterpret_cast<Lookup>(base+bvr::retail::mesh_bone_by_name)(mesh,&name);if(!nodes[i])return false;
        if(bind){const auto local=gunHandValue<Matrix>(nodes[i],0x3c);
            for(unsigned j=0;j<16;++j)if(!std::isfinite(local.m[j])||std::fabs(local.m[j]-definition.bind.m[j])>2e-5f)return false;}
    }return true;
}
int probeNativeGunIndexRenderMesh(uint64_t epoch,unsigned kind,const EntityIdentity* id) {
    const auto* state=scriptLifecycle();
    if(!gunRenderHandProbeEnabled()||!id||!state||state->epoch!=epoch||!gunIndexProbeOwned(epoch,kind))return -1;
    if(gunIndexInput.renderRegistered)return gunIndexInput.renderMesh==*id&&resolveGunRenderHandMesh()?1:-1;
    gunIndexInput.renderMesh=*id;gunIndexInput.renderRegistered=true;
    auto* mesh=resolveGunRenderHandMesh();void* nodes[19]{};
    if(!mesh||!gunRenderHandNodes(mesh,nodes,true)){gunIndexInput.renderRegistered=false;return 0;}
    log("Native gun hand render registered: kind=%u fit=%u fullMeshID=1",kind,gunIndexInput.hand.fit);return 1;
}
bool beginNativeGunIndexRenderHand() {
    if(!gunRenderHandProbeEnabled()||!gunIndexInput.renderRegistered)return false;
    auto* mesh=resolveGunRenderHandMesh();if(!mesh)return false;
    GunIndexInputScope scope;auto& hand=physicalHands[1];
    if(gunProductionFrameProbe()){
        void* nodes[19]{};
        if(!gunRenderHandNodes(mesh,nodes,false)){++gunIndexInput.renderInvalid;return false;}
        if(!runPrivateGunProductionFrame(mesh,nodes)){++gunIndexInput.renderHidden;return false;}
    }
    HandBodyState body;Matrix fingers[19];bool warmed=false,pressed=false;
    const bool inputState=readNativeGunIndexState(gunIndexInput.epoch,gunIndexInput.kind,pressed);
    const bool retained=hand.retained&&currentGunDisplayBinding(gunIndexInput.epoch,gunIndexInput.kind,hand)&&nativeHandBodyRetained(hand.ticket);
    if(!inputState&&retained)pressed=hand.indexAccepted; // Display value, no input grant.
    if(!hand.ticket||!readNativeHandBody(hand.ticket,body,fingers,warmed)||(!inputState&&!retained)) {
        visible(mesh,false);++gunIndexInput.renderHidden;return false;
    }
    Matrix root=body.pose;
    if(!warmed||(hand.indexTransitionWarm&&!nativeGunIndexPoseValidated(hand.ticket))){
        if(!hand.visualValid){visible(mesh,false);++gunIndexInput.renderHidden;return false;}
        root=hand.visualRoot;std::memcpy(fingers,hand.visualFingers,sizeof(fingers));
    }
    void* nodes[19]{};
    if(!rigidMatrix(root)||!gunRenderHandNodes(mesh,nodes,false)){++gunIndexInput.renderInvalid;visible(mesh,false);return false;}
    // The production-frame fixture must observe the actual renderer's writes;
    // a second private publication would conceal a missing/wrong publication.
    if(!gunProductionFrameProbe()){publishNativeHandMeshPose(mesh,nodes,root,fingers,gunRenderHandRefreshProbe());visible(mesh,true);}
    if(retained)++gunIndexInput.renderRetained;
    auto* boneRoot=reinterpret_cast<void* (*)(void*)>(base+bvr::retail::mesh_bone_state_root)(mesh);
    if(boneRoot&&gunHandValue<void*>(boneRoot,0x180)==mesh)++gunIndexInput.renderSceneParents;
    else ++gunIndexInput.renderOtherParents;
    for(unsigned i=0;i<19;++i)gunIndexInput.renderBeforeWorld[i]=gunHandValue<Matrix>(nodes[i],0x7c);
    gunIndexInput.renderRoot=root;std::memcpy(gunIndexInput.renderFingers,fingers,sizeof(fingers));
    gunIndexInput.renderTicket=hand.ticket;gunIndexInput.renderStep=nativeHandPhysicsStep(hand.ticket);
    gunIndexInput.renderPending=true;
    if(pressed)++gunIndexInput.renderPressed;else ++gunIndexInput.renderIdle;
    return true;
}
void endNativeGunIndexRenderHand() {
    if(!gunIndexInput.renderPending)return;gunIndexInput.renderPending=false;
    const auto* state=scriptLifecycle();
    // The private display owner keeps its exact value ticket during retention;
    // public input/tool ticket APIs intentionally return zero in that state.
    if(!state||state->epoch!=gunIndexInput.epoch||!gunIndexInput.active||gunIndexInput.renderTicket!=gunIndexInput.hand.ticket||
       gunIndexInput.renderStep!=nativeHandPhysicsStep(gunIndexInput.renderTicket))return;
    auto* mesh=resolveGunRenderHandMesh();void* nodes[19]{};
    if(!mesh||!gunRenderHandNodes(mesh,nodes,false)){++gunIndexInput.renderInvalid;return;}
    const auto error=[](const Matrix& a,const Matrix& b){float value=0;
        for(unsigned i=0;i<16;++i){if(!std::isfinite(a.m[i])||!std::isfinite(b.m[i]))return 999.f;value=std::max(value,std::fabs(a.m[i]-b.m[i]));}return value;};
    const float rootError=error(gunHandValue<Matrix>(mesh,0x88),gunIndexInput.renderRoot);
    Matrix chain[19];float localError=0,worldError=0,beforeSceneError=0,modelError=0;
    const auto& fit=metricHandFits[gunIndexInput.hand.fit];
    for(unsigned i=0;i<19;++i){
        const auto& link=fit.fingers[i];
        chain[i]=multiply(link.parent<0?fit.wrist:chain[link.parent],gunIndexInput.renderFingers[i]);
        localError=std::max(localError,error(gunHandValue<Matrix>(nodes[i],0x3c),gunIndexInput.renderFingers[i]));
        const auto actual=gunHandValue<Matrix>(nodes[i],0x7c);
        const auto expected=multiply(gunIndexInput.renderRoot,chain[i]);
        worldError=std::max(worldError,error(actual,expected));
        modelError=std::max(modelError,error(actual,chain[i]));
        beforeSceneError=std::max(beforeSceneError,error(gunIndexInput.renderBeforeWorld[i],expected));
    }
    gunIndexInput.renderRootError=std::max(gunIndexInput.renderRootError,rootError);
    gunIndexInput.renderLocalError=std::max(gunIndexInput.renderLocalError,localError);
    const bool newPeak=worldError>gunIndexInput.renderWorldError+.0001f;
    gunIndexInput.renderWorldError=std::max(gunIndexInput.renderWorldError,worldError);
    gunIndexInput.renderBeforeSceneError=std::max(gunIndexInput.renderBeforeSceneError,beforeSceneError);
    gunIndexInput.renderModelError=std::max(gunIndexInput.renderModelError,modelError);
    if(rootError>.0002f||localError>.0002f||worldError>.0002f){
        const bool first=gunIndexInput.renderMismatch++<8;
        if(first||(newPeak&&gunIndexInput.renderPeakLogs++<8))log("Native gun hand render mismatch: kind=%u root=%g local=%g world=%g beforeScene=%g model=%g refresh=%d",gunIndexInput.kind,rootError,localError,worldError,beforeSceneError,modelError,gunRenderHandRefreshProbe());
    }
}
