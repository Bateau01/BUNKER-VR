// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include "controller_button_mesh.h"

namespace bvr {
// Owns only private GL objects; never changes the native texture's parameters.
// Native symmetric eye -> runtime crop, one linear resample, then the game's
// gamma/contrast/brightness transform. The XR copy is subsequently 1:1.
class EyeResolve {
public:
    bool initialize(LogFunction logger);
    bool resolve(GLuint sourceFramebuffer,int sourceWidth,int sourceHeight,const int crop[4],
                 int width,int height,float gamma,float brightness,float contrast,
                 const ControllerButtonPicture* buttons=nullptr,const Matrix* clipFromWorld=nullptr);
    void shutdown();
    // Shader draw supports a multisampled default framebuffer without an
    // illegal scaled single-sample-to-MSAA blit. Source is our private texture.
    bool presentDesktop(int width,int height);
    bool presentCombined(const EyeResolve& right,const float* leftBounds,const float* rightBounds,int width,int height);
    GLuint framebuffer() const {return target;}
    // R88l: axis = the eye's optical axis in crop uv (0..1, GL bottom-left); null = the crop centre (as before).
    // The radial vignette is centred on it; the uniform scene fade is unchanged.
    bool drawComfort(const int crop[4],float radius,float amount,float sceneFade=0.f,const float* axis=nullptr);
    // Optional pre-HUD SMAA on the currently bound native scene framebuffer.
    // R88: a non-null crop limits every pass to the delivered rectangle plus
    // the smaa_region.h margins; pixels inside the crop are unchanged.
    bool drawSmaa(int width,int height,bool apply=true,const int* crop=nullptr,int eye=-1);
private:
    // R88l: initialize() is retried by every StereoRenderer::prepare(); a failing compile/link was retried and
    // logged every frame. After 3 consecutive failures it is retried every 30 s; shader/program logs are bounded.
    bool initializeOnce(LogFunction logger);
    void forgetContext();
    unsigned initFailures=0,glLogs=0;uint64_t initRetryAt=0;
    template<class T> bool load(T& function,const char* name);
    using Gen=void(APIENTRY*)(GLsizei,GLuint*);
    using Delete=void(APIENTRY*)(GLsizei,const GLuint*);
    using Bind=void(APIENTRY*)(GLenum,GLuint);
    using One=void(APIENTRY*)(GLuint);
    using ShaderSource=void(APIENTRY*)(GLuint,GLsizei,const char* const*,const GLint*);
    using GetObject=void(APIENTRY*)(GLuint,GLenum,GLint*);
    using ObjectLog=void(APIENTRY*)(GLuint,GLsizei,GLsizei*,char*);
    Gen genFramebuffers=nullptr,genVertexArrays=nullptr,genSamplers=nullptr;
    Delete deleteFramebuffers=nullptr,deleteVertexArrays=nullptr,deleteSamplers=nullptr;
    Bind bindFramebuffer=nullptr,bindSampler=nullptr,bindBuffer=nullptr;
    One bindVertexArray=nullptr,useProgram=nullptr,compileShader=nullptr,linkProgram=nullptr,deleteShader=nullptr,deleteProgram=nullptr;
    GLuint(APIENTRY* createShader)(GLenum)=nullptr;
    GLuint(APIENTRY* createProgram)()=nullptr;
    ShaderSource shaderSource=nullptr;
    GetObject getShaderiv=nullptr,getProgramiv=nullptr;
    ObjectLog getShaderLog=nullptr,getProgramLog=nullptr;
    void(APIENTRY* attachShader)(GLuint,GLuint)=nullptr;
    GLint(APIENTRY* getUniformLocation)(GLuint,const char*)=nullptr;
    void(APIENTRY* uniform1i)(GLint,GLint)=nullptr;
    void(APIENTRY* uniform2f)(GLint,GLfloat,GLfloat)=nullptr;   // R88l: comfort axis
    void(APIENTRY* uniform3f)(GLint,GLfloat,GLfloat,GLfloat)=nullptr;
    void(APIENTRY* uniform4f)(GLint,GLfloat,GLfloat,GLfloat,GLfloat)=nullptr;
    void(APIENTRY* activeTexture)(GLenum)=nullptr;
    void(APIENTRY* samplerParameteri)(GLuint,GLenum,GLint)=nullptr;
    void(APIENTRY* framebufferTexture2D)(GLenum,GLenum,GLenum,GLuint,GLint)=nullptr;
    void(APIENTRY* getAttachment)(GLenum,GLenum,GLenum,GLint*)=nullptr;
    GLenum(APIENTRY* checkFramebuffer)(GLenum)=nullptr;
    void(APIENTRY* getIntegeri)(GLenum,GLuint,GLint*)=nullptr;
    void(APIENTRY* getBooleani)(GLenum,GLuint,GLboolean*)=nullptr;
    GLboolean(APIENTRY* isEnabledi)(GLenum,GLuint)=nullptr;
    void(APIENTRY* enablei)(GLenum,GLuint)=nullptr;
    void(APIENTRY* disablei)(GLenum,GLuint)=nullptr;
    void(APIENTRY* colorMaski)(GLuint,GLboolean,GLboolean,GLboolean,GLboolean)=nullptr;
    struct State;
    GLuint shader(GLenum type,const char* source);
    bool initializeButtons();
    void drawButtons(const ControllerButtonPicture* buttons,const Matrix& clipFromWorld,const int crop[4],
                     int sourceWidth,int sourceHeight,float gamma,float brightness,float contrast);
    GLuint buttonProgram=0,buttonVaos[2]{},buttonBuffers[2]{};
    uint64_t buttonKeys[2]{};
    bool buttonsTried=false;
    Gen genBuffers=nullptr;
    Delete deleteBuffers=nullptr;
    void(APIENTRY* bufferData)(GLenum,ptrdiff_t,const void*,GLenum)=nullptr;
    void(APIENTRY* enableAttribute)(GLuint)=nullptr;
    void(APIENTRY* attributePointer)(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*)=nullptr;
    void(APIENTRY* uniformMatrix)(GLint,GLsizei,GLboolean,const GLfloat*)=nullptr;
    GLint buttonTransform=-1,buttonColor=-1,buttonUv=-1,buttonCorrection=-1;
    bool initializeCombined();
    bool initializeSmaa();
    bool allocateSmaa(int width,int height);
    // R88 private crop-verify reference target (BUNKER_VR_SMAA_CROP_VERIFY only).
    bool allocateSmaaVerify(int width,int height);
    GLuint smaaVerifyTexture=0,smaaVerifyFbo=0;
    int smaaVerifyWidth=0,smaaVerifyHeight=0;
    unsigned smaaVerifyRuns=0;
    struct SmaaState;
    GLuint smaaPrograms[3]{},smaaTextures[5]{},smaaBuffers[3]{};
    GLint smaaMetrics[3]{-1,-1,-1};
    int smaaWidth=0,smaaHeight=0;
    bool smaaTried=false,smaaVrs=false;
    GLint smaaDrawBufferCount=0;
    void(APIENTRY* smaaBlit)(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum)=nullptr;
    void(APIENTRY* smaaDrawBuffers)(GLsizei,const GLenum*)=nullptr;
    GLuint target=0,texture=0,vao=0,sampler=0,program=0;
    GLint cropUniform=-1,colorUniform=-1;
    GLuint combinedProgram=0;bool combinedTried=false;
    GLuint comfortProgram=0;bool comfortTried=false;GLint comfortUniform=-1,comfortAxisUniform=-1;
    GLint combinedBounds[3]{-1,-1,-1};
    int width=0,height=0;
    HGLRC context=nullptr;
    void(APIENTRY* blendFunc)(GLuint,GLenum,GLenum,GLenum,GLenum)=nullptr;
    void(APIENTRY* blendEquation)(GLuint,GLenum,GLenum)=nullptr;
    GLint clipDistances=0;
    bool compatibility=false;
    LogFunction log=nullptr;
    MultisampleStage multisample;
};
}
