// SPDX-License-Identifier: MIT

// white_flash.h: the game's window starts out black, not white

#pragma once

#include <stdint.h>

namespace ds2::white_flash {

/// stand in for the exe's import of the call that registers its window. it has to run before the game makes its window:
/// call it from the DLL's entry point.
/// @param base the exe in memory
/// @return false if the exe has no such import, or it couldn't be changed
bool apply(uint8_t *base);

}  // namespace ds2::white_flash
