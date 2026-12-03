// SPDX-License-Identifier: GPL-3.0-or-later
// Values only. The host supplies live native map/world arguments and calls
// retire BEFORE destruction. Neither a stored address nor a visit epoch is
// used to establish that an engine object is alive.
class NativeAmmoWorldDomains100 {
    std::vector<ammo::WorldKey> worlds;
    uint64_t next=0;
public:
    bool observe(uintptr_t liveMap,uintptr_t livePhysics,uintptr_t liveNative,
        ammo::WorldKey& output)
    {
        output={};
        if(!liveMap||!livePhysics||!liveNative)return false;
        ammo::WorldKey* vacant=nullptr;
        for(auto& key:worlds){
            if(key.valid()&&key.physics==livePhysics){
                if(key.logical!=liveMap||key.native!=liveNative)return false;
                output=key;return true;
            }
            if(!key.valid()&&!vacant)vacant=&key;
        }
        if(next==UINT64_MAX)return false;
        if(!vacant){try{worlds.emplace_back();vacant=&worlds.back();}catch(...){return false;}}
        // Epoch1 denotes this process's native-world domain. The monotonic
        // serial identifies native authority generations, not VR scene visits.
        // Explicit in-place native deserialization retires the old authority.
        *vacant={1,++next,liveMap,livePhysics,liveNative};output=*vacant;
        return true;
    }
    const ammo::WorldKey* find(uintptr_t physics)const
    {
        for(const auto& key:worlds)if(key.valid()&&key.physics==physics)return &key;
        return nullptr;
    }
    bool retire(uintptr_t physics,ammo::WorldKey& retired)
    {
        retired={};
        for(auto& key:worlds)if(key.valid()&&key.physics==physics){retired=key;key={};return true;}
        return false;
    }
};
