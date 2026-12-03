// SPDX-License-Identifier: GPL-3.0-or-later
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eye_resolve.h"
#include "texture_history.h"
#include "mirror_window.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
template<class T> T proc(const char* name) {
    auto address=wglGetProcAddress(name);assert(reinterpret_cast<uintptr_t>(address)>3);
    T function=nullptr;std::memcpy(&function,&address,sizeof(function));return function;
}
LRESULT CALLBACK procedure(HWND w,UINT m,WPARAM a,LPARAM b){return DefWindowProcW(w,m,a,b);}
#include "smaa_smoke.inc"
void testCombined() {
    int visible[4]{};
    assert(bvr::mirrorVisibleRect(2000,1000,1000,500,100,50,900,450,visible));
    assert(visible[0]==200&&visible[1]==100&&visible[2]==1600&&visible[3]==800);
    assert(bvr::mirrorVisibleRect(2000,1000,1000,500,-200,-100,600,300,visible));
    assert(visible[0]==0&&visible[1]==400&&visible[2]==1200&&visible[3]==600);
    assert(!bvr::mirrorVisibleRect(2000,1000,1000,500,1000,0,1100,500,visible));
    assert(!bvr::mirrorVisibleRect(2000,1000,0,500,0,0,1,1,visible));
    using Gen=void(APIENTRY*)(GLsizei,GLuint*);using Bind=void(APIENTRY*)(GLenum,GLuint);
    auto gen=proc<Gen>("glGenFramebuffers");auto bind=proc<Bind>("glBindFramebuffer");
    auto remove=proc<void(APIENTRY*)(GLsizei,const GLuint*)>("glDeleteFramebuffers");
    auto attach=proc<void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint,GLint)>("glFramebufferTexture2D");
    auto active=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");
    auto sampleMask=proc<void(APIENTRY*)(GLuint,GLbitfield)>("glSampleMaski");
    GLuint fbo=0,texture=0;gen(1,&fbo);glGenTextures(1,&texture);
    bvr::EyeResolve eyes[2];assert(eyes[0].initialize(nullptr)&&eyes[1].initialize(nullptr));
    const int crop[4]{0,0,16,16};std::vector<unsigned char> input(16*16*4),out(64*48*4);
    for(unsigned eye=0;eye<2;++eye) {
        for(unsigned p=0;p<256;++p){input[p*4]=eye?0:255;input[p*4+1]=0;input[p*4+2]=eye?255:0;input[p*4+3]=255;}
        active(0x84C0);glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,input.data());
        bind(0x8D40,fbo);attach(0x8D40,0x8CE0,GL_TEXTURE_2D,texture,0);glDrawBuffer(0x8CE0);
        assert(eyes[eye].resolve(fbo,16,16,crop,16,16,1,1,1));
    }
    const float bounds[4]{-1,-1,1,1};
    active(0x84C1);glBindTexture(GL_TEXTURE_2D,texture);active(0x84C3);
    sampleMask(0,0);glEnable(0x8E51);glEnable(0x809E);glEnable(0x80A0);
    assert(eyes[0].presentCombined(eyes[1],bounds,bounds,64,48));
    assert(glIsEnabled(0x8E51)&&glIsEnabled(0x809E)&&glIsEnabled(0x80A0));
    GLint saved=0;glGetIntegerv(0x84E0,&saved);assert(saved==0x84C3);
    active(0x84C1);glGetIntegerv(GL_TEXTURE_BINDING_2D,&saved);assert(saved==GLint(texture));
    bind(0x8CA8,0);glReadBuffer(GL_BACK);glReadPixels(0,0,64,48,GL_RGBA,GL_UNSIGNED_BYTE,out.data());
    for(int y=0;y<48;++y)for(int x=0;x<64;++x) {
        // Independent oracle: symmetric projection maps pixel centers to [-1,1].
        double t=-1.+2.*(x+.5)/64.;double a=std::clamp((t-.60)/.28,0.,1.);a=a*a*(3.-2.*a);
        assert(std::abs(int(out[(y*64+x)*4])-int(std::lround(255*(1-a))))<=2);
        assert(out[(y*64+x)*4+1]==0);
        assert(std::abs(int(out[(y*64+x)*4+2])-int(std::lround(255*a)))<=2);
    }
    // Compositing must not mutate either eye, including the right one.
    for(unsigned eye=0;eye<2;++eye){
        bind(0x8CA8,eyes[eye].framebuffer());glReadBuffer(0x8CE0);
        glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,input.data());
        for(unsigned p=0;p<256;++p){assert(input[p*4]==(eye?0:255));assert(input[p*4+2]==(eye?255:0));}
    }
    const float disjoint[4]{4,-1,6,1};assert(eyes[0].presentCombined(eyes[1],bounds,disjoint,64,48));
    bind(0x8CA8,0);glReadBuffer(GL_BACK);unsigned char pixel[4]{};glReadPixels(32,24,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[0]==255&&pixel[2]==0); // rejected geometry keeps left-eye fallback
    for(GLenum cap:{0x8E51,0x809E,0x80A0})glDisable(cap);sampleMask(0,~0u);
    eyes[0].shutdown();eyes[1].shutdown();bind(0x8D40,0);remove(1,&fbo);glDeleteTextures(1,&texture);
    active(0x84C0);assert(glGetError()==GL_NO_ERROR);
    std::puts("PASS: combined mirror blend oracle, unchanged eye pixels, hostile sample state, unit1 restore and left fallback");
}
void testHistory() {
    using Gen=void(APIENTRY*)(GLsizei,GLuint*);using Bind=void(APIENTRY*)(GLenum,GLuint);
    using Delete=void(APIENTRY*)(GLsizei,const GLuint*);
    auto gen=proc<Gen>("glGenFramebuffers");auto bind=proc<Bind>("glBindFramebuffer");
    auto remove=proc<Delete>("glDeleteFramebuffers");
    auto attach=proc<void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint,GLint)>("glFramebufferTexture2D");
    auto active=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");
    auto mask=proc<void(APIENTRY*)(GLuint,GLboolean,GLboolean,GLboolean,GLboolean)>("glColorMaski");
    auto getMask=proc<void(APIENTRY*)(GLenum,GLuint,GLboolean*)>("glGetBooleani_v");
    GLuint fbo=0,texture=0;gen(1,&fbo);glGenTextures(1,&texture);
    bvr::TextureHistory history;assert(history.initialize(nullptr));
    unsigned comparisons=0;
    for(GLint internalFormat:{0x822F,0x8230,0x881A,0x8814})for(int resize=0;resize<5;++resize) {
        bool rg=internalFormat==0x822F||internalFormat==0x8230;
        int w=13+resize*3,h=17+resize*2;size_t count=size_t(w*h)*4;
        std::vector<float> baseline(count),eyes[2]{std::vector<float>(count),std::vector<float>(count)},out(count);
        for(size_t i=0;i<count;++i) {baseline[i]=float(i%127)/128;eyes[0][i]=float(i%79)/128;eyes[1][i]=float(i%61)/64;}
        if(rg)for(size_t i=0;i<count;++i)if(i%4>=2)baseline[i]=eyes[0][i]=eyes[1][i]=float(i%4==3);
        active(0x84C0);glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,internalFormat,w,h,0,GL_RGBA,GL_FLOAT,baseline.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        bind(0x8D40,fbo);attach(0x8D40,0x8CE0,GL_TEXTURE_2D,texture,0);glReadBuffer(0x8CE0);
        auto read=[&] {glBindTexture(GL_TEXTURE_2D,texture);glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_FLOAT,out.data());};
        auto equal=[&](const std::vector<float>& expected){read();assert(out==expected);comparisons+=unsigned(count);};
        auto upload=[&](const std::vector<float>& data){glBindTexture(GL_TEXTURE_2D,texture);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,GL_RGBA,GL_FLOAT,data.data());};
        for(int frame=0;frame<8;++frame) {
            glEnable(GL_SCISSOR_TEST);glScissor(1,2,2,3);glEnable(0x8DB9);mask(0,0,1,0,1);active(0x84C3);
            assert(history.begin(fbo,frame==4));
            GLint value=0;GLboolean colors[4]{};
            glGetIntegerv(0x84E0,&value);assert(value==0x84C3);
            glGetIntegerv(0x8CA6,&value);assert(value==int(fbo));glGetIntegerv(0x8CAA,&value);assert(value==int(fbo));
            getMask(GL_COLOR_WRITEMASK,0,colors);assert(!colors[0]&&colors[1]&&!colors[2]&&colors[3]);
            assert(glIsEnabled(GL_SCISSOR_TEST)&&glIsEnabled(0x8DB9));
            active(0x84C0);
            for(unsigned eye:{1u,0u}) {
                assert(history.select(eye));
                if(frame==0||frame==4) {read();for(size_t i=0;i<count;++i)assert(out[i]==float(i%4<2||(rg&&i%4==3)));}
                else equal(eyes[eye]);
                upload(eyes[eye]);assert(history.capture(eye));
                // The following eye must never see this eye's new history.
            }
            history.end();equal(baseline);
            assert(glGetError()==GL_NO_ERROR);
        }
        glBindTexture(GL_TEXTURE_2D,texture);GLint filter=0;
        glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,&filter);assert(filter==GL_LINEAR);
    }
    history.shutdown();bind(0x8D40,0);remove(1,&fbo);glDeleteTextures(1,&texture);
    std::printf("PASS: %u exact floating-point history comparisons; two eyes, 4 formats, 5 sizes, generation resets, native restoration and hostile GL state.\n",comparisons);
}
}
int wmain() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    WNDCLASSW wc{};wc.lpfnWndProc=procedure;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"BvrEyeResolveTest";wc.style=CS_OWNDC;
    assert(RegisterClassW(&wc));
    HWND window=CreateWindowW(wc.lpszClassName,L"Bunker VR GPU test",WS_POPUP,0,0,64,48,nullptr,nullptr,wc.hInstance,nullptr);assert(window);
    HDC dc=GetDC(window);PIXELFORMATDESCRIPTOR pd{};pd.nSize=sizeof(pd);pd.nVersion=1;
    pd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pd.iPixelType=PFD_TYPE_RGBA;pd.cColorBits=32;pd.cDepthBits=24;
    int format=ChoosePixelFormat(dc,&pd);assert(format&&SetPixelFormat(dc,format,&pd));
    HGLRC context=wglCreateContext(dc);assert(context&&wglMakeCurrent(dc,context));
    std::printf("GL %s\n",glGetString(GL_VERSION));
    using Gen=void(APIENTRY*)(GLsizei,GLuint*);using Bind=void(APIENTRY*)(GLenum,GLuint);
    auto gen=proc<Gen>("glGenFramebuffers"),genBuffers=proc<Gen>("glGenBuffers");
    auto bind=proc<Bind>("glBindFramebuffer"),bindBuffer=proc<Bind>("glBindBuffer");
    auto attach=proc<void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint,GLint)>("glFramebufferTexture2D");
    auto active=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");
    auto enablei=proc<void(APIENTRY*)(GLenum,GLuint)>("glEnablei");
    auto maski=proc<void(APIENTRY*)(GLuint,GLboolean,GLboolean,GLboolean,GLboolean)>("glColorMaski");
    auto booleani=proc<void(APIENTRY*)(GLenum,GLuint,GLboolean*)>("glGetBooleani_v");
    auto enabledi=proc<GLboolean(APIENTRY*)(GLenum,GLuint)>("glIsEnabledi");
    using Delete=void(APIENTRY*)(GLsizei,const GLuint*);
    auto remove=proc<Delete>("glDeleteFramebuffers"),removeBuffers=proc<Delete>("glDeleteBuffers");
    GLuint buffers[2]{},textures[2]{},unpack=0;gen(2,buffers);glGenTextures(2,textures);genBuffers(1,&unpack);
    std::vector<unsigned char> source(64*48*4);
    for(int y=0;y<48;++y)for(int x=0;x<64;++x) {
        size_t i=(y*64+x)*4;source[i]=static_cast<unsigned char>(x*4);source[i+1]=static_cast<unsigned char>(y*5);
        source[i+2]=static_cast<unsigned char>((x*17+y*11)%256);source[i+3]=255;
    }
    for(int i=0;i<2;++i) {
        glBindTexture(GL_TEXTURE_2D,textures[i]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,48,0,GL_RGBA,GL_UNSIGNED_BYTE,source.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        bind(0x8D40,buffers[i]);attach(0x8D40,0x8CE0,GL_TEXTURE_2D,textures[i],0);glReadBuffer(GL_NONE);
    }
    bvr::EyeResolve resolver;assert(resolver.initialize(nullptr));
    bvr::MultisampleStage standaloneStage;
    const int crop[]{7,3,56,43};unsigned compared=0,failures=0;int maxError=0;
    auto genRenderbuffers=proc<Gen>("glGenRenderbuffers");
    auto bindRenderbuffer=proc<Bind>("glBindRenderbuffer");
    auto storage=proc<void(APIENTRY*)(GLenum,GLsizei,GLenum,GLsizei,GLsizei)>("glRenderbufferStorageMultisample");
    auto attachRenderbuffer=proc<void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint)>("glFramebufferRenderbuffer");
    auto blit=proc<void(APIENTRY*)(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum)>("glBlitFramebuffer");
    auto deleteRenderbuffers=proc<Delete>("glDeleteRenderbuffers");
    auto disablei=proc<void(APIENTRY*)(GLenum,GLuint)>("glDisablei");
    GLuint multisample=0,multisampleColor=0;gen(1,&multisample);genRenderbuffers(1,&multisampleColor);
    GLint maxSamples=0;glGetIntegerv(0x8D57,&maxSamples);
    for(int samples:{0,2,4,8}) {
    if(samples>maxSamples)continue;
    for(GLenum cap:{GL_SCISSOR_TEST,GL_DEPTH_TEST,GL_CULL_FACE,GL_ALPHA_TEST,0x8DB9,0x8C89,0x3000})glDisable(cap);
    bindBuffer(0x88EC,0);disablei(GL_BLEND,0);maski(0,1,1,1,1);
    if(samples) {
        bindRenderbuffer(0x8D41,multisampleColor);storage(0x8D41,samples,GL_RGBA8,64,48);
        bind(0x8CA9,multisample);attachRenderbuffer(0x8CA9,0x8CE0,0x8D41,multisampleColor);glDrawBuffer(0x8CE0);
        bind(0x8CA8,buffers[0]);glReadBuffer(0x8CE0);
        blit(0,0,64,48,0,0,64,48,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        glReadBuffer(GL_NONE);bind(0x8CA8,multisample);glReadBuffer(GL_NONE);
        assert(glGetError()==GL_NO_ERROR);
    }
    for(int pass=-1;pass<12;++pass) {
        // Each frame changes. A cached menu/previous-eye image must fail the
        // independent oracle even if every GL operation reports success.
        bindBuffer(0x88EC,0);active(0x84C0);glBindTexture(GL_TEXTURE_2D,textures[0]);
        for(size_t i=0;i<source.size();i+=4)source[i+2]=static_cast<unsigned char>(source[i+2]+17);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,64,48,GL_RGBA,GL_UNSIGNED_BYTE,source.data());
        if(samples) {
            glDisable(GL_SCISSOR_TEST);glDisable(0x8DB9);glDisable(0x8C89);
            bind(0x8CA8,buffers[0]);glReadBuffer(0x8CE0);bind(0x8CA9,multisample);
            blit(0,0,64,48,0,0,64,48,GL_COLOR_BUFFER_BIT,GL_NEAREST);glReadBuffer(GL_NONE);
        }
        int w=37+pass,h=29+pass;float gamma=pass%2?1.4f:1.f,brightness=pass%3?1.f:.8f,contrast=pass%4?1.f:1.2f;
        bind(0x8CA8,buffers[1]);bind(0x8CA9,0);glViewport(4,7,53,31);
        glEnable(GL_SCISSOR_TEST);glScissor(9,11,3,5);glEnable(0x8DB9);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);
        glEnable(0x8C89);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_NEVER,1);glEnable(0x3000);
        glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);enablei(GL_BLEND,0);enablei(GL_BLEND,1);
        maski(0,GL_FALSE,GL_TRUE,GL_FALSE,GL_TRUE);maski(1,GL_TRUE,GL_FALSE,GL_TRUE,GL_FALSE);
        bindBuffer(0x88EC,unpack);active(0x84C0);glBindTexture(GL_TEXTURE_2D,textures[1]);active(0x84C3);
        if(pass==-1) {
            for(GLenum cap:{GL_SCISSOR_TEST,GL_DEPTH_TEST,GL_CULL_FACE,GL_ALPHA_TEST,0x8DB9,0x8C89,0x3000})glDisable(cap);
        }
        assert(glGetError()==GL_NO_ERROR);
        if(samples) {
            GLuint resolved=0;assert(standaloneStage.prepare(multisample,64,48,resolved));assert(resolved!=multisample);
            assert(bool(glIsEnabled(0x8C89))==(pass!=-1));
            bind(0x8CA8,resolved);glReadBuffer(0x8CE0);
            unsigned char pixel[4]{};glReadPixels(17,19,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            for(int c=0;c<4;++c)assert(pixel[c]==source[(19*64+17)*4+c]);
            bind(0x8CA8,buffers[1]);
        }
        assert(resolver.resolve(samples?multisample:buffers[0],64,48,crop,w,h,gamma,brightness,contrast));
        glClearColor(.2f,.3f,.4f,.5f);
        assert(resolver.presentDesktop(64,48));
        GLfloat clear[4]{};glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);
        assert(clear[0]==.2f&&clear[1]==.3f&&clear[2]==.4f&&clear[3]==.5f);
        GLint value=0,viewport[4]{},polygon[2]{};GLboolean mask[4]{};
        glGetIntegerv(0x8CAA,&value);assert(value==static_cast<GLint>(buffers[1]));
        glGetIntegerv(0x8CA6,&value);assert(value==0);glGetIntegerv(GL_READ_BUFFER,&value);assert(value==GL_NONE);
        glGetIntegerv(0x84E0,&value);assert(value==0x84C3);glGetIntegerv(0x88EF,&value);assert(value==static_cast<GLint>(unpack));
        active(0x84C0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&value);assert(value==static_cast<GLint>(textures[1]));
        glGetIntegerv(GL_VIEWPORT,viewport);assert(viewport[0]==4&&viewport[1]==7&&viewport[2]==53&&viewport[3]==31);
        glGetIntegerv(GL_POLYGON_MODE,polygon);assert(polygon[0]==GL_LINE&&polygon[1]==GL_LINE);
        booleani(GL_COLOR_WRITEMASK,0,mask);assert(!mask[0]&&mask[1]&&!mask[2]&&mask[3]);
        booleani(GL_COLOR_WRITEMASK,1,mask);assert(mask[0]&&!mask[1]&&mask[2]&&!mask[3]);
        assert(enabledi(GL_BLEND,0)&&enabledi(GL_BLEND,1));
        for(GLenum cap:{GL_SCISSOR_TEST,GL_DEPTH_TEST,GL_CULL_FACE,GL_ALPHA_TEST,0x8DB9,0x8C89,0x3000})assert(bool(glIsEnabled(cap))==(pass!=-1));
        bind(0x8CA8,resolver.framebuffer());glReadBuffer(0x8CE0);
        std::vector<unsigned char> output(w*h*4);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,output.data());
        bind(0x8CA8,0);glReadBuffer(GL_BACK);
        std::vector<unsigned char> desktop(64*48*4);glReadPixels(0,0,64,48,GL_RGBA,GL_UNSIGNED_BYTE,desktop.data());
        const int mw=std::min(64,48*w/h),mh=mw==64?64*h/w:48;
        const int mx=(64-mw)/2,my=(48-mh)/2;
        for(int y=0;y<48;++y)for(int x=0;x<64;++x)for(int c=0;c<3;++c){
            double expected=0;
            if(x>=mx&&x<mx+mw&&y>=my&&y<my+mh){
                double sx=(x-mx+.5)*w/mw-.5,sy=(y-my+.5)*h/mh-.5;
                int ix=int(std::floor(sx)),iy=int(std::floor(sy));double fx=sx-ix,fy=sy-iy;
                auto pixel=[&](int px,int py){return output[(std::clamp(py,0,h-1)*w+std::clamp(px,0,w-1))*4+c];};
                expected=(pixel(ix,iy)*(1-fx)+pixel(ix+1,iy)*fx)*(1-fy)+(pixel(ix,iy+1)*(1-fx)+pixel(ix+1,iy+1)*fx)*fy;
            }
            const int error=std::abs(int(std::lround(expected))-desktop[(y*64+x)*4+c]);
            if(error>2&&failures++<8)std::printf("Desktop mirror mismatch %d,%d channel=%d error=%d\n",x,y,c,error);
            ++compared;
        }
        assert(glGetError()==GL_NO_ERROR);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x)for(int c=0;c<3;++c) {
            double sx=crop[0]+(x+.5)*(crop[2]-crop[0])/w-.5,sy=crop[1]+(y+.5)*(crop[3]-crop[1])/h-.5;
            int ix=int(std::floor(sx)),iy=int(std::floor(sy));double fx=sx-ix,fy=sy-iy;
            auto pixel=[&](int px,int py){return source[(std::clamp(py,0,47)*64+std::clamp(px,0,63))*4+c]/255.0;};
            double sampled=(pixel(ix,iy)*(1-fx)+pixel(ix+1,iy)*fx)*(1-fy)+(pixel(ix,iy+1)*(1-fx)+pixel(ix+1,iy+1)*fx)*fy;
            int expected=int(std::lround(std::clamp(((std::pow(sampled,1.0/gamma)-.5)*contrast+.5)*brightness,0.0,1.0)*255));
            int error=std::abs(expected-output[(y*w+x)*4+c]);maxError=std::max(maxError,error);
            if(error>2&&failures++<8)std::printf("Pixel mismatch pass=%d xy=%d,%d channel=%d actual=%u expected=%d\n",pass,x,y,c,output[(y*w+x)*4+c],expected);
            ++compared;
        }
    }
    // Test the pre-HUD mask against an independent radial oracle, on both
    // resolved and multisampled native targets. It must preserve scene alpha.
    for(GLenum cap:{GL_SCISSOR_TEST,GL_DEPTH_TEST,GL_CULL_FACE,GL_ALPHA_TEST,0x8DB9,0x8C89,0x3000})glDisable(cap);
    bindBuffer(0x88EC,0);maski(0,1,1,1,1);disablei(GL_BLEND,0);
    const GLuint comfortTarget=samples?multisample:buffers[0];
    for(float fade:{0.f,.375f,1.f})for(float vignette:{0.f,.75f}){
    if(fade==0&&vignette==0)continue;
    bind(0x8CA9,comfortTarget);glClearColor(1,1,1,.5f);glClear(GL_COLOR_BUFFER_BIT);
    glViewport(3,5,13,17);glEnable(GL_SCISSOR_TEST);glScissor(1,1,1,1);glEnable(0x8C89);
    glEnable(0x80A0);glEnable(0x8E51);glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
    assert(resolver.drawComfort(crop,.63f,vignette,fade));
    GLint comfortViewport[4]{};glGetIntegerv(GL_VIEWPORT,comfortViewport);
    assert(comfortViewport[0]==3&&comfortViewport[1]==5&&comfortViewport[2]==13&&comfortViewport[3]==17);
    assert(glIsEnabled(GL_SCISSOR_TEST)&&glIsEnabled(0x8C89)&&glIsEnabled(0x80A0)&&glIsEnabled(0x8E51));
    assert(!enabledi(GL_BLEND,0));
    glDisable(GL_SCISSOR_TEST);glDisable(0x8C89);glDisable(0x80A0);glDisable(0x8E51);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    GLuint comfortRead=comfortTarget;if(samples)assert(standaloneStage.prepare(comfortTarget,64,48,comfortRead));
    bind(0x8CA8,comfortRead);glReadBuffer(0x8CE0);
    std::vector<unsigned char> comfortPixels(64*48*4);glReadPixels(0,0,64,48,GL_RGBA,GL_UNSIGNED_BYTE,comfortPixels.data());
    for(int y=0;y<48;++y)for(int x=0;x<64;++x){
        double alpha=0;
        if(x>=crop[0]&&x<crop[2]&&y>=crop[1]&&y<crop[3]){
            double u=2.*(x+.5-crop[0])/(crop[2]-crop[0])-1.,v=2.*(y+.5-crop[1])/(crop[3]-crop[1])-1.;
            double t=std::clamp((std::sqrt(u*u+v*v)-.63)/.37,0.,1.);
            alpha=1.-(1.-fade)*(1.-t*t*(3-2*t)*vignette);
        }
        int expected=int(std::lround(255*(1-alpha)));
        for(int c=0;c<3;++c)assert(std::abs(int(comfortPixels[(y*64+x)*4+c])-expected)<=2);
        assert(std::abs(int(comfortPixels[(y*64+x)*4+3])-128)<=1);
    }
    assert(glGetError()==GL_NO_ERROR);
    }
    std::printf("PASS: comfort and scene fade pixel oracle/alpha/state, source samples=%d; cropped eye and mirror checks.\n",samples);
    }
    standaloneStage.shutdown();remove(1,&multisample);deleteRenderbuffers(1,&multisampleColor);
    bindBuffer(0x88EC,0);bind(0x8D40,0);resolver.shutdown();remove(2,buffers);removeBuffers(1,&unpack);glDeleteTextures(2,textures);
    assert(glGetError()==GL_NO_ERROR);testCombined();testHistory();testSmaa();
    assert(glGetError()==GL_NO_ERROR);wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);
    std::printf("%s: %u GPU channels compared with independent CPU crop/filter/color oracle, max error %d/255; changing frame content, 13 resizes per supported sample count.\n",failures?"FAIL":"PASS",compared,maxError);
    return failures?1:0;
}
