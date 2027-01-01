// SPDX-License-Identifier: MIT

// skip_title_prompt.h: the title screen goes on to its menu without showing its prompt or waiting for a button

#pragma once

#include "core/game.h"
#include "core/patch.h"

namespace ds2::skip_title_prompt {

/// take the prompt and the wait for a button out of the title, in memory only: every change, or none. call it before the
/// game's code runs: from the DLL's entry point.
Patch apply(const game::PromptCode &code);

}  // namespace ds2::skip_title_prompt
