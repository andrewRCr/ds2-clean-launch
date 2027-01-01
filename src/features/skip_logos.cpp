// SPDX-License-Identifier: MIT

// skip_logos.cpp: the game starts with no intro logos
//
// the title screen shows its logos (Bandai Namco, FromSoftware, Havok) as three sub-states of one class,
// FeSubStateTitleLogo, each fading a logo in, holding it and fading it out, then going on to the next. the code that
// starts one first asks whether there is a logo to show, and if not reports it done without showing anything. one byte
// makes that jump unconditional, so no logo is ever shown, not even for the frame it would take to end one. nothing is
// saved: without the DLL the game behaves as before.

#include "features/skip_logos.h"

#include "core/game_patterns.h"

namespace ds2::skip_logos {

Patch apply(const game::LogoCode &code) {
    return change_bytes(code.jump.at, pat::kLogoJumpWas, pat::kLogoJumpNow);
}

}  // namespace ds2::skip_logos
