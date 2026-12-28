// SPDX-License-Identifier: MIT

// clean_exit.h: when the game crashes while quitting, end it cleanly instead of leaving an error box

#pragma once

#include <windows.h>

namespace ds2::clean_exit {

/// how long after the game's window is destroyed a crash ends the game, in milliseconds
constexpr ULONGLONG ARMED_MS = 15000;

/// an exception with this code, at now, ends the game: a system error (an access violation and the like) within
/// ARMED_MS of the game's window being destroyed. a code with the customer bit set, such as a thrown C++ exception
/// (e06d7363), is left to the game, which may catch it, as are warnings and breakpoints
/// @param armed_at GetTickCount64() when the game's window got WM_DESTROY; 0 while playing
inline bool ends_game(DWORD code, ULONGLONG armed_at, ULONGLONG now) {
    return (code & 0xE0000000u) == 0xC0000000u && armed_at && now - armed_at < ARMED_MS;
}

/// add the exception handler, then watch the game's window from this thread for as long as the game runs. returns
/// only if the handler can't be added.
/// @param self this DLL, for the window hook
void run(HMODULE self);

}  // namespace ds2::clean_exit
