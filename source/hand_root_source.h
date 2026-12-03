// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// Source labels describe coordinate frames, not input permission. Authored
// tools use raw grip regardless of an incidental anatomical-palm observation.
inline unsigned handRootSource(unsigned palmSource,bool authoredGrip,bool gripValid){
    return authoredGrip?(gripValid?6u:0u):palmSource;
}
class HandRootSourceState {
public:
    // R29 (1327 headset: 131 retirements, "hand ghosting"): the controller-grip
    // labels 2-5 (free hand: calibrated/uncalibrated, via grip/aim) and 6
    // (authored tool on the raw grip) are the same tracked controller, differing
    // only by the calibrated palm offset. Changing between them is a new target
    // for the SAME physical hand, not a new tracking source: the body is kept
    // and simply driven to the new root. Skeletal (1) and probe (7) frames, a
    // new world epoch or a new input generation still retire it.
    static bool controllerGrip(unsigned source){return source>=2&&source<=6;}
    // R87 S2 (audit of 1787): `holding` = this hand owns a native hold. A change between the
    // skeletal palm (1) and a controller-grip root (2-6) of the same controller is then a new
    // target, not a new hand: retiring the lease dropped the held item (e.g. hand joints returning
    // a frame after the grip pose). Probe frames, lost tracking, a new epoch or input generation
    // still retire.
    bool sample(uint64_t epoch,uint64_t inputGeneration,unsigned source,bool holding=false){
        if(!epoch||!inputGeneration||!source){const bool retire=lastSource!=0;reset();return retire;}
        const auto tracked=[](unsigned s){return s==1||controllerGrip(s);};
        const bool sameController=(controllerGrip(source)&&controllerGrip(lastSource))||
            (holding&&tracked(source)&&tracked(lastSource));
        const bool retire=epoch!=lastEpoch||inputGeneration!=lastGeneration||(source!=lastSource&&!sameController);
        lastEpoch=epoch;lastGeneration=inputGeneration;lastSource=source;return retire;
    }
    void reset(){lastEpoch=lastGeneration=0;lastSource=0;}
    bool matches(uint64_t epoch,uint64_t inputGeneration,unsigned source)const{
        return source&&lastEpoch==epoch&&lastGeneration==inputGeneration&&lastSource==source;
    }
private:
    uint64_t lastEpoch=0,lastGeneration=0;unsigned lastSource=0;
};
}
