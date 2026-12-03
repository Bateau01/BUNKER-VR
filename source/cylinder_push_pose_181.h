// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_pose.h"
namespace bvr {
// User-approved authored open-palm push on Henri's existing rig. Retain the
// native bind articulation/bone lengths, with no added gripping flexion.
// This supplies fingers only, never a root, permission or contact certificate.
inline bool cylinderPushPose181(unsigned side,Matrix (&fingers)[19]) {
    if(side>=2)return false;
    const float articulation[19]{};
    return jointHandPose(side,articulation,fingers);
}
}
