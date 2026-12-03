// SPDX-License-Identifier: GPL-3.0-or-later
// SOMA S26DZ/EA released-pose correction; session-only, never gameplay input.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace bvr {
struct FingerSample {
    float raw[5]{};
    float trigger=0,squeeze=0;
    uint32_t touchKnown=0,touched=0,released=0;
    bool valid=false,triggerKnown=false,squeezeKnown=false,verifiedReleaseProfile=false;
};
class FingerReference {
public:
    enum class State {Idle,Countdown,Capturing,Complete,Failed};
    struct Rest {float reference=0,candidate=0;int64_t since=0,last=0;bool learned=false,manual=false;};
    // Call on the input owner thread. The menu bridge must queue requests.
    void request(int64_t time) {start=time;lastTick=0;clearWindow();status=State::Countdown;seconds=5;}
    void cancel() {status=State::Idle;seconds=0;clearWindow();}
    void profileChanged(unsigned hand) {
        if(hand<2)for(auto& r:rest[hand])r=Rest{};
        if(status==State::Countdown||status==State::Capturing)fail();
    }
    State state() const {return status;}
    unsigned countdown() const {return seconds;}
    const Rest& reference(unsigned hand,unsigned finger) const {return rest[hand][finger];}
    void tick(int64_t time,bool focused,const FingerSample (&samples)[2]) {
        for(unsigned h=0;h<2;++h)for(unsigned f=0;f<5;++f) {
            const float value=samples[h].raw[f];
            if(!focused||!samples[h].valid||!(value>=0&&value<=1)) {
                rest[h][f].since=0;rest[h][f].last=0;
            }
        }
        if(status!=State::Countdown&&status!=State::Capturing)return;
        if(!focused||time<=0||time<start||(lastTick&&time<=lastTick)){fail();return;}
        lastTick=time;int64_t elapsed=time-start;
        if(elapsed<5'000'000'000LL) {seconds=static_cast<unsigned>((5'000'000'000LL-elapsed+999'999'999)/1'000'000'000);return;}
        seconds=0;status=State::Capturing;
        if(elapsed>15'000'000'000LL){fail();return;}
        for(const auto& s:samples) {
            // Unknown contact is not a release. Explicit capture may use a
            // controller lacking touch sensors, but requires known analogs.
            if(!s.valid||(s.touchKnown&s.touched)||!s.triggerKnown||!s.squeezeKnown||
               !(s.trigger>=0&&s.trigger<=.05f&&s.squeeze>=0&&s.squeeze<=.05f)) {clearWindow();return;}
            for(float v:s.raw)if(!(v>=0&&v<.92f)){clearWindow();return;}
        }
        bool restart=!stableStart||time-lastSample>100'000'000;
        for(unsigned h=0;h<2;++h)for(unsigned f=0;f<5;++f) {
            float v=samples[h].raw[f];
            if(v<minimum[h][f]-.02f||v>maximum[h][f]+.02f||
               std::max(maximum[h][f],v)-std::min(minimum[h][f],v)>.04f)restart=true;
        }
        if(restart) {
            stableStart=time;count=0;
            for(unsigned h=0;h<2;++h)for(unsigned f=0;f<5;++f) {
                minimum[h][f]=maximum[h][f]=samples[h].raw[f];sum[h][f]=0;
            }
        }
        ++count;lastSample=time;
        for(unsigned h=0;h<2;++h)for(unsigned f=0;f<5;++f) {
            float v=samples[h].raw[f];minimum[h][f]=std::min(minimum[h][f],v);
            maximum[h][f]=std::max(maximum[h][f],v);sum[h][f]+=v;
        }
        if(time-stableStart<750'000'000||count<8)return;
        // Commit both hands only after validating every finger in this sample.
        for(unsigned h=0;h<2;++h)for(unsigned f=0;f<5;++f) {
            auto& r=rest[h][f];r.reference=sum[h][f]/count;r.learned=true;r.manual=true;
        }
        status=State::Complete;
    }
    float correct(unsigned hand,unsigned finger,int64_t time,const FingerSample& s) {
        if(hand>1||finger>4)return 0;
        auto& r=rest[hand][finger];
        float v=s.raw[finger];
        // An invalid sample breaks continuous release evidence even if the
        // next sample arrives inside the 100 ms gap limit. Retain the learned
        // reference, but never learn across an unknown tracking interval.
        if(!s.valid||!(v>=0&&v<=1)){r.since=0;r.last=0;return 0;}
        // Freeze all references during explicit capture so abort preserves
        // exactly the references that existed when the request was made.
        if(!r.manual&&status!=State::Countdown&&status!=State::Capturing&&time>0) {
            bool released=s.verifiedReleaseProfile&&s.touchKnown==31&&s.touched==0&&s.released==31;
            if(!released||v>.45f)r.since=0;
            else if(!r.since||time<=r.last||time-r.last>100'000'000||std::fabs(v-r.candidate)>.015f) {
                r.candidate=v;r.since=time;
            } else if(time-r.since>=400'000'000&&(!r.learned||r.candidate<r.reference)) {
                r.reference=r.candidate;r.learned=true;
            }
            r.last=time;
        }
        return std::clamp((v-r.reference)/(1-r.reference),0.f,1.f);
    }
private:
    void clearWindow(){stableStart=lastSample=0;count=0;}
    void fail(){status=State::Failed;seconds=0;clearWindow();}
    Rest rest[2][5]{};
    State status=State::Idle;unsigned seconds=0,count=0;
    int64_t start=0,lastTick=0,stableStart=0,lastSample=0;
    float minimum[2][5]{},maximum[2][5]{},sum[2][5]{};
};
}
