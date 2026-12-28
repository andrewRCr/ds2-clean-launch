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

/// replace the bytes `was` at `at` with `now`
/// @param at where, or null for a place that wasn't found
template <size_t N>
Patch change_bytes(uint8_t *at, const uint8_t (&was)[N], const uint8_t (&now)[N]) {
    uint8_t there[N];
    if (!at || !modkit::read(at, there, N)) return Patch::differs;
    if (!memcmp(there, now, N)) return Patch::already;
    if (memcmp(there, was, N)) return Patch::differs;
    return modkit::write_code(at, now, N) ? Patch::applied : Patch::failed;
}

/// a patch's outcome in the log's words
/// @param why what is wrong with the place, for one that wasn't found
inline const char *patch_text(Patch p, const char *why) {
    switch (p) {
    case Patch::applied: return "applied";
    case Patch::already: return "already made (left as it was)";
    case Patch::differs: return *why ? why : "game code differs";
    case Patch::failed: return "couldn't be made";
    default: return "not tried";
    }
}

}  // namespace ds2
