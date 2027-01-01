// SPDX-License-Identifier: MIT

// skip_title_prompt.cpp: the title screen goes on to its menu without showing its prompt or waiting for a button
//
// before its menu the title waits in a sub-state of its own, FeSubStateTitleMain. it brings the title up, the prompt's
// text with it. once the title is there it asks each frame whether a button was pressed, and a jump passes over what a
// press does while none was. a press stops the title's music, starts the menu's, then plays the button's sound and waits
// for it to end.
//
// three changes: the text is hidden where it would be shown, with the game's own call; the jump is gone, so the first
// frame that would take a press goes on; and the sound is passed over, and the wait with it. the menu's music still
// starts. the same sub-state runs again after quitting to the title. nothing is saved: without the DLL the game behaves
// as before.

#include "features/skip_title_prompt.h"

#include "core/game_patterns.h"

namespace ds2::skip_title_prompt {

Patch apply(const game::PromptCode &code) {
    const auto made = [](Patch p) { return p == Patch::applied || p == Patch::already; };
    const Patch jump = change_bytes(code.jump.at, pat::kPromptJumpWas, pat::kPromptJumpNow);
    if (!made(jump)) return jump;
    const Patch sound = change_bytes(code.sound, pat::kPromptSoundWas, pat::kPromptSoundNow);
    const Patch text = made(sound) ? change_bytes(code.text, pat::kTitleTextWas, pat::kTitleTextNow) : sound;
    if (made(text)) return jump == text && sound == text ? text : Patch::applied;
    // all three or none, so the log says what the player sees
    if (sound == Patch::applied) change_bytes(code.sound, pat::kPromptSoundNow, pat::kPromptSoundWas);
    if (jump == Patch::applied) change_bytes(code.jump.at, pat::kPromptJumpNow, pat::kPromptJumpWas);
    return text;
}

}  // namespace ds2::skip_title_prompt
