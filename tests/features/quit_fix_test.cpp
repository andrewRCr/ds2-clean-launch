// SPDX-License-Identifier: MIT

// quit_fix_test.cpp: tests of the quit fix's rule and its hook (features/quit_fix.cpp)

#include "features/quit_fix.cpp"

#include "../fakes.h"

using namespace ds2;

static constexpr uint32_t REPOSITORY = 0xc0;             // where the session manager keeps its repository
static constexpr uintptr_t VTABLE = 0x1411accc0u;        // a live repository's
static constexpr uintptr_t OTHER_VTABLE = 0x1411a4fe0u;  // another class's, where memory was reused

// a session manager, made up; the stand-in destructor sets its byte at 0xc8
struct SessionManager {
    alignas(16) uint8_t bytes[0x100] = {};
    uintptr_t *repository() { return (uintptr_t *)(bytes + REPOSITORY); }
};

// a repository on a page of its own, starting with vt
static uintptr_t new_repository(uintptr_t vt) {
    auto *p = (uintptr_t *)VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    *p = vt;
    return (uintptr_t)p;
}

// ---- the rule -------------------------------------------------------------------------------------------------------

static void forgets_a_repository_whose_memory_is_gone() {
    SessionManager sm;
    *sm.repository() = new_repository(VTABLE);
    VirtualFree((void *)*sm.repository(), 0, MEM_RELEASE);
    CHECK(quit_fix::forget_dead_repository(sm.repository(), VTABLE));
    CHECK(*sm.repository() == 0);
}

static void keeps_a_live_repository() {
    SessionManager sm;
    uintptr_t r = new_repository(VTABLE);
    *sm.repository() = r;
    CHECK(!quit_fix::forget_dead_repository(sm.repository(), VTABLE));
    CHECK(*sm.repository() == r);
    VirtualFree((void *)r, 0, MEM_RELEASE);
}

static void forgets_a_repository_that_holds_something_else() {
    SessionManager sm;
    uintptr_t r = new_repository(OTHER_VTABLE);
    *sm.repository() = r;
    CHECK(quit_fix::forget_dead_repository(sm.repository(), VTABLE));
    CHECK(*sm.repository() == 0);
    VirtualFree((void *)r, 0, MEM_RELEASE);
}

static void leaves_a_session_manager_without_a_repository_alone() {
    SessionManager sm;
    CHECK(!quit_fix::forget_dead_repository(sm.repository(), VTABLE));
    CHECK(*sm.repository() == 0);
}

// ---- the hook -------------------------------------------------------------------------------------------------------

// the session manager's delete and destructor, made up. the delete, at 0: sub rsp, 0x28; the destructor's call; add
// rsp, 0x28; ret. the destructor, at 0x100: mov byte [rcx+0xc8], 1; ret, so a test sees that it ran
struct Delete {
    CodePage page;
    game::QuitCode code;
    Delete() {
        page.put(0, "\x48\x83\xec\x28", 4);
        code.call.at = page.put(4, "\xe8\xf7\x00\x00\x00", 5);
        page.put(9, "\x48\x83\xc4\x28\xc3", 5);
        code.destructor = (uintptr_t)page.put(0x100, "\xc6\x81\xc8\x00\x00\x00\x01\xc3", 8);
        code.repository_vtable = VTABLE;
        code.repository = REPOSITORY;
        page.protect();
    }
    void run(SessionManager *sm) const { ((void (*)(uint8_t *))page.base)(sm->bytes); }
};

static void the_made_up_delete_runs_unhooked() {
    Delete d;
    SessionManager sm;
    d.run(&sm);
    CHECK(sm.bytes[0xc8] == 1);
}

static void the_delete_skips_a_dead_repository_and_keeps_a_live_one() {
    Delete d;
    CHECK(quit_fix::apply(d.code) == Patch::applied);
    SessionManager dead, live;
    *dead.repository() = new_repository(VTABLE);
    VirtualFree((void *)*dead.repository(), 0, MEM_RELEASE);
    d.run(&dead);
    CHECK(*dead.repository() == 0);
    CHECK(dead.bytes[0xc8] == 1);  // the game's destructor still ran
    uintptr_t r = new_repository(VTABLE);
    *live.repository() = r;
    d.run(&live);
    CHECK(*live.repository() == r);
    CHECK(live.bytes[0xc8] == 1);
    VirtualFree((void *)r, 0, MEM_RELEASE);
}

static void changes_nothing_where_the_delete_wasnt_found() {
    CHECK(quit_fix::apply(game::QuitCode{}) == Patch::differs);
}

static const modkit::test::Case CASES[] = {
    CASE(forgets_a_repository_whose_memory_is_gone),
    CASE(keeps_a_live_repository),
    CASE(forgets_a_repository_that_holds_something_else),
    CASE(leaves_a_session_manager_without_a_repository_alone),
    CASE(the_made_up_delete_runs_unhooked),
    CASE(the_delete_skips_a_dead_repository_and_keeps_a_live_one),
    CASE(changes_nothing_where_the_delete_wasnt_found),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
