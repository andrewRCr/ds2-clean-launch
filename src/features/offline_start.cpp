// SPDX-License-Identifier: MIT

// offline_start.cpp: the title screen never tries the game server
//
// on the way to the title menu the game passes sub-state 0x37, its user-policy step. if the player once declined the
// online terms it takes result 3, its offline branch, to 0x2a, a one-button notice that the game is offline, then the
// title menu (0x47). otherwise it goes on to the server login, 0x39, which shows a connecting window and, when the
// login fails, an error window or a two-choice window whose first choice retries it. every way into the login found
// in the game's code goes through 0x37 (directly, through 0x38, or through the retry), so three bytes changed there
// cover launching and quitting to the title alike. nothing is saved: without the DLL the game behaves as before.

#include "features/offline_start.h"

#include "core/game_patterns.h"

namespace ds2::offline_start {

Result apply(const game::OfflineCode &code) {
    Result r;
    r.no_login = change_bytes(code.jump.at, pat::kPolicyJumpWas, pat::kPolicyJumpNow);
    if (r.no_login == Patch::applied || r.no_login == Patch::already)
        r.no_notice = change_bytes(code.target.at, {pat::kOfflineNotice}, {code.title_menu});
    return r;
}

}  // namespace ds2::offline_start
