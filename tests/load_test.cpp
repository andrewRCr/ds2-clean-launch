// SPDX-License-Identifier: MIT

// load_test.cpp: tests of the built DLL, loaded into another program as an ASI loader loads it
//
//   load_test.exe --dll <DS2_CleanLaunch.asi> [case ...]
//
// each case runs a copy of this program in a folder of its own, holding the DLL and the files the case writes. this
// program isn't the game, so there the DLL must log its settings and change nothing.

#include <winsock2.h>
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "arc-modkit/test.h"

// what a case gives its folder
struct Setup {
    const char *name;               // the folder's, after the test's own
    const char *ini = nullptr;      // the settings file's text, or none
    const wchar_t *left = nullptr;  // a version.dll holding this text, or none
};

// what came of it
struct Result {
    int status = -1;         // the child's exit status (0: every check in host() passed), or -1 if it couldn't run
    bool logged = false;     // the DLL wrote a log
    char log[4096] = {};     // the log's text
};

static void write_file(const wchar_t *path, const void *data, size_t n) {
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD w;
    WriteFile(f, data, (DWORD)n, &w, nullptr);
    CloseHandle(f);
}

// run the copy of this program in the case's folder, and read back the DLL's log
static Result load(const Setup &setup) {
    Result r;
    wchar_t dll[MAX_PATH], self[MAX_PATH], temp[MAX_PATH], dir[MAX_PATH], path[MAX_PATH], cmd[2 * MAX_PATH];
    const char *given = modkit::test::option("--dll");
    if (!given || !MultiByteToWideChar(CP_ACP, 0, given, -1, dll, MAX_PATH)) return r;
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    GetTempPathW(MAX_PATH, temp);
    _snwprintf(dir, MAX_PATH, L"%lscleanlaunch_test_%hs_%lu", temp, setup.name, GetCurrentProcessId());
    CreateDirectoryW(dir, nullptr);
    _snwprintf(path, MAX_PATH, L"%ls\\DS2_CleanLaunch.asi", dir);
    if (!CopyFileW(dll, path, FALSE)) return r;
    _snwprintf(path, MAX_PATH, L"%ls\\DS2_CleanLaunch.ini", dir);
    if (setup.ini) write_file(path, setup.ini, strlen(setup.ini));
    _snwprintf(path, MAX_PATH, L"%ls\\version.dll", dir);
    if (setup.left) write_file(path, setup.left, (wcslen(setup.left) + 1) * sizeof *setup.left);
    _snwprintf(path, MAX_PATH, L"%ls\\host.exe", dir);
    if (!CopyFileW(self, path, FALSE)) return r;
    _snwprintf(cmd, 2 * MAX_PATH, L"\"%ls\" --host", path);
    STARTUPINFOW si = {};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(nullptr, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return r;
    DWORD status = (DWORD)-1;
    if (WaitForSingleObject(pi.hProcess, 10000) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &status);
    CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
    r.status = (int)status;
    _snwprintf(path, MAX_PATH, L"%ls\\DS2_CleanLaunch.log", dir);
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD got = 0;
        r.logged = true;
        ReadFile(f, r.log, sizeof r.log - 1, &got, nullptr);
        CloseHandle(f);
    }
    for (const wchar_t *name : (const wchar_t *const[]){L"DS2_CleanLaunch.asi", L"DS2_CleanLaunch.ini",
                                                        L"DS2_CleanLaunch.log", L"version.dll", L"host.exe"}) {
        _snwprintf(path, MAX_PATH, L"%ls\\%ls", dir, name);
        DeleteFileW(path);
    }
    RemoveDirectoryW(dir);
    return r;
}

// the child: load the DLL, check that it asks for early loading, exports nothing and leaves this program's windows
// white and its connections alone, then open its log for writing as 1.0 does (rewriting it), and give the DLL's thread half a second to log
static int host() {
    HMODULE m = LoadLibraryW(L".\\DS2_CleanLaunch.asi");
    if (!m) return 2;
    if (!FindResourceW(m, L"UAL_EARLY", (LPCWSTR)RT_RCDATA)) return 3;
    auto *nt = (const IMAGE_NT_HEADERS64 *)((const uint8_t *)m + *(const uint32_t *)((const uint8_t *)m + 0x3c));
    if (nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].Size) return 4;
    WNDCLASSEXW c = {}, got = {};
    c.cbSize = got.cbSize = sizeof c;
    c.lpfnWndProc = DefWindowProcW;
    c.hInstance = GetModuleHandleW(nullptr);
    c.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    c.lpszClassName = L"white";
    if (!RegisterClassExW(&c) || !GetClassInfoExW(c.hInstance, c.lpszClassName, &got)) return 7;
    if (got.hbrBackground != c.hbrBackground) return 8;
    WSADATA data;
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    if (WSAStartup(MAKEWORD(2, 2), &data)) return 9;
    // with no socket, Windows' own says so before it looks at the address
    if (!connect(INVALID_SOCKET, (const sockaddr *)&a, sizeof a) || WSAGetLastError() != WSAENOTSOCK) return 10;
    HANDLE f = CreateFileW(L"DS2_CleanLaunch.log", GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) return 5;  // the DLL doesn't hold its log: 1.0 could rewrite it
    const bool no_log = GetLastError() == ERROR_FILE_NOT_FOUND;
    if (!no_log && GetLastError() != ERROR_SHARING_VIOLATION) return 6;
    Sleep(500);
    return 0;
}

static void logs_its_settings_and_changes_nothing_in_another_program() {
    Result r = load({"settings"});
    CHECK(r.status == 0);
    CHECK(strstr(r.log, "DS2 Clean Launch 1.2.1, ") != nullptr);
    CHECK(strstr(r.log, ": offline_start=1 skip_logos=1 no_white_flash=1 clean_exit=1 skip_title_prompt=1\n") != nullptr);
    CHECK(strstr(r.log, "none of the game's code found (timestamp ") != nullptr);
    CHECK(strstr(r.log, "; the title menu not found); nothing changed\n") != nullptr);
    CHECK(strstr(r.log, "version.dll") == nullptr);
}

static void reads_the_ini_beside_it() {
    Result r = load({"offlineoff", "[main]\r\noffline_start=0\r\n"});
    CHECK(r.status == 0);
    CHECK(strstr(r.log, ": offline_start=0 skip_logos=1 no_white_flash=1 clean_exit=1 skip_title_prompt=1\n") != nullptr);
}

static void writes_no_log_with_log_0() {
    Result r = load({"nolog", "[main]\r\nlog=0\r\n"});
    CHECK(r.status == 0);
    CHECK(!r.logged);
}

static void says_to_delete_a_version_dll_left_from_1_0() {
    Result r = load({"leftover", nullptr, L"%lsDS2_CleanLaunch.log"});
    CHECK(r.status == 0);
    CHECK(strstr(r.log, "DS2 Clean Launch 1.0 is still installed: delete version.dll from the game's Game folder\n") !=
          nullptr);
}

static const modkit::test::Case CASES[] = {
    CASE(logs_its_settings_and_changes_nothing_in_another_program),
    CASE(reads_the_ini_beside_it),
    CASE(writes_no_log_with_log_0),
    CASE(says_to_delete_a_version_dll_left_from_1_0),
};

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--host")) {
        // the case's folder, where this copy is
        wchar_t dir[MAX_PATH];
        GetModuleFileNameW(nullptr, dir, MAX_PATH);
        *wcsrchr(dir, L'\\') = 0;
        SetCurrentDirectoryW(dir);
        return host();
    }
    return modkit::test::run(CASES, argc, argv);
}
