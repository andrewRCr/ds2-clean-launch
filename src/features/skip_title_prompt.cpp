// SPDX-License-Identifier: MIT

// skip_title_prompt.cpp: the title screen goes on to its menu without waiting for a button
//
// before its menu the title waits in a sub-state of its own, FeSubStateTitleMain. it starts the title's fade-in, and once
// that is over it asks each frame whether a button was pressed; a jump passes over what a press does while none was. a
// press stops the title's music, starts the menu's and plays the button's sound, and the menu comes only after that sound
// has ended.
//
// three changes: the fade-in isn't waited for; the jump is gone, so the first frame acts as if a button had been pressed;
// and the sub-state doesn't take hold of the button's sound, so it neither waits for its end nor cuts it off. the prompt's
// text shows as it does after any press, until the menu takes its place. the same sub-state runs again after quitting to
// the title. nothing is saved: without the DLL the game behaves as before.

#include "features/skip_title_prompt.h"

#include "core/game_patterns.h"

namespace ds2::skip_title_prompt {

Patch apply(const game::PromptCode &code) {
    const struct {
        uint8_t *at;
        const uint8_t *was, *now;
        size_t n;
    } changes[] = {
        {code.jump.at, pat::kPromptJumpWas, pat::kPromptJumpNow, sizeof pat::kPromptJumpWas},
        {code.shown, pat::kShownJumpWas, pat::kShownJumpNow, sizeof pat::kShownJumpWas},
        {code.sound, pat::kPromptSoundWas, pat::kPromptSoundNow, sizeof pat::kPromptSoundWas},
    };
    constexpr size_t n = sizeof changes / sizeof *changes;
    Patch made[n], all = Patch::already;
    for (size_t i = 0; i < n; i++) {
        made[i] = change_bytes(changes[i].at, changes[i].was, changes[i].now, changes[i].n);
        if (made[i] == Patch::applied) all = Patch::applied;
        if (made[i] == Patch::applied || made[i] == Patch::already) continue;
        // all or none, so the log says what the player sees
        for (size_t k = i; k-- > 0;)
            if (made[k] == Patch::applied) change_bytes(changes[k].at, changes[k].now, changes[k].was, changes[k].n);
        return made[i];
    }
    return all;
}

}  // namespace ds2::skip_title_prompt
