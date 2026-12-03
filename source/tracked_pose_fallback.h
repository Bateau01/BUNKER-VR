// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include <cstdint>
namespace bvr {
// SOMA H514/H518: an alternate tracked pose is usable only after observing
// both poses together, or with an explicit authored reference for that pair.
// Never interpret aim/grip/palm spaces as interchangeable.
class TrackedPoseFallback {
public:
    bool sample(uint64_t epoch,int64_t time,bool focused,const Matrix* direct,
                const Matrix* alternate,Matrix& out,bool& fallback,const Matrix* authored=nullptr) {
        fallback=false;
        if(!focused||!epoch||time<=0){reset();return false;}
        if(epoch!=generation){reset();generation=epoch;}
        if(lastTime&&time<lastTime){reset();generation=epoch;return false;}
        lastTime=time;
        const bool directValid=direct&&rigidMatrix(*direct);
        const bool alternateValid=alternate&&rigidMatrix(*alternate);
        if(directValid) {
            if(alternateValid) {
                const Matrix candidate=multiply(inverseRigid(*alternate),*direct);
                // Reject unrelated spaces or invalid calibration without
                // discarding a directly valid pose. No guessed offset replaces it.
                const float x=candidate.m[3],y=candidate.m[7],z=candidate.m[11];
                if(rigidMatrix(candidate)&&x*x+y*y+z*z<=.25f*.25f){relative=candidate;learned=true;}
                else learned=false;
            }
            out=*direct;return true;
        }
        if(!alternateValid)return false;
        const Matrix* calibration=learned?&relative:authored;
        if(!calibration||!rigidMatrix(*calibration))return false;
        const float x=calibration->m[3],y=calibration->m[7],z=calibration->m[11];
        if(x*x+y*y+z*z>.25f*.25f)return false;
        const Matrix candidate=multiply(*alternate,*calibration);
        if(!rigidMatrix(candidate))return false;
        out=candidate;fallback=true;return true;
    }
    void reset(){generation=0;lastTime=0;learned=false;relative=identity();}
    bool observedCalibration() const{return learned;}
private:
    Matrix relative=identity();uint64_t generation=0;int64_t lastTime=0;bool learned=false;
};
}
