// startquitfixes.c: DS2 Start & Quit Fixes for Dark Souls II: Scholar of the First Sin. Two fixes, each on or off in
// DS2_StartQuitFixes.ini beside the DLL:
//
// 1. Offline start (offline_start=1): the title screen never tries the game server, so there is no connecting wait and
//    no retry prompt, at launch or after quitting to the title. Two bytes of the game's code are changed in memory
//    before it runs; nothing is saved. The title's user-policy step (sub-state 0x37, which otherwise goes on to the
//    server login, 0x39) always takes its offline branch, and that branch goes straight to the title menu (0x47)
//    instead of first showing the offline notice (0x2a). Tested in game 2026-11-28: no prompt at launch or after
//    quitting to the title.
//
// 2. Clean exit (clean_exit=1): under Proton the game crashes while shutting down and leaves an error box that has to
//    be closed by hand. This ends the game cleanly at that crash instead. It does nothing until the game destroys its
//    window ("DarkSouls2"), which it does only when quitting, after its last save (measured 2026-11-28: the save
//    written 22 s before, nothing written after). For 15 s after that, the first access violation or other error
//    exception ends the process with exit code 0; the game had already crashed at that point (an access violation
//    250 ms after the window's WM_DESTROY, then a second one in its main loop, then the error box). Before the window
//    is destroyed nothing is caught, so a crash during play still shows as one.
//
// Loaded as version.dll from the game folder (Mod Engine's dinput8.dll imports VERSION.dll; under Proton the game
// needs WINEDLLOVERRIDES="version=n,b"); every version.dll call is passed to the system one. Both fixes apply only to
// the game build with exe timestamp 0x6322ef1d, and offline start only where the expected bytes are found. Log:
// DS2_StartQuitFixes.log beside the DLL (log=1), rewritten at each launch.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define VERSION "1.0-rc1"
#define EXPECT_TIMESTAMP 0x6322ef1du
#define MAIN_CLASS "DarkSouls2"
#define ARMED_MS 15000

// ---- version.dll forwarding: every export takes at most 8 integer or pointer arguments and none takes floats, so
// one generic 8-argument wrapper forwards each exactly (the Windows x64 convention passes them the same way).
typedef uint64_t (WINAPI *any_fn)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
static HMODULE g_real;
static FARPROC real_proc(const char *name) {
    if (!g_real) {
        wchar_t p[MAX_PATH];
        UINT n = GetSystemDirectoryW(p, MAX_PATH);
        if (!n || n > MAX_PATH - 20) return NULL;
        wcscpy(p + n, L"\\version.dll");
        g_real = LoadLibraryW(p);
    }
    return g_real ? GetProcAddress(g_real, name) : NULL;
}
#define FWD(name)                                                                                                    \
    uint64_t WINAPI p_##name(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f, uint64_t g,     \
                             uint64_t h) {                                                                           \
        static any_fn fn;                                                                                            \
        if (!fn) fn = (any_fn)(void *)real_proc(#name);                                                              \
        if (!fn) { SetLastError(ERROR_PROC_NOT_FOUND); return 0; }                                                   \
        return fn(a, b, c, d, e, f, g, h);                                                                           \
    }
FWD(GetFileVersionInfoA) FWD(GetFileVersionInfoByHandle) FWD(GetFileVersionInfoExA) FWD(GetFileVersionInfoExW)
FWD(GetFileVersionInfoSizeA) FWD(GetFileVersionInfoSizeExA) FWD(GetFileVersionInfoSizeExW) FWD(GetFileVersionInfoSizeW)
FWD(GetFileVersionInfoW) FWD(VerFindFileA) FWD(VerFindFileW) FWD(VerInstallFileA) FWD(VerInstallFileW)
FWD(VerLanguageNameA) FWD(VerLanguageNameW) FWD(VerQueryValueA) FWD(VerQueryValueW)

// ---- log
static HMODULE g_self;
static HANDLE g_log = INVALID_HANDLE_VALUE;
static CRITICAL_SECTION g_cs;

static void log_line(const char *fmt, ...) {
    char buf[512];
    SYSTEMTIME t;
    if (g_log == INVALID_HANDLE_VALUE) return;
    GetLocalTime(&t);
    int n = snprintf(buf, sizeof buf, "%02u:%02u:%02u.%03u ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list ap;
    va_start(ap, fmt);
    n += vsnprintf(buf + n, sizeof buf - n - 2, fmt, ap);
    va_end(ap);
    if (n > (int)sizeof buf - 2) n = sizeof buf - 2;
    buf[n++] = '\n';
    DWORD w;
    EnterCriticalSection(&g_cs);
    WriteFile(g_log, buf, (DWORD)n, &w, NULL);
    LeaveCriticalSection(&g_cs);
}

// ---- settings: DS2_StartQuitFixes.ini beside the DLL, read in DllMain (kernel32 only).
static int g_offline = 1, g_clean = 1, g_logon = 1;
static wchar_t g_dir[MAX_PATH];

static void read_settings(void) {
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(g_self, g_dir, MAX_PATH);
    while (n && g_dir[n - 1] != L'\\' && g_dir[n - 1] != L'/') n--;
    g_dir[n] = 0;
    _snwprintf(path, MAX_PATH, L"%lsDS2_StartQuitFixes.ini", g_dir);
    g_offline = GetPrivateProfileIntW(L"main", L"offline_start", 1, path) != 0;
    g_clean = GetPrivateProfileIntW(L"main", L"clean_exit", 1, path) != 0;
    g_logon = GetPrivateProfileIntW(L"main", L"log", 1, path) != 0;
}

// ---- offline start: applied in DllMain, before any of the game's code runs; the results are logged by the worker.
static int g_ts_ok, g_p1, g_p2; // -1: bytes not as expected; 0: not tried; 1: applied

static int patch(uint8_t *base, uint32_t check_rva, const uint8_t *expect, size_t n, uint32_t write_rva,
                 const uint8_t *with, size_t m) {
    DWORD old;
    if (memcmp(base + check_rva, expect, n)) return -1;
    if (!VirtualProtect(base + write_rva, m, PAGE_EXECUTE_READWRITE, &old)) return -1;
    memcpy(base + write_rva, with, m);
    VirtualProtect(base + write_rva, m, old, &old);
    FlushInstructionCache(GetCurrentProcess(), base + write_rva, m);
    return 1;
}

static void offline_start(void) {
    uint8_t *base = (uint8_t *)GetModuleHandleW(NULL);
    g_ts_ok = *(uint32_t *)(base + *(uint32_t *)(base + 0x3c) + 8) == EXPECT_TIMESTAMP;
    if (!g_ts_ok || !g_offline) return;
    // 0x37's update: cmp byte [rax+0x136e], 0 (the "play offline" flag); je -> nop nop, so result 3 always.
    static const uint8_t e1[] = {0x80, 0xb8, 0x6e, 0x13, 0x00, 0x00, 0x00, 0x74, 0x12}, w1[] = {0x90, 0x90};
    // 0x37's transitions: result 3 -> sub-state 0x2a (mov dword [rax+8], 0x2a); -> 0x47.
    static const uint8_t e2[] = {0xc7, 0x40, 0x08, 0x2a, 0x00, 0x00, 0x00}, w2[] = {0x47};
    g_p1 = patch(base, 0xf9070, e1, sizeof e1, 0xf9077, w1, sizeof w1);
    if (g_p1 == 1) g_p2 = patch(base, 0xf95a0, e2, sizeof e2, 0xf95a3, w2, sizeof w2);
}

// ---- the game's window and shutdown
static volatile HWND g_main;
static volatile ULONGLONG g_armed_at; // GetTickCount64 when the window got WM_DESTROY; 0 while playing

static int armed(void) {
    ULONGLONG a = g_armed_at;
    return a && GetTickCount64() - a < ARMED_MS;
}

static LRESULT CALLBACK h_callwnd(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        CWPSTRUCT *c = (CWPSTRUCT *)lp;
        if (c->message == WM_DESTROY && c->hwnd == g_main && g_main && !g_armed_at) {
            g_armed_at = GetTickCount64();
            log_line("the game's window is closing: quitting; a crash in the next %d s ends the game cleanly",
                     ARMED_MS / 1000);
        }
    }
    return CallNextHookEx(NULL, code, wp, lp);
}

static LONG WINAPI veh(EXCEPTION_POINTERS *ep) {
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (code < 0xC0000000u || !armed()) return EXCEPTION_CONTINUE_SEARCH;
    log_line("quit crash (exception %08lx at %p): ending the game", code, ep->ExceptionRecord->ExceptionAddress);
    if (g_log != INVALID_HANDLE_VALUE) FlushFileBuffers(g_log);
    TerminateProcess(GetCurrentProcess(), 0);
    return EXCEPTION_CONTINUE_SEARCH;
}

static BOOL CALLBACK find_main(HWND h, LPARAM lp) {
    DWORD pid = 0;
    char cls[64] = "";
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || !GetClassNameA(h, cls, sizeof cls) || strcmp(cls, MAIN_CLASS)) return TRUE;
    *(HWND *)lp = h;
    return FALSE;
}

