// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_servo.h"
namespace bvr {
// H554: the collision-resolved hand pose is the acquisition frame. Neither
// hand nor object is moved during capture. The tracked-to-physical offset is
// frozen, so releasing world contact does not snap an object to the controller.
class HeldAnchor {
    uint64_t epoch=0,body=0;
    Matrix controllerToGrip=identity(),gripToBody=identity();
    Vec3 bodyContact{},gripContact{};
public:
    void reset(){*this=HeldAnchor{};}
    bool capture(uint64_t generation,uint64_t ticket,const Matrix& tracked,
                 const Matrix& physicalHand,const Matrix& object,Vec3 contact) {
        reset();
        if(!generation||!ticket||!rigidMatrix(tracked)||!rigidMatrix(physicalHand)||
           !rigidMatrix(object)||!finite(contact))return false;
        controllerToGrip=multiply(inverseRigid(tracked),physicalHand);
        gripToBody=multiply(inverseRigid(physicalHand),object);
        bodyContact=transform(inverseRigid(object),contact);
        gripContact=transform(inverseRigid(physicalHand),contact);
        // R24 r24ae (zone support refused: "Held anchor capture failed ...
        // gripToBody=0" with every input rigid): inputs each within rigidMatrix's
        // .001 compose beyond it. The relations are rigid by definition; rebuild
        // them orthonormal (camera_lease.h rigidifyNearRigid, .01 bound) instead
        // of refusing the grab. A genuinely non-rigid input is still refused.
        if(!rigidifyNearRigid(controllerToGrip)||!rigidifyNearRigid(gripToBody)||
           !finite(bodyContact)||!finite(gripContact)){reset();return false;}
        epoch=generation;body=ticket;return true;
    }
    bool target(uint64_t generation,uint64_t ticket,const Matrix& hand,
                HeldTargetSource source,Matrix& object,Vec3& point)const {
        object=identity();point={};
        if(!epoch||generation!=epoch||ticket!=body||!rigidMatrix(hand)||
           (source!=HeldTargetSource::Tracked&&source!=HeldTargetSource::PhysicalContact))return false;
        const auto grip=source==HeldTargetSource::Tracked?multiply(hand,controllerToGrip):hand;
        auto candidate=multiply(grip,gripToBody);
        const auto anchor=transform(grip,gripContact);
        if(!rigidifyNearRigid(candidate)||!finite(anchor))return false;
        object=candidate;point=anchor;return true;
    }
    // R28: the held object is to sit at `moved` for the hand that now holds it
    // at `object` (an item brought into its authored grip after the grab). The
    // hand side of the relation is unchanged; the servo carries the object over.
    bool reseat(uint64_t generation,uint64_t ticket,const Matrix& object,const Matrix& moved) {
        if(!epoch||generation!=epoch||ticket!=body||!rigidMatrix(object)||!rigidMatrix(moved))return false;
        Matrix relation=multiply(gripToBody,multiply(inverseRigid(object),moved));
        const Vec3 contact=transform(inverseRigid(moved),transform(object,bodyContact));
        if(!rigidifyNearRigid(relation)||!finite(contact))return false;
        gripToBody=relation;bodyContact=contact;return true;
    }
    bool currentPoint(uint64_t generation,uint64_t ticket,const Matrix& object,Vec3& point)const {
        point={};if(!epoch||generation!=epoch||ticket!=body||!rigidMatrix(object))return false;
        const auto p=transform(object,bodyContact);if(!finite(p))return false;point=p;return true;
    }
    // S26CR: a rigid held hand is displayed relative to the actual object,
    // even when the collision proxy constraining its motor is behind a wall.
    // This is a render copy only, never a new physical target.
    bool currentHand(uint64_t generation,uint64_t ticket,const Matrix& object,Matrix& hand)const {
        hand=identity();
        if(!epoch||generation!=epoch||ticket!=body||!rigidMatrix(object))return false;
        auto candidate=multiply(object,inverseRigid(gripToBody));
        if(!rigidifyNearRigid(candidate))return false;
        hand=candidate;return true;
    }
};
// H560: one immutable acquisition baseline per actual phalanx (19 links).
// Missing queries fail closed. Capturing repeatedly must not legalize deeper
// penetration; changing bodies requires explicit reset + a fresh acquisition.
class HeldFingerBaseline {
    uint64_t epoch=0,body=0;float depths[19]{};
public:
    void reset(){*this=HeldFingerBaseline{};}
    bool capture(uint64_t generation,uint64_t ticket,const float (&values)[19]) {
        if(epoch||!generation||!ticket)return false;
        for(float value:values)if(!std::isfinite(value)||value<0)return false;
        for(unsigned i=0;i<19;++i)depths[i]=values[i];
        epoch=generation;body=ticket;return true;
    }
    bool allows(uint64_t generation,uint64_t ticket,unsigned link,float exactDepth,bool guardClear)const {
        if(!epoch||generation!=epoch||ticket!=body||link>=19||!std::isfinite(exactDepth)||exactDepth<0)return false;
        // Initially overlapping links use their fixed depth + 0.75 mm slop;
        // initially clear links must pass the inflated 2.5 mm guard shape.
        return depths[link]>.00020f?exactDepth<=depths[link]+.00075f:guardClear&&exactDepth<=.00020f;
    }
    bool excess(uint64_t generation,uint64_t ticket,unsigned link,float exactDepth,float& result)const {
        result=0;
        if(!epoch||generation!=epoch||ticket!=body||link>=19||!std::isfinite(exactDepth)||exactDepth<0)return false;
        const float allowed=depths[link]+.00075f;
        result=std::max(0.f,exactDepth-allowed);return true;
    }
};
}
