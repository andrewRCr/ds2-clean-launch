// SPDX-License-Identifier: MIT

// skip_logos.h: the game starts with no intro logos

#pragma once

#include "core/patch.h"

#include <stdint.h>

namespace ds2::skip_logos {

/// patch the title's logo step in the game's code at base, in memory only, where the game's code is exactly as
/// expected. call it before the game's code runs: from the DLL's entry point.
Patch apply(uint8_t *base);

}  // namespace ds2::skip_logos
