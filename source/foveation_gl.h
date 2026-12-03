// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include "foveation_math.h"
#include <cstring>
#include <vector>
namespace bvr {
// Context-owned shading resources. No engine pointers or worker GL access.
class FoveationGL {
    friend struct FoveationGLFixture;
    HGLRC context=nullptr;
    DWORD owner=0;
    bool tried=false,ready=false,active=false;
    GLuint texture=0;
    int columns=0,rows=0,tileW=0,tileH=0;
    GLint oldRate=0;
    GLuint oldPalette[3]{};
    LogFunction log=nullptr;
    unsigned errors=0;
    std::vector<uint8_t> pixels;
    void(APIENTRY* storage)(GLenum,GLsizei,GLenum,GLsizei,GLsizei)=nullptr;
    void(APIENTRY* bindBuffer)(GLenum,GLuint)=nullptr;
    void(APIENTRY* rateBind)(GLuint)=nullptr;
    void(APIENTRY* palette)(GLuint,GLuint,GLsizei,const GLenum*)=nullptr;
    void(APIENTRY* getPalette)(GLuint,GLuint,GLenum*)=nullptr;
    template<class T>bool load(T& out,const char* name){auto p=wglGetProcAddress(name);auto v=reinterpret_cast<intptr_t>(p);out=nullptr;if(v>3&&v!=-1)std::memcpy(&out,&p,sizeof(out));return out!=nullptr;}
    static GLenum drain(){GLenum first=0;for(unsigned i=0;i<16;++i){GLenum e=glGetError();if(!e)break;if(!first)first=e;}return first;}
    bool initialize(LogFunction logger){
        const auto current=wglGetCurrentContext();if(!current)return false;
        if(context&&context!=current)return false; // old context must retire explicitly
        if(tried)return ready;
        context=current;owner=GetCurrentThreadId();tried=true;log=logger;
        const char* names=reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        const char* match=names?std::strstr(names,"GL_NV_shading_rate_image"):nullptr;
        if(!match||(match!=names&&match[-1]!=' ')||(match[24]&&match[24]!=' '))return false;
        if(!load(storage,"glTexStorage2D")||!load(bindBuffer,"glBindBuffer")||!load(rateBind,"glBindShadingRateImageNV")||
           !load(palette,"glShadingRateImagePaletteNV")||!load(getPalette,"glGetShadingRateImagePaletteNV"))return false;
        glGetIntegerv(0x955c,&tileW);glGetIntegerv(0x955d,&tileH);
        ready=tileW>0&&tileH>0&&tileW<=256&&tileH<=256;
        if(log)log("Optional foveation capability=%d tiles=%dx%d; native opaque materials only",ready,tileW,tileH);
        return ready;
    }
public:
    // Returns false without shading changes for unsupported/foreign contexts,
    // prior active VRS, invalid geometry or a failed allocation/upload.
    bool begin(int width,int height,float tangentX,float tangentY,Vec3 gaze,FoveationConfig config,float guard,LogFunction logger){
        if(active||!initialize(logger)||GetCurrentThreadId()!=owner||wglGetCurrentContext()!=context||glIsEnabled(0x9563))return false;
        if(width<1||height<1||width>32768||height>32768)return false;
        const int w=(width+tileW-1)/tileW,h=(height+tileH-1)/tileH;
        if(w>512||h>512)return false;
        pixels.resize(size_t(w)*h);
        if(!foveationMask(pixels.data(),w,h,width,height,tileW,tileH,tangentX,tangentY,gaze,config,guard))return false;
        const GLenum prior=drain();if(prior&&log&&errors++<4)log("Foveation observed prior GL error=0x%x; origin unassigned",prior);
        GLint oldTexture=0,oldBuffer=0,unpack[4]{};
        constexpr GLenum keys[]{GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS};
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&oldTexture);glGetIntegerv(0x88ef,&oldBuffer);glGetIntegerv(0x955b,&oldRate);
        for(unsigned i=0;i<4;++i){glGetIntegerv(keys[i],&unpack[i]);glPixelStorei(keys[i],i==0?1:0);}
        bindBuffer(0x88ec,0);
        // Allocate a replacement before deleting the old texture. A failed
        // allocation never leaves a remembered successful target size.
        GLuint replaced=0;
        if(!texture||columns!=w||rows!=h){
            replaced=texture;texture=0;columns=rows=0;glGenTextures(1,&texture);
            glBindTexture(GL_TEXTURE_2D,texture);storage(GL_TEXTURE_2D,1,0x8232,w,h);
        }else glBindTexture(GL_TEXTURE_2D,texture);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,0x8d94,GL_UNSIGNED_BYTE,pixels.data());
        glBindTexture(GL_TEXTURE_2D,GLuint(oldTexture));bindBuffer(0x88ec,GLuint(oldBuffer));
        for(unsigned i=0;i<4;++i)glPixelStorei(keys[i],unpack[i]);
        GLenum failure=drain();
        if(!failure){
            for(unsigned i=0;i<3;++i)getPalette(0,i,&oldPalette[i]);
            constexpr GLenum rates[]{0x9565,0x9568,0x956b};
            palette(0,0,3,rates);rateBind(texture);failure=drain();
            if(!failure){glEnable(0x9563);failure=drain();}
            if(failure){glDisable(0x9563);rateBind(GLuint(oldRate));palette(0,0,3,oldPalette);}
        }
        if(replaced)glDeleteTextures(1,&replaced);
        if(failure){
            if(texture)glDeleteTextures(1,&texture);texture=0;columns=rows=0;
            if(log&&errors++<4)log("Foveation setup error=0x%x; full-rate rendering retained",failure);
            return false;
        }
        columns=w;rows=h;active=true;return true;
    }
    void end(){
        if(!active||wglGetCurrentContext()!=context||GetCurrentThreadId()!=owner)return;
        glDisable(0x9563);rateBind(GLuint(oldRate));palette(0,0,3,oldPalette);active=false;
    }
    void shutdown(){
        if(context&&(wglGetCurrentContext()!=context||GetCurrentThreadId()!=owner))return;
        end();if(texture)glDeleteTextures(1,&texture);
        texture=0;columns=rows=0;ready=tried=false;context=nullptr;owner=0;pixels.clear();
    }
};
}
