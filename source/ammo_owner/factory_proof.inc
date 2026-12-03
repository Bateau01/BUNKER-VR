// SPDX-License-Identifier: GPL-3.0-or-later
// Include after native_round_collision.inc in the native owner translation unit.
// Complete factory recertification only; this never grants resource permission.
#include "ammunition_provenance.inc"
struct NativeAmmoFactoryProof100 {
    ammo::Lease pending{};
    ammo::kernel::Bounds bounds{};
    uint64_t scriptScope=0;
};
bool captureNativeAmmoFactoryProof100(uint64_t epoch,const ammo::WorldKey& key,
    const EntityIdentity& ownerID,const EntityIdentity& bodyID,
    void* world,void* body,void* owner,NativeAmmoFactoryProof100& output)
{
    output={};
    if(!key.valid()||reinterpret_cast<uintptr_t>(world)!=key.physics||
       !physicsReady||physicsDepth||destructionDepth||!scriptExecutionScope()||!body||!owner)return false;
    // Resolve supplied value identities before reading owner/body fields.
    // The world incarnation is supplied by the validated owner boundary.
    auto* initial=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&ownerID);
    if(initial!=owner||!initial||field<uint8_t>(initial,0x610)||
       !worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||
       copyEntityIdentity(static_cast<unsigned char*>(body)+0x30)!=bodyID)return false;
    int profile=-1;
    if(inspectNativeRoundShape(epoch,world,body,owner,true,&profile)!=7||profile<0||profile>=4)return false;
    // Re-resolve after native factory operations; an old pointer's contents
    // are never used as evidence that its owner survived those operations.
    auto* current=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&ownerID);
    if(current!=owner||!current||field<uint8_t>(current,0x610)||
       !worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||
       copyEntityIdentity(static_cast<unsigned char*>(body)+0x30)!=bodyID)return false;
    void* global=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    if(!global)return false;
    void* map=field<void*>(global,0x3f8);
    if(!map){void* handler=field<void*>(global,0x178);if(handler)map=field<void*>(handler,0x258);}
    if(reinterpret_cast<uintptr_t>(map)!=key.logical||!map||field<void*>(map,0x378)!=world||
       field<void*>(world,0x240)!=reinterpret_cast<void*>(key.native)||field<void*>(body,0x128)!=world)return false;
    auto* raw=field<void*>(body,0x2b8);
    if(!raw||bodyData(raw)!=body||reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(body)!=owner)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    using Info=void (*)(const void*,void*);using Get=void* (*)(const void*);
    const auto getShape=procedure<Get>(module,"NewtonBodyGetCollision");
    const auto info=procedure<Info>(module,"NewtonCollisionGetInfo");
    const auto platform=procedure<int (*)(const void*,char*)>(module,"NewtonGetPlatformArchitecture");
    if(!getShape||!info||!platform)return false;
    auto* root=getShape(raw);
    if(!root||field<int>(root,0x5c)!=1)return false; // Body-specific clone, not canonical/shared root.
    alignas(16) unsigned char metadata[512]{};info(root,metadata);
    const int kind=field<int>(metadata,64),count=field<int>(metadata,80);
    auto** children=field<void**>(metadata,88);
    if(kind!=5||count<1||count>16||!children)return false;
    const float identity[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned i=0;i<16;++i)if(std::fabs(field<float>(metadata,i*4)-identity[i])>1e-6f)return false;
    using Visitor=void (*)(void*,int,const float*,int);
    using Visit=void (*)(const void*,const float*,Visitor,void*);
    const auto visit=procedure<Visit>(module,"NewtonCollisionForEachPolygonDo");if(!visit)return false;
    struct Capture {
        ammo::kernel::Bounds bounds{};unsigned points=0;bool valid=true;
    } capture;
    for(unsigned i=0;i<3;++i){capture.bounds.minimum[i]=INFINITY;capture.bounds.maximum[i]=-INFINITY;}
    const auto collect=+[](void* context,int n,const float* p,int){
        auto& c=*static_cast<Capture*>(context);
        if(!p||n<3||n>128||c.points+unsigned(n)>16384){c.valid=false;return;}
        c.points+=unsigned(n);
        for(int i=0;i<n;++i)for(unsigned j=0;j<3;++j){
            const double v=p[i*3+j];if(!std::isfinite(v)){c.valid=false;return;}
            c.bounds.minimum[j]=std::min(c.bounds.minimum[j],v);
            c.bounds.maximum[j]=std::max(c.bounds.maximum[j],v);
        }
    };
    visit(root,identity,collect,&capture);if(!capture.valid||!capture.points)return false;
    char description[256]{};capture.bounds.platform=platform(reinterpret_cast<void*>(key.native),description);
    if(capture.bounds.platform!=1)return false;
    double minimum=INFINITY;
    for(unsigned i=0;i<3;++i)minimum=std::min(minimum,(capture.bounds.maximum[i]-capture.bounds.minimum[i])*.5);
    const float corrected=float(minimum),original=field<float>(root,0x74);
    if(!std::isfinite(minimum)||minimum<=.001||minimum>=.03||
       !std::isfinite(original)||std::fabs(double(original)-corrected-.125)>2e-7)return false;
    static uint64_t nextFactory=0;
    if(nextFactory==UINT64_MAX)return false;
    const uint64_t factory=++nextFactory;
    ammo::Lease lease{};lease.world=key;lease.owner=ownerID;lease.body=bodyID;
    lease.ownerWrapper=reinterpret_cast<uintptr_t>(owner);lease.bodyWrapper=reinterpret_cast<uintptr_t>(body);
    lease.rawBody=reinterpret_cast<uintptr_t>(raw);lease.root=reinterpret_cast<uintptr_t>(root);
    lease.childCount=unsigned(count);lease.profile=unsigned(profile);lease.resource=ammo::Resource::Pending;
    lease.resourceRevision=1;lease.metric={factory,factory,original,corrected};
    for(unsigned i=0;i<lease.childCount;++i){if(!children[i])return false;lease.children[i]=reinterpret_cast<uintptr_t>(children[i]);}
    std::memcpy(lease.provenance.data(),nativeAmmoProvenance100,sizeof(nativeAmmoProvenance100));
    if(!lease.valid())return false;
    output.pending=lease;output.bounds=capture.bounds;output.scriptScope=scriptExecutionScope();
    return true;
}
