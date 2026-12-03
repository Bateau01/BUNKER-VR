// SPDX-License-Identifier: GPL-3.0-or-later
// Explicit background diagnostics only. Inputs are fresh, owner-thread native
// bodies from the validated casing query. No pointer survives this call.
bool privateCasingCaptureEnabled() {
    wchar_t directory[32768]{};
    return GetEnvironmentVariableW(L"BUNKER_VR_CASING_CAPTURE_DIR",directory,32768)>0;
}
void capturePrivateCasingEnvironment(uint64_t epoch,void* world,const void* body,const void* floor,unsigned profile) {
    static bool attempted[authoredAmmunition::profileCount]{};
    if(profile>=authoredAmmunition::profileCount||attempted[profile]||!privateCasingCaptureEnabled())return;
    attempted[profile]=true;
    wchar_t path[32768]{};const auto length=GetEnvironmentVariableW(L"BUNKER_VR_CASING_CAPTURE_DIR",path,32768);
    if(!length||length>=32700)return;
    const std::wstring prefix=std::wstring(path)+L"/profile-"+std::to_wstring(profile);
    const auto writeNew=[](const std::wstring& name,const void* data,size_t size){
        if(!data||!size||size>64*1024*1024)return false;
        HANDLE file=CreateFileW(name.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        DWORD written=0;const bool ok=WriteFile(file,data,DWORD(size),&written,nullptr)&&written==size;
        CloseHandle(file);return ok;
    };
    const auto module=GetModuleHandleW(L"Newton.dll");
    using Write=void (*)(void*,const void*,int);
    const auto serialize=procedure<void (*)(const void*,const void*,Write,void*)>(module,"NewtonCollisionSerialize");
    const auto mass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto com=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    const auto velocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto omega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto damping=procedure<float (*)(const void*)>(module,"NewtonBodyGetLinearDamping");
    const auto spinDamping=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetAngularDamping");
    const auto ccd=procedure<int (*)(const void*)>(module,"NewtonBodyGetContinuousCollisionMode");
    const auto sleeping=procedure<int (*)(const void*)>(module,"NewtonBodyGetAutoSleep");
    const auto group=procedure<int (*)(const void*)>(module,"NewtonBodyGetMaterialGroupID");
    const auto workers=procedure<int (*)(const void*)>(module,"NewtonGetThreadsCount");
    if(!serialize||!mass||!com||!velocity||!omega||!damping||!spinDamping||!ccd||!sleeping||!group||!workers)return;
    struct Bytes {bool valid=true;std::vector<unsigned char> bytes;};
    const auto append=+[](void* context,const void* data,int count){
        auto& out=*static_cast<Bytes*>(context);
        if(!out.valid||!data||count<=0||size_t(count)>64*1024*1024-out.bytes.size()){out.valid=false;return;}
        const auto* begin=static_cast<const unsigned char*>(data);out.bytes.insert(out.bytes.end(),begin,begin+count);
    };
    std::ostringstream text;text<<std::setprecision(9)<<"{\"schema\":1,\"profile\":"<<profile<<",\"epoch\":"<<epoch
        <<",\"workers\":"<<workers(field<void*>(world,0x240))<<",\"bodies\":[";
    bool valid=true;
    for(unsigned index=0;index<2;++index) {
        const auto* current=index?floor:body;
        Bytes bytes;serialize(field<void*>(world,0x240),bodyCollision(current),append,&bytes);
        valid=bytes.valid&&!bytes.bytes.empty()&&valid;
        if(!valid)break;
        valid=writeNew(prefix+(index?L"-floor.bin":L"-ammo.bin"),bytes.bytes.data(),bytes.bytes.size())&&valid;
        float matrix[16]{},properties[4]{},centre[4]{},v[4]{},w[4]{},angularDamping[4]{};
        getBodyMatrix(current,matrix);mass(current,&properties[0],&properties[1],&properties[2],&properties[3]);
        com(current,centre);velocity(current,v);omega(current,w);spinDamping(current,angularDamping);
        if(index)text<<',';text<<"{\"matrix\":";
        const auto array=[&](const float* values,unsigned count){text<<'[';for(unsigned i=0;i<count;++i){
            if(i)text<<',';if(!std::isfinite(values[i]))valid=false;text<<values[i];}text<<']';};
        array(matrix,16);text<<",\"mass_inertia\":";array(properties,4);text<<",\"COM\":";array(centre,3);
        text<<",\"velocity\":";array(v,3);text<<",\"omega\":";array(w,3);
        const float linearDamping=damping(current);if(!std::isfinite(linearDamping))valid=false;
        text<<",\"linear_damping\":"<<linearDamping<<",\"angular_damping\":";array(angularDamping,3);
        text<<",\"ccd\":"<<ccd(current)<<",\"auto_sleep\":"<<sleeping(current)<<",\"material_group\":"<<group(current)<<'}';
    }
    text<<"],\"material_pair_available\":";
    // Bunker GetMaterial258290 returns wrapper+138. World7326e0 builds the
    // row-major four-float pair table at250 from its material vector90..98.
    // Admit both wrappers through current-world membership before reading it.
    const auto begin=field<uintptr_t>(world,0x90),end=field<uintptr_t>(world,0x98);
    const auto count=end>=begin?(end-begin)/sizeof(void*):0;
    bool pairValid=begin&&end>=begin&&(end-begin)%sizeof(void*)==0&&count>0&&count<=256&&!field<uint8_t>(world,0x248);
    unsigned indices[2]{};
    for(unsigned index=0;index<2&&pairValid;++index) {
        const auto* current=index?floor:body;auto* wrapper=bodyData(current);
        pairValid=wrapper&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper));
        if(!pairValid)break;
        pairValid=field<uintptr_t>(wrapper,0)==imageBase+bvr::retail::physics_body_vtable&&field<void*>(wrapper,0x128)==world&&field<const void*>(wrapper,0x2b8)==current;
        if(!pairValid)break;
        auto* material=field<void*>(wrapper,0x138);bool found=false;
        for(unsigned i=0;i<count;++i)if(reinterpret_cast<void**>(begin)[i]==material){indices[index]=i;found=true;break;}
        pairValid=found&&field<int>(material,0x60)==group(current);
    }
    const auto table=field<uintptr_t>(world,0x250),tableEnd=field<uintptr_t>(world,0x258);
    pairValid=pairValid&&table&&tableEnd>=table&&tableEnd-table>=count*count*16;
    float pair[4]{};
    if(pairValid){std::memcpy(pair,reinterpret_cast<const void*>(table+(indices[0]*count+indices[1])*16),16);
        for(float value:pair)pairValid=pairValid&&std::isfinite(value);}
    text<<(pairValid?"true":"false");
    if(pairValid){text<<",\"softness_elasticity_static_dynamic_friction\":[";
        for(unsigned i=0;i<4;++i){if(i)text<<',';text<<pair[i];}text<<']';
        text<<",\"body_material_indices\":["<<indices[0]<<','<<indices[1]<<"],\"material_ids\":[";
        for(unsigned i=0;i<count;++i){
            auto* material=reinterpret_cast<void**>(begin)[i];
            if(i)text<<',';
            //3883a0 resolves face attributes by vector index;730330 indexes
            //the pair table with material+38. Record both, not just group IDs.
            text<<'['<<field<int>(material,0x38)<<','<<field<int>(material,0x60)<<']';
        }
        text<<"],\"material_pair_table\":[";
        for(size_t i=0;i<count*count*4;++i){
            const float value=field<float>(reinterpret_cast<void*>(table),i*4);
            if(i)text<<',';if(!std::isfinite(value))valid=false;text<<value;
        }
        text<<']';
    }
    const auto userID=procedure<unsigned (*)(const void*)>(module,"NewtonCollisionGetUserID");
    if(userID)text<<",\"native_collision_user_ids\":["<<userID(bodyCollision(body))<<','<<userID(bodyCollision(floor))<<']';
    text<<'}';
    const auto metadata=text.str();if(valid)valid=writeNew(prefix+L".json",metadata.data(),metadata.size());
    log("Private casing environment capture: profile=%u epoch=%llu passed=%d",profile,static_cast<unsigned long long>(epoch),valid);
}
