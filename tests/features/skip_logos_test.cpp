// SPDX-License-Identifier: MIT

// skip_logos_test.cpp: tests of the logo skip's patch (features/skip_logos.cpp)
//
//   skip_logos_test.exe [--exe <DarkSoulsII.exe>] [case ...]

#include "features/skip_logos.cpp"

#include "../fakes.h"
#include "arc-modkit/test.h"

using namespace ds2;

static void patches_a_made_up_image_of_the_game() {
    Image img;
    CHECK(skip_logos::apply(img.base) == Patch::applied);
    CHECK(img.base[game::RVA_LOGO_RESULT] == 0x04);
    CHECK(!memcmp(img.base + game::RVA_LOGO_START, game::LOGO_START, 12));  // the fade-in's start is left as it was
    CHECK(!memcmp(img.base + game::RVA_LOGO_RESULT + 1, "\0\0\0", 3));
}

static void changes_nothing_where_the_code_differs() {
    Image img;
    img.base[game::RVA_LOGO_START + 3] = 0x67;  // the shown branch's animation, not the fade-in's
    CHECK(skip_logos::apply(img.base) == Patch::differs);
    CHECK(img.base[game::RVA_LOGO_RESULT] == 0x01);
}

static void leaves_a_skip_already_made_alone() {
    Image img;
    img.base[game::RVA_LOGO_RESULT] = 0x04;
    CHECK(skip_logos::apply(img.base) == Patch::already);
    CHECK(img.base[game::RVA_LOGO_RESULT] == 0x04);
}

static void patches_the_real_game() {
    const char *exe = modkit::test::option("--exe");
    if (!exe) return modkit::test::skip("no --exe: the real code isn't checked");
    uint8_t *img = map_exe(exe);
    CHECK(img != nullptr);
    if (!img) return;
    CHECK(skip_logos::apply(img) == Patch::applied);
    CHECK(img[game::RVA_LOGO_RESULT] == 0x04);
    VirtualFree(img, 0, MEM_RELEASE);
}

static const modkit::test::Case CASES[] = {
    CASE(patches_a_made_up_image_of_the_game),
    CASE(changes_nothing_where_the_code_differs),
    CASE(leaves_a_skip_already_made_alone),
    CASE(patches_the_real_game),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
