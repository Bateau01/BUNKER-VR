// Same owner-thread, actual-instance convex enumeration as hand separation.
// All borrowed leaves and bounds belong to one readNativeHandFingers call.
struct GunFingerLeaf {const void* shape=nullptr;SolidBounds bounds{};};
struct GunFingerParts {
    void* shape=nullptr;
    Matrix pose{};
    std::vector<GunFingerLeaf> leaves;
    bool valid=false;
};
static bool prepareGunFingerParts(void* world,void* shape,const Matrix& pose,GunFingerParts& out){
    out.shape=shape;out.pose=pose;
    std::vector<const void*> leaves;
    if(!rigidMatrix(pose)||!slideLeaves(shape,world,leaves)||leaves.empty())return false;
    for(const auto* leaf:leaves){
        const auto box=convexQueryBounds(support,leaf,pose);
        if(!box.valid)return false;
        out.leaves.push_back({leaf,box});
    }
    out.valid=true;return true;
}
static FingerLinkContact queryGunFingerParts(void* world,const void* finger,const Matrix& pose,
    const SolidBounds& box,const SolidBounds& fittedLink,const GunFingerParts& gun){
    FingerLinkContact result;result.center=heldPosition(pose);
    using Collide=int (*)(const void*,int,const void*,const float*,const void*,const float*,float*,float*,float*,int);
    static const auto collide=procedure<Collide>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionCollide");
    if(!collide||!world||!finger||!gun.valid||!box.valid||!rigidMatrix(pose))return result;
    float a[16],b[16];
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){a[c*4+r]=pose.m[r*4+c];b[c*4+r]=gun.pose.m[r*4+c];}
    for(const auto& leaf:gun.leaves){
        // Newton pads its broadphase box. The fitted link encloses the actual
        // rounded collision shape in this pose, including short compound links.
        if(solidBoundsGap(fittedLink,leaf.bounds)>.002f || solidBoundsGap(box,leaf.bounds)>.002f)continue;
        float points[96]{},normals[96]{},depths[32]{};
        const int count=collide(field<void*>(world,0x240),32,finger,a,leaf.shape,b,points,normals,depths,0);
        if(count<0||count>=32)return result;
        result.hit=result.hit||count>0;
        for(int i=0;i<count;++i){
            const float depth=depths[i];
            // Native HPL compacts exactly zero depths, preserving a hit.
            if(depth==0)continue;
            Vec3 point{points[3*i],points[3*i+1],points[3*i+2]};
            Vec3 normal{normals[3*i],normals[3*i+1],normals[3*i+2]};
            if(!finite(point)||!finite(normal)||!std::isfinite(depth)||depth<0||depth>.25f||!unit(normal))return result;
            if(dot(subtract(result.center,point),normal)<0)normal={-normal.x,-normal.y,-normal.z};
            if(depth>result.depth){result.depth=depth;result.normal=normal;}
        }
    }
    result.valid=!result.hit||result.depth>0;
    return result;
}

// Current-frame contact point query for the verified offered-source compound.
// Reuse the same native leaves and conservative bounds as finger collision;
// unlike penetration/escape checks, zero-depth touch is a usable pickup point.
static ShapeQuery queryOfferedTouch657(NewtonPairCollision query,void* world,void* handShape,
    const Matrix& handPose,void* sourceShape,const Matrix& sourcePose,NativeCollisionPoint& out){
    out={};GunFingerParts source;
    std::vector<const void*> handLeaves;
    if(!query||!prepareGunFingerParts(world,sourceShape,sourcePose,source)||
       !slideLeaves(handShape,world,handLeaves)||handLeaves.empty()||handLeaves.size()>64)return ShapeQuery::Invalid;
    for(const auto* hand:handLeaves){
        const auto box=convexQueryBounds(support,hand,handPose);
        if(!box.valid)return ShapeQuery::Invalid;
        for(const auto& leaf:source.leaves){
            if(solidBoundsGap(box,leaf.bounds)>.002f)continue;
            const auto result=queryNewtonTouch650(query,field<void*>(world,0x240),hand,handPose,leaf.shape,sourcePose,out);
            if(result!=ShapeQuery::Clear)return result;
        }
    }
    return ShapeQuery::Clear;
}
