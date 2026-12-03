// SPDX-License-Identifier: GPL-3.0-or-later
// Exact static capsule/compound path; borrowed roots die with the query.
namespace fingerLeaf323 {
struct Scope {void* world=nullptr;const void* finger=nullptr;const void* gun=nullptr;};
thread_local Scope current;
int empty(void* world,void* proxy,uintptr_t caller){
    using ownedQueryObserver::read;
    const auto* api=ccdReadApi124::published.load(std::memory_order_acquire);
    if(!api||!proxy||!world||world!=current.world||!current.finger||!current.gun||
       caller!=api->base+0x8184c||read<unsigned>(world,0x2138)!=1||
       read<float>(proxy,0xa0)!=0||read<unsigned>(proxy,0xa8)!=0)return -1;
    const auto* a=read<const void*>(proxy,0);const auto* b=read<const void*>(proxy,8);
    if(!a||!b||read<const void*>(a,0x200)!=current.finger||read<const void*>(b,0x200)!=current.gun||
       read<const void*>(proxy,0x10)!=current.finger)return -1;
    return gunLeaf309::empty(proxy);
}
}
