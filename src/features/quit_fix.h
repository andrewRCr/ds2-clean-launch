// SPDX-License-Identifier: MIT

// quit_fix.h: the game no longer crashes as it quits when Mod Engine blocks its network access (part of clean exit)

#pragma once

#include <stdint.h>

#include "core/game.h"
#include "core/patch.h"

namespace ds2::quit_fix {

/// clear the session manager's pointer to its repository if the repository's memory is gone or no longer holds a
/// repository, so that the game's destructor, which skips a null one, leaves it alone
/// @param pointer the session manager's pointer to its repository
/// @param repository_vtable the vtable a live repository starts with
/// @return true if it cleared the pointer
bool forget_dead_repository(uintptr_t *pointer, uintptr_t repository_vtable);

/// send the game's exit-time delete of its session manager through forget_dead_repository first
Patch apply(const game::QuitCode &code);

}  // namespace ds2::quit_fix
