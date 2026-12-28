// SPDX-License-Identifier: MIT

// offline_start.h: the title screen never tries the game server

#pragma once

#include "core/patch.h"

#include <stdint.h>

namespace ds2::offline_start {

/// what apply() did
struct Result {
    Patch no_login;   ///< sub-state 0x37 always takes its offline branch
    Patch no_notice;  ///< and that branch goes straight to the title menu
};

/// patch the title's user-policy step in the game's code at base, in memory only, each patch only where the game's
/// code is exactly as expected; the second only if the first was applied or already made. call it before the game's
/// code runs: from the DLL's entry point.
Result apply(uint8_t *base);

}  // namespace ds2::offline_start
