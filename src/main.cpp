// SPDX-License-Identifier: MIT

// main.cpp: DS2 Start & Quit Fixes for Dark Souls II: Scholar of the First Sin: the DLL's entry point, its settings
// and its log
//
// two fixes, each on or off in DS2_StartQuitFixes.ini beside the DLL: offline start (offline_start.cpp) and clean exit
// (clean_exit.cpp). both apply only to the game build in game.hpp. offline start has to change the game's code before
// any of it runs, so it is applied in the entry point itself, with no Windows calls but kernel32's; everything else
// runs on the DLL's own thread. log: DS2_StartQuitFixes.log beside the DLL (log=1), rewritten at each launch.

#define WIN32_LEAN_AND_MEAN
#include "clean_exit.hpp"
#include "game.hpp"
#include "modkit/check.hpp"
#include "modkit/ini.hpp"
#include "modkit/log.hpp"
#include "offline_start.hpp"

#include <windows.h>
#include <wchar.h>

#define VERSION "1.0"

namespace {

// DS2_StartQuitFixes.ini
struct Settings {
    bool offline_start = true;  // offline_start=1
    bool clean_exit = true;     // clean_exit=1
    bool log = true;            // log=1
};

HMODULE g_self;
wchar_t g_dir[1024];      // the DLL's folder
bool g_found;             // g_dir was found: the settings and log sit there
Settings g_settings;
bool g_supported;         // the game build in game.hpp
offline_start::Result g_offline;

Settings read_settings(const wchar_t *path) {
    Settings s;
    s.offline_start = modkit::ini::get_int(path, L"main", L"offline_start", 1) != 0;
    s.clean_exit = modkit::ini::get_int(path, L"main", L"clean_exit", 1) != 0;
    s.log = modkit::ini::get_int(path, L"main", L"log", 1) != 0;
    return s;
}

const char *patch_text(offline_start::Patch p) {
    return p == offline_start::Patch::applied ? "applied" : p == offline_start::Patch::differs ? "game code differs"
                                                                                               : "not tried";
}

DWORD WINAPI worker(LPVOID) {
    wchar_t path[1100];
    _snwprintf(path, 1100, L"%lsDS2_StartQuitFixes.log", g_dir);
    modkit::log::Options lo;
    lo.path = path;
    lo.level = g_found && g_settings.log ? 1 : 0;
    lo.clock = true;  // the time of day, to match against the save's
    modkit::log::open(lo);
    SYSTEMTIME t;
    GetLocalTime(&t);
    modkit::log::line(1, "DS2 Start & Quit Fixes %s, %04u-%02u-%02u: offline_start=%d clean_exit=%d", VERSION,
                      t.wYear, t.wMonth, t.wDay, g_settings.offline_start, g_settings.clean_exit);
    if (!g_supported) {
        modkit::log::line(1, "not the supported game version (timestamp %08x); nothing changed",
                          game::EXPECT_TIMESTAMP);
        return 0;
    }
    if (!g_settings.offline_start) modkit::log::line(1, "offline start: off");
    else modkit::log::line(1, "offline start: no server login %s; no offline notice %s", patch_text(g_offline.no_login),
                           patch_text(g_offline.no_notice));
    if (!g_settings.clean_exit) {
        modkit::log::line(1, "clean exit: off");
        return 0;
    }
    clean_exit::run(g_self);
    return 0;
}

}  // namespace

extern "C" BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = inst;
        DisableThreadLibraryCalls(inst);
        // if the DLL's folder can't be found (a path of 1,024 characters or more), the defaults apply and there is no
        // log, rather than reading or writing somewhere else
        wchar_t path[1100];
        g_found = modkit::ini::module_dir(inst, g_dir, 1024);
        _snwprintf(path, 1100, L"%lsDS2_StartQuitFixes.ini", g_dir);
        if (g_found) g_settings = read_settings(path);
        uint8_t *base = (uint8_t *)GetModuleHandleW(nullptr);
        g_supported = modkit::pe_timestamp(base) == game::EXPECT_TIMESTAMP;
        if (g_supported && g_settings.offline_start) g_offline = offline_start::apply(base);
        HANDLE t = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
