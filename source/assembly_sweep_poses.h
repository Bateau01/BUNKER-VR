// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <optional>

namespace bvr {
// Local to one synchronous held-route update. The two supported assemblies
// have six and nine bodies. Only sampled parts incur a Newton matrix read.
class AssemblySweepPoses {
    std::optional<Matrix> poses[9];
public:
    template<class Read> const Matrix& at(unsigned index,Read&& read) {
        auto& pose=poses[index];
        if(!pose){
            float columns[16];
            read(columns);
            Matrix& value=pose.emplace();
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)value.m[r*4+c]=columns[c*4+r];
        }
        return *pose;
    }
};
}
