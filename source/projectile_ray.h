// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cstddef>
#include <cstdint>
namespace bvr {
// Bunker cLuxClosestBodyCallback layout, verified independently in Ghidra.
// Native callbacks are synchronous and do not retain this stack object.
struct NativeProjectileRayCallback {
    using Before=bool (*)(void*,void*);
    using Hit=uintptr_t (*)(void*,void*,const void*);
    struct Table {void* destroy;Before before;Hit hit;};
    const Table* table=nullptr;
    float distance=9999999.f;
    Vec3 normal{0,1,0};
    void* body=nullptr;
    void* ignored[2]{};
    Before nativeBefore=nullptr;
    Hit nativeHit=nullptr;
    // R37 U1 row 2: the bodies of a gun held in a VR hand (shots now leave from the DRAWN
    // muzzle while the physics gun trails it; natively the gun is the hand entity, never a
    // world body in the shot's path).
    void* gunBodies[12]{};unsigned gunBodyCount=0;
    static bool before(void* context,void* candidate) {
        auto& self=*static_cast<NativeProjectileRayCallback*>(context);
        if(candidate&&(candidate==self.ignored[0]||candidate==self.ignored[1]))return false;
        for(unsigned i=0;candidate&&i<self.gunBodyCount&&i<12;++i)if(candidate==self.gunBodies[i])return false;
        return self.nativeBefore(context,candidate);
    }
    static uintptr_t hit(void* context,void* candidate,const void* data) {
        auto& self=*static_cast<NativeProjectileRayCallback*>(context);
        return self.nativeHit(context,candidate,data);
    }
};
static_assert(offsetof(NativeProjectileRayCallback,distance)==8&&offsetof(NativeProjectileRayCallback,normal)==12&&offsetof(NativeProjectileRayCallback,body)==24);
}
