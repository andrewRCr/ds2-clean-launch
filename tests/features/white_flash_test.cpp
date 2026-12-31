// SPDX-License-Identifier: MIT

// white_flash_test.cpp: tests of the window's background (features/white_flash.cpp), on this program's own import of
// RegisterClassExW and on the game's. which backgrounds change is tested in arc-modkit

#include "features/white_flash.cpp"

#include "../fakes.h"

using namespace ds2;

// register a class with a background as the game does, and read back the one it got
static HBRUSH background_of(const wchar_t *name, HBRUSH given) {
    WNDCLASSEXW c = {};
    c.cbSize = sizeof c;
    c.lpfnWndProc = DefWindowProcW;
    c.hInstance = GetModuleHandleW(nullptr);
    c.hbrBackground = given;
    c.lpszClassName = name;
    CHECK(RegisterClassExW(&c) != 0);
    CHECK(c.hbrBackground == given);  // the caller's own struct is left alone
    WNDCLASSEXW got = {};
    got.cbSize = sizeof got;
    CHECK(GetClassInfoExW(c.hInstance, name, &got));
    return got.hbrBackground;
}

static void a_white_window_becomes_black() {
    CHECK(background_of(L"before", (HBRUSH)(COLOR_WINDOW + 1)) == (HBRUSH)(COLOR_WINDOW + 1));
    CHECK(white_flash::apply((uint8_t *)GetModuleHandleW(nullptr)));
    CHECK(background_of(L"after", (HBRUSH)(COLOR_WINDOW + 1)) == (HBRUSH)GetStockObject(BLACK_BRUSH));
}

static void the_real_game_asks_for_a_white_window() {
    uint8_t *img = real_game();
    if (!img) return;
    // the call at 0x2eabeb goes through this pointer, and the background it gives is loaded from this constant
    CHECK((uint8_t *)modkit::import_slot(img, "user32.dll", "RegisterClassExW") == img + 0x1aae4a4);
    int32_t to_slot = 0;
    uint64_t background = 0;
    CHECK(img[0x2eabeb] == 0xff && img[0x2eabec] == 0x15 && modkit::read(img + 0x2eabed, &to_slot));
    CHECK(img + 0x2eabf1 + to_slot == img + 0x1aae4a4);
    CHECK(modkit::read(img + 0x10da930, &background) && background == COLOR_WINDOW + 1);
    VirtualFree(img, 0, MEM_RELEASE);
}

static const modkit::test::Case CASES[] = {
    CASE(a_white_window_becomes_black),
    CASE(the_real_game_asks_for_a_white_window),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
