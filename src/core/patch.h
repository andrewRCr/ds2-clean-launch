// SPDX-License-Identifier: MIT

// patch.h: change a few bytes of the game's code in memory, only where they are exactly as expected
//
// where the bytes are comes from game.h, which has checked the function around them. if the change is already there, as
// when another mod made the same one, it is left alone and said so, so applying a fix twice changes nothing.

#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "arc-modkit/mem.h"
#include "arc-modkit/patch.h"

namespace ds2 {

/// what became of one patch
enum class Patch {
    not_tried,  ///< not applied: it's off, or an earlier patch it depends on wasn't made
    differs,    ///< not applied: the game's code there isn't as expected, or wasn't found
    applied,    ///< applied
    already,    ///< not applied: the game's code there already holds the change
    failed,     ///< not applied: the memory couldn't be made writable, or a hook's couldn't be had
};

/// replace the n bytes `was` at `at` with `now`, 16 at most
/// @param at where, or null for a place that wasn't found
inline Patch change_bytes(uint8_t *at, const uint8_t *was, const uint8_t *now, size_t n) {
    uint8_t there[16];
    if (!at || n > sizeof there || !modkit::read(at, there, n)) return Patch::differs;
    if (!memcmp(there, now, n)) return Patch::already;
    if (memcmp(there, was, n)) return Patch::differs;
    return modkit::write_code(at, now, n) ? Patch::applied : Patch::failed;
}

/// the same for two arrays, their whole length
template <size_t N>
Patch change_bytes(uint8_t *at, const uint8_t (&was)[N], const uint8_t (&now)[N]) {
    return change_bytes(at, was, now, N);
}

/// a patch's outcome in the log's words
struct PatchText {
    char text[104];
    /// @param why what is wrong with the place, for one that wasn't found
    PatchText(Patch p, const char *why) {
        switch (p) {
        case Patch::applied: strcpy(text, "applied"); break;
        case Patch::already: strcpy(text, "already made (left as it was)"); break;
        case Patch::differs: snprintf(text, sizeof text, "not applied (%s)", *why ? why : "game code differs"); break;
        case Patch::failed: strcpy(text, "couldn't be made"); break;
        default: strcpy(text, "not tried");
        }
    }
};

}  // namespace ds2
