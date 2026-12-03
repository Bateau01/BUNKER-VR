// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R37 U6 (L15, 1421 headset log): "Haptic request" and "OpenXR haptic output" were each capped at
// 12 lines for the whole session, so firing, insertion, pump and cord haptics after the first two
// minutes left no evidence either way. This is the rolling, bounded summary: per hand and cue the
// accepted and refused requests and per hand the pulses handed to OpenXR (count and peak
// amplitude), one summary per window of activity (10 s), at most kMaxSummaries in a session
// (~3 h of continuous activity). Engine thread only; no allocation.
#include <cstdint>
namespace bvr {
struct HapticLogWindow {
    static constexpr uint64_t kWindowMs=10000;
    static constexpr unsigned kMaxSummaries=1080,kCues=4;
    struct Counts {
        unsigned accepted[2][kCues]{},refused[2][kCues]{},output[2]{};
        float peak[2]{};
        unsigned total()const{
            unsigned n=output[0]+output[1];
            for(unsigned s=0;s<2;++s)for(unsigned c=0;c<kCues;++c)n+=accepted[s][c]+refused[s][c];
            return n;
        }
    };
    Counts counts{};
    uint64_t start=0;
    unsigned summaries=0,suppressed=0;
    // A request for `cue` (HapticCue numbering: 0 None, 1 Ready, 2 Confirm, 3 Strong).
    void request(uint64_t now,unsigned side,unsigned cue,bool accepted){
        if(side>1||cue>=kCues)return;
        open(now);
        if(accepted)++counts.accepted[side][cue];else ++counts.refused[side][cue];
    }
    // A pulse handed to the runtime.
    void output(uint64_t now,unsigned side,float amplitude){
        if(side>1)return;
        open(now);++counts.output[side];
        if(amplitude>counts.peak[side])counts.peak[side]=amplitude;
    }
    // Called every flush. True when a window with activity closed and its summary may be logged:
    // `out` holds that window's counts and `spanMs` its length. A closed window beyond the cap is
    // dropped (counted in `suppressed`) and returns false.
    bool take(uint64_t now,Counts& out,uint64_t& spanMs){
        if(!start||now<start||now-start<kWindowMs)return false;
        const bool active=counts.total()>0;
        out=counts;spanMs=now-start;counts=Counts{};start=0;
        if(!active)return false;
        if(summaries>=kMaxSummaries){++suppressed;return false;}
        ++summaries;return true;
    }
private:
    void open(uint64_t now){if(!start)start=now?now:1;}
};
}
