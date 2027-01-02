// SPDX-License-Identifier: MIT

// main.cpp: DS2 Clean Launch for Dark Souls II: Scholar of the First Sin: the DLL's entry point, its settings
// and its log
//
// each fix is on or off in DS2_CleanLaunch.ini beside the DLL: offline start (offline_start.cpp), the logo skip
// (skip_logos.cpp), the skip of the title's prompt (skip_title_prompt.cpp), a window that starts out black
// (white_flash.cpp), and clean exit, which is two parts: the fix for the game's own crash at quit (quit_fix.cpp) and
// the catch for another mod's (clean_exit.cpp). game.cpp finds the game's code by its bytes, and a fix
// whose code is missing or changed is left out. offline start and the skips have to change the game's code before
// any of it runs, and the window's color has to change before the game makes its window, so the search and they run
// in the entry point itself, with no Windows calls but kernel32's, and the quit fix with them; the catch runs on the
// DLL's own thread. Ultimate ASI Loader loads the DLL that early because of the resource in early.rc. log:
// DS2_CleanLaunch.log beside the DLL (log=1), rewritten at each launch.

#define WIN32_LEAN_AND_MEAN
#include "arc-modkit/check.h"
#include "arc-modkit/ini.h"
#include "arc-modkit/log.h"
#include "arc-modkit/network.h"
#include "core/game.h"
#include "core/leftover.h"
#include "core/settings.h"
#include "features/clean_exit.h"
#include "features/offline_start.h"
#include "features/quit_fix.h"
#include "features/skip_logos.h"
#include "features/skip_title_prompt.h"
#include "features/white_flash.h"

#include <windows.h>
#include <wchar.h>

#define VERSION "1.2.1"

