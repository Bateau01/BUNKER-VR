// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R88: restrict the pre-HUD SMAA passes to the delivered eye crop.
// The native eye is rendered into the symmetric enclosing frustum; only the
// runtime crop (EyeGeometry::crop) reaches the headset. SMAA 1x HIGH reads, per
// output pixel: colour and blend weights at +-1 px; the weight pass's linear
// searches stop after 2*SMAA_MAX_SEARCH_STEPS(16) px plus one 2-px step, then
// read crossing edges 1 px further and bilinear pairs (+1): 36 px orthogonally;
// diagonal searches (SMAA_MAX_SEARCH_STEPS_DIAG 8) reach less. Edge detection
// reads colour at +-2 px (local contrast adaptation). Inside `finalRect` the
// output is therefore identical to the full-frame pass when every intermediate
// is computed on `workRect` = crop expanded by >= finalMargin+1+36+2+1 px. The
// default margins (4 and 64) leave 20 px of headroom. Both rectangles are
// clamped to the render target, where the full-frame pass clamps identically.
#include <algorithm>
#include <windows.h>
namespace bvr {
inline constexpr int smaaFinalMargin=4;   // resolve samples bilinearly at the crop edge
inline constexpr int smaaWorkMargin=64;
inline constexpr int smaaRequiredReach=1+36+2+1; // weights(+1) -> edge search -> edge colour taps -> bilinear
// rect = {x0,y0,x1,y1} (exclusive x1/y1), as EyeGeometry::crop.
inline bool smaaRegions(const int crop[4],int width,int height,int finalMargin,int workMargin,int finalRect[4],int workRect[4]){
    if(!crop||width<=0||height<=0||finalMargin<0||workMargin<finalMargin+smaaRequiredReach)return false;
    if(crop[0]<0||crop[1]<0||crop[2]>width||crop[3]>height||crop[2]<=crop[0]||crop[3]<=crop[1])return false;
    auto expand=[&](int m,int out[4]){
        out[0]=std::max(0,crop[0]-m);out[1]=std::max(0,crop[1]-m);
        out[2]=std::min(width,crop[2]+m);out[3]=std::min(height,crop[3]+m);
    };
    expand(finalMargin,finalRect);expand(workMargin,workRect);
    return true;
}
// Default ON. BUNKER_VR_SMAA_FULL_FRAME=1 restores the previous full-target passes (A/B and fallback).
inline bool smaaCropEnabled(){
    static const bool enabled=[]{wchar_t v[4]{};return !(GetEnvironmentVariableW(L"BUNKER_VR_SMAA_FULL_FRAME",v,4)==1&&v[0]==L'1');}();
    return enabled;
}
}
