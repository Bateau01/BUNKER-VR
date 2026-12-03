// SPDX-License-Identifier: GPL-3.0-or-later
// Compact, opt-in immutable capture on the current validated owner thread.
// Unlike the older environment capture this never formats the material table.
void capturePrivateSourceContactPeer(uint64_t epoch,void* world,const void* source,const void* rayFloor,
                                     const void* peer,EntityIdentity peerID,unsigned profile,unsigned sample) {
    wchar_t directory[32768]{};const auto length=GetEnvironmentVariableW(L"BUNKER_VR_SOURCE_CONTACT_CAPTURE_DIR",directory,32768);
    if(!length||length>=32600||!privatePhysicalRoundSourceFrame()||physicsDepth||destructionDepth)return;
    struct Captured {uint64_t epoch=0;unsigned profile=0;EntityIdentity identity{};};static std::array<Captured,8> captured{};
    for(const auto& row:captured)if(row.epoch==epoch&&row.profile==profile&&row.identity==peerID)return;
    auto slot=std::find_if(captured.begin(),captured.end(),[&](const auto& row){return row.epoch!=epoch;});
    if(slot==captured.end())return;
    *slot={epoch,profile,peerID};
    LARGE_INTEGER started{},ended{},frequency{};QueryPerformanceCounter(&started);QueryPerformanceFrequency(&frequency);
    const auto prefix=std::wstring(directory)+L"/profile-"+std::to_wstring(profile)+L"-peer-"+
        std::to_wstring(peerID.bucket())+L"-"+std::to_wstring(peerID.words[1])+L"-"+std::to_wstring(peerID.words[2]);
    const auto writeNew=[](const std::wstring& path,const void* data,size_t size){
        if(!data||!size||size>2*1024*1024)return false;
        HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        DWORD written=0;const bool ok=WriteFile(file,data,DWORD(size),&written,nullptr)&&written==size;CloseHandle(file);return ok;
    };
    const auto module=GetModuleHandleW(L"Newton.dll");using Write=void (*)(void*,const void*,int);
    const auto serialize=procedure<void (*)(const void*,const void*,Write,void*)>(module,"NewtonCollisionSerialize");
    const auto mass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto com=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    const auto velocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto omega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto damping=procedure<float (*)(const void*)>(module,"NewtonBodyGetLinearDamping");
    const auto spin=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetAngularDamping");
    const auto ccd=procedure<int (*)(const void*)>(module,"NewtonBodyGetContinuousCollisionMode");
    const auto sleep=procedure<int (*)(const void*)>(module,"NewtonBodyGetAutoSleep");
    const auto group=procedure<int (*)(const void*)>(module,"NewtonBodyGetMaterialGroupID");
    const auto userID=procedure<unsigned (*)(const void*)>(module,"NewtonCollisionGetUserID");
    if(!serialize||!mass||!com||!velocity||!omega||!damping||!spin||!ccd||!sleep||!group||!userID)return;
    struct Bytes {bool valid=true;std::vector<unsigned char> data;};
    const auto append=+[](void* context,const void* bytes,int size){auto& out=*static_cast<Bytes*>(context);
        if(!out.valid||!bytes||size<=0||size_t(size)>2*1024*1024-out.data.size()){out.valid=false;return;}
        const auto* p=static_cast<const unsigned char*>(bytes);out.data.insert(out.data.end(),p,p+size);};
    bool valid=true;std::ostringstream text;text<<std::setprecision(9)<<"{\"schema\":1,\"epoch\":"<<epoch
        <<",\"profile\":"<<profile<<",\"sample\":"<<sample<<",\"peer_id\":["<<unsigned(peerID.bucket())<<','<<peerID.words[1]<<','<<peerID.words[2]<<"],\"bodies\":[";
    const auto array=[&](const float* p,unsigned n){text<<'[';for(unsigned i=0;i<n;++i){if(i)text<<',';valid=valid&&std::isfinite(p[i]);text<<p[i];}text<<']';};
    for(unsigned index=0;index<3;++index) {
        const auto* body=index==0?source:(index==1?rayFloor:peer);auto* wrapper=bodyData(body);
        valid=valid&&wrapper&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper))&&
            field<void*>(wrapper,0x128)==world&&field<const void*>(wrapper,0x2b8)==body;
        if(!valid)break;
        const auto shape=bodyCollision(body);Bytes bytes;serialize(field<void*>(world,0x240),shape,append,&bytes);
        valid=bytes.valid&&!bytes.data.empty()&&writeNew(prefix+L"-body-"+std::to_wstring(index)+L".bin",bytes.data.data(),bytes.data.size())&&valid;
        float m[16]{},properties[4]{},centre[4]{},v[4]{},w[4]{},angular[4]{};
        getBodyMatrix(body,m);mass(body,&properties[0],&properties[1],&properties[2],&properties[3]);com(body,centre);velocity(body,v);omega(body,w);spin(body,angular);
        if(index)text<<',';text<<"{\"matrix\":";array(m,16);text<<",\"mass_inertia\":";array(properties,4);
        text<<",\"COM\":";array(centre,3);text<<",\"velocity\":";array(v,3);text<<",\"omega\":";array(w,3);
        const auto linear=damping(body);valid=valid&&std::isfinite(linear);
        text<<",\"linear_damping\":"<<linear<<",\"angular_damping\":";array(angular,3);
        text<<",\"ccd\":"<<ccd(body)<<",\"auto_sleep\":"<<sleep(body)<<",\"material_group\":"<<group(body)
            <<",\"collision_user_id\":"<<userID(shape)<<",\"collision_bytes\":"<<bytes.data.size()<<'}';
    }
    text<<"],\"source_peer_pair\":";
    const auto begin=field<uintptr_t>(world,0x90),end=field<uintptr_t>(world,0x98);
    const auto count=end>=begin?(end-begin)/sizeof(void*):0;unsigned indices[2]{};
    bool pairValid=begin&&end>=begin&&(end-begin)%sizeof(void*)==0&&count&&count<=256&&!field<uint8_t>(world,0x248);
    for(unsigned i=0;i<2&&pairValid;++i){auto* wrapper=bodyData(i?peer:source);auto* material=field<void*>(wrapper,0x138);bool found=false;
        for(unsigned j=0;j<count;++j)if(reinterpret_cast<void**>(begin)[j]==material){indices[i]=j;found=true;break;}
        pairValid=found&&field<int>(material,0x60)==group(i?peer:source);}
    const auto table=field<uintptr_t>(world,0x250),tableEnd=field<uintptr_t>(world,0x258);
    pairValid=pairValid&&table&&tableEnd>=table&&tableEnd-table>=count*count*16;
    float pair[4]{};if(pairValid)std::memcpy(pair,reinterpret_cast<const void*>(table+(indices[0]*count+indices[1])*16),16);
    if(pairValid)array(pair,4);else text<<"null";valid=valid&&pairValid;text<<'}';
    const auto metadata=text.str();valid=valid&&writeNew(prefix+L".json",metadata.data(),metadata.size());
    QueryPerformanceCounter(&ended);const double elapsed=frequency.QuadPart?double(ended.QuadPart-started.QuadPart)*1000./double(frequency.QuadPart):-1.;
    log("Private source peer capture: profile=%u sample=%u peerID=%u,%u,%u passed=%d ownerMilliseconds=%.6f",profile,sample,
        unsigned(peerID.bucket()),peerID.words[1],peerID.words[2],valid,elapsed);
}
