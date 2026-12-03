// SPDX-License-Identifier: GPL-3.0-or-later
// Altered source: signed predictive normal acceleration for owned Bunker ammo.
/* Copyright (c) <2003-2011> <Julio Jerez, Newton Game Dynamics>
 * 
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 * 
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 * 
 * 1. The origin of this software must not be misrepresented; you must not
 * claim that you wrote the original software. If you use this software
 * in a product, an acknowledgment in the product documentation would be
 * appreciated but is not required.
 * 
 * 2. Altered source versions must be plainly marked as such, and must not be
 * misrepresented as being the original software.
 * 
 * 3. This notice may not be removed or altered from any source distribution.
 */
#pragma once
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace bvr {
// Exact Newton2.36 AMD64 float4 ABI; caller must verify the supported DLL hash.
// Normal Jacobians are world-space; depths are metres, velocities m/s,
// acceleration m/s^2. Derivative and RK acceleration have different timesteps.
struct NativeAmmoAcceleration {
    int count;float dt,invdt,firstPass;
    float *penetration,*acceleration,*jacobians,*restitution;
    int *motor,*normalIndex;
    float *external,*stiffness;
};
static_assert(sizeof(NativeAmmoAcceleration)==0x50);
static_assert(offsetof(NativeAmmoAcceleration,penetration)==0x10);
static_assert(offsetof(NativeAmmoAcceleration,stiffness)==0x48);

// An engine-owned pair admission must be supplied for EACH current live call.
// This class does not infer ownership from a shape size or cached joint key.
// Owner calls beginUpdate immediately before synchronousNewtonUpdate, and
// retire before world destruction. Stored joint identities are lookup keys
// only; no cached pointer is dereferenced to establish validity.
class NativeAmmoConstraints {
public:
    using Derivative=unsigned (*)(void*,void*);
    using Accelerate=void (*)(void*,void*);
    using Body=void* (*)(const void*);
    using Motion=void (*)(const void*,float*);
    bool configure(Derivative derivative,Accelerate scalar,Accelerate simd,Body first,Body second,Motion velocity,Motion omega){
        if(active.load()||!derivative||!scalar||!simd||!first||!second||!velocity||!omega)return false;
        originalDerivative=derivative;originalAcceleration[0]=scalar;originalAcceleration[1]=simd;
        body[0]=first;body[1]=second;getVelocity=velocity;getOmega=omega;return true;
    }
    bool beginUpdate(){
        if(active.load(std::memory_order_acquire)){++counts[8];return false;}
        AcquireSRWLockExclusive(&lock);
        used=0;const auto next=generation.load(std::memory_order_relaxed)+1;
        generation.store(next?next:1,std::memory_order_release);
        ReleaseSRWLockExclusive(&lock);return true;
    }
    bool retire(){
        if(active.load(std::memory_order_acquire)){++counts[8];return false;}
        AcquireSRWLockExclusive(&lock);used=0;generation.store(0,std::memory_order_release);ReleaseSRWLockExclusive(&lock);return true;
    }
    void resetCounts(){for(auto& count:counts)count.store(0,std::memory_order_relaxed);}
    uint64_t count(unsigned index)const{return index<12?counts[index].load(std::memory_order_relaxed):0;}
    unsigned derivative(void* joint,void* descriptor,bool admitted){
        Active scope(active);++counts[0];
        const auto rows=originalDerivative(joint,descriptor);
        if(!admitted){++counts[9];return rows;}++counts[1];
        const auto gen=generation.load(std::memory_order_acquire);
        const double dt=read<float>(descriptor,0x150c),invdt=read<float>(descriptor,0x1510);
        if(!gen||rows>48||!interval(dt,invdt)){++counts[8];return rows;}
        Prediction prediction{};prediction.joint=reinterpret_cast<uintptr_t>(joint);prediction.generation=gen;prediction.rows=rows;
        for(unsigned row=0;row<rows;++row){
            if(read<int>(descriptor,0xc08+row*24)!=-2||read<int>(descriptor,0x1440+row*4))continue;
            const double depth=read<float>(descriptor,0x12c0+row*4),stiffness=read<float>(descriptor,0x1380+row*4);
            if(!validDepth(depth)||!std::isfinite(stiffness)){++counts[8];return rows;}
            if(depth<0){prediction.negative|=uint64_t(1)<<row;prediction.target[row]=depth*invdt;}
        }
        AcquireSRWLockExclusive(&lock);
        unsigned index=0;while(index<used&&predictions[index].joint!=prediction.joint)++index;
        const bool stored=index<128;
        if(stored){predictions[index]=prediction;if(index==used)++used;}
        ReleaseSRWLockExclusive(&lock);
        if(!stored){++counts[8];++counts[10];return rows;}++counts[2];
        for(unsigned row=0;row<rows;++row){
            if(read<int>(descriptor,0xc08+row*24)!=-2||read<int>(descriptor,0x1440+row*4))continue;
            ++counts[3];
            if(!(prediction.negative&(uint64_t(1)<<row)))continue;
            const double depth=read<float>(descriptor,0x12c0+row*4),stiffness=read<float>(descriptor,0x1380+row*4);
            const double original=read<float>(descriptor,0x1080+row*4);
            const double acceleration=original+(depth*invdt-depth*stiffness)*invdt;
            if(!std::isfinite(acceleration)){++counts[8];continue;}
            write<float>(descriptor,0x1080+row*4,float(acceleration));++counts[4];
        }
        return rows;
    }
    void accelerate(unsigned slot,void* joint,void* address,bool admitted){
        Active scope(active);++counts[5];
        if(!admitted){originalAcceleration[slot](joint,address);++counts[9];return;}
        auto& params=*static_cast<NativeAmmoAcceleration*>(address);
        if(params.count<0||params.count>48||!interval(params.dt,params.invdt)){
            originalAcceleration[slot](joint,address);++counts[8];return;
        }
        double before[48]{};for(int row=0;row<params.count;++row)before[row]=params.penetration[row];
        originalAcceleration[slot](joint,address);++counts[6];
        Prediction prediction{};bool found=false;
        AcquireSRWLockShared(&lock);
        for(unsigned i=0;i<used;++i)if(predictions[i].joint==reinterpret_cast<uintptr_t>(joint)){
            prediction=predictions[i];found=true;break;
        }
        ReleaseSRWLockShared(&lock);
        if(!found||!prediction.generation||prediction.generation!=generation.load(std::memory_order_acquire)||prediction.rows!=unsigned(params.count)){
            ++counts[8];++counts[11];return;
        }
        float vectors[4][4]{};
        getVelocity(body[0](joint),vectors[0]);getOmega(body[0](joint),vectors[1]);
        getVelocity(body[1](joint),vectors[2]);getOmega(body[1](joint),vectors[3]);
        for(int row=0;row<params.count;++row){
            if(params.motor[row]||params.normalIndex[row]>=0)continue;
            double relative=0;
            for(unsigned part=0;part<4;++part)for(unsigned axis=0;axis<3;++axis)
                relative+=double(params.jacobians[row*16+part*4+axis])*vectors[part][axis];
            double depth=before[row],target=0;
            if(!validDepth(depth)||!std::isfinite(relative)){++counts[8];continue;}
            if(depth<0){
                if(!(prediction.negative&(uint64_t(1)<<row))){++counts[8];continue;}
                target=prediction.target[row];++counts[7];
            }else{
                depth=std::max(0.,depth-std::max(0.,relative)*params.dt);
                target=depth*params.stiffness[row];
            }
            const double restitution=1.+(relative<0?params.restitution[row]:0.);
            const double acceleration=params.external[row]-std::min(4.,relative*restitution-target)*params.invdt;
            if(!std::isfinite(acceleration)){++counts[8];continue;}
            params.penetration[row]=float(depth);params.acceleration[row]=float(acceleration);++counts[3];
        }
    }
private:
    struct Prediction{uintptr_t joint=0;uint64_t generation=0,negative=0;unsigned rows=0;double target[48]{};};
    struct Active{std::atomic<unsigned>& value;explicit Active(std::atomic<unsigned>& v):value(v){++value;}~Active(){--value;}};
    template<class T>static T read(const void* data,unsigned offset){T value;std::memcpy(&value,static_cast<const char*>(data)+offset,sizeof(value));return value;}
    template<class T>static void write(void* data,unsigned offset,T value){std::memcpy(static_cast<char*>(data)+offset,&value,sizeof(value));}
    static bool validDepth(double d){return std::isfinite(d)&&d>=-.126&&d<=.126;}
    static bool interval(double dt,double invdt){return std::isfinite(dt)&&std::isfinite(invdt)&&dt>0&&dt<.1&&std::fabs(dt*invdt-1)<1e-5;}
    Derivative originalDerivative=nullptr;Accelerate originalAcceleration[2]{};Body body[2]{};Motion getVelocity=nullptr,getOmega=nullptr;
    SRWLOCK lock=SRWLOCK_INIT;Prediction predictions[128]{};unsigned used=0;
    std::atomic<uint64_t> generation{0},counts[12]{};std::atomic<unsigned> active{0};
};
}
