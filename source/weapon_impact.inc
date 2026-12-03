// SPDX-License-Identifier: GPL-3.0-or-later
// Read-only admission on the owner update, never on a Newton worker. The
// callback inbox held only full IDs; resolve both bodies in the current world.
bool nativeWeaponImpactPair(uint64_t epoch,const EntityIdentity* owner,
    const EntityIdentity* body,const EntityIdentity* other,unsigned kind) {
    const auto* state=scriptLifecycle();
    if(!owner||!body||!other||owner->isInvalid()||body->isInvalid()||other->isInvalid()||kind>1||
       !state||state->epoch!=epoch||!scriptExecutionScope()||physicsDepth||destructionDepth||
       !bvr_world_ready(state)||state->pause)return false;
    void* map=weaponPickupCurrentMap();if(!map)return false;
    void* world=field<void*>(map,0x378);if(!world)return false;
    const auto resolve=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id);
    void* target=resolve(other);
    if(!target||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(target))||
       field<uintptr_t>(target,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(target,0x128)!=world||
       copyEntityIdentity(static_cast<unsigned char*>(target)+0x30)!=*other||
       playerBodies.contains(reinterpret_cast<uintptr_t>(target)))return false;
    for(unsigned side=0;side<2;++side){const auto* hand=bodyLeases.find(bodyLeases.at(side));
        if(hand&&hand->world==reinterpret_cast<uintptr_t>(world)&&hand->body==reinterpret_cast<uintptr_t>(target))return false;}
    void* targetOwner=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(target);
    // Inserting/loading rounds already have their own accepted mechanical
    // cues. Do not add a gun-wall clank for those physical contacts.
    if(targetOwner&&nativeAmmoOwnerProfile112(targetOwner)>=0)return false;
    for(const auto& a:weaponAssemblies)if(a.world==world&&a.identity==*owner){
        if(a.kind!=kind||!weaponAssemblyLive(a))return false;
        bool member=false;
        for(unsigned i=0;i<a.count;++i){
            if(a.bodies[i].wrapper==target)return false;
            member=member||a.bodies[i].identity==*body;
        }
        return member;
    }
    return false;
}
