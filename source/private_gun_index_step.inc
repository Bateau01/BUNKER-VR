// SPDX-License-Identifier: GPL-3.0-or-later
// Private, bounded owner-thread recorder. Capture before the solver guard can
// restore a pose or clear contacts. No borrowed native objects survive capture.
struct GunIndexStepDiagnosticCapture {
    HandBodyState raw{};
    float properties[8]{};
    struct Contact {uintptr_t wrapper=0,owner=0;int shape=-1;float mass=0;Vec3 point{},normal{};} contacts[8];
    unsigned count=0,total=0;
    bool state=false,contactSnapshot=false;
};
GunIndexStepDiagnosticCapture gunIndexStepCaptures[2];
unsigned gunIndexStepReports=0;
bool gunIndexStepDiagnostic() {
    static const bool enabled=[] {
        wchar_t flag[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_GUN_INDEX_INPUT_PROBE",flag,4)==1&&flag[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1';
    }();
    return enabled&&gunIndexStepReports<8;
}
void captureGunIndexStep(unsigned side,const HandBodyLease& lease) {
    auto& out=gunIndexStepCaptures[side];out={};
    out.state=handJoints[side].snapshot(out.raw);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    auto* raw=field<void*>(reinterpret_cast<void*>(lease.body),0x2b8);
    if(getMass)getMass(raw,out.properties,out.properties+1,out.properties+2,out.properties+3);
    if(getCOM)getCOM(raw,out.properties+4);
    NewtonHandJoint::ContactPoints points;unsigned count=0;
    out.contactSnapshot=handJoints[side].snapshotContactPoints(points,count);out.total=count;
    auto* world=reinterpret_cast<void*>(lease.world);
    for(unsigned i=0;i<count&&out.count<8;++i) {
        const auto& point=points[i];auto& contact=out.contacts[out.count++];
        contact.point=point.position;contact.normal=point.normal;
        auto* wrapper=bodyData(point.other);
        if(!wrapper||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper))||
           field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2b8)!=point.other)continue;
        contact.wrapper=reinterpret_cast<uintptr_t>(wrapper);
        contact.owner=reinterpret_cast<uintptr_t>(reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(wrapper));
        contact.mass=field<float>(wrapper,0x2e0);
        auto* shape=field<void*>(wrapper,0x130);
        if(shape&&worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape)))contact.shape=field<int>(shape,0x1c);
    }
}
void reportGunIndexStep(unsigned side,const HandBodyLease& lease,uint64_t step,float delta,const HandBodyState& before) {
    ++gunIndexStepReports;const auto& capture=gunIndexStepCaptures[side];
    log("Native gun step failure: sample=%u side=%u id=%llu step=%llu dt=%g state=%d contactSnapshot=%d contacts=%u mode=%u targetAge=%llu mass=%g inertia=(%g,%g,%g) com=(%g,%g,%g)",
        gunIndexStepReports,side,static_cast<unsigned long long>(lease.id),static_cast<unsigned long long>(step),delta,
        capture.state,capture.contactSnapshot,capture.total,static_cast<unsigned>(handModes[side]),
        targetTicks[side]?static_cast<unsigned long long>(GetTickCount64()-targetTicks[side]):0,
        capture.properties[0],capture.properties[1],capture.properties[2],capture.properties[3],capture.properties[4],capture.properties[5],capture.properties[6]);
    auto state=[&](const char* name,const HandBodyState& value) {
        log("Native gun step state: sample=%u phase=%s p=(%g,%g,%g) v=(%g,%g,%g) w=(%g,%g,%g) R=(%g,%g,%g;%g,%g,%g;%g,%g,%g)",
            gunIndexStepReports,name,value.pose.m[3],value.pose.m[7],value.pose.m[11],value.velocity.x,value.velocity.y,value.velocity.z,
            value.omega.x,value.omega.y,value.omega.z,value.pose.m[0],value.pose.m[1],value.pose.m[2],value.pose.m[4],value.pose.m[5],value.pose.m[6],value.pose.m[8],value.pose.m[9],value.pose.m[10]);
    };
    state("before",before);state("raw",capture.raw);state("target",{handRequests[side].target,{},{}});
    for(unsigned i=0;i<capture.count;++i) {
        const auto& c=capture.contacts[i];
        log("Native gun step contact: sample=%u wrapper=%p owner=%p kind=%d mass=%g p=(%g,%g,%g) n=(%g,%g,%g)",
            gunIndexStepReports,reinterpret_cast<void*>(c.wrapper),reinterpret_cast<void*>(c.owner),c.shape,c.mass,
            c.point.x,c.point.y,c.point.z,c.normal.x,c.normal.y,c.normal.z);
    }
    unsigned visited=0;handJoints[side].visitRecentSubsteps([&](unsigned index,const HandBodyState& body,Vec3 force,Vec3 torque,float dt,HandServoMode mode) {
        if(++visited<=12)return;
        log("Native gun step servo: sample=%u substep=%u dt=%g mode=%u p=(%g,%g,%g) v=(%g,%g,%g) w=(%g,%g,%g) f=(%g,%g,%g) t=(%g,%g,%g)",
            gunIndexStepReports,index,dt,static_cast<unsigned>(mode),body.pose.m[3],body.pose.m[7],body.pose.m[11],body.velocity.x,body.velocity.y,body.velocity.z,
            body.omega.x,body.omega.y,body.omega.z,force.x,force.y,force.z,torque.x,torque.y,torque.z);
    });
}
