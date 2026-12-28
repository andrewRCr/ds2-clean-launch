// SPDX-License-Identifier: MIT

// patch.h: change a few bytes of the game's code in memory, only where it is exactly as expected
//
// each patch checks a run of the game's bytes that holds the bytes it writes. if the run already holds them, as when
// another mod made the same change, it leaves it alone and says so, so applying a fix twice changes nothing.

#pragma once

#define WIN32_LEAN_AND_MEAN
#include "arc-modkit/check.h"

#include <windows.h>
#include <stdint.h>
#include <string.h>

namespace ds2 {

/// what became of one patch
enum class Patch {
    not_tried,  ///< not applied: it's off, or an earlier patch it depends on wasn't made
    differs,    ///< not applied: the game's code there isn't as expected
    applied,    ///< applied
    already,    ///< not applied: the game's code there already holds the change
    failed,     ///< not applied: the memory for a hook couldn't be had
};

/// write `with` at write_rva, inside the run checked at check_rva, if that run is `expect`
/// @return applied; already if the run is `expect` with `with` in place; else differs
template <size_t N, size_t M>
Patch patch_code(uint8_t *base, uint32_t check_rva, const uint8_t (&expect)[N], uint32_t write_rva,
                 const uint8_t (&with)[M]) {
    static_assert(M <= N, "the bytes written sit inside the bytes checked");
    if (write_rva < check_rva || write_rva - check_rva + M > N) return Patch::differs;
    uint8_t done[N];
    memcpy(done, expect, N);
    memcpy(done + (write_rva - check_rva), with, M);
    if (modkit::bytes_at(base, check_rva, done)) return Patch::already;
    if (!modkit::bytes_at(base, check_rva, expect)) return Patch::differs;
    DWORD old;
    if (!VirtualProtect(base + write_rva, M, PAGE_EXECUTE_READWRITE, &old)) return Patch::differs;
    memcpy(base + write_rva, with, M);
    VirtualProtect(base + write_rva, M, old, &old);
    FlushInstructionCache(GetCurrentProcess(), base + write_rva, M);
    return Patch::applied;
}

/// a patch's outcome in the log's words
inline const char *patch_text(Patch p) {
    switch (p) {
    case Patch::applied: return "applied";
    case Patch::already: return "already made (left as it was)";
    case Patch::differs: return "game code differs";
    case Patch::failed: return "couldn't be made";
    default: return "not tried";
    }
}

}  // namespace ds2
