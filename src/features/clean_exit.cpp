// SPDX-License-Identifier: MIT

// clean_exit.cpp: when another mod crashes while the game quits, end it cleanly instead of leaving an error box
//
// the game's own crash at quit is stopped by quit_fix.cpp. this is for a crash in another mod's code as the game shuts
// down: seen with DS2LightingEngine under Proton, a call to an address near zero from its dxgi.dll about 250 ms after
// the game's window gets WM_DESTROY, which leaves the game with an error box. the game has saved before its window
// goes, and saves nothing after. so nothing is caught until the window gets WM_DESTROY, which happens only when
// quitting; for ARMED_MS after that, the first system error ends the process with exit code 0. a C++ exception, such as
// the ones the game's graphics teardown throws and catches on Windows, is left to the game, and a crash during play
// still shows as one.

#define WIN32_LEAN_AND_MEAN
#include "features/clean_exit.h"

#include "arc-modkit/log.h"
#include "arc-modkit/mem.h"
#include "core/game.h"

#include <stdio.h>
#include <string.h>

namespace ds2::clean_exit {
namespace {

volatile HWND g_main;          // the game's window, once found
volatile ULONGLONG g_armed_at;  // GetTickCount64() when it got WM_DESTROY; 0 while playing
uintptr_t g_game, g_game_end;   // the exe's image, for faults logged as offsets into it
volatile LONG g_passed;         // exceptions logged as left to the game while quitting

// how many exceptions left to the game while quitting are logged
constexpr LONG PASSED_LOGGED = 4;

// every message sent to a window of the game's window thread, before the window gets it
LRESULT CALLBACK h_callwnd(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        const CWPSTRUCT *c = (const CWPSTRUCT *)lp;
        if (c->message == WM_DESTROY && g_main && c->hwnd == g_main && !g_armed_at) {
            g_armed_at = GetTickCount64();
            modkit::log::line(1, "the game's window is closing: quitting; a crash in the next %llu s ends the game "
                                 "cleanly",
                              ARMED_MS / 1000);
        }
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

// the PE header's SizeOfImage of the image at base, or 0 if it can't be read
uint32_t image_size(const uint8_t *base) {
    uint32_t pe = 0, size = 0;
    if (!modkit::read(base + 0x3c, &pe) || !modkit::read(base + pe + 0x50, &size)) return 0;
    return size;
}

// where an exception happened, as an offset into the exe when it's there. no loader calls, since the loader may hold
// its lock at a crash
void where_text(uintptr_t at, char *out, size_t n) {
    if (at >= g_game && at < g_game_end) snprintf(out, n, "DarkSoulsII.exe+%llx", (unsigned long long)(at - g_game));
    else snprintf(out, n, "%p", (void *)at);
}

// sees exceptions in the process before the game's own handlers. the log is written as each line comes (never
// queued), so the last line is in the file before the process ends. try_line, because the crash may have come while
// this same thread was writing a line: it then drops the line rather than wait forever for itself.
LONG WINAPI veh(EXCEPTION_POINTERS *ep) {
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    ULONGLONG armed_at = g_armed_at;
    if (!armed_at) return EXCEPTION_CONTINUE_SEARCH;
    char where[48];
    where_text((uintptr_t)ep->ExceptionRecord->ExceptionAddress, where, sizeof where);
    if (!ends_game(code, armed_at, GetTickCount64())) {
        if (code >= 0x80000000u && InterlockedIncrement(&g_passed) <= PASSED_LOGGED)
            modkit::log::try_line(1, "while quitting: exception %08lx at %s, left to the game", code, where);
        return EXCEPTION_CONTINUE_SEARCH;
    }
    modkit::log::try_line(1, "quit crash (exception %08lx at %s): ending the game", code, where);
    TerminateProcess(GetCurrentProcess(), 0);
    return EXCEPTION_CONTINUE_SEARCH;
}

BOOL CALLBACK find_main(HWND h, LPARAM lp) {
    DWORD pid = 0;
    char cls[64] = "";
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || !GetClassNameA(h, cls, sizeof cls) || strcmp(cls, game::MAIN_CLASS))
        return TRUE;
    *(HWND *)lp = h;
    return FALSE;
}

// watch a window of the game's just found: hook its thread, unless that is the one hooked already
// @return false if the window has gone since. a hook set for thread 0 would be one for every program's windows
bool watch(HWND h, HMODULE self, DWORD *hooked_tid) {
    DWORD pid = 0;
    const DWORD tid = GetWindowThreadProcessId(h, &pid);
    if (!tid || pid != GetCurrentProcessId()) return false;
    if (g_armed_at) modkit::log::line(1, "a new game window: not quitting after all");
    g_main = h;
    g_armed_at = 0;
    if (tid == *hooked_tid) return true;
    if (SetWindowsHookExW(WH_CALLWNDPROC, h_callwnd, self, tid)) {
        *hooked_tid = tid;
        modkit::log::line(1, "clean exit: watching the game's window");
    } else {
        modkit::log::line(1, "clean exit: couldn't watch the game's window (error %lu); not applied", GetLastError());
    }
    return true;
}

}  // namespace

void run(HMODULE self) {
    g_game = (uintptr_t)GetModuleHandleW(nullptr);
    g_game_end = g_game + image_size((const uint8_t *)g_game);
    if (!AddVectoredExceptionHandler(1, veh)) {
        modkit::log::line(1, "clean exit: couldn't add the exception handler; not applied");
        return;
    }
    // the game makes its window after the DLL loads, and could make a new one; the hook follows whichever thread owns
    // the current one
    DWORD hooked_tid = 0;
    for (;;) {
        HWND h = nullptr;
        EnumWindows(find_main, (LPARAM)&h);
        if (h && h != g_main) watch(h, self, &hooked_tid);
        Sleep(g_main ? 250 : 100);
    }
}

}  // namespace ds2::clean_exit
