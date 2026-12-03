// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_sweep.h"
namespace bvr {
enum class HeldDrive {Reject,PhysicsTracked,PhysicsHand,SeatCandidate};
struct HeldRouteInput {
    uint64_t epoch=0,body=0,step=0;
    Matrix physical=identity(),tracked=identity();
    bool handWorldContact=false,forcePhysics=false;
    // R22: the query only returns mixed aggregates (gun assemblies).
    bool mixedAggregate=false;
};
// why (diagnostic only, never read by routing): 0 seated, 1 invalid input,
// 2 stale/repeated step, 3 step gap, 4 hand contact, 5 forced physics,
// 6 coupled waiting for its next probe, 7 coupled probe not yet clear twice,
// 8 swept path blocked, 9 tracked target more than 6 cm from the body.
struct HeldRouteOutput {HeldDrive drive=HeldDrive::Reject;unsigned queries=0;bool resetDerivative=false;unsigned why=0;};
// H57.55DI/DR and S26BS/EE. A SeatCandidate is only a routing decision:
// body ownership, focus, frame freshness and actual native writes are external.
class HeldRoute {
public:
    void reset(){*this=HeldRoute{};}
    template<class Query> HeldRouteOutput update(const HeldRouteInput& in,Query&& query) {
        HeldRouteOutput out;
        if(!in.epoch||!in.body||!in.step||!rigidMatrix(in.physical)||!rigidMatrix(in.tracked)){reset();out.why=1;return out;}
        if(epoch!=in.epoch||body!=in.body){reset();epoch=in.epoch;body=in.body;out.resetDerivative=true;}
        if(in.step<=step){out.why=2;return out;}
        unsigned gap=0;
        if(step&&in.step!=step+1){coupled=true;clearStreak=0;nextProbe=0;out.resetDerivative=true;gap=3;}
        step=in.step;
        const auto emit=[&](HeldDrive drive){
            out.drive=drive;if(previous!=drive)out.resetDerivative=true;previous=drive;return out;
        };
        if(in.handWorldContact){coupled=true;clearStreak=0;nextProbe=0;out.why=4;return emit(HeldDrive::PhysicsHand);}
        if(in.forcePhysics){coupled=true;clearStreak=0;nextProbe=0;out.why=5;return emit(HeldDrive::PhysicsTracked);}
        const Vec3 delta{in.tracked.m[3]-in.physical.m[3],in.tracked.m[7]-in.physical.m[7],in.tracked.m[11]-in.physical.m[11]};
        const float distance=std::sqrt(dot(delta,delta));
        float trace=0;for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)trace+=in.physical.m[i*4+j]*in.tracked.m[i*4+j];
        const float angle=std::acos(std::clamp((trace-1)*.5f,-1.f,1.f));
        if(!std::isfinite(distance)){reset();return {};}
        // Both states require the swept path physical -> tracked to be clear
        // (sweepHeldTarget also rejects > 0.25 m / > 1 rad discontinuities), so
        // an exact seat can never carry the body through an obstacle.
        // R36 (user on 1404: "Held items, guns, etc, still lerp when moving around"; 1404 log
        // "Held seat route: ... coupled=172.7/409.3 mm servo=15.4/294.1"): a seated hold whose
        // target moved more than 6 cm in one step (walking, turning, a fast swing) fell to the
        // force servo and needed two clear probes FOUR steps apart to re-seat, so every fast
        // motion left the item trailing for 8+ steps. The 6 cm rule is gone (the swept path is
        // the only gate); a coupled hold is probed every step and re-seats on the first clear
        // probe. A blocked path or hand contact still keeps the physics in charge.
        (void)angle;
        // R37 U2 L5 (1421 headset: a shotgun coupled to the servo stayed up to 0.9 m behind the
        // hand with both ends of its path clear: the sweep refused every path over 0.25 m): a hold
        // that is ALREADY coupled re-seats through a clear swept path up to 0.9 m long (densely
        // sampled, held_sweep.h). A seated hold's target jumping more than 0.25 m in one step is
        // still a tracking discontinuity. A long sweep that fails is retried every 3rd step.
        const bool farGap=coupled&&distance>.25f;
        if(farGap&&nextProbe&&in.step<nextProbe){out.why=6;return emit(HeldDrive::PhysicsTracked);}
        const auto sweep=sweepHeldTarget(in.physical,in.tracked,false,query,!in.mixedAggregate,farGap?.90f:.25f);
        out.queries=sweep.queries;const bool clear=sweep.clear&&!sweep.invalid;
        if(coupled) {
            if(clear){coupled=false;clearStreak=0;nextProbe=0;return emit(HeldDrive::SeatCandidate);}
            nextProbe=farGap?in.step+3:0;
            out.why=gap?gap:8;return emit(HeldDrive::PhysicsTracked);
        }
        if(!clear){coupled=true;clearStreak=0;out.why=8;return emit(HeldDrive::PhysicsTracked);}
        return emit(HeldDrive::SeatCandidate);
    }
    // R23b: the last step seated the body exactly (swept path clear, not coupled).
    bool seated(uint64_t forEpoch,uint64_t forBody)const{
        return epoch==forEpoch&&body==forBody&&!coupled&&previous==HeldDrive::SeatCandidate;
    }
private:
    uint64_t epoch=0,body=0,step=0,nextProbe=0;
    bool coupled=false;unsigned clearStreak=0;HeldDrive previous=HeldDrive::Reject;
};
}
