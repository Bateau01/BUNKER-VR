// SPDX-License-Identifier: GPL-3.0-or-later
// PRIVATE exact-c214 owned-source mesh CCD selection. No production service.
extern "C" {void* SmallMeshOriginalCompare=nullptr;void* SmallMeshContinueCompare=nullptr;}
namespace {
std::atomic<unsigned> smallMeshMode{0};std::atomic<uint64_t> smallMeshCounts[8]{};
}
extern "C" bool ShouldSweepOwnedMesh(float travel,float threshold){
    const auto mode=smallMeshMode.load(std::memory_order_acquire);if(!mode)return false;
    ++smallMeshCounts[0];
    if(!observedPairAdmitted||!precisionBody||!scopeWorld||scopePlatform!=1||!ownedBoundsValid){++smallMeshCounts[1];return false;}
    if(!std::isfinite(travel)||!std::isfinite(threshold)||travel<=0||threshold<=0||threshold>.05f){++smallMeshCounts[2];return false;}
    const auto ccd=symbol<int (*)(const void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetContinuousCollisionMode");
    if(!ccd||ccd(precisionBody)!=1){++smallMeshCounts[3];return false;}
    if(travel>threshold){++smallMeshCounts[4];return false;} // Native already sweeps.
    ++smallMeshCounts[5];if(mode==2){++smallMeshCounts[6];return true;}return false;
}
__attribute__((naked,noinline)) void smallMeshCompareHook(){
    __asm__ volatile(
        "pushfq\n\tpushq %rax\n\tpushq %rcx\n\tpushq %rdx\n\t"
        "pushq %r8\n\tpushq %r9\n\tpushq %r10\n\tpushq %r11\n\tsubq $144,%rsp\n\t"
        "movdqu %xmm0,32(%rsp)\n\tmovdqu %xmm1,48(%rsp)\n\tmovdqu %xmm2,64(%rsp)\n\t"
        "movdqu %xmm3,80(%rsp)\n\tmovdqu %xmm4,96(%rsp)\n\tmovdqu %xmm5,112(%rsp)\n\tstmxcsr 128(%rsp)\n\t"
        "movaps %xmm12,%xmm1\n\tcallq ShouldSweepOwnedMesh\n\ttestb %al,%al\n\tjz 1f\n\t"
        "ldmxcsr 128(%rsp)\n\tmovdqu 32(%rsp),%xmm0\n\tmovdqu 48(%rsp),%xmm1\n\tmovdqu 64(%rsp),%xmm2\n\t"
        "movdqu 80(%rsp),%xmm3\n\tmovdqu 96(%rsp),%xmm4\n\tmovdqu 112(%rsp),%xmm5\n\t"
        "addq $144,%rsp\n\tpopq %r11\n\tpopq %r10\n\tpopq %r9\n\tpopq %r8\n\t"
        "popq %rdx\n\tpopq %rcx\n\tpopq %rax\n\tpopfq\n\tcomiss %xmm12,%xmm0\n\tjmpq *SmallMeshContinueCompare(%rip)\n\t"
        "1:\n\tldmxcsr 128(%rsp)\n\tmovdqu 32(%rsp),%xmm0\n\tmovdqu 48(%rsp),%xmm1\n\tmovdqu 64(%rsp),%xmm2\n\t"
        "movdqu 80(%rsp),%xmm3\n\tmovdqu 96(%rsp),%xmm4\n\tmovdqu 112(%rsp),%xmm5\n\t"
        "addq $144,%rsp\n\tpopq %r11\n\tpopq %r10\n\tpopq %r9\n\tpopq %r8\n\t"
        "popq %rdx\n\tpopq %rcx\n\tpopq %rax\n\tpopfq\n\tjmpq *SmallMeshOriginalCompare(%rip)\n\t");
}
bool installOwnedMeshMotion(unsigned char* module){
    const unsigned char expected[]{0x41,0x0f,0x2f,0xc4,0x0f,0x86,0x95,0x01,0,0};
    if(std::memcmp(module+0x9c661,expected,sizeof(expected)))return false;
    SmallMeshContinueCompare=module+0x9c66b;
    return MH_CreateHook(module+0x9c661,reinterpret_cast<void*>(smallMeshCompareHook),&SmallMeshOriginalCompare)==MH_OK&&MH_EnableHook(module+0x9c661)==MH_OK;
}


