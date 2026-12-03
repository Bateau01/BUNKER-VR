// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_anchor.h"
namespace bvr {
// Private operator only: pair an independently read controller with the exact
// tracked hand request used to evaluate the live accepted anchor. A physical
// actor may be lagging or blocked; its pose is never a calibration baseline.
inline bool privateRoundCalibration175(const Matrix& controller,const Matrix& controllerToHand,
    const Matrix& handRequest,const Matrix& trackedModel,Matrix& controllerToModel) {
    controllerToModel=identity();
    if(!rigidMatrix(controller)||!rigidMatrix(controllerToHand)||!rigidMatrix(handRequest)||!rigidMatrix(trackedModel))return false;
    const auto expected=multiply(controller,controllerToHand);
    // This is a same-input pairing check, not a contact/insertion tolerance.
    for(unsigned i=0;i<16;++i)if(std::fabs(expected.m[i]-handRequest.m[i])>.0002f)return false;
    const auto result=multiply(inverseRigid(controller),trackedModel);
    if(!rigidMatrix(result))return false;
    controllerToModel=result;return true;
}
}
