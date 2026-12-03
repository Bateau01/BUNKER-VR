// SPDX-License-Identifier: GPL-3.0-or-later
// 2026-11-10 hang (headset report + reproduced by gungrip 1128/1129):
// Newton c214 FUN_18008a750 (convex closest-point / simplex search, called
// under the separation routine 0x8ed90 on a Newton worker) has two unbounded
// loops after LAB_18008b2fc. Each rotates a search direction in 2 degree
// steps and calls FUN_180083980 (Minkowski support into simplex slot 2 or 3)
// until the new slot differs from slots 0 and 1 by more than 1e-6. A
// degenerate Minkowski difference (same support point for every direction in
// that circle) never satisfies it: the worker spins forever and the main
// thread waits in the Newton step (trace: worker RIP 0x18008b4f4).
//
// Guard: inside FUN_18008a750 only (thread-local), count the support calls.
// A normal search makes a few dozen (the bounded loops are <= 32, 14, 14).
// Past 2048, a slot-2/3 support point is moved 1 mm along the search
// direction, which ends the loop with a near-identical simplex for this one
// degenerate query. Each guarded search is reported (bounded) with the two
// collision classes (vtable RVAs) for diagnosis of the degenerate geometry.
// No other Newton query changes.
namespace bvr {void reportSeparationGuard(uintptr_t first,uintptr_t second,unsigned slot,unsigned calls);}
namespace separationGuard {
using Search=uint64_t (*)(float*,long long*,float*);
using Support=void (*)(float*,float*,int);
Search searchOriginal=nullptr;Support supportOriginal=nullptr;
thread_local bool inSearch=false;thread_local unsigned calls=0;thread_local bool reported=false;
constexpr unsigned bound=2048;
uint64_t search(float* context,long long* face,float* origin){
    const bool outer=!inSearch;
    if(outer){inSearch=true;calls=0;reported=false;}
    const auto result=searchOriginal(context,face,origin);
    if(outer)inSearch=false;
    return result;
}
uintptr_t vtableRva(const void* object){
    if(!object||!kernelHooks::moduleBase)return 0;
    uintptr_t table=0;std::memcpy(&table,object,sizeof(table));
    return table>=kernelHooks::moduleBase?table-kernelHooks::moduleBase:table;
}
void support(float* context,float* direction,int slot){
    supportOriginal(context,direction,slot);
    if(!inSearch||(slot!=2&&slot!=3)||++calls<=bound)return;
    float* point=context+(slot+7)*4;
    point[0]+=direction[0]*1e-3f;point[1]+=direction[1]*1e-3f;point[2]+=direction[2]*1e-3f;
    if(!reported){
        reported=true;
        void* a=nullptr;void* b=nullptr;
        std::memcpy(&a,reinterpret_cast<char*>(context)+0x2890,sizeof(a));
        std::memcpy(&b,reinterpret_cast<char*>(context)+0x2898,sizeof(b));
        bvr::reportSeparationGuard(vtableRva(a),vtableRva(b),unsigned(slot),calls);
    }
}
}
