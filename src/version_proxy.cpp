// SPDX-License-Identifier: MIT

// version_proxy.cpp: the 17 functions of the system's version.dll, each passed on to the real one
//
// Mod Engine's dinput8.dll imports version.dll, so Windows (or Wine, with WINEDLLOVERRIDES="version=n,b") loads this
// DLL from the game folder in its place. version.def gives each export its own name. every one of them takes at most
// 8 integer or pointer arguments and none takes floats, so one 8-argument wrapper passes each on exactly: the Windows
// x64 convention passes the first four in registers and the rest on the stack, the same for any function.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <wchar.h>

namespace {

using Any = uint64_t(WINAPI *)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);

HMODULE g_real;

FARPROC real_proc(const char *name) {
    if (!g_real) {
        wchar_t p[MAX_PATH];
        UINT n = GetSystemDirectoryW(p, MAX_PATH);
        if (!n || n > MAX_PATH - 20) return nullptr;
        wcscpy(p + n, L"\\version.dll");
        g_real = LoadLibraryW(p);
    }
    return g_real ? GetProcAddress(g_real, name) : nullptr;
}

}  // namespace

#define FWD(name)                                                                                                    \
    extern "C" uint64_t WINAPI p_##name(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f,      \
                                        uint64_t g, uint64_t h) {                                                    \
        static Any fn;                                                                                               \
        if (!fn) fn = (Any)(void *)real_proc(#name);                                                                 \
        if (!fn) {                                                                                                   \
            SetLastError(ERROR_PROC_NOT_FOUND);                                                                      \
            return 0;                                                                                                \
        }                                                                                                            \
        return fn(a, b, c, d, e, f, g, h);                                                                           \
    }
FWD(GetFileVersionInfoA) FWD(GetFileVersionInfoByHandle) FWD(GetFileVersionInfoExA) FWD(GetFileVersionInfoExW)
FWD(GetFileVersionInfoSizeA) FWD(GetFileVersionInfoSizeExA) FWD(GetFileVersionInfoSizeExW) FWD(GetFileVersionInfoSizeW)
FWD(GetFileVersionInfoW) FWD(VerFindFileA) FWD(VerFindFileW) FWD(VerInstallFileA) FWD(VerInstallFileW)
FWD(VerLanguageNameA) FWD(VerLanguageNameW) FWD(VerQueryValueA) FWD(VerQueryValueW)
