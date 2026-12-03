// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_servo.h"
#include "physics_duration.h"
namespace bvr {
inline Vec3 heldScale(Vec3 a,float s){return {a.x*s,a.y*s,a.z*s};}
inline Vec3 heldAdd(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline float heldLength(Vec3 a){return std::sqrt(dot(a,a));}
inline Vec3 heldPosition(const Matrix& a){return {a.m[3],a.m[7],a.m[11]};}
inline Vec3 heldRotationVector(const Matrix& from,const Matrix& to) { return worldRotationVector(from,to); }
inline Vec3 heldWorldInertia(const Matrix& body,Vec3 diagonal,Vec3 acceleration) {
    const Vec3 x{body.m[0],body.m[4],body.m[8]},y{body.m[1],body.m[5],body.m[9]},z{body.m[2],body.m[6],body.m[10]};
    return heldAdd(heldAdd(heldScale(x,dot(acceleration,x)*diagonal.x),
        heldScale(y,dot(acceleration,y)*diagonal.y)),heldScale(z,dot(acceleration,z)*diagonal.z));
}
enum class HeldTargetSource {Tracked,PhysicalContact};
// Differentiate the actual secondary anchor, not the wrist. This includes
// rotation around an offset contact and cannot borrow velocity from a
// collision-resolved hand while following a tracked target (or vice versa).
class HeldPointMotion {
    Vec3 previous{};
    uint64_t step=0;
    HeldTargetSource source=HeldTargetSource::Tracked;
public:
    void reset(){*this=HeldPointMotion{};}
    bool sample(uint64_t currentStep,HeldTargetSource currentSource,Vec3 point,float dt,Vec3& velocity) {
        velocity={};
        if(!currentStep||!finite(point)||!std::isfinite(dt)||dt<=.0005f||dt>.1f||
           (currentSource!=HeldTargetSource::Tracked&&currentSource!=HeldTargetSource::PhysicalContact)) {
            reset();return false;
        }
        if(currentStep<=step)return false;
        if(step&&currentStep==step+1&&source==currentSource)
            velocity=heldScale(subtract(point,previous),1.f/dt);
        if(!finite(velocity)){reset();return false;}
        previous=point;step=currentStep;source=currentSource;return true;
    }
};
struct HeldServoInput {
    uint64_t epoch=0,body=0,step=0;
    Matrix physical=identity(),target=identity();
    Vec3 velocity{},omega{},inertia{1,1,1},xrOmega{};
    float mass=0,assemblyMass=0,dt=0;
    bool xrOmegaValid=false,twoHanded=false,articulated=false;
    HeldTargetSource source=HeldTargetSource::Tracked;
};
struct HeldServoOutput {
    Matrix target=identity();
    Vec3 force{},torque{},omega{},targetVelocity{},targetOmega{};
    bool writeOmega=false;
};
// SOMA H26/H48/H549/H560, S26BS and connected-support S26T.
// This computes demands only. Native lifetime/ownership checks and the single
// force authority must precede applying any output to a real held object.
class HeldServo {
public:
    void reset(){*this=HeldServo{};}
    void resetDerivative(){previousValid=filterValid=false;}
    bool calculate(const HeldServoInput& in,HeldServoOutput& out) {
        out={};
        if(!in.epoch||!in.body||!in.step||!rigidMatrix(in.physical)||!rigidMatrix(in.target)||
           !finite(in.velocity)||!finite(in.omega)||!finite(in.inertia)||
           in.inertia.x<=0||in.inertia.y<=0||in.inertia.z<=0||!std::isfinite(in.mass)||in.mass<=0||
           !std::isfinite(in.assemblyMass)||in.assemblyMass<0||!std::isfinite(in.dt)||in.dt<=.0005f||in.dt>.1f||
           (in.xrOmegaValid&&!finite(in.xrOmega))){reset();return false;}
        if(in.epoch!=epoch||in.body!=body){reset();epoch=in.epoch;body=in.body;}
        if(in.step<=step)return false;
        if(in.step!=step+1||source!=in.source||twoHanded!=in.twoHanded)resetDerivative();
        source=in.source;twoHanded=in.twoHanded;step=in.step;
        Matrix target=in.target;Vec3 velocity{},omega{};
        if(previousValid) {
            Vec3 delta=subtract(heldPosition(target),heldPosition(previous));
            Vec3 rotation=heldRotationVector(previous,target);
            if(heldLength(delta)<referenceStepAmount(.0007f,in.dt)) {
                target.m[3]=previous.m[3];target.m[7]=previous.m[7];target.m[11]=previous.m[11];delta={};
            }
            if(heldLength(rotation)<referenceStepAmount(.0035f,in.dt)) {
                for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)target.m[r*4+c]=previous.m[r*4+c];
                rotation={};
            }
            velocity=servoClampLength(heldScale(delta,1/in.dt),8);
            omega=servoClampLength(heldScale(rotation,1/in.dt),20);
        }
        previous=target;previousValid=true;
        const bool useXr=in.xrOmegaValid&&!in.twoHanded;
        const bool bootstrap=elapsed<.2-1.e-7;
        elapsed=std::min(.2,elapsed+double(in.dt));
        Vec3 feed=useXr?heldAdd(heldScale(servoClampLength(in.xrOmega,18),.92f),heldScale(omega,.08f)):omega;
        if(!filterValid){filteredVelocity=velocity;filteredOmega=feed;filterValid=true;}
        else {
            filteredVelocity=heldAdd(filteredVelocity,heldScale(subtract(velocity,filteredVelocity),referenceStepAlpha(bootstrap?.75f:.45f,in.dt)));
            filteredOmega=heldAdd(filteredOmega,heldScale(subtract(feed,filteredOmega),referenceStepAlpha(useXr?.82f:.45f,in.dt)));
        }
        filteredVelocity=servoClampLength(filteredVelocity,6);
        filteredOmega=servoClampLength(filteredOmega,useXr?18:16);
        Vec3 error=subtract(heldPosition(target),heldPosition(in.physical));
        Vec3 relative=subtract(filteredVelocity,in.velocity);
        const float support=in.mass>.001f?std::max(in.mass,std::min(in.assemblyMass,in.mass*4)):in.mass;
        // Backward-Euler spring/damper demand. Assembly support increases the
        // acceleration of a locally free segment; explicit reference gains
        // become unstable when damping * support/mass * dt exceeds two.
        // Account for that ratio without changing any native mass or inertia.
        const float spring=bootstrap?1350.f:900.f,damping=bootstrap?85.f:60.f;
        const float ratio=support/in.mass;
        const float denominator=1+ratio*in.dt*(damping+spring*in.dt);
        Vec3 force=heldScale(heldAdd(heldScale(error,spring),
            heldScale(relative,damping+spring*in.dt)),support/denominator);
        if(heldLength(error)<.001f&&heldLength(relative)<.020f)force={};
        force=servoClampLength(force,bootstrap?950:800);
        Vec3 bodyOmega=in.omega;const bool direct=useXr&&in.mass<=2&&!in.articulated;
        if(direct)bodyOmega=servoClampLength(heldAdd(bodyOmega,servoClampLength(subtract(filteredOmega,bodyOmega),referenceStepAmount(1.10f,in.dt))),18);
        Vec3 desired=servoClampLength(heldAdd(filteredOmega,heldScale(heldRotationVector(in.physical,target),useXr?34:26)),useXr?18:16);
        Vec3 acceleration=heldScale(subtract(desired,bodyOmega),useXr?46:70);
        Vec3 torque=servoClampLength(heldScale(heldWorldInertia(in.physical,in.inertia,acceleration),.90f),useXr?650:800);
        if(!finite(force)||!finite(torque)||!finite(bodyOmega)){reset();return false;}
        out={target,force,torque,bodyOmega,filteredVelocity,filteredOmega,direct};return true;
    }
private:
    uint64_t epoch=0,body=0,step=0;
    double elapsed=0;
    Matrix previous=identity();Vec3 filteredVelocity{},filteredOmega{};
    HeldTargetSource source=HeldTargetSource::Tracked;
    bool previousValid=false,filterValid=false,twoHanded=false;
};
struct HeldPointOutput {Vec3 deltaVelocity{},position{};bool yielded=false;};
// HQ secondary articulated anchor: translation demand only. Native internal
// joints determine articulation; no second orientation motor is produced.
inline bool heldSecondaryPoint(Vec3 current,Vec3 desired,Vec3 handVelocity,Vec3 pointVelocity,
                               Vec3 bodyOmega,HeldPointOutput& out,float dt=1.f/60.f) {
    out={};
    if(!finite(current)||!finite(desired)||!finite(handVelocity)||!finite(pointVelocity)||!finite(bodyOmega)||
       !std::isfinite(dt)||dt<=.0005f||dt>.1f)return false;
    for(float v:{current.x,current.y,current.z,desired.x,desired.y,desired.z})if(std::fabs(v)>10000)return false;
    out.position=current;
    if(heldLength(pointVelocity)>8||heldLength(bodyOmega)>24){out.yielded=true;return true;}
    const Vec3 error=subtract(desired,current);
    Vec3 desiredVelocity=servoClampLength(heldAdd(servoClampLength(handVelocity,2.50f),heldScale(servoClampLength(error,.060f),14)),2.75f);
    Vec3 delta=servoClampLength(subtract(desiredVelocity,pointVelocity),referenceStepAmount(.30f,dt));
    if(heldLength(error)<.0007f&&heldLength(delta)<referenceStepAmount(.015f,dt))delta={};
    if(!finite(delta))return false;
    out.deltaVelocity=delta;return true;
}
}
