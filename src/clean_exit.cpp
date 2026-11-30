// SPDX-License-Identifier: MIT

// clean_exit.cpp: when the game crashes while quitting, end it cleanly instead of leaving an error box.
//
// Measured under Proton 2026-11-28, with DS2LightingEngine's dxgi.dll: quitting saves, destroys the game's window and
// then crashes, with an access violation about 250 ms after the window's WM_DESTROY, a second one in the game's main
// loop, then an error box. The game has already saved by then (on the measured quit, 22 s before, and nothing after).
// So nothing is caught until the window gets WM_DESTROY, which happens only when quitting; for ARMED_MS after that,
// the first error exception ends the process with exit code 0. A crash during play still shows as one.
#define WIN32_LEAN_AND_MEAN
#include "clean_exit.hpp"

#include "game.hpp"
#include "modkit/log.hpp"

#include <string.h>

namespace clean_exit {
namespace {

volatile HWND g_main;          // the game's window, once found
volatile ULONGLONG g_armed_at;  // GetTickCount64() when it got WM_DESTROY; 0 while playing

// Every message sent to a window of the game's window thread, before the window gets it.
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

// First in line for every exception in the process. The log is written as each line comes (never queued), so the
// last line is in the file before the process ends. try_line, because the crash may have come while this same
// thread was writing a line: it then drops the line rather than wait forever for itself.
LONG WINAPI veh(EXCEPTION_POINTERS *ep) {
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (!ends_game(code, g_armed_at, GetTickCount64())) return EXCEPTION_CONTINUE_SEARCH;
    modkit::log::try_line(1, "quit crash (exception %08lx at %p): ending the game", code,
                          ep->ExceptionRecord->ExceptionAddress);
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

}  // namespace

void run(HMODULE self) {
    if (!AddVectoredExceptionHandler(1, veh)) {
        modkit::log::line(1, "clean exit: couldn't add the exception handler; not applied");
        return;
    }
    // The game makes its window after the DLL loads, and could make a new one; the hook follows whichever thread owns
    // the current one.
    DWORD hooked_tid = 0;
    for (;;) {
        HWND h = nullptr;
        EnumWindows(find_main, (LPARAM)&h);
        if (h && h != g_main) {
            DWORD tid = GetWindowThreadProcessId(h, nullptr);
            if (g_armed_at) modkit::log::line(1, "a new game window: not quitting after all");
            g_main = h;
            g_armed_at = 0;
            if (tid != hooked_tid) {
                if (SetWindowsHookExW(WH_CALLWNDPROC, h_callwnd, self, tid)) {
                    hooked_tid = tid;
                    modkit::log::line(1, "clean exit: watching the game's window");
                } else {
                    modkit::log::line(1, "clean exit: couldn't watch the game's window (error %lu); not applied",
                                      GetLastError());
                }
            }
        }
        Sleep(g_main ? 250 : 100);
    }
}

}  // namespace clean_exit
