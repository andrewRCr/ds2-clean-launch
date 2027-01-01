// SPDX-License-Identifier: MIT

// skip_title_prompt_test.cpp: tests of the title prompt's change (features/skip_title_prompt.cpp)

#include "features/skip_title_prompt.cpp"

#include "../fakes.h"

using namespace ds2;

// the title's wait on a page of made-up code: test al, al, then the jump taken while no button was pressed
struct Wait {
    CodePage page;
    game::PromptCode code;
    explicit Wait(const char *jump = "\x0f\x84\x8b\x00\x00\x00") {
        page.put(0x10, "\x84\xc0", 2);
        code.jump.at = page.put(0x12, jump, 6);
        page.put(0x18, "\x48\x8d\x4b\x18", 4);
        page.protect();
    }
};

static void goes_on_as_if_a_button_had_been_pressed() {
    Wait wait;
    CHECK(skip_title_prompt::apply(wait.code) == Patch::applied);
    CHECK(!memcmp(wait.page.base + 0x10, "\x84\xc0\x66\x0f\x1f\x44\x00\x00\x48\x8d\x4b\x18", 12));
}

static void changes_nothing_where_the_jump_isnt_as_expected() {
    Wait wait("\x0f\x85\x8b\x00\x00\x00");
    CHECK(skip_title_prompt::apply(wait.code) == Patch::differs);
    CHECK(wait.code.jump.at[1] == 0x85);
}

static void leaves_a_skip_already_made_alone() {
    Wait wait("\x66\x0f\x1f\x44\x00\x00");
    CHECK(skip_title_prompt::apply(wait.code) == Patch::already);
}

static void changes_nothing_where_the_prompt_wasnt_found() {
    CHECK(skip_title_prompt::apply(game::PromptCode{}) == Patch::differs);
}

static const modkit::test::Case CASES[] = {
    CASE(goes_on_as_if_a_button_had_been_pressed),
    CASE(changes_nothing_where_the_jump_isnt_as_expected),
    CASE(leaves_a_skip_already_made_alone),
    CASE(changes_nothing_where_the_prompt_wasnt_found),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
