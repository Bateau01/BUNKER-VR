// SPDX-License-Identifier: GPL-3.0-or-later
// Private owner-thread capture. No worker logging, setters, or retained bodies.
namespace weaponTrace754 {
constexpr unsigned limit=64;
struct Part { Matrix pose{};Vec3 v{},w{},linear{},angular{},contact{};unsigned points=0;
    unsigned selfPoints=0;Vec3 selfForce{};EntityIdentity peers[8]{};char peerNames[8][96]{};unsigned peerCount=0; };
struct Sample {float dt=0;bool after=false;unsigned kind=2,count=0;Part parts[9];};
Sample samples[limit*2];unsigned count=0;uint64_t epoch=0;EntityIdentity owner{};
struct Drive {HeldServoInput in;HeldServoOutput out;};
Drive drives[limit*2];unsigned driveCount=0;
bool enabled(){static const bool value=[](){wchar_t v[4]{};
    return GetEnvironmentVariableW(L"BUNKER_VR_WEAPON_TRACE754",v,4)==1&&v[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",v,4)==1&&v[0]==L'1';}();return value;}
}
void observePrivateWeaponDrive754(const HeldServoInput& in,const HeldServoOutput& out){
    using namespace weaponTrace754;
    if(!enabled()||!privatePhysicalRoundSourceFrame()||driveCount>=limit*2)return;
    // Only registered gun owners, never general props or loose ammunition.
    for(const auto& hold:gameplayHolds)if(hold.body==in.body&&hold.epoch==in.epoch)
        for(const auto& a:weaponAssemblies)if(a.committed&&a.identity==hold.semantic.entityID){
            drives[driveCount++]={in,out};return;
        }
}
void observePrivateWeaponStep754(void* world,float delta,bool after){
    using namespace weaponTrace754;
    if(!enabled()||!privatePhysicalRoundSourceFrame()||physicsDepth||destructionDepth||count>=limit*2)return;
    const auto* life=scriptLifecycle();if(!life)return;
    for(const auto& a:weaponAssemblies){
        if(a.world!=world||!weaponAssemblyLive(a))continue;
        if(count&&(epoch!=life->epoch||owner!=a.identity))return;
        epoch=life->epoch;owner=a.identity;
        if(!after)nominatePrivateSourceStepTrace(life->epoch,world,a.bodies[a.frame].wrapper,10+a.kind);
        const auto module=GetModuleHandleW(L"Newton.dll");
        const auto velocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
        const auto omega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
        const auto first=procedure<const void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
        const auto next=procedure<const void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
        const auto firstPoint=procedure<const void* (*)(const void*)>(module,"NewtonContactJointGetFirstContact");
        const auto nextPoint=procedure<const void* (*)(const void*,const void*)>(module,"NewtonContactJointGetNextContact");
        const auto material=procedure<const void* (*)(const void*)>(module,"NewtonContactGetMaterial");
        const auto force=procedure<void (*)(const void*,const void*,float*)>(module,"NewtonMaterialGetContactForce");
        const auto body0=procedure<const void* (*)(const void*)>(module,"NewtonJointGetBody0");
        const auto body1=procedure<const void* (*)(const void*)>(module,"NewtonJointGetBody1");
        if(!velocity||!omega||!first||!next||!firstPoint||!nextPoint||!material||!force||!body0||!body1)return;
        auto& s=samples[count++];s.dt=delta;s.after=after;s.kind=a.kind;s.count=a.count;
        for(unsigned i=0;i<a.count;++i){
            auto& p=s.parts[i];const auto raw=a.bodies[i].raw;float m[16]{},v[4]{},w[4]{};
            getBodyMatrix(raw,m);velocity(raw,v);omega(raw,w);
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)p.pose.m[4*r+c]=m[4*c+r];
            p.v={v[0],v[1],v[2]};p.w={w[0],w[1],w[2]};
            if(i!=a.frame)a.links[i].alignmentError(p.linear,p.angular);
            unsigned j=0;
            for(auto* joint=first(raw);joint&&j++<32;joint=next(raw,joint)){
                const auto peer=body0(joint)==raw?body1(joint):body0(joint);
                bool self=false;for(unsigned k=0;k<a.count;++k)self|=a.bodies[k].raw==peer;
                const auto wrapper=bodyData(peer);
                if(wrapper&&p.peerCount<8&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper))){
                    p.peers[p.peerCount]=copyEntityIdentity(static_cast<const unsigned char*>(wrapper)+0x30);
                    // Exact Bunker GetName140230cc0 returns wrapper+10. Same
                    // native32-byte string ABI used by validated ProbeName.
                    const auto* name=static_cast<const unsigned char*>(wrapper)+0x10;
                    size_t length=0,capacity=0;std::memcpy(&length,name+16,8);std::memcpy(&capacity,name+24,8);
                    const char* data=reinterpret_cast<const char*>(name);
                    if(capacity>15)std::memcpy(&data,name,8);
                    if(data&&length<=capacity&&capacity<4096)std::memcpy(p.peerNames[p.peerCount],data,std::min(length,size_t(95)));
                    ++p.peerCount;
                }
                for(auto* point=firstPoint(joint);point&&p.points<64;point=nextPoint(joint,point)){
                    auto* mat=material(point);if(!mat)break;float f[4]{};force(mat,raw,f);
                    p.contact=heldAdd(p.contact,{f[0],f[1],f[2]});++p.points;
                    if(self){++p.selfPoints;p.selfForce=heldAdd(p.selfForce,{f[0],f[1],f[2]});}
                }
            }
        }
        return;
    }
}
void flushPrivateWeaponStep754(){
    using namespace weaponTrace754;
    if(!count&&!driveCount)return;
    log("Weapon trace754: samples=%u drives=%u bounded=1 deferred=1",count,driveCount);
    const auto vec=[](std::ostringstream& s,const char* name,Vec3 v){s<<' '<<name<<'='<<v.x<<','<<v.y<<','<<v.z;};
    for(unsigned i=0;i<count;++i){const auto& s=samples[i];
        for(unsigned j=0;j<s.count;++j){const auto& p=s.parts[j];std::ostringstream t;t<<std::setprecision(9)<<"sample="<<i<<" after="<<s.after<<" dt="<<s.dt<<" part="<<j<<" contacts="<<p.points;
            vec(t,"position",heldPosition(p.pose));vec(t,"v",p.v);vec(t,"w",p.w);vec(t,"linear",p.linear);vec(t,"angular",p.angular);vec(t,"contact",p.contact);
            t<<" selfPoints="<<p.selfPoints;vec(t,"selfForce",p.selfForce);
            for(unsigned k=0;k<p.peerCount;++k)t<<" peer="<<unsigned(p.peers[k].bucket())<<','<<p.peers[k].words[1]<<','<<p.peers[k].words[2]<<" name="<<p.peerNames[k];
            log("Weapon trace754 part: %s",t.str().c_str());
        }
    }
    for(unsigned i=0;i<driveCount;++i){const auto& d=drives[i];std::ostringstream t;t<<std::setprecision(9)<<"sample="<<i<<" step="<<d.in.step<<" dt="<<d.in.dt<<" mass="<<d.in.mass;
        vec(t,"actual",heldPosition(d.in.physical));vec(t,"target",heldPosition(d.in.target));vec(t,"v",d.in.velocity);vec(t,"w",d.in.omega);vec(t,"force",d.out.force);vec(t,"torque",d.out.torque);
        log("Weapon trace754 drive: %s",t.str().c_str());
    }
    count=driveCount=0;epoch=0;owner={};
}
