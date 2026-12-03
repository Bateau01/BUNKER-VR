// Owner-thread only; all engine references are resolved in this call.
bool nativeWorldRoundCandidate397(uint64_t epoch,void* world,unsigned index,
    EntityIdentity& ownerID,EntityIdentity& bodyID,Matrix& bodyPose) {
    ownerID={};bodyID={};bodyPose=identity();
    const auto* state=scriptLifecycle();ammo::WorldKey key;
    if(index>=128||!state||state->epoch!=epoch||!nativeAmmoOwnerReady100||physicsDepth||destructionDepth||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId()||
       !ammo::kernel::idle()||!currentAmmoWorld100(world,key))return false;
    unsigned ordinal=0;bool found=false;
    nativeAmmoResources100.eachWorld(key,[&](const auto& row){
        if(found||row.terminal||!row.handle||row.resource==ammo::Resource::Pending||row.factory.pending.profile!=0)return;
        if(ordinal++!=index)return;
        const auto p=row.factory.pending;
        auto* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&p.owner);
        auto* body=reinterpret_cast<void*>(p.bodyWrapper);
        if(!owner||field<uint8_t>(owner,0x610)||!worldContains(world,0x20,p.bodyWrapper)||
           !refreshNativeRoundResource112(epoch,world,body,owner,p.owner,p.body))return;
        // Chamber sockets read joined Newton matrices. Read the ammunition
        // in that same clock domain; the HPL wrapper may publish on a later callback.
        void* raw=field<void*>(body,0x2b8);
        if(!raw||!getBodyMatrix)return;
        float values[16];getBodyMatrix(raw,values);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)bodyPose.m[r*4+c]=values[c*4+r];
        static const bool traceImpact=[](){
            wchar_t flag[4]{};
            return GetEnvironmentVariableW(L"BUNKER_VR_DROP_CONTACT_TRACE",flag,4)==1&&flag[0]==L'1';
        }();
        if(traceImpact&&privatePhysicalRoundSourceFrame()&&!nativePhysicallyHeldEntity(epoch,&p.owner)){
            static ammo::WorldKey previousWorld{};
            static uint64_t previousStep=0;
            uint64_t step=0;float delta=0;
            if(loadingWorldClock165.read(key,GetTickCount64(),step,delta)&&(!(previousWorld==key)||step!=previousStep)){
                previousStep=step;previousWorld=key;
                for(const auto& gun:weaponAssemblies){
                    if(gun.world!=world||gun.kind!=0||!weaponAssemblyLive(gun))continue;
                    Matrix cylinder;
                    if(!carrierPartPose(gun,5,cylinder))continue;
                    Vec3 offset=subtract(heldPosition(bodyPose),heldPosition(cylinder));
                    const float distance=std::sqrt(dot(offset,offset));
                    if(distance>.3f)continue;
                    log("Drop contact capture step=%llu round=%p frame=%p cylinder=%p",
                        static_cast<unsigned long long>(step),raw,gun.bodies[gun.frame].raw,gun.bodies[5].raw);
                    observePrivateSourceContacts(epoch,world,body,raw,nullptr,0,distance);
                    break;
                }
            }
        }
        if(!rigidMatrix(bodyPose))return;
        ownerID=p.owner;bodyID=p.body;found=true;
    });
    return found;
}
namespace {
struct LooseGuide {
    NewtonWeaponJoint joint;
    ammo::WorldKey world{};
    EntityIdentity actor{};
    // VR scene visits and native ammunition-world generations are distinct.
    uint64_t sceneEpoch=0;
    uint64_t permittedStep=0;
};
LooseGuide looseGuides[6];
bool traceLooseGuide704(unsigned chamber){
    static const int selected=[](){wchar_t flag[4]{};return
        GetEnvironmentVariableW(L"BUNKER_VR_GUIDE_TRACE704",flag,4)==1&&flag[0]>=L'0'&&flag[0]<=L'5'?int(flag[0]-L'0'):-1;}();
    return int(chamber)==selected&&privatePhysicalRoundSourceFrame();
}
void clearLooseGuides(const ammo::WorldKey& key){
    if(!key.valid()||physicsDepth||destructionDepth)return;
    uint64_t step=0;float dt=0;
    const bool fresh=loadingWorldClock165.read(key,GetTickCount64(),step,dt);
    for(auto& g:looseGuides){
        if(!(g.world==key))continue;
        // Keep solver continuity only across explicitly renewed native steps.
        // Missing permission/geometry or regrab expires before any next solve.
        const auto* scene=scriptLifecycle();
        const bool sameScene=scene&&g.sceneEpoch&&scene->epoch==g.sceneEpoch;
        const bool held=sameScene&&nativePhysicallyHeldEntity(g.sceneEpoch,&g.actor);
        const bool keep=sameScene&&fresh&&g.permittedStep==step&&g.joint.attached()&&!held;
        // Cancellation is the important boundary; do not let early successful
        // renewals exhaust its diagnostic budget before a later reload.
        if(!keep&&privatePhysicalRoundSourceFrame()){
            // Value-only attribution of cancellation to the authoritative
            // acquisition commit. The public held query additionally checks
            // native entity eligibility and is not a commit receipt.
            uint64_t committed771=0;
            for(const auto& hold:gameplayHolds)
                if(sameScene&&hold.acquisitionCommitted&&!hold.releasePending&&hold.epoch==g.sceneEpoch&&
                   hold.world==key.physics&&hold.semantic.entityID==g.actor&&heldBodies.find(hold.body))
                    committed771=hold.body;
            static unsigned cancellations707=0;
            if(cancellations707++<24)log("Private guide cancellation707: chamber=%u fresh=%d completed=%llu permitted=%llu held=%d attached=%d rows=%u rejected=%u dt=%g committed771=%llu",
                unsigned(&g-looseGuides),fresh,(unsigned long long)step,(unsigned long long)g.permittedStep,
                held,g.joint.attached(),g.joint.rowsSubmitted(),g.joint.rejectedSubmissions(),g.joint.lastSubmissionDelta(),
                (unsigned long long)committed771);
        }
        if(traceLooseGuide704(unsigned(&g-looseGuides))){
            static unsigned reports=0;
            if(reports++<96)log("Private guide704: chamber=%u keep=%d fresh=%d completed=%llu permitted=%llu held=%d attached=%d rows=%u rejected=%u dt=%g",
                unsigned(&g-looseGuides),keep,fresh,(unsigned long long)step,(unsigned long long)g.permittedStep,
                held,g.joint.attached(),g.joint.rowsSubmitted(),g.joint.rejectedSubmissions(),g.joint.lastSubmissionDelta());
        }
        if(keep)continue;
        g.joint.release();
        g.world={};g.actor={};g.sceneEpoch=0;g.permittedStep=0;
    }
}
void forgetLooseGuides(void* world){
    for(auto& g:looseGuides)if(g.world.physics==reinterpret_cast<uintptr_t>(world)){
        g.joint.forgetWorld();g.world={};g.actor={};g.sceneEpoch=0;g.permittedStep=0;
    }
}
} // namespace
bool consumeNativeWorldRound397(uint64_t epoch,void* world,void* body,void* owner,
    const EntityIdentity& ownerID,const EntityIdentity& bodyID,bool commit) {
    const auto* state=scriptLifecycle();ammo::WorldKey key;
    if(!state||state->epoch!=epoch||!nativeAmmoOwnerReady100||physicsDepth||destructionDepth||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId()||
       !ammo::kernel::idle()||!currentAmmoWorld100(world,key)||
       !refreshNativeRoundResource112(epoch,world,body,owner,ownerID,bodyID))return false;
    const auto* row=nativeAmmoResources100.committed(key,ownerID);
    if(!row||row->terminal||!row->handle||row->factory.pending.profile!=0||
       row->factory.pending.body!=bodyID)return false;
    if(!commit)return true;
    for(auto& g:looseGuides)if(g.world==key&&g.actor==ownerID){
        g.joint.release();g.world={};g.actor={};g.sceneEpoch=0;g.permittedStep=0;
    }
    if(nativeAmmoResources100.markTerminal(key,ownerID)!=1)return false;
    flushTerminalNativeAmmo108(world);
    return nativeAmmoResources100.countOwner(key,ownerID)==0;
}
uint64_t nativeLooseBoreGuideStep(uint64_t epoch,void* world,const EntityIdentity& gun,
    const EntityIdentity& owner,const Matrix& round,const Matrix& socket,unsigned chamber,
    uint64_t lastStep,bool sameRound,float& dt){
    dt=0;
    if(chamber>=6||physicsDepth||destructionDepth||!scriptExecutionScope()||!nativeHandWorldReady(epoch,world)||
       nativePhysicallyHeldEntity(epoch,&owner)||!rigidMatrix(round)||!rigidMatrix(socket))return 0;
    unsigned kind=2;EntityIdentity active;
    if(!scriptGunDisplayOwner(epoch,kind,active)||kind!=0||active!=gun)return 0;
    ammo::WorldKey key;uint64_t step=0;
    if(!currentAmmoWorld100(world,key)||!loadingWorldClock165.read(key,GetTickCount64(),step,dt)||step==lastStep)return 0;
    const auto* row=nativeAmmoResources100.committed(key,owner);
    if(!row||!row->handle||row->terminal||row->factory.pending.profile!=0)return 0;
    const Matrix relative=multiply(inverseRigid(socket),round);
    if(!looseRoundEnteredBore(relative,chamber,sameRound&&step-1==lastStep)){
        if(privatePhysicalRoundSourceFrame()&&looseGuides[chamber].joint.attached()){
            static unsigned rejected948=0;
            if(rejected948++<24){
                float excess=-INFINITY;
                for(const auto& section:authoredAmmunition::profile0Sections)for(unsigned i=0;i<section.count;++i){
                    const float* p=section.vertices+3*i;
                    if(std::fabs(p[0]+revolverLiveLength)>.000001f)continue;
                    const auto tip=transform(relative,{p[0],p[1],p[2]});
                    for(const auto& slice:revolverBore::chamber[chamber])if(tip.x<=slice.x)
                        for(const auto& edge:slice.edges)excess=std::max(excess,tip.y*edge.y+tip.z*edge.z-edge.limit);
                }
                std::ostringstream matrix948;
                for(unsigned i=0;i<16;++i)matrix948<<(i?",":"")<<relative.m[i];
                log("Private guide rejection948: chamber=%u step=%llu last=%llu same=%d tipInside=%d excess=%g matrix=%s",
                    chamber,static_cast<unsigned long long>(step),static_cast<unsigned long long>(lastStep),sameRound,
                    revolverTipEnteredBore711(relative,chamber),excess,matrix948.str().c_str());
            }
        }
        return 0;
    }
    const auto* assembly=currentCarrierMechanism(epoch,gun);
    if(!assembly||assembly->world!=world||assembly->kind!=0)return 0;
    auto& guide=looseGuides[chamber];
    const auto wrapper=row->factory.pending.bodyWrapper;
    if(!worldContains(world,0x20,wrapper))return 0;
    auto* roundBody=field<void*>(reinterpret_cast<void*>(wrapper),0x2b8);
    Matrix cylinderPose;
    if(!roundBody||!carrierPartPose(*assembly,5,cylinderPose))return 0;
    if(guide.joint.attached()){
        if(!(guide.world==key)||guide.sceneEpoch!=epoch||guide.actor!=owner||!guide.joint.owns(roundBody,assembly->bodies[5].raw))return 0;
        guide.permittedStep=step;
        return step;
    }
    const auto& profile=authoredAmmunition::profiles[0];
    Matrix modelFromBody=identity();
    modelFromBody.m[3]=-profile.center[0];modelFromBody.m[7]=-profile.center[1];modelFromBody.m[11]=-profile.center[2];
    for(const auto& g:looseGuides)if(g.joint.attached()&&g.actor==owner&&g.world==key)return 0;
    if(!guide.joint.attach(reinterpret_cast<void*>(key.native),roundBody,assembly->bodies[5].raw,
                           modelFromBody,multiply(inverseRigid(cylinderPose),socket),true))return 0;
    guide.world=key;guide.actor=owner;guide.sceneEpoch=epoch;guide.permittedStep=step;
    // First accepted entry only; serialization perturbs timing and is not
    // gameplay/performance evidence. Explicit diagnostics remain off normally.
    static bool captured603=false;
    wchar_t chamberText704[4]{};
    const auto chamberLength704=GetEnvironmentVariableW(L"BUNKER_VR_BORE_CAPTURE_CHAMBER",chamberText704,4);
    const bool captureChamber704=!chamberLength704||(chamberLength704==1&&chamberText704[0]>=L'0'&&
        chamberText704[0]<=L'5'&&chamber==unsigned(chamberText704[0]-L'0'));
    if(!captured603&&captureChamber704&&privateCasingCaptureEnabled()){
        captured603=true;
        capturePrivateCasingEnvironment(epoch,world,roundBody,assembly->bodies[5].raw,0);
        log("Private bore capture603: chamber=%u step=%llu",chamber,static_cast<unsigned long long>(step));
        observePrivateSourceContacts(epoch,world,reinterpret_cast<void*>(wrapper),roundBody,nullptr,0,0);
    }
    return step;
}
