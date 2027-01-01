// SPDX-License-Identifier: MIT

// skip_title_prompt.cpp: the title screen goes on to its menu without waiting for a button
//
// before its menu the title waits in a sub-state of its own, FeSubStateTitleMain: once the title has come up, it asks
// each frame whether a button was pressed, and a jump passes over what a press does while none was. with the jump gone
// the first frame that would take a press acts as if there had been one: the game's own way on, its sound included. the
// same sub-state runs again after quitting to the title. nothing is saved: without the DLL the game behaves as before.

#include "features/skip_title_prompt.h"

#include "core/game_patterns.h"

namespace ds2::skip_title_prompt {

Patch apply(const game::PromptCode &code) {
    return change_bytes(code.jump.at, pat::kPromptJumpWas, pat::kPromptJumpNow);
}

}  // namespace ds2::skip_title_prompt
