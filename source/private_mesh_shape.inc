// Private native fixture only. The bounded value view below implements just
// the verified read fields used by 3cbe80/3cb640 and the 743330 callback. It is
// never installed as a game cBinaryBuffer, retained, or passed to a destructor.
struct PrivateMeshPayload {
    unsigned char bytes[65536]{};size_t size=0;bool valid=true;
    static void write(void* handle,const void* data,int count){
        auto& self=*static_cast<PrivateMeshPayload*>(handle);
        if(!self.valid||!data||count<0||size_t(count)>sizeof(self.bytes)-self.size){self.valid=false;return;}
        std::memcpy(self.bytes+self.size,data,size_t(count));self.size+=size_t(count);
    }
};
bool placePrivateShapeBody(void* body,const Matrix& pose){
    if(!privateWorldActive||physicsDepth||destructionDepth||!body||!rigidMatrix(pose))return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    using Transform=void (*)(const void*,const float*,int);
    const auto get=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto set=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    auto* raw=field<void*>(body,0x2b8);
    if(!get||!set||!raw||reinterpret_cast<uintptr_t>(get(raw))!=imageBase+bvr::retail::physics_transform_callback)return false;
    float native[16];for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[r*4+c]=pose.m[c*4+r];
    set(raw,native);get(raw)(raw,native,0);return true;
}
void* createPrivateTriangleMesh(void* world,const Vec3 (&vertices)[3]) {
    if(!privateWorldActive||physicsDepth||destructionDepth)return nullptr;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto create=procedure<void* (*)(const void*,int)>(module,"NewtonCreateTreeCollision");
    const auto begin=procedure<void (*)(const void*)>(module,"NewtonTreeCollisionBeginBuild");
    const auto add=procedure<void (*)(const void*,int,const float*,int,int)>(module,"NewtonTreeCollisionAddFace");
    const auto end=procedure<void (*)(const void*,int)>(module,"NewtonTreeCollisionEndBuild");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    const auto serialize=procedure<void (*)(const void*,const void*,void (*)(void*,const void*,int),void*)>(module,"NewtonCollisionSerialize");
    if(!create||!begin||!add||!end||!release||!serialize)return nullptr;
    Vec3 lower=vertices[0],upper=vertices[0];
    for(auto v:vertices){if(!finite(v))return nullptr;lower.x=std::min(lower.x,v.x);lower.y=std::min(lower.y,v.y);lower.z=std::min(lower.z,v.z);upper.x=std::max(upper.x,v.x);upper.y=std::max(upper.y,v.y);upper.z=std::max(upper.z,v.z);}
    auto* rawWorld=field<void*>(world,0x240);auto* tree=create(rawWorld,0);if(!tree)return nullptr;
    begin(tree);add(tree,3,reinterpret_cast<const float*>(vertices),sizeof(Vec3),707);end(tree,1);
    NativeTreeTriangles<8> built;
    const Vec3 queryLower{lower.x-.001f,lower.y-.001f,lower.z-.001f},queryUpper{upper.x+.001f,upper.y+.001f,upper.z+.001f};
    if(!built.read(procedure<NewtonTreeFaces>(module,"NewtonTreeCollisionGetVertexListIndexListInAABB"),tree,queryLower,queryUpper)||built.count!=1){
        log("Native private mesh factory rejected: retainedFaces=%u expected=1",built.count);release(rawWorld,tree);return nullptr;}
    PrivateMeshPayload payload;PrivateMeshPayload::write(&payload,&lower,sizeof(lower));PrivateMeshPayload::write(&payload,&upper,sizeof(upper));
    serialize(rawWorld,tree,PrivateMeshPayload::write,&payload);release(rawWorld,tree);
    if(!payload.valid||payload.size<=24||payload.size>=0x1000000)return nullptr;
    struct View {alignas(16) unsigned char bytes[0x60]{};uint64_t guard=0xe203f178a6b519dcull;} view;
    void* chunk=payload.bytes;void** chunks=&chunk;const uint64_t length=payload.size;
    std::memcpy(view.bytes+0x38,&chunks,sizeof(chunks));std::memcpy(view.bytes+0x58,&length,sizeof(length));
    // Native factory registers the HPL wrapper and owns the deserialized raw
    // collision. The borrowed read view is consumed synchronously.
    auto* shape=reinterpret_cast<void* (*)(void*,void*)>(imageBase+bvr::retail::create_mesh_shape)(world,view.bytes);
    uint64_t consumed=0;std::memcpy(&consumed,view.bytes+0x50,sizeof(consumed));
    const bool valid=shape&&view.guard==0xe203f178a6b519dcull&&consumed==payload.size&&
        field<void*>(shape,0x68)==world&&field<int>(shape,0x1c)==6&&field<void*>(shape,0x118);
    log("Native private mesh factory: bytes=%llu consumed=%llu type=%d guard=%d valid=%d",static_cast<unsigned long long>(payload.size),static_cast<unsigned long long>(consumed),shape?field<int>(shape,0x1c):-1,view.guard==0xe203f178a6b519dcull,valid);
    if(!valid){if(shape)reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return nullptr;}
    return shape;
}
