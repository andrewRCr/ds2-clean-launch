// SPDX-License-Identifier: MIT

// skip_logos.h: the game starts with no intro logos

#pragma once

#include "core/game.h"
#include "core/patch.h"

namespace ds2::skip_logos {

/// change the title's logo step, in memory only. call it before the game's code runs: from the DLL's entry point.
Patch apply(const game::LogoCode &code);

}  // namespace ds2::skip_logos
