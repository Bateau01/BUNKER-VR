// Immutable same-call native228 regression values. Metres, row-major.
// Source: audit/plan-1.1.0/native-contact-geometry-analysis-228.json
static bool verifyCapturedHandContact229(void* world){
    const Matrix frames[2]{
    {{-0.795350082f,-0.398083496f,-0.457108042f,2.58168968f,-0.0653135428f,0.806008809f,-0.588288976f,1.19326252f,0.602621279f,-0.438040336f,-0.667059472f,15.5906725f,0.f,0.f,0.f,1.f}},
    {{0.0436868939f,0.150165644f,-0.987695178f,2.59403204f,-0.383026577f,-0.910575155f,-0.155382364f,1.21635035f,-0.922703749f,0.385101587f,0.0177373044f,15.5993339f,0.f,0.f,0.f,1.f}}
    };
    const float radii[2]{0.00999999978f,0.00999999978f},heights[2]{0.0245917402f,0.0199999996f};
    const auto before=field<uint64_t>(world,0x18);
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    const auto oldFactory=reinterpret_cast<CreateCapsule>(imageBase+bvr::retail::physics_create_capsule);
    const Matrix unit=identity();void* old[2]{},*fit[2]{};bool valid=true;
    for(unsigned i=0;i<2;++i){
        old[i]=oldFactory(world,radii[i],heights[i],&unit);
        fit[i]=createFittedCapsule229(world,radii[i],heights[i],&unit);
        valid=valid&&old[i]&&fit[i];
    }
    ShapeQuery oldResult=ShapeQuery::Invalid,newResult=ShapeQuery::Invalid;
    const auto closest=procedure<NewtonClosestPoint>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionClosestPoint");
    if(valid&&closest){
        oldResult=nativeConvexSeparation(closest,support,field<void*>(world,0x240),
            field<void*>(old[0],0x118),frames[0],field<void*>(old[1],0x118),frames[1]);
        // Measured middle fingertip: short capsule union; index tip: sphere.
        valid=field<int>(fit[0],0x1c)==7&&field<int>(fit[1],0x1c)==2;
        if(valid)newResult=fittedConvexSeparation229(closest,support,world,fit[0],frames[0],field<void*>(fit[1],0x118),frames[1]);
    }
    for(auto* p:old)if(p)destroy(world,p);
    for(auto* p:fit)if(p)destroy(world,p);
    const bool balanced=field<uint64_t>(world,0x18)==before;
    valid=valid&&oldResult==ShapeQuery::Hit&&newResult==ShapeQuery::Clear&&balanced;
    log("Native measured fingertip regression229: baseline=%u fitted=%u balanced=%d passed=%d",unsigned(oldResult),unsigned(newResult),balanced,valid);
    return valid;
}
