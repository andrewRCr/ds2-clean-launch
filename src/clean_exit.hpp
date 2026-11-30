// SPDX-License-Identifier: MIT

// clean_exit.hpp: when the game crashes while quitting, end it cleanly instead of leaving an error box.
#pragma once

#include <windows.h>

namespace clean_exit {

/// How long after the game's window is destroyed a crash ends the game, in milliseconds.
constexpr ULONGLONG ARMED_MS = 15000;

/// An exception with this code, at now, ends the game: an error exception (an access violation and the like, not a
/// warning or a breakpoint) within ARMED_MS of the game's window being destroyed.
/// @param armed_at GetTickCount64() when the game's window got WM_DESTROY; 0 while playing
inline bool ends_game(DWORD code, ULONGLONG armed_at, ULONGLONG now) {
    return code >= 0xC0000000u && armed_at && now - armed_at < ARMED_MS;
}

/// Add the exception handler, then watch the game's window from this thread for as long as the game runs. Returns
/// only if the handler can't be added.
/// @param self this DLL, for the window hook
void run(HMODULE self);

}  // namespace clean_exit
