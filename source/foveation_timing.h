// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include <cstring>
namespace bvr {
// Sparse timestamp queries, never GL_TIME_ELAPSED nesting or a GPU wait.
class FoveationTiming {
    HGLRC context=nullptr;DWORD owner=0;bool tried=false,ready=false;
    struct Ticket{GLuint ids[2]{};bool pending=false;uint32_t config=0;uint64_t epoch=0,frame=0;int mode=0,w=0,h=0;}tickets[8];
    struct Stats{uint64_t sum=0,peak=0,epoch=0;unsigned count=0;uint32_t config=0;int w=0,h=0;}stats[3];
    unsigned calls=0,reports=0;
    void(APIENTRY* gen)(GLsizei,GLuint*)=nullptr;
    void(APIENTRY* del)(GLsizei,const GLuint*)=nullptr;
    void(APIENTRY* counter)(GLuint,GLenum)=nullptr;
    void(APIENTRY* available)(GLuint,GLenum,GLuint*)=nullptr;
    void(APIENTRY* result)(GLuint,GLenum,uint64_t*)=nullptr;
    void(APIENTRY* bits)(GLenum,GLenum,GLint*)=nullptr;
    void(APIENTRY* bindBuffer)(GLenum,GLuint)=nullptr;
    template<class T>bool load(T& out,const char* name){auto p=wglGetProcAddress(name);auto v=reinterpret_cast<intptr_t>(p);out=nullptr;if(v>3&&v!=-1)std::memcpy(&out,&p,sizeof(out));return out!=nullptr;}
    bool initialize(){
        auto ctx=wglGetCurrentContext();if(!ctx||(context&&context!=ctx))return false;
        if(tried)return ready;context=ctx;owner=GetCurrentThreadId();tried=true;
        const char* names=reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        if(!names||!std::strstr(names,"GL_ARB_query_buffer_object")||!std::strstr(names,"GL_ARB_timer_query"))return false;
        if(!load(gen,"glGenQueries")||!load(del,"glDeleteQueries")||!load(counter,"glQueryCounter")||
           !load(available,"glGetQueryObjectuiv")||!load(result,"glGetQueryObjectui64v")||!load(bits,"glGetQueryiv")||!load(bindBuffer,"glBindBuffer"))return false;
        GLint width=0;bits(0x8e28,0x8864,&width);ready=width==64;return ready;
    }
public:
    int begin(bool enabled,int mode,int w,int h,uint32_t config,uint64_t epoch,LogFunction log,
              const char* label="Foveation GPU material pass",uint64_t frame=0){
        if(!enabled||(!frame && ++calls%31)||mode<0||mode>2||!initialize()||owner!=GetCurrentThreadId()||context!=wglGetCurrentContext())return -1;
        GLint prior=0;glGetIntegerv(0x9193,&prior);if(prior)bindBuffer(0x9192,0);
        for(auto& ticket:tickets)if(ticket.pending){
            GLuint done=0;available(ticket.ids[1],0x8867,&done);if(!done)continue;
            uint64_t a=0,b=0;result(ticket.ids[0],0x8866,&a);result(ticket.ids[1],0x8866,&b);ticket.pending=false;
            if(ticket.epoch!=epoch||ticket.config!=config||ticket.w!=w||ticket.h!=h||b<a||b-a>1000000000)continue;
            if(ticket.frame){
                if(log)log("Shell scene GPU: frame=%llu elapsedMs=%.4f",(unsigned long long)ticket.frame,double(b-a)/1e6);
                continue;
            }
            auto& s=stats[ticket.mode];
            if(s.epoch!=epoch||s.config!=config||s.w!=w||s.h!=h)s={0,0,epoch,0,config,w,h};
            s.sum+=b-a;if(b-a>s.peak)s.peak=b-a;
            if(++s.count==16){
                if(log&&reports++<32)log("%s: mode=%d size=%dx%d config=%u samples=16 meanMs=%.4f peakMs=%.4f; not total frame time",label,ticket.mode,w,h,config,double(s.sum)/16000000.,double(s.peak)/1000000.);
                s.sum=s.peak=s.count=0;
            }
        }
        if(prior)bindBuffer(0x9192,GLuint(prior));
        for(unsigned i=0;i<8;++i){auto& t=tickets[i];if(t.pending)continue;
            if(!t.ids[0])gen(2,t.ids);if(!t.ids[0]||!t.ids[1])return -1;
            t.frame=frame;t.config=config;t.epoch=epoch;t.mode=mode;t.w=w;t.h=h;counter(t.ids[0],0x8e28);return int(i);
        }
        return -1;
    }
    void end(int ticket){if(ticket<0)return;auto& t=tickets[ticket];counter(t.ids[1],0x8e28);t.pending=true;}
    void shutdown(){
        if(context&&(owner!=GetCurrentThreadId()||context!=wglGetCurrentContext()))return;
        for(auto& t:tickets){if(t.ids[0]&&del)del(2,t.ids);t={};}for(auto& s:stats)s={};
        context=nullptr;owner=0;tried=ready=false;calls=reports=0;
    }
};
}
