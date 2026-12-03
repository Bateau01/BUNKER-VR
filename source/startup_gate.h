// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <windows.h>
#include <cstdint>

namespace bvr {
// Only for the newly created, suspended, hash-verified Bunker child. A temporary
// entry-point loop lets the Windows loader finish before the mod is loaded,
// while preventing the game from compiling scripts before hooks are installed.
// Destruction releases a restored child or terminates this failed startup child;
// it never operates on a pre-existing process.
class StartupGate {
public:
    StartupGate(HANDLE child,HANDLE mainThread):process(child),thread(mainThread){}
    ~StartupGate();
    StartupGate(const StartupGate&)=delete;
    StartupGate& operator=(const StartupGate&)=delete;
    bool arm();
    bool waitAtEntry(DWORD timeoutMilliseconds);
    bool release();
private:
    bool writeCode(const unsigned char* bytes);
    HANDLE process,thread;
    uintptr_t entry=0;
    unsigned char original[2]{};
    bool armed=false, suspended=true, completed=false;
};
}
