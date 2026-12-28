// SPDX-License-Identifier: MIT

// skip_logos_test.cpp: tests of the logo skip's change (features/skip_logos.cpp)

#include "features/skip_logos.cpp"

#include "../fakes.h"

using namespace ds2;

// a logo's start on a page of made-up code: mov dword [rbx+0x20], result
struct Logo {
    CodePage page;
    game::LogoCode code;
    explicit Logo(uint8_t result = 0x01) {
        page.put(0x6e, "\xc7\x43\x20\x00\x00\x00\x00", 7);
        code.result.at = page.put(0x71, &result, 1);
        code.done = 0x04;
        page.protect();
    }
};

static void a_logo_ends_as_it_starts() {
    Logo logo;
    CHECK(skip_logos::apply(logo.code) == Patch::applied);
    CHECK(!memcmp(logo.page.base + 0x6e, "\xc7\x43\x20\x04\x00\x00\x00", 7));
}

static void changes_nothing_where_the_result_isnt_as_expected() {
    Logo logo(0x02);
    CHECK(skip_logos::apply(logo.code) == Patch::differs);
    CHECK(*logo.code.result.at == 0x02);
}

static void leaves_a_skip_already_made_alone() {
    Logo logo(0x04);
    CHECK(skip_logos::apply(logo.code) == Patch::already);
    CHECK(*logo.code.result.at == 0x04);
}

static void changes_nothing_where_the_logos_werent_found() {
    CHECK(skip_logos::apply(game::LogoCode{}) == Patch::differs);
}

static const modkit::test::Case CASES[] = {
    CASE(a_logo_ends_as_it_starts),
    CASE(changes_nothing_where_the_result_isnt_as_expected),
    CASE(leaves_a_skip_already_made_alone),
    CASE(changes_nothing_where_the_logos_werent_found),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
