// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <memory>
#include <new>
#include <algorithm>
#include <cstdint>
namespace bvr {
// Owner-call-local storage, sized by the current native world's body count.
// Nothing (including a raw body identity) survives the query. Native traversal
// can repeat a body, so repeats never consume the authoritative capacity.
struct CurrentBodyScan218 {
private:
    static constexpr unsigned localCount=16;
    const void* local[localCount];
    std::unique_ptr<const void*[]> overflow;
    // A clear bit proves absence. A set bit always requires an identity comparison.
    uint64_t seen[4]{};
public:
    const void** bodies=local;
    unsigned count=0,capacity=0;
    bool incomplete=false;
    explicit CurrentBodyScan218(unsigned nativeCount):capacity(nativeCount) {}
    CurrentBodyScan218(const CurrentBodyScan218&)=delete;
    CurrentBodyScan218& operator=(const CurrentBodyScan218&)=delete;
    static void collect(const void* body,void* context) {
        auto& scan=*static_cast<CurrentBodyScan218*>(context);
        if(scan.incomplete)return;
        if(!body){scan.incomplete=true;return;}
        const auto hash=(uint64_t(reinterpret_cast<uintptr_t>(body))*0x9e3779b97f4a7c15ull)>>56;
        const uint64_t bit=uint64_t(1)<<(hash&63);
        auto& word=scan.seen[hash>>6];
        if(word&bit){
            const auto end=scan.bodies+scan.count;
            if(std::find(scan.bodies,end,body)!=end)return;
        }
        if(scan.count>=scan.capacity){scan.incomplete=true;return;}
        if(scan.count==localCount){
            scan.overflow.reset(new(std::nothrow) const void*[scan.capacity]);
            if(!scan.overflow){scan.incomplete=true;return;}
            std::copy_n(scan.local,localCount,scan.overflow.get());
            scan.bodies=scan.overflow.get();
        }
        scan.bodies[scan.count++]=body;
        word|=bit;
    }
};
}
