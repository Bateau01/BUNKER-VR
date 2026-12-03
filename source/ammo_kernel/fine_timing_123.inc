// SPDX-License-Identifier: GPL-3.0-or-later
// Private bounded capture only; never supplies an engine/physics decision.
namespace fineTiming123 {
std::atomic<bool> active{false};
struct Row {std::atomic<uint64_t> calls{},samples{},ticks{},peak{};} rows[7];
std::atomic<uint64_t> valid{},invalid{};
std::atomic<uint64_t> outsideCalls781{},outsideClear781{},outsidePositive781{};
std::atomic<uint64_t> pairCalls784{};
SRWLOCK pairLock784=SRWLOCK_INIT;
bvr::ammo::kernel::CcdPairTiming784 pairs784[16]{};
void pair784(const bvr::ammo::kernel::CcdPairTiming784& value){
    if(!active.load(std::memory_order_relaxed)||(pairCalls784.fetch_add(1,std::memory_order_relaxed)&63))return;
    AcquireSRWLockExclusive(&pairLock784);
    for(auto& row:pairs784){
        if(!row.samples){row=value;row.samples=1;break;}
        if(row.body[0]==value.body[0]&&row.body[1]==value.body[1]&&
           row.method[0]==value.method[0]&&row.method[1]==value.method[1]&&
           row.vertices[0]==value.vertices[0]&&row.vertices[1]==value.vertices[1]&&
           row.caller==value.caller&&row.flags==value.flags){++row.samples;break;}
    }
    ReleaseSRWLockExclusive(&pairLock784);
}
uint64_t frequency=0;
struct Measure {
    unsigned phase;uint64_t start=0;
    explicit Measure(unsigned p):phase(p) {
        if(!active.load(std::memory_order_relaxed))return;
        const auto call=rows[p].calls.fetch_add(1,std::memory_order_relaxed);
        if(call%16)return;
        LARGE_INTEGER now;if(QueryPerformanceCounter(&now))start=static_cast<uint64_t>(now.QuadPart);
    }
    void finish() {
        if(!start)return;
        LARGE_INTEGER now;
        if(QueryPerformanceCounter(&now)&&static_cast<uint64_t>(now.QuadPart)>=start) {
            const auto elapsed=static_cast<uint64_t>(now.QuadPart)-start;auto& row=rows[phase];
            row.samples.fetch_add(1,std::memory_order_relaxed);row.ticks.fetch_add(elapsed,std::memory_order_relaxed);
            auto old=row.peak.load(std::memory_order_relaxed);
            while(elapsed>old&&!row.peak.compare_exchange_weak(old,elapsed,std::memory_order_relaxed)){}
        }
        start=0;
    }
    ~Measure(){finish();}
};
void snapshot(bool accepted) {
    if(active.load(std::memory_order_relaxed))(accepted?valid:invalid).fetch_add(1,std::memory_order_relaxed);
}
}
