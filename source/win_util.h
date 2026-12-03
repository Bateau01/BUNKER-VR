// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <windows.h>
#include <string>
namespace bvr {
std::wstring modulePath(HMODULE module);
std::wstring parentPath(const std::wstring& path);
std::string sha256File(const std::wstring& path);
std::wstring systemError(DWORD error);
}
