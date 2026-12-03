// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R88 (user on 1817: "I gripped a flare in my right hand, and a bottle in my left hand. However,
// the bottle in my left hand never used its authored grip pose until I stowed the flare"): only
// one item is natively equipped (the right ItemHandler slot). A world item the OTHER hand grips
// while that slot is occupied is a registered physical carry (touch_selection.hps TryWorldAmmo).
// The carry is drawn in Henri's hold of that item type: the same tool pose (fingers) and the same
// hand -> item socket the equipped item uses in the right slot, and the transform from the carried
// PICKUP mesh to the EQUIPPED (Inventory.cfg EntityFile) mesh frame. Presentation/seat only: the
// carry's body, ownership, native item, sounds and behaviour are unchanged.
//
// Data (audit/claude-soma111-full/r88/second-hand-poses.md): the pickup and equipped meshes were
// measured from the shipped .ent/.msh (the .ent SubMesh WorldPos/Rotation/Scale is the submesh's
// transform under the entity root; the .msh node matrix is the same transform and is not applied
// twice). Each row: the pickup submesh the script reads, its frame -> the pickup ROOT (inverse of
// the pickup .ent SubMesh transform), and the similarity  pickupRoot = scale * R * q + t  that maps
// an equipped-root point q onto the pickup geometry. Several world pickups are larger than Henri's
// view-model item (canister 1.203, bandage jar 1.257, medkit 1.613); those are seated so the
// pickup point corresponding to the authored grip point is in the hand (the K3b key rule).
#include "hand_tool_pose.h"
namespace bvr {
// Append only: scripts pass the raw row number (touch_selection.hps BunkerVRCarriedGripRow).
enum class CarriedGripItem : unsigned {Grenade,GasGrenade,EmptyBottle,EmptyMolotov,Molotov,FuelBottle,Fuel,Flare,
    Torch,Lighter,Bandage,Medkit,Meat,RabbitDoll};
enum class CarriedGripSocket : unsigned {Throwable,Fuel,Health,Fire};
struct CarriedGripRow {
    const char* type;          // native item type (config/Inventory.cfg)
    const char* submesh;       // pickup submesh whose world matrix the script publishes
    unsigned submeshCount;     // the pickup mesh's submesh count (identity guard)
    HandTool tool;             // Henri's hold: the right-slot tool of this type
    CarriedGripSocket socket;unsigned socketKind;
    Matrix subToRoot;          // pickup submesh frame -> pickup root
    float scale;Matrix similarity; // rigid R|t of  pickupRoot = scale * R * q + t
    bool strict;               // grenades: the R71 contract (rigid unit-scale pickup only), unchanged
};
inline constexpr Matrix carriedGripIdentity{{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
inline constexpr CarriedGripRow carriedGripRows[]{
    // grenade_pickup.ent SubMesh "Mesh" Rotation (0, pi, 0); grenade_static.msh == grenade_frag.msh in root (0.00 mm).
    {"Grenade","Mesh",1,HandTool::Grenade,CarriedGripSocket::Throwable,0,
     {{-1,0,0,0, 0,1,0,0, 0,0,-1,0, 0,0,0,1}},1.f,carriedGripIdentity,true},
    // gas_grenade_pickup.ent SubMesh Rotation (-pi/2, 0, 0) on all three parts (R71 correction kept exactly).
    {"GasGrenade","grenade_gas",3,HandTool::GasGrenade,CarriedGripSocket::Throwable,2,
     {{1,0,0,0, 0,0,-1,0, 0,1,0,0, 0,0,0,1}},1.f,carriedGripIdentity,true},
    // empty_bottle_pickup.ent and empty_bottle_hand.ent: molotov_wine_empty.msh, identity (0.00 mm).
    {"EmptyBottle","molotov_wine",1,HandTool::EmptyBottle,CarriedGripSocket::Fire,0,
     carriedGripIdentity,1.f,carriedGripIdentity,false},
    // molotov_cocktail_empty_pickup.ent (molotov_cocktail_bottle_empty_hand.msh) vs molotov_cocktail_empty_hand.ent
    // (molotov_cocktail_bottle.msh): identical vertices, identity.
    {"EmptyMolotovCocktail","molotov_wine_bottle",2,HandTool::EmptyMolotov,CarriedGripSocket::Fire,0,
     carriedGripIdentity,1.f,carriedGripIdentity,false},
    // molotov_cocktail_pickup.ent and molotov_cocktail_hand.ent: molotov_cocktail_bottle.msh, identity.
    {"MolotovCocktail","molotov_bottle_mesh",2,HandTool::Molotov,CarriedGripSocket::Fire,0,
     carriedGripIdentity,1.f,carriedGripIdentity,false},
    // full_bottle_pickup.ent and full_bottle_hand.ent: molotov_wine_cork.msh, Rotation 1.6e-7 rad on both.
    {"FuelBottle","molotov_wine_bottle",2,HandTool::FuelBottle,CarriedGripSocket::Fuel,1,
     carriedGripIdentity,1.f,carriedGripIdentity,false},
    // fuel_medium_pickup.ent SubMesh Rotation (-pi/2, 0, 0); fuel_medium.msh = 1.20307 x fuel_cannister.msh (ICP,
    // pickup->hand 0.07 mm mean), no rotation or offset in root.
    {"Fuel","fuel_medium",1,HandTool::Fuel,CarriedGripSocket::Fuel,0,
     {{1,0,0,0, 0,0,-1,0, 0,1,0,0, 0,0,0,1}},1.20307f,carriedGripIdentity,false},
    // flare_pickup.ent / flare_pickup_temp.ent and flare_hand.ent: flare.msh, identity.
    {"Flare","m_flare",1,HandTool::Flare,CarriedGripSocket::Throwable,1,
     carriedGripIdentity,1.f,carriedGripIdentity,false},
    // torch_pickup.ent / torch_lit_pickup.ent (torch_with_rag.msh) vs torch_lit_hand.ent (torch_with_flame_strips.msh):
    // m_stick identical in root (0.07 mm).
    {"Torch","m_stick",2,HandTool::Torch,CarriedGripSocket::Fire,0,
     carriedGripIdentity,1.f,carriedGripIdentity,false},
    // lighter_pickup.ent and lighter_hand_new.ent: lighter.msh; the hand entity's L_case_low WorldPos
    // (-0.0165956, -0.0345643, 0.00536403), the pickup's 0: pickupRoot = q - WorldPos.
    {"Lighter","L_case_low",7,HandTool::Lighter,CarriedGripSocket::Fire,0,
     carriedGripIdentity,1.f,{{1,0,0,.0165956f, 0,1,0,.0345643f, 0,0,1,-.00536403f, 0,0,0,1}},false},
    // bandage_pickup.ent: bandages_jar.msh "bandagejarLO" Scale 0.25 (subToRoot 4x); 1.25718 x bandage_tin.msh
    // (bandage_cutscene.ent) turned about Z (ICP, 1.3 mm mean).
    {"Bandage","bandagejarLO",1,HandTool::Bandage,CarriedGripSocket::Health,0,
     {{4,0,0,0, 0,4,0,0, 0,0,4,0, 0,0,0,1}},1.25718f,{{0,1,0,.00016f, -1,0,0,-.01619f, 0,0,1,-.00021f, 0,0,0,1}},false},
    // medkit_pickup.ent (medkit_pickup.msh "Mesh") = 1.6129 x medkit_cutscene.ent m_bag, +0.07227 m along Z (0.00 mm).
    {"Medkit","Mesh",1,HandTool::Medkit,CarriedGripSocket::Health,1,
     carriedGripIdentity,1.6129f,{{1,0,0,0, 0,1,0,0, 0,0,1,.07227f, 0,0,0,1}},false},
    // meat_chunk_01.ent / meat_chunk_01_thrown.ent and meat_chunk_01_inventory.ent: meat_chunk_01.msh, identity.
    {"Meat","chunk_1",1,HandTool::Meat,CarriedGripSocket::Fire,0,
     carriedGripIdentity,1.f,carriedGripIdentity,false},
    // doll_rabbit_pickup.ent and doll_rabbit_hand.ent: doll_rabbit_rig.msh, identity (bind pose).
    {"RabbitDoll","doll_rabbit_geo",1,HandTool::RabbitDoll,CarriedGripSocket::Fire,0,
     carriedGripIdentity,1.f,carriedGripIdentity,false},
};
inline constexpr unsigned carriedGripRowCount=sizeof(carriedGripRows)/sizeof(carriedGripRows[0]);
// Map instances of a pickup may be scaled (empty bottles 1.503, lighters 1.2/2.0, medkits 0.8, flares 0.898).
// The authored fingers fit Henri's item; beyond this the hand keeps its contact pose.
inline constexpr float carriedGripInstanceScaleMin=.8f,carriedGripInstanceScaleMax=1.25f;
// The hold socket (hand model -> equipped item root) the right slot uses for this type, on `side`.
inline bool fireItemSocketForHand(HandTool tool,unsigned side,Matrix& socket){
    if(side>1)return false;
    const int custom=customToolPose(tool);
    if(custom>=0){Matrix unused[19];return customHandPose(static_cast<unsigned>(custom),side,unused,socket);}
    unsigned clipSide=1;float time=0;const char* name=fireToolClip(tool,clipSide,time);
    const int clip=name?findAuthoredHandClip(name,clipSide):-1;Matrix source;
    return clip>=0&&authoredItemSocket(static_cast<unsigned>(clip),clipSide,time,true,source)&&
        transferReflectedItemFrame(fireToolMirrorAxis(tool),clipSide,side,source,socket);
}
inline bool carriedItemSocketForHand(const CarriedGripRow& row,unsigned side,Matrix& socket){
    switch(row.socket){
    case CarriedGripSocket::Throwable:return throwableItemSocketForHand(row.socketKind,side,socket);
    case CarriedGripSocket::Fuel:return fuelItemSocketForHand(row.socketKind,side,socket);
    case CarriedGripSocket::Health:return healthItemSocketForHand(row.socketKind,side,socket);
    case CarriedGripSocket::Fire:return fireItemSocketForHand(row.tool,side,socket);
    }
    return false;
}
// The point of Henri's hand the item is held at (hand model space): the centroid of the four
// native palm landmarks (wrist, index, middle and little knuckles), i.e. the palm centre.
inline Vec3 carriedGripPalmPoint(unsigned side){
    const auto* p=nativeHandLandmarks[side>1?1:side];
    return {(p[0].x+p[1].x+p[2].x+p[3].x)*.25f,(p[0].y+p[1].y+p[2].y+p[3].y)*.25f,(p[0].z+p[1].z+p[2].z+p[3].z)*.25f};
}
// pickupLocal: the published submesh's world matrix in the carried body's frame (body^-1 * sub).
// Out: the equipped item root in the body's frame, so that body * itemLocal = hand * socket seats
// the carry in Henri's hold (and hand = body * itemLocal * socket^-1 draws the hand on it).
inline bool carriedItemLocal(const CarriedGripRow& row,unsigned side,const Matrix& pickupLocal,const Matrix& socket,Matrix& itemLocal){
    if(side>1||!rigidMatrix(socket))return false;
    Matrix pickup=pickupLocal;
    if(row.strict){
        // R71 (second grenade): a rigid unit-scale pickup; bit-identical composition.
        if(!rigidifyNearRigid(pickup))return false;
        itemLocal=multiply(pickup,row.subToRoot);return rigidMatrix(itemLocal);
    }
    for(float v:pickup.m)if(!std::isfinite(v))return false;
    Matrix root=multiply(pickup,row.subToRoot);
    // The map instance's uniform scale k (the carried body itself is rigid).
    float n[3];
    for(unsigned c=0;c<3;++c)n[c]=std::sqrt(root.m[c]*root.m[c]+root.m[4+c]*root.m[4+c]+root.m[8+c]*root.m[8+c]);
    const float k=(n[0]+n[1]+n[2])/3.f;
    if(!std::isfinite(k)||k<carriedGripInstanceScaleMin||k>carriedGripInstanceScaleMax)return false;
    for(float c:n)if(std::fabs(c-k)>.02f*k)return false;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)root.m[4*r+c]/=k;
    if(!rigidifyNearRigid(root))return false;
    // Equipped root E = root * [R | k t + (k s - 1) R g]: the pickup point matching the authored grip
    // point g (equipped coordinates) is where Henri's hand holds g. k s = 1 gives [R | t].
    const Vec3 g=transform(inverseRigid(socket),carriedGripPalmPoint(side));
    const float ks=k*row.scale;
    Matrix e=row.similarity;
    const Vec3 rg=rotateVector(row.similarity,g);
    e.m[3]=k*row.similarity.m[3]+(ks-1.f)*rg.x;e.m[7]=k*row.similarity.m[7]+(ks-1.f)*rg.y;e.m[11]=k*row.similarity.m[11]+(ks-1.f)*rg.z;
    itemLocal=multiply(root,e);
    return rigidMatrix(itemLocal);
}
inline const CarriedGripRow* carriedGripRow(unsigned item){return item<carriedGripRowCount?&carriedGripRows[item]:nullptr;}
}
