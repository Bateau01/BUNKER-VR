// Explicit private diagnostic only. Caller has validated live shape/world membership.
bool privatePalmQuery700=false;
bool privatePumpPair932=false;
bool privateRoutePair942=false;
unsigned capturePalmPair700(void* world,void* a,const Matrix& am,void* b,const Matrix& bm,unsigned side){
    static const std::wstring directory=[](){wchar_t value[32768]{};
        const auto n=GetEnvironmentVariableW(L"BUNKER_VR_MORPH_PAIR_CAPTURE",value,32768);
        return n&&n<32600?std::wstring(value):std::wstring{};}();
    if(directory.empty()||(!privatePalmQuery700&&!privatePumpPair932&&!privateRoutePair942)||!privatePhysicalRoundSourceFrame()||
       side>1||physicsDepth||destructionDepth)return 0;
    static unsigned sequence=0;static size_t total=0;
    if(sequence>=4096||total>=64u*1024*1024)return 0;
    using Write=void (*)(void*,const void*,int);
    static const auto serialize=procedure<void (*)(const void*,const void*,Write,void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionSerialize");
    if(!serialize)return 0;
    struct Bytes {bool valid=true;std::vector<unsigned char> data;};
    const auto append=+[](void* context,const void* data,int size){auto& out=*static_cast<Bytes*>(context);
        if(!out.valid||!data||size<=0||size_t(size)>2u*1024*1024-out.data.size()){out.valid=false;return;}
        const auto* p=static_cast<const unsigned char*>(data);out.data.insert(out.data.end(),p,p+size);};
    const auto writeNew=[](const std::wstring& path,const void* data,size_t size){
        HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        DWORD written=0;const bool ok=WriteFile(file,data,DWORD(size),&written,nullptr)&&written==size;CloseHandle(file);return ok;};
    Bytes bytes[2];
    serialize(field<void*>(world,0x240),field<void*>(a,0x118),append,&bytes[0]);
    serialize(field<void*>(world,0x240),field<void*>(b,0x118),append,&bytes[1]);
    if(!bytes[0].valid||!bytes[1].valid||bytes[0].data.empty()||bytes[1].data.empty())return 0;
    const unsigned id=++sequence;
    const auto prefix=directory+L"/pair-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(id);
    struct Blob {std::vector<unsigned char> data;std::string file;};
    static std::vector<Blob> blobs;
    std::string files[2];
    for(unsigned j=0;j<2;++j){
        for(const auto& saved:blobs)if(saved.data==bytes[j].data){files[j]=saved.file;break;}
        if(!files[j].empty())continue;
        if(bytes[j].data.size()>64u*1024*1024-total)return 0;
        files[j]="shape-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(blobs.size())+".bin";
        if(!writeNew(directory+L"/"+std::wstring(files[j].begin(),files[j].end()),bytes[j].data.data(),bytes[j].data.size()))return 0;
        total+=bytes[j].data.size();blobs.push_back({std::move(bytes[j].data),files[j]});
    }
    std::ostringstream text;text<<std::setprecision(9)<<"{\"sequence\":"<<id<<",\"step\":"<<handPhysicsSteps[side]
        <<",\"blobs\":[\""<<files[0]<<"\",\""<<files[1]<<"\"],\"platform\":"<<field<unsigned>(field<void*>(world,0x240),0x2138)<<",\"types\":["<<field<int>(a,0x1c)<<','<<field<int>(b,0x1c)<<"],\"poses\":[";
    for(unsigned j=0;j<2;++j){if(j)text<<',';text<<'[';for(unsigned i=0;i<16;++i){if(i)text<<',';text<<(j?bm.m[i]:am.m[i]);}text<<']';}
    text<<"]}";const auto value=text.str();
    if(!writeNew(prefix+L".json",value.data(),value.size()))return 0;
    log("Private palm pair700: begin=%u step=%llu",id,static_cast<unsigned long long>(handPhysicsSteps[side]));
    return id;
}
