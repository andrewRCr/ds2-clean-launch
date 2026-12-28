// SPDX-License-Identifier: MIT

// offline_start_test.cpp: tests of offline start's two changes (features/offline_start.cpp)

#include "features/offline_start.cpp"

#include "../fakes.h"

using namespace ds2;

// the two places as the game has them, on a page of made-up code, and as found there
struct Title {
    CodePage page;
    game::OfflineCode code;
    explicit Title(uint8_t notice = 0x2a) {
        code.jump.at = page.put(0x37, "\x74\x12", 2);
        code.target.at = page.put(0x93, &notice, 1);
        code.title_menu = 0x47;
        page.protect();
    }
};

static void takes_the_offline_branch_straight_to_the_menu() {
    Title t;
    offline_start::Result r = offline_start::apply(t.code);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::applied);
    CHECK(!memcmp(t.code.jump.at, "\x90\x90", 2));
    CHECK(*t.code.target.at == 0x47);
}

static void changes_nothing_where_the_login_step_wasnt_found() {
    Title t;
    t.code.jump.at = nullptr;
    offline_start::Result r = offline_start::apply(t.code);
    CHECK(r.no_login == Patch::differs && r.no_notice == Patch::not_tried);
    CHECK(*t.code.target.at == 0x2a);
}

static void keeps_the_notice_where_its_number_isnt_as_expected() {
    Title t(0x2b);
    offline_start::Result r = offline_start::apply(t.code);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::differs);
    CHECK(*t.code.target.at == 0x2b);
}

static void leaves_changes_already_made_alone() {
    Title t;
    offline_start::apply(t.code);
    offline_start::Result r = offline_start::apply(t.code);
    CHECK(r.no_login == Patch::already && r.no_notice == Patch::already);
    CHECK(!memcmp(t.code.jump.at, "\x90\x90", 2) && *t.code.target.at == 0x47);
}

static const modkit::test::Case CASES[] = {
    CASE(takes_the_offline_branch_straight_to_the_menu),
    CASE(changes_nothing_where_the_login_step_wasnt_found),
    CASE(keeps_the_notice_where_its_number_isnt_as_expected),
    CASE(leaves_changes_already_made_alone),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
