// SPDX-License-Identifier: MIT

// skip_logos_test.cpp: tests of the logo skip's change (features/skip_logos.cpp)

#include "features/skip_logos.cpp"

#include "../fakes.h"

using namespace ds2;

// a logo's start on a page of made-up code: test rcx, rcx, then the jump taken where there is no logo to show
struct Logo {
    CodePage page;
    game::LogoCode code;
    explicit Logo(uint8_t jump = 0x74) {
        page.put(0x0d, "\x48\x85\xc9\x00\x69", 5);
        code.jump.at = page.put(0x10, &jump, 1);
        page.protect();
    }
};

static void every_logo_starts_as_one_with_nothing_to_show() {
    Logo logo;
    CHECK(skip_logos::apply(logo.code) == Patch::applied);
    CHECK(!memcmp(logo.page.base + 0x0d, "\x48\x85\xc9\xeb\x69", 5));
}

static void changes_nothing_where_the_jump_isnt_as_expected() {
    Logo logo(0x75);
    CHECK(skip_logos::apply(logo.code) == Patch::differs);
    CHECK(*logo.code.jump.at == 0x75);
}

static void leaves_a_skip_already_made_alone() {
    Logo logo(0xeb);
    CHECK(skip_logos::apply(logo.code) == Patch::already);
    CHECK(*logo.code.jump.at == 0xeb);
}

static void changes_nothing_where_the_logos_werent_found() {
    CHECK(skip_logos::apply(game::LogoCode{}) == Patch::differs);
}

static const modkit::test::Case CASES[] = {
    CASE(every_logo_starts_as_one_with_nothing_to_show),
    CASE(changes_nothing_where_the_jump_isnt_as_expected),
    CASE(leaves_a_skip_already_made_alone),
    CASE(changes_nothing_where_the_logos_werent_found),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
