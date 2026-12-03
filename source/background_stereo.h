// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "stereo_frame.h"
#include "vr_math.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>
namespace bvr {
// Actual native world rendering into two synthetic camera views. No OpenXR
// instance, controller input or desktop switching is used by this fixture.
class BackgroundStereo {
    using Bind=void(APIENTRY*)(GLenum,GLuint);
    using Generate=void(APIENTRY*)(GLsizei,GLuint*);
    using Delete=void(APIENTRY*)(GLsizei,const GLuint*);
    using Allocate=void(APIENTRY*)(GLenum,std::ptrdiff_t,const void*,GLenum);
    using Read=void(APIENTRY*)(GLenum,std::ptrdiff_t,std::ptrdiff_t,void*);
    Bind bindFramebuffer=nullptr,bindBuffer=nullptr;
    LogFunction log=nullptr;
    uint64_t hashes[2]{};unsigned ranges[2]{};
    bool copied[2]{};
    unsigned attempts=0,pairs=0;
    bool restored=false;
    std::wstring requestLabel;unsigned requestSaved=0,requestFrames=0;
    unsigned requestPairCount=1,requestPairIndex=0;
    static constexpr int seriesSize=320;
    static constexpr std::size_t seriesBytes=seriesSize*seriesSize*4;
    struct SeriesEye {
        bool captured=false,gpu=false;
        std::vector<unsigned char> pixels;
    };
    std::array<SeriesEye,8> series{};
    std::array<GLuint,8> seriesBuffers{};
    HGLRC seriesContext=nullptr;
    Delete deleteSeriesBuffers=nullptr;
    Read readSeriesBuffer=nullptr;
    std::wstring directory;
    bool saveImage(const std::wstring& name,int width,int height,std::vector<unsigned char> pixels) {
        if(directory.empty())return false;
        // These are opaque desktop/eye RGB diagnostics. Native framebuffer
        // alpha is not transparency; BMP viewers otherwise hide valid pixels.
        // Modify only this by-value screenshot copy, never a render texture.
        for(size_t i=0;i<pixels.size();i+=4){std::swap(pixels[i],pixels[i+2]);pixels[i+3]=255;}
        const auto path=directory+L"\\"+name+L".bmp";
        HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE){log("Background image could not be created: error=%lu",GetLastError());return false;}
        BITMAPFILEHEADER header{};BITMAPINFOHEADER info{};
        header.bfType=0x4d42;header.bfOffBits=sizeof(header)+sizeof(info);header.bfSize=header.bfOffBits+static_cast<DWORD>(pixels.size());
        info.biSize=sizeof(info);info.biWidth=width;info.biHeight=height;info.biPlanes=1;info.biBitCount=32;info.biSizeImage=static_cast<DWORD>(pixels.size());
        DWORD written=0;
        bool ok=WriteFile(file,&header,sizeof(header),&written,nullptr)&&written==sizeof(header);
        ok=ok&&WriteFile(file,&info,sizeof(info),&written,nullptr)&&written==sizeof(info);
        ok=ok&&WriteFile(file,pixels.data(),static_cast<DWORD>(pixels.size()),&written,nullptr)&&written==pixels.size();
        CloseHandle(file);return ok;
    }
    template<typename Procedure=Bind>
    static Procedure load(const char* name) {
        const auto address=reinterpret_cast<uintptr_t>(wglGetProcAddress(name));
        return address>3&&address!=~uintptr_t(0)?reinterpret_cast<Procedure>(address):nullptr;
    }
    void finishSeries() {
        const bool ownsBuffers=seriesContext&&wglGetCurrentContext()==seriesContext;
        GLint old=0;
        if(ownsBuffers)glGetIntegerv(0x88ED,&old);
        for(unsigned i=0;i<series.size();++i) {
            auto& sample=series[i];
            if(!sample.captured)continue;
            bool ready=!sample.gpu;
            if(sample.gpu&&ownsBuffers) {
                sample.pixels.resize(seriesBytes);
                bindBuffer(0x88EB,seriesBuffers[i]);
                readSeriesBuffer(0x88EB,0,seriesBytes,sample.pixels.data());
                ready=glGetError()==GL_NO_ERROR;
            }
            unsigned low=765,high=0;
            if(ready)for(std::size_t j=0;j<sample.pixels.size();j+=4) {
                const unsigned value=unsigned(sample.pixels[j])+sample.pixels[j+1]+sample.pixels[j+2];
                low=std::min(low,value);high=std::max(high,value);
            }
            const auto pair=requestPairCount>1?L"-pair"+std::to_wstring(i/2):L"";
            const auto name=requestLabel+L"-"+std::to_wstring(GetCurrentProcessId())+
                pair+L"-eye"+std::to_wstring(i%2);
            const bool saved=ready&&saveImage(name,seriesSize,seriesSize,std::move(sample.pixels));
            log("Background stereo request image saved: label=%ls eye=%u range=%u passed=%d",requestLabel.c_str(),i%2,ready?high-low:0u,saved);
            sample={};
        }
        if(ownsBuffers) {
            bindBuffer(0x88EB,static_cast<GLuint>(old));
            deleteSeriesBuffers(static_cast<GLsizei>(seriesBuffers.size()),seriesBuffers.data());
        }
        seriesBuffers.fill(0);seriesContext=nullptr;
    }
    void prepareSeries() {
        // The series verifies the live render/step cadence. Keep readback and
        // file synchronization after the last observed pair.
        if(!startupDone())return;
        if(!bindBuffer)bindBuffer=load("glBindBuffer");
        const auto generate=load<Generate>("glGenBuffers");
        const auto allocate=load<Allocate>("glBufferData");
        deleteSeriesBuffers=load<Delete>("glDeleteBuffers");
        readSeriesBuffer=load<Read>("glGetBufferSubData");
        if(!bindBuffer||!generate||!allocate||!deleteSeriesBuffers||!readSeriesBuffer)return;
        seriesContext=wglGetCurrentContext();
        if(!seriesContext)return;
        GLint old=0;glGetIntegerv(0x88ED,&old);
        const auto count=static_cast<GLsizei>(2*requestPairCount);
        generate(count,seriesBuffers.data());
        for(GLsizei i=0;i<count;++i) {
            bindBuffer(0x88EB,seriesBuffers[i]);
            allocate(0x88EB,seriesBytes,nullptr,0x88E1);
        }
        bindBuffer(0x88EB,static_cast<GLuint>(old));
        if(glGetError()!=GL_NO_ERROR) {
            deleteSeriesBuffers(static_cast<GLsizei>(seriesBuffers.size()),seriesBuffers.data());
            seriesBuffers.fill(0);seriesContext=nullptr;
        }
        log("Background stereo series readback: label=%ls queued=%d",requestLabel.c_str(),seriesContext!=nullptr);
    }
    bool receive(unsigned eye,GLuint source,int width,int height) {
        if(!bindFramebuffer||!bindBuffer||eye>=2||width!=320||height!=320)return false;
        // Keep drawing both eyes during the full request. Read back a given
        // eye only once per requested pair, including single-pair captures.
        if(startupDone() && ((continuous && !requestFrames) ||
            (requestFrames && (requestPairIndex>=requestPairCount || (requestSaved&(1u<<eye)))))){
            copied[eye]=true;return true;
        }
        GLint oldRead=0,oldSelection=0,sourceSelection=0,packBuffer=0;
        glGetIntegerv(0x8CAA,&oldRead);glGetIntegerv(GL_READ_BUFFER,&oldSelection);
        glGetIntegerv(0x88ED,&packBuffer);
        const GLenum keys[]{GL_PACK_ALIGNMENT,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS};
        GLint saved[4]{};
        for(unsigned i=0;i<4;++i){glGetIntegerv(keys[i],&saved[i]);glPixelStorei(keys[i],i==0?1:0);}
        const bool recordingSeries=startupDone()&&!requestLabel.empty()&&
            requestPairIndex<requestPairCount&&!(requestSaved&(1u<<eye));
        const unsigned sampleIndex=requestPairIndex*2+eye;
        const GLuint queued=recordingSeries&&seriesContext==wglGetCurrentContext()?seriesBuffers[sampleIndex]:0;
        bindBuffer(0x88EB,queued);bindFramebuffer(0x8CA8,source);
        glGetIntegerv(GL_READ_BUFFER,&sourceSelection);glReadBuffer(0x8CE0);
        std::vector<unsigned char> pixels;
        if(!queued)pixels.resize(size_t(width)*height*4);
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,queued?nullptr:pixels.data());
        const GLenum error=glGetError();
        glReadBuffer(sourceSelection);bindFramebuffer(0x8CA8,oldRead);glReadBuffer(oldSelection);
        bindBuffer(0x88EB,packBuffer);
        for(unsigned i=0;i<4;++i)glPixelStorei(keys[i],saved[i]);
        if(error!=GL_NO_ERROR){log("Background stereo readback failed: eye=%u error=%x",eye,error);return false;}
        if(recordingSeries) {
            series[sampleIndex]={true,queued!=0,std::move(pixels)};
            requestSaved|=1u<<eye;
            copied[eye]=true;
            return true;
        }
        uint64_t hash=14695981039346656037ull;unsigned low=765,high=0;
        for(size_t i=0;i<pixels.size();i+=4) {
            const unsigned value=unsigned(pixels[i])+pixels[i+1]+pixels[i+2];
            low=std::min(low,value);high=std::max(high,value);
            for(unsigned c=0;c<3;++c){hash^=pixels[i+c];hash*=1099511628211ull;}
        }
        if(attempts==5)log("Background stereo image saved: eye=%u passed=%d",eye,
            saveImage(L"stereo-"+std::to_wstring(GetCurrentProcessId())+L"-eye"+std::to_wstring(eye),width,height,pixels));
        // A scripted mid-history request (private, e.g. the open bag panel):
        // the first eye pair of the request is saved under its label.
        if(!requestLabel.empty()&&requestPairIndex<requestPairCount&&!(requestSaved&(1u<<eye))){
            requestSaved|=1u<<eye;
            const auto pair=requestPairCount>1?L"-pair"+std::to_wstring(requestPairIndex):L"";
            const bool saved=saveImage(requestLabel+L"-"+std::to_wstring(GetCurrentProcessId())+pair+L"-eye"+std::to_wstring(eye),width,height,pixels);
            log("Background stereo request image saved: label=%ls eye=%u range=%u passed=%d",requestLabel.c_str(),eye,high-low,saved);
        }
        hashes[eye]=hash;ranges[eye]=high-low;copied[eye]=true;return true;
    }
