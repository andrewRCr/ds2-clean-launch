// SPDX-License-Identifier: MIT

// startquitfixes_test.cpp: DS2 Start & Quit Fixes' tests, one function per case
//
//   startquitfixes_test.exe --dll <version.dll> [--exe <DarkSoulsII.exe>] [case ...]
//
// the offline-start patches run against a made-up image of the game's memory, and against the real game's exe when
// --exe gives it, mapped here as Windows would map it. clean exit's rule is called directly. the built DLL is loaded
// as a version.dll, with LoadLibraryW, by a child process of this program, each time from a folder of its own with
// the settings the case writes; on this program, which isn't the game, it must forward every version.dll function,
// log its settings and change nothing. runs every case, or only the ones named; exit status 0 if all pass.

#include "../src/clean_exit.hpp"
#include "../src/game.hpp"
#include "../src/offline_start.hpp"
#include "../src/modkit/check.hpp"

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

static int g_checks;
static const char *g_case;
static bool g_case_failed, g_skipped;
static const wchar_t *g_dll, *g_exe;

static void check(bool ok, const char *what, int line) {
    g_checks++;
    if (ok) return;
    g_case_failed = true;
    printf("FAIL  %s: %s (line %d)\n", g_case, what, line);
}
#define CHECK(cond) check((cond), #cond, __LINE__)

static void skip(const char *why) {
    g_skipped = true;
    printf("skip  %s: %s\n", g_case, why);
}

// ---- Offline start -----------------------------------------------------------------------------------------------

using offline_start::Patch;

// a made-up image of the game's memory, holding the code the patches expect, writable as the game's code is not
struct Image {
    uint8_t *base;
    size_t size = 0x100000;
    Image() {
        base = (uint8_t *)VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        memcpy(base + game::RVA_POLICY_TEST, game::POLICY_TEST, sizeof game::POLICY_TEST);
        memcpy(base + game::RVA_OFFLINE_NEXT, game::OFFLINE_NEXT, sizeof game::OFFLINE_NEXT);
    }
    ~Image() { VirtualFree(base, 0, MEM_RELEASE); }
};

static bool patched(const uint8_t *base) {
    return base[game::RVA_POLICY_JUMP] == 0x90 && base[game::RVA_POLICY_JUMP + 1] == 0x90 &&
           base[game::RVA_OFFLINE_TARGET] == 0x47;
}

static void offline_start_patches_a_made_up_image_of_the_game() {
    Image img;
    offline_start::Result r = offline_start::apply(img.base);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::applied);
    CHECK(patched(img.base));
    CHECK(!memcmp(img.base + game::RVA_POLICY_TEST, game::POLICY_TEST, 7));  // the test itself is left as it was
}

static void offline_start_changes_nothing_where_the_login_code_differs() {
    Image img;
    img.base[game::RVA_POLICY_TEST + 2] = 0x6f;
    offline_start::Result r = offline_start::apply(img.base);
    CHECK(r.no_login == Patch::differs && r.no_notice == Patch::not_tried);
    CHECK(img.base[game::RVA_POLICY_JUMP] == 0x74 && img.base[game::RVA_OFFLINE_TARGET] == 0x2a);
}

static void offline_start_keeps_the_notice_where_its_code_differs() {
    Image img;
    img.base[game::RVA_OFFLINE_NEXT + 3] = 0x2b;
    offline_start::Result r = offline_start::apply(img.base);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::differs);
    CHECK(img.base[game::RVA_OFFLINE_TARGET] == 0x2b);
}

// the exe mapped as Windows maps it: its headers and sections at their RVAs. these patches hold no addresses, so its
// relocations aren't needed.
static uint8_t *map_exe(const wchar_t *path) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return nullptr;
    DWORD n = GetFileSize(f, nullptr), got = 0;
    uint8_t *file = (uint8_t *)VirtualAlloc(nullptr, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    bool ok = file && ReadFile(f, file, n, &got, nullptr) && got == n;
    CloseHandle(f);
    if (!ok) return nullptr;
    auto *nt = (IMAGE_NT_HEADERS64 *)(file + *(uint32_t *)(file + 0x3c));
    uint8_t *img = (uint8_t *)VirtualAlloc(nullptr, nt->OptionalHeader.SizeOfImage, MEM_RESERVE | MEM_COMMIT,
                                           PAGE_READWRITE);
    memcpy(img, file, nt->OptionalHeader.SizeOfHeaders);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
        memcpy(img + sec[i].VirtualAddress, file + sec[i].PointerToRawData,
               sec[i].SizeOfRawData < sec[i].Misc.VirtualSize ? sec[i].SizeOfRawData : sec[i].Misc.VirtualSize);
    VirtualFree(file, 0, MEM_RELEASE);
    return img;
}

static void offline_start_patches_the_real_game() {
    if (!g_exe) return skip("no --exe given");
    uint8_t *img = map_exe(g_exe);
    CHECK(img != nullptr);
    if (!img) return;
    CHECK(modkit::pe_timestamp(img) == game::EXPECT_TIMESTAMP);
    offline_start::Result r = offline_start::apply(img);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::applied);
    CHECK(patched(img));
    VirtualFree(img, 0, MEM_RELEASE);
}

// ---- Clean exit --------------------------------------------------------------------------------------------------

static void a_crash_soon_after_the_window_closes_ends_the_game() {
    CHECK(clean_exit::ends_game(EXCEPTION_ACCESS_VIOLATION, 50000, 50250));
    CHECK(clean_exit::ends_game(0xC0000409u, 50000, 64999));
}

