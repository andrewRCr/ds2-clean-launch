// SPDX-License-Identifier: MIT

// settings.h: DS2_CleanLaunch.ini, read once at start-up into one struct

#pragma once

#include <wchar.h>

namespace ds2 {

/// every setting, as read from the ini; the defaults are the shipped ini's
struct Settings {
    bool offline_start = true;   ///< [main] offline_start: the title screen skips the game server
    bool skip_logos = true;      ///< [main] skip_logos: no intro logos
    bool skip_title_prompt = false;  ///< [main] skip_title_prompt: no wait for a button at the title
    bool no_white_flash = true;  ///< [main] no_white_flash: the game's window starts out black
    bool clean_exit = true;      ///< [main] clean_exit: quitting to the desktop ends cleanly
    bool log = true;             ///< [main] log: write DS2_CleanLaunch.log
};

/// the settings in the ini at path; anything missing keeps its default
Settings read_settings(const wchar_t *path);

}  // namespace ds2
