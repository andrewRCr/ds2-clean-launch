// SPDX-License-Identifier: MIT

// skip_logos.cpp: the game starts with no intro logos
//
// the title screen shows its logos (Bandai Namco, FromSoftware, Havok) as three sub-states of one class,
// FeSubStateTitleLogo, each fading a logo in, holding it and fading it out, then going on to the next. one byte in the
// code that starts a logo makes it report itself done at once, so each logo ends as it starts, as when the player
// skips it with a button. nothing is saved: without the DLL the game behaves as before.

#include "features/skip_logos.h"

#include "core/game_patterns.h"

namespace ds2::skip_logos {

Patch apply(const game::LogoCode &code) { return change_bytes(code.result.at, {pat::kLogoFadingIn}, {code.done}); }

}  // namespace ds2::skip_logos