static void a_crash_15_s_after_the_window_closes_doesnt() {
    CHECK(!clean_exit::ends_game(EXCEPTION_ACCESS_VIOLATION, 50000, 65000));
}

static void a_crash_during_play_doesnt() {
    CHECK(!clean_exit::ends_game(EXCEPTION_ACCESS_VIOLATION, 0, 50000));
}

static void a_breakpoint_or_warning_doesnt() {
    CHECK(!clean_exit::ends_game(EXCEPTION_BREAKPOINT, 50000, 50100));
    CHECK(!clean_exit::ends_game(0x406D1388u, 50000, 50100));  // a debugger's thread name
}

// ---- The built DLL -----------------------------------------------------------------------------------------------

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
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    GetTempPathW(MAX_PATH, path);
    _snwprintf(dir, MAX_PATH, L"%lssqf_test_%hs_%lu", path, name, GetCurrentProcessId());
    CreateDirectoryW(dir, nullptr);
    _snwprintf(path, MAX_PATH, L"%ls\\version.dll", dir);
    if (!CopyFileW(g_dll, path, FALSE)) return -1;
    _snwprintf(path, MAX_PATH, L"%ls\\DS2_StartQuitFixes.ini", dir);
    DeleteFileW(path);
    if (ini) {
        HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD w;
        WriteFile(f, ini, (DWORD)strlen(ini), &w, nullptr);
        CloseHandle(f);
    }
    _snwprintf(path, MAX_PATH, L"%ls\\DS2_StartQuitFixes.log", dir);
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

static void the_dll_forwards_every_version_function() {
    char log[4096];
    bool exists;
    CHECK(load_dll("forward", nullptr, log, sizeof log, &exists) == 0);
}

static void the_dll_logs_its_settings_and_changes_nothing_in_another_program() {
    char log[4096];
    bool exists;
    CHECK(load_dll("settings", nullptr, log, sizeof log, &exists) == 0);
    CHECK(strstr(log, "DS2 Start & Quit Fixes 1.0, ") != nullptr);
    CHECK(strstr(log, ": offline_start=1 clean_exit=1\n") != nullptr);
    CHECK(strstr(log, "not the supported game version (timestamp 6322ef1d); nothing changed\n") != nullptr);
}

static void the_dll_reads_offline_start_off() {
    char log[4096];
    bool exists;
    CHECK(load_dll("offlineoff", "[main]\r\noffline_start=0\r\n", log, sizeof log, &exists) == 0);
    CHECK(strstr(log, ": offline_start=0 clean_exit=1\n") != nullptr);
}

static void the_dll_reads_clean_exit_off() {
    char log[4096];
    bool exists;
    CHECK(load_dll("cleanoff", "[main]\r\nclean_exit=0\r\n", log, sizeof log, &exists) == 0);
    CHECK(strstr(log, ": offline_start=1 clean_exit=0\n") != nullptr);
}

static void the_dll_writes_no_log_with_log_0() {
    char log[4096];
    bool exists;
    CHECK(load_dll("nolog", "[main]\r\nlog=0\r\n", log, sizeof log, &exists) == 0);
    CHECK(!exists);
}

// ---- Running -----------------------------------------------------------------------------------------------------

struct Case {
    const char *name;
    void (*fn)();
};
#define CASE(f) {#f, f}

static const Case CASES[] = {
    CASE(offline_start_patches_a_made_up_image_of_the_game),
    CASE(offline_start_changes_nothing_where_the_login_code_differs),
    CASE(offline_start_keeps_the_notice_where_its_code_differs),
    CASE(offline_start_patches_the_real_game),
    CASE(a_crash_soon_after_the_window_closes_ends_the_game),
    CASE(a_crash_15_s_after_the_window_closes_doesnt),
    CASE(a_crash_during_play_doesnt),
    CASE(a_breakpoint_or_warning_doesnt),
    CASE(the_dll_forwards_every_version_function),
    CASE(the_dll_logs_its_settings_and_changes_nothing_in_another_program),
    CASE(the_dll_reads_offline_start_off),
    CASE(the_dll_reads_clean_exit_off),
    CASE(the_dll_writes_no_log_with_log_0),
};

int main() {
    int argc;
    wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argc == 3 && !wcscmp(argv[1], L"--host")) return host(argv[2]);
    static char names[64][96];
    int named = 0;
    for (int i = 1; i < argc; i++) {
        if (!wcscmp(argv[i], L"--dll") && i + 1 < argc) g_dll = argv[++i];
        else if (!wcscmp(argv[i], L"--exe") && i + 1 < argc) g_exe = argv[++i];
        else if (named < 64) snprintf(names[named++], sizeof names[0], "%ls", argv[i]);
    }
    int run = 0, cases_failed = 0;
    for (const Case &c : CASES) {
        bool want = !named;
        for (int i = 0; i < named; i++) want |= !strcmp(names[i], c.name);
        if (!want) continue;
        if (!g_dll && !strncmp(c.name, "the_dll_", 8)) {
            printf("skip  %s: no --dll given\n", c.name);
            continue;
        }
        g_case = c.name, g_case_failed = false, g_skipped = false;
        c.fn();
        run++;
        if (g_case_failed) cases_failed++;
        else if (!g_skipped) printf("ok    %s\n", c.name);
    }
    printf("%d cases, %d checks, %d failed\n", run, g_checks, cases_failed);
    return cases_failed || !run ? 1 : 0;
}