namespace ds2 {
namespace {

HMODULE g_self;
wchar_t g_dir[1024];      // the DLL's folder
bool g_found;             // g_dir was found: the settings and log sit there
Settings g_settings;
game::Code g_code;        // the game's code, as found
double g_search_ms;       // how long the search for it took
offline_start::Result g_offline;
const char *g_open;       // the way out that the network block left open, if any
skip_logos::Result g_logos;
Patch g_prompt = Patch::not_tried;
bool g_black;             // the game's window will start out black
Patch g_quit = Patch::not_tried;

// 1.0, left behind, writes the same log from a thread of its own. the file takes one writer at a time, and no thread
// runs before the entry points are done, so opened from there it is this DLL's.
void open_log() {
    wchar_t path[1100];
    _snwprintf(path, 1100, L"%lsDS2_CleanLaunch.log", g_dir);
    modkit::log::Options lo;
    lo.path = path;
    lo.level = g_found && g_settings.log ? 1 : 0;
    lo.clock = true;  // the time of day, to match against the save's
    modkit::log::open(lo);
}

// the block's line: what it holds back is tried through the game's own pointers, which sends nothing
void log_network() {
    const modkit::network::Refused r = modkit::network::refused(GetModuleHandleW(nullptr));
    if (!g_open && r.calls && r.refused == r.calls)
        modkit::log::line(1, "network block: applied (the game's own connections, %d of %d refused)", r.refused,
                          r.calls);
    else
        modkit::log::line(1, "network block: not applied (%s; %d of %d refused): the game may still reach the network",
                          g_open ? g_open : "changed by another mod", r.refused, r.calls);
}

DWORD WINAPI worker(LPVOID) {
    SYSTEMTIME t;
    GetLocalTime(&t);
    modkit::log::line(1, "DS2 Clean Launch %s, %04u-%02u-%02u: offline_start=%d skip_logos=%d no_white_flash=%d "
                      "clean_exit=%d skip_title_prompt=%d", VERSION, t.wYear, t.wMonth, t.wDay, g_settings.offline_start,
                      g_settings.skip_logos, g_settings.no_white_flash, g_settings.clean_exit,
                      g_settings.skip_title_prompt);
    wchar_t game_dir[1024];
    if (modkit::ini::module_dir(nullptr, game_dir, 1024) && has_leftover(game_dir))
        modkit::log::line(1, "DS2 Clean Launch 1.0 is still installed: delete version.dll from the game's Game folder");
    const uint32_t timestamp = modkit::pe_timestamp((const uint8_t *)GetModuleHandleW(nullptr));
    if (!g_code.any()) {
        modkit::log::line(1, "none of the game's code found (timestamp %08x; %s); nothing changed", timestamp,
                          g_code.offline.jump.why);
        return 0;
    }
    modkit::log::line(1, "game timestamp %08x%s, searched in %.1f ms", timestamp,
                      timestamp == game::KNOWN_TIMESTAMP ? "" : " (not the build tested)", g_search_ms);
    if (!g_settings.offline_start) modkit::log::line(1, "offline start: off");
    else modkit::log::line(1, "offline start: no server login %s; no offline notice %s",
                           PatchText(g_offline.no_login, g_code.offline.jump.why).text,
                           PatchText(g_offline.no_notice, g_code.offline.target.why).text);
    if (g_settings.offline_start) log_network();
    if (!g_settings.skip_logos) modkit::log::line(1, "skip logos: off");
    else modkit::log::line(1, "skip logos: no logos %s; no copyright warning %s",
                           PatchText(g_logos.no_logos, g_code.logos.jump.why).text,
                           PatchText(g_logos.no_warning, g_code.warning.jump.why).text);
    if (!g_settings.skip_title_prompt) modkit::log::line(1, "skip title prompt: off");
    else modkit::log::line(1, "skip title prompt: %s", PatchText(g_prompt, g_code.prompt.jump.why).text);
    if (!g_settings.no_white_flash) modkit::log::line(1, "no white flash: off");
    else modkit::log::line(1, "no white flash: %s",
                           g_black ? "applied" : "not applied (the call behind the game's window can't be changed)");
    if (!g_settings.clean_exit) {
        modkit::log::line(1, "clean exit: off");
        return 0;
    }
    modkit::log::line(1, "clean exit: quit fix %s", PatchText(g_quit, g_code.quit.call.why).text);
    clean_exit::run(g_self);
    return 0;
}

}  // namespace
}  // namespace ds2

extern "C" BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    using namespace ds2;
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = inst;
        DisableThreadLibraryCalls(inst);
        // if the DLL's folder can't be found (a path of 1,024 characters or more), the defaults apply and there is no
        // log, rather than reading or writing somewhere else
        wchar_t path[1100];
        g_found = modkit::ini::module_dir(inst, g_dir, 1024);
        _snwprintf(path, 1100, L"%lsDS2_CleanLaunch.ini", g_dir);
        if (g_found) g_settings = read_settings(path);
        open_log();
        LARGE_INTEGER frequency, start, end;
        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&start);
        auto *exe = (uint8_t *)GetModuleHandleW(nullptr);
        g_code = game::find(exe);
        QueryPerformanceCounter(&end);
        g_search_ms = (double)(end.QuadPart - start.QuadPart) * 1000.0 / (double)frequency.QuadPart;
        if (g_settings.offline_start) g_offline = offline_start::apply(g_code.offline);
        // only in the game: another program in its folder, such as another mod's launcher, keeps its network
        if (g_settings.offline_start && g_code.any()) g_open = offline_start::block_network(exe);
        if (g_settings.skip_logos) g_logos = skip_logos::apply(g_code.logos, g_code.warning);
        if (g_settings.skip_title_prompt) g_prompt = skip_title_prompt::apply(g_code.prompt);
        // only in the game: another program's window is left as it is
        if (g_settings.no_white_flash && g_code.any()) g_black = white_flash::apply(exe);
        if (g_settings.clean_exit) g_quit = quit_fix::apply(g_code.quit);
        HANDLE t = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
