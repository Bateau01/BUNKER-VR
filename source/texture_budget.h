// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// SOMA S26I/S26EF policy. This threshold gates streamed texture uploads;
// it is neither a VRAM allocation limit nor an upload-rate control.
class TextureBudgetLease {
public:
    static constexpr uint64_t native=0x40000000ULL,expanded=0x60000000ULL;
    void step(bool active,uint64_t& budget) {
        if(active) {
            if(budget==native){budget=expanded;owned=true;}
            else if(budget!=expanded)owned=false;
        } else if(owned) {
            if(budget==expanded)budget=native;
            owned=false;
        }
    }
    bool owns() const{return owned;}
private:
    bool owned=false;
};
}
