// SPDX-License-Identifier: MIT

// offline_start.h: the title screen never tries the game server

#pragma once

#include "core/game.h"
#include "core/patch.h"

namespace ds2::offline_start {

/// what apply() did
struct Result {
    Patch no_login = Patch::not_tried;   ///< sub-state 0x37 always takes its offline branch
    Patch no_notice = Patch::not_tried;  ///< and that branch goes straight to the title menu
};

/// change the title's user-policy step, in memory only; its table only if the step itself was changed or already was.
/// call it before the game's code runs: from the DLL's entry point.
Result apply(const game::OfflineCode &code);

}  // namespace ds2::offline_start
