// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

// Exact c214 stream only. Offsets/count widths verified independently from
// the game, native serialization and native deserializer, not upstream ABI.
namespace bvr::nativeHullStream {
inline uint32_t word(const unsigned char* p){uint32_t v;std::memcpy(&v,p,4);return v;}
inline float scalar(const unsigned char* p){float v;std::memcpy(&v,p,4);return v;}
struct Layout {unsigned vertices=0,edges=0,faces=0;size_t edgeAt=0,faceAt=0;};
inline bool validate(const unsigned char* data,size_t size,Layout& out,bool weaponTranslation=false){
    if(!data||size<128||size>65536||word(data)!=6||word(data+20)!=6||word(data+4)!=word(data+16)||
       word(data+8)||word(data+12)||word(data+28)||word(data+96))return false;
    for(unsigned i=0;i<16;++i){
        const float value=scalar(data+32+4*i);
        if(weaponTranslation&&i>=12&&i<=14){
            if(!std::isfinite(value)||std::fabs(value)>1.f)return false;
        } else if(value!=(i%5==0?1.f:0.f))return false;
    }
    const auto vertexWord=word(data+100),edgeWord=word(data+112);
    Layout x;x.vertices=vertexWord&65535;x.edges=edgeWord&65535;x.faces=word(data+108);
    if(vertexWord!=word(data+104)||edgeWord>>16!=x.vertices||x.vertices<4||x.vertices>256||
       x.edges<12||x.edges>4096||x.edges%2||x.faces<4||x.faces>1024||
       word(data+116)>x.faces||!std::isfinite(scalar(data+120)))return false;
    x.edgeAt=124+x.vertices*16;x.faceAt=x.edgeAt+x.edges*16;
    if(size!=x.faceAt+x.faces*4+4||std::memcmp(data+size-4," end",4))return false;
    for(unsigned i=0;i<x.vertices;++i){
        const auto* p=data+124+i*16;
        if(!std::isfinite(scalar(p))||!std::isfinite(scalar(p+4))||!std::isfinite(scalar(p+8))||scalar(p+12)!=1.f)return false;
    }
    const auto edge=[&](unsigned i,unsigned field){return word(data+x.edgeAt+i*16+field*4);};
    for(unsigned i=0;i<x.edges;++i){
        const auto twin=edge(i,1),next=edge(i,2),previous=edge(i,3);
        if(edge(i,0)>=x.vertices||twin>=x.edges||next>=x.edges||previous>=x.edges)return false;
        if(edge(twin,1)!=i||edge(next,3)!=i||edge(previous,2)!=i)return false;
    }
    bool visited[4096]{};unsigned total=0;
    for(unsigned f=0;f<x.faces;++f){
        const auto start=word(data+x.faceAt+f*4);if(start>=x.edges)return false;
        unsigned current=start,count=0;
        do {
            if(current>=x.edges||visited[current]||++count>256)return false;
            visited[current]=true;++total;current=edge(current,2);
        }while(current!=start);
        if(count<3)return false;
    }
    if(total!=x.edges||int(x.vertices)-int(x.edges/2)+int(x.faces)!=2)return false;
    out=x;return true;
}
inline uint32_t contentKey(const unsigned char* data,size_t size){
    uint32_t crc=~uint32_t(0);
    const auto add=[&](unsigned char byte){crc^=byte;for(unsigned b=0;b<8;++b)crc=(crc>>1)^(0xedb88320u&uint32_t(-int32_t(crc&1)));};
    constexpr char tag[]="BunkerVR.c214.hull.v1";
    for(const auto c:tag)add(static_cast<unsigned char>(c));
    for(size_t i=0;i<size;++i)add((i>=4&&i<8)||(i>=16&&i<20)?0:data[i]);
    return ~crc;
}
struct Reader {
    const unsigned char* data;size_t size,cursor=0;bool failed=false;
    bool copy(void* destination,int count){
        if(failed||!destination||count<=0||cursor>size||size_t(count)>size-cursor){failed=true;return false;}
        std::memcpy(destination,data+cursor,size_t(count));cursor+=size_t(count);return true;
    }
};
// Newton writes the reserialized stream synchronously, in arbitrary chunks.
struct VerificationWriter {
    const unsigned char* expected;
    size_t size,cursor=0;
    bool failed=false;
    void compare(const void* source,int count){
        if(failed)return;
        if(!source||count<=0||size_t(count)>size-cursor||
           std::memcmp(expected+cursor,source,size_t(count))!=0){failed=true;return;}
        cursor+=size_t(count);
    }
    bool complete()const{return !failed&&cursor==size;}
};
}
