// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_servo.h"
#include "weapon_geometry.h"
#include "camera_lease.h"
#include <windows.h>
#include <cstring>
namespace bvr {
// Internal attachment between a registered gun part and its frame. The host
// validates current-world ownership and keeps this object at a
// stable address until both bodies/world have retired. No HPL reference is
// read by a Newton worker, and no tracking pose or body setter drives the gun.
class NewtonWeaponJoint {
    using Submit=void (*)(const void*,float,int);
    using Info=void (*)(const void*,void*);
    using Destructor=void (*)(const void*);
    struct Api {
        void* (*create)(void*,int,Submit,Info,void*,void*)=nullptr;
        void (*destroy)(void*,void*)=nullptr;
        void (*setData)(const void*,void*)=nullptr;
        void* (*getData)(const void*)=nullptr;
        void (*setDestructor)(const void*,Destructor)=nullptr;
        void (*setCollision)(const void*,int)=nullptr;
        void (*getMatrix)(const void*,float*)=nullptr;
        void* (*getWorld)(const void*)=nullptr;
        void (*getMass)(const void*,float*,float*,float*,float*)=nullptr;
        void (*getCenter)(const void*,float*)=nullptr;
        void (*linear)(const void*,const float*,const float*,const float*)=nullptr;
        void (*angular)(const void*,float,const float*)=nullptr;
        void (*springDamper)(const void*,float,float)=nullptr;
        void (*minimum)(const void*,float)=nullptr;
        void (*maximum)(const void*,float)=nullptr;
        int (*getAutoSleep)(const void*)=nullptr;
        void (*setAutoSleep)(const void*,int)=nullptr;
        void (*setFreeze)(const void*,int)=nullptr;
        void (*stiffness)(const void*,float)=nullptr;
    };
    static Api api;
    struct JointInfo {
        float attach0[16]{},attach1[16]{};
        float minLinear[3]{},maxLinear[3]{},minAngular[3]{},maxAngular[3]{};
        const void* body0=nullptr;const void* body1=nullptr;
    };
    static_assert(sizeof(JointInfo)==192);
    template<class T>static bool load(HMODULE module,const char* name,T& output){
        const auto address=GetProcAddress(module,name);static_assert(sizeof(address)==sizeof(output));
        std::memcpy(&output,&address,sizeof(output));return address!=nullptr;
    }
    static void transpose(const Matrix& source,float* out){
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)out[r*4+c]=source.m[c*4+r];
    }
    static bool bodyPose(const void* body,Matrix& pose){
        float native[16]{};api.getMatrix(body,native);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=native[c*4+r];
        return rigidMatrix(pose);
    }
    static bool dynamicBodyInWorld(const void* body,const void* expectedWorld){
        // Host must prove lifetime before calling this. GetMassMatrix maps
        // native infinite/static mass to zero. User-mesh contact proxies are
        // static even after SetMassMatrix and must never anchor a held gun.
        if(api.getWorld(body)!=expectedWorld)return false;
        float mass=0,ix=0,iy=0,iz=0;
        api.getMass(body,&mass,&ix,&iy,&iz);
        return std::isfinite(mass)&&mass>0&&std::isfinite(ix)&&ix>0&&
            std::isfinite(iy)&&iy>0&&std::isfinite(iz)&&iz>0;
    }
    static void information(const void* joint,void* raw){
        if(!raw)return;
        auto& out=*static_cast<JointInfo*>(raw);out={};
        auto* self=static_cast<NewtonWeaponJoint*>(api.getData(joint));
        if(!self||self->joint!=joint)return;
        transpose(self->childFrame,out.attach0);transpose(self->parentFrame,out.attach1);
        out.body0=self->child;out.body1=self->parent;
    }
    static void destroyed(const void* native){
        auto* self=static_cast<NewtonWeaponJoint*>(api.getData(native));
        if(!self||self->joint!=native)return; // Old-world callback cannot retire a newer attachment.
        self->joint=self->world=self->child=self->parent=nullptr;
        self->wakePending=false;
        ++self->retirements;
    }
    static void submit(const void* joint,float delta,int){
        auto* self=static_cast<NewtonWeaponJoint*>(api.getData(joint));
        if(!self||self->joint!=joint||!self->child||!self->parent)return;
        if(!std::isfinite(delta)||delta<=0||delta>.1f){++self->rejected;return;}
        self->lastDelta=delta;
        Matrix childPose,parentPose;
        if(!bodyPose(self->child,childPose)||!bodyPose(self->parent,parentPose)){++self->rejected;return;}
        const Matrix a=multiply(childPose,self->childFrame),b=multiply(parentPose,self->parentFrame);
        const Vec3 error=handRotationError(a,b);
        if(!rigidMatrix(a)||!rigidMatrix(b)||!finite(error)){++self->rejected;return;}
        const float pointA[4]{a.m[3],a.m[7],a.m[11],0},pointB[4]{b.m[3],b.m[7],b.m[11],0};
        // Shipped native rows calculate relative velocities and lever arms
        // for BOTH bodies. Mark their native1500/100 spring law as a motor:
        // gameplay solver2 otherwise substitutes a much slower nonmotor law.
        // This is local to weapon attachments; world/hand/native joints retain
        // their settings. See weapon-motor-impact265 and matched reproduction.
        if(self->bore){
            // Four transverse rows. Translation along the bore and roll are
            // unconstrained. Newton solves the rows together with solid contact.
            const Vec3 ax{b.m[0],b.m[4],b.m[8]};
            const float separation=dot(subtract({a.m[3],a.m[7],a.m[11]},{b.m[3],b.m[7],b.m[11]}),ax);
            for(float x:{-.012f,-.037f}){
                const auto childPoint=transform(a,{x,0,0}),parentPoint=transform(b,{x+separation,0,0});
                const float pa[4]{childPoint.x,childPoint.y,childPoint.z,0},pb[4]{parentPoint.x,parentPoint.y,parentPoint.z,0};
                for(unsigned axis:{1u,2u}){
                    const float n[4]{b.m[axis],b.m[4+axis],b.m[8+axis],0};
                    api.linear(joint,pa,pb,n);
                    api.minimum(joint,-.6f);api.maximum(joint,.6f);
                }
            }
            ++self->submissions;
            return;
        }
        // SOMA H57.55CF/CH brace port (1134 headset report: the pump slide was
        // pushed off its rail by a free hand). A spring row lets hand force
        // stretch the part by F/(m*1500); a braced fore-end instead solves
        // its two rail-transverse rows as hard bilateral rows (stiffness 1,
        // no spring override). Travel along the rail keeps the authored motor
        // law, so pump targets, detents and native script effects are unchanged.
        if(self->sliding){
            const Vec3 rail=rotateVector(parentPose,self->railAxis);
            const Vec3 basis=std::fabs(rail.x)<.8f?Vec3{1,0,0}:Vec3{0,1,0};
            Vec3 u=cross(rail,basis);if(!unit(u)){++self->rejected;return;}
            const Vec3 start=transform(parentPose,self->railStart);
            const float p[4]{start.x,start.y,start.z,0};
            for(Vec3 n:{u,cross(rail,u)}){
                const float direction[4]{n.x,n.y,n.z,0};
                api.linear(joint,pointA,p,direction);
                if(self->braced)api.stiffness(joint,1.f);else api.springDamper(joint,1500.f,100.f);
            }
            const float axial=dot(subtract({pointA[0],pointA[1],pointA[2]},start),rail);
            if(axial<0||axial>self->railLength){
                const float limit=axial<0?0:self->railLength;
                const float end[4]{p[0]+rail.x*limit,p[1]+rail.y*limit,p[2]+rail.z*limit,0};
                const float direction[4]{rail.x,rail.y,rail.z,0};
                api.linear(joint,pointA,end,direction);api.springDamper(joint,1500.f,100.f);
                if(axial<0)api.minimum(joint,0);else api.maximum(joint,0);
            }
        }else if(self->rigid){
            // R36 (user on 1404: "remove the soft spring that causes the shotgun pump slide to
            // displace ... have it permanently adhered to the shotgun as one unit, still retaining
            // the animated bone"): every row is a hard bilateral row (stiffness 1, no spring law);
            // the commanded relative pose (the bone animation) is the only freedom. R18d found
            // hard rows slow to recover a large error under the gameplay solver; since R35 the
            // parts are also placed exactly at the command after every outer step.
            for(unsigned axis=0;axis<3;++axis){
                const Vec3 n{b.m[axis],b.m[4+axis],b.m[8+axis]};
                const float direction[4]{n.x,n.y,n.z,0};
                api.linear(joint,pointA,pointB,direction);
                api.stiffness(joint,1.f);
            }
        }else if(self->braced){
            const Vec3 rail=rotateVector(parentPose,self->braceAxis);
            const Vec3 basis=std::fabs(rail.x)<.8f?Vec3{1,0,0}:Vec3{0,1,0};
            Vec3 u=cross(rail,basis);if(!unit(u)){++self->rejected;return;}
            const Vec3 rows[3]{u,cross(rail,u),rail};
            // R15 (1173 headset: "the shotgun pump slide still constantly
            // displaces"): with no hand on the pump (sliding set only while a
            // hand grips it), the rail row was a 1500/100 spring, so the gun's
            // own acceleration slid the fore-end by a/1500 (1-3 cm swinging),
            // around the 4 cm closed limit that gates firing, dry-fire and the
            // holster. The un-gripped fore-end now holds its target (the
            // authored motor law: script rack position, detents) as rigidly
            // as the transverse rows; a gripped pump keeps its rail travel.
            // R18d (1180 report #12a, history world:Shotgun:0:handle:move): the
            // hard rows used the solver's slow non-motor law. Seating the gun in
            // Henri's grip threw the slide 2.5 cm off its target and it took over
            // a second to return. These rows now use the motor spring law (the
            // solver path the comment above relies on), stiff and damped by the
            // step: the implicit spring then removes most of the error per step.
            const float stiff=braceSpring,damp=braceSpring*delta;
            for(unsigned row=0;row<3;++row){
                const float direction[4]{rows[row].x,rows[row].y,rows[row].z,0};
                api.linear(joint,pointA,pointB,direction);
                api.springDamper(joint,stiff,damp);
            }
        }else for(unsigned axis=0;axis<3;++axis){
            const Vec3 n{b.m[axis],b.m[4+axis],b.m[8+axis]};
            const float direction[4]{n.x,n.y,n.z,0};
            api.linear(joint,pointA,pointB,direction);
            api.springDamper(joint,1500.f,100.f);
        }
        for(unsigned axis=0;axis<3;++axis){
            const Vec3 n{b.m[axis],b.m[4+axis],b.m[8+axis]};
            const float direction[4]{n.x,n.y,n.z,0};
            api.angular(joint,dot(error,n),direction);
            if(self->rigid&&!self->sliding)api.stiffness(joint,1.f);
            else api.springDamper(joint,1500.f,100.f);
        }
        ++self->submissions;
    }
public:
    NewtonWeaponJoint()=default;
    NewtonWeaponJoint(const NewtonWeaponJoint&)=delete;
    NewtonWeaponJoint& operator=(const NewtonWeaponJoint&)=delete;
    // Explicit owner lifetime: no process-static destructor calls into an
    // already unloaded Newton DLL. The host releases before body teardown.
    static bool initialize(HMODULE module){
        Api next;
        if(!module||!load(module,"NewtonConstraintCreateUserJoint",next.create)||
           !load(module,"NewtonDestroyJoint",next.destroy)||!load(module,"NewtonJointSetUserData",next.setData)||
           !load(module,"NewtonJointGetUserData",next.getData)||!load(module,"NewtonJointSetDestructor",next.setDestructor)||
           !load(module,"NewtonJointSetCollisionState",next.setCollision)||!load(module,"NewtonBodyGetMatrix",next.getMatrix)||
           !load(module,"NewtonBodyGetWorld",next.getWorld)||!load(module,"NewtonBodyGetMassMatrix",next.getMass)||
           !load(module,"NewtonBodyGetCentreOfMass",next.getCenter)||
           !load(module,"NewtonUserJointAddLinearRow",next.linear)||!load(module,"NewtonUserJointAddAngularRow",next.angular)||
           !load(module,"NewtonUserJointSetRowSpringDamperAcceleration",next.springDamper)||
           !load(module,"NewtonUserJointSetRowMinimumFriction",next.minimum)||
           !load(module,"NewtonUserJointSetRowMaximumFriction",next.maximum)||
           !load(module,"NewtonBodyGetAutoSleep",next.getAutoSleep)||
           !load(module,"NewtonBodySetAutoSleep",next.setAutoSleep)||
           !load(module,"NewtonBodySetFreezeState",next.setFreeze)||
           !load(module,"NewtonUserJointSetRowStiffness",next.stiffness))return false;
        api=next;return true;
    }
    bool attach(void* nativeWorld,void* weaponBody,void* handBody,
                const Matrix& weaponLocalGrip,const Matrix& handLocalGrip,bool guideLooseRound=false){
        if(joint||!nativeWorld||!weaponBody||!handBody||weaponBody==handBody||!api.create||
           !rigidMatrix(weaponLocalGrip)||!rigidMatrix(handLocalGrip))return false;
        Matrix weaponPose,handPose;
        if(!dynamicBodyInWorld(weaponBody,nativeWorld)||!dynamicBodyInWorld(handBody,nativeWorld)||
           !bodyPose(weaponBody,weaponPose)||!bodyPose(handBody,handPose))return false;
        world=nativeWorld;child=weaponBody;parent=handBody;childFrame=weaponLocalGrip;parentFrame=handLocalGrip;
        bore=guideLooseRound;
        joint=api.create(world,bore?4:6,submit,information,child,parent);
        if(!joint){world=child=parent=nullptr;return false;}
        api.setData(joint,this);api.setDestructor(joint,destroyed);
        api.setCollision(joint,bore?1:0); // A guided round retains contact with the cylinder.
        submissions=rejected=0;sliding=braced=rigid=false;return true;
    }
    // Caller proves a live body outside simulation. Local metres, row-major
    // matrix, using the installed COM independently verified at construction.
    static bool centerFrame(const void* body,Matrix& result){
        result=identity();float center[4]{};
        if(!body||!api.getCenter)return false;
        api.getCenter(body,center);
        if(!std::isfinite(center[0])||!std::isfinite(center[1])||!std::isfinite(center[2]))return false;
        result.m[3]=center[0];result.m[7]=center[1];result.m[11]=center[2];return true;
    }
    // Owner-thread, outside NewtonUpdate; caller proves this world is live.
    void release(){
        if(!joint)return;
        finishStep();
        auto* current=joint;auto* currentWorld=world;
        api.destroy(currentWorld,current); // Native destructor callback clears identity before freeing.
    }
    // Only inside native world retirement, when native owns the remaining
    // destructor work. Object storage remains alive for the final callback.
    void forgetWorld(){
        joint=world=child=parent=nullptr;
        wakePending=false;
        childFrame=parentFrame=identity();
    }
    bool attached()const{return joint!=nullptr;}
    bool setSlide(const Matrix& closed,const Matrix& rear){
        if(!joint||!rigidMatrix(closed)||!rigidMatrix(rear))return false;
        const Vec3 anchor{childFrame.m[3],childFrame.m[7],childFrame.m[11]};
        railStart=transform(closed,anchor);
        railAxis=subtract(transform(rear,anchor),railStart);
        railLength=std::sqrt(dot(railAxis,railAxis));
        sliding=railLength>.01f&&railLength<.2f&&unit(railAxis);
        closedRelative=closed;
        return sliding;
    }
    // R12 #4 (user: "use an animated bone for the linear pump"): the exact
    // child pose at a rail position (0 = closed .. railLength = rear) in the
    // current parent frame. The rail is a pure translation of the closed pose.
    bool railChildPose(float position,Matrix& out)const{
        Matrix parentPose;
        if(!joint||!sliding||!std::isfinite(position)||!bodyPose(parent,parentPose))return false;
        position=std::fmax(0.f,std::fmin(position,railLength));
        Matrix relative=closedRelative;
        relative.m[3]+=railAxis.x*position;relative.m[7]+=railAxis.y*position;relative.m[11]+=railAxis.z*position;
        out=multiply(parentPose,relative);return rigidMatrix(out);
    }
    const void* parentBody()const{return parent;}
    void lockSlide(){sliding=false;}
    bool slidingMode()const{return sliding;}
    // R36: hard rows on every axis while not sliding (see submit).
    void setRigid(bool value){rigid=value;}
    bool rigidMode()const{return rigid;}
    // Owner thread after the world step. The motor and blocked travel must
    // keep their collision-resolved presentation.
    bool settledDisplayBody(const Matrix& frame,const Matrix& body,Matrix& display,bool fixedTrim=false)const{
        if(!joint||!rigid||!rigidMatrix(body))return false;
        display=multiply(multiply(frame,parentFrame),inverseRigid(childFrame));
        if(!rigidMatrix(display))return false;
        if(fixedTrim)return true;
        const Vec3 gap{body.m[3]-display.m[3],body.m[7]-display.m[7],body.m[11]-display.m[11]};
        const Vec3 angle=worldRotationVector(body,display);
        // Keep translation and rotation independent. Reducing the allowance
        // as soon as the part reached 4 mm amplified an observed 1.925 mm
        // Newton step. Hold the bounded correction across that step, then
        // taper it to zero for larger displacements or an obstruction.
        const auto fraction=[](float error){
            if(error<=1.f)return 0.f;
            const float correction=std::clamp((5.f-error)/3.5f,0.f,1.f);
            return 1.f-correction/error;
        };
        const Vec3 at{display.m[3],display.m[7],display.m[11]};
        display=blendRigid(display,body,fraction(std::sqrt(dot(angle,angle))/.012f));
        const float travel=fraction(std::sqrt(dot(gap,gap))/.004f);
        display.m[3]=at.x+travel*gap.x;
        display.m[7]=at.y+travel*gap.y;
        display.m[11]=at.z+travel*gap.z;
        return true;
    }
    // Fixed fore-end rail in parent-body space (closed->rear of the child COM
    // anchor). Set once after attach; survives lockSlide()/setSlide().
    bool setBrace(const Matrix& closed,const Matrix& rear){
        if(!joint||!rigidMatrix(closed)||!rigidMatrix(rear))return false;
        const Vec3 anchor{childFrame.m[3],childFrame.m[7],childFrame.m[11]};
        Vec3 axis=subtract(transform(rear,anchor),transform(closed,anchor));
        const float length=std::sqrt(dot(axis,axis));
        braced=length>.01f&&length<.2f&&unit(axis);if(braced)braceAxis=axis;
        return braced;
    }
    bool slideRange(Vec3& axis,float& position,float& length)const{
        Matrix parentPose,childPose;
        if(!joint)return false;
        // During primary release the grip pair can spend one pre-step in
        // point mode before script unlocks the slide. A locked link accepts
        // no input along the rail during that handoff.
        if(!sliding){axis={};position=length=0.f;return true;}
        if(!bodyPose(parent,parentPose)||!bodyPose(child,childPose))return false;
        axis=rotateVector(parentPose,railAxis);
        const Vec3 anchor{childFrame.m[3],childFrame.m[7],childFrame.m[11]};
        position=dot(subtract(transform(childPose,anchor),transform(parentPose,railStart)),axis);
        length=railLength;
        return finite(axis)&&std::isfinite(position);
    }
    // Caller proves current assembly lifetime and excludes NewtonUpdate.
    // Observation only; no pose, force or solver property is changed.
    bool alignmentError(Vec3& linear,Vec3& angular)const{
        linear=angular={};Matrix childPose,parentPose;
        if(!joint||!bodyPose(child,childPose)||!bodyPose(parent,parentPose))return false;
        const Matrix a=multiply(childPose,childFrame),b=multiply(parentPose,parentFrame);
        linear={a.m[3]-b.m[3],a.m[7]-b.m[7],a.m[11]-b.m[11]};
        angular=handRotationError(a,b);return finite(linear)&&finite(angular);
    }
    const void* nativeIdentity()const{return joint;}
    // Owner thread only, outside NewtonUpdate. Changing the motor's relative
    // target does not teleport either body or overwrite its velocity.
    bool target(const void* weaponBody,const void* anchorBody,const Matrix& relative,bool motorForTravel=false){
        if(!owns(weaponBody,anchorBody)||!rigidMatrix(relative))return false;
        // relative maps child body to parent body. Keep the child's COM
        // anchor through every pump, cylinder and auxiliary motion update.
        const Matrix next=multiply(relative,childFrame);
        const bool commandChanged=motorForTravel&&std::memcmp(parentFrame.m,next.m,sizeof(next.m))!=0;
        parentFrame=next;
        // A value-only target cannot wake Newton's resting island. Keep only
        // this joint's uniquely owned child awake through the next outer step.
        // Restoring auto-sleep BEFORE NewtonUpdate lets the island immediately
        // sleep again. The owner joins workers then calls finishStep(), also
        // on cancellation/teardown. No parent override can conflict with a
        // sibling joint. See the native resting-assembly reproduction265.
        Vec3 linear,angular;
        if(!alignmentError(linear,angular))return true;
        const float angleSquared=dot(angular,angular);
        if(motorForTravel){
            // Existing hard holds stay rigid under locomotion. Only an authored
            // target change starts travel. Both command paths share this decision.
            if(rigid&&commandChanged&&angleSquared>.035f*.035f)rigid=false;
            else if(!rigid&&angleSquared<.012f*.012f)rigid=true;
        }
        if(dot(linear,linear)>.00025f*.00025f||angleSquared>.005f*.005f){
            if(!wakePending){savedAutoSleep=api.getAutoSleep(child);wakePending=true;}
            api.setAutoSleep(child,0);api.setFreeze(child,0);
        }
        return true;
    }
    // Owner thread, after the outer native update has joined every worker.
    void finishStep(){
        if(wakePending&&joint&&child)api.setAutoSleep(child,savedAutoSleep);
        wakePending=false;
    }
    bool owns(const void* weaponBody,const void* handBody)const{return joint&&child==weaponBody&&parent==handBody;}
    unsigned rowsSubmitted()const{return submissions;}
    // Read by the owner only after the outer native update has joined workers.
    float lastSubmissionDelta()const{return lastDelta;}
    unsigned rejectedSubmissions()const{return rejected;}
    unsigned nativeRetirements()const{return retirements;}
private:
    void* joint=nullptr;void* world=nullptr;void* child=nullptr;void* parent=nullptr;
    Matrix childFrame=identity(),parentFrame=identity();
    unsigned submissions=0,rejected=0,retirements=0;
    float lastDelta=0;
    bool sliding=false,bore=false,braced=false,rigid=false;
    Vec3 railStart{},railAxis{},braceAxis{};
    Matrix closedRelative=identity();
    float railLength=0;
    bool wakePending=false;int savedAutoSleep=0;
public:
    // Spring constant of the un-gripped fore-end brace rows (motor law,
    // acceleration per metre); damping is this times the step.
    static constexpr float braceSpring=200000.f;
};
inline NewtonWeaponJoint::Api NewtonWeaponJoint::api{};
}
