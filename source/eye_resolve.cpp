// SPDX-License-Identifier: GPL-3.0-or-later
#include "eye_resolve.h"
#include "mirror_fit.h"
#include "mirror_combine.h"
#include "mirror_window.h"
#include "smaa_region.h"
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace bvr {
namespace {
constexpr GLenum Draw=0x8CA9,Read=0x8CA8,Attachment=0x8CE0;
constexpr GLenum capabilities[]{GL_DEPTH_TEST,GL_STENCIL_TEST,GL_SCISSOR_TEST,GL_CULL_FACE,
    GL_COLOR_LOGIC_OP,GL_DITHER,0x8DB9,0x8C89,0x809E,0x80A0,0x8E51}; // sRGB, discard, sample coverage/mask
const char* combinedFragment=R"(#version 330
uniform sampler2D eyeL,eyeR;
uniform vec4 boundsL,boundsR,viewBox;
in vec2 uv;out vec4 color;
void main(){
    vec2 t=mix(viewBox.xy,viewBox.zw,uv);
    vec2 l=(t-boundsL.xy)/(boundsL.zw-boundsL.xy);
    vec2 r=(t-boundsR.xy)/(boundsR.zw-boundsR.xy);
    float lo=max(boundsL.x,boundsR.x),hi=min(boundsL.z,boundsR.z);
    float a=smoothstep(mix(lo,hi,.80),mix(lo,hi,.94),t.x);
    if(l.x<0.||l.x>1.)a=1.;if(r.x<0.||r.x>1.)a=0.;
    if(a==0.){color=vec4(textureLod(eyeL,clamp(l,vec2(0),vec2(1)),0.).rgb,1.);return;}
    if(a==1.){color=vec4(textureLod(eyeR,clamp(r,vec2(0),vec2(1)),0.).rgb,1.);return;}
    color=vec4(mix(textureLod(eyeL,clamp(l,vec2(0),vec2(1)),0.).rgb,
                   textureLod(eyeR,clamp(r,vec2(0),vec2(1)),0.).rgb,a),1.);
})";
const char* vertexSource=R"(#version 330
out vec2 uv;
void main() {
    vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    uv=p;gl_Position=vec4(p*2.0-1.0,0.0,1.0);
})";
const char* fragmentSource=R"(#version 330
uniform sampler2D sourceImage;
uniform vec4 cropRect;
uniform vec3 correction;
in vec2 uv;
out vec4 color;
void main() {
    vec4 sampleColor=textureLod(sourceImage,mix(cropRect.xy,cropRect.zw,uv),0.0);
    vec3 c=pow(max(sampleColor.rgb,vec3(0.0)),vec3(correction.x));
    c=((c-0.5)*correction.z+0.5)*correction.y;
    color=vec4(clamp(c,0.0,1.0),sampleColor.a);
})";
}
struct EyeResolve::State {
    EyeResolve& gl;
    GLint draw=0,read=0,viewport[4]{},program=0,vao=0,active=0,texture=0,sampler=0,polygon[2]{};
    GLboolean enabled[11]{},mask[4]{},blend=0,clip[8]{};
    GLint clipCount=0,unpackBuffer=0;
    GLboolean alphaTest=0;
    explicit State(EyeResolve& value):gl(value) {
        glGetIntegerv(0x8CA6,&draw);glGetIntegerv(0x8CAA,&read);glGetIntegerv(GL_VIEWPORT,viewport);
        glGetIntegerv(0x8B8D,&program);glGetIntegerv(0x85B5,&vao);glGetIntegerv(0x84E0,&active);
        gl.activeTexture(0x84C0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);gl.getIntegeri(0x8919,0,&sampler);
        glGetIntegerv(GL_POLYGON_MODE,polygon);gl.getBooleani(GL_COLOR_WRITEMASK,0,mask);
        glGetIntegerv(0x88EF,&unpackBuffer);if(unpackBuffer)gl.bindBuffer(0x88EC,0);
        if(gl.compatibility){alphaTest=glIsEnabled(GL_ALPHA_TEST);if(alphaTest)glDisable(GL_ALPHA_TEST);}
        blend=gl.isEnabledi(GL_BLEND,0);if(blend)gl.disablei(GL_BLEND,0);
        for(unsigned i=0;i<11;++i) {enabled[i]=glIsEnabled(capabilities[i]);if(enabled[i])glDisable(capabilities[i]);}
        clipCount=gl.clipDistances;
        for(int i=0;i<clipCount;++i) {clip[i]=glIsEnabled(0x3000+i);if(clip[i])glDisable(0x3000+i);}
        gl.colorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    }
    ~State() {
        gl.bindFramebuffer(Draw,draw);gl.bindFramebuffer(Read,read);glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
        gl.useProgram(program);gl.bindVertexArray(vao);glBindTexture(GL_TEXTURE_2D,texture);
        gl.bindSampler(0,sampler);gl.activeTexture(active);
        if(unpackBuffer)gl.bindBuffer(0x88EC,unpackBuffer);if(alphaTest)glEnable(GL_ALPHA_TEST);
        if(polygon[0]==polygon[1])glPolygonMode(GL_FRONT_AND_BACK,polygon[0]);
        else {glPolygonMode(GL_FRONT,polygon[0]);glPolygonMode(GL_BACK,polygon[1]);}
        gl.colorMaski(0,mask[0],mask[1],mask[2],mask[3]);if(blend)gl.enablei(GL_BLEND,0);
        for(unsigned i=0;i<11;++i)if(enabled[i])glEnable(capabilities[i]);
        for(int i=0;i<clipCount;++i)if(clip[i])glEnable(0x3000+i);
    }
};
template<class T> bool EyeResolve::load(T& function,const char* name) {
    auto address=wglGetProcAddress(name);const auto bits=reinterpret_cast<uintptr_t>(address);
    if(bits<=3||bits==~uintptr_t(0))return false;
    static_assert(sizeof(function)==sizeof(address));std::memcpy(&function,&address,sizeof(function));return true;
}
GLuint EyeResolve::shader(GLenum type,const char* source) {
    GLuint object=createShader(type);if(!object)return 0;
    shaderSource(object,1,&source,nullptr);compileShader(object);GLint ok=0;getShaderiv(object,0x8B81,&ok);
    if(!ok) {char text[1024]{};getShaderLog(object,sizeof(text),nullptr,text);
        if(log&&glLogs<8){++glLogs;log("Eye shader: %s",text);}   // R88l: bounded
        deleteShader(object);return 0;}
    return object;
}
// R88l: bounded retry (eye_resolve.h). A success resets the count; the shutdown of a live resolver keeps it.
bool EyeResolve::initialize(LogFunction logger) {
    if(context)return false;
    const uint64_t now=GetTickCount64();
    if(initFailures>=3&&now<initRetryAt)return false;
    if(initializeOnce(logger)){initFailures=0;initRetryAt=0;return true;}
    ++initFailures;
    if(initFailures>=3){
        initRetryAt=now+30000;
        if(log&&glLogs<16){++glLogs;log("Eye resolve initialization failed %u times; next retry in 30 s",initFailures);}
    }
    return false;
}
bool EyeResolve::initializeOnce(LogFunction logger) {
    if(context)return false;
    log=logger;context=wglGetCurrentContext();if(!context)return false;
#define LOAD(field,name) if(!load(field,name)){context=nullptr;return false;}
    LOAD(genFramebuffers,"glGenFramebuffers") LOAD(deleteFramebuffers,"glDeleteFramebuffers")
    LOAD(genVertexArrays,"glGenVertexArrays") LOAD(deleteVertexArrays,"glDeleteVertexArrays")
    LOAD(genSamplers,"glGenSamplers") LOAD(deleteSamplers,"glDeleteSamplers")
    LOAD(bindFramebuffer,"glBindFramebuffer") LOAD(bindSampler,"glBindSampler") LOAD(bindVertexArray,"glBindVertexArray")
    LOAD(bindBuffer,"glBindBuffer")
    LOAD(useProgram,"glUseProgram") LOAD(createShader,"glCreateShader") LOAD(createProgram,"glCreateProgram")
    LOAD(shaderSource,"glShaderSource") LOAD(compileShader,"glCompileShader") LOAD(linkProgram,"glLinkProgram")
    LOAD(deleteShader,"glDeleteShader") LOAD(deleteProgram,"glDeleteProgram") LOAD(attachShader,"glAttachShader")
    LOAD(getShaderiv,"glGetShaderiv") LOAD(getProgramiv,"glGetProgramiv")
    LOAD(getShaderLog,"glGetShaderInfoLog") LOAD(getProgramLog,"glGetProgramInfoLog")
    LOAD(getUniformLocation,"glGetUniformLocation") LOAD(uniform1i,"glUniform1i")
    LOAD(uniform2f,"glUniform2f") LOAD(uniform3f,"glUniform3f") LOAD(uniform4f,"glUniform4f") LOAD(activeTexture,"glActiveTexture")
    LOAD(samplerParameteri,"glSamplerParameteri") LOAD(framebufferTexture2D,"glFramebufferTexture2D")
    LOAD(getAttachment,"glGetFramebufferAttachmentParameteriv") LOAD(checkFramebuffer,"glCheckFramebufferStatus")
    LOAD(getIntegeri,"glGetIntegeri_v") LOAD(getBooleani,"glGetBooleani_v") LOAD(isEnabledi,"glIsEnabledi")
    LOAD(enablei,"glEnablei") LOAD(disablei,"glDisablei") LOAD(colorMaski,"glColorMaski")
#undef LOAD
    glGetIntegerv(0x0D32,&clipDistances);if(clipDistances>8)clipDistances=8;
    blendFunc=nullptr;blendEquation=nullptr;
    load(blendFunc,"glBlendFuncSeparatei");load(blendEquation,"glBlendEquationSeparatei");
    GLint profile=0,count=0;glGetIntegerv(0x9126,&profile);compatibility=(profile&2)!=0;
    const GLubyte*(APIENTRY* getStringi)(GLenum,GLuint)=nullptr;
    if(!load(getStringi,"glGetStringi")){context=nullptr;return false;}
    glGetIntegerv(0x821D,&count);
    for(GLint i=0;i<count;++i) {
        auto extension=getStringi(GL_EXTENSIONS,static_cast<GLuint>(i));
        if(extension&&std::strcmp(reinterpret_cast<const char*>(extension),"GL_ARB_compatibility")==0)compatibility=true;
    }
    State state(*this);
    GLuint vs=shader(0x8B31,vertexSource),fs=shader(0x8B30,fragmentSource);
    if(!vs||!fs) {if(vs)deleteShader(vs);if(fs)deleteShader(fs);shutdown();return false;}
    program=createProgram();attachShader(program,vs);attachShader(program,fs);linkProgram(program);deleteShader(vs);deleteShader(fs);
    GLint ok=0;getProgramiv(program,0x8B82,&ok);
    if(!ok) {char text[1024]{};getProgramLog(program,sizeof(text),nullptr,text);
        if(log&&glLogs<8){++glLogs;log("Eye program: %s",text);}   // R88l: bounded
        shutdown();return false;}
    cropUniform=getUniformLocation(program,"cropRect");colorUniform=getUniformLocation(program,"correction");
    useProgram(program);uniform1i(getUniformLocation(program,"sourceImage"),0);
    genFramebuffers(1,&target);genVertexArrays(1,&vao);genSamplers(1,&sampler);glGenTextures(1,&texture);
    samplerParameteri(sampler,GL_TEXTURE_MIN_FILTER,GL_LINEAR);samplerParameteri(sampler,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    samplerParameteri(sampler,GL_TEXTURE_WRAP_S,0x812F);samplerParameteri(sampler,GL_TEXTURE_WRAP_T,0x812F);
    if(!target||!vao||!sampler||!texture||cropUniform<0||colorUniform<0){shutdown();return false;}
    return true;
}
bool EyeResolve::resolve(GLuint source,int sourceWidth,int sourceHeight,const int crop[4],
                         int w,int h,float gamma,float brightness,float contrast,
                         const ControllerButtonPicture* buttons,const Matrix* clipFromWorld) {
    if(!context||wglGetCurrentContext()!=context||!source||source==target||!crop||sourceWidth<=0||sourceHeight<=0||
       w<=0||h<=0||w>32768||h>32768||crop[0]<0||crop[1]<0||crop[2]>sourceWidth||crop[3]>sourceHeight||
       crop[0]>=crop[2]||crop[1]>=crop[3]||!std::isfinite(gamma)||gamma<=0||!std::isfinite(brightness)||
       brightness<0||!std::isfinite(contrast)||contrast<0||!std::isfinite(1.f/gamma))return false;
    State state(*this);
    GLint maxSize=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxSize);if(w>maxSize||h>maxSize)return false;
    if(!multisample.prepare(source,sourceWidth,sourceHeight,source))return false;
    bindFramebuffer(Read,source);GLint type=0,sourceTexture=0;
    getAttachment(Read,Attachment,0x8CD0,&type);getAttachment(Read,Attachment,0x8CD1,&sourceTexture);
    if(type!=GL_TEXTURE||!sourceTexture||static_cast<GLuint>(sourceTexture)==texture)return false;
    glBindTexture(GL_TEXTURE_2D,texture);
    if(width!=w||height!=h) {
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        // Allocation can fail while retaining the old, complete texture. Do
        // not mistake that older storage for the requested eye dimensions.
        GLint allocatedW=0,allocatedH=0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&allocatedW);
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&allocatedH);
        if(allocatedW!=w||allocatedH!=h)return false;
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        width=w;height=h;
    }
    bindFramebuffer(Draw,target);framebufferTexture2D(Draw,Attachment,GL_TEXTURE_2D,texture,0);glDrawBuffer(Attachment);
    if(checkFramebuffer(Draw)!=0x8CD5)return false;
    glBindTexture(GL_TEXTURE_2D,sourceTexture);GLint actualW=0,actualH=0;
    glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&actualW);glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&actualH);
    if(actualW!=sourceWidth||actualH!=sourceHeight)return false;
    bindSampler(0,sampler);useProgram(program);bindVertexArray(vao);glViewport(0,0,w,h);
    uniform4f(cropUniform,float(crop[0])/sourceWidth,float(crop[1])/sourceHeight,float(crop[2])/sourceWidth,float(crop[3])/sourceHeight);
    uniform3f(colorUniform,1.f/gamma,brightness,contrast);
    glDrawArrays(GL_TRIANGLES,0,3);
    if(buttons&&clipFromWorld&&(buttons[0].mesh||buttons[1].mesh))
        drawButtons(buttons,*clipFromWorld,crop,sourceWidth,sourceHeight,gamma,brightness,contrast);
    return true;
}
bool EyeResolve::initializeButtons() {
    if(buttonsTried)return buttonProgram!=0;
    buttonsTried=true;
    if(!load(genBuffers,"glGenBuffers")||!load(deleteBuffers,"glDeleteBuffers")||
       !load(bufferData,"glBufferData")||!load(enableAttribute,"glEnableVertexAttribArray")||
       !load(attributePointer,"glVertexAttribPointer")||!load(uniformMatrix,"glUniformMatrix4fv"))return false;
    const char* vertex=R"(#version 330
layout(location=0) in vec3 position;
uniform mat4 clipFromGrip;
void main(){gl_Position=clipFromGrip*vec4(position,1.);}
)";
    // Read the unmodified eye, as in resolve(). Front and back triangles
    // therefore blend exactly once even where the reticle mesh overlaps itself.
    const char* fragment=R"(#version 330
