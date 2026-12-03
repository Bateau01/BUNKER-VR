// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_solver_guard.h"
namespace bvr {
struct GestureMotionResume {
    Matrix history=identity();
    Vec3 velocity{},omega{};
    bool restoreVelocity=false,restoreOmega=false;
};
// S26FH gesture_motion_av.inc: preserve only continuing motion across a
// one/two-step dormant replacement. A stopped/reversed controller must never
// inherit old momentum. Tokens are values; this class touches no engine body.
class HandGestureMotion {
public:
    bool capture(uint64_t epoch,uintptr_t world,const Matrix& target,const HandBodyState& body) {
        reset();
        if(!epoch||!world||!rigidMatrix(target)||!finite(body.velocity)||!finite(body.omega))return false;
        for(float value:{body.velocity.x,body.velocity.y,body.velocity.z})if(std::fabs(value)>5)return false;
        for(float value:{body.omega.x,body.omega.y,body.omega.z})if(std::fabs(value)>12)return false;
        generation=epoch;owner=world;previous=target;
        velocity=servoClampLength(body.velocity,5);omega=servoClampLength(body.omega,12);valid=true;return true;
    }
    bool bind(uint64_t bodyTicket) {if(!valid||!bodyTicket)return false;ticket=bodyTicket;return true;}
    bool consume(uint64_t epoch,uintptr_t world,uint64_t bodyTicket,unsigned age,
                 const Matrix& target,float dt,bool eligible,GestureMotionResume& output) {
        const bool accepted=valid&&ticket&&ticket==bodyTicket&&generation==epoch&&owner==world;
        valid=false;
        if(!accepted||!eligible||age<1||age>2||!rigidMatrix(target))return false;
        Vec3 delta{target.m[3]-previous.m[3],target.m[7]-previous.m[7],target.m[11]-previous.m[11]};
        if(dot(delta,delta)>=.25f*.25f)return false;
        if(!std::isfinite(dt)||dt<.001f||dt>.1f)dt=1.f/60;
        GestureMotionResume result;result.history=age==1?previous:target;
        result.history.m[3]=target.m[3]-delta.x/age;
        result.history.m[7]=target.m[7]-delta.y/age;
        result.history.m[11]=target.m[11]-delta.z/age;
        const Vec3 targetV{delta.x/(age*dt),delta.y/(age*dt),delta.z/(age*dt)};
        // Keep the reference's small-motion continuity gate here. A shortest
        // half-turn axis can steer the servo, but its ambiguous sign must not
        // decide whether to resurrect pre-replacement angular momentum.
        Vec3 turn{};
        for(unsigned c=0;c<3;++c) {
            const auto axis=cross({previous.m[c],previous.m[4+c],previous.m[8+c]},
                                  {target.m[c],target.m[4+c],target.m[8+c]});
            turn.x+=axis.x*.5f;turn.y+=axis.y*.5f;turn.z+=axis.z*.5f;
        }
        result.restoreVelocity=dot(targetV,targetV)>.02f*.02f&&dot(targetV,velocity)>0;
        result.restoreOmega=dot(turn,turn)>.001f*.001f&&dot(turn,omega)>0;
        result.velocity=velocity;result.omega=omega;output=result;return true;
    }
    void reset(){valid=false;generation=ticket=0;owner=0;}
private:
    bool valid=false;uint64_t generation=0,ticket=0;uintptr_t owner=0;
    Matrix previous=identity();Vec3 velocity{},omega{};
};
}
