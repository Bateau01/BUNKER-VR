// SPDX-License-Identifier: GPL-3.0-or-later
// The unmodified synchronous native helper, not a replacement Newton query.
int probeNativeRayCharacter(uint64_t epoch,void* world,void* body) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_GUN_SELF_RAY_PROBE",flag,4)!=1||flag[0]!=L'1'||
       !nativeHandWorldReady(epoch,world)||!body||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))return -1;
    if(field<void*>(body,0x128)!=world)return -1;
    return field<uint8_t>(body,0x221)?1:0;
}
bool probeNativeGunRaySegment(uint64_t epoch,unsigned kind,Vec3* start,Vec3* dir) {
    wchar_t flag[4]{};
    for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_GUN_INDEX_INPUT_PROBE",L"BUNKER_VR_GUN_SELF_RAY_PROBE"})
        if(GetEnvironmentVariableW(name,flag,4)!=1||flag[0]!=L'1')return false;
    if(!start||!dir||kind>1||!bodyCollision||!getBodyMatrix||!bounds)return false;
    const auto ticket=nativeGunIndexTicket(epoch,kind);
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!lease->warmed||lease->epoch!=epoch||!nativeHandWorldReady(epoch,reinterpret_cast<void*>(lease->world)))return false;
    auto* body=reinterpret_cast<void*>(lease->body);
    if(!worldContains(reinterpret_cast<void*>(lease->world),0x20,lease->body))return false;
    const unsigned side=bodyLeases.at(0)==ticket?0:1;
    if(bodyLeases.at(side)!=ticket||!nativeGunIndexPoseValidated(ticket))return false;
    HandBodyState state;Matrix local[19];bool warmed=false;HandCollisionPose geometry;
    if(!readNativeHandBody(ticket,state,local,warmed)||!warmed||!handCollisionPose(appliedFits[side],local,geometry))return false;
    const Vec3 centre=transform(multiply(state.pose,geometry.palms[0]),{});
    auto* raw=field<void*>(body,0x2b8);if(!raw||bodyData(raw)!=body)return false;
    const auto collision=bodyCollision(raw);if(!collision)return false;
    float matrix[16]{},lower[4]{},upper[4]{};
    getBodyMatrix(raw,matrix);bounds(collision,matrix,lower,upper);
    if(!finite(centre)||!std::isfinite(lower[2]))return false;
    *start={centre.x,centre.y,lower[2]-.02f};*dir={0,0,1};return true;
}
int probeNativeGunRayHand(uint64_t epoch,void* body) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_GUN_SELF_RAY_PROBE",flag,4)!=1||flag[0]!=L'1'||!body)return -1;
    for(unsigned side=0;side<2;++side) {
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(lease&&lease->epoch==epoch&&lease->body==reinterpret_cast<uintptr_t>(body)&&
           nativeHandWorldReady(epoch,reinterpret_cast<void*>(lease->world)))return static_cast<int>(side);
    }
    return -1;
}
void probeNativeGunSelfRay(uint64_t epoch,unsigned kind,uint64_t ticket) {
    static const bool requested=[] {
        wchar_t value[4]{};
        for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_GUN_INDEX_INPUT_PROBE",L"BUNKER_VR_GUN_SELF_RAY_PROBE"})
            if(GetEnvironmentVariableW(name,value,4)!=1||value[0]!=L'1')return false;
        return true;
    }();
    static bool done=false;
    if(!requested||done||kind>1)return;
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!lease->warmed)return;
    auto* world=reinterpret_cast<void*>(lease->world);
    if(lease->epoch!=epoch||!nativeHandWorldReady(epoch,world)||!bounds||!getBodyMatrix||!bodyCollision)return;
    const unsigned side=bodyLeases.at(0)==ticket?0:1;
    if(bodyLeases.at(side)!=ticket||!nativeGunIndexPoseValidated(ticket))return;
    auto* body=reinterpret_cast<void*>(lease->body);
    if(!worldContains(world,0x20,lease->body)||field<void*>(body,0x128)!=world)return;
    auto* game=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    auto* helper=game?field<void*>(game,0xd8):nullptr;
    auto* handler=game?field<void*>(game,0x178):nullptr;
    auto* map=handler?field<void*>(handler,0x258):nullptr;
    if(!helper||!map||!field<uint8_t>(map,0x30c)||field<void*>(map,0x378)!=world||
       field<uintptr_t>(helper,0xf0)!=imageBase+bvr::retail::closest_body_callback_vtable)return;
    auto* raw=field<void*>(body,0x2b8);
    if(!raw||bodyData(raw)!=body)return;
    const auto collision=bodyCollision(raw);
    if(!collision)return;
    HandBodyState state;Matrix local[19];bool warmed=false;
    HandCollisionPose geometry;
    if(!readNativeHandBody(ticket,state,local,warmed)||!warmed||
       !handCollisionPose(appliedFits[side],local,geometry))return;
    const Vec3 centre=transform(multiply(state.pose,geometry.palms[0]),{});
    float rawPose[16]{},lower[4]{},upper[4]{};
    getBodyMatrix(raw,rawPose);bounds(collision,rawPose,lower,upper);
    for(unsigned i=0;i<3;++i)if(!std::isfinite(lower[i])||!std::isfinite(upper[i])||lower[i]>upper[i])return;
    done=true; // Bounded once per isolated process; no cached engine pointers.
    unsigned own=0,other=0,miss=0,invalid=0;
    using Closest=void* (*)(const Vec3*,const Vec3*,float,float*,Vec3*);
    const auto closest=reinterpret_cast<Closest>(imageBase+bvr::retail::native_closest_body_sync);
    for(unsigned axis=0;axis<3;++axis)for(unsigned reverse=0;reverse<2;++reverse) {
        float startComponents[3]{centre.x,centre.y,centre.z},dirComponents[3]{};
        startComponents[axis]=reverse?upper[axis]+.02f:lower[axis]-.02f;
        dirComponents[axis]=reverse?-1.f:1.f;
        const Vec3 start{startComponents[0],startComponents[1],startComponents[2]};
        const Vec3 dir{dirComponents[0],dirComponents[1],dirComponents[2]};
        const float length=upper[axis]-lower[axis]+.04f;
        float distance=-1;Vec3 normal{};
        void* hit=closest(&start,&dir,length,&distance,&normal);
        int hitSide=-1;
        if(hit)for(unsigned s=0;s<2;++s) {
            const auto* owned=bodyLeases.find(bodyLeases.at(s));
            if(owned&&owned->epoch==epoch&&owned->world==lease->world&&owned->body==reinterpret_cast<uintptr_t>(hit))hitSide=static_cast<int>(s);
        }
        const bool valid=!hit||(worldContains(world,0x20,reinterpret_cast<uintptr_t>(hit))&&field<void*>(hit,0x128)==world&&std::isfinite(distance)&&finite(normal));
        if(!valid)++invalid;else if(hitSide>=0)++own;else if(hit)++other;else ++miss;
        log("Native gun self ray sample: kind=%u side=%u axis=%u reverse=%u hit=%p hand=%d valid=%d distance=%g length=%g normal=(%g,%g,%g)",
            kind,side,axis,reverse,hit,hitSide,valid,distance,length,normal.x,normal.y,normal.z);
    }
    log("Native gun self ray: kind=%u side=%u rays=6 own=%u other=%u miss=%u invalid=%u character=%u collide=%u active=%u callback=%p thread=%lu bounds=(%g,%g,%g)-(%g,%g,%g)",
        kind,side,own,other,miss,invalid,field<uint8_t>(body,0x221),field<uint8_t>(body,0xdc),field<uint8_t>(body,0x2b0),
        reinterpret_cast<void*>(field<uintptr_t>(helper,0xf0)),GetCurrentThreadId(),lower[0],lower[1],lower[2],upper[0],upper[1],upper[2]);
}
