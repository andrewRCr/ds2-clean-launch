// SPDX-License-Identifier: MIT

// game.h: the places in Dark Souls II: Scholar of the First Sin's code that the fixes change, found by their bytes
//
// the mod carries no addresses. find() looks for every pattern in game_patterns.h in one pass over the game's code,
// checks each function it changes or relies on whole, and reads the addresses and numbers it needs from the code it
// found; one read in more than one place has to agree. each fix's code is found on its own, so a part that is missing,
// found twice or changed leaves only the fix that needs it out, with the reason. everything that depends on the game's
// bytes is in game_patterns.h.

#pragma once

#include <stdint.h>

namespace ds2::game {

/// the PE timestamp of the Steam build these fixes were tested with, for the log alone
inline constexpr uint32_t KNOWN_TIMESTAMP = 0x6322ef1du;

/// the class of the game's main window, which it destroys only when quitting
inline constexpr char MAIN_CLASS[] = "DarkSouls2";

/// a place in the game's code, or why it can't be used
struct Place {
    uint8_t *at = nullptr;  ///< its first byte, or null if it wasn't found as expected
    char why[72] = {};      ///< then what is wrong
};

/// where the title screen decides whether to log in to the game's server
struct OfflineCode {
    Place jump;              ///< the jump past the offline branch
    Place target;            ///< the number of the sub-state that branch leads to, one byte: the offline notice's
    uint8_t title_menu = 0;  ///< the number the notice itself leads to, the title menu's
};

/// where a logo starts
struct LogoCode {
    Place jump;  ///< the jump taken where there is no logo to show, one byte
};

/// where the copyright warning that some editions open with starts
struct WarningCode {
    Place jump;  ///< the jump to showing it, taken on those editions, two bytes
};

/// where the title screen waits for a button. everything else is found with the jump
struct PromptCode {
    Place jump;                ///< the jump past what a press does, taken while there is none
    uint8_t *shown = nullptr;  ///< the jump that puts a press off while the title is still fading in
    uint8_t *sound = nullptr;  ///< where a press takes hold of the button's sound, to wait for its end
};

/// where the game deletes its session manager at exit
struct QuitCode {
    Place call;                       ///< the delete's call of the destructor
    uintptr_t destructor = 0;         ///< the destructor
    uintptr_t repository_vtable = 0;  ///< the vtable a live repository starts with
    uint32_t repository = 0;          ///< the offset of the session manager's pointer to its repository
};

/// everything the fixes need of the game's code
struct Code {
    OfflineCode offline;  ///< for offline start
    LogoCode logos;       ///< for the logo skip
    WarningCode warning;  ///< for the logo skip's other part
    PromptCode prompt;    ///< for the title prompt
    QuitCode quit;        ///< for the quit fix

    /// some of it was found: this is the game
    bool any() const {
        return offline.jump.at || logos.jump.at || warning.jump.at || prompt.jump.at || quit.call.at;
    }
};

/// find the code in the image at base. a game another copy of these fixes has already changed is found the same.
/// @param loaded_at the address the image's own pointers are relative to: base for a loaded module, or the address a
/// file mapped by hand was linked for
Code find(uint8_t *base, uint64_t loaded_at);

/// find the code in a loaded module
inline Code find(uint8_t *base) { return find(base, (uint64_t)base); }

}  // namespace ds2::game
