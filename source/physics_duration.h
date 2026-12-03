// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
namespace bvr {
// VR-local coefficients authored at60Hz. Never changes the engine timer or
// native damping. Callers validate dt before using these conversions.
inline float referenceStepAmount(float at60,float dt){return at60*(dt*60.f);}
inline float referenceStepAlpha(float at60,float dt){
    if(dt==1.f/60.f)return at60;
    return -std::expm1(std::log1p(-at60)*(dt*60.f));
}
}
