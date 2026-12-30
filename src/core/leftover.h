// SPDX-License-Identifier: MIT

// leftover.h: finding DS2 Clean Launch 1.0 left in the game's folder
//
// 1.0 was installed as version.dll, which 1.1 doesn't replace. where something loads it (Mod Engine 0.1.16 does), both
// run: this one's changes come first and 1.0 finds them made, so nothing breaks, but the file should go.

#pragma once

#include <wchar.h>

namespace ds2 {

/// the version.dll in a folder is DS2 Clean Launch 1.0, not another mod's
/// @param folder ends in a backslash
bool has_leftover(const wchar_t *folder);

}  // namespace ds2