public:
    // R13 #2: the synthetic eye pairs keep the hands the synthetic source posed.
    bool keepHands=false;
    void initialize(LogFunction logger,const std::wstring& output){log=logger;directory=output;}
    bool captureEye(unsigned attempt,unsigned eye,GLuint source,int width,int height) {
        // Explicit private native/OpenXR observation, separate from frame().
        // Never substitute these dimensions or poses into the XR transport.
        if(attempt>2||eye>1||width<1||height<1||width>4096||height>4096)return false;
        if(!bindFramebuffer)bindFramebuffer=load("glBindFramebuffer");
        if(!bindBuffer)bindBuffer=load("glBindBuffer");
        if(!bindFramebuffer||!bindBuffer)return false;
        GLint oldRead=0,oldSelection=0,sourceSelection=0,packBuffer=0;
        glGetIntegerv(0x8CAA,&oldRead);glGetIntegerv(GL_READ_BUFFER,&oldSelection);
        glGetIntegerv(0x88ED,&packBuffer);
        const GLenum keys[]{GL_PACK_ALIGNMENT,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS};
        GLint saved[4]{};
        for(unsigned i=0;i<4;++i){glGetIntegerv(keys[i],&saved[i]);glPixelStorei(keys[i],i==0?1:0);}
        bindBuffer(0x88EB,0);bindFramebuffer(0x8CA8,source);
        glGetIntegerv(GL_READ_BUFFER,&sourceSelection);glReadBuffer(0x8CE0);
        std::vector<unsigned char> pixels(size_t(width)*height*4);
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        const GLenum error=glGetError();
        glReadBuffer(sourceSelection);bindFramebuffer(0x8CA8,oldRead);glReadBuffer(oldSelection);
        bindBuffer(0x88EB,packBuffer);
        for(unsigned i=0;i<4;++i)glPixelStorei(keys[i],saved[i]);
        return error==GL_NO_ERROR&&saveImage(L"openxr-"+std::to_wstring(GetCurrentProcessId())+
            L"-pair"+std::to_wstring(attempt)+L"-eye"+std::to_wstring(eye),width,height,pixels);
    }
    bool captureMenu(int width,int height,const std::wstring& label=L"menu") {
        if(width<1||height<1||width>4096||height>4096)return false;
        if(!bindFramebuffer)bindFramebuffer=load("glBindFramebuffer");
        if(!bindBuffer)bindBuffer=load("glBindBuffer");
        if(!bindFramebuffer||!bindBuffer)return false;
        GLint oldRead=0,oldSelection=0,sourceSelection=0,packBuffer=0;
        glGetIntegerv(0x8CAA,&oldRead);glGetIntegerv(GL_READ_BUFFER,&oldSelection);
        glGetIntegerv(0x88ED,&packBuffer);
        const GLenum keys[]{GL_PACK_ALIGNMENT,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS};
        GLint saved[4]{};
        for(unsigned i=0;i<4;++i){glGetIntegerv(keys[i],&saved[i]);glPixelStorei(keys[i],i==0?1:0);}
        bindBuffer(0x88EB,0);bindFramebuffer(0x8CA8,0);
        glGetIntegerv(GL_READ_BUFFER,&sourceSelection);glReadBuffer(GL_BACK);
        std::vector<unsigned char> pixels(size_t(width)*height*4);
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        const GLenum error=glGetError();
        glReadBuffer(sourceSelection);bindFramebuffer(0x8CA8,oldRead);glReadBuffer(oldSelection);
        bindBuffer(0x88EB,packBuffer);
        for(unsigned i=0;i<4;++i)glPixelStorei(keys[i],saved[i]);
        return error==GL_NO_ERROR&&saveImage(label+L"-"+std::to_wstring(GetCurrentProcessId()),width,height,pixels);
    }
    // R37 debug pass 1 (r37h subfollow: the subtitle follow state machine and its panel are only
    // updated by an eye render, and these synthetic eyes rendered only for startup pairs and capture
    // requests): `continuous` (private, BUNKER_VR_BACKGROUND_STEREO_CONTINUOUS) renders the synthetic
    // eyes on every frame, as a headset does, without saving or logging them.
    bool continuous=false;
    bool startupDone()const{return !(pairs<6&&attempts<120);}
    bool needsRestoration()const{return !restored&&startupDone()&&requestFrames==0;}
    // R37 debug pass 1: in continuous mode the synthetic eyes are placed on the synthetic source head
    // (its published position and head-look rotation, set by the caller before frame()), as a headset
    // renders from the HMD pose; otherwise they stay on the native camera (head identity).
    bool headSet=false;Vec3 headPosition{};Quat headRotation{0,0,0,1};
    bool wanted()const{return continuous||(pairs<6&&attempts<120)||requestFrames>0;}
    // Private: render a few more synthetic eye pairs now and save the first.
    void request(const std::wstring& label,unsigned pairCount){
        if(!requestLabel.empty())finishSeries();
        requestLabel=label;requestSaved=0;requestFrames=4;
        requestPairCount=std::clamp(pairCount,1u,4u);requestPairIndex=0;
        log("Background stereo request: label=%ls",label.c_str());
        prepareSeries();
    }
    StereoFrame frame() {
        if(!bindFramebuffer)bindFramebuffer=load("glBindFramebuffer");
        if(!bindBuffer)bindBuffer=load("glBindBuffer");
        StereoFrame f;f.transport=this;f.retainHands=keepHands;
        f.privateObserveView=requestFrames>0&&requestPairCount>1&&requestPairIndex<requestPairCount;
        f.copy=[](void* owner,unsigned eye,GLuint source,int width,int height){return static_cast<BackgroundStereo*>(owner)->receive(eye,source,width,height);};
        f.renderable=f.validViews=f.validHead=true;f.generation=1;
        // R88 private parity fixture (BUNKER_VR_PARITY_ASYMMETRIC_FOV=1): mirrored
        // asymmetric eye FOVs like a headset's, so the native enclosing render is
        // larger than the delivered crop (here 386x334 for 320x320).
        static const bool asymmetric=[]{wchar_t v[4]{};return GetEnvironmentVariableW(L"BUNKER_VR_PARITY_ASYMMETRIC_FOV",v,4)==1&&v[0]==L'1';}();
        for(unsigned eye=0;eye<2;++eye) {
            f.widths[eye]=f.heights[eye]=320;
            f.views[eye].pose.orientation.w=1;f.views[eye].pose.position.x=eye?.032f:-.032f;
            f.views[eye].fov=asymmetric?(eye?XrFovf{-.60f,.80f,.70f,-.74f}:XrFovf{-.80f,.60f,.70f,-.74f}):XrFovf{-.7f,.7f,.7f,-.7f};
        }
        if(continuous&&headSet){
            Matrix head;
            if(poseMatrix(headRotation,headPosition,head)){
                const XrQuaternionf q{headRotation.x,headRotation.y,headRotation.z,headRotation.w};
                f.head.orientation=q;f.head.position={headPosition.x,headPosition.y,headPosition.z};
                for(unsigned eye=0;eye<2;++eye){
                    const Vec3 at=transform(head,Vec3{eye?.032f:-.032f,0,0});
                    f.views[eye].pose.orientation=q;f.views[eye].pose.position={at.x,at.y,at.z};
                }
            }
        }
        return f;
    }
    void begin(uint64_t step,uint64_t frame){
        copied[0]=copied[1]=false;
        if(requestFrames>0&&requestPairCount>1){
            requestPairIndex=4-requestFrames;
            if(requestPairIndex<requestPairCount){
                requestSaved=0;
                log("Background stereo request pair: label=%ls pair=%u step=%llu frame=%llu",requestLabel.c_str(),requestPairIndex,
                    static_cast<unsigned long long>(step),static_cast<unsigned long long>(frame));
            }
        }
    }
    void finish(bool rendered,bool output,bool cameraRestored) {
        // Frames rendered for a request after the startup pairs never count as
        // startup pairs or attempts (the startup verdict is already logged).
        const bool startupDone=!(pairs<6&&attempts<120);
        if(continuous&&startupDone&&requestFrames==0)return;
        if(requestFrames>0){
            if(--requestFrames==0){finishSeries();requestLabel.clear();}
            if(startupDone){log("Background stereo request frame: rendered=%d copied=%d/%d cameraRestored=%d",
                rendered&&output,copied[0],copied[1],cameraRestored);return;}
        }
        ++attempts;
        const bool valid=rendered&&output&&copied[0]&&copied[1]&&ranges[0]>8&&ranges[1]>8&&hashes[0]!=hashes[1]&&cameraRestored;
        if(valid)++pairs;
        log("Background stereo pair: attempt=%u accepted=%d pairs=%u copied=%d/%d range=%u/%u hashes=%llx/%llx cameraRestored=%d",attempts,valid,pairs,copied[0],copied[1],ranges[0],ranges[1],static_cast<unsigned long long>(hashes[0]),static_cast<unsigned long long>(hashes[1]),cameraRestored);
    }
    void restoredGraphics(bool restoredSize) {
        if(restored)return;restored=true;
        log("Background stereo finished: pairs=%u attempts=%u graphicsRestored=%d passed=%d",pairs,attempts,restoredSize,pairs==6&&restoredSize);
    }
};
}
