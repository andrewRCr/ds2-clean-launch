// SPDX-License-Identifier: MIT

// skip_title_prompt_test.cpp: tests of the title prompt's changes (features/skip_title_prompt.cpp)
//
//   skip_title_prompt_test.exe [--exe <DarkSoulsII.exe>] [case ...]
//
// with --exe, the game's own title runs too, changed, on a made-up screen.

#include "features/skip_title_prompt.cpp"

#include "../fakes.h"

using namespace ds2;

// the three places on a page of made-up code: the jump taken while no button was pressed, the start of the button's
// sound, and the call that shows the text
struct Title {
    CodePage page;
    game::PromptCode code;
    explicit Title(const char *jump = "\x0f\x84\x8b\x00\x00\x00", const char *sound = "\x48\x8b\xf8\x48\x85\xc0",
                   const char *text = "\x33\xd2") {
        code.jump.at = page.put(0x12, jump, 6);
        code.sound = page.put(0x2e, sound, 6);
        code.text = page.put(0x104, text, 2);
        page.protect();
    }
    bool holds(const char *jump, const char *sound, const char *text) const {
        return !memcmp(code.jump.at, jump, 6) && !memcmp(code.sound, sound, 6) && !memcmp(code.text, text, 2);
    }
};

static void shows_no_text_needs_no_button_and_plays_no_sound() {
    Title title;
    CHECK(skip_title_prompt::apply(title.code) == Patch::applied);
    CHECK(title.holds("\x66\x0f\x1f\x44\x00\x00", "\xe9\x64\xff\xff\xff\x90", "\xb2\x01"));
}

static void changes_nothing_where_the_jump_isnt_as_expected() {
    Title title("\x0f\x85\x8b\x00\x00\x00");
    CHECK(skip_title_prompt::apply(title.code) == Patch::differs);
    CHECK(title.holds("\x0f\x85\x8b\x00\x00\x00", "\x48\x8b\xf8\x48\x85\xc0", "\x33\xd2"));
}

static void changes_nothing_where_the_sound_isnt_as_expected() {
    Title title("\x0f\x84\x8b\x00\x00\x00", "\x48\x8b\xf9\x48\x85\xc0");
    CHECK(skip_title_prompt::apply(title.code) == Patch::differs);
    CHECK(title.holds("\x0f\x84\x8b\x00\x00\x00", "\x48\x8b\xf9\x48\x85\xc0", "\x33\xd2"));
}

static void changes_nothing_where_the_text_isnt_as_expected() {
    Title title("\x0f\x84\x8b\x00\x00\x00", "\x48\x8b\xf8\x48\x85\xc0", "\x33\xc9");
    CHECK(skip_title_prompt::apply(title.code) == Patch::differs);
    CHECK(title.holds("\x0f\x84\x8b\x00\x00\x00", "\x48\x8b\xf8\x48\x85\xc0", "\x33\xc9"));
}

static void leaves_a_skip_already_made_alone() {
    Title title("\x66\x0f\x1f\x44\x00\x00", "\xe9\x64\xff\xff\xff\x90", "\xb2\x01");
    CHECK(skip_title_prompt::apply(title.code) == Patch::already);
}

static void changes_nothing_where_the_prompt_wasnt_found() {
    CHECK(skip_title_prompt::apply(game::PromptCode{}) == Patch::differs);
}

// ---- the real game --------------------------------------------------------------------------------------------------

// what the game's own code meets when it runs here: an object with a table of functions, the title, and what it shows
static int g_label, g_music, g_button, g_shown;
static void nothing(void *) {}
static int label(void *) { return g_label; }
static void *itself(void *item) { return item; }
static void show(void *, bool shown) { g_shown = shown; }
static bool no_press(void *) { return false; }
static void music(void *) { g_music++; }
static void *button_sound(void *, void *sound, void *, int) { return g_button++, sound; }

