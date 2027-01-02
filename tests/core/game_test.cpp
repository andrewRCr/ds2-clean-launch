// SPDX-License-Identifier: MIT

// game_test.cpp: tests of finding the game's code (core/game.cpp)
//
//   game_test.exe [--exe <DarkSoulsII.exe>] [case ...]
//
// made-up images check what is refused and why. with --exe, the game's own exe is searched too: every place found where
// a disassembly of it has them, and one byte changed in each function leaves out only the fix that needs it.

#include "core/game.cpp"

#include "../fakes.h"
#include "arc-modkit/check.h"
#include "features/offline_start.h"
#include "features/quit_fix.h"
#include "features/skip_logos.h"
#include "features/skip_title_prompt.h"

using namespace ds2;

// ---- made-up images -------------------------------------------------------------------------------------------------

// an image with the headers of a 64-bit exe and two empty sections, .text at 0x1000 and .rdata at 0x3000
struct MadeUp {
    uint8_t *base;
    MadeUp() {
        base = (uint8_t *)VirtualAlloc(nullptr, 0x4000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        const uint32_t pe = 0x80;
        memcpy(base + 0x3c, &pe, 4);
        auto *nt = (IMAGE_NT_HEADERS64 *)(base + pe);
        nt->FileHeader.NumberOfSections = 2;
        nt->FileHeader.SizeOfOptionalHeader = sizeof nt->OptionalHeader;
        IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
        memcpy(s[0].Name, ".text", 6);
        s[0].VirtualAddress = 0x1000, s[0].Misc.VirtualSize = 0x2000;
        memcpy(s[1].Name, ".rdata", 7);
        s[1].VirtualAddress = 0x3000, s[1].Misc.VirtualSize = 0x1000;
    }
    ~MadeUp() { VirtualFree(base, 0, MEM_RELEASE); }
    // put a pattern's bytes at an RVA, its wildcards as zeros
    void put(uint32_t rva, const char *pattern) const {
        modkit::scan::Pattern p;
        modkit::scan::parse(pattern, &p);
        memcpy(base + rva, p.bytes, p.n);
    }
};

static void an_image_without_code_is_refused() {
    CodePage empty;
    game::Code c = game::find(empty.base);
    CHECK(!c.any());
    CHECK(!strcmp(c.offline.jump.why, "no code to search") && !strcmp(c.quit.call.why, "no code to search"));
}

static void code_that_isnt_there_is_said_to_be_missing() {
    MadeUp m;
    game::Code c = game::find(m.base);
    CHECK(!c.any());
    CHECK(!strcmp(c.offline.jump.why, "the title menu not found"));
    CHECK(!strcmp(c.offline.target.why, "the title menu not found"));
    CHECK(!strcmp(c.logos.jump.why, "the logos' table not found"));
    CHECK(!strcmp(c.warning.jump.why, "the copyright warning's table not found"));
    CHECK(!strcmp(c.prompt.jump.why, "the title's prompt not found"));
    CHECK(!strcmp(c.quit.call.why, "the session manager's destructor not found"));
}

static void code_found_twice_is_refused() {
    MadeUp m;
    m.put(0x1100, pat::kLogoNextAnchor);
    m.put(0x1400, pat::kLogoNextAnchor);
    CHECK(!strcmp(game::find(m.base).logos.jump.why, "the logos' table found 2 times"));
}

static void a_function_that_differs_is_refused() {
    MadeUp m;
    m.put(0x1100, pat::kLogoNextAnchor);
    CHECK(!strcmp(game::find(m.base).logos.jump.why, "the logos' table has changed"));
}

static void a_function_running_out_of_the_code_is_refused() {
    MadeUp m;
    m.put(0x2fe0, pat::kLogoNextAnchor);  // the anchor fits before the end, its function doesn't
    CHECK(!strcmp(game::find(m.base).logos.jump.why, "the logos' table runs out of the code"));
    m.put(0x1010, pat::kManagerDtorAnchor);  // closer to the start than the anchor sits in its function
    CHECK(!strcmp(game::find(m.base).quit.call.why, "the session manager's destructor runs out of the code"));
}

// ---- the real game --------------------------------------------------------------------------------------------------

static void finds_every_place_in_the_real_game() {
    uint8_t *img = real_game();
    if (!img) return;
    CHECK(modkit::pe_timestamp(img) == game::KNOWN_TIMESTAMP);
    game::Code c = game::find(img, EXE_BASE);
    CHECK(c.offline.jump.at == img + 0xf9077);
    CHECK(c.offline.target.at == img + 0xf95a3);
    CHECK(c.offline.title_menu == 0x47);
    CHECK(c.logos.jump.at == img + 0xfd990);
    CHECK(c.warning.jump.at == img + 0xfdee8);
    CHECK(c.prompt.jump.at == img + 0xfee72 && c.prompt.shown == img + 0xf3809);
    CHECK(c.prompt.sound == img + 0xfeec8);
    CHECK(c.quit.call.at == img + 0xa5b46f);
    CHECK(c.quit.destructor == (uintptr_t)img + 0xa5b2c0);
    CHECK(c.quit.repository_vtable == (uintptr_t)img + 0x11accc0);
    CHECK(c.quit.repository == 0xc0);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void finds_the_real_game_wherever_it_loads() {
    uint8_t *img = real_game();
    if (!img) return;
    CHECK((uint64_t)img != EXE_BASE);
    CHECK(relocate(img) > 0);
    game::Code c = game::find(img);
    CHECK(c.offline.jump.at == img + 0xf9077 && c.offline.target.at == img + 0xf95a3);
    CHECK(c.logos.jump.at == img + 0xfd990 && c.warning.jump.at == img + 0xfdee8);
    CHECK(c.prompt.jump.at == img + 0xfee72);
    CHECK(c.quit.call.at == img + 0xa5b46f && c.quit.destructor == (uintptr_t)img + 0xa5b2c0);
    CHECK(c.quit.repository_vtable == (uintptr_t)img + 0x11accc0);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void the_fixes_apply_to_the_real_game_once() {
    uint8_t *img = real_game();
    if (!img) return;
    game::Code c = game::find(img, EXE_BASE);
    offline_start::Result r = offline_start::apply(c.offline);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::applied);
    skip_logos::Result l = skip_logos::apply(c.logos, c.warning);
    CHECK(l.no_logos == Patch::applied && l.no_warning == Patch::applied);
    CHECK(skip_title_prompt::apply(c.prompt) == Patch::applied);
    CHECK(quit_fix::apply(c.quit) == Patch::applied);
    CHECK(!memcmp(img + 0xf9070, "\x80\xb8\x6e\x13\x00\x00\x00\x90\x90", 9));
    CHECK(!memcmp(img + 0xf95a0, "\xc7\x40\x08\x47\x00\x00\x00", 7));
    // past everything that shows a logo, to where the game sets done
    CHECK(!memcmp(img + 0xfd98d, "\x48\x85\xc9\xeb\x69", 5));
    CHECK(!memcmp(img + 0xfd992 + 0x69, "\xc7\x43\x20\x04\x00\x00\x00", 7));
    // from the question of which edition this is straight to where the game sets done
    CHECK(!memcmp(img + 0xfdee6, "\x85\xc0\x90\x90\xc7\x43\x10\x04\x00\x00\x00", 11));
    // from the button test straight into what a press does, and past what takes hold of the button's sound
    CHECK(!memcmp(img + 0xfee70, "\x84\xc0\x66\x0f\x1f\x44\x00\x00\x48\x8d\x4b\x18", 12));
    CHECK(!memcmp(img + 0xfeec8, "\xeb\x0a", 2));
    CHECK(!memcmp(img + 0xfeeca + 0x0a, "\x48\x8d\x4c\x24\x20\xe8", 6));
    CHECK(!memcmp(img + 0xf3807, "\x84\xc0\x90\x90\xb0\x01", 6));
    // a second copy of the mod finds the first's changes and leaves them, the delete's call aside
    c = game::find(img, EXE_BASE);
    r = offline_start::apply(c.offline);
    CHECK(r.no_login == Patch::already && r.no_notice == Patch::already);
    l = skip_logos::apply(c.logos, c.warning);
    CHECK(l.no_logos == Patch::already && l.no_warning == Patch::already);
    CHECK(skip_title_prompt::apply(c.prompt) == Patch::already);
    CHECK(!c.quit.call.at && !strcmp(c.quit.call.why, "the session manager's delete already goes elsewhere"));
    VirtualFree(img, 0, MEM_RELEASE);
}

static void a_changed_function_leaves_out_only_its_fix() {
    uint8_t *img = real_game();
    if (!img) return;
    // a byte in each function, and which places still have to be found with it changed
    static const struct {
        uint32_t rva;
        bool jump, target, logos, warning, prompt, quit;
        const char *what;
    } changes[] = {
        {0xf9045, false, true, true, true, true, true, "the login step"},
        {0xf9524, false, false, true, true, true, true, "the login step's table"},
        {0xf7ad7, false, false, true, true, true, true, "the offline notice"},
        {0xf7ae0, false, false, true, true, true, true, "where the offline notice leads"},
        {0xfd666, false, false, true, true, true, true, "the title menu"},
        {0xfd982, true, true, false, true, true, true, "the logos' start"},
        {0xfec5f, true, true, false, true, true, true, "the logos' update"},
        {0xfe0aa, true, true, false, true, true, true, "the logos' table"},
        {0xfded2, true, true, true, false, true, true, "the copyright warning's start"},
        {0xff372, true, true, true, false, true, true, "the copyright warning's update"},
        {0xfe7bb, true, true, true, false, true, true, "the copyright warning's table"},
        {0xfed95, true, true, true, true, false, true, "the title's prompt"},
        {0xf37f5, true, true, true, true, false, true, "the title's ready test"},
        {0xff43a, true, true, true, true, false, true, "the title's button test"},
        {0xfeec8, true, true, true, true, false, true, "what takes hold of the button's sound"},
        {0xa5b2c5, true, true, true, true, true, false, "the session manager's destructor"},
        {0xa5b474, true, true, true, true, true, false, "the session manager's delete"},
        {0xa6ea65, true, true, true, true, true, false, "the repository's constructor"},
        {0xa6eb15, true, true, true, true, true, false, "the repository's destructor"},
    };
    for (const auto &ch : changes) {
        img[ch.rva] ^= 0xff;
        game::Code c = game::find(img, EXE_BASE);
        modkit::test::check(!!c.offline.jump.at == ch.jump && !!c.offline.target.at == ch.target &&
                                !!c.logos.jump.at == ch.logos && !!c.warning.jump.at == ch.warning &&
                                !!c.prompt.jump.at == ch.prompt && !!c.quit.call.at == ch.quit,
                            ch.what);
        img[ch.rva] ^= 0xff;
    }
    VirtualFree(img, 0, MEM_RELEASE);
}

static void a_notice_that_leads_elsewhere_keeps_the_login() {
    uint8_t *img = real_game();
    if (!img) return;
    // the notice leads back to the login step, 0x37: sent to it, the title would go round between the two
    img[0xf7ae0] = 0x37 - 0x2a;
    game::Code c = game::find(img, EXE_BASE);
    CHECK(!c.offline.target.at && !strcmp(c.offline.target.why, "the title menu's number differs in two places"));
    offline_start::Result r = offline_start::apply(c.offline);
    CHECK(r.no_login == Patch::differs && r.no_notice == Patch::not_tried);
    CHECK(!memcmp(img + 0xf9077, "\x74\x12", 2) && img[0xf95a3] == 0x2a);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void an_offline_branch_leading_elsewhere_is_refused() {
    uint8_t *img = real_game();
    if (!img) return;
    // sub-state 0, with and without the menu's number to tell a change already made from any other
    img[0xf95a3] = 0;
    CHECK(!game::find(img, EXE_BASE).offline.jump.at);
    img[0xf7ad7] ^= 0xff;
    CHECK(!game::find(img, EXE_BASE).offline.jump.at);
    VirtualFree(img, 0, MEM_RELEASE);
}

static void a_different_call_target_doesnt_matter() {
    uint8_t *img = real_game();
    if (!img) return;
    img[0xf9536] ^= 0x10;  // the allocator's call in the login step's table
    img[0xfd994] ^= 0x10;  // a call in the logos' start
    img[0xfdf13] ^= 0x10;  // a call in the copyright warning's
    game::Code c = game::find(img, EXE_BASE);
    CHECK(c.offline.jump.at && c.offline.target.at && c.logos.jump.at && c.warning.jump.at);
    VirtualFree(img, 0, MEM_RELEASE);
}

static const modkit::test::Case CASES[] = {
    CASE(an_image_without_code_is_refused),
    CASE(code_that_isnt_there_is_said_to_be_missing),
    CASE(code_found_twice_is_refused),
    CASE(a_function_that_differs_is_refused),
    CASE(a_function_running_out_of_the_code_is_refused),
    CASE(finds_every_place_in_the_real_game),
    CASE(finds_the_real_game_wherever_it_loads),
    CASE(the_fixes_apply_to_the_real_game_once),
    CASE(a_changed_function_leaves_out_only_its_fix),
    CASE(a_notice_that_leads_elsewhere_keeps_the_login),
    CASE(an_offline_branch_leading_elsewhere_is_refused),
    CASE(a_different_call_target_doesnt_matter),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
