// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_servo.h"
namespace bvr {
// Values only. The caller must first validate the exact supported Newton DLL
// and a live owner-thread body. See round-recovery-effective-inertia-impact-001.
// GetMassMatrix reports requested moments; the solver has separate clamped
// principal moments. Never write these back over the requested mass properties.
inline bool newton236SolverInertia(float reportedMass,Vec3 reported,float solverMass,
                                    Vec3 solver,Vec3 inverse,Vec3& output) {
    output={};
    if(!std::isfinite(reportedMass)||reportedMass<=0||!std::isfinite(solverMass)||solverMass<=0||
       !finite(reported)||!finite(solver)||!finite(inverse))return false;
    const auto matchesMoment=[](float a,float b){return std::fabs(a-b)<=std::max(std::fabs(a),std::fabs(b))*.00002f;};
    if(!matchesMoment(reportedMass,solverMass))return false;
    const float requested[3]{reported.x,reported.y,reported.z};
    const float actual[3]{solver.x,solver.y,solver.z},reciprocal[3]{inverse.x,inverse.y,inverse.z};
    for(unsigned i=0;i<3;++i) {
        if(requested[i]<=0||actual[i]<=0||reciprocal[i]<=0||
           !matchesMoment(actual[i],std::clamp(requested[i],reportedMass*.001f,reportedMass*100.f))||
           !matchesMoment(actual[i]*reciprocal[i],1.f))return false;
    }
    output=solver;return true;
}
}
