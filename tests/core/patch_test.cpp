// SPDX-License-Identifier: MIT

// patch_test.cpp: tests of the one-place change and what it reports (core/patch.h)

#include "core/patch.h"

#include "../fakes.h"

using namespace ds2;

static constexpr uint8_t WAS[] = {0x74, 0x12};
static constexpr uint8_t NOW[] = {0x90, 0x90};

static void writes_over_the_games_code_and_protects_it_again() {
    CodePage page;
    uint8_t *at = page.put(0x10, "\x74\x12\xc7", 3);
    page.protect();
    CHECK(change_bytes(at, WAS, NOW) == Patch::applied);
    CHECK(!memcmp(at, "\x90\x90\xc7", 3));
    MEMORY_BASIC_INFORMATION mbi;
    VirtualQuery(at, &mbi, sizeof mbi);
    CHECK(mbi.Protect == PAGE_EXECUTE_READ);
}

static void says_a_change_is_already_made() {
    CodePage page;
    uint8_t *at = page.put(0x10, NOW, sizeof NOW);
    page.protect();
    CHECK(change_bytes(at, WAS, NOW) == Patch::already);
}

static void leaves_other_bytes_alone() {
    CodePage page;
    uint8_t *at = page.put(0x10, "\x74\x13", 2);
    page.protect();
    CHECK(change_bytes(at, WAS, NOW) == Patch::differs);
    CHECK(!memcmp(at, "\x74\x13", 2));
}

static void refuses_a_place_that_wasnt_found_or_cant_be_read() {
    CHECK(change_bytes(nullptr, WAS, NOW) == Patch::differs);
    CHECK(change_bytes((uint8_t *)0x10, WAS, NOW) == Patch::differs);
}

static void says_why_a_place_wasnt_found() {
    CHECK(!strcmp(patch_text(Patch::differs, "the login step has changed"), "the login step has changed"));
    CHECK(!strcmp(patch_text(Patch::differs, ""), "game code differs"));
    CHECK(!strcmp(patch_text(Patch::applied, ""), "applied"));
}

static const modkit::test::Case CASES[] = {
    CASE(writes_over_the_games_code_and_protects_it_again),
    CASE(says_a_change_is_already_made),
    CASE(leaves_other_bytes_alone),
    CASE(refuses_a_place_that_wasnt_found_or_cant_be_read),
    CASE(says_why_a_place_wasnt_found),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
