// SPDX-License-Identifier: GPL-3.0-or-later
#include "bunker_native_addresses.h"
#include "native_mouse.h"
#include <MinHook.h>
#include <windows.h>
#include <cstring>
#include <cwchar>
namespace bvr {
namespace {
uintptr_t image=0;
LogFunction logger=nullptr;
using MouseUpdate=void (*)(void*);
using MouseFocus=bool (*)(void*);
MouseUpdate originalUpdate=nullptr;
MouseFocus originalFocus=nullptr;
bool repair=true,diagnostic=false;
volatile LONG updateThread=0;
volatile LONG64 rejected=0;
uint64_t updates=0,unfocused=0,stale=0,cleared=0,focused=0,ordinary=0;
unsigned samples=0,reports=0;
struct UpdateScope {
    void* input=nullptr;
    unsigned calls=0;
    bool hadFocus=false,earlyEnabled=false;
};
thread_local UpdateScope* currentUpdate=nullptr;
template<class T>T read(const void* p,size_t offset){T value{};std::memcpy(&value,static_cast<const char*>(p)+offset,sizeof(value));return value;}
bool mouseFocus(void* input) {
    const bool result=originalFocus(input);
    auto* scope=currentUpdate;
    if(scope&&input==scope->input) {
        if(!scope->calls){scope->hadFocus=result;scope->earlyEnabled=*reinterpret_cast<const uint8_t*>(image+bvr::retail::mouse_early_return)!=0;}
        ++scope->calls;
    }
    return result;
}
void mouseUpdate(void* mouse) {
    if(!mouse||read<uintptr_t>(mouse,0)!=image+bvr::retail::sdl_mouse_vtable){originalUpdate(mouse);return;}
    const auto thread=diagnostic?static_cast<LONG>(GetCurrentThreadId()):0;
    if(diagnostic)InterlockedCompareExchange(&updateThread,thread,0);
    // Native input update owns this mouse for the whole synchronous call. No
    // pointer is retained after it, including across focus/world transitions.
    UpdateScope scope;scope.input=read<void*>(mouse,0xa0);
    auto* previous=currentUpdate;currentUpdate=&scope;
    originalUpdate(mouse);currentUpdate=previous;
    if(diagnostic&&thread!=InterlockedCompareExchange(&updateThread,0,0)){InterlockedIncrement64(&rejected);return;}
    if(diagnostic)++updates;
    const bool early=scope.calls==1&&!scope.hadFocus&&scope.earlyEnabled;
    if(diagnostic&&scope.calls&&scope.hadFocus)++focused;
    if(!early){if(diagnostic)++ordinary;return;}
    if(diagnostic)++unfocused;
    const int dx=read<int>(mouse,0x54),dy=read<int>(mouse,0x58);
    if(!dx&&!dy)return;
    if(diagnostic)++stale;
    if(diagnostic&&samples++<8)logger("Native mouse stale delta: mode=%s update=%llu focusCalls=%u dx=%d dy=%d early=1",
        repair?"repair":"observe",static_cast<unsigned long long>(updates),scope.calls,dx,dy);
    if(repair){const int zero[2]{};std::memcpy(static_cast<char*>(mouse)+0x54,zero,sizeof(zero));if(diagnostic)++cleared;}
}
}
bool prepareNativeMouseFocus(uintptr_t imageBase,bool background,LogFunction log) {
    wchar_t option[16]{};const auto length=GetEnvironmentVariableW(L"BUNKER_VR_MOUSE_FOCUS_PROBE",option,16);
    diagnostic=length!=0;
    if(diagnostic&&(!background||length>=16||(std::wcscmp(option,L"observe")&&std::wcscmp(option,L"repair"))))return false;
    image=imageBase;logger=log;repair=!diagnostic||std::wcscmp(option,L"repair")==0;
    // Exact supported Bunker executable; independently derived, never SOMA's
    // update/focus addresses or field offsets. Startup also checks the profile.
    const unsigned char updateBytes[]{0x40,0x53,0x56,0x57,0x41,0x56,0x41,0x57,0x48,0x83,0xec,0x60,0x45,0x33,0xff,0x48,0x8b,0xf9,0x44,0x38,0x79,0x40};
    const unsigned char focusBytes[]{0x48,0x83,0xec,0x28,0x80,0x79,0x35,0,0x75,0x2e,0x80,0x79,0x34,0,0x74,6,0x80,0x79,0x37,0,0x74,0x22};
    auto* update=reinterpret_cast<void*>(image+bvr::retail::native_mouse_update);auto* focus=reinterpret_cast<void*>(image+bvr::retail::native_mouse_focus);
    if(!logger||std::memcmp(update,updateBytes,sizeof(updateBytes))||std::memcmp(focus,focusBytes,sizeof(focusBytes)))return false;
    if(MH_CreateHook(update,reinterpret_cast<void*>(mouseUpdate),reinterpret_cast<void**>(&originalUpdate))!=MH_OK)return false;
    if(MH_CreateHook(focus,reinterpret_cast<void*>(mouseFocus),reinterpret_cast<void**>(&originalFocus))!=MH_OK){MH_RemoveHook(update);return false;}
    if(MH_QueueEnableHook(update)!=MH_OK||MH_QueueEnableHook(focus)!=MH_OK)return false;
    logger("Native mouse focus correction prepared: mode=%s diagnostic=%d supported=verified_retail_x64",repair?"repair":"observe",diagnostic);return true;
}
void reportNativeMouseFocus() {
    if(!diagnostic||!originalUpdate||!logger||static_cast<LONG>(GetCurrentThreadId())!=InterlockedCompareExchange(&updateThread,0,0)||reports>=4)return;
    ++reports;
    logger("Native mouse focus summary: mode=%s updates=%llu unfocused=%llu stale=%llu cleared=%llu focused=%llu ordinary=%llu rejected=%llu",
        repair?"repair":"observe",static_cast<unsigned long long>(updates),static_cast<unsigned long long>(unfocused),
        static_cast<unsigned long long>(stale),static_cast<unsigned long long>(cleared),static_cast<unsigned long long>(focused),
        static_cast<unsigned long long>(ordinary),static_cast<unsigned long long>(InterlockedCompareExchange64(&rejected,0,0)));
}
}
