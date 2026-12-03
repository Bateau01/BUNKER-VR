// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
struct NativeHandPressIdentity {
    uint64_t epoch=0,world=0,hand=0,step=0,inputGeneration=0;
    int64_t press=0; // Original OpenXR display time, never a controller ticket.
    // A new render input can precede its Newton update. This is the last
    // prediction actually processed by step, separately from the current press.
    int64_t processedPrediction=0;
    bool consumed=false;
};
}
