// SPDX-License-Identifier: MIT

// skip_logos.cpp: the game starts with no intro logos, and no copyright warning on the editions that open with one
//
// the title screen shows its logos (Bandai Namco, FromSoftware, Havok) as three sub-states of one class,
// FeSubStateTitleLogo, each fading a logo in, holding it and fading it out, then going on to the next. the code that
// starts one first asks whether there is a logo to show, and if not reports it done without showing anything. one byte
// makes that jump unconditional, so no logo is ever shown, not even for the frame it would take to end one.
//
// before them comes FeSubStateWarningNoCopy, a notice in Japanese about copyright law, held for 3 seconds that no
// button shortens. its start asks the game for the number of its edition, and where that isn't 0 reports it done
// without showing anything. with the jump past that gone, every edition goes that way. the number itself stays as it
// is, since other code asks for it too.
//
// nothing is saved: without the DLL the game behaves as before.

#include "features/skip_logos.h"

#include "core/game_patterns.h"

namespace ds2::skip_logos {

Result apply(const game::LogoCode &logos, const game::WarningCode &warning) {
    Result r;
    r.no_logos = change_bytes(logos.jump.at, pat::kLogoJumpWas, pat::kLogoJumpNow);
    r.no_warning = change_bytes(warning.jump.at, pat::kWarningJumpWas, pat::kWarningJumpNow);
    return r;
}

}  // namespace ds2::skip_logos
