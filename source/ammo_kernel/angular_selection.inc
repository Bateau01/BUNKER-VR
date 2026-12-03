// SPDX-License-Identifier: GPL-3.0-or-later
// Private exact-c214 candidate, never loaded by the production runtime.
namespace {
using AngularPredict=void (*)(void*,float,float*,float*);
AngularPredict angularPredictOriginal=nullptr;
using AngularRead=void (*)(const void*,float*);
using AngularGet=void* (*)(const void*);
using AngularCCD=int (*)(const void*);
using AngularMass=void (*)(const void*,float*,float*,float*,float*);
using AngularLock=void (*)(const void*);
AngularRead angularCOM=nullptr;
AngularGet angularWorld=nullptr,angularShape=nullptr;
AngularCCD angularCCD=nullptr;
AngularMass angularMass=nullptr;
AngularLock angularLock=nullptr,angularUnlock=nullptr;
std::atomic<unsigned> angularMode{0},angularInFlight{0};
std::atomic<bool> combinedPointMotion{false};
std::atomic<uint64_t> angularCounts[12]{};
template<class T>T angularField(const void* pointer,unsigned offset){
    T value{};std::memcpy(&value,static_cast<const unsigned char*>(pointer)+offset,sizeof(value));return value;
}
bool angularOwned(void* body){
    return precisionBody&&body==precisionBody&&scopeWorld&&scopePlatform==1&&ownedBoundsValid&&
        angularWorld(body)==scopeWorld&&angularCCD(body)==1;
}
bool angularBound(void* body,const float* v,const float* w,double& linear,double& rotational){
    float centre[4]{};angularCOM(body,centre);double v2=0,w2=0,r2=0;
    for(unsigned i=0;i<3;++i){
        if(!std::isfinite(centre[i])||!std::isfinite(v[i])||!std::isfinite(w[i]))return false;
        v2+=double(v[i])*v[i];w2+=double(w[i])*w[i];
        const double extent=std::max(std::abs(ownedBounds[0][i]-centre[i]),std::abs(ownedBounds[1][i]-centre[i]));
        if(!std::isfinite(extent)||extent>.16)return false;r2+=extent*extent;
    }
    linear=std::sqrt(v2);rotational=std::sqrt(r2*w2);
    return std::isfinite(linear)&&std::isfinite(rotational);
}
void angularPredict(void* body,float delta,float* linear,float* omega){
    ownedRegistry::Scope currentOwner(ownedRegistry::Kind::Body,body);
    const auto caller=reinterpret_cast<uintptr_t>(__builtin_return_address(0));
    angularPredictOriginal(body,delta,linear,omega);
    if(!(angularMode.load(std::memory_order_acquire)&2)){
        ownedClock::capture(body,linear,caller);return;
    }
    angularInFlight.fetch_add(1,std::memory_order_acq_rel);
    const auto module=reinterpret_cast<uintptr_t>(GetModuleHandleW(L"Newton.dll"));
    // Only these two native island-worker callers immediately consume Dot(v,v).
    // All other callers receive the original predicted physical velocities.
    if((caller==module+0x23168||caller==module+0x23598)&&angularOwned(body)){
        ++angularCounts[6];double speed=0,rotation=0;
        if(!linear||!omega||!std::isfinite(delta)||delta<=0||delta>.016666668f||
           !angularBound(body,linear,omega,speed,rotation))++angularCounts[8];
        else if(rotation>0){
            const double bound=speed+rotation;
            if(bound>0&&bound<10000){
                // Caller-local scalar motion bound, not a body velocity write.
                const float metric[4]{static_cast<float>(bound),0,0,0};
                std::memcpy(linear,metric,sizeof(metric));++angularCounts[7];
            }else ++angularCounts[8];
        }
    }
    angularInFlight.fetch_sub(1,std::memory_order_acq_rel);
    ownedClock::capture(body,linear,caller);
}
void completeAngularPair(void* world,void* proxy,unsigned count,float delta){
    if(!(angularMode.load(std::memory_order_acquire)&1))return;
    ++angularCounts[0];
    if(!observedPairAdmitted||world!=scopeWorld||!proxy||!angularOwned(precisionBody)){
        ++angularCounts[1];return;
    }
    if(!count||count>128||!angularField<int>(proxy,0xa8)||
       !std::isfinite(delta)||delta<=0||delta>.016666668f){++angularCounts[2];return;}
    auto* other=angularField<void*>(proxy,angularField<void*>(proxy,0)==precisionBody?8:0);float mass=0,x=0,y=0,z=0;
    if(!other||angularWorld(other)!=world){++angularCounts[3];return;}
    angularMass(other,&mass,&x,&y,&z);
    // No mixed-dynamic island broadening in this private candidate.
    if(mass!=0){++angularCounts[3];return;}
    alignas(16) float v[4]{},w[4]{};angularPredictOriginal(precisionBody,delta,v,w);
    double linear=0,rotational=0;
    if(!angularBound(precisionBody,v,w,linear,rotational)){++angularCounts[4];return;}
    const auto shape=angularShape(precisionBody);
    const float minimum=shape?angularField<float>(shape,0x74):0;
    // Verified source-radius metric repair must already be active. Padded
    // unmodified compound radii are rejected, not silently reinterpreted.
    if(!std::isfinite(minimum)||minimum<=0||minimum>.02f||rotational<=0||(rotational+(combinedPointMotion.load(std::memory_order_acquire)?linear:0))*delta<=.25*minimum){
        ++angularCounts[4];return;
    }
    angularLock(world);
    auto flags=angularField<uint32_t>(precisionBody,0x1ec);
    if(!(flags&0x100)){
        flags|=0x100;std::memcpy(static_cast<unsigned char*>(precisionBody)+0x1ec,&flags,sizeof(flags));
        ++angularCounts[5];
    }else ++angularCounts[9];
    angularUnlock(world);
}
bool installAngularSelection(unsigned char* module){
    const unsigned char expected[]{0x48,0x81,0xec,0x88,0,0,0,0x0f,0x29,0x74,0x24,0x70};
    if(std::memcmp(module+0x60340,expected,sizeof(expected)))return false;
    const auto handle=reinterpret_cast<HMODULE>(module);
    angularCOM=symbol<AngularRead>(handle,"NewtonBodyGetCentreOfMass");
    angularWorld=symbol<AngularGet>(handle,"NewtonBodyGetWorld");
    angularShape=symbol<AngularGet>(handle,"NewtonBodyGetCollision");
    angularCCD=symbol<AngularCCD>(handle,"NewtonBodyGetContinuousCollisionMode");
    angularMass=symbol<AngularMass>(handle,"NewtonBodyGetMassMatrix");
    angularLock=symbol<AngularLock>(handle,"NewtonWorldCriticalSectionLock");
    angularUnlock=symbol<AngularLock>(handle,"NewtonWorldCriticalSectionUnlock");
    if(!angularCOM||!angularWorld||!angularShape||!angularCCD||!angularMass||!angularLock||!angularUnlock)return false;
    if(MH_CreateHook(module+0x60340,reinterpret_cast<void*>(angularPredict),reinterpret_cast<void**>(&angularPredictOriginal))!=MH_OK||
       MH_EnableHook(module+0x60340)!=MH_OK)return false;
    angularPairCompletion=completeAngularPair;return true;
}
}




