// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <algorithm>
#include <cmath>

namespace bvr {
struct EyeGeometry {
    float fovY=0,aspect=0;
    double minU=0,minV=0,maxU=1,maxV=1;
    int width=0,height=0;
    bool crop(int renderWidth,int renderHeight,int rectangle[4]) const {
        if(renderWidth<=0||renderHeight<=0||renderWidth>32768||renderHeight>32768) return false;
        rectangle[0]=int(std::lround(minU*renderWidth));rectangle[1]=int(std::lround(minV*renderHeight));
        rectangle[2]=int(std::lround(maxU*renderWidth));rectangle[3]=int(std::lround(maxV*renderHeight));
        return rectangle[0]>=0&&rectangle[1]>=0&&rectangle[2]<=renderWidth&&rectangle[3]<=renderHeight&&
               rectangle[2]>rectangle[0]&&rectangle[3]>rectangle[1];
    }
};
// SOMA H57.50x/H57.51a: HPL deferred reconstruction requires a symmetric
// native frustum. Render the enclosing frustum, then resolve the asymmetric
// runtime eye rectangle once. Bunker 0x14034e520 has the same tan(FOV/2)*near
// reconstruction, so substituting an asymmetric projection alone is incorrect.
inline bool eyeGeometry(float left,float right,float up,float down,int eyeWidth,int eyeHeight,
                        int allocationLimit,EyeGeometry& output) {
    Matrix validation{};
    if(!perspective(left,right,up,down,.1f,10,false,false,validation)||
       left>=0||right<=0||up<=0||down>=0||eyeWidth<=0||eyeHeight<=0||
       allocationLimit<=0||allocationLimit>32768||eyeWidth>allocationLimit||eyeHeight>allocationLimit) return false;
    double l=std::tan(double(left)),r=std::tan(double(right)),u=std::tan(double(up)),d=std::tan(double(down));
    double horizontal=std::max(-l,r),vertical=std::max(-d,u);
    EyeGeometry value{};
    value.fovY=float(2*std::atan(vertical));value.aspect=float(horizontal/vertical);
    value.minU=(l+horizontal)/(2*horizontal);value.maxU=(r+horizontal)/(2*horizontal);
    value.minV=(d+vertical)/(2*vertical);value.maxV=(u+vertical)/(2*vertical);
    double requiredW=std::ceil(eyeWidth/(value.maxU-value.minU));
    double requiredH=std::ceil(eyeHeight/(value.maxV-value.minV));
    if(requiredW>allocationLimit||requiredH>allocationLimit) return false;
    value.width=(int(requiredW)+1)&~1;value.height=(int(requiredH)+1)&~1;
    int rectangle[4]{};
    if(!value.crop(value.width,value.height,rectangle)) return false;
    // Pixel-edge rounding must never silently lose requested runtime density.
    if(rectangle[2]-rectangle[0]<eyeWidth) value.width+=2;
    if(rectangle[3]-rectangle[1]<eyeHeight) value.height+=2;
    if(value.width>allocationLimit||value.height>allocationLimit) return false;
    output=value;return true;
}
// Late HUD replay (gui_hooks.cpp copyBack): the native 2D HUD is drawn head-locked over the
// whole symmetric eye target, but only the runtime crop of it is shown. With a smaller upward
// than downward FOV the top of the target is cut (maxV<1), hiding stock top-edge labels such
// as the training grounds timer (ImGui_DoLabelExt at 2.5% from the top). HudBand is the
// vertical range visible in BOTH eyes, in the HUD's NDC (-1 bottom, +1 top), so the clamp
// below gives both eyes the same vertical placement (fusable). Horizontal is not changed.
struct HudBand {float low=-1,high=1;};
// crops: geometry[eye].crop() of each eye (GL pixel rows, bottom origin) in the render target;
// viewport: the GL viewport the HUD ortho maps onto (x,y,w,h).
inline bool hudVisibleBand(const int (&crops)[2][4],const int (&viewport)[4],HudBand& band) {
    if(viewport[3]<=0)return false;
    double low=-1,high=1;
    for(const auto& crop:crops) {
        if(crop[3]<=crop[1])return false;
        low=std::max(low,2.*(crop[1]-viewport[1])/viewport[3]-1);
        high=std::min(high,2.*(crop[3]-viewport[1])/viewport[3]-1);
    }
    if(!(high-low>.2))return false;
    band={float(low),float(high)};return true;
}
// One HUD draw record's extent in the HUD's NDC (left/right only bound its width). movable: a
// plain (unrotated) quad whose scissor rectangle, if any, covers the visible band.
struct HudSpan {float low=0,high=0;bool movable=false;float left=0,right=0;};
namespace hud_clamp {
// Records taller than this fraction of the visible band (full-screen fades, sketchbook,
// large panels) are backgrounds and keep their native placement.
constexpr float maxHeight=.25f;
// Records wider than this (NDC, of 2) are edge furniture (letterbox bars, edge strips,
// full-width fades), never a label: moving them inward would cover the view.
constexpr float maxWidth=1.5f;
// A moved group ends this fraction of the band inside the edge (lens edge blur).
constexpr float inset=.03f;
constexpr float epsilon=1e-4f;
}
// Records already fully visible never move. Records cut by the top (bottom) of the band seed a
// group; records whose vertical centre lies inside the seeds' span (the rest of the same text
// line: glyphs are separate records of differing heights) join it. The whole group moves by one
// NDC shift so its top (bottom) lands inset inside the band. Returns the number of moved spans.
inline unsigned hudCropShifts(const HudSpan* spans,unsigned count,HudBand band,float* shifts) {
    for(unsigned i=0;i<count;++i)shifts[i]=0;
    const float size=band.high-band.low;
    if(!spans||!shifts||!(size>.2f)||!(band.low>=-1.f)||!(band.high<=1.f))return 0;
    auto eligible=[&](const HudSpan& s){
        return s.movable&&std::isfinite(s.low)&&std::isfinite(s.high)&&s.high>s.low&&
               s.high-s.low<=hud_clamp::maxHeight*size&&s.high>-1.f&&s.low<1.f&&
               std::isfinite(s.left)&&std::isfinite(s.right)&&std::fabs(s.right-s.left)<=hud_clamp::maxWidth;
    };
    unsigned moved=0;
    for(int side=0;side<2;++side) {   // 0: top edge, 1: bottom edge
        float seedLow=2,seedHigh=-2;bool any=false;
        for(unsigned i=0;i<count;++i) {
            const auto& s=spans[i];
            if(!eligible(s)||shifts[i]!=0)continue;
            if(side==0?s.high>band.high+hud_clamp::epsilon:s.low<band.low-hud_clamp::epsilon){
                seedLow=std::min(seedLow,s.low);seedHigh=std::max(seedHigh,s.high);any=true;
            }
        }
        if(!any)continue;
        float groupLow=seedLow,groupHigh=seedHigh;
        for(unsigned i=0;i<count;++i) {
            const auto& s=spans[i];
            if(!eligible(s)||shifts[i]!=0)continue;
            const float centre=.5f*(s.low+s.high);
            if(centre>=seedLow&&centre<=seedHigh){groupLow=std::min(groupLow,s.low);groupHigh=std::max(groupHigh,s.high);}
        }
        const float shift=side==0?(band.high-hud_clamp::inset*size)-groupHigh:(band.low+hud_clamp::inset*size)-groupLow;
        if(side==0?!(shift<0):!(shift>0))continue;
        for(unsigned i=0;i<count;++i) {
            const auto& s=spans[i];
            if(!eligible(s)||shifts[i]!=0)continue;
            const float centre=.5f*(s.low+s.high);
            if(centre>=seedLow&&centre<=seedHigh){shifts[i]=shift;++moved;}
        }
    }
    return moved;
}
}
