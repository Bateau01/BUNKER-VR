// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"

namespace bvr {
// Lossless per-eye storage for a native 2D temporal attachment. The native
// object and its sampler parameters remain owned by HPL. All entry points are
// graphics-thread only. end() returns the attachment to its pre-pair contents.
class TextureHistory {
public:
    bool initialize(LogFunction logger);
    bool begin(GLuint nativeFramebuffer,bool resetHistory);
    bool select(unsigned eye);
    bool capture(unsigned eye);
    void end();
    void reset() {valid[0]=valid[1]=false;}
    void shutdown();
private:
    template<class T> bool load(T& function,const char* name);
    using Gen=void(APIENTRY*)(GLsizei,GLuint*);
    using Delete=void(APIENTRY*)(GLsizei,const GLuint*);
    using Bind=void(APIENTRY*)(GLenum,GLuint);
    Gen genFramebuffers=nullptr;Delete deleteFramebuffers=nullptr;
    Bind bindFramebuffer=nullptr,bindBuffer=nullptr;
    void(APIENTRY* activeTexture)(GLenum)=nullptr;
    void(APIENTRY* getAttachment)(GLenum,GLenum,GLenum,GLint*)=nullptr;
    void(APIENTRY* attach)(GLenum,GLenum,GLenum,GLuint,GLint)=nullptr;
    GLenum(APIENTRY* check)(GLenum)=nullptr;
    void(APIENTRY* clear)(GLenum,GLint,const GLfloat*)=nullptr;
    void(APIENTRY* getBooleani)(GLenum,GLuint,GLboolean*)=nullptr;
    void(APIENTRY* colorMaski)(GLuint,GLboolean,GLboolean,GLboolean,GLboolean)=nullptr;
    void(APIENTRY* copy)(GLuint,GLenum,GLint,GLint,GLint,GLint,
                        GLuint,GLenum,GLint,GLint,GLint,GLint,GLsizei,GLsizei,GLsizei)=nullptr;
    struct State;
    void copyTexture(GLuint from,GLuint to);
    HGLRC context=nullptr;LogFunction log=nullptr;
    GLuint textures[3]{},framebuffer=0,source=0;
    GLint width=0,height=0,format=0;
    bool valid[2]{},active=false;
};
}
