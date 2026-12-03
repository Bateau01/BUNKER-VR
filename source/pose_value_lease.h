// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cstring>
namespace bvr {
// Restore only a value we still own; preserve intervening native authorship.
// Context/object lifetime is checked separately by the native adapter.
class PoseValueLease {
public:
    void update(const Matrix& observed,const Matrix& next){
        if(!active||std::memcmp(&observed,&written,sizeof(Matrix)))original=observed;
        written=next;active=true;
    }
    void wrote(const Matrix& value){written=value;}
    bool hasValue()const{return active;}
    bool restore(const Matrix& current,Matrix& value)const{
        if(!active||std::memcmp(&current,&written,sizeof(Matrix)))return false;
        value=original;return true;
    }
private:
    Matrix original{},written{};bool active=false;
};
}
