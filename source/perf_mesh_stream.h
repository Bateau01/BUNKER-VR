// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Diagnostic attribution for SOMA CPU24/CPU28 (streamed vertex packing):
// Bunker's MeshManager update FUN_1403c9780 finishes streamed meshes on the
// main thread ("SteamMesh": FUN_140405750) and merges vertex buffers
// ("UpdateMergeVertexBuffers": FUN_1403c9b60). Hooked only while the perf
// profile is on (BUNKER_VR_PERF_PROFILE=1); the original always runs.
#include "bunker_native_addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <cstring>
#include "perf_profile.h"
namespace bvr::perfMeshStream {
using Update=void(*)(void*);
inline Update original=nullptr;
inline void update(void* manager){PerfScope scope(Perf::MeshStream);original(manager);}
inline bool prepare(uintptr_t base){
    if(!perfEnabled())return true;
    const unsigned char bytes[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x41,0x56,0x48,0x83,0xec,0x40,0x48,0x8b,0xf9};
    if(std::memcmp(reinterpret_cast<void*>(base+bvr::retail::mesh_stream_load),bytes,sizeof(bytes)))return true;
    return MH_CreateHook(reinterpret_cast<void*>(base+bvr::retail::mesh_stream_load),reinterpret_cast<void*>(update),reinterpret_cast<void**>(&original))==MH_OK&&
        MH_QueueEnableHook(reinterpret_cast<void*>(base+bvr::retail::mesh_stream_load))==MH_OK;
}
}
