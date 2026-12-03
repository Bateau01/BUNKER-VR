// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>
namespace bvr {
inline bool isolatedTestConfiguration(const std::wstring& game) {
    if(GetFileAttributesW((game+L"\\bunker-vr-isolated-test.json").c_str())==INVALID_FILE_ATTRIBUTES)return false;
    FILE* file=_wfopen((game+L"\\config\\main_init.cfg").c_str(),L"rb");
    if(!file)return false;
    char bytes[8192]{};size_t size=std::fread(bytes,1,sizeof(bytes)-1,file);
    const bool complete=std::feof(file)!=0&&!std::ferror(file);std::fclose(file);
#if defined(BUNKER_VR_EPIC)
    constexpr char saveFolder[] = "MainSaveFolder = \"BunkerVR_Automation_Epic\"";
#else
    constexpr char saveFolder[] = "MainSaveFolder = \"BunkerVR_Automation_Steam\"";
#endif
    return complete&&size&&std::strstr(bytes,saveFolder)&&
        std::strstr(bytes,"config/bunker_vr_automation_settings.cfg");
}
}
