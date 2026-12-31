// SPDX-License-Identifier: MIT

// white_flash.cpp: the game's window starts out black, not white
//
// the game gives its window Windows' own window color as a background, which is white, and shows the window before it
// draws its first frame. modkit's window.h changes that background to black, through the exe's import table, which is
// plain data: none of the game's code changes.

#include "features/white_flash.h"

#include "arc-modkit/log.h"
#include "arc-modkit/window.h"

namespace ds2::white_flash {
namespace {

void on_black() { modkit::log::line(1, "the game's window starts out black"); }

}  // namespace

bool apply(uint8_t *base) { return modkit::window::start_black(base, on_black); }

}  // namespace ds2::white_flash
