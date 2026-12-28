// SPDX-License-Identifier: MIT

// offline_start_test.cpp: tests of offline start's two patches (features/offline_start.cpp)
//
//   offline_start_test.exe [--exe <DarkSoulsII.exe>] [case ...]

#include "features/offline_start.cpp"

#include "../fakes.h"
#include "arc-modkit/check.h"
#include "arc-modkit/test.h"

using namespace ds2;

static bool patched(const uint8_t *base) {
    return base[game::RVA_POLICY_JUMP] == 0x90 && base[game::RVA_POLICY_JUMP + 1] == 0x90 &&
           base[game::RVA_OFFLINE_TARGET] == 0x47;
}

static void patches_a_made_up_image_of_the_game() {
    Image img;
    offline_start::Result r = offline_start::apply(img.base);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::applied);
    CHECK(patched(img.base));
    CHECK(!memcmp(img.base + game::RVA_POLICY_TEST, game::POLICY_TEST, 7));  // the test itself is left as it was
}

static void changes_nothing_where_the_login_code_differs() {
    Image img;
    img.base[game::RVA_POLICY_TEST + 2] = 0x6f;
    offline_start::Result r = offline_start::apply(img.base);
    CHECK(r.no_login == Patch::differs && r.no_notice == Patch::not_tried);
    CHECK(img.base[game::RVA_POLICY_JUMP] == 0x74 && img.base[game::RVA_OFFLINE_TARGET] == 0x2a);
}

static void keeps_the_notice_where_its_code_differs() {
    Image img;
    img.base[game::RVA_OFFLINE_NEXT + 3] = 0x2b;
    offline_start::Result r = offline_start::apply(img.base);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::differs);
    CHECK(img.base[game::RVA_OFFLINE_TARGET] == 0x2b);
}

static void leaves_a_game_already_patched_alone() {
    Image img;
    offline_start::apply(img.base);
    uint8_t before[16];
    memcpy(before, img.base + game::RVA_POLICY_TEST, sizeof before);
    offline_start::Result r = offline_start::apply(img.base);
    CHECK(r.no_login == Patch::already && r.no_notice == Patch::already);
    CHECK(patched(img.base));
    CHECK(!memcmp(before, img.base + game::RVA_POLICY_TEST, sizeof before));
}

static void patches_the_real_game() {
    const char *exe = modkit::test::option("--exe");
    if (!exe) return modkit::test::skip("no --exe: the real code isn't checked");
    uint8_t *img = map_exe(exe);
    CHECK(img != nullptr);
    if (!img) return;
    CHECK(modkit::pe_timestamp(img) == game::EXPECT_TIMESTAMP);
    offline_start::Result r = offline_start::apply(img);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::applied);
    CHECK(patched(img));
    VirtualFree(img, 0, MEM_RELEASE);
}

static const modkit::test::Case CASES[] = {
    CASE(patches_a_made_up_image_of_the_game),
    CASE(changes_nothing_where_the_login_code_differs),
    CASE(keeps_the_notice_where_its_code_differs),
    CASE(leaves_a_game_already_patched_alone),
    CASE(patches_the_real_game),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