static DWORD WINAPI worker(LPVOID unused) {
    (void)unused;
    wchar_t path[MAX_PATH];
    if (g_logon) {
        _snwprintf(path, MAX_PATH, L"%lsDS2_StartQuitFixes.log", g_dir);
        g_log = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    }
    SYSTEMTIME t;
    GetLocalTime(&t);
    log_line("DS2 Start & Quit Fixes %s, %04u-%02u-%02u: offline_start=%d clean_exit=%d", VERSION, t.wYear, t.wMonth,
             t.wDay, g_offline, g_clean);
    if (!g_ts_ok) {
        log_line("not the supported game version (timestamp 6322ef1d); nothing changed");
        return 0;
    }
    if (!g_offline) log_line("offline start: off");
    else log_line("offline start: %s; offline notice skipped: %s", g_p1 == 1 ? "on" : "game code differs; not applied",
                  g_p2 == 1 ? "yes" : g_p1 == 1 ? "no (code differs)" : "no");
    if (!g_clean) {
        log_line("clean exit: off");
        return 0;
    }
    if (!AddVectoredExceptionHandler(1, veh)) {
        log_line("clean exit: couldn't add the exception handler; not applied");
        return 0;
    }
    DWORD hooked_tid = 0;
    for (;;) {
        HWND h = NULL;
        EnumWindows(find_main, (LPARAM)&h);
        if (h && h != g_main) {
            DWORD tid = GetWindowThreadProcessId(h, NULL);
            if (g_armed_at) log_line("a new game window: not quitting after all");
            g_main = h, g_armed_at = 0;
            if (tid != hooked_tid) {
                if (SetWindowsHookExW(WH_CALLWNDPROC, h_callwnd, g_self, tid)) {
                    hooked_tid = tid;
                    log_line("clean exit: watching the game's window");
                } else {
                    log_line("clean exit: couldn't watch the game's window (error %lu); not applied", GetLastError());
                }
            }
        }
        Sleep(g_main ? 250 : 100);
    }
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = inst;
        DisableThreadLibraryCalls(inst);
        read_settings();
        offline_start();
        InitializeCriticalSection(&g_cs);
        HANDLE t = CreateThread(NULL, 0, worker, NULL, 0, NULL);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
