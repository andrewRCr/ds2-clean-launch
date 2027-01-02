// SPDX-License-Identifier: MIT

// skip_logos_test.cpp: tests of the logo skip's changes (features/skip_logos.cpp)
//
//   skip_logos_test.exe [--exe <DarkSoulsII.exe>] [case ...]
//
// with --exe, the game's own start of the copyright warning runs too, as on an edition that shows it.

#include "features/skip_logos.cpp"

#include "../fakes.h"

using namespace ds2;

// on a page of made-up code, a logo's start: test rcx, rcx, then the jump taken where there is no logo to show; and the
// copyright warning's: test eax, eax, then the jump taken where the edition shows it
struct Opening {
    CodePage page;
    game::LogoCode logos;
    game::WarningCode warning;
    explicit Opening(const char *logo = "\x74", const char *shown = "\x74\x0d") {
        page.put(0x0d, "\x48\x85\xc9\x00\x69", 5);
        logos.jump.at = page.put(0x10, logo, 1);
        page.put(0x83, "\x85\xc0\x00\x00\xc7\x43\x10\x04", 8);
        warning.jump.at = page.put(0x85, shown, 2);
        page.protect();
    }
};

static void every_logo_starts_as_one_with_nothing_to_show() {
    Opening o;
    CHECK(skip_logos::apply(o.logos, o.warning).no_logos == Patch::applied);
    CHECK(!memcmp(o.page.base + 0x0d, "\x48\x85\xc9\xeb\x69", 5));
}

static void the_warning_starts_as_on_an_edition_without_it() {
    Opening o;
    CHECK(skip_logos::apply(o.logos, o.warning).no_warning == Patch::applied);
    CHECK(!memcmp(o.page.base + 0x83, "\x85\xc0\x90\x90\xc7\x43\x10\x04", 8));
}

static void changes_nothing_where_a_jump_isnt_as_expected() {
    Opening o("\x75", "\x75\x0d");
    const skip_logos::Result r = skip_logos::apply(o.logos, o.warning);
    CHECK(r.no_logos == Patch::differs && r.no_warning == Patch::differs);
    CHECK(*o.logos.jump.at == 0x75 && !memcmp(o.warning.jump.at, "\x75\x0d", 2));
}

static void leaves_a_skip_already_made_alone() {
    Opening o("\xeb", "\x90\x90");
    const skip_logos::Result r = skip_logos::apply(o.logos, o.warning);
    CHECK(r.no_logos == Patch::already && r.no_warning == Patch::already);
    CHECK(*o.logos.jump.at == 0xeb && !memcmp(o.warning.jump.at, "\x90\x90", 2));
}

static void each_part_goes_in_without_the_other() {
    Opening o, p;
    skip_logos::Result r = skip_logos::apply(game::LogoCode{}, o.warning);
    CHECK(r.no_logos == Patch::differs && r.no_warning == Patch::applied);
    r = skip_logos::apply(p.logos, game::WarningCode{});
    CHECK(r.no_logos == Patch::applied && r.no_warning == Patch::differs);
}

// ---- the real game --------------------------------------------------------------------------------------------------

// what the warning's start meets when it runs here: the game's number for its edition, and its picture, faded in
static int g_edition, g_fades;
static int edition(void *) { return g_edition; }
static void nothing(void *) {}
static void fade(void *, int, int, float) { g_fades++; }

// the game's own start of the warning, with a made-up app and title
struct RealWarning {
    uint8_t *img;
    const void *table[16] = {};
    void *app[1] = {table}, *title[32] = {}, *picture[1] = {};
    struct {
        const void *table;
        uint64_t flags;
        int32_t result;
        float shown_for;
    } state = {};
    explicit RealWarning(uint8_t *img) : img(img) {
        table[8] = (const void *)edition;
        title[30] = picture;
        void *const a = app, *const t = title;
        memcpy(img + 0x16751f8, &a, 8);
        memcpy(img + 0x160de10, &t, 8);
        stand_in(img + 0xafdb70, (const void *)nothing);
        stand_in(img + 0xafdb80, (const void *)fade);
        make_runnable(img);
    }
    // the result it starts with on the edition of that number
    int32_t start(int number) {
        g_edition = number, g_fades = 0, state.result = 0;
        ((void (*)(void *))(img + 0xfded0))(&state);
        return state.result;
    }
};

static void the_games_own_warning_never_shows() {
    uint8_t *img = real_game();
    if (!img) return;
    const game::Code code = game::find(img, EXE_BASE);
    CHECK(skip_logos::apply(code.logos, code.warning).no_warning == Patch::applied);
    RealWarning warning(img);
    CHECK(warning.start(0) == 4 && !g_fades);  // done, with nothing shown
    CHECK(warning.start(2) == 4 && !g_fades);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void the_games_own_warning_shows_without_the_change() {
    uint8_t *img = real_game();
    if (!img) return;
    RealWarning warning(img);
    CHECK(warning.start(0) == 1 && g_fades == 1);  // fading in
    CHECK(warning.start(2) == 4 && !g_fades);      // the edition tested has none
    VirtualFree(img, 0, MEM_RELEASE);
}

static const modkit::test::Case CASES[] = {
    CASE(every_logo_starts_as_one_with_nothing_to_show),
    CASE(the_warning_starts_as_on_an_edition_without_it),
    CASE(changes_nothing_where_a_jump_isnt_as_expected),
    CASE(leaves_a_skip_already_made_alone),
    CASE(each_part_goes_in_without_the_other),
    CASE(the_games_own_warning_never_shows),
    CASE(the_games_own_warning_shows_without_the_change),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
