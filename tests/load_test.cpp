// SPDX-License-Identifier: MIT

// load_test.cpp: tests of the built DLL, loaded as another program would load a version.dll
//
//   load_test.exe --dll <version.dll> [case ...]
//
// each case runs a child of this program in a folder of its own, holding the DLL and the settings the case writes.
// this program isn't the game, so there the DLL must forward every version.dll function, log its settings and change
// nothing.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "arc-modkit/test.h"

static const char *const EXPORTS[] = {
    "GetFileVersionInfoA",     "GetFileVersionInfoByHandle", "GetFileVersionInfoExA",     "GetFileVersionInfoExW",
    "GetFileVersionInfoSizeA", "GetFileVersionInfoSizeExA",  "GetFileVersionInfoSizeExW", "GetFileVersionInfoSizeW",
    "GetFileVersionInfoW",     "VerFindFileA",               "VerFindFileW",              "VerInstallFileA",
    "VerInstallFileW",         "VerLanguageNameA",           "VerLanguageNameW",          "VerQueryValueA",
    "VerQueryValueW",
};

// load the DLL from a folder of its own holding the settings given (none if ini is null), in a child process of this
// program, and read back its log
// @return the child's exit status (0: it loaded the DLL and every forwarded call worked), or -1 if it couldn't run;
//         *exists says whether the DLL wrote a log file at all
static int load_dll(const char *name, const char *ini, char *log, size_t size, bool *exists) {
    wchar_t self[MAX_PATH], dir[MAX_PATH], path[MAX_PATH], cmd[3 * MAX_PATH];
    log[0] = 0;
    *exists = false;
    wchar_t dll[MAX_PATH];
    const char *given = modkit::test::option("--dll");
    if (!given || !MultiByteToWideChar(CP_ACP, 0, given, -1, dll, MAX_PATH)) return -1;
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    GetTempPathW(MAX_PATH, path);
    _snwprintf(dir, MAX_PATH, L"%lscleanlaunch_test_%hs_%lu", path, name, GetCurrentProcessId());
    CreateDirectoryW(dir, nullptr);
    _snwprintf(path, MAX_PATH, L"%ls\\version.dll", dir);
    if (!CopyFileW(dll, path, FALSE)) return -1;
    _snwprintf(path, MAX_PATH, L"%ls\\DS2_CleanLaunch.ini", dir);
    DeleteFileW(path);
    if (ini) {
        HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD w;
        WriteFile(f, ini, (DWORD)strlen(ini), &w, nullptr);
        CloseHandle(f);
    }
    _snwprintf(path, MAX_PATH, L"%ls\\DS2_CleanLaunch.log", dir);
    DeleteFileW(path);
    _snwprintf(cmd, 3 * MAX_PATH, L"\"%ls\" --host \"%ls\"", self, dir);
    STARTUPINFOW si = {};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(nullptr, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return -1;
    DWORD status = (DWORD)-1;
    if (WaitForSingleObject(pi.hProcess, 10000) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &status);
    CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD got = 0;
        *exists = true;
        ReadFile(f, log, (DWORD)size - 1, &got, nullptr);
        log[got] = 0;
        CloseHandle(f);
    }
    return (int)status;
}

// the child: load the DLL as a version.dll, check every export is there and that forwarded calls of two, four and
// three arguments reach the system's version.dll (kernel32's version resource, read through them), then give the
// DLL's thread half a second to log
static int host(const wchar_t *dir) {
    wchar_t path[MAX_PATH], sys[MAX_PATH];
    _snwprintf(path, MAX_PATH, L"%ls\\version.dll", dir);
    HMODULE m = LoadLibraryW(path);
    if (!m) return 2;
    for (const char *e : EXPORTS)
        if (!GetProcAddress(m, e)) return 3;
    using SizeW = DWORD(WINAPI *)(const wchar_t *, DWORD *);
    using InfoW = BOOL(WINAPI *)(const wchar_t *, DWORD, DWORD, void *);
    using QueryW = BOOL(WINAPI *)(const void *, const wchar_t *, void **, UINT *);
    auto size_w = (SizeW)(void *)GetProcAddress(m, "GetFileVersionInfoSizeW");
    auto info_w = (InfoW)(void *)GetProcAddress(m, "GetFileVersionInfoW");
    auto query_w = (QueryW)(void *)GetProcAddress(m, "VerQueryValueW");
    GetSystemDirectoryW(sys, MAX_PATH);
    wcscat(sys, L"\\kernel32.dll");
    DWORD handle, n = size_w(sys, &handle);
    static char info[1 << 16];
    if (!n || n > sizeof info) return 4;
    if (!info_w(sys, 0, n, info)) return 5;
    VS_FIXEDFILEINFO *ffi = nullptr;
    UINT len = 0;
    if (!query_w(info, L"\\", (void **)&ffi, &len) || len != sizeof *ffi || ffi->dwSignature != 0xFEEF04BD) return 6;
    Sleep(500);
    return 0;
}

static void forwards_every_version_function() {
    char log[4096];
    bool exists;
    CHECK(load_dll("forward", nullptr, log, sizeof log, &exists) == 0);
}

static void logs_its_settings_and_changes_nothing_in_another_program() {
    char log[4096];
    bool exists;
    CHECK(load_dll("settings", nullptr, log, sizeof log, &exists) == 0);
    CHECK(strstr(log, "DS2 Clean Launch 1.0, ") != nullptr);
    CHECK(strstr(log, ": offline_start=1 skip_logos=1 clean_exit=1\n") != nullptr);
    CHECK(strstr(log, "none of the game's code found (timestamp ") != nullptr);
    CHECK(strstr(log, "; the login step's table not found); nothing changed\n") != nullptr);
}

static void reads_the_ini_beside_it() {
    char log[4096];
    bool exists;
    CHECK(load_dll("offlineoff", "[main]\r\noffline_start=0\r\n", log, sizeof log, &exists) == 0);
    CHECK(strstr(log, ": offline_start=0 skip_logos=1 clean_exit=1\n") != nullptr);
}

static void writes_no_log_with_log_0() {
    char log[4096];
    bool exists;
    CHECK(load_dll("nolog", "[main]\r\nlog=0\r\n", log, sizeof log, &exists) == 0);
    CHECK(!exists);
}

static const modkit::test::Case CASES[] = {
    CASE(forwards_every_version_function),
    CASE(logs_its_settings_and_changes_nothing_in_another_program),
    CASE(reads_the_ini_beside_it),
    CASE(writes_no_log_with_log_0),
};

int main(int argc, char **argv) {
    if (argc == 3 && !strcmp(argv[1], "--host")) {
        wchar_t dir[MAX_PATH];
        return MultiByteToWideChar(CP_ACP, 0, argv[2], -1, dir, MAX_PATH) ? host(dir) : 1;
    }
    return modkit::test::run(CASES, argc, argv);
}
