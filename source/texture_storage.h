// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// SOMA VR CPU4/CPU5/CPU8/CPU51 port (cpu_texture_storage_trial.inc), adapted to
// Bunker (exe sha256 0ff4a67d...). Pure decision/apply logic: no hooks here, so
// tests/test_texture_storage.cpp can drive it with a real GL context.
//
// Native path (Bunker Ghidra, 2026-11-11):
//   TextureManager update FUN_1403c29d0(manager, dt) "Upload to GPU" stage
//   -> cSDLTexture::CreateFromBitmap vtable+0x58 FUN_1406266c0
//      / CreateFromBitmapVector +0x60 FUN_140626180
//   -> FUN_140626700(texture, bitmap, index)
//   -> FUN_140626a50(texture, glName, levels[], count, dims, format, face, keepMips, 1):
//        glBindTexture(target, glName); one FUN_140625dc0 per mip level;
//        FUN_140626fd0 (mipmap generation) only when keepMips && count < 2.
//   -> FUN_140625dc0: compressed 2D level -> __glewCompressedTexImage2D via the
//      exe import slot 0x7fd428 (its only reader: 0x140625f00).
//   Unload vtable+0x50 FUN_140626dc0 deletes the GL names, so a streamed
//   re-create gets new names. FUN_140627d40 afterwards sets MAX_LEVEL to
//   count-1 (or 0 without mips).
// One compressed 2D bitmap's level calls are collected and, when they form an
// exact full chain (or one level with no mips) of a fresh texture, replaced by
// glTexStorage2D + glCompressedTexSubImage2D with the same bytes. Anything
// else replays the original calls in order. Pointers live only for the call.
#include <cstdint>
namespace bvr::textureStorage {
using Compressed=void(__stdcall*)(uint32_t,int32_t,uint32_t,int32_t,int32_t,int32_t,int32_t,const void*);
using CompressedSub=void(__stdcall*)(uint32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint32_t,int32_t,const void*);
using Storage=void(__stdcall*)(uint32_t,int32_t,uint32_t,int32_t,int32_t);
using GetInteger=void(__stdcall*)(uint32_t,int32_t*);
using LevelParameter=void(__stdcall*)(uint32_t,int32_t,uint32_t,int32_t*);
using BindTexture=void(__stdcall*)(uint32_t,uint32_t);
using BindBuffer=void(__stdcall*)(uint32_t,uint32_t);
constexpr uint32_t texture2D=0x0de1,bindingTexture2D=0x8069,unpackBinding=0x88ef,unpackBuffer=0x88ec,textureWidth=0x1000;

struct Upload {uint32_t target=0,format=0;int32_t level=0,w=0,h=0,border=0,bytes=0;const void* data=nullptr;};
// Bytes per 4x4 block, 0 when not a supported block format. LATC (0x8c70-73)
// only when the driver reported it (SOMA CPU5 query).
inline uint32_t blockBytes(uint32_t f,bool latc){
    switch(f){
    case 0x83f0:case 0x83f1:case 0x8c4c:case 0x8c4d: // DXT1 / sRGB DXT1
    case 0x8dbb:case 0x8dbc:                          // RGTC1
        return 8;
    case 0x83f2:case 0x83f3:case 0x8c4e:case 0x8c4f: // DXT3/5 / sRGB
    case 0x8dbd:case 0x8dbe:                          // RGTC2
    case 0x8e8c:case 0x8e8d:case 0x8e8e:case 0x8e8f: // BPTC
        return 16;
    case 0x8c70:case 0x8c71:return latc?8:0;          // LATC1
    case 0x8c72:case 0x8c73:return latc?16:0;         // LATC2
    default:return 0;
    }
}
enum class Reason:unsigned {Accepted,Empty,Rejected,Format,Chain,Count,Allocated,Binding,Context,Count_};
inline const char* reasonName(Reason r){
    static const char* n[]{"accepted","empty","rejected-call","format","chain","levels","allocated","binding","context"};
    return unsigned(r)<unsigned(Reason::Count_)?n[unsigned(r)]:"?";
}
// The chain must be levels 0..n-1 of one format with exact halving and exact
// block byte sizes, and either one level (no mips: native MAX_LEVEL 0), the full
// chain down to 1x1, or exactly the level count the native code recorded for
// MAX_LEVEL (texture+0xd0; FUN_140626a50 stops compressed chains at 4x4 and
// stores the uploaded count). In each case the native mutable texture and the
// immutable n-level texture have the same complete level range.
inline Reason validate(const Upload* q,unsigned n,bool latc,bool singleLevelExpected,unsigned nativeLevels=0){
    if(!n)return Reason::Empty;
    const uint32_t block=blockBytes(q[0].format,latc);
    if(!block)return Reason::Format;
    if(q[0].w<1||q[0].h<1||q[0].w>16384||q[0].h>16384)return Reason::Chain;
    unsigned full=1;for(int32_t d=q[0].w>q[0].h?q[0].w:q[0].h;d>1;d>>=1)++full;
    if(singleLevelExpected?n!=1:(n!=full&&n!=nativeLevels))return Reason::Count;
    for(unsigned i=0;i<n;++i){
        int32_t w=q[0].w>>i,h=q[0].h>>i;if(w<1)w=1;if(h<1)h=1;
        const uint64_t bytes=uint64_t((w+3)/4)*uint64_t((h+3)/4)*block;
        if(q[i].target!=texture2D||q[i].level!=int32_t(i)||q[i].format!=q[0].format||q[i].w!=w||q[i].h!=h||
           q[i].border||!q[i].data||q[i].bytes<=0||uint64_t(q[i].bytes)!=bytes)return Reason::Chain;
    }
    return Reason::Accepted;
}
struct Api {Compressed original=nullptr;CompressedSub sub=nullptr;Storage storage=nullptr;GetInteger getInteger=nullptr;
    LevelParameter level=nullptr;BindTexture bind=nullptr;BindBuffer bindBuffer=nullptr;};
// Replays the collected calls exactly (texture re-bound, unpack buffer cleared
// only for the replay and restored).
inline void replay(const Api& gl,uint32_t texture,const Upload* q,unsigned n){
    int32_t prior=0,unpack=0;gl.getInteger(bindingTexture2D,&prior);gl.getInteger(unpackBinding,&unpack);
    if(unpack)gl.bindBuffer(unpackBuffer,0);
    gl.bind(texture2D,texture);
    for(unsigned i=0;i<n;++i)gl.original(q[i].target,q[i].level,q[i].format,q[i].w,q[i].h,q[i].border,q[i].bytes,q[i].data);
    gl.bind(texture2D,uint32_t(prior));
    if(unpack)gl.bindBuffer(unpackBuffer,uint32_t(unpack));
}
// Applies the immutable allocation when the bound texture is the collected,
// never-specified one; otherwise replays. Returns the decision.
inline Reason apply(const Api& gl,uint32_t texture,const Upload* q,unsigned n,bool latc,bool singleLevel,unsigned nativeLevels=0){
    Reason r=validate(q,n,latc,singleLevel,nativeLevels);
    int32_t bound=0,unpack=0,oldWidth=0;
    if(r==Reason::Accepted){gl.getInteger(bindingTexture2D,&bound);gl.getInteger(unpackBinding,&unpack);
        if(uint32_t(bound)!=texture||unpack)r=Reason::Binding;}
    if(r==Reason::Accepted){gl.level(texture2D,0,textureWidth,&oldWidth);if(oldWidth)r=Reason::Allocated;}
    if(r!=Reason::Accepted){if(n)replay(gl,texture,q,n);return r;}
    gl.storage(texture2D,int32_t(n),q[0].format,q[0].w,q[0].h);
    for(unsigned i=0;i<n;++i)gl.sub(texture2D,q[i].level,0,0,q[i].w,q[i].h,q[i].format,q[i].bytes,q[i].data);
    return r;
}
}
