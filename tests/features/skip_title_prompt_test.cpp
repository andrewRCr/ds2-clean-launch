// SPDX-License-Identifier: MIT

// skip_title_prompt_test.cpp: tests of the title prompt's changes (features/skip_title_prompt.cpp)
//
//   skip_title_prompt_test.exe [--exe <DarkSoulsII.exe>] [case ...]
//
// with --exe, the game's own title runs too, changed, on a made-up screen.

#include "features/skip_title_prompt.cpp"

#include "../fakes.h"

using namespace ds2;

// the four places on a page of made-up code: the jump taken while no button was pressed, the one taken while the title
// fades in, where a press takes hold of the button's sound, and the call that shows the text
struct Bytes {
    const char *jump, *shown, *sound, *text;
};
static constexpr Bytes GAME = {"\x0f\x84\x8b\x00\x00\x00", "\x74\x07", "\x48\x8d", "\x33\xd2"};
static constexpr Bytes CHANGED = {"\x66\x0f\x1f\x44\x00\x00", "\x90\x90", "\xeb\x0a", "\xb2\x01"};

struct Title {
    CodePage page;
    game::PromptCode code;
    explicit Title(const Bytes &b) {
        code.jump.at = page.put(0x12, b.jump, 6);
        code.shown = page.put(0x209, b.shown, 2);
        code.sound = page.put(0x68, b.sound, 2);
        code.text = page.put(0x104, b.text, 2);
        page.protect();
    }
    bool holds(const Bytes &b) const {
        return !memcmp(code.jump.at, b.jump, 6) && !memcmp(code.shown, b.shown, 2) &&
               !memcmp(code.sound, b.sound, 2) && !memcmp(code.text, b.text, 2);
    }
};

static void makes_every_change() {
    Title title(GAME);
    CHECK(skip_title_prompt::apply(title.code) == Patch::applied);
    CHECK(title.holds(CHANGED));
}

static void changes_nothing_where_one_place_isnt_as_expected() {
    for (int i = 0; i < 4; i++) {
        Bytes b = GAME;
        (i == 0 ? b.jump : i == 1 ? b.shown : i == 2 ? b.sound : b.text) = "\x0f\x85\x8b\x00\x00\x00";
        Title title(b);
        CHECK(skip_title_prompt::apply(title.code) == Patch::differs);
        CHECK(title.holds(b));
    }
}

static void leaves_a_skip_already_made_alone() {
    Title title(CHANGED);
    CHECK(skip_title_prompt::apply(title.code) == Patch::already);
    CHECK(title.holds(CHANGED));
}

static void changes_nothing_where_the_prompt_wasnt_found() {
    CHECK(skip_title_prompt::apply(game::PromptCode{}) == Patch::differs);
}

// ---- the real game --------------------------------------------------------------------------------------------------

// what the game's own code meets when it runs here: an object with a table of functions, the title, and what it plays
static int g_label, g_music, g_button, g_shown;
static void nothing(void *) {}
static int label(void *) { return g_label; }
static void *itself(void *item) { return item; }
static void show(void *, bool shown) { g_shown = shown; }
static bool no_press(void *) { return false; }
static void music(void *) { g_music++; }
// a sound that has started: its number, 8 bytes into what the caller has for it
static void *button_sound(void *, void *sound, void *, int) {
    g_button++;
    ((int32_t *)sound)[2] = 77;
    return sound;
}

// make the game's function at `at` jump to ours
static void stand_in(uint8_t *at, const void *ours) {
    const uint8_t jump[] = {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};  // mov rax, ours; jmp rax
    memcpy(at, jump, sizeof jump);
    memcpy(at + 2, &ours, 8);
}

