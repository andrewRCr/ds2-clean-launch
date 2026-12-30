// SPDX-License-Identifier: MIT

// clean_exit_test.cpp: tests of clean exit's rules: which exceptions end the game, and which windows are watched
// (features/clean_exit.cpp)

#include "features/clean_exit.cpp"

#include "arc-modkit/test.h"

using namespace ds2;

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

static void a_thrown_cpp_exception_doesnt() {
    CHECK(!clean_exit::ends_game(0xE06D7363u, 50000, 50640));  // MSVC's C++ throw, which the game may catch
    CHECK(!clean_exit::ends_game(0xE0434352u, 50000, 50640));  // .NET's
}

static void a_breakpoint_or_warning_doesnt() {
    CHECK(!clean_exit::ends_game(EXCEPTION_BREAKPOINT, 50000, 50100));
    CHECK(!clean_exit::ends_game(0x406D1388u, 50000, 50100));  // a debugger's thread name
}

static HWND new_window() {
    return CreateWindowExA(0, "STATIC", "", 0, 0, 0, 1, 1, HWND_MESSAGE, nullptr, nullptr, nullptr);
}

static void a_watched_window_arms_when_it_is_destroyed() {
    HWND h = new_window(), other = new_window();
    DWORD hooked = 0;
    CHECK(clean_exit::watch(h, GetModuleHandleW(nullptr), &hooked));
    CHECK(hooked == GetCurrentThreadId());
    DestroyWindow(other);
    CHECK(clean_exit::g_armed_at == 0);
    DestroyWindow(h);
    CHECK(clean_exit::g_armed_at != 0);
    clean_exit::g_main = nullptr;
    clean_exit::g_armed_at = 0;
}

static void a_window_that_has_gone_isnt_watched() {
    HWND h = new_window();
    DestroyWindow(h);
    DWORD hooked = 1;  // another thread, hooked earlier
    CHECK(!clean_exit::watch(h, GetModuleHandleW(nullptr), &hooked));
    CHECK(hooked == 1);
    CHECK(!clean_exit::g_main);
}

static const modkit::test::Case CASES[] = {
    CASE(a_crash_soon_after_the_window_closes_ends_the_game),
    CASE(a_crash_15_s_after_the_window_closes_doesnt),
    CASE(a_crash_during_play_doesnt),
    CASE(a_thrown_cpp_exception_doesnt),
    CASE(a_breakpoint_or_warning_doesnt),
    CASE(a_watched_window_arms_when_it_is_destroyed),
    CASE(a_window_that_has_gone_isnt_watched),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
