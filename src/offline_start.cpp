// SPDX-License-Identifier: MIT

// offline_start.cpp: the title screen never tries the game server
//
// on the way to the title menu the game passes sub-state 0x37, its user-policy step. if the player once declined the
// online terms it takes result 3, its offline branch, to 0x2a, a one-button notice that the game is offline, then the
// title menu (0x47). otherwise it goes on to the server login, 0x39, which shows a connecting window and, when the
// login fails, an error window or a two-choice window whose first choice retries it. every way into the login found
// in the game's code goes through 0x37 (directly, through 0x38, or through the retry), so three bytes changed there
// cover launching and quitting to the title alike. nothing is saved: without the DLL the game behaves as before.

#define WIN32_LEAN_AND_MEAN
#include "offline_start.hpp"

#include "game.hpp"
#include "modkit/check.hpp"

#include <windows.h>
#include <string.h>

namespace offline_start {
namespace {

// write `with` at write_rva if the bytes at check_rva are `expect`
template <size_t N, size_t M>
Patch patch(uint8_t *base, uint32_t check_rva, const uint8_t (&expect)[N], uint32_t write_rva,
            const uint8_t (&with)[M]) {
    DWORD old;
    if (!modkit::bytes_at(base, check_rva, expect)) return Patch::differs;
    if (!VirtualProtect(base + write_rva, M, PAGE_EXECUTE_READWRITE, &old)) return Patch::differs;
    memcpy(base + write_rva, with, M);
    VirtualProtect(base + write_rva, M, old, &old);
    FlushInstructionCache(GetCurrentProcess(), base + write_rva, M);
    return Patch::applied;
}

}  // namespace

Result apply(uint8_t *base) {
    Result r = {Patch::not_tried, Patch::not_tried};
    r.no_login = patch(base, game::RVA_POLICY_TEST, game::POLICY_TEST, game::RVA_POLICY_JUMP, game::POLICY_JUMP_NOPS);
    if (r.no_login == Patch::applied)
        r.no_notice =
            patch(base, game::RVA_OFFLINE_NEXT, game::OFFLINE_NEXT, game::RVA_OFFLINE_TARGET, game::TITLE_MENU);
    return r;
}

}  // namespace offline_start
