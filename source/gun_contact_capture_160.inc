// SPDX-License-Identifier: GPL-3.0-or-later
// Private joined-owner contact values. Never nominate a body or grant use.
bool captureNativeGunContact160(uint64_t epoch,unsigned source){
    struct PreserveFP160{unsigned saved=_mm_getcsr();~PreserveFP160(){_mm_setcsr(saved);}} preserveFP160;
    LARGE_INTEGER started173{};if(source==0||source==2)QueryPerformanceCounter(&started173);
    if(source>2||physicsDepth||destructionDepth||grabIntent.busy()||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return false;
    const auto* state=scriptLifecycle();if(!state||state->epoch!=epoch)return false;
    void* world=nullptr;void* wrapper=nullptr;uint64_t ticket=0;Matrix model=identity();
    if(source==0||source==2){
        const auto& hold=gameplayHolds[0];EntityIdentity held;
        const unsigned kind=source==2?0:1;
        if(!nativeHeldEntityIdentity(epoch,0,held)||hold.inventoryTool!=static_cast<HandTool>(kind+3)||
           !readNativeHeldRoundModelPose(epoch,0,kind,model))return false;
        const auto* body=heldBodies.find(hold.body);if(!body)return false;
        wrapper=reinterpret_cast<void*>(body->wrapper);world=reinterpret_cast<void*>(body->world);ticket=hold.body;
    }else{
        const auto* hand=bodyLeases.find(bodyLeases.at(0));if(!hand||hand->epoch!=epoch)return false;
        wrapper=reinterpret_cast<void*>(hand->body);world=reinterpret_cast<void*>(hand->world);ticket=hand->id;
    }
    if(!world||!wrapper||!nativeHandWorldReady(epoch,world)||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper)))return false;
    auto* raw=field<void*>(wrapper,0x2b8);if(!raw||bodyData(raw)!=wrapper||field<void*>(wrapper,0x128)!=world)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto first=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
    const auto next=procedure<void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
    const auto firstPoint=procedure<void* (*)(const void*)>(module,"NewtonContactJointGetFirstContact");
    const auto nextPoint=procedure<void* (*)(const void*,const void*)>(module,"NewtonContactJointGetNextContact");
    const auto material=procedure<void* (*)(const void*)>(module,"NewtonContactGetMaterial");
    const auto position=procedure<void (*)(const void*,const void*,float*,float*)>(module,"NewtonMaterialGetContactPositionAndNormal");
    const auto face=procedure<unsigned (*)(const void*)>(module,"NewtonMaterialGetContactFaceAttribute");
    const auto body0=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody0");
    const auto body1=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody1");
    const auto force173=procedure<void (*)(const void*,const void*,float*)>(module,"NewtonMaterialGetContactForce");
    if(!first||!next||!firstPoint||!nextPoint||!material||!position||!face||!body0||!body1||!getBodyMatrix)return false;
    static unsigned captures=0;if(captures>=48)return false;++captures;
    if(source==1){float values[16]{};getBodyMatrix(raw,values);for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)model.m[r*4+c]=values[c*4+r];}
    if(!rigidMatrix(model))return false;
    pumpTargetMatrix138(source==1?"physical-hand160":"round-model160",model);
    if(source==0||source==2){
        const auto& hold=gameplayHolds[0];const auto& profile=authoredAmmunition::profiles[source==2?0:2];
        Matrix offset=identity();offset.m[3]=-profile.center[0];offset.m[7]=-profile.center[1];offset.m[11]=-profile.center[2];
        const bool valid=hold.motorStep173&&hold.motorStep173==handPhysicsSteps[0]&&rigidMatrix(hold.motorInput173)&&rigidMatrix(hold.motorOutput173.target);
        log("Native held motor173: capture=%u valid=%d ticket=%llu hand=%llu appliedStep=%llu currentStep=%llu contactTarget=%d force=(%g,%g,%g) torque=(%g,%g,%g)",
            captures,valid,static_cast<unsigned long long>(hold.body),static_cast<unsigned long long>(hold.hand),
            static_cast<unsigned long long>(hold.motorStep173),static_cast<unsigned long long>(handPhysicsSteps[0]),hold.motorContact173,
            hold.motorOutput173.force.x,hold.motorOutput173.force.y,hold.motorOutput173.force.z,
            hold.motorOutput173.torque.x,hold.motorOutput173.torque.y,hold.motorOutput173.torque.z);
        if(source==0)log("Native shotgun motor boundary186: capture=%u recoveryPhase=%u permanentPhysical=%d source=%u",
            captures,static_cast<unsigned>(hold.roundRecovery.phase()),hold.roundRecovery.physicalTarget(),source);
        if(valid){pumpTargetMatrix138("held-input-model173",multiply(hold.motorInput173,offset));
            pumpTargetMatrix138("held-motor-model173",multiply(hold.motorOutput173.target,offset));}
    }
    unsigned joints=0,points=0;
    for(auto* joint=first(raw);joint;joint=next(raw,joint)){
        if(++joints>128)return false;
        const auto a=body0(joint),b=body1(joint);const auto peer=a==raw?b:(b==raw?a:nullptr);if(!peer)return false;
        auto* other=bodyData(peer);EntityIdentity id{{UINT32_MAX,UINT32_MAX,UINT32_MAX}};
        const bool member=other&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(other));
        unsigned kind=0,cluster=UINT32_MAX;
        if(member){
            if(field<void*>(other,0x128)!=world||field<void*>(other,0x2b8)!=peer)return false;
            id=copyEntityIdentity(static_cast<unsigned char*>(other)+0x30);kind=4;
            for(unsigned i=0;i<shotgunRoundContact157::partCount;++i)if(shotgunContact157.parts[i].body==other){kind=1;cluster=i;break;}
            if(other==pumpContactProxy129.body)kind=2;
            if(source==2){
                if(other==fineCylinderProbe118.body)kind=5;
                for(unsigned i=0;i<6;++i)if(other==fineCylinderProbe118.chambers[i].body){kind=6;cluster=i;}
            }
            for(unsigned side=0;side<2;++side){const auto* hand=bodyLeases.find(bodyLeases.at(side));if(hand&&hand->body==reinterpret_cast<uintptr_t>(other))kind=3;}
        }
        unsigned inJoint=0;
        for(auto* contact=firstPoint(joint);contact;contact=nextPoint(joint,contact)){
            if(++inJoint>128||++points>128)return false;
            const auto m=material(contact);float p[4]{},n[4]{};if(!m)return false;position(m,raw,p,n);
            const Vec3 point{p[0],p[1],p[2]},normal{n[0],n[1],n[2]};if(!finite(point)||!finite(normal))return false;
            if(points<=6){
                log("Native gun contact160: capture=%u source=%u ticket=%llu step=%llu peerKind=%u cluster=%u face=%u peerID=%u,%u,%u point=(%g,%g,%g) normal=(%g,%g,%g)",
                    captures,source,static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(handPhysicsSteps[0]),kind,cluster,face(m),
                    id.words[0],id.words[1],id.words[2],p[0],p[1],p[2],n[0],n[1],n[2]);
                if((source==0||source==2)&&force173){float force[4]{};force173(m,raw,force);
                    log("Native round contact force173: capture=%u point=%u finite=%d force=(%g,%g,%g)",captures,points,
                        finite(Vec3{force[0],force[1],force[2]}),force[0],force[1],force[2]);}
                if(kind==1){
                    const auto& part=shotgunContact157.parts[cluster];
                    log("Native gun contact proxy step160: capture=%u cluster=%u joined=%llu current=%llu",captures,cluster,
                        static_cast<unsigned long long>(part.joinedStep160),static_cast<unsigned long long>(handPhysicsSteps[0]));
                    pumpTargetMatrix138("contact-proxy160",part.joinedPose160);
                }
            }
        }
    }
    log("Native gun contact summary160: capture=%u source=%u ticket=%llu step=%llu joints=%u points=%u",
        captures,source,static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(handPhysicsSteps[0]),joints,points);
    if(source==0||source==2){LARGE_INTEGER ended{},frequency{};QueryPerformanceCounter(&ended);QueryPerformanceFrequency(&frequency);
        log("Native held capture cost173: capture=%u milliseconds=%.6f",captures,frequency.QuadPart?double(ended.QuadPart-started173.QuadPart)*1000./double(frequency.QuadPart):-1.);}
    return true;
}