uniform sampler2D sourceImage;
uniform vec4 imageUv, highlight;
uniform vec3 correction;
out vec4 color;
void main(){
    vec4 src=textureLod(sourceImage,imageUv.xy+gl_FragCoord.xy*imageUv.zw,0.);
    vec3 scene=pow(max(src.rgb,vec3(0.)),vec3(correction.x));
    scene=clamp(((scene-.5)*correction.z+.5)*correction.y,0.,1.);
    color=vec4(mix(scene,highlight.rgb,highlight.a),src.a);
})";
    auto vs=shader(0x8b31,vertex),fs=shader(0x8b30,fragment);
    if(vs&&fs){
        buttonProgram=createProgram();
        attachShader(buttonProgram,vs);attachShader(buttonProgram,fs);linkProgram(buttonProgram);
        GLint linked=0;getProgramiv(buttonProgram,0x8b82,&linked);
        if(!linked){deleteProgram(buttonProgram);buttonProgram=0;}
    }
    if(vs)deleteShader(vs);
    if(fs)deleteShader(fs);
    if(!buttonProgram)return false;
    buttonTransform=getUniformLocation(buttonProgram,"clipFromGrip");buttonColor=getUniformLocation(buttonProgram,"highlight");
    buttonUv=getUniformLocation(buttonProgram,"imageUv");buttonCorrection=getUniformLocation(buttonProgram,"correction");
    genVertexArrays(2,buttonVaos);genBuffers(2,buttonBuffers);
    return true;
}
void EyeResolve::drawButtons(const ControllerButtonPicture* buttons,const Matrix& clipFromWorld,const int crop[4],
                             int sw,int sh,float gamma,float brightness,float contrast) {
    if(!initializeButtons())return;
    useProgram(buttonProgram);
    uniform4f(buttonUv,float(crop[0])/sw,float(crop[1])/sh,float(crop[2]-crop[0])/sw/width,float(crop[3]-crop[1])/sh/height);
    uniform3f(buttonCorrection,1.f/gamma,brightness,contrast);
    for(unsigned side=0;side<2;++side){
        const auto& p=buttons[side];
        if(!p.mesh||p.mesh->positions.empty()||p.opacity<=0)continue;
        bindVertexArray(buttonVaos[side]);
        if(buttonKeys[side]!=p.mesh->key){
            GLint previous=0;glGetIntegerv(0x8894,&previous);
            bindBuffer(0x8892,buttonBuffers[side]);
            bufferData(0x8892,p.mesh->positions.size()*sizeof(Vec3),p.mesh->positions.data(),0x88e4);
            attributePointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vec3),nullptr);enableAttribute(0);
            bindBuffer(0x8892,previous);buttonKeys[side]=p.mesh->key;
        }
        const auto m=multiply(clipFromWorld,p.worldGrip);
        uniformMatrix(buttonTransform,1,GL_TRUE,m.m);
        uniform4f(buttonColor,.54f+.46f*p.pulse,.10f+.32f*p.pulse,.012f,p.opacity);
        glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(p.mesh->positions.size()));
    }
}
bool EyeResolve::presentDesktop(int w,int h) {
    int rect[4]{},visible[4]{};
    if(!context||wglGetCurrentContext()!=context||!texture||!mirrorWindowRect(w,h,visible)||
       !mirrorFit(width,height,visible[2],visible[3],rect))return false;
    rect[0]+=visible[0];rect[1]+=visible[1];
    State state(*this);
    bindFramebuffer(Draw,0);
    GLint previousBuffer=0;GLfloat previousClear[4]{};
    glGetIntegerv(GL_DRAW_BUFFER,&previousBuffer);glGetFloatv(GL_COLOR_CLEAR_VALUE,previousClear);
    glDrawBuffer(GL_BACK);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glBindTexture(GL_TEXTURE_2D,texture);bindSampler(0,sampler);useProgram(program);bindVertexArray(vao);
    glViewport(rect[0],rect[1],rect[2],rect[3]);
    uniform4f(cropUniform,0,0,1,1);uniform3f(colorUniform,1,1,1);
    glDrawArrays(GL_TRIANGLES,0,3);
    const bool ok=glGetError()==GL_NO_ERROR;
    glClearColor(previousClear[0],previousClear[1],previousClear[2],previousClear[3]);
    glDrawBuffer(previousBuffer);
    return ok;
}
bool EyeResolve::initializeCombined() {
    if(combinedTried)return combinedProgram!=0;
    combinedTried=true;
    GLuint vs=shader(0x8B31,vertexSource),fs=shader(0x8B30,combinedFragment);
    if(!vs||!fs){if(vs)deleteShader(vs);if(fs)deleteShader(fs);return false;}
    GLuint next=createProgram();
    if(next){attachShader(next,vs);attachShader(next,fs);linkProgram(next);}
    deleteShader(vs);deleteShader(fs);
    GLint ok=0;if(next)getProgramiv(next,0x8B82,&ok);
    if(!ok){if(next)deleteProgram(next);return false;}
    const GLint left=getUniformLocation(next,"eyeL"),right=getUniformLocation(next,"eyeR");
    combinedBounds[0]=getUniformLocation(next,"boundsL");
    combinedBounds[1]=getUniformLocation(next,"boundsR");
    combinedBounds[2]=getUniformLocation(next,"viewBox");
    if(left<0||right<0||combinedBounds[0]<0||combinedBounds[1]<0||combinedBounds[2]<0){deleteProgram(next);return false;}
    useProgram(next);uniform1i(left,0);uniform1i(right,1);combinedProgram=next;
    if(log)log("Combined desktop mirror ready: private eye textures, projection-aligned left-dominant blend");
    return true;
}
bool EyeResolve::presentCombined(const EyeResolve& right,const float* l,const float* r,int w,int h) {
    float box[4]{};int rect[4]{};
    if(!mirrorWindowRect(w,h,rect))return false;
    if(!context||wglGetCurrentContext()!=context||right.context!=context||!texture||!right.texture||
       !mirrorBox(l,r,rect[2],rect[3],box))return presentDesktop(w,h);
    State state(*this);
    if(!initializeCombined())return presentDesktop(w,h);
    GLint otherTexture=0,otherSampler=0;
    activeTexture(0x84C1);glGetIntegerv(GL_TEXTURE_BINDING_2D,&otherTexture);getIntegeri(0x8919,1,&otherSampler);
    glBindTexture(GL_TEXTURE_2D,right.texture);bindSampler(1,sampler);
    activeTexture(0x84C0);glBindTexture(GL_TEXTURE_2D,texture);bindSampler(0,sampler);
    bindFramebuffer(Draw,0);GLint previousBuffer=0;GLfloat previousClear[4]{};
    glGetIntegerv(GL_DRAW_BUFFER,&previousBuffer);glGetFloatv(GL_COLOR_CLEAR_VALUE,previousClear);
    glDrawBuffer(GL_BACK);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    useProgram(combinedProgram);bindVertexArray(vao);glViewport(rect[0],rect[1],rect[2],rect[3]);
    const float* values[3]{l,r,box};
    for(unsigned k=0;k<3;++k)uniform4f(combinedBounds[k],values[k][0],values[k][1],values[k][2],values[k][3]);
    glDrawArrays(GL_TRIANGLES,0,3);
    const bool ok=glGetError()==GL_NO_ERROR;
    glClearColor(previousClear[0],previousClear[1],previousClear[2],previousClear[3]);glDrawBuffer(previousBuffer);
    activeTexture(0x84C1);glBindTexture(GL_TEXTURE_2D,otherTexture);bindSampler(1,otherSampler);
    activeTexture(0x84C0);
    return ok;
}
bool EyeResolve::drawComfort(const int crop[4],float radius,float amount,float sceneFade,const float* axis) {
    if(!context||wglGetCurrentContext()!=context||!crop||crop[2]<=crop[0]||crop[3]<=crop[1]||
       !std::isfinite(radius)||radius<=0||radius>=1||!std::isfinite(amount)||amount<0||amount>1||
       !std::isfinite(sceneFade)||sceneFade<0||sceneFade>1||(amount==0&&sceneFade==0))return false;
    if(!blendFunc||!blendEquation)return false;
    // R88l (audit: the rings were centred on the crop, so with asymmetric FOVs they diverged between the eyes):
    // the radial term is centred on the optical axis; distance stays in crop half-extents (the crop centre
    // gives exactly the former result).
    float centre[2]{.5f,.5f};
    if(axis&&std::isfinite(axis[0])&&std::isfinite(axis[1])){centre[0]=axis[0];centre[1]=axis[1];}
    State state(*this);
    if(!comfortTried) {
        comfortTried=true;
        const char* fragment=R"(#version 330
in vec2 uv;uniform vec4 comfort;uniform vec2 axis;out vec4 color;
void main(){
    float vignette=smoothstep(comfort.x,1.,length((uv-axis)*2.))*comfort.y;
    color=vec4(0,0,0,mix(vignette,1.,comfort.z));
})";
        GLuint vs=shader(0x8B31,vertexSource),fs=shader(0x8B30,fragment);
        if(vs&&fs) {
            comfortProgram=createProgram();attachShader(comfortProgram,vs);attachShader(comfortProgram,fs);
            linkProgram(comfortProgram);GLint ok=0;getProgramiv(comfortProgram,0x8B82,&ok);
            comfortUniform=getUniformLocation(comfortProgram,"comfort");
            comfortAxisUniform=getUniformLocation(comfortProgram,"axis");   // R88l
            if(!ok||comfortUniform<0||comfortAxisUniform<0){deleteProgram(comfortProgram);comfortProgram=0;}
        }
        if(vs)deleteShader(vs);if(fs)deleteShader(fs);
        if(log)log("Locomotion comfort shader: %s",comfortProgram?"ready":"unavailable");
    }
    if(!comfortProgram)return false;
    GLint src=0,dst=0,srcA=0,dstA=0,eq=0,eqA=0;
    getIntegeri(0x80c9,0,&src);getIntegeri(0x80c8,0,&dst);getIntegeri(0x80cb,0,&srcA);getIntegeri(0x80ca,0,&dstA);
    getIntegeri(0x8009,0,&eq);getIntegeri(0x883d,0,&eqA);
    enablei(GL_BLEND,0);blendFunc(0,GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);
    blendEquation(0,0x8006,0x8006);
    useProgram(comfortProgram);bindVertexArray(vao);
    glViewport(crop[0],crop[1],crop[2]-crop[0],crop[3]-crop[1]);
    uniform4f(comfortUniform,radius,amount,sceneFade,0);uniform2f(comfortAxisUniform,centre[0],centre[1]);
    glDrawArrays(GL_TRIANGLES,0,3);
    blendFunc(0,src,dst,srcA,dstA);blendEquation(0,eq,eqA);
    // State normally only disables blending. Restore explicitly after enabling it here.
    if(!state.blend)disablei(GL_BLEND,0);
    return true;
}
#include "smaa_resolve.inc"
// R88l (audit: a shutdown with another (or no) context current returned and kept `context`, so every later
// initialize() refused): the GL names belong to that other context and cannot be deleted from here (making it
// current would disturb the engine's context); they are forgotten (a destroyed context released them already)
// and the resolver can be initialized again in the current context. Function pointers are reloaded then.
void EyeResolve::forgetContext() {
    multisample=MultisampleStage{};
    buttonProgram=0;buttonsTried=false;
    for(unsigned i=0;i<2;++i){buttonBuffers[i]=buttonVaos[i]=0;buttonKeys[i]=0;}
    for(auto& id:smaaPrograms)id=0;
    std::memset(smaaTextures,0,sizeof(smaaTextures));std::memset(smaaBuffers,0,sizeof(smaaBuffers));
    smaaWidth=smaaHeight=0;smaaTried=false;smaaBlit=nullptr;
    smaaVerifyTexture=smaaVerifyFbo=0;smaaVerifyWidth=smaaVerifyHeight=0;
    combinedProgram=0;combinedTried=false;comfortProgram=0;comfortTried=false;comfortUniform=-1;comfortAxisUniform=-1;
    program=target=vao=sampler=texture=0;width=height=0;context=nullptr;
}
void EyeResolve::shutdown() {
    if(!context)return;
    if(wglGetCurrentContext()!=context){
        if(log&&glLogs<16){++glLogs;log("Eye resolve shutdown without its GL context current: objects forgotten, not deleted");}
        forgetContext();return;
    }
    multisample.shutdown();
    if(buttonProgram)deleteProgram(buttonProgram);
    if(deleteBuffers)deleteBuffers(2,buttonBuffers);
    deleteVertexArrays(2,buttonVaos);
    buttonProgram=0;buttonsTried=false;
    for(unsigned i=0;i<2;++i){buttonBuffers[i]=buttonVaos[i]=0;buttonKeys[i]=0;}
    for(auto& id:smaaPrograms){if(id)deleteProgram(id);id=0;}
    glDeleteTextures(5,smaaTextures);deleteFramebuffers(3,smaaBuffers);
    std::memset(smaaTextures,0,sizeof(smaaTextures));std::memset(smaaBuffers,0,sizeof(smaaBuffers));
    smaaWidth=smaaHeight=0;smaaTried=false;smaaBlit=nullptr;
    if(smaaVerifyTexture)glDeleteTextures(1,&smaaVerifyTexture);if(smaaVerifyFbo)deleteFramebuffers(1,&smaaVerifyFbo);
    smaaVerifyTexture=smaaVerifyFbo=0;smaaVerifyWidth=smaaVerifyHeight=0;
    if(program)deleteProgram(program);if(target)deleteFramebuffers(1,&target);if(vao)deleteVertexArrays(1,&vao);
    if(combinedProgram)deleteProgram(combinedProgram);combinedProgram=0;combinedTried=false;
    if(comfortProgram)deleteProgram(comfortProgram);comfortProgram=0;comfortTried=false;comfortUniform=-1;comfortAxisUniform=-1;
    if(sampler)deleteSamplers(1,&sampler);if(texture)glDeleteTextures(1,&texture);
    program=target=vao=sampler=texture=0;width=height=0;context=nullptr;
}
}
