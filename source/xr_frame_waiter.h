// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include <atomic>

namespace bvr {
// Exactly one outstanding xrWaitFrame. No OpenGL or engine calls on this worker.
// https://registry.khronos.org/OpenXR/specs/1.1/man/html/xrWaitFrame.html
class FrameWaiter {
public:
    bool start(XrSession value,PFN_xrWaitFrame function) {
        if(thread) return false;
        session=value;wait=function;stopping=false;phase=0;
        request=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        complete=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!request||!complete) {stop();return false;}
        thread=CreateThread(nullptr,0,entry,this,0,nullptr);
        if(!thread) {stop();return false;}
        return true;
    }
    bool take(bool block,XrFrameState& state,XrResult& result) {
        if(!thread) return false;
        if(phase.load(std::memory_order_acquire)==0) {
            phase.store(1,std::memory_order_release);SetEvent(request);
        }
        if(block) while(phase.load(std::memory_order_acquire)!=2) WaitForSingleObject(complete,INFINITE);
        if(phase.load(std::memory_order_acquire)!=2) return false;
        state=output;result=outcome;phase.store(0,std::memory_order_release);return true;
    }
    void stop() {
        stopping.store(true,std::memory_order_release);
        if(request) SetEvent(request);
        // The session and loader stay alive until its sole in-flight call returns.
        if(thread) {WaitForSingleObject(thread,INFINITE);CloseHandle(thread);thread=nullptr;}
        if(request) {CloseHandle(request);request=nullptr;}
        if(complete) {CloseHandle(complete);complete=nullptr;}
        phase=0;session=XR_NULL_HANDLE;wait=nullptr;
    }
private:
    static DWORD WINAPI entry(void* parameter) {
        auto& self=*static_cast<FrameWaiter*>(parameter);
        for(;;) {
            WaitForSingleObject(self.request,INFINITE);
            if(self.stopping.load(std::memory_order_acquire)) break;
            XrFrameWaitInfo info{XR_TYPE_FRAME_WAIT_INFO};
            self.output={XR_TYPE_FRAME_STATE};
            self.outcome=self.wait(self.session,&info,&self.output);
            self.phase.store(2,std::memory_order_release);SetEvent(self.complete);
        }
        return 0;
    }
    HANDLE thread=nullptr,request=nullptr,complete=nullptr;
    std::atomic<bool> stopping{false};
    std::atomic<unsigned> phase{0}; // idle/requested/completed
    XrSession session=XR_NULL_HANDLE;
    PFN_xrWaitFrame wait=nullptr;
    XrFrameState output{XR_TYPE_FRAME_STATE};
    XrResult outcome=XR_SUCCESS;
};
}
