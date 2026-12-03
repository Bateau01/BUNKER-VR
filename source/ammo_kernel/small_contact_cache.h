// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
namespace smallContactCache {
// Rigid transforms: Newton float4 columns, translation[12:15], metres.
// A cached world point belongs to both previous body frames. Compare its two
// current positions, so moving partners and rotational lever arms count too.
inline bool transported(const float* previous,const float* current,const float* point,double* out){
    for(unsigned i=0;i<16;++i)if(!std::isfinite(previous[i])||!std::isfinite(current[i]))return false;
    double local[3]{};
    for(unsigned col=0;col<3;++col)for(unsigned row=0;row<3;++row){
        if(!std::isfinite(point[row]))return false;
        local[col]+=double(previous[col*4+row])*(double(point[row])-previous[12+row]);
    }
    for(unsigned row=0;row<3;++row){out[row]=current[12+row];for(unsigned col=0;col<3;++col)out[row]+=current[col*4+row]*local[col];}
    return true;
}
inline bool separationSquared(const float* previous0,const float* current0,const float* previous1,const float* current1,const float* point,double& result){
    double a[3]{},b[3]{};
    if(!transported(previous0,current0,point,a)||!transported(previous1,current1,point,b))return false;
    result=0;for(unsigned i=0;i<3;++i){const double d=a[i]-b[i];result+=d*d;}
    return std::isfinite(result);
}
}
