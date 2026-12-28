// SPDX-License-Identifier: MIT

// quit_fix.h: the game no longer crashes as it quits when Mod Engine blocks its network access (part of clean exit)

#pragma once

#include "core/patch.h"

#include <stdint.h>

namespace ds2::quit_fix {

/// clear the session manager's pointer to its repository if the repository's memory is gone or no longer holds a
/// repository, so that the game's destructor, which skips a null one, leaves it alone
/// @param session_manager the game's DLNRD::SessionManager
/// @param repository_vtable the repository's vtable in this process: the exe's base plus game::RVA_REPOSITORY_VTABLE
/// @return true if it cleared the pointer
bool forget_dead_repository(uint8_t *session_manager, uintptr_t repository_vtable);

/// send the game's exit-time delete of its session manager through forget_dead_repository first, where the game's
/// code is exactly as expected
/// @param base the exe's base
Patch apply(uint8_t *base);

}  // namespace ds2::quit_fix
