// SPDX-License-Identifier: MIT

// skip_logos.hpp: the game starts with no intro logos

#pragma once

#include "patch.hpp"

#include <stdint.h>

namespace skip_logos {

/// patch the title's logo step in the game's code at base, in memory only, where the game's code is exactly as
/// expected. call it before the game's code runs: from the DLL's entry point.
Patch apply(uint8_t *base);

}  // namespace skip_logos
