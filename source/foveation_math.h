// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gaze_sample.h"
#include "vr_math.h"
#include <algorithm>
#include <cstdint>
namespace bvr {
struct FoveationConfig {
    unsigned inner=25,outer=45;
    bool coarse=false,protection=false;
    bool valid()const{return inner>=10&&inner<=35&&outer>=25&&outer<=60&&outer>=inner+5;}
    uint32_t packed()const{return inner|(outer<<8)|(uint32_t(coarse)<<16)|(uint32_t(protection)<<17);}
};
// Unlike source SOMA, Bunker renders enclosing symmetric native frustums and
// crops later. These tangents describe the native material framebuffer.
inline bool foveationMask(uint8_t* pixels,int columns,int rows,int width,int height,int tileW,int tileH,
                         float tangentX,float tangentY,Vec3 gaze,FoveationConfig config,float guard=0) {
    if(!pixels||columns<1||rows<1||columns>512||rows>512||width<1||height<1||width>32768||height>32768||
       tileW<1||tileH<1||tileW>256||tileH>256||columns!=(width+tileW-1)/tileW||rows!=(height+tileH-1)/tileH||
       !std::isfinite(tangentX)||!std::isfinite(tangentY)||tangentX<=.01f||tangentX>=100||tangentY<=.01f||tangentY>=100||
       !finite(gaze)||gaze.z>=-.2f||!config.valid()||!std::isfinite(guard)||guard<0||guard>.1763f)return false;
    const float norm=gaze.x*gaze.x+gaze.y*gaze.y+gaze.z*gaze.z;
    if(norm<.98f||norm>1.02f)return false;
    const float dx=2.f*tileW*tangentX/width,dy=2.f*tileH*tangentY/height;
    const float margin=std::sqrt(dx*dx+dy*dy)+(config.protection?guard:0.f);
    const float inner=std::tan(config.inner*.01745329252f)+margin;
    const float outer=std::tan(config.outer*.01745329252f)+margin;
    const float sharp=norm/(1+inner*inner),wide=norm/(1+outer*outer);
    for(int y=0;y<rows;++y){const float ry=(2.f*(y+.5f)*tileH/height-1)*tangentY;
        for(int x=0;x<columns;++x){const float rx=(2.f*(x+.5f)*tileW/width-1)*tangentX;
            const float dot=rx*gaze.x+ry*gaze.y-gaze.z,len=rx*rx+ry*ry+1;
            pixels[y*columns+x]=dot>0&&dot*dot>=len*sharp?0:
                config.coarse&&!(dot>0&&dot*dot>=len*wide)?2:1;
        }
    }
    return true;
}
inline bool gazeEyeDirection(const GazeSample& sample,const XrPosef& predictedHead,const XrPosef& predictedEye,Vec3& out){
    if(!sample.valid||!GazeSample::poseValid(sample.eye)||!GazeSample::poseValid(sample.head)||
       !GazeSample::poseValid(predictedHead)||!GazeSample::poseValid(predictedEye))return false;
    auto rotation=[](const XrPosef& p){Matrix m{};auto q=p.orientation;poseMatrix({q.x,q.y,q.z,q.w},{},m);return m;};
    const Matrix localFromGaze=multiply(rotation(predictedHead),multiply(inverseRigid(rotation(sample.head)),rotation(sample.eye)));
    out=transform(multiply(inverseRigid(rotation(predictedEye)),localFromGaze),{0,0,-1});
    return finite(out);
}
class GazeMotionGuard {
    XrTime previousTime=0;
    Vec3 previous{};
    float motion=0,value=0;
public:
    void reset(){previousTime=0;previous={};motion=value=0;}
    float sample(XrTime now,XrTime stamp,Vec3 direction,bool valid){
        if(!valid||!GazeSample::fresh(stamp,now)||!finite(direction)){reset();return 0;}
        if(now!=previousTime){
            float next=0;
            if(previousTime>0&&now>previousTime&&now-previousTime<100000000){
                const Vec3 d{direction.x-previous.x,direction.y-previous.y,direction.z-previous.z};
                next=std::max(std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z)*25000000.f/float(now-previousTime),motion*.75f);
            }
            motion=std::min(next,.1763f);previousTime=now;previous=direction;
        }
        const float latency=now>stamp&&now-stamp>20000000?std::min(float(now-stamp-20000000)*.0000000022f,.1763f):0;
        value=std::max(motion,latency);return value;
    }
};
}