// the game's own title, with a made-up screen and sound system: its update, run one frame at a time
struct RealTitle {
    uint8_t *img;
    const void *table[32] = {};
    void *item[1] = {table}, *shown[8] = {}, *node[8] = {}, *title[32] = {}, *menus[32] = {}, *sounds[32] = {};
    uint8_t system[16] = {};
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
        menus[16] = title, sounds[16] = system, system[8] = 1;
        void *const m = menus, *const s = sounds;
        memcpy(img + 0x160de10, &m, 8);
        memcpy(img + 0x16751f8, &s, 8);
        stand_in(img + 0xff420, (const void *)no_press);
        stand_in(img + 0xf3d00, (const void *)music);
        stand_in(img + 0xb05740, (const void *)button_sound);
        static constexpr uint32_t naming[] = {0x4a4820, 0x4a55f0, 0x4a4850};  // putting a sound's name together
        for (uint32_t at : naming) stand_in(img + at, (const void *)nothing);
        // the whole image: some of the game's code sits in a second section, past its data
        auto *nt = (IMAGE_NT_HEADERS64 *)(img + *(uint32_t *)(img + 0x3c));
        DWORD old;
        CHECK(VirtualProtect(img, nt->OptionalHeader.SizeOfImage, PAGE_EXECUTE_READWRITE, &old));
        state.result = 1;
        g_label = 0x66, g_music = g_button = 0;  // fading in
    }
    int32_t frame() {
        ((void (*)(void *, float))(img + 0xfed90))(&state, 1 / 30.0f);
        return state.result;
    }
    // the number of the button's sound, where the sub-state would hold it
    int32_t held() const { return *(const int32_t *)((const uint8_t *)&state + 0x40); }
};

static void the_games_own_title_goes_on_at_once() {
    uint8_t *img = real_game();
    if (!img) return;
    relocate(img);
    CHECK(skip_title_prompt::apply(game::find(img).prompt) == Patch::applied);
    RealTitle title(img);
    CHECK(title.frame() == 2 && g_music == 1 && g_button == 1);
    CHECK(!title.held());
    CHECK(title.frame() == 3 && title.frame() == 4);  // no sound of its own to wait for
    CHECK(title.frame() == 4 && g_music == 1 && g_button == 1);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void the_games_own_title_goes_on_without_sound() {
    uint8_t *img = real_game();
    if (!img) return;
    relocate(img);
    CHECK(skip_title_prompt::apply(game::find(img).prompt) == Patch::applied);
    RealTitle title(img);
    title.sounds[16] = nullptr;
    CHECK(title.frame() == 2 && title.frame() == 3 && title.frame() == 4);
    CHECK(g_music == 1 && !g_button);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void the_games_own_title_waits_while_there_is_none() {
    uint8_t *img = real_game();
    if (!img) return;
    relocate(img);
    CHECK(skip_title_prompt::apply(game::find(img).prompt) == Patch::applied);
    RealTitle title(img);
    title.title[1] = nullptr;
    CHECK(title.frame() == 1 && !g_music);
    title.title[1] = title.node;
    CHECK(title.frame() == 2 && g_music == 1);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void the_games_own_title_waits_without_the_changes() {
    uint8_t *img = real_game();
    if (!img) return;
    relocate(img);
    RealTitle title(img);
    CHECK(title.frame() == 1);
    g_label = 0x67;  // faded in
    CHECK(title.frame() == 1 && !g_music);
    stand_in(img + 0xff420, (const void *)itself);  // a button
    CHECK(title.frame() == 2 && g_music == 1 && g_button == 1 && title.held() == 77);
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
    CASE(makes_every_change),
    CASE(changes_nothing_where_one_place_isnt_as_expected),
    CASE(leaves_a_skip_already_made_alone),
    CASE(changes_nothing_where_the_prompt_wasnt_found),
    CASE(the_games_own_title_goes_on_at_once),
    CASE(the_games_own_title_goes_on_without_sound),
    CASE(the_games_own_title_waits_while_there_is_none),
    CASE(the_games_own_title_waits_without_the_changes),
    CASE(the_games_own_call_hides_what_it_is_told_to),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
