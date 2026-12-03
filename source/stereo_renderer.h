// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "eye_geometry.h"
#include "eye_resolve.h"
#include "render_state.h"
#include "tracking_origin.h"
#include "texture_history.h"
#include "lifecycle.h"
#include "stereo_frame.h"
#include "comfort_vignette.h"

namespace bvr {
class StereoRenderer {
public:
    using RenderViewport=void (*)(void*,void*,float,uint32_t);
    using Resize=void (*)(void*,const int*,const int*);
    void configure(CameraAccess cameras,Resize resize,void* deferredTable,float* ambientClock,
                   const unsigned char* ambientEnabled,LogFunction logger) {
        access=cameras;resizeGraphics=resize;deferredVtable=deferredTable;ssaoClock=ambientClock;ssaoEnabled=ambientEnabled;log=logger;
    }
    // Called before beginning the next XR frame, with the current native scene.
    bool prepare(void* scene,XrRuntime& xr,bool desired,bool retainOrigin=false){return prepare(scene,StereoFrame::capture(xr),desired,retainOrigin);}
    bool prepare(void* scene,const StereoFrame& xr,bool desired,bool retainOrigin=false);
    bool render(void* scene,void* viewport,float delta,uint32_t mask,void* playerCamera,
                const BvrLifecycle& lifecycle,XrRuntime& xr,uint64_t frame,RenderViewport original,bool& copied) {
        return render(scene,viewport,delta,mask,playerCamera,lifecycle,StereoFrame::capture(xr),frame,original,copied);
    }
    bool render(void* scene,void* viewport,float delta,uint32_t mask,void* playerCamera,
                const BvrLifecycle& lifecycle,const StereoFrame& xr,uint64_t frame,RenderViewport original,bool& copied);
    void shutdown();
    bool presentDesktop(int width,int height);
private:
    CameraAccess access{};Resize resizeGraphics=nullptr;LogFunction log=nullptr;
    EyeResolve resolve[2];bool resolveReady[2]{},configured=false,mirrorReady=false;
    float mirrorBounds[2][4]{};
    void* graphicsOwner=nullptr;
    int originalRender[2]{},renderSize[2]{};
    EyeGeometry geometry[2]{};
    EyeHistory history;TrackingOrigin origin;CutsceneSnap cutsceneSnap;
    ComfortVignette vignette;
    TextureHistory ambientHistory;
    void* deferredVtable=nullptr;float* ssaoClock=nullptr;const unsigned char* ssaoEnabled=nullptr;
    uint64_t renderCount=0;
};
}
