// SPDX-License-Identifier: GPL-3.0-or-later
// Explicit private source observer. Nomination contains no usable native pointer;
// every update revalidates membership and full identity before binding a raw body.
// Workers read only their own body during its native integration invocation.
namespace privateSourceStep {
using Vector=void (*)(const void*,float*);
Vector matrix=nullptr,velocity=nullptr,omega=nullptr,force=nullptr,torque=nullptr;
bool installed=false,attempted=false;
struct Nomination {uint64_t epoch=0,stamp=0;uintptr_t world=0,wrapper=0;EntityIdentity id{};unsigned profile=0,updates=0;};
Nomination nomination{},scope{};
std::atomic<uintptr_t> selected{0};std::atomic<bool> active{false};
std::atomic<unsigned> count{0},inFlight{0};thread_local unsigned integrationSlot719=UINT_MAX;
constexpr unsigned capacity=128;
struct Values725 {float dt=0,outer=0;unsigned flags=0,branch=0;bool context=false;
    float before[16]{},after[16]{},v0[4]{},v1[4]{},w0[4]{},w1[4]{},f[4]{},t[4]{};};
struct Sample : Values725 {std::atomic<bool> ready{false};};
Sample samples[capacity];
struct Record725 {unsigned index=0;Values725 value;};
struct Batch725 {Nomination owner;size_t first=0,size=0;unsigned nativeCount=0;bool valid=false;double total=0;};
std::vector<Record725> records725;
std::vector<Batch725> batches725;
bool truncated725=false;
void flush725(){
    if(batches725.empty()&&!truncated725)return;
    log("Private source deferred725: teardown=1 updates=%zu records=%zu truncated=%d",batches725.size(),records725.size(),truncated725);
    const auto array=[](std::ostringstream& text,const float* p,unsigned n){for(unsigned i=0;i<n;++i){if(i)text<<',';text<<p[i];}};
    for(const auto& batch:batches725){
        for(size_t k=0;k<batch.size;++k){const auto& record=records725[batch.first+k];const auto& s=record.value;
            std::ostringstream text;text<<std::setprecision(9)<<"update="<<batch.owner.updates<<" index="<<record.index<<" dt="<<s.dt<<" outer="<<s.outer<<" branch="<<s.branch<<" flags="<<s.flags<<" context="<<s.context;
            for(unsigned j=0;j<8;++j){const float* p=j==0?s.before:j==1?s.after:j==2?s.v0:j==3?s.v1:j==4?s.w0:j==5?s.w1:j==6?s.f:s.t;
                const char* names[]{" before="," after="," v0="," v1="," w0="," w1="," force="," torque="};text<<names[j];array(text,p,j<2?16:3);}
            log("Private source native substep: %s",text.str().c_str());
        }
        log("Private source substep summary: update=%u epoch=%llu profile=%u bodyID=%u,%u,%u count=%u valid=%d elapsed=%.9g",batch.owner.updates,
            static_cast<unsigned long long>(batch.owner.epoch),batch.owner.profile,unsigned(batch.owner.id.bucket()),batch.owner.id.words[1],batch.owner.id.words[2],batch.nativeCount,batch.valid,batch.total);
    }
    records725.clear();batches725.clear();truncated725=false;
}
bool requested(){static const bool value=[](){wchar_t option[4]{};
    return GetEnvironmentVariableW(L"BUNKER_VR_SOURCE_STEP_TRACE",option,4)==1&&option[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)==1&&option[0]==L'1';}();return value;}
void observeIntegrate719(void* body,float dt,const void* context,bool before){
    if(before){
        if(!active.load(std::memory_order_acquire)||selected.load(std::memory_order_acquire)!=reinterpret_cast<uintptr_t>(body))return;
        inFlight.fetch_add(1,std::memory_order_acq_rel);
        const auto index=count.fetch_add(1,std::memory_order_relaxed);integrationSlot719=index;
        if(index>=capacity)return;
        auto& s=samples[index];s.dt=dt;s.outer=0;s.branch=0;s.context=context!=nullptr;
        if(context){std::memcpy(&s.outer,static_cast<const unsigned char*>(context)+0x20,4);std::memcpy(&s.branch,static_cast<const unsigned char*>(context)+0x18,4);}
        std::memcpy(&s.flags,static_cast<const unsigned char*>(body)+0x1ec,4);
        matrix(body,s.before);velocity(body,s.v0);omega(body,s.w0);force(body,s.f);torque(body,s.t);
    }else if(selected.load(std::memory_order_acquire)==reinterpret_cast<uintptr_t>(body)&&integrationSlot719!=UINT_MAX){
        const auto index=integrationSlot719;integrationSlot719=UINT_MAX;
        if(index<capacity){auto& s=samples[index];matrix(body,s.after);velocity(body,s.v1);omega(body,s.w1);s.ready.store(true,std::memory_order_release);}
        inFlight.fetch_sub(1,std::memory_order_acq_rel);
    }
}
bool install(){
    if(installed||attempted)return installed;attempted=true;
    auto module=GetModuleHandleW(L"Newton.dll");
    if(!physicsReady||!module||sha256File(modulePath(module))!="c214d87360e0996226478350562af5cb2e9fc36275666c0b852a4670fff9edc9")return false;
    matrix=procedure<Vector>(module,"NewtonBodyGetMatrix");velocity=procedure<Vector>(module,"NewtonBodyGetVelocity");omega=procedure<Vector>(module,"NewtonBodyGetOmega");
    force=procedure<Vector>(module,"NewtonBodyGetForce");torque=procedure<Vector>(module,"NewtonBodyGetTorque");
    if(!matrix||!velocity||!omega||!force||!torque)return false;
    records725.reserve(16384);batches725.reserve(1024);installed=true;
    log("Private source substep observer719: available=1 sharedKernelHook=1 passive=1");return true;
}
}
void nominatePrivateSourceStepTrace(uint64_t epoch,void* world,void* wrapper,unsigned profile){
    using namespace privateSourceStep;
    if(!requested()||!privatePhysicalRoundSourceFrame()||physicsDepth||destructionDepth||!install())return;
    const auto id=copyEntityIdentity(static_cast<unsigned char*>(wrapper)+0x30);
    if(nomination.epoch!=epoch||nomination.id!=id||nomination.world!=reinterpret_cast<uintptr_t>(world))nomination={epoch,0,reinterpret_cast<uintptr_t>(world),reinterpret_cast<uintptr_t>(wrapper),id,profile,0};
    nomination.stamp=GetTickCount64();
}
void beginPrivateSourceStepTrace(void* world,float delta){
    using namespace privateSourceStep;
    if(!installed||active.load(std::memory_order_acquire)||inFlight.load(std::memory_order_acquire)||physicsDepth||destructionDepth||!std::isfinite(delta)||delta<=0)return;
    const auto* state=scriptLifecycle();const auto now=GetTickCount64();
    if(!privatePhysicalRoundSourceFrame()||!state||state->epoch!=nomination.epoch||!nomination.stamp||now<nomination.stamp||now-nomination.stamp>100||
        nomination.world!=reinterpret_cast<uintptr_t>(world)||nomination.updates>=64)return;
    if(!worldContains(world,0x20,nomination.wrapper)){nomination={};return;}
    auto* wrapper=reinterpret_cast<void*>(nomination.wrapper);
    if(copyEntityIdentity(static_cast<unsigned char*>(wrapper)+0x30)!=nomination.id||field<void*>(wrapper,0x128)!=world||field<void*>(wrapper,0x2c0)!=field<void*>(world,0x240)){nomination={};return;}
    auto* raw=field<void*>(wrapper,0x2b8);if(!raw||bodyData(raw)!=wrapper){nomination={};return;}
    scope=nomination;scope.updates=++nomination.updates;count=0;
    for(auto& sample:samples)sample.ready.store(false,std::memory_order_relaxed);
    selected.store(reinterpret_cast<uintptr_t>(raw),std::memory_order_release);active.store(true,std::memory_order_release);
    if(!ammo::kernel::setIntegrationObserver719(observeIntegrate719)){
        active.store(false,std::memory_order_release);selected.store(0,std::memory_order_release);
        log("Private source substep observer719: registration-rejected=1");
    }
}
void endPrivateSourceStepTrace(){
    using namespace privateSourceStep;
    if(!active.exchange(false,std::memory_order_acq_rel))return;
    ammo::kernel::setIntegrationObserver719(nullptr);selected.store(0,std::memory_order_release);
    const auto size=count.load(std::memory_order_acquire);bool valid=size<=capacity&&!inFlight.load(std::memory_order_acquire);double total=0;
    if(batches725.size()>=1024||records725.size()+std::min(size,capacity)>16384){truncated725=true;return;}
    const auto first=records725.size();
    for(unsigned i=0;i<std::min(size,capacity);++i){const auto& s=samples[i];
        if(!s.ready.load(std::memory_order_acquire)){valid=false;continue;}
        valid=valid&&std::isfinite(s.dt)&&s.dt>=0&&std::isfinite(s.outer);total+=s.dt;
        for(unsigned j=0;j<8;++j){const float* p=j==0?s.before:j==1?s.after:j==2?s.v0:j==3?s.v1:j==4?s.w0:j==5?s.w1:j==6?s.f:s.t;const unsigned n=j<2?16:3;
            for(unsigned k=0;k<n;++k)valid=valid&&std::isfinite(p[k]);}
        records725.push_back({i,static_cast<const Values725&>(s)});
    }
    batches725.push_back({scope,first,records725.size()-first,size,valid,total});
}
void retirePrivateSourceStepTrace(void* world,void* body){
    using namespace privateSourceStep;
    // Only copied scalars/matrices are formatted here, never retired bodies.
    // A round may retire well before its world, so flush independently of the
    // current nomination. This keeps logging out of the interaction history.
    if(!body)flush725();
    if(nomination.world!=reinterpret_cast<uintptr_t>(world)||(body&&nomination.wrapper!=reinterpret_cast<uintptr_t>(body)))return;
    active.store(false,std::memory_order_release);selected.store(0,std::memory_order_release);nomination={};
}
