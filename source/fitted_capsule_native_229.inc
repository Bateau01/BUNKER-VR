// Owner-thread factories; caller has validated current supported world/lifecycle.
// Every returned wrapper is registered with HPL. Flat compounds own their
// children; unassembled failures retire only pieces created by this call.
static bool appendFittedCapsule229(void* world,float radius,float height,const Matrix& frame,
    void** children,unsigned& made,unsigned capacity){
    FittedCapsule229 fit;if(made>capacity||!fit.initialize(radius,height,frame)||fit.count>capacity-made)return false;
    for(unsigned i=0;i<fit.count;++i){
        const auto& part=fit.parts[i];void* shape=nullptr;
        if(part.type==2){
            shape=reinterpret_cast<void* (*)(void*,float,const Matrix*)>(imageBase+bvr::retail::create_sphere)(world,part.radius,&part.frame);
            if(shape){
                auto* raw=field<void*>(shape,0x118);auto* nativeWorld=field<void*>(world,0x240);
                // This sole-owner registered wrapper has not been borrowed by
                // a body/compound. Identity modifier copies the native offset,
                // retains its source once, and uses generic convex contacts:
                // Bunker's optimized sphere path misses shallow thin walls.
                if(!createFittedModifier||!releaseFittedSource||!raw||field<void*>(shape,0x68)!=world||field<int>(shape,0x64)!=0||
                    field<void*>(shape,0x120)!=nativeWorld){
                    reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;
                }
                auto* modified=createFittedModifier(nativeWorld,raw,3);
                if(!modified){reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
                std::memcpy(static_cast<char*>(shape)+0x118,&modified,sizeof(modified));
                releaseFittedSource(nativeWorld,raw); // Modifier retains the source until its own retirement.
            }
        }
        else shape=reinterpret_cast<void* (*)(void*,float,float,const Matrix*)>(imageBase+(part.type==3?bvr::retail::create_cylinder:bvr::retail::physics_create_capsule))(world,part.radius,part.height,&part.frame);
        if(!shape)return false;children[made++]=shape;
    }
    return true;
}
static void* createFittedCapsule229(void* world,float radius,float height,const Matrix* frame){
    if(!frame)return nullptr;
    void* parts[3]{};unsigned made=0;
    if(appendFittedCapsule229(world,radius,height,*frame,parts,made,3)){
        if(made==1)return parts[0];
        struct Vector{void** begin;void** end;void** capacity;};
        const Vector vector{parts,parts+made,parts+made};
        if(auto* root=reinterpret_cast<void* (*)(void*,const Vector*)>(imageBase+bvr::retail::physics_create_compound)(world,&vector))return root;
    }
    for(unsigned i=0;i<made;++i)reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_destroy_shape)(world,parts[i]);
    return nullptr;
}
// Only for our newly created query shape: never call a convex-only Newton
// operation on the logical three-piece compound.
static ShapeQuery fittedConvexSeparation229(NewtonClosestPoint closest,NewtonSupportVertex support,
    void* world,void* shape,const Matrix& pose,void* other,const Matrix& otherPose){
    void* parts[3]{shape};unsigned count=1;
    if(field<int>(shape,0x1c)==7){
        const auto begin=field<uintptr_t>(shape,0x128),end=field<uintptr_t>(shape,0x130);
        if(!begin||end-begin!=3*sizeof(void*))return ShapeQuery::Invalid;
        count=3;std::memcpy(parts,reinterpret_cast<void*>(begin),sizeof(parts));
    }
    for(unsigned i=0;i<count;++i){
        if(!parts[i]||field<void*>(parts[i],0x68)!=world||field<int>(parts[i],0x1c)<1||field<int>(parts[i],0x1c)>4)return ShapeQuery::Invalid;
        const auto query=nativeConvexSeparation(closest,support,field<void*>(world,0x240),
            field<void*>(parts[i],0x118),pose,other,otherPose);
        if(query!=ShapeQuery::Clear)return query;
    }
    return ShapeQuery::Clear;
}
