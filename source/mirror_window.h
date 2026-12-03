// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "mirror_fit.h"
#include <windows.h>
#include <GL/gl.h>
#include <algorithm>
namespace bvr {
inline bool mirrorVisibleRect(int dw,int dh,int cw,int ch,int left,int top,int right,int bottom,int (&rect)[4]) {
    if(dw<1||dh<1||cw<1||ch<1||dw>32768||dh>32768||cw>32768||ch>32768)return false;
    left=std::max(left,0);top=std::max(top,0);right=std::min(right,cw);bottom=std::min(bottom,ch);
    if(right<=left||bottom<=top)return false;
    const int x0=int(int64_t(left)*dw/cw),x1=int(int64_t(right)*dw/cw);
    const int y0=dh-int(int64_t(bottom)*dh/ch),y1=dh-int(int64_t(top)*dh/ch);
    rect[0]=x0;rect[1]=y0;rect[2]=x1-x0;rect[3]=y1-y0;
    return rect[2]>0&&rect[3]>0;
}
inline bool mirrorWindowRect(int width,int height,int (&rect)[4]) {
    if(!mirrorFit(width,height,width,height,rect))return false;
    HWND window=WindowFromDC(wglGetCurrentDC());RECT client{};POINT origin{};
    MONITORINFO info{};info.cbSize=sizeof(info);
    if(!window||!GetClientRect(window,&client)||!ClientToScreen(window,&origin)||
       !GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&info))return true;
    return mirrorVisibleRect(width,height,client.right-client.left,client.bottom-client.top,
        info.rcMonitor.left-origin.x,info.rcMonitor.top-origin.y,
        info.rcMonitor.right-origin.x,info.rcMonitor.bottom-origin.y,rect);
}
}
