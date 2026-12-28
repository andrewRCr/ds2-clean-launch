// SPDX-License-Identifier: MIT

// quit_fix_test.cpp: tests of the quit fix's rule and its hook (features/quit_fix.cpp)
//
//   quit_fix_test.exe [--exe <DarkSoulsII.exe>] [case ...]

#include "features/quit_fix.cpp"

#include "../fakes.h"
#include "arc-modkit/test.h"

using namespace ds2;

// a session manager, made up: its repository pointer at game::SM_REPOSITORY, and +0xc8 set by the stand-in destructor
struct SessionManager {
    alignas(16) uint8_t bytes[0x100] = {};
    uintptr_t &repository() { return *(uintptr_t *)(bytes + game::SM_REPOSITORY); }
};

constexpr uintptr_t VTABLE = 0x1411accc0u;

// a repository on a page of its own, starting with vt
static uintptr_t new_repository(uintptr_t vt) {
    auto *p = (uintptr_t *)VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    *p = vt;
    return (uintptr_t)p;
}

// the made-up delete, run as the game runs it on the session manager
static void run_delete(const Image &img, SessionManager *sm) {
    ((void (*)(uint8_t *))(img.base + RVA_SM_DELETE))(sm->bytes);
}

static void forgets_a_repository_whose_memory_is_gone() {
    SessionManager sm;
    sm.repository() = new_repository(VTABLE);
    VirtualFree((void *)sm.repository(), 0, MEM_RELEASE);
    CHECK(quit_fix::forget_dead_repository(sm.bytes, VTABLE));
    CHECK(sm.repository() == 0);
}

static void keeps_a_live_repository() {
    SessionManager sm;
    uintptr_t r = new_repository(VTABLE);
    sm.repository() = r;
    CHECK(!quit_fix::forget_dead_repository(sm.bytes, VTABLE));
    CHECK(sm.repository() == r);
    VirtualFree((void *)r, 0, MEM_RELEASE);
}

static void forgets_a_repository_that_holds_something_else() {
    SessionManager sm;
    uintptr_t r = new_repository(0x1411a4fe0u);  // another class's vtable, where memory was reused
    sm.repository() = r;
    CHECK(quit_fix::forget_dead_repository(sm.bytes, VTABLE));
    CHECK(sm.repository() == 0);
    VirtualFree((void *)r, 0, MEM_RELEASE);
}

static void leaves_a_session_manager_without_a_repository_alone() {
    SessionManager sm;
    CHECK(!quit_fix::forget_dead_repository(sm.bytes, VTABLE));
    CHECK(sm.repository() == 0);
}

static void hooks_a_made_up_image_of_the_game() {
    Image img;
    CHECK(quit_fix::apply(img.base) == Patch::applied);
    CHECK(img.base[game::RVA_SM_DELETE_CALL] == 0xe8);
    CHECK(memcmp(img.base + game::RVA_SM_DELETE_CALL, game::SM_DELETE_CALL, 5) != 0);
    uintptr_t vt = (uintptr_t)img.base + game::RVA_REPOSITORY_VTABLE;
    SessionManager dead, live;
    dead.repository() = new_repository(vt);
    VirtualFree((void *)dead.repository(), 0, MEM_RELEASE);
    run_delete(img, &dead);
    CHECK(dead.repository() == 0);
    CHECK(dead.bytes[0xc8] == 1);  // the game's destructor still ran
    uintptr_t r = new_repository(vt);
    live.repository() = r;
    run_delete(img, &live);
    CHECK(live.repository() == r);
    CHECK(live.bytes[0xc8] == 1);
    VirtualFree((void *)r, 0, MEM_RELEASE);
}

static void changes_nothing_where_the_code_differs() {
    Image img;
    img.base[game::RVA_SM_REPOSITORY_TEST + 3] = 0xc8;  // a test of another field
    CHECK(quit_fix::apply(img.base) == Patch::differs);
    CHECK(!memcmp(img.base + game::RVA_SM_DELETE_CALL, game::SM_DELETE_CALL, 5));
    Image other;
    other.base[game::RVA_SM_DELETE_CALL + 1] = 0x4d;  // the call already sent elsewhere
    CHECK(quit_fix::apply(other.base) == Patch::differs);
    CHECK(other.base[game::RVA_SM_DELETE_CALL + 1] == 0x4d);
}

static void hooks_the_real_game() {
    const char *exe = modkit::test::option("--exe");
    if (!exe) return modkit::test::skip("no --exe: the real code isn't checked");
    uint8_t *img = map_exe(exe);
    CHECK(img != nullptr);
    if (!img) return;
    CHECK(quit_fix::apply(img) == Patch::applied);
    CHECK(img[game::RVA_SM_DELETE_CALL] == 0xe8);
    CHECK(memcmp(img + game::RVA_SM_DELETE_CALL, game::SM_DELETE_CALL, 5) != 0);
    VirtualFree(img, 0, MEM_RELEASE);
}

static const modkit::test::Case CASES[] = {
    CASE(forgets_a_repository_whose_memory_is_gone),
    CASE(keeps_a_live_repository),
    CASE(forgets_a_repository_that_holds_something_else),
    CASE(leaves_a_session_manager_without_a_repository_alone),
    CASE(hooks_a_made_up_image_of_the_game),
    CASE(changes_nothing_where_the_code_differs),
    CASE(hooks_the_real_game),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
