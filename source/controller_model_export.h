// SPDX-License-Identifier: GPL-3.0-or-later
// Standalone launcher operation. Reads the local driver's controller models.
// The game process never starts an OpenVR session for this operation.
#pragma once
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wignored-attributes"
#endif
#include "../third_party/openvr/openvr.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "digital_bindings.h"
#include "controller_model_session.h"
#include "vr_math.h"
#include <windows.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace bvr::controller_model {
template<class Fn> Fn loadFunction(HMODULE lib,const char* name){
    const auto raw=GetProcAddress(lib,name);Fn fn=nullptr;
    static_assert(sizeof(fn)==sizeof(raw));std::memcpy(&fn,&raw,sizeof(fn));return fn;
}
using MeshIndex=uint32_t;
struct Vertex {Vec3 p,n;};
struct Mesh {std::vector<Vertex> vertices;std::vector<MeshIndex> indices;};
inline Matrix transform34(const vr::HmdMatrix34_t& m){
    Matrix t=identity();
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)t.m[4*r+c]=m.m[r][c];
    return t;
}
inline HintButton named(std::string_view s){
    using B=HintButton;
    if(s=="thumbstick"||s=="joystick")return B::Stick;
    if(s=="button_a"||s=="a_button"||s=="a")return B::A;
    if(s=="button_b"||s=="b_button"||s=="b")return B::B;
    if(s=="button_x"||s=="x_button"||s=="x")return B::X;
    if(s=="button_y"||s=="y_button"||s=="y")return B::Y;
    if(s=="button_menu"||s=="menu"||s=="button_enter"||s=="enter_button")return B::Menu;
    if(s=="bumper"||s=="shoulder")return B::Bumper;
    if(s=="button_view"||s=="view")return B::View;
    if(s=="trigger")return B::Trigger;
    if(s=="button_grip"||s=="grip"||s=="squeeze"||s=="lgrip"||s=="rgrip")return B::Grip;
    if(s=="trackpad")return B::Trackpad;
    if(s=="cross"||s=="button_cross"||s=="cross_button")return B::Cross;
    if(s=="circle"||s=="button_circle"||s=="circle_button")return B::Circle;
    if(s=="square"||s=="button_square"||s=="square_button")return B::Square;
    if(s=="triangle"||s=="button_triangle"||s=="triangle_button")return B::Triangle;
    return B::None;
}
inline HintButton componentButton(std::string_view component,std::string_view mesh){
    const auto file=mesh.substr(mesh.find_last_of("/\\")+1);
    // Sony labels both hands' face controls button_a and button_b. Its OBJ
    // names distinguish the PlayStation symbols and the reserved PS button.
    for(const std::string_view prefix:{"playstation_vr2_sense_left_","playstation_vr2_sense_right_"}){
        if(file.substr(0,prefix.size())!=prefix)continue;
        const auto suffix=file.substr(prefix.size());
        if(suffix=="square.obj")return HintButton::Square;
        if(suffix=="triangle.obj")return HintButton::Triangle;
        if(suffix=="cross.obj")return HintButton::Cross;
        if(suffix=="circle.obj")return HintButton::Circle;
        if(suffix=="ps.obj"||suffix=="create.obj")return HintButton::None;
        if(suffix=="option.obj")return HintButton::Menu;
    }
    const auto direct=named(component);
    if(direct!=HintButton::None)return direct;
    // Some drivers label every face control "button", "buttonB", etc.,
    // but supply its physical identity in the component model filename.
    if(auto slash=mesh.find_last_of("/\\");slash!=mesh.npos)mesh.remove_prefix(slash+1);
    if(auto ext=mesh.rfind('.');ext!=mesh.npos)mesh=mesh.substr(0,ext);
    if(auto button=mesh.rfind("button_");button!=mesh.npos&&(button==0||mesh[button-1]=='_'))
        return named(mesh.substr(button));
    return HintButton::None;
}
// Bumped whenever exported part geometry changes, so a cache written by an
// older classifier is never paired with a newer key (folder = hash of both).
inline constexpr std::string_view exportFormat="pad2|";
// D-pad wedges, classified in the OpenXR grip frame (-Z toward the controller
// tip, +X right). The driver's component-local frame is not a reliable
// up/down reference: on the Steam Frame its +Y points toward the player,
// which swapped Up and Down (1783 headset report; the exported "Up" wedge sat
// nearest the player while the named right-hand Y button sits forward).
// Right is grip +X. Up is the pad's principal spread in the grip YZ plane,
// signed toward the tip, so a tilted face keeps its physical orientation.
struct PadAxes {Vec3 centre{},up{},right{1,0,0};};
inline bool padAxes(const std::vector<Vec3>& mids,PadAxes& axes){
    if(mids.size()<4)return false;
    Vec3 lo=mids[0],hi=mids[0];
    for(const auto& p:mids){
        if(!finite(p))return false;
        lo={std::fmin(lo.x,p.x),std::fmin(lo.y,p.y),std::fmin(lo.z,p.z)};
        hi={std::fmax(hi.x,p.x),std::fmax(hi.y,p.y),std::fmax(hi.z,p.z)};
    }
    const Vec3 c{(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f,(lo.z+hi.z)*.5f};
    double yy=0,yz=0,zz=0;
    for(const auto& p:mids){const double y=p.y-c.y,z=p.z-c.z;yy+=y*y;yz+=y*z;zz+=z*z;}
    if(!(yy+zz>0))return false;
    const double angle=.5*std::atan2(2*yz,yy-zz);
    Vec3 up{0,static_cast<float>(std::cos(angle)),static_cast<float>(std::sin(angle))};
    if(up.z>0||(up.z==0&&up.y<0))up={0,-up.y,-up.z};
    axes={c,up,{1,0,0}};
    return true;
}
inline HintButton classifyPad(const PadAxes& axes,Vec3 mid){
    const Vec3 d{mid.x-axes.centre.x,mid.y-axes.centre.y,mid.z-axes.centre.z};
    const float r=d.x*axes.right.x+d.y*axes.right.y+d.z*axes.right.z;
    const float u=d.x*axes.up.x+d.y*axes.up.y+d.z*axes.up.z;
    if(!std::isfinite(r)||!std::isfinite(u))return HintButton::None;
    return std::fabs(r)>std::fabs(u)?(r<0?HintButton::Left:HintButton::Right):
        (u<0?HintButton::Down:HintButton::Up);
}
inline bool writeMesh(const std::filesystem::path& path,const Mesh& mesh,bool highlight){
    if(mesh.vertices.empty()||mesh.indices.empty())return false;
    auto temp=path;temp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    std::ofstream out(temp,std::ios::binary|std::ios::trunc);
    auto put=[&](const auto& value){out.write(reinterpret_cast<const char*>(&value),sizeof(value));};
    auto str=[&](const char* s){out.write(s,strlen(s)+1);};
    put(0x76034569u);put(8u);put(3u);put(1u);put(0u);put(uint8_t(0));put(0u);
    str("controller");str("entities/bunker_vr/guidance/hint_glow.mat");
    put(identity());put(Vec3{1,1,1});put(uint8_t(0));put(0u);put(0u);
    put(uint32_t(mesh.vertices.size()));put(5u);
    for(unsigned element:{0u,1u,2u,4u,7u}){
        put(uint16_t(element));put(uint16_t(0));put(0u);put(element==0||element==7?3u:4u);
        for(const auto& v:mesh.vertices){
            switch(element){
            case 0:put(v.n);break;
            case 1:put(v.p);put(1.f);break;
            case 2:{const float light=highlight?1.f:.43f+.48f*std::fabs(v.n.y);put(Vec3{light,light,light});put(1.f);break;}
            case 4:put(Vec3{1,0,0});put(1.f);break;
            default:put(Vec3{.5f,.5f,0});break;
            }
        }
    }
    put(1u);put(uint32_t(mesh.indices.size()));put(0.f);
    out.write(reinterpret_cast<const char*>(mesh.indices.data()),mesh.indices.size()*sizeof(MeshIndex));
    put(0u);out.close();
    return out&&MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
inline unsigned deviceFor(vr::IVRSystem& sys,unsigned side){
    const auto role=side?vr::TrackedControllerRole_RightHand:vr::TrackedControllerRole_LeftHand;
    auto index=sys.GetTrackedDeviceIndexForControllerRole(role);
    if(index!=vr::k_unTrackedDeviceIndexInvalid&&sys.IsTrackedDeviceConnected(index)&&
       sys.GetTrackedDeviceClass(index)==vr::TrackedDeviceClass_Controller)return index;
    index=vr::k_unTrackedDeviceIndexInvalid;
    for(unsigned i=0;i<vr::k_unMaxTrackedDeviceCount;++i) {
        if(!sys.IsTrackedDeviceConnected(i)||sys.GetTrackedDeviceClass(i)!=vr::TrackedDeviceClass_Controller||
           sys.GetControllerRoleForTrackedDeviceIndex(i)!=vr::TrackedControllerRole_Invalid||
           sys.GetInt32TrackedDeviceProperty(i,vr::Prop_ControllerRoleHint_Int32)!=int(role))continue;
        if(index!=vr::k_unTrackedDeviceIndexInvalid)return vr::k_unTrackedDeviceIndexInvalid;
        index=i;
    }
    return index;
}
inline bool extractModel(vr::IVRRenderModels& models,const char* name,unsigned side,const std::filesystem::path& dir,
                         uint32_t& key,uint32_t& mask){
    vr::VRControllerState_t neutral{};
    vr::RenderModel_ControllerMode_State_t mode{};
    vr::RenderModel_ComponentState_t grip{};
    // Valve's Index model exposes OpenXR grip/pose as the "grip" component.
    // Prefer the dedicated OpenXR frame when a driver supplies both.
    if(!models.GetComponentState(name,"openxr_grip",&neutral,&mode,&grip)&&
       !models.GetComponentState(name,"grip",&neutral,&mode,&grip))return false;
    const Matrix root=inverseRigid(transform34(grip.mTrackingToComponentLocal));
    std::array<Mesh,static_cast<unsigned>(HintButton::Count)> pieces;
    const auto count=models.GetComponentCount(name);
    if(count>256)return false;
    for(unsigned c=0;c<count;++c){
        char component[256]{},part[1024]{};
        vr::RenderModel_ComponentState_t state{};
        if(!models.GetComponentName(name,c,component,sizeof(component))||
           !models.GetComponentRenderModelName(name,component,part,sizeof(part))||!part[0]||
           !models.GetComponentState(name,component,&neutral,&mode,&state)||
           !(state.uProperties&vr::VRComponentProperty_IsVisible))continue;
        vr::RenderModel_t* raw=nullptr;
        vr::EVRRenderModelError error;
        const auto start=GetTickCount64();
        do{
            error=models.LoadRenderModel_Async(part,&raw);
            if(error==vr::VRRenderModelError_Loading)Sleep(10);
        }while(error==vr::VRRenderModelError_Loading&&GetTickCount64()-start<1800);
        if(error!=vr::VRRenderModelError_None||!raw)return false;
        struct Lease {vr::IVRRenderModels& models;vr::RenderModel_t* raw;~Lease(){models.FreeRenderModel(raw);}} lease{models,raw};
        if(raw->unTriangleCount>150000||raw->unVertexCount>65536)return false;
        const auto model=transform34(state.mTrackingToComponentRenderModel);
        const auto place=multiply(root,model);
        Matrix rotate=place;rotate.m[3]=rotate.m[7]=rotate.m[11]=0;
        auto& body=pieces[0];const auto base=static_cast<unsigned>(body.vertices.size());
        for(unsigned j=0;j<raw->unVertexCount;++j){
            const auto& v=raw->rVertexData[j];const auto& p=v.vPosition.v;const auto& n=v.vNormal.v;
            body.vertices.push_back({transform(place,{p[0],p[1],p[2]}),transform(rotate,{n[0],n[1],n[2]})});
        }
        const auto fixedButton=componentButton(component,part);
        bool directionalPad=std::string_view(component)=="dpad";
        PadAxes axes;
        if(directionalPad){
            std::vector<Vec3> mids;mids.reserve(raw->unTriangleCount);
            for(unsigned i=0;i<raw->unTriangleCount;++i){
                const auto* tri=raw->rIndexData+i*3;Vec3 mid{};
                for(unsigned k=0;k<3;++k){
                    if(tri[k]>=raw->unVertexCount)return false;
                    const auto& p=raw->rVertexData[tri[k]].vPosition.v;
                    mid.x+=p[0]/3;mid.y+=p[1]/3;mid.z+=p[2]/3;
                }
                mids.push_back(transform(place,mid));
            }
            // An unclassifiable pad stays body-only; lessons then use text.
            directionalPad=padAxes(mids,axes);
        }
        for(unsigned i=0;i<raw->unTriangleCount;++i){
            const auto* tri=raw->rIndexData+i*3;Vec3 mid{};
            for(unsigned k=0;k<3;++k){
                if(tri[k]>=raw->unVertexCount)return false;
                body.indices.push_back(base+tri[k]);
                const auto& p=raw->rVertexData[tri[k]].vPosition.v;
                mid.x+=p[0]/3;mid.y+=p[1]/3;mid.z+=p[2]/3;
            }
            auto key=std::string_view(component)=="dpad"?HintButton::None:fixedButton;
            if(directionalPad)key=classifyPad(axes,transform(place,mid));
            if(key==HintButton::None)continue;
            auto& button=pieces[static_cast<unsigned>(key)];
            for(unsigned k=0;k<3;++k){
                auto v=body.vertices[base+tri[k]];
                v.p.x+=.00035f*v.n.x;v.p.y+=.00035f*v.n.y;v.p.z+=.00035f*v.n.z;
                button.indices.push_back(static_cast<unsigned>(button.vertices.size()));button.vertices.push_back(v);
            }
        }
    }
    if(pieces[0].indices.empty())return false;
    // Keep distinct driver models in the cache. An unreported component is
    // ineligible even if an older driver revision once provided it.
    key=2166136261u;mask=0;
    for(unsigned char c:exportFormat)key=(key^c)*16777619u;
    for(unsigned char c:std::string_view(name))key=(key^c)*16777619u;
    if(!key)key=1;
    const auto folder=dir/(std::to_string(key)+"_"+std::to_string(side));
    std::error_code error;
    std::filesystem::create_directories(folder,error);
    if(error)return false;
    for(unsigned i=0;i<pieces.size();++i){
        if(pieces[i].indices.empty())continue;
        const auto file="bvr_ctrl_"+std::to_string(key)+"_"+std::to_string(side)+"_"+std::to_string(i)+".msh";
        if(!writeMesh(folder/file,pieces[i],i!=0))return false;
        mask|=1u<<i;
    }
    // SteamVR's Sense-to-Touch compatibility layout reports X/Y/A/B for
    // Square/Triangle/Cross/Circle. Reuse only an actual, named Sony control.
    if(std::string_view(name).find("playstation_vr2_sense")!=std::string_view::npos){
        using B=HintButton;
        const std::pair<B,B> aliases[]={{B::Square,B::X},{B::Triangle,B::Y},{B::Cross,B::A},{B::Circle,B::B}};
        for(auto [physical,logical]:aliases){
            const auto from=static_cast<unsigned>(physical),to=static_cast<unsigned>(logical);
            if(pieces[from].indices.empty()||!pieces[to].indices.empty())continue;
            const auto file="bvr_ctrl_"+std::to_string(key)+"_"+std::to_string(side)+"_"+std::to_string(to)+".msh";
            if(!writeMesh(folder/file,pieces[from],true))return false;
            mask|=1u<<to;
        }
    }
    std::printf("BVR_CONTROLLER %u %u %u\n",side,key,mask);
    std::printf("Controller %u: %s (%zu triangles)\n",side,name,pieces[0].indices.size()/3);
    return true;
}
inline int run(const wchar_t* runtime,const wchar_t* output,HANDLE game=nullptr,ControllerModelSession* session=nullptr){
    const std::filesystem::path dir(output),apiPath=std::filesystem::path(runtime)/L"bin/win64/openvr_api.dll";
    if(!dir.is_absolute()||!apiPath.is_absolute())return 2;
    HMODULE lib=LoadLibraryExW(apiPath.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!lib)return 3;
    const auto init=loadFunction<decltype(&vr::VR_InitInternal2)>(lib,"VR_InitInternal2");
    const auto get=loadFunction<decltype(&vr::VR_GetGenericInterface)>(lib,"VR_GetGenericInterface");
    const auto stop=loadFunction<decltype(&vr::VR_ShutdownInternal)>(lib,"VR_ShutdownInternal");
    if(!init||!get||!stop)return 3;
    vr::EVRInitError err{};
    init(&err,vr::VRApplication_Background,nullptr);
    if(err!=vr::VRInitError_None)return 4;
    auto* sys=static_cast<vr::IVRSystem*>(get(vr::IVRSystem_Version,&err));
    auto* models=static_cast<vr::IVRRenderModels*>(get(vr::IVRRenderModels_Version,&err));
    std::error_code ec;std::filesystem::create_directories(dir,ec);
    bool ok=false;
    if(sys&&models&&!ec){
        std::string last[2],failed[2];
        ULONGLONG retryAt[2]{};
        do{
            for(unsigned h=0;h<2;++h){
                char current[512]{};
                const auto device=deviceFor(*sys,h);
                if(device!=vr::k_unTrackedDeviceIndexInvalid)
                    sys->GetStringTrackedDeviceProperty(device,vr::Prop_RenderModelName_String,current,sizeof(current));
                if(session&&last[h]==current)continue;
                if(session&&failed[h]==current&&GetTickCount64()<retryAt[h])continue;
                if(session)session->publish(h,0,0);
                uint32_t key=0,mask=0;
                if(!current[0]){last[h].clear();failed[h].clear();}
                else if(extractModel(*models,current,h,dir,key,mask)){
                    char verify[512]{};
                    if(deviceFor(*sys,h)!=device||!sys->GetStringTrackedDeviceProperty(device,vr::Prop_RenderModelName_String,verify,sizeof(verify))||
                       std::strcmp(verify,current)!=0)continue;
                    last[h]=current;failed[h].clear();ok=true;
                    if(session)session->publish(h,key,mask);
                }else{last[h].clear();failed[h]=current;retryAt[h]=GetTickCount64()+15000;}
            }
        }while(game&&WaitForSingleObject(game,500)==WAIT_TIMEOUT);
    }
    stop();FreeLibrary(lib);return ok?0:5;
}
inline int watch(const wchar_t* runtime,const wchar_t* output,DWORD pid){
    HANDLE game=OpenProcess(SYNCHRONIZE,FALSE,pid);
    if(!game)return 2;
    ControllerModelSession session;
    while(WaitForSingleObject(game,500)==WAIT_TIMEOUT){
        if(session.open(pid,false)&&run(runtime,output,game,&session)!=4)break;
    }
    CloseHandle(game);return 0;
}
}
