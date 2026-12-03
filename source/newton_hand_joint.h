// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_solver_guard.h"
#include <windows.h>
#include <cstring>
#include <array>
#include <xmmintrin.h>
namespace bvr {
class NewtonHandJoint {
public:
    using DriveConditioner=bool (*)(const void*,float,const Matrix&,Vec3,Vec3,HandServoTarget&,HandServoRows&);
    static void setDriveConditioner(DriveConditioner value){driveConditioner=value;}
private:
    inline static DriveConditioner driveConditioner=nullptr;
    using Submit=void (*)(const void*,float,int);
    using Info=void (*)(const void*,void*);
    using TransformCallback=void (*)(const void*,const float*,int);
    struct Api {
        void* (*create)(void*,int,Submit,Info,void*,void*)=nullptr;
        void (*setData)(const void*,void*)=nullptr;
        void* (*getData)(const void*)=nullptr;
        const void* (*firstContact)(const void*)=nullptr;
        const void* (*nextContact)(const void*,const void*)=nullptr;
        int (*contactCount)(const void*)=nullptr;
        const void* (*jointBody0)(const void*)=nullptr;
        const void* (*jointBody1)(const void*)=nullptr;
        void* (*firstPoint)(const void*)=nullptr;
        void* (*nextPoint)(const void*,void*)=nullptr;
        void* (*pointMaterial)(const void*)=nullptr;
        void (*pointPositionNormal)(const void*,const void*,float*,float*)=nullptr;
        void (*getMatrix)(const void*,float*)=nullptr;
        void (*getVelocity)(const void*,float*)=nullptr;
        void (*getCOM)(const void*,float*)=nullptr;
        void (*getOmega)(const void*,float*)=nullptr;
        void (*getForce)(const void*,float*)=nullptr;
        void (*getTorque)(const void*,float*)=nullptr;
        void (*setMatrix)(const void*,const float*)=nullptr;
        void (*setVelocity)(const void*,const float*)=nullptr;
        void (*setOmega)(const void*,const float*)=nullptr;
        TransformCallback (*getTransformCallback)(const void*)=nullptr;
        void (*linear)(const void*,const float*,const float*,const float*)=nullptr;
        void (*angular)(const void*,float,const float*)=nullptr;
        void (*acceleration)(const void*,float)=nullptr;
        void (*minimum)(const void*,float)=nullptr;
        void (*maximum)(const void*,float)=nullptr;
        void (*stiffness)(const void*,float)=nullptr;
    };
    static Api api;
    inline static bool trapInvalid=false;
    template<class T>static bool load(HMODULE module,const char* name,T& output) {
        auto address=GetProcAddress(module,name);static_assert(sizeof(address)==sizeof(output));
        std::memcpy(&output,&address,sizeof(output));return address!=nullptr;
    }
    struct JointInfo {
        float attach0[16],attach1[16];
        float minLinear[3],maxLinear[3],minAngular[3],maxAngular[3];
        const void* body0;const void* body1;
    };
    static_assert(sizeof(JointInfo)==192);
    static void info(const void* joint,void* raw) {
        if(!raw)return;
        auto* record=static_cast<JointInfo*>(raw);*record={};
        for(unsigned i=0;i<4;++i)record->attach0[5*i]=record->attach1[5*i]=1;
        auto* self=static_cast<NewtonHandJoint*>(api.getData(joint));
        if(self&&self->joint==joint)record->body0=self->body;
    }
    static void submit(const void* joint,float delta,int) {
        auto* self=static_cast<NewtonHandJoint*>(api.getData(joint));
        if(!self||self->joint!=joint||!self->enabled||!self->body)return;
        if(trapInvalid)_mm_setcsr((_mm_getcsr()&~0x3fu)&~_MM_MASK_INVALID);
        self->lastSubmitDelta=delta;
        if(std::isfinite(delta))self->minimumSubmitDelta=std::min(self->minimumSubmitDelta,delta);
        float m[16]{},v[4]{},w[4]{};
        api.getMatrix(self->body,m);api.getVelocity(self->body,v);api.getOmega(self->body,w);
        Matrix pose;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[4*r+c]=m[4*c+r];
        float force[4]{},torque[4]{};
        api.getForce(self->body,force);api.getTorque(self->body,torque);
        const HandBodyState current{pose,{v[0],v[1],v[2]},{w[0],w[1],w[2]}};
        self->trace[self->traceCount++%16]={current,{force[0],force[1],force[2]},
            {torque[0],torque[1],torque[2]},delta,self->mode};
        float localCOM[4]{};api.getCOM(self->body,localCOM);
        Matrix massPose;HandServoTarget massTarget;HandServoRows rows;
        if(!handServoMassFrames(pose,self->target,{localCOM[0],localCOM[1],localCOM[2]},massPose,massTarget)||
           !handServoRows(massPose,{v[0],v[1],v[2]},{w[0],w[1],w[2]},massTarget,self->mode,rows)) {
            self->rejectedState={pose,{v[0],v[1],v[2]},{w[0],w[1],w[2]}};
            self->rejectedDelta=delta;
            ++self->failures;return;
        }
        if(driveConditioner)driveConditioner(self->body,delta,massPose,{v[0],v[1],v[2]},
            {w[0],w[1],w[2]},massTarget,rows);
        const float p0[]{massPose.m[3],massPose.m[7],massPose.m[11],0};
        const float p1[]{massTarget.pose.m[3],massTarget.pose.m[7],massTarget.pose.m[11],0};
        const float axes[3][4]{{1,0,0,0},{0,1,0,0},{0,0,1,0}};
        const float linear[]{rows.linearAcceleration.x,rows.linearAcceleration.y,rows.linearAcceleration.z};
        const float angular[]{rows.angularAcceleration.x,rows.angularAcceleration.y,rows.angularAcceleration.z};
        const float error[]{rows.rotationError.x,rows.rotationError.y,rows.rotationError.z};
        for(unsigned a=0;a<3;++a) {
            api.linear(joint,p0,p1,axes[a]);api.acceleration(joint,linear[a]);
            api.minimum(joint,-rows.law.linear.force);api.maximum(joint,rows.law.linear.force);api.stiffness(joint,rows.law.linear.stiffness);
        }
        for(unsigned a=0;a<3;++a) {
            api.angular(joint,error[a],axes[a]);api.acceleration(joint,angular[a]);
            api.minimum(joint,-rows.law.angular.force);api.maximum(joint,rows.law.angular.force);api.stiffness(joint,rows.law.angular.stiffness);
        }
        ++self->submissions;
    }
public:
    static void diagnoseInvalidArithmetic(bool enabled){trapInvalid=enabled;}
    NewtonHandJoint()=default;
    NewtonHandJoint(const NewtonHandJoint&)=delete;
    NewtonHandJoint& operator=(const NewtonHandJoint&)=delete;
    static bool initialize(HMODULE module) {
        Api next;
        if(!load(module,"NewtonConstraintCreateUserJoint",next.create)||!load(module,"NewtonJointSetUserData",next.setData)||
           !load(module,"NewtonJointGetUserData",next.getData)||!load(module,"NewtonBodyGetMatrix",next.getMatrix)||
           !load(module,"NewtonBodyGetVelocity",next.getVelocity)||!load(module,"NewtonBodyGetCentreOfMass",next.getCOM)||!load(module,"NewtonBodyGetOmega",next.getOmega)||
           !load(module,"NewtonBodyGetForce",next.getForce)||!load(module,"NewtonBodyGetTorque",next.getTorque)||
           !load(module,"NewtonBodyGetFirstContactJoint",next.firstContact)||
           !load(module,"NewtonBodyGetNextContactJoint",next.nextContact)||
           !load(module,"NewtonContactJointGetContactCount",next.contactCount)||
           !load(module,"NewtonJointGetBody0",next.jointBody0)||!load(module,"NewtonJointGetBody1",next.jointBody1)||
           !load(module,"NewtonContactJointGetFirstContact",next.firstPoint)||
           !load(module,"NewtonContactJointGetNextContact",next.nextPoint)||
           !load(module,"NewtonContactGetMaterial",next.pointMaterial)||
           !load(module,"NewtonMaterialGetContactPositionAndNormal",next.pointPositionNormal)||
           !load(module,"NewtonUserJointAddLinearRow",next.linear)||!load(module,"NewtonUserJointAddAngularRow",next.angular)||
           !load(module,"NewtonUserJointSetRowAcceleration",next.acceleration)||!load(module,"NewtonUserJointSetRowMinimumFriction",next.minimum)||
           !load(module,"NewtonUserJointSetRowMaximumFriction",next.maximum)||!load(module,"NewtonUserJointSetRowStiffness",next.stiffness)||
           !load(module,"NewtonBodySetMatrix",next.setMatrix)||!load(module,"NewtonBodySetVelocity",next.setVelocity)||
           !load(module,"NewtonBodySetOmega",next.setOmega)||!load(module,"NewtonBodyGetTransformCallback",next.getTransformCallback))return false;
        api=next;return true;
    }
    bool attach(void* world,void* nativeBody) {
        if(joint||!world||!nativeBody||!api.create)return false;
        body=nativeBody;enabled=false;submissions=failures=traceCount=0;guard.reset();minimumSubmitDelta=1;lastSubmitDelta=0;
        joint=api.create(world,6,submit,info,body,nullptr);
        if(!joint){body=nullptr;return false;}
        api.setData(joint,this);return true;
    }
    bool drive(const HandServoTarget& value,HandServoMode law) {
        if(!joint||!rigidMatrix(value.pose)||!finite(value.velocity)||!finite(value.omega)){enabled=false;return false;}
        target=value;mode=law;enabled=true;return true;
    }
    void park(){enabled=false;}
    // Read only on the physics owner thread outside NewtonUpdate. Never retain
    // manifold/body pointers across world updates or destruction. Positive
    // manifolds alone represent contact; cached zero-point joints do not.
    template<class Visitor> void visitContacts(Visitor&& visitor) const {
        if(!body||!joint)return;
        for(const void* contact=api.firstContact(body);contact;contact=api.nextContact(body,contact)) {
            const int count=api.contactCount(contact);if(count<=0)continue;
            const void* a=api.jointBody0(contact);const void* b=api.jointBody1(contact);
            const void* other=a==body?b:b==body?a:nullptr;
            if(other)visitor(other,count);
        }
    }
    bool hasContact() const {
        bool found=false;visitContacts([&](const void*,int){found=true;});return found;
    }
    struct ContactPoint {const void* other=nullptr;Vec3 position{},normal{};};
    using ContactPoints=std::array<ContactPoint,128>;
    struct ContactSnapshotStatus {unsigned reason=0,joints=0,points=0;int expected=0;};
    // Read only after the OUTER native world update. Results are borrowed body
    // identities, not grab authority, and cannot survive an update/destructor.
    // Bunker Newton 2.36 export ABI is independently checked in
    // audit/newton-contact-exports.txt (float3 outputs; explicit body normal).
    // Build a complete bounded snapshot before publishing any points. A
    // truncated manifold must never silently select a different grab target.
    bool snapshotContactPoints(ContactPoints& out,unsigned& count,ContactSnapshotStatus* observation=nullptr) const {
        count=0;
        ContactSnapshotStatus status;
        const auto fail=[&](unsigned reason){status.reason=reason;if(observation)*observation=status;return false;};
        if(!body||!joint)return fail(1);
        ContactPoints pending{};unsigned total=0,joints=0;
        for(const void* contact=api.firstContact(body);contact;contact=api.nextContact(body,contact)) {
            status.joints=++joints;if(joints>128)return fail(2);
            const int expected=api.contactCount(contact);
            status.expected=expected;status.points=total;
            if(expected<0)return fail(3);
            if(unsigned(expected)>pending.size()-total)return fail(4);
            if(!expected)continue;
            const void* a=api.jointBody0(contact);const void* b=api.jointBody1(contact);
            const void* other=a==body?b:b==body?a:nullptr;
            if(!other||other==body)return fail(5);
            unsigned observed=0;
            for(void* point=api.firstPoint(contact);point;point=api.nextPoint(contact,point)) {
                if(observed++>=unsigned(expected))return fail(6);
                void* material=api.pointMaterial(point);if(!material)return fail(7);
                float p[3]{},n[3]{};api.pointPositionNormal(material,body,p,n);
                const Vec3 position{p[0],p[1],p[2]},normal{n[0],n[1],n[2]};
                if(!finite(position)||!finite(normal)||std::fabs(dot(normal,normal)-1.f)>.01f)return fail(8);
                pending[total++]={other,position,normal};
            }
            if(observed!=unsigned(expected))return fail(9);
        }
        out=pending;count=total;status.points=total;if(observation)*observation=status;return true;
    }
    void abortStep(){park();guard.reset();}
    void zeroMotion() {
        if(!body)return;
        const float zero[4]{};api.setVelocity(body,zero);api.setOmega(body,zero);
    }
    void resumeMotion(Vec3 velocity,Vec3 omega,bool linear,bool angular) {
        if(!body||!joint||!finite(velocity)||!finite(omega))return;
        velocity=servoClampLength(velocity,5);omega=servoClampLength(omega,12);
        const float v[4]{velocity.x,velocity.y,velocity.z,0},w[4]{omega.x,omega.y,omega.z,0};
        if(linear)api.setVelocity(body,v);
        if(angular)api.setOmega(body,w);
    }
    bool snapshot(HandBodyState& out) const {
        if(!body||!joint)return false;
        float m[16]{},v[4]{},w[4]{};api.getMatrix(body,m);api.getVelocity(body,v);api.getOmega(body,w);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)out.pose.m[4*r+c]=m[4*c+r];
        out.velocity={v[0],v[1],v[2]};out.omega={w[0],w[1],w[2]};return true;
    }
    // Owner-thread value snapshot. Newton linear velocity is at mass centre;
    // the visible hand origin need not coincide with that centre.
    bool motionAtPoint(Vec3 point,Vec3& velocity,Vec3& omega)const {
        velocity=omega={};HandBodyState state;float local[4]{};
        if(!finite(point)||!snapshot(state)||!rigidMatrix(state.pose)||!finite(state.velocity)||!finite(state.omega))return false;
        api.getCOM(body,local);
        const Vec3 centre=transform(state.pose,{local[0],local[1],local[2]});
        omega=state.omega;const Vec3 spin=cross(omega,subtract(point,centre));
        velocity={state.velocity.x+spin.x,state.velocity.y+spin.y,state.velocity.z+spin.z};
        return finite(velocity)&&finite(omega);
    }
    bool beginStep(uint64_t epoch,uint64_t step) {
        HandBodyState state,bounded;
        if(!snapshot(state)||!guard.begin(epoch,reinterpret_cast<uintptr_t>(body),step,state,bounded)){park();return false;}
        apply(bounded,false);return true;
    }
    bool finishStep(uint64_t epoch,uint64_t step,HandSolverDecision& decision) {
        HandBodyState state;
        if(!snapshot(state)||!guard.finish(epoch,reinterpret_cast<uintptr_t>(body),step,state,decision)){park();return false;}
        apply(decision.state,decision.rollback);
        if(decision.rollback)park();
        return true;
    }
    // Owner-thread release only, after the complete replacement location has
    // been collision-checked. Visible HPL state follows the same native callback.
    bool relocateReleased(const HandBodyState& state) {
        if(!body||!joint||!rigidMatrix(state.pose)||!finite(state.velocity)||!finite(state.omega))return false;
        HandBodyState before;if(!snapshot(before))return false;
        park();apply(state,true);guard.reset();
        HandBodyState observed;
        if(snapshot(observed)&&rigidMatrix(observed.pose)&&
           std::fabs(observed.pose.m[3]-state.pose.m[3])<.00001f&&
           std::fabs(observed.pose.m[7]-state.pose.m[7])<.00001f&&
           std::fabs(observed.pose.m[11]-state.pose.m[11])<.00001f)return true;
        apply(before,true);return false;
    }
    // Owner-thread, after an accepted finishStep: a corrected pose for the
    // same body (SOMA S26AG surface guard), through the native transform
    // callback so the HPL wrapper and graph follow.
    bool correctPose(const HandBodyState& state) {
        if(!body||!joint||!rigidMatrix(state.pose)||!finite(state.velocity)||!finite(state.omega))return false;
        apply(state,true);return true;
    }
    // Native body/world destruction owns joint destruction. Call before it,
    // never destroy this same joint a second time or touch a retired body.
    void forget(){joint=nullptr;body=nullptr;enabled=false;guard.reset();}
    unsigned rowsSubmitted()const{return submissions*6;}
    unsigned rejectedSubmissions()const{return failures;}
    const HandBodyState& lastRejectedState()const{return rejectedState;}
    float lastDelta()const{return lastSubmitDelta;}
    float minimumDelta()const{return minimumSubmitDelta;}
    float failedDelta()const{return rejectedDelta;}
    template<class Visitor>void visitRecentSubsteps(Visitor&& visitor)const {
        const unsigned count=std::min(traceCount,16u),begin=traceCount-count;
        for(unsigned i=0;i<count;++i) {
            const auto& sample=trace[(begin+i)%16];
            visitor(begin+i,sample.body,sample.force,sample.torque,sample.delta,sample.mode);
        }
    }
private:
    void apply(const HandBodyState& state,bool restorePose) {
        if(restorePose) {
            float m[16];for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m[4*r+c]=state.pose.m[4*c+r];
            api.setMatrix(body,m);
            // Native HPL transform callback updates the wrapper and graph. A
            // standalone Newton fixture has no callback; HPL creation verifies it.
            auto callback=api.getTransformCallback(body);if(callback)callback(body,m,0);
        }
        float v[4]{state.velocity.x,state.velocity.y,state.velocity.z,0},w[4]{state.omega.x,state.omega.y,state.omega.z,0};
        float oldV[4]{},oldW[4]{};api.getVelocity(body,oldV);api.getOmega(body,oldW);
        // Unchanged setters can wake a sleeping Newton body. Apply only actual
        // clamping/recovery changes, preserving the reference's idle sleep.
        if(restorePose||v[0]!=oldV[0]||v[1]!=oldV[1]||v[2]!=oldV[2])api.setVelocity(body,v);
        if(restorePose||w[0]!=oldW[0]||w[1]!=oldW[1]||w[2]!=oldW[2])api.setOmega(body,w);
    }
    void* joint=nullptr;void* body=nullptr;
    HandServoTarget target{};
    HandServoMode mode=HandServoMode::Free;
    bool enabled=false;
    unsigned submissions=0,failures=0;
    HandSolverGuard guard;
    HandBodyState rejectedState{};
    float lastSubmitDelta=0,minimumSubmitDelta=1,rejectedDelta=0;
    struct Substep {HandBodyState body;Vec3 force,torque;float delta;HandServoMode mode;};
    Substep trace[16]{};unsigned traceCount=0;
};
inline NewtonHandJoint::Api NewtonHandJoint::api{};
}