// make the game's function at `at` jump to ours
static void stand_in(uint8_t *at, const void *ours) {
    const uint8_t jump[] = {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};  // mov rax, ours; jmp rax
    memcpy(at, jump, sizeof jump);
    memcpy(at + 2, &ours, 8);
}

// the game's own title, with a made-up screen: its update, run one frame at a time
struct RealTitle {
    uint8_t *img;
    const void *table[32] = {};
    void *item[1] = {table}, *shown[8] = {}, *node[8] = {}, *title[32] = {}, *menus[32] = {}, *sounds[32] = {};
    struct {
        const void *table;
        uint64_t flags;
        int32_t result;
        uint8_t rest[0x60];
    } state = {};
    explicit RealTitle(uint8_t *img) : img(img) {
        table[0] = (const void *)itself, table[4] = (const void *)nothing;
        table[10] = (const void *)label, table[25] = (const void *)show;
        shown[6] = item, node[5] = shown;
        title[0] = table, title[1] = node;
        menus[16] = title;
        void *const m = menus, *const s = sounds;  // no sound system: what would be played isn't looked up
        memcpy(img + 0x160de10, &m, 8);
        memcpy(img + 0x16751f8, &s, 8);
        stand_in(img + 0xff420, (const void *)no_press);
        stand_in(img + 0xf3d00, (const void *)music);
        stand_in(img + 0xb05740, (const void *)button_sound);
        // the whole image: some of the game's code sits in a second section, past its data
        auto *nt = (IMAGE_NT_HEADERS64 *)(img + *(uint32_t *)(img + 0x3c));
        DWORD old;
        CHECK(VirtualProtect(img, nt->OptionalHeader.SizeOfImage, PAGE_EXECUTE_READWRITE, &old));
        state.result = 1;
        g_label = 0x66, g_music = g_button = 0;
    }
    int32_t frame() {
        ((void (*)(void *, float))(img + 0xfed90))(&state, 1 / 30.0f);
        return state.result;
    }
};

static void the_games_own_title_goes_on_once_it_is_there() {
    uint8_t *img = real_game();
    if (!img) return;
    relocate(img);
    CHECK(skip_title_prompt::apply(game::find(img).prompt) == Patch::applied);
    RealTitle title(img);
    CHECK(title.frame() == 1 && !g_music);  // still coming up
    g_label = 0x67;
    CHECK(title.frame() == 4);  // the end of a press's wait, in one frame
    CHECK(g_music == 1 && !g_button);
    CHECK(title.frame() == 4 && g_music == 1);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void the_games_own_title_waits_without_the_changes() {
    uint8_t *img = real_game();
    if (!img) return;
    relocate(img);
    RealTitle title(img);
    g_label = 0x67;
    CHECK(title.frame() == 1 && title.frame() == 1 && !g_music);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void the_games_own_call_hides_what_it_is_told_to() {
    uint8_t *img = real_game();
    if (!img) return;
    relocate(img);
    RealTitle title(img);
    void *at = title.item;
    auto *hide = (void (*)(void *, uint8_t))(img + 0x1e270);
    hide(&at, 0);
    CHECK(g_shown == 1);
    hide(&at, 1);
    CHECK(g_shown == 0);
    VirtualFree(img, 0, MEM_RELEASE);
}

static const modkit::test::Case CASES[] = {
    CASE(shows_no_text_needs_no_button_and_plays_no_sound),
    CASE(changes_nothing_where_the_jump_isnt_as_expected),
    CASE(changes_nothing_where_the_sound_isnt_as_expected),
    CASE(changes_nothing_where_the_text_isnt_as_expected),
    CASE(leaves_a_skip_already_made_alone),
    CASE(changes_nothing_where_the_prompt_wasnt_found),
    CASE(the_games_own_title_goes_on_once_it_is_there),
    CASE(the_games_own_title_waits_without_the_changes),
    CASE(the_games_own_call_hides_what_it_is_told_to),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
