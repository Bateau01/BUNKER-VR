// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <cstdint>
#include <cstring>

namespace bvr {
// S26EE invariant: resolve samples at identical source dimensions BEFORE any
// crop or resize. Never reuse a previous frame after a failed resolve.
class MultisampleStage {
    using Bind=void(APIENTRY*)(GLenum,GLuint);
    using Gen=void(APIENTRY*)(GLsizei,GLuint*);
    using Delete=void(APIENTRY*)(GLsizei,const GLuint*);
    Bind bind=nullptr,bindBuffer=nullptr;
    Gen gen=nullptr;
    Delete remove=nullptr;
    void(APIENTRY* attach)(GLenum,GLenum,GLenum,GLuint,GLint)=nullptr;
    GLenum(APIENTRY* status)(GLenum)=nullptr;
    void(APIENTRY* blit)(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum)=nullptr;
    HGLRC context=nullptr;
    GLuint fbo=0,texture=0;
    int width=0,height=0;
    template<class T> bool load(T& out,const char* name) {
        auto p=wglGetProcAddress(name);auto value=reinterpret_cast<uintptr_t>(p);
        if(value<=3||value==~uintptr_t(0))return false;
        static_assert(sizeof(out)==sizeof(p));std::memcpy(&out,&p,sizeof(out));return true;
    }
public:
    bool prepare(GLuint source,int w,int h,GLuint& result) {
        if(w<=0||h<=0||!wglGetCurrentContext())return false;
        if(!context) {
            if(!load(bind,"glBindFramebuffer")||!load(bindBuffer,"glBindBuffer")||
               !load(gen,"glGenFramebuffers")||!load(remove,"glDeleteFramebuffers")||
               !load(attach,"glFramebufferTexture2D")||!load(status,"glCheckFramebufferStatus")||
               !load(blit,"glBlitFramebuffer"))return false;
            context=wglGetCurrentContext();
        }
        if(context!=wglGetCurrentContext()||(fbo&&source==fbo))return false;
        GLint rd=0,dr=0,samples=0;glGetIntegerv(0x8CAA,&rd);glGetIntegerv(0x8CA6,&dr);
        bind(0x8D40,source);glGetIntegerv(0x80A9,&samples);
        bool complete=status(0x8D40)==0x8CD5;
        bind(0x8CA8,rd);bind(0x8CA9,dr);
        if(!complete)return false;
        if(!samples){result=source;return true;}
        GLint maxSize=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxSize);
        if(w>maxSize||h>maxSize)return false;
        GLint tex=0,unpack=0,selection=0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex);glGetIntegerv(0x88EF,&unpack);
        GLboolean scissor=glIsEnabled(GL_SCISSOR_TEST),srgb=glIsEnabled(0x8DB9),discard=glIsEnabled(0x8C89);
        glDisable(GL_SCISSOR_TEST);glDisable(0x8DB9);glDisable(0x8C89);bindBuffer(0x88EC,0);
        if(!fbo)gen(1,&fbo);if(!texture)glGenTextures(1,&texture);
        glBindTexture(GL_TEXTURE_2D,texture);
        bool ok=fbo&&texture;
        if(ok&&(width!=w||height!=h)) {
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            GLint aw=0,ah=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&aw);
            glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&ah);
            ok=aw==w&&ah==h;
            if(ok){width=w;height=h;}
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        }
        bind(0x8CA8,source);glGetIntegerv(GL_READ_BUFFER,&selection);
        glReadBuffer(source?0x8CE0:GL_BACK);
        bind(0x8CA9,fbo);attach(0x8CA9,0x8CE0,GL_TEXTURE_2D,texture,0);glDrawBuffer(0x8CE0);
        ok=ok&&status(0x8CA9)==0x8CD5;
        if(ok){blit(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);ok=glGetError()==GL_NO_ERROR;}
        glReadBuffer(selection);bind(0x8CA8,rd);bind(0x8CA9,dr);
        glBindTexture(GL_TEXTURE_2D,tex);bindBuffer(0x88EC,unpack);
        if(scissor)glEnable(GL_SCISSOR_TEST);if(srgb)glEnable(0x8DB9);if(discard)glEnable(0x8C89);
        if(ok)result=fbo;
        return ok;
    }
    void shutdown() {
        if(context&&context==wglGetCurrentContext()) {
            if(fbo)remove(1,&fbo);if(texture)glDeleteTextures(1,&texture);
            fbo=texture=0;width=height=0;context=nullptr;
        }
    }
};
}
