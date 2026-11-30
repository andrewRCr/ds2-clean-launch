// SPDX-License-Identifier: MIT

// offline_start.hpp: the title screen never tries the game server.
#pragma once

#include <stdint.h>

namespace offline_start {

/// What became of one patch.
enum class Patch {
    not_tried,  ///< not applied: an earlier patch wasn't
    differs,    ///< not applied: the game's code there isn't as expected
    applied,    ///< applied
};

/// What apply() did.
struct Result {
    Patch no_login;   ///< sub-state 0x37 always takes its offline branch
    Patch no_notice;  ///< and that branch goes straight to the title menu
};

/// Patch the title's user-policy step in the game's code at base, in memory only, each patch only where the game's
/// code is exactly as expected; the second only if the first was applied. Call it before the game's code runs: from
/// the DLL's entry point.
Result apply(uint8_t *base);

}  // namespace offline_start
