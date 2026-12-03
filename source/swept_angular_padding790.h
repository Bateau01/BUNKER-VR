// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <limits>
namespace bvr {
// Inputs are squared Euclidean magnitudes, computed from finite values in
// the executing query. 1.002 bounds the admitted rotation's operator norm:
// max Gram error<=.001 => ||R||2<=sqrt(1.003)<1.002.
inline float sweptAngularPadding790(double offset2,double local2,double omega2,float dt){
    if(!std::isfinite(offset2)||!std::isfinite(local2)||!std::isfinite(omega2)||
       offset2<0||local2<0||omega2<0||!std::isfinite(dt)||dt<0)
        return std::numeric_limits<float>::infinity();
    const double radius=std::sqrt(offset2)+1.002*std::sqrt(local2);
    const double angle=std::sqrt(omega2)*double(dt);
    const double padding=radius*std::fmin(angle,2.)+1e-6;
    return std::nextafter(float(padding),std::numeric_limits<float>::infinity());
}
}
