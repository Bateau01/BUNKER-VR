// SPDX-License-Identifier: GPL-3.0-or-later
#include "texture_history.h"
#include <algorithm>
#include <cstring>
#include <iterator>

namespace bvr {
namespace {constexpr GLenum Draw=0x8CA9,Read=0x8CA8,Attachment=0x8CE0;}
struct TextureHistory::State {
    TextureHistory& gl;
    GLint draw=0,read=0,active=0,texture=0,unpack=0;
    GLboolean scissor=0,srgb=0,discard=0,mask[4]{};
    explicit State(TextureHistory& value):gl(value) {
        glGetIntegerv(0x8CA6,&draw);glGetIntegerv(0x8CAA,&read);
        glGetIntegerv(0x84E0,&active);gl.activeTexture(0x84C0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
        glGetIntegerv(0x88EF,&unpack);gl.bindBuffer(0x88EC,0);
        scissor=glIsEnabled(GL_SCISSOR_TEST);srgb=glIsEnabled(0x8DB9);
        discard=glIsEnabled(0x8C89);glDisable(0x8C89);
        glDisable(GL_SCISSOR_TEST);glDisable(0x8DB9);
        gl.getBooleani(GL_COLOR_WRITEMASK,0,mask);gl.colorMaski(0,1,1,1,1);
    }
    ~State() {
        gl.bindFramebuffer(Draw,draw);gl.bindFramebuffer(Read,read);
        glBindTexture(GL_TEXTURE_2D,texture);gl.activeTexture(active);gl.bindBuffer(0x88EC,unpack);
        if(scissor)glEnable(GL_SCISSOR_TEST);if(srgb)glEnable(0x8DB9);if(discard)glEnable(0x8C89);
        gl.colorMaski(0,mask[0],mask[1],mask[2],mask[3]);
    }
};
template<class T> bool TextureHistory::load(T& function,const char* name) {
    auto p=wglGetProcAddress(name);auto bits=reinterpret_cast<uintptr_t>(p);
    if(bits<=3||bits==~uintptr_t(0))return false;
    static_assert(sizeof(function)==sizeof(p));std::memcpy(&function,&p,sizeof(p));return true;
}
bool TextureHistory::initialize(LogFunction logger) {
    if(context)return context==wglGetCurrentContext();
    log=logger;context=wglGetCurrentContext();if(!context)return false;
#define LOAD(field,name) if(!load(field,name)){context=nullptr;return false;}
    LOAD(genFramebuffers,"glGenFramebuffers") LOAD(deleteFramebuffers,"glDeleteFramebuffers")
    LOAD(bindFramebuffer,"glBindFramebuffer") LOAD(bindBuffer,"glBindBuffer")
    LOAD(activeTexture,"glActiveTexture") LOAD(getAttachment,"glGetFramebufferAttachmentParameteriv")
    LOAD(attach,"glFramebufferTexture2D") LOAD(check,"glCheckFramebufferStatus")
    LOAD(clear,"glClearBufferfv") LOAD(getBooleani,"glGetBooleani_v")
    LOAD(colorMaski,"glColorMaski") LOAD(copy,"glCopyImageSubData")
#undef LOAD
    genFramebuffers(1,&framebuffer);
    if(!framebuffer){context=nullptr;return false;}
    return true;
}
void TextureHistory::copyTexture(GLuint from,GLuint to) {
    copy(from,GL_TEXTURE_2D,0,0,0,0,to,GL_TEXTURE_2D,0,0,0,0,width,height,1);
}
bool TextureHistory::begin(GLuint nativeFramebuffer,bool resetHistory) {
    if(!context||context!=wglGetCurrentContext()||active||!nativeFramebuffer)return false;
    State state(*this);bindFramebuffer(Read,nativeFramebuffer);
    if(check(Read)!=0x8CD5)return false;
    GLint type=0,name=0,level=0;
    getAttachment(Read,Attachment,0x8CD0,&type);getAttachment(Read,Attachment,0x8CD1,&name);
    getAttachment(Read,Attachment,0x8CD2,&level);
    if(type!=GL_TEXTURE||name<=0||level!=0)return false;
    glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(name));
    GLint w=0,h=0,f=0;
    glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&w);
    glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&h);
    glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&f);
    // The depth/AO history is floating point. Reject unreviewed integer,
    // compressed, multisample and depth formats rather than converting them.
    if(w<=0||h<=0||w>32768||h>32768||
       (f!=0x822F&&f!=0x8230&&f!=0x881A&&f!=0x8814))return false;
    if(source!=static_cast<GLuint>(name)||width!=w||height!=h||format!=f) {
        GLuint next[3]{};glGenTextures(3,next);bool complete=true;bindFramebuffer(Draw,framebuffer);
        for(GLuint texture:next) {
            if(!texture){complete=false;break;}
            glBindTexture(GL_TEXTURE_2D,texture);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,0x813D,0);
            glTexImage2D(GL_TEXTURE_2D,0,f,w,h,0,GL_RGBA,GL_FLOAT,nullptr);
            GLint actualW=0,actualH=0;
            glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&actualW);
            glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&actualH);
            bindFramebuffer(Draw,framebuffer);attach(Draw,Attachment,GL_TEXTURE_2D,texture,0);
            if(actualW!=w||actualH!=h||check(Draw)!=0x8CD5){complete=false;break;}
        }
        attach(Draw,Attachment,GL_TEXTURE_2D,0,0);
        if(!complete){glDeleteTextures(3,next);return false;}
        glDeleteTextures(3,textures);std::copy(std::begin(next),std::end(next),std::begin(textures));
        source=static_cast<GLuint>(name);width=w;height=h;format=f;reset();
        if(log)log("Temporal eye history allocated: %dx%d format=0x%x",width,height,format);
    }
    if(resetHistory)reset();
    copyTexture(source,textures[2]);active=true;return true;
}
bool TextureHistory::select(unsigned eye) {
    if(!active||eye>1||context!=wglGetCurrentContext())return false;
    if(valid[eye])copyTexture(textures[eye],source);
    else {
        State state(*this);bindFramebuffer(Draw,framebuffer);
        attach(Draw,Attachment,GL_TEXTURE_2D,source,0);
        if(check(Draw)!=0x8CD5){attach(Draw,Attachment,GL_TEXTURE_2D,0,0);return false;}
        // deferred_ssao_temporal_frag.hpsl stores normalized depth then AO.
        // Far depth rejects the uninitialized history at nearby geometry.
        const GLfloat empty[]{1,1,0,0};clear(GL_COLOR,0,empty);
        attach(Draw,Attachment,GL_TEXTURE_2D,0,0);
    }
    return true;
}
bool TextureHistory::capture(unsigned eye) {
    if(!active||eye>1||context!=wglGetCurrentContext())return false;
    copyTexture(source,textures[eye]);valid[eye]=true;return true;
}
void TextureHistory::end() {
    if(active&&context==wglGetCurrentContext()){copyTexture(textures[2],source);active=false;}
}
void TextureHistory::shutdown() {
    if(context&&context==wglGetCurrentContext()) {
        end();glDeleteTextures(3,textures);if(framebuffer)deleteFramebuffers(1,&framebuffer);
    }
    *this=TextureHistory{};
}
}
