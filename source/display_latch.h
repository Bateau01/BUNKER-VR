// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include <cstdint>

namespace bvr {
// R29 row 5 (native_hands.cpp DisplayLatch). `renders` counts renders started;
// a registration made between renders records the count at that moment, so it
// is fresh for exactly the next render. `step` is the lifecycle update step:
// a latch applied at the previous render stays live while no update has run
// since (the engine updates at 60 Hz, the headset renders at ~120 Hz).
inline bool displayLatchLive(uint64_t registered,uint64_t applied,uint64_t appliedStep,uint64_t renders,uint64_t step) {
    return registered+1>=renders||(applied+1==renders&&appliedStep==step);
}
// The mesh's current pose followed `reference`; move it rigidly to `now`.
inline Matrix displayLatchMove(const Matrix& now,const Matrix& reference,const Matrix& current) {
    return multiply(multiply(now,inverseRigid(reference)),current);
}
}
