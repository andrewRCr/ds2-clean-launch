// SPDX-License-Identifier: MIT

// leftover.cpp: finding DS2 Clean Launch 1.0 left in the game's folder

#include "core/leftover.h"

#include <windows.h>
#include <stdint.h>
#include <string.h>

namespace ds2 {

bool has_leftover(const wchar_t *folder) {
    // the log's name, which 1.0 holds and no other version.dll has reason to
    static constexpr wchar_t MARK[] = L"DS2_CleanLaunch.log";
    constexpr DWORD MOST = 64 * 1024;  // 1.0 is 25,088 bytes
    wchar_t path[1100];
    _snwprintf(path, 1100, L"%lsversion.dll", folder);
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    bool found = false;
    LARGE_INTEGER size;
    auto *data = (uint8_t *)VirtualAlloc(nullptr, MOST, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    DWORD n = 0;
    if (data && GetFileSizeEx(f, &size) && size.QuadPart <= MOST && ReadFile(f, data, MOST, &n, nullptr))
        for (DWORD i = 0; !found && i + sizeof MARK <= n; i++) found = !memcmp(data + i, MARK, sizeof MARK);
    if (data) VirtualFree(data, 0, MEM_RELEASE);
    CloseHandle(f);
    return found;
}

}  // namespace ds2
