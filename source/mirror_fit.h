// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
inline bool mirrorFit(int sw,int sh,int dw,int dh,int (&rect)[4]) {
    if(sw<1||sh<1||dw<1||dh<1||sw>32768||sh>32768||dw>32768||dh>32768)return false;
    int w=dw,h=int(int64_t(dw)*sh/sw);
    if(h>dh){h=dh;w=int(int64_t(dh)*sw/sh);}
    if(w<1||h<1)return false;
    rect[0]=(dw-w)/2;rect[1]=(dh-h)/2;rect[2]=w;rect[3]=h;return true;
}
}
