// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_servo.h"

namespace bvr {
struct HandBodyState {
    Matrix pose=identity();
    Vec3 velocity{},omega{};
};
struct HandSolverDecision {
    HandBodyState state{};
    bool rollback=false;
    bool resetTargetHistory=false;
    unsigned contactHold=0;
};
// SOMA S26FH H538/H540. This owns values, never engine pointers. The native
// caller must hold a live world/body lease for both calls and synchronize a
// rollback through HPL's transform callback, not just NewtonBodySetMatrix.
class HandSolverGuard {
public:
    bool begin(uint64_t epoch,uintptr_t body,uint64_t step,
               const HandBodyState& state,HandBodyState& bounded) {
        // Nested callbacks cannot overwrite the outer step's rollback pose.
        // A retired/incomplete lease must be reset explicitly by its owner.
        if(pending)return false;
        if(!epoch||!body||!step||!rigidMatrix(state.pose)||
           !finite(state.velocity)||!finite(state.omega))return false;
        if(epoch==generation&&body==identity&&step<=lastStep)return false;
        previous=state.pose;generation=epoch;identity=body;lastStep=step;
        bounded=state;bounded.velocity=servoClampLength(state.velocity,5);
        bounded.omega=servoClampLength(state.omega,12);pending=true;return true;
    }
    bool finish(uint64_t epoch,uintptr_t body,uint64_t step,
                const HandBodyState& observed,HandSolverDecision& result) {
        if(!pending||epoch!=generation||body!=identity||step!=lastStep) {
            pending=false;return false;
        }
        pending=false;
        const Vec3 delta{observed.pose.m[3]-previous.m[3],
                         observed.pose.m[7]-previous.m[7],
                         observed.pose.m[11]-previous.m[11]};
        HandSolverDecision next;next.state=observed;
        // Non-finite state must not evade the reference's numeric thresholds.
        next.rollback=!rigidMatrix(observed.pose)||!finite(observed.velocity)||
            !finite(observed.omega)||dot(delta,delta)>.20f*.20f||
            dot(observed.velocity,observed.velocity)>12.f*12.f||
            dot(observed.omega,observed.omega)>35.f*35.f;
        if(next.rollback) {
            next.state={previous,{},{}};
            next.resetTargetHistory=true;next.contactHold=4;
        } else {
            next.state.velocity=servoClampLength(observed.velocity,5);
            next.state.omega=servoClampLength(observed.omega,12);
        }
        result=next;return true;
    }
    void reset(){pending=false;generation=0;identity=0;lastStep=0;}
private:
    Matrix previous=bvr::identity();
    uint64_t generation=0,lastStep=0;
    uintptr_t identity=0;
    bool pending=false;
};
}
