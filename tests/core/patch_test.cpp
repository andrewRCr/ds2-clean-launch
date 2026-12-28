// SPDX-License-Identifier: MIT

// patch_test.cpp: tests of the one-place patch and what it reports (core/patch.h)

#include "core/patch.h"

#include "arc-modkit/test.h"

using namespace ds2;

static constexpr uint8_t EXPECT[] = {0x80, 0xb8, 0x74, 0x12};
static constexpr uint8_t WITH[] = {0x90, 0x90};

// a page of read-only memory holding bytes at 0x10, as the game's code is
static uint8_t *page(const uint8_t (&bytes)[4]) {
    uint8_t *p = (uint8_t *)VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    memcpy(p + 0x10, bytes, sizeof bytes);
    DWORD old;
    VirtualProtect(p, 0x1000, PAGE_READONLY, &old);
    return p;
}

static void writes_over_read_only_memory_and_protects_it_again() {
    uint8_t *p = page(EXPECT);
    CHECK(patch_code(p, 0x10, EXPECT, 0x12, WITH) == Patch::applied);
    CHECK(!memcmp(p + 0x10, "\x80\xb8\x90\x90", 4));
    MEMORY_BASIC_INFORMATION mbi;
    VirtualQuery(p, &mbi, sizeof mbi);
    CHECK(mbi.Protect == PAGE_READONLY);
    VirtualFree(p, 0, MEM_RELEASE);
}

static void says_a_change_is_already_made() {
    uint8_t *p = page({0x80, 0xb8, 0x90, 0x90});
    CHECK(patch_code(p, 0x10, EXPECT, 0x12, WITH) == Patch::already);
    VirtualFree(p, 0, MEM_RELEASE);
}

static void leaves_other_bytes_alone() {
    uint8_t *p = page({0x80, 0xb9, 0x74, 0x12});
    CHECK(patch_code(p, 0x10, EXPECT, 0x12, WITH) == Patch::differs);
    CHECK(!memcmp(p + 0x10, "\x80\xb9\x74\x12", 4));
    VirtualFree(p, 0, MEM_RELEASE);
}

static void refuses_a_write_outside_the_bytes_checked() {
    uint8_t *p = page(EXPECT);
    CHECK(patch_code(p, 0x10, EXPECT, 0x13, WITH) == Patch::differs);
    CHECK(patch_code(p, 0x10, EXPECT, 0x0f, WITH) == Patch::differs);
    CHECK(!memcmp(p + 0x10, EXPECT, sizeof EXPECT));
    VirtualFree(p, 0, MEM_RELEASE);
}

static const modkit::test::Case CASES[] = {
    CASE(writes_over_read_only_memory_and_protects_it_again),
    CASE(says_a_change_is_already_made),
    CASE(leaves_other_bytes_alone),
    CASE(refuses_a_write_outside_the_bytes_checked),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
