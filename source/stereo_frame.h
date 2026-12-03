// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
namespace bvr {
// Immutable view data for one synchronous native render traversal. Transport
// owns the destination images; the renderer never acquires/releases them.
// A private graphics fixture can use the same traversal without opening XR.
struct StereoFrame {
    XrRuntime* input=nullptr;
    void* transport=nullptr;
    bool (*copy)(void*,unsigned,GLuint,int,int)=nullptr;
    bool renderable=false,validViews=false,validHead=false;
    bool privateLeftFirst=false,privateObserveView=false;
    // Private synthetic frames only (R13 x-ray capture): keep the posed hands.
    bool retainHands=false;
    XrPosef head{{0,0,0,1},{0,0,0}};
    XrView views[2]{{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
    int widths[2]{},heights[2]{};
    uint64_t generation=0;
    bool shouldRender()const{return renderable;}
    bool viewsValid()const{return validViews;}
    bool headValid()const{return validHead;}
    const XrPosef& headPose()const{return head;}
    const XrView& view(unsigned eye)const{return views[eye];}
    int eyeWidth(unsigned eye)const{return widths[eye];}
    int eyeHeight(unsigned eye)const{return heights[eye];}
    uint64_t inputGeneration()const{return generation;}
    bool copyEye(unsigned eye,GLuint framebuffer,int width,int height)const {
        return eye<2&&copy&&copy(transport,eye,framebuffer,width,height);
    }
    static StereoFrame capture(XrRuntime& xr) {
        StereoFrame frame;frame.input=&xr;frame.transport=&xr;
        frame.copy=[](void* owner,unsigned eye,GLuint source,int width,int height) {
            return static_cast<XrRuntime*>(owner)->copyEye(eye,source,width,height);
        };
        frame.renderable=xr.shouldRender();frame.validViews=xr.viewsValid();frame.validHead=xr.headValid();
        frame.head=xr.headPose();frame.generation=xr.inputGeneration();
        for(unsigned eye=0;eye<2;++eye){frame.views[eye]=xr.view(eye);frame.widths[eye]=xr.eyeWidth(eye);frame.heights[eye]=xr.eyeHeight(eye);}
        return frame;
    }
};
}
