// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_collision.generated.h"
#include "world_metric.h"

namespace bvr {
// Hand joint translations and terminal tips are rig-local centimetres. The
// wrist already converts them to HPL units. Apply the metric there exactly
// once. Offsets, primitive dimensions and neutral frames are already in HPL.
struct MetricHandFits {
    float scale[2]{1.f,1.f};
    HandCollisionFit scaled[4]{};
    const HandCollisionFit& operator[](unsigned fit) const {
        return scale[fit%2]==1.f?handCollisionFits[fit]:scaled[fit];
    }
    void set(unsigned side,float factor) {
        if(side>=2 || scale[side]==factor)return;
        if(factor!=1.f)for(unsigned fit=side;fit<4;fit+=2) {
            auto& next=scaled[fit];next=handCollisionFits[fit];
            const WorldMetric metric{factor};
            for(unsigned i=0;i<12;++i)next.wrist.m[i]*=factor;
            for(auto& palm:next.palms){
                palm.dimensions=metric.toWorldUnits(palm.dimensions);
                palm.matrix=metric.trackingPose(palm.matrix);
            }
            for(auto& digit:next.fingers){
                digit.radius*=factor;digit.height*=factor;
                digit.offset=metric.toWorldUnits(digit.offset);
                digit.neutral=metric.trackingPose(digit.neutral);
            }
        }
        scale[side]=factor;
    }
};
inline MetricHandFits metricHandFits;
}
