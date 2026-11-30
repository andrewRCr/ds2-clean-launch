// SPDX-License-Identifier: MIT

// game.hpp: the one game build DS2 Start & Quit Fixes is made for: the code it patches and the window it watches.
//
// Dark Souls II: Scholar of the First Sin, the Steam build with PE timestamp 0x6322ef1d. Addresses are RVAs (offsets
// from the exe's base). The title screen runs a list of sub-states (FeSubState* classes in FeStateTitle's list), each
// with a number, an update that sets a result, and a table of which sub-state each result leads to. A game update
// touches only this file.
#pragma once

#include <stdint.h>

namespace game {

/// The supported build's PE timestamp.
constexpr uint32_t EXPECT_TIMESTAMP = 0x6322ef1du;

/// The class of the game's main window, which it destroys only when quitting.
constexpr char MAIN_CLASS[] = "DarkSouls2";

/// In sub-state 0x37's update (TitleUserPolicy): the test of a flag saved with the system data, the player having once
/// declined the online terms (cmp byte [rax+0x136e], 0), and the jump that skips the offline branch while it's 0.
constexpr uint32_t RVA_POLICY_TEST = 0xf9070u;
/// The bytes there.
constexpr uint8_t POLICY_TEST[] = {0x80, 0xb8, 0x6e, 0x13, 0x00, 0x00, 0x00, 0x74, 0x12};
/// That jump (je), 7 bytes in.
constexpr uint32_t RVA_POLICY_JUMP = 0xf9077u;
/// Two no-ops in its place: the step always takes result 3, its offline branch, and never goes on to the server login
/// (sub-state 0x39).
constexpr uint8_t POLICY_JUMP_NOPS[] = {0x90, 0x90};

/// In sub-state 0x37's transitions: result 3's target (mov dword [rax+8], 0x2a).
constexpr uint32_t RVA_OFFLINE_NEXT = 0xf95a0u;
/// The bytes there: the target is 0x2a, a one-button notice that the game is offline (FeSubStateOfflineModeWindow).
constexpr uint8_t OFFLINE_NEXT[] = {0xc7, 0x40, 0x08, 0x2a, 0x00, 0x00, 0x00};
/// The target's byte, 3 bytes in.
constexpr uint32_t RVA_OFFLINE_TARGET = 0xf95a3u;
/// 0x47, the title menu (TopMenu), in its place: the offline branch skips the notice.
constexpr uint8_t TITLE_MENU[] = {0x47};

}  // namespace game
