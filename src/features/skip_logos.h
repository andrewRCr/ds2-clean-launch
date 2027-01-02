// SPDX-License-Identifier: MIT

// skip_logos.h: the game starts with no intro logos, and no copyright warning on the editions that open with one

#pragma once

#include "core/game.h"
#include "core/patch.h"

namespace ds2::skip_logos {

/// what apply() did
struct Result {
    Patch no_logos = Patch::not_tried;    ///< the logos' step never has one to show
    Patch no_warning = Patch::not_tried;  ///< the copyright warning's step takes every edition for one without it
};

/// change the title's two steps, in memory only, each on its own: one that wasn't found leaves the other to go in. call
/// it before the game's code runs: from the DLL's entry point.
Result apply(const game::LogoCode &logos, const game::WarningCode &warning);

}  // namespace ds2::skip_logos
