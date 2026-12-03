// SPDX-License-Identifier: GPL-3.0-or-later
extern "C" {void* SmallCCDOriginalCompare=nullptr;void* SmallCCDContinueCompare=nullptr;}
namespace {
std::atomic<bool> lowMotionCCD{true};std::atomic<uint64_t> lowMotionCounts[6]{};
}
extern "C" bool ShouldUseSmallCCD(float linearSquared){
    if(!lowMotionCCD.load(std::memory_order_acquire))return false;
    ownedQueryObserver::FP fp;
    ++lowMotionCounts[0];
    if(!observedPairAdmitted||!precisionBody||!scopeWorld||scopePlatform!=1){++lowMotionCounts[1];return false;}
    if(!std::isfinite(linearSquared)||linearSquared<0){++lowMotionCounts[2];return false;}
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto ccd=symbol<int (*)(const void*)>(module,"NewtonBodyGetContinuousCollisionMode");
    if(!ccd||!ccd(precisionBody)){++lowMotionCounts[3];return false;}
    bool moving=linearSquared>0;
    if(!moving){
        const auto omega=symbol<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");float w[4]{};
        if(!omega){++lowMotionCounts[2];return false;}omega(precisionBody,w);
        double square=0;for(unsigned k=0;k<3;++k){if(!std::isfinite(w[k])){++lowMotionCounts[2];return false;}square+=double(w[k])*w[k];}
        moving=square>0;
    }
    if(!moving){++lowMotionCounts[4];return false;}
    if(linearSquared<=.1f)++lowMotionCounts[5];
    return true;
}
// At verified COMISS, original RSP is16-byte aligned. Preserve all volatile
// integer/XMM registers and flags around the Win64 helper. XMM8 is nonvolatile.
// Accepted scope emits exactly the flags of a greater-than COMISS; native JBE
// then enters its existing motion/distance test, without changing its inputs.
__attribute__((naked,noinline)) void smallCCDCompareHook(){
    __asm__ volatile(
        "pushfq\n\tpushq %rax\n\tpushq %rcx\n\tpushq %rdx\n\t"
        "pushq %r8\n\tpushq %r9\n\tpushq %r10\n\tpushq %r11\n\tsubq $144,%rsp\n\t"
        "movdqu %xmm0,32(%rsp)\n\tmovdqu %xmm1,48(%rsp)\n\tmovdqu %xmm2,64(%rsp)\n\t"
        "movdqu %xmm3,80(%rsp)\n\tmovdqu %xmm4,96(%rsp)\n\tmovdqu %xmm5,112(%rsp)\n\t"
        "movaps %xmm8,%xmm0\n\tcallq ShouldUseSmallCCD\n\ttestb %al,%al\n\tjz 1f\n\t"
        "movdqu 32(%rsp),%xmm0\n\tmovdqu 48(%rsp),%xmm1\n\tmovdqu 64(%rsp),%xmm2\n\t"
        "movdqu 80(%rsp),%xmm3\n\tmovdqu 96(%rsp),%xmm4\n\tmovdqu 112(%rsp),%xmm5\n\t"
        "addq $144,%rsp\n\tpopq %r11\n\tpopq %r10\n\tpopq %r9\n\tpopq %r8\n\t"
        "popq %rdx\n\tpopq %rcx\n\tpopq %rax\n\tpopfq\n\t"
        "pushq %rax\n\tmovl $1,%eax\n\tcmpl $0,%eax\n\tpopq %rax\n\tjmpq *SmallCCDContinueCompare(%rip)\n\t"
        "1:\n\tmovdqu 32(%rsp),%xmm0\n\tmovdqu 48(%rsp),%xmm1\n\tmovdqu 64(%rsp),%xmm2\n\t"
        "movdqu 80(%rsp),%xmm3\n\tmovdqu 96(%rsp),%xmm4\n\tmovdqu 112(%rsp),%xmm5\n\t"
        "addq $144,%rsp\n\tpopq %r11\n\tpopq %r10\n\tpopq %r9\n\tpopq %r8\n\t"
        "popq %rdx\n\tpopq %rcx\n\tpopq %rax\n\tpopfq\n\tjmpq *SmallCCDOriginalCompare(%rip)\n\t");
}
