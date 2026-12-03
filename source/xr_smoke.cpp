// SPDX-License-Identifier: GPL-3.0-or-later
// Isolated GL/OpenXR integration check; never launches or hooks the game.
#include "xr_runtime.h"
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>

static void report(const char* format,...) {
    va_list args;va_start(args,format);std::vprintf(format,args);va_end(args);std::puts("");std::fflush(stdout);
}
static LRESULT CALLBACK windowProcedure(HWND w,UINT m,WPARAM a,LPARAM b) {return DefWindowProcW(w,m,a,b);}
struct FramebufferFixture {
    using Gen=void(APIENTRY*)(GLsizei,GLuint*);
    using Bind=void(APIENTRY*)(GLenum,GLuint);
    using Attach=void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint,GLint);
    using Delete=void(APIENTRY*)(GLsizei,const GLuint*);
    Gen gen=nullptr;Bind bind=nullptr;Attach attach=nullptr;Delete remove=nullptr;
    GLuint buffers[3]{},textures[2]{},multisampleColor=0;
    Delete deleteRenderbuffers=nullptr;
    unsigned copies=0;
    template<class T> static T proc(const char* name) {
        auto address=wglGetProcAddress(name);
        auto bits=reinterpret_cast<uintptr_t>(address);
        if(bits<=3 || bits==~uintptr_t(0)) return nullptr;
        T function=nullptr;static_assert(sizeof(function)==sizeof(address));
        std::memcpy(&function,&address,sizeof(function));return function;
    }
    bool initialize() {
        gen=proc<Gen>("glGenFramebuffers");
        bind=proc<Bind>("glBindFramebuffer");
        attach=proc<Attach>("glFramebufferTexture2D");
        remove=proc<Delete>("glDeleteFramebuffers");
        if(!gen||!bind||!attach||!remove)return false;
        gen(3,buffers);glGenTextures(2,textures);
        for(unsigned i=0;i<2;++i) {
            glBindTexture(GL_TEXTURE_2D,textures[i]);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,640,360,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            bind(0x8D40,buffers[i]);attach(0x8D40,0x8CE0,GL_TEXTURE_2D,textures[i],0);
            glDrawBuffer(0x8CE0);glClearColor(.1f,.2f,.3f,1);glClear(GL_COLOR_BUFFER_BIT);
            glReadBuffer(GL_NONE);
        }
        auto genRenderbuffers=proc<Gen>("glGenRenderbuffers");
        auto bindRenderbuffer=proc<Bind>("glBindRenderbuffer");
        auto storage=proc<void(APIENTRY*)(GLenum,GLsizei,GLenum,GLsizei,GLsizei)>("glRenderbufferStorageMultisample");
        auto attachRenderbuffer=proc<void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint)>("glFramebufferRenderbuffer");
        deleteRenderbuffers=proc<Delete>("glDeleteRenderbuffers");
        if(!genRenderbuffers||!bindRenderbuffer||!storage||!attachRenderbuffer||!deleteRenderbuffers)return false;
        genRenderbuffers(1,&multisampleColor);bindRenderbuffer(0x8D41,multisampleColor);
        storage(0x8D41,4,GL_RGBA8,640,360);bind(0x8D40,buffers[2]);
        attachRenderbuffer(0x8D40,0x8CE0,0x8D41,multisampleColor);glDrawBuffer(0x8CE0);
        glClearColor(.4f,.1f,.2f,1);glClear(GL_COLOR_BUFFER_BIT);glReadBuffer(GL_NONE);
        bind(0x8D40,0);glBindTexture(GL_TEXTURE_2D,0);
        return glGetError()==GL_NO_ERROR;
    }
    bool exercise(bvr::XrRuntime& runtime,bool& copied) {
        // Source and previously-bound read/draw targets are all distinct.
        bind(0x8CA8,buffers[1]);bind(0x8CA9,0);
        GLuint source=buffers[(copies++%2)?2:0];
        copied=runtime.copyPanel(source,640,360);
        GLint read=0,draw=0,selection=0;
        glGetIntegerv(0x8CAA,&read);glGetIntegerv(0x8CA6,&draw);glGetIntegerv(GL_READ_BUFFER,&selection);
        bool ok=read==static_cast<GLint>(buffers[1])&&draw==0&&selection==GL_NONE;
        bind(0x8CA8,source);glGetIntegerv(GL_READ_BUFFER,&selection);
        ok=ok&&selection==GL_NONE;
        bind(0x8D40,0);return ok;
    }
    void destroy() {bind(0x8D40,0);remove(3,buffers);glDeleteTextures(2,textures);deleteRenderbuffers(1,&multisampleColor);}
};
int wmain(int argc,wchar_t** argv) {
    if(argc<2 || argc>3) {std::fprintf(stderr,"Usage: xr_smoke <loader DLL> [seconds]\n");return 2;}
    int seconds=argc==3?_wtoi(argv[2]):10;if(seconds<1 || seconds>60) return 2;
    WNDCLASSW wc{};wc.lpfnWndProc=windowProcedure;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"BunkerVrSmoke";wc.style=CS_OWNDC;
    if(!RegisterClassW(&wc)) return 3;
    HWND window=CreateWindowW(wc.lpszClassName,L"Bunker VR runtime validation",WS_POPUP,0,0,640,360,nullptr,nullptr,wc.hInstance,nullptr);
    if(!window) return 4;
    HDC dc=GetDC(window);
    PIXELFORMATDESCRIPTOR pd{};pd.nSize=sizeof(pd);pd.nVersion=1;pd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    pd.iPixelType=PFD_TYPE_RGBA;pd.cColorBits=32;pd.cDepthBits=24;pd.iLayerType=PFD_MAIN_PLANE;
    int format=ChoosePixelFormat(dc,&pd);
    if(!format || !SetPixelFormat(dc,format,&pd)) return 5;
    HGLRC gl=wglCreateContext(dc);if(!gl || !wglMakeCurrent(dc,gl)) return 6;
    report("GL version=%s",glGetString(GL_VERSION));
    bvr::XrRuntime runtime;
    if(!runtime.initialize(argv[1],report)) {runtime.shutdown();wglMakeCurrent(nullptr,nullptr);wglDeleteContext(gl);ReleaseDC(window,dc);DestroyWindow(window);return 7;}
    FramebufferFixture fixture;
    if(!fixture.initialize()) {runtime.shutdown();return 9;}
    ULONGLONG end=GetTickCount64()+static_cast<ULONGLONG>(seconds)*1000;
    unsigned begun=0,submitted=0,copied=0,renderable=0,focused=0,validHands[2]{},skeletons[2]{},stateErrors=0,glErrors=0;
    bool recordedViews=false;
    std::array<unsigned,bvr::DigitalSources::Count> lastButtons{};
    while(GetTickCount64()<end && !runtime.lost()) {
        MSG message;while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {TranslateMessage(&message);DispatchMessageW(&message);}
        if(!runtime.beginFrame()) {Sleep(5);continue;}
        ++begun;if(runtime.focused()) ++focused;
        if(runtime.focused()) {
            for(unsigned source=0;source<lastButtons.size();++source) {
                const auto current=runtime.hintButton(source);
                if(current!=lastButtons[source]){
                    report("BOUND source=%u side=%u component=%u",source,current>>8,current&255u);
                    lastButtons[source]=current;
                }
            }
        }
        if(!recordedViews&&runtime.viewsValid()) {
            for(unsigned eye=0;eye<2;++eye) {
                const auto& f=runtime.view(eye).fov;
                report("VIEW eye=%u left=%.9g right=%.9g up=%.9g down=%.9g",eye,f.angleLeft,f.angleRight,f.angleUp,f.angleDown);
            }
            recordedViews=true;
        }
        for(unsigned h=0;h<2;++h) {if(runtime.hand(h).gripValid) ++validHands[h];if(runtime.hand(h).skeletonValid) ++skeletons[h];}
        if(runtime.shouldRender()) {
            ++renderable;
            glDisable(GL_SCISSOR_TEST);glDisable(0x8C89);glViewport(0,0,640,360);glClearColor(.03f,.035f,.045f,1);glClear(GL_COLOR_BUFFER_BIT);
            glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(-1,1,-1,1,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
            glBegin(GL_LINES);glColor3f(.15f,.5f,.55f);
            for(int i=-8;i<=8;++i) {float x=i/8.f;glVertex2f(x,-1);glVertex2f(x,1);glVertex2f(-1,x);glVertex2f(1,x);}glEnd();
            // Exercise the SOMA scissor/sRGB restoration regressions.
            glEnable(GL_SCISSOR_TEST);glScissor(7,9,103,107);glEnable(0x8DB9);glEnable(0x8C89);
            bool didCopy=false;
            if(begun%2) didCopy=runtime.copyPanel(0,640,360);
            else if(!fixture.exercise(runtime,didCopy)) ++stateErrors;
            if(didCopy) ++copied;
            GLint scissor[4];glGetIntegerv(GL_SCISSOR_BOX,scissor);
            if(!glIsEnabled(GL_SCISSOR_TEST) || !glIsEnabled(0x8DB9) || !glIsEnabled(0x8C89) || scissor[0]!=7 || scissor[1]!=9 || scissor[2]!=103 || scissor[3]!=107) ++stateErrors;
            if(glGetError()!=GL_NO_ERROR) ++glErrors;
        }
        if(runtime.endFrame(false)) ++submitted;
    }
    report("RESULT begun=%u submitted=%u renderable=%u copied=%u focused=%u grip=%u/%u skeleton=%u/%u state_errors=%u gl_errors=%u",
           begun,submitted,renderable,copied,focused,validHands[0],validHands[1],skeletons[0],skeletons[1],stateErrors,glErrors);
    fixture.destroy();runtime.shutdown();wglMakeCurrent(nullptr,nullptr);wglDeleteContext(gl);ReleaseDC(window,dc);DestroyWindow(window);
    return begun && begun==submitted && copied && !stateErrors && !glErrors ? 0 : 8;
}
