// SPDX-License-Identifier: MIT

// offline_start.h: the title screen never tries the game server, and the game itself is kept off the network

#pragma once

#include "core/game.h"
#include "core/patch.h"

#include <stdint.h>

namespace ds2::offline_start {

/// what apply() did
struct Result {
    Patch no_login = Patch::not_tried;   ///< sub-state 0x37 always takes its offline branch
    Patch no_notice = Patch::not_tried;  ///< and that branch goes straight to the title menu
};

/// change the title's user-policy step, in memory only; its table only if the step itself was changed or already was.
/// call it before the game's code runs: from the DLL's entry point.
Result apply(const game::OfflineCode &code);

/// refuse the game's own connections and name lookups, as if the network's cable were out; the first of each kind it
/// tries goes in the log. Steam's and other mods' connections are theirs. call it from the DLL's entry point.
/// @param exe the game in memory
/// @return nullptr, or the call that couldn't be refused
const char *block_network(uint8_t *exe);

}  // namespace ds2::offline_start
