// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from SOMA VR1.1.1 SMAA1x HIGH. Upstream shader/data retain their license.
#include "smaa_shader.inc"
// smaa_region.h is included by eye_resolve.cpp at file scope (this file is
// included inside namespace bvr).
#include "../third_party/smaa/Textures/AreaTex.h"
#include "../third_party/smaa/Textures/SearchTex.h"
namespace {
const char* smaaVertex[3]{
 "out vec2 uv;out vec4 off[3];void main(){uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(uv*2.-1.,0,1);SMAAEdgeDetectionVS(uv,off);}",
 "out vec2 uv;out vec2 pix;out vec4 off[3];void main(){uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(uv*2.-1.,0,1);SMAABlendingWeightCalculationVS(uv,pix,off);}",
 "out vec2 uv;out vec4 off;void main(){uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(uv*2.-1.,0,1);SMAANeighborhoodBlendingVS(uv,off);}"
};
const char* smaaFragment[3]{
 "in vec2 uv;in vec4 off[3];uniform sampler2D image0;out vec4 color;void main(){color=vec4(SMAALumaEdgeDetectionPS(uv,off,image0),0,0);}",
 "in vec2 uv;in vec2 pix;in vec4 off[3];uniform sampler2D image0,image1,image2;out vec4 color;void main(){color=SMAABlendingWeightCalculationPS(uv,pix,off,image0,image1,image2,vec4(0));}",
 "in vec2 uv;in vec4 off;uniform sampler2D image0,image1;out vec4 color;void main(){color=SMAANeighborhoodBlendingPS(uv,off,image0,image1);}"
};
}
// Supplement the normal resolve guard only for this optional three-texture pass.
struct EyeResolve::SmaaState {
    EyeResolve& gl;GLint textures[2]{},samplers[2]{},unpack[4]{},read=0,readBuffer=0,draw=0;
    GLenum drawBuffers[32]{};
    GLfloat clear[4]{};GLboolean vrs=false;
    const bool uploading;
    explicit SmaaState(EyeResolve& value,bool allocating):gl(value),uploading(allocating){
        glGetIntegerv(0x8CAA,&read);glGetIntegerv(0x8CA6,&draw);
        glGetIntegerv(GL_READ_BUFFER,&readBuffer);
        for(GLint i=0;i<gl.smaaDrawBufferCount;++i){GLint buffer=0;glGetIntegerv(0x8825+i,&buffer);drawBuffers[i]=GLenum(buffer);}
        glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);
        for(unsigned k=1;k<3;++k){gl.activeTexture(0x84C0+k);glGetIntegerv(GL_TEXTURE_BINDING_2D,&textures[k-1]);gl.getIntegeri(0x8919,k,&samplers[k-1]);}
        gl.activeTexture(0x84C0);
        const GLenum fields[]{GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS};
        if(uploading)for(unsigned i=0;i<4;++i){glGetIntegerv(fields[i],&unpack[i]);glPixelStorei(fields[i],i?0:1);}
        if(gl.smaaVrs){vrs=glIsEnabled(0x9563);glDisable(0x9563);}
    }
    ~SmaaState(){
        gl.bindFramebuffer(Read,read);glReadBuffer(readBuffer);gl.bindFramebuffer(Draw,draw);gl.smaaDrawBuffers(gl.smaaDrawBufferCount,drawBuffers);
        glClearColor(clear[0],clear[1],clear[2],clear[3]);
        for(unsigned k=1;k<3;++k){gl.activeTexture(0x84C0+k);glBindTexture(GL_TEXTURE_2D,textures[k-1]);gl.bindSampler(k,samplers[k-1]);}
        gl.activeTexture(0x84C0);
        const GLenum fields[]{GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS};
        if(uploading)for(unsigned i=0;i<4;++i)glPixelStorei(fields[i],unpack[i]);
        if(vrs)glEnable(0x9563);
    }
};
bool EyeResolve::initializeSmaa(){
    if(smaaTried)return smaaPrograms[0]&&smaaPrograms[1]&&smaaPrograms[2];
    smaaTried=true;if(!load(smaaBlit,"glBlitFramebuffer")||!load(smaaDrawBuffers,"glDrawBuffers"))return false;
    glGetIntegerv(0x8824,&smaaDrawBufferCount);if(smaaDrawBufferCount<1||smaaDrawBufferCount>32)return false;
    const GLubyte*(APIENTRY* stringi)(GLenum,GLuint)=nullptr;
    if(!load(stringi,"glGetStringi"))return false;
    GLint count=0;glGetIntegerv(0x821D,&count);
    for(GLint i=0;i<count;++i){auto name=stringi(GL_EXTENSIONS,i);if(name&&std::strcmp(reinterpret_cast<const char*>(name),"GL_NV_shading_rate_image")==0)smaaVrs=true;}
    for(unsigned pass=0;pass<3;++pass){
        GLuint stages[2]{};
        for(unsigned stage=0;stage<2;++stage){
            std::string text="#version 330 core\n#define SMAA_GLSL_3 1\n#define SMAA_PRESET_HIGH 1\nuniform vec4 metrics;\n#define SMAA_RT_METRICS metrics\n";
            text+=stage?"#define SMAA_INCLUDE_VS 0\n#define SMAA_INCLUDE_PS 1\n":"#define SMAA_INCLUDE_VS 1\n#define SMAA_INCLUDE_PS 0\n";
            text+=s26iu_shader;text+=stage?smaaFragment[pass]:smaaVertex[pass];
            stages[stage]=shader(stage?0x8B30:0x8B31,text.c_str());
        }
        GLint ok=0;
        if(stages[0]&&stages[1]){
            smaaPrograms[pass]=createProgram();attachShader(smaaPrograms[pass],stages[0]);attachShader(smaaPrograms[pass],stages[1]);
            linkProgram(smaaPrograms[pass]);getProgramiv(smaaPrograms[pass],0x8B82,&ok);
        }
        for(auto id:stages)if(id)deleteShader(id);
        if(!ok){for(auto& id:smaaPrograms){if(id)deleteProgram(id);id=0;}return false;}
        smaaMetrics[pass]=getUniformLocation(smaaPrograms[pass],"metrics");useProgram(smaaPrograms[pass]);
        uniform1i(getUniformLocation(smaaPrograms[pass],"image0"),0);uniform1i(getUniformLocation(smaaPrograms[pass],"image1"),1);uniform1i(getUniformLocation(smaaPrograms[pass],"image2"),2);
    }
    return true;
}
bool EyeResolve::allocateSmaa(int w,int h){
    if(smaaWidth==w&&smaaHeight==h)return true;
    if(!smaaTextures[0])glGenTextures(5,smaaTextures);
    if(!smaaBuffers[0])genFramebuffers(3,smaaBuffers);
    smaaWidth=smaaHeight=0;
    for(unsigned k=0;k<5;++k){
        if(!smaaTextures[k])return false;
        const int tw=k<3?w:k==3?AREATEX_WIDTH:SEARCHTEX_WIDTH,th=k<3?h:k==3?AREATEX_HEIGHT:SEARCHTEX_HEIGHT;
        glBindTexture(GL_TEXTURE_2D,smaaTextures[k]);
        glTexImage2D(GL_TEXTURE_2D,0,k<3?GL_RGBA8:k==3?0x822B:0x8229,tw,th,0,k<3?GL_RGBA:k==3?0x8227:GL_RED,GL_UNSIGNED_BYTE,k<3?nullptr:k==3?areaTexBytes:searchTexBytes);
        GLint aw=0,ah=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&aw);glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&ah);if(aw!=tw||ah!=th)return false;
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
        if(k<3){if(!smaaBuffers[k])return false;bindFramebuffer(Draw,smaaBuffers[k]);framebufferTexture2D(Draw,Attachment,GL_TEXTURE_2D,smaaTextures[k],0);glDrawBuffer(Attachment);if(checkFramebuffer(Draw)!=0x8CD5)return false;}
    }
    smaaWidth=w;smaaHeight=h;if(log)log("SMAA HIGH private targets: %dx%d",w,h);return true;
}
bool EyeResolve::drawSmaa(int w,int h,bool apply,const int* crop,int eye){
    if(!context||wglGetCurrentContext()!=context||w<=0||h<=0)return false;
    GLint source=0,limit=0;glGetIntegerv(0x8CA6,&source);glGetIntegerv(GL_MAX_TEXTURE_SIZE,&limit);
    if(!source||w>limit||h>limit||checkFramebuffer(Draw)!=0x8CD5)return false;
    for(auto f:smaaBuffers)if(f&&f==static_cast<GLuint>(source))return false;
    State state(*this);
    if(!initializeSmaa())return false;
    SmaaState extra(*this,smaaWidth!=w||smaaHeight!=h);
    GLint attachmentType=0,sourceTexture=0;
    getAttachment(Draw,Attachment,0x8CD0,&attachmentType);getAttachment(Draw,Attachment,0x8CD1,&sourceTexture);
    if(attachmentType==GL_TEXTURE){
        glBindTexture(GL_TEXTURE_2D,sourceTexture);GLint sw=0,sh=0,format=0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&sw);glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&sh);
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&format);
        if(sw!=w||sh!=h)return false;
        if(log&&(smaaWidth!=w||smaaHeight!=h))log("SMAA native input: texture=%d format=0x%x size=%dx%d",sourceTexture,format,sw,sh);
    }
    if(!allocateSmaa(w,h))return false;
    if(!apply)return true;
    // R88: optional crop. workRect bounds the copy, clear, edge and weight
    // passes; finalRect bounds the committed blend. Invalid crops use the full
    // target. State disabled scissor on entry; each run's guard disables it
    // again and restores the native box before State restores the enable.
    const int full[4]{0,0,w,h};
    int finalRect[4]{0,0,w,h},workRect[4]{0,0,w,h};
    const bool limited=crop&&smaaRegions(crop,w,h,smaaFinalMargin,smaaWorkMargin,finalRect,workRect);
    struct ScissorGuard {
        GLint box[4]{};bool on;
        explicit ScissorGuard(bool use):on(use){if(on)glGetIntegerv(GL_SCISSOR_BOX,box);}
        void set(const int r[4]) const {if(on){glEnable(GL_SCISSOR_TEST);glScissor(r[0],r[1],r[2]-r[0],r[3]-r[1]);}}
        ~ScissorGuard(){if(on){glDisable(GL_SCISSOR_TEST);glScissor(box[0],box[1],box[2],box[3]);}}
    };
    // One SMAA 1x run from the native input into `output`.
    auto run=[&](GLuint output,const int work[4],const int finish[4],bool scissored)->bool{
        ScissorGuard scissor(scissored);
        bindFramebuffer(Read,source);GLint selection=0;glGetIntegerv(GL_READ_BUFFER,&selection);glReadBuffer(Attachment);
        bindFramebuffer(Draw,smaaBuffers[0]);
        smaaBlit(work[0],work[1],work[2],work[3],work[0],work[1],work[2],work[3],GL_COLOR_BUFFER_BIT,GL_NEAREST);
        glReadBuffer(selection);
        if(glGetError()!=GL_NO_ERROR)return false;
        // Original scene is unchanged until the final full-screen pass commits.
        glViewport(0,0,w,h);bindVertexArray(vao);
        for(unsigned pass=0;pass<3;++pass){
            const GLuint inputs[3]{pass==1?smaaTextures[1]:smaaTextures[0],pass==1?smaaTextures[3]:smaaTextures[2],smaaTextures[4]};
            constexpr unsigned inputCounts[]{1,3,2};
            for(unsigned k=0;k<inputCounts[pass];++k){activeTexture(0x84C0+k);glBindTexture(GL_TEXTURE_2D,inputs[k]);bindSampler(k,sampler);}
            bindFramebuffer(Draw,pass<2?smaaBuffers[pass+1]:output);glDrawBuffer(Attachment);
            scissor.set(pass<2?work:finish);
            // Edge detection discards. The weight shader writes every pixel.
            if(pass==0){glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);}
            useProgram(smaaPrograms[pass]);uniform4f(smaaMetrics[pass],1.f/w,1.f/h,float(w),float(h));glDrawArrays(GL_TRIANGLES,0,3);
            if(glGetError()!=GL_NO_ERROR){
                if(pass==2){
                    activeTexture(0x84C0);glBindTexture(GL_TEXTURE_2D,smaaTextures[0]);bindSampler(0,sampler);
                    useProgram(program);uniform4f(cropUniform,0,0,1,1);uniform3f(colorUniform,1,1,1);glDrawArrays(GL_TRIANGLES,0,3);
                }
                activeTexture(0x84C0);return false;
            }
        }
        activeTexture(0x84C0);return true;
    };
    // R88 private in-frame oracle (BUNKER_VR_SMAA_CROP_VERIFY=1, first 12 eye
    // passes): the full-target run writes a private copy, every intermediate is
    // then poisoned, and the cropped run commits to the native target from the
    // same native input. finalRect must match byte for byte.
    static const bool verifyRequested=[]{wchar_t v[4]{};return GetEnvironmentVariableW(L"BUNKER_VR_SMAA_CROP_VERIFY",v,4)==1&&v[0]==L'1';}();
    if(limited&&verifyRequested&&smaaVerifyRuns<12&&allocateSmaaVerify(w,h)){
        ++smaaVerifyRuns;
        const int fw=finalRect[2]-finalRect[0],fh=finalRect[3]-finalRect[1];
        auto read=[&](GLuint fbo,std::vector<unsigned char>& out)->bool{
            GLint oldRead=0,selection=0,pack=0,saved[4]{};
            const GLenum keys[]{GL_PACK_ALIGNMENT,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS};
            glGetIntegerv(0x8CAA,&oldRead);glGetIntegerv(0x88ED,&pack);bindBuffer(0x88EB,0);
            for(unsigned i=0;i<4;++i){glGetIntegerv(keys[i],&saved[i]);glPixelStorei(keys[i],i?0:1);}
            bindFramebuffer(Read,fbo);glGetIntegerv(GL_READ_BUFFER,&selection);glReadBuffer(Attachment);
            out.assign(size_t(fw)*fh*4,0);
            glReadPixels(finalRect[0],finalRect[1],fw,fh,GL_RGBA,GL_UNSIGNED_BYTE,out.data());
            const bool ok=glGetError()==GL_NO_ERROR;
            glReadBuffer(selection);bindFramebuffer(Read,oldRead);bindBuffer(0x88EB,pack);
            for(unsigned i=0;i<4;++i)glPixelStorei(keys[i],saved[i]);
            return ok;
        };
        std::vector<unsigned char> reference,candidate;
        const bool referenceOk=run(smaaVerifyFbo,full,full,false)&&read(smaaVerifyFbo,reference);
        for(unsigned k=0;k<3;++k){bindFramebuffer(Draw,smaaBuffers[k]);glDrawBuffer(Attachment);glClearColor(1,0,1,1);glClear(GL_COLOR_BUFFER_BIT);}
        const bool committed=run(static_cast<GLuint>(source),workRect,finalRect,true);
        const bool candidateOk=committed&&read(static_cast<GLuint>(source),candidate);
        unsigned long long differing=0;unsigned maxDelta=0;
        if(referenceOk&&candidateOk)for(size_t i=0;i<reference.size();i+=4){
            unsigned d=0;
            for(unsigned c=0;c<4;++c){const int delta=int(reference[i+c])-int(candidate[i+c]);d=std::max(d,unsigned(delta<0?-delta:delta));}
            if(d){++differing;maxDelta=std::max(maxDelta,d);}
        }
        if(log)log("SMAA crop verify: eye=%d crop=%dx%d differing=%llu maxDelta=%u readback=%d",eye,fw,fh,
            referenceOk&&candidateOk?differing:~0ull,maxDelta,int(referenceOk&&candidateOk));
        return committed;
    }
    return run(static_cast<GLuint>(source),limited?workRect:full,limited?finalRect:full,limited);
}
bool EyeResolve::allocateSmaaVerify(int w,int h){
    if(smaaVerifyFbo&&smaaVerifyWidth==w&&smaaVerifyHeight==h)return true;
    if(!smaaVerifyTexture)glGenTextures(1,&smaaVerifyTexture);
    if(!smaaVerifyFbo)genFramebuffers(1,&smaaVerifyFbo);
    if(!smaaVerifyTexture||!smaaVerifyFbo)return false;
    GLint unpack=0;glGetIntegerv(0x88EF,&unpack);bindBuffer(0x88EC,0);
    glBindTexture(GL_TEXTURE_2D,smaaVerifyTexture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    bindBuffer(0x88EC,unpack);
    GLint aw=0,ah=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&aw);glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&ah);
    if(aw!=w||ah!=h)return false;
    bindFramebuffer(Draw,smaaVerifyFbo);framebufferTexture2D(Draw,Attachment,GL_TEXTURE_2D,smaaVerifyTexture,0);glDrawBuffer(Attachment);
    if(checkFramebuffer(Draw)!=0x8CD5)return false;
    smaaVerifyWidth=w;smaaVerifyHeight=h;return true;
}
