// SPDX-License-Identifier: GPL-3.0-or-later
// PRIVATE exact-c214 current-island prediction receipts and causal divide.
// Include after registry/contact definitions, before the angular hook wrapper.
extern "C" {void* OwnedClockOriginalDivide=nullptr;void* OwnedClockContinueDivide=nullptr;
extern const float OwnedClockOneEighth=.125f;void* OwnedRequestedCountContinue=nullptr;}
namespace ownedClock {
using Get=void* (*)(const void*);using CCD=int (*)(const void*);
using Dot=float (*)(const float*,const float*);using Island=void (*)(void*);
using Integrate=void (*)(void*,float);
Get getShape=nullptr;CCD getCCD=nullptr;Dot dot=nullptr;
Island originalIsland=nullptr;Integrate originalIntegrate=nullptr;
std::atomic<bvr::ammo::kernel::IntegrationObserver719> integrationObserver719{nullptr};
uintptr_t base=0;
std::atomic<unsigned> mode{0},activeIslands{0},activeIntegrations{0};
std::atomic<uint64_t> counts[24]{},nextCorrection{1};
std::atomic<bool> capturing{false};
constexpr unsigned decisionCapacity=256,integrationCapacity=8192;
struct Decision {
    std::atomic<bool> ready{false};uint64_t correction{},update{};
    uintptr_t members[63]{};float squares[63]{};unsigned count{},winner{};float duration{},square{},radius{},factor{},originalRadius{};
    int nativeCount{},originalCount{};unsigned reason{},selectedMode{};
    unsigned islandFlags{};bool winnerCCD{},winnerMarker{};
};
struct Integration {
    std::atomic<bool> ready{false};uintptr_t body{};uint64_t update{},correction{};
    float delta{},duration{};uint32_t flags{};
};
Decision decisions[decisionCapacity];Integration integrations[integrationCapacity];
std::atomic<unsigned> decisionUsed{0},integrationUsed{0},overflow{0};
struct Frame {
    ownedRegistry::Registry::Read read;
    uint64_t update{},budget=1,correction{};void* context{};
    bvr::ammo::BudgetPrediction predictions[63]{};unsigned used=0;
    uintptr_t accepted[63]{};unsigned acceptedCount=0;
    explicit Frame(void* p):read(ownedRegistry::registry,ownedRegistry::token.load(std::memory_order_acquire)),
        update(ownedRegistry::token.load(std::memory_order_acquire)),context(p){}
};
thread_local Frame* current=nullptr;
template<class T>T value(const void* p,unsigned offset){T x{};std::memcpy(&x,static_cast<const char*>(p)+offset,sizeof(x));return x;}
struct FP {unsigned before=_mm_getcsr();~FP(){_mm_setcsr(before);}};
void capture(void* body,const float* linear,uintptr_t caller){
    auto* frame=current;
    if(caller!=base+0x23168||!frame||!frame->read||!body||!linear||
        (!mode.load(std::memory_order_acquire)&&!capturing.load(std::memory_order_acquire)))return;
    FP fp;
    if(frame->used>=63){++counts[1];return;}
    auto& p=frame->predictions[frame->used++];p={};
    p.body=reinterpret_cast<uintptr_t>(body);p.update=frame->update;
    p.context=reinterpret_cast<uintptr_t>(frame->context);p.budget=frame->budget;
    p.square=dot(linear,linear);
    auto* root=getShape(body);p.root=reinterpret_cast<uintptr_t>(root);
    const auto* lease=frame->read.body(p.body,p.root);
    if(lease){
        p.metric=lease->metric;p.enrolledRoot=lease->root;p.eligible=true;
        p.ccd=getCCD(body)==1;p.angularAdmitted=(value<uint32_t>(body,0x1ec)&0x100)!=0;
        // Only already-owned c214 compound-derived metric access. Do not call
        // foreign shape virtual getters as extra work on a native worker.
        const auto* table=value<const unsigned char*>(root,0);
        if(value<uintptr_t>(table,0x60)!=base+0x7fbe0||value<float>(root,0x74)!=p.metric.corrected)p.eligible=false;
    }
    ++counts[0];
}
void island(void* context){
    if(!ownedRegistry::token.load(std::memory_order_acquire)||
        (!mode.load(std::memory_order_acquire)&&!capturing.load(std::memory_order_acquire))){originalIsland(context);return;}
    ++activeIslands;Frame frame(context);auto* previous=current;current=&frame;
    originalIsland(context);current=previous;--activeIslands;
}
bool divide(void* context,void* island,int nativeCount,float square,float radius,float factor){
    auto* frame=current;
    if(!frame||!frame->read||frame->context!=context||!context||!island)return false;
    FP fp;const auto selected=mode.load(std::memory_order_acquire);
    ++counts[2];frame->correction=0;frame->acceptedCount=0;
    const auto used=frame->used;frame->used=0;const auto budget=frame->budget++;
    const int count=value<int>(island,0),start=value<int>(island,4);
    const auto* dynamics=value<const void*>(context,0x38);
    const auto* bodies=dynamics?value<const uintptr_t*>(dynamics,0x28):nullptr;
    if(!island||!bodies||count<2||count>64||start<0||start>1000000||value<int>(context,0x18)!=1){++counts[3];return false;}
    bvr::ammo::BudgetInput input{frame->update,reinterpret_cast<uintptr_t>(context),budget,bodies+start+1,
        unsigned(count-1),value<float>(context,0x20),square,radius,factor,nativeCount};
    input.continuous=(value<uint32_t>(island,0x10)&2)!=0;
    const auto proof=bvr::ammo::proveBudget(input,frame->predictions,used);
    ++counts[4+unsigned(proof.reason)];
    // Reacquire the current immutable lease rather than treating the earlier
    // receipt's raw address as a lifetime validator.
    bool accepted=proof.correct();
    if(accepted){
        const auto& p=frame->predictions[proof.winner];
        const auto* lease=frame->read.body(p.body,p.root);
        accepted=lease&&lease->metric.factory==p.metric.factory&&lease->metric.clone==p.metric.clone&&
            lease->metric.original==p.metric.original&&lease->metric.corrected==p.metric.corrected;
        if(!accepted)++counts[18];
    }
    if(accepted&&selected==2){
        frame->correction=nextCorrection.fetch_add(1,std::memory_order_relaxed);
        frame->acceptedCount=input.count;
        for(unsigned i=0;i<input.count;++i)frame->accepted[i]=input.members[i];
        ++counts[19];
        if(!frame->predictions[proof.winner].angularAdmitted)++counts[20];
    }
    if(capturing.load(std::memory_order_acquire)){
        const auto index=decisionUsed.fetch_add(1,std::memory_order_relaxed);
        if(index>=decisionCapacity)++overflow;
        else{auto& d=decisions[index];d.correction=frame->correction;d.update=frame->update;
            d.count=input.count;d.winner=proof.winner;d.duration=input.duration;d.square=square;d.radius=radius;d.factor=factor;
            d.originalRadius=proof.winner<used?frame->predictions[proof.winner].metric.original:0;
            d.nativeCount=nativeCount;d.originalCount=proof.originalCount;d.reason=unsigned(proof.reason);d.selectedMode=selected;
            d.islandFlags=value<uint32_t>(island,0x10);
            d.winnerCCD=proof.winner<used&&frame->predictions[proof.winner].ccd;
            d.winnerMarker=proof.winner<used&&frame->predictions[proof.winner].angularAdmitted;
            for(unsigned i=0;i<input.count;++i){d.members[i]=input.members[i];d.squares[i]=i<used?frame->predictions[i].square:NAN;}
            d.ready.store(true,std::memory_order_release);}
    }
    return accepted&&selected==2;
}
void integrate(void* body,float delta){
    auto* frame=current;
    const auto observer719=integrationObserver719.load(std::memory_order_acquire);
    const void* context719=frame?frame->context:nullptr;
    if(observer719)observer719(body,delta,context719,true);
    struct After719 {
        bvr::ammo::kernel::IntegrationObserver719 observer;void* body;float delta;const void* context;
        ~After719(){if(observer)observer(body,delta,context,false);}
    } after719{observer719,body,delta,context719};
    if(!capturing.load(std::memory_order_acquire)||!frame||!frame->read){originalIntegrate(body,delta);return;}
    ++activeIntegrations;
    unsigned index=integrationUsed.fetch_add(1,std::memory_order_relaxed);
    if(index<integrationCapacity){
        auto& r=integrations[index];r.body=reinterpret_cast<uintptr_t>(body);r.update=frame->update;
        r.delta=delta;r.duration=value<float>(frame->context,0x20);r.flags=value<uint32_t>(body,0x1ec);r.correction=0;
        for(unsigned i=0;i<frame->acceptedCount;++i)if(frame->accepted[i]==r.body)r.correction=frame->correction;
    }else ++overflow;
    originalIntegrate(body,delta);
    if(index<integrationCapacity)integrations[index].ready.store(true,std::memory_order_release);
    --activeIntegrations;
}
}
namespace requestedSteps {
std::atomic<unsigned> mode{0};std::atomic<uint64_t> counts[8]{};
}
extern "C" unsigned ShouldCorrectOwnedClock(void* context,void* island,int count,float square,float radius,float factor){
    if(!ownedClock::divide(context,island,count,square,radius,factor))return 0;
    const auto selected=requestedSteps::mode.load(std::memory_order_acquire);
    if(!selected)return 1;
    ++requestedSteps::counts[0];
    auto maximum=requestedSteps::counts[4].load();
    while(maximum<unsigned(count)&&!requestedSteps::counts[4].compare_exchange_weak(maximum,unsigned(count))){}
    if(count<9||count>64){++requestedSteps::counts[3];return 1;}
    if(selected==1){++requestedSteps::counts[1];return 1;}
    ++requestedSteps::counts[2];return 2;
}
__attribute__((naked,noinline)) void ownedClockDivideHook(){
    __asm__ volatile(
        "pushfq\n\tpushq %rax\n\tpushq %rcx\n\tpushq %rdx\n\t"
        "pushq %r8\n\tpushq %r9\n\tpushq %r10\n\tpushq %r11\n\tsubq $176,%rsp\n\t"
        "movdqu %xmm0,48(%rsp)\n\tmovdqu %xmm1,64(%rsp)\n\tmovdqu %xmm2,80(%rsp)\n\t"
        "movdqu %xmm3,96(%rsp)\n\tmovdqu %xmm4,112(%rsp)\n\tmovdqu %xmm5,128(%rsp)\n\t"
        "stmxcsr 144(%rsp)\n\tmovss %xmm7,32(%rsp)\n\tmovss %xmm11,40(%rsp)\n\tmovaps %xmm6,%xmm3\n\t"
        "movl %ecx,%r8d\n\tmovq %rbx,%rcx\n\tmovq %r12,%rdx\n\tcallq ShouldCorrectOwnedClock\n\t"
        "testb %al,%al\n\tjz 1f\n\tcmpb $2,%al\n\tje 2f\n\tldmxcsr 144(%rsp)\n\tmulss OwnedClockOneEighth(%rip),%xmm8\n\t"
        "movdqu 48(%rsp),%xmm0\n\tmovdqu 64(%rsp),%xmm1\n\tmovdqu 80(%rsp),%xmm2\n\t"
        "movdqu 96(%rsp),%xmm3\n\tmovdqu 112(%rsp),%xmm4\n\tmovdqu 128(%rsp),%xmm5\n\t"
        "addq $176,%rsp\n\tpopq %r11\n\tpopq %r10\n\tpopq %r9\n\tpopq %r8\n\t"
        "popq %rdx\n\tpopq %rcx\n\tpopq %rax\n\tpopfq\n\tjmpq *OwnedClockContinueDivide(%rip)\n\t"
        "2:\n\tldmxcsr 144(%rsp)\n\tmovdqu 48(%rsp),%xmm0\n\tdivss %xmm0,%xmm8\n\tmovdqu 64(%rsp),%xmm1\n\tmovdqu 80(%rsp),%xmm2\n\t"
        "movdqu 96(%rsp),%xmm3\n\tmovdqu 112(%rsp),%xmm4\n\tmovdqu 128(%rsp),%xmm5\n\t"
        "addq $176,%rsp\n\tpopq %r11\n\tpopq %r10\n\tpopq %r9\n\tpopq %r8\n\t"
        "popq %rdx\n\tpopq %rcx\n\tpopq %rax\n\tpopfq\n\tjmpq *OwnedRequestedCountContinue(%rip)\n\t"
        "1:\n\tldmxcsr 144(%rsp)\n\tmovdqu 48(%rsp),%xmm0\n\tmovdqu 64(%rsp),%xmm1\n\tmovdqu 80(%rsp),%xmm2\n\t"
        "movdqu 96(%rsp),%xmm3\n\tmovdqu 112(%rsp),%xmm4\n\tmovdqu 128(%rsp),%xmm5\n\t"
        "addq $176,%rsp\n\tpopq %r11\n\tpopq %r10\n\tpopq %r9\n\tpopq %r8\n\t"
        "popq %rdx\n\tpopq %rcx\n\tpopq %rax\n\tpopfq\n\tjmpq *OwnedClockOriginalDivide(%rip)\n\t");
}
namespace ownedClock {
bool install(unsigned char* module){
    const unsigned char a[]{0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54};
    const unsigned char b[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x10};
    const unsigned char d[]{0xf3,0x44,0x0f,0x5e,0xc0,0x83,0xf9,0x08,0x7e,0x07,0xb8,0x07,0,0,0};
    if(std::memcmp(module+0x22ff0,a,sizeof(a))||std::memcmp(module+0x60060,b,sizeof(b))||std::memcmp(module+0x231d0,d,sizeof(d)))return false;
    base=reinterpret_cast<uintptr_t>(module);auto handle=reinterpret_cast<HMODULE>(module);
    getShape=symbol<Get>(handle,"NewtonBodyGetCollision");getCCD=symbol<CCD>(handle,"NewtonBodyGetContinuousCollisionMode");
    dot=reinterpret_cast<Dot>(base+0x8f60);OwnedClockContinueDivide=module+0x231d5;OwnedRequestedCountContinue=module+0x231e1;
    if(!getShape||!getCCD)return false;
    struct Hook{uintptr_t rva;void* replacement;void** original;};
    const Hook hooks[]{
        {0x22ff0,reinterpret_cast<void*>(island),reinterpret_cast<void**>(&originalIsland)},
        {0x60060,reinterpret_cast<void*>(integrate),reinterpret_cast<void**>(&originalIntegrate)},
        {0x231d0,reinterpret_cast<void*>(ownedClockDivideHook),&OwnedClockOriginalDivide}};
    for(const auto& h:hooks)if(MH_CreateHook(module+h.rva,h.replacement,h.original)!=MH_OK||MH_EnableHook(module+h.rva)!=MH_OK)return false;
    return true;
}
}















