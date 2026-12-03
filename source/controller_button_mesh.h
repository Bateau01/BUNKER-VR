// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

namespace bvr {
struct ButtonTriangles {
    uint64_t key=0;
    std::vector<Vec3> positions;
};
// Only read the single-submesh format emitted by controller_model::writeMesh.
// All component positions already include the driver's neutral grip transform.
inline std::vector<Vec3> readButtonTriangles(const std::filesystem::path& file) {
    std::ifstream in(file,std::ios::binary);
    auto read=[&](auto& v){return bool(in.read(reinterpret_cast<char*>(&v),sizeof(v)));};
    auto u32=[&](uint32_t expected){uint32_t v;return read(v)&&v==expected;};
    auto stringIs=[&](const char* expected) {
        do {if(in.get()!=*expected)return false;} while(*expected++);
        return true;
    };
    if(!u32(0x76034569)||!u32(8)||!u32(3)||!u32(1)||!u32(0)||in.get()!=0||!u32(0)||
       !stringIs("controller")||!stringIs("entities/bunker_vr/guidance/hint_glow.mat"))return {};
    in.ignore(sizeof(Matrix)+sizeof(Vec3));
    uint32_t count=0;
    if(in.get()!=0||!u32(0)||!u32(0)||!read(count)||!count||count>65536||!u32(5))return {};
    std::vector<Vec3> vertices(count);
    for(unsigned kind:{0u,1u,2u,4u,7u}) {
        const unsigned channels=(kind==0||kind==7)?3:4;
        if(!u32(kind)||!u32(0)||!u32(channels))return {};
        if(kind==1) {
            for(auto& p:vertices) {
                float w;
                if(!read(p)||!read(w)||w!=1.f||!finite(p)||std::fabs(p.x)>1||std::fabs(p.y)>1||std::fabs(p.z)>1)return {};
            }
        } else in.seekg(std::streamoff(count)*channels*sizeof(float),std::ios::cur);
    }
    uint32_t n=0;
    if(!u32(1)||!read(n)||!n||n%3||n>196608||!u32(0))return {};
    std::vector<Vec3> triangles(n);
    for(auto& p:triangles){uint32_t index;if(!read(index)||index>=count)return {};p=vertices[index];}
    if(!u32(0)||in.peek()!=std::ifstream::traits_type::eof())return {};
    return triangles;
}
struct ControllerButtonPicture {
    const ButtonTriangles* mesh=nullptr;
    Matrix worldGrip{};
    float pulse=0,opacity=0;
};
}
