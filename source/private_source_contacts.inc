// SPDX-License-Identifier: GPL-3.0-or-later
// Explicit isolated source observer. Called only after the existing canonical
// source/world/shape validation, outside native physics/destruction. Public
// getters observe a post-update contact cache, not current solver admission.
// All engine/native pointers remain local to this synchronous owner call.
void observePrivateSourceContacts(uint64_t epoch,void* world,void* wrapper,const void* raw,const void* rayFloor,
                                  unsigned profile,float gap) {
    if(!privatePhysicalRoundSourceFrame()||physicsDepth||destructionDepth||!std::isfinite(gap))return;
    nominatePrivateSourceStepTrace(epoch,world,wrapper,profile);
    // Diagnostic717: retain the validated nomination for native integration
    // snapshots without the much heavier contact-manifold enumeration/logging.
    // Both flags are private-fixture opt-ins; normal contact diagnostics retain
    // their original behavior and production execution cannot enter this path.

    if(gap>.3f||gap<-.15f)return;
    struct Counter {uint64_t epoch=0;EntityIdentity body{};unsigned samples=0;};static Counter counter;
    const auto identity=copyEntityIdentity(static_cast<unsigned char*>(wrapper)+0x30);
    if(counter.epoch!=epoch||counter.body!=identity)counter={epoch,identity,0};
    if(counter.samples>=320)return;
    const unsigned sample=++counter.samples;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto first=procedure<const void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
    const auto next=procedure<const void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
    const auto count=procedure<int (*)(const void*)>(module,"NewtonContactJointGetContactCount");
    const auto body0=procedure<const void* (*)(const void*)>(module,"NewtonJointGetBody0");
    const auto body1=procedure<const void* (*)(const void*)>(module,"NewtonJointGetBody1");
    const auto firstPoint=procedure<const void* (*)(const void*)>(module,"NewtonContactJointGetFirstContact");
    const auto nextPoint=procedure<const void* (*)(const void*,const void*)>(module,"NewtonContactJointGetNextContact");
    const auto material=procedure<const void* (*)(const void*)>(module,"NewtonContactGetMaterial");
    const auto position=procedure<void (*)(const void*,const void*,float*,float*)>(module,"NewtonMaterialGetContactPositionAndNormal");
    const auto force=procedure<void (*)(const void*,const void*,float*)>(module,"NewtonMaterialGetContactForce");
    const auto mass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto userID=procedure<unsigned (*)(const void*)>(module,"NewtonCollisionGetUserID");
    if(!first||!next||!count||!body0||!body1||!firstPoint||!nextPoint||!material||!position||!force||!mass||!userID)return;
    float reportedMass=0,requested[3]{};mass(raw,&reportedMass,&requested[0],&requested[1],&requested[2]);
    const auto actual=field<Vec3>(const_cast<void*>(raw),0x150),inverse=field<Vec3>(const_cast<void*>(raw),0x160);
    const auto actualMass=field<float>(const_cast<void*>(raw),0x15c);Vec3 validated;
    const bool inertiaValid=newton236SolverInertia(reportedMass,{requested[0],requested[1],requested[2]},actualMass,actual,inverse,validated);
    log("Private source contact sample: sample=%u epoch=%llu profile=%u gap=%.9g inertiaValid=%d actualMass=%.9g actualI=(%.9g,%.9g,%.9g) inverseI=(%.9g,%.9g,%.9g)",
        sample,static_cast<unsigned long long>(epoch),profile,gap,inertiaValid,actualMass,actual.x,actual.y,actual.z,inverse.x,inverse.y,inverse.z);
    unsigned joints=0,points=0;bool valid=true,truncated=false;
    const void* joint=first(raw);
    for(;joint&&joints<64;joint=next(raw,joint)) {
        const auto a=body0(joint),b=body1(joint);const auto peer=a==raw?b:(b==raw?a:nullptr);
        const int contacts=count(joint);
        if(!peer||contacts<0||contacts>128){valid=false;break;}
        const auto* peerWrapper=bodyData(peer);EntityIdentity peerID{};
        const bool peerLive=peerWrapper&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(peerWrapper))&&
            field<void*>(const_cast<void*>(peerWrapper),0x128)==world&&field<const void*>(const_cast<void*>(peerWrapper),0x2b8)==peer;
        if(peerLive)peerID=copyEntityIdentity(static_cast<const unsigned char*>(peerWrapper)+0x30);
        float peerMass=0,ix=0,iy=0,iz=0;mass(peer,&peerMass,&ix,&iy,&iz);
        const auto collision=bodyCollision(peer);
        if(peerLive && sample<=24){
            for(unsigned side=0;side<2;++side){
                const auto* hand=bodyLeases.find(bodyLeases.at(side));
                if(!hand||hand->epoch!=epoch||hand->world!=reinterpret_cast<uintptr_t>(world)||
                   hand->body!=reinterpret_cast<uintptr_t>(peerWrapper))continue;
                log("Source peer hand573: sample=%u joint=%u side=%u ticket=%llu revision=%llu held=%llu tool=%u weaponReady=%d warmed=%d",
                    sample,joints,side,static_cast<unsigned long long>(hand->id),static_cast<unsigned long long>(hand->revision),
                    static_cast<unsigned long long>(gameplayHolds[side].body),unsigned(gameplayHolds[side].inventoryTool),readyRevolverHand(side),hand->warmed);
            }
        }
        if(peerLive&&peer!=rayFloor&&peerMass==0)capturePrivateSourceContactPeer(epoch,world,raw,rayFloor,peer,peerID,profile,sample);
        log("Private source contact identity: sample=%u joint=%u address=%p source=%p peer=%p",sample,joints,joint,raw,peer);
        log("Private source contact joint: sample=%u joint=%u count=%d rayFloor=%d peerLive=%d peerID=%u,%u,%u peerMass=%.9g collisionID=%u",
            sample,joints,contacts,peer==rayFloor,peerLive,unsigned(peerID.bucket()),peerID.words[1],peerID.words[2],peerMass,collision?userID(collision):UINT32_MAX);
        unsigned seen=0;
        for(const void* point=firstPoint(joint);point&&seen<128;point=nextPoint(joint,point)) {
            const auto value=material(point);if(!value){valid=false;break;}
            float p[4]{},n[4]{},f[4]{};position(value,raw,p,n);force(value,raw,f);
            if(!finite({p[0],p[1],p[2]})||!finite({n[0],n[1],n[2]})||!finite({f[0],f[1],f[2]})){valid=false;break;}
            log("Private source contact point: sample=%u joint=%u point=%u position=(%.9g,%.9g,%.9g) normal=(%.9g,%.9g,%.9g) force=(%.9g,%.9g,%.9g)",
                sample,joints,seen,p[0],p[1],p[2],n[0],n[1],n[2],f[0],f[1],f[2]);
            ++seen;++points;
        }
        if(seen!=unsigned(contacts))valid=false;
        ++joints;
        if(!valid)break;
    }
    truncated=joint&&joints==64;
    log("Private source contact summary: sample=%u joints=%u points=%u valid=%d truncated=%d",sample,joints,points,valid,truncated);
}
