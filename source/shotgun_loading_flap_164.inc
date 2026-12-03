// SPDX-License-Identifier: GPL-3.0-or-later
// Owner-idle loading cam: actual contact reaction opens the authored hinge;
// exact native shape queries constrain every prospective angular interval.
namespace {
ShotgunLoadingFlap164 loadingFlap164;
NativeMechanismClock165 loadingWorldClock165;
ammo::WorldKey loadingClockBegin165(void* world){
    if(physicsDepth||destructionDepth||nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return {};
    const auto* key=nativeAmmoDomains100.find(reinterpret_cast<uintptr_t>(world));return key?*key:ammo::WorldKey{};
}
void loadingClockComplete165(const ammo::WorldKey& key,float delta){
    if(!key.valid()||physicsDepth||destructionDepth||nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return;
    // Registry lookup compares values only. Original WorldUpdate can retire
    // this world, so do not dereference a cached engine pointer on return.
    const auto* live=nativeAmmoDomains100.find(key.physics);
    if(live&&*live==key){
        loadingWorldClock165.complete(key,delta,GetTickCount64());
    }
}
void loadingClockRetire165(void* world){forgetLooseGuides(world);loadingWorldClock165.retire(reinterpret_cast<uintptr_t>(world));}
Matrix loadingFlapRotation164(float angle){
    Matrix result=identity();const float c=std::cos(angle),s=std::sin(angle);
    result.m[0]=result.m[5]=c;result.m[1]=-s;result.m[4]=s;return result;
}
}
void clearNativeShotgunLoadingFlap164(){
    if(nativeAmmoOwnerThread108.load(std::memory_order_acquire)==GetCurrentThreadId())loadingFlap164.clear();
}
bool updateNativeShotgunLoadingFlap164(uint64_t epoch,void* world,const EntityIdentity& gun,
                                     bool permitted,float current,float& next){
    next=current;
    if(physicsDepth||destructionDepth||grabIntent.busy()||!nativePhysicalToolsEnabled()||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return false;
    unsigned kind=2;EntityIdentity actual;
    if(!nativeHandWorldReady(epoch,world)||!scriptGunDisplayOwner(epoch,kind,actual)||kind!=1||actual!=gun)return false;
    auto& proxy=shotgunContact157;
    const unsigned side=proxy.side;
    const bool hasRound=side<2&&proxy.world==world&&proxy.epoch==epoch&&proxy.gun==gun&&!proxy.retiring&&proxy.roundBody;
    if(!hasRound&&current==0.f)return true;
    ammo::WorldKey key;uint64_t step=0;float dt=0;
    if(!currentAmmoWorld100(world,key)||!loadingWorldClock165.read(key,GetTickCount64(),step,dt))return false;
    if(loadingFlap164.repeated(epoch,gun,key.serial,step,current))return true;
    void* roundShape=nullptr;void* roundRaw=nullptr;Matrix roundPose=identity();
    Matrix base[2]{identity(),identity()};bool haveBase[2]{};
    float torque=0;unsigned contacts=0;
    if(hasRound){
        const auto* hand=bodyLeases.find(bodyLeases.at(side));
        if(!hand||!hand->warmed||hand->epoch!=epoch||hand->world!=reinterpret_cast<uintptr_t>(world)||
           successfulHandSteps[side]!=handPhysicsSteps[side])return false;
        EntityIdentity held;
        if(!nativeHeldEntityIdentity(epoch,side,held)||held!=proxy.round||
           !worldContains(world,0x20,reinterpret_cast<uintptr_t>(proxy.roundBody))||
           copyEntityIdentity(static_cast<unsigned char*>(proxy.roundBody)+0x30)!=proxy.roundBodyID||
           field<void*>(proxy.roundBody,0x128)!=world)return false;
        roundRaw=field<void*>(proxy.roundBody,0x2b8);roundShape=field<void*>(proxy.roundBody,0x130);
        roundPose=field<Matrix>(proxy.roundBody,0x48);
        if(!roundRaw||bodyData(roundRaw)!=proxy.roundBody||!roundShape||!rigidMatrix(roundPose))return false;
        for(unsigned i=0;i<shotgunRoundContact157::partCount;++i){
            const auto bone=shotgunRoundContact157::meshes[i].boneIndex;if(bone!=6&&bone!=7)continue;
            const auto& part=proxy.parts[i];const unsigned index=bone-6;
            if(!part.body||!part.positioned||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(part.body))||
               copyEntityIdentity(static_cast<unsigned char*>(part.body)+0x30)!=part.bodyID||
               field<void*>(part.body,0x128)!=world)return false;
            if(!haveBase[index]){Matrix rest;std::memcpy(rest.m,shotgunRoundContact157::meshes[i].rest,sizeof(rest.m));
                base[index]=multiply(multiply(part.pose,rest),loadingFlapRotation164(current));haveBase[index]=true;}
        }
        if(!haveBase[0]||!haveBase[1])return false;
        const auto module=GetModuleHandleW(L"Newton.dll");
        const auto first=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
        const auto following=procedure<void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
        const auto body0=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody0");
        const auto body1=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody1");
        const auto firstPoint=procedure<void* (*)(const void*)>(module,"NewtonContactJointGetFirstContact");
        const auto nextPoint=procedure<void* (*)(const void*,const void*)>(module,"NewtonContactJointGetNextContact");
        const auto material=procedure<void* (*)(const void*)>(module,"NewtonContactGetMaterial");
        const auto position=procedure<void (*)(const void*,const void*,float*,float*)>(module,"NewtonMaterialGetContactPositionAndNormal");
        const auto force=procedure<void (*)(const void*,const void*,float*)>(module,"NewtonMaterialGetContactForce");
        if(!first||!following||!body0||!body1||!firstPoint||!nextPoint||!material||!position||!force)return false;
        unsigned joints=0,points=0;
        for(auto* joint=first(roundRaw);joint;joint=following(roundRaw,joint)){
            if(++joints>128)return false;
            const auto a=body0(joint),b=body1(joint);const auto peer=a==roundRaw?b:(b==roundRaw?a:nullptr);if(!peer)return false;
            const void* wrapper=bodyData(peer);if(!wrapper)continue;unsigned found=shotgunRoundContact157::partCount;
            for(unsigned i=0;i<shotgunRoundContact157::partCount;++i)
                if(proxy.parts[i].body==wrapper){found=i;break;}
            if(found==shotgunRoundContact157::partCount)continue;
            const auto bone=shotgunRoundContact157::meshes[found].boneIndex;if(bone!=6&&bone!=7)continue;
            const auto& part=proxy.parts[found];if(part.joinedStep160!=handPhysicsSteps[side])return false;
            Matrix rest;std::memcpy(rest.m,shotgunRoundContact157::meshes[found].rest,sizeof(rest.m));
            const Matrix hinge=multiply(part.joinedPose160,rest);
            const Vec3 pivot{hinge.m[3],hinge.m[7],hinge.m[11]},axis=rotateVector(hinge,{0,0,1});
            for(auto* contact=firstPoint(joint);contact;contact=nextPoint(joint,contact)){
                if(++points>128)return false;
                auto* value=material(contact);if(!value)return false;float p[4]{},normal[4]{},f[4]{};
                position(value,roundRaw,p,normal);force(value,roundRaw,f);
                const Vec3 point{p[0],p[1],p[2]},reaction{-f[0],-f[1],-f[2]};
                if(!finite(point)||!finite(reaction)||dot(reaction,reaction)>1000000.f)return false;
                torque-=dot(cross(subtract(point,pivot),reaction),axis);++contacts;
            }
        }
    }
    const auto query=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
    const auto rawWorld=field<void*>(world,0x240);
    const bool checkBounds=hasRound&&rawWorld&&field<unsigned>(rawWorld,0x2138)==1;
    unsigned queries=0;
    const auto penetration=[&](float angle){
        NativePenetration total{true,false,0};if(!hasRound)return total;
        for(unsigned i=0;i<shotgunRoundContact157::partCount;++i){
            const auto& mesh=shotgunRoundContact157::meshes[i];if(mesh.boneIndex!=6&&mesh.boneIndex!=7)continue;
            if(proxy.borrowedCarrier){
                bool seen=false;for(unsigned previous=0;previous<i;++previous)
                    seen=seen||proxy.parts[previous].body==proxy.parts[i].body;
                if(seen)continue; // One actual compound, not one query per old source cluster.
            }
            Matrix rest;std::memcpy(rest.m,mesh.rest,sizeof(rest.m));
            const Matrix target=multiply(multiply(base[mesh.boneIndex-6],loadingFlapRotation164(-angle)),inverseRigid(rest));
            auto* shape=field<void*>(proxy.parts[i].body,0x130);if(!shape)return NativePenetration{};
            if(checkBounds&&rigidMatrix(target)&&heldShotgunShellBoundsSeparated(world,shape,target,roundShape,roundPose))continue;
            const auto result=queryNativePenetration(query,world,roundShape,roundPose,shape,target);++queries;
            if(!result.valid){
                if(privatePhysicalRoundSourceFrame()){
                    static unsigned reports=0;if(reports++<8)
                        log("Native shotgun loading flap query164 rejected: part=%u angle=%g sourceRigid=%d targetRigid=%d",i,angle,rigidMatrix(roundPose),rigidMatrix(target));
                }
                return NativePenetration{};
            }
            total.hit=total.hit||result.hit;total.depth=std::max(total.depth,result.depth);
        }
        return total;
    };
    NativePenetration preceding{};
    bool sampledBaseline=false;
    const auto admissible=[&](float angle,bool opening){
        if(!sampledBaseline){
            preceding=penetration(current);
            sampledBaseline=true;
            if(!preceding.valid)return false;
        }
        const auto result=penetration(angle);if(!result.valid)return false;
        // Opening is allowed to escape an existing physical contact only
        // while measured penetration does not increase. Return requires
        // actual clearance; a zero-depth native Hit still blocks it.
        const bool accepted=opening&&preceding.hit?result.depth<=preceding.depth:!result.hit;
        if(accepted)preceding=result;return accepted;
    };
    const bool pressing=contacts&&torque>ShotgunLoadingFlap164::pressureTorque;
    if(pressing&&permitted&&proxy.borrowedCarrier&&hasRound){
        auto& hold=gameplayHolds[side];
        if(hold.epoch==epoch&&!hold.releasePending&&hold.semantic.entityID==proxy.round&&
           hold.inventoryTool==HandTool::ShotgunRound){
            hold.shellPush.contactStep=handPhysicsSteps[side];
            hold.shellPush.gun=gun;
        }
    }
    const bool accepted=loadingFlap164.sample(epoch,gun,key.serial,step,dt,permitted,current,pressing,admissible,next);
    if(privatePhysicalRoundSourceFrame()){
        static unsigned changes=0,initial=0;
        if((std::fabs(next-current)>1e-7f&&changes++<64)||initial++<4)
            log("Native shotgun loading flap164: step=%llu contact=%u torque=%g pressing=%d current=%g next=%g queries=%u accepted=%d clock=%llu handStep=%llu",
                static_cast<unsigned long long>(step),contacts,torque,pressing,current,next,queries,accepted,
                static_cast<unsigned long long>(key.serial),static_cast<unsigned long long>(side<2?handPhysicsSteps[side]:0));
    }
    return accepted&&(!sampledBaseline||preceding.valid);
}
