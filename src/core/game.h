// SPDX-License-Identifier: MIT

// game.h: the one game build DS2 Clean Launch is made for: the code it patches and hooks, and the window it
// watches
//
// Dark Souls II: Scholar of the First Sin, the Steam build with PE timestamp 0x6322ef1d. addresses are RVAs (offsets
// from the exe's base). the title screen runs a list of sub-states (FeSubState* classes in FeStateTitle's list), each
// with a number, an update that sets a result, and a table of which sub-state each result leads to. a game update
// touches only this file.

#pragma once

#include <stdint.h>

namespace ds2::game {

/// the supported build's PE timestamp
constexpr uint32_t EXPECT_TIMESTAMP = 0x6322ef1du;

/// the class of the game's main window, which it destroys only when quitting
constexpr char MAIN_CLASS[] = "DarkSouls2";

/// in sub-state 0x37's update (TitleUserPolicy): the test of a flag saved with the system data, the player having once
/// declined the online terms (cmp byte [rax+0x136e], 0), and the jump that skips the offline branch while it's 0
constexpr uint32_t RVA_POLICY_TEST = 0xf9070u;
/// the bytes there
constexpr uint8_t POLICY_TEST[] = {0x80, 0xb8, 0x6e, 0x13, 0x00, 0x00, 0x00, 0x74, 0x12};
/// that jump (je), 7 bytes in
constexpr uint32_t RVA_POLICY_JUMP = 0xf9077u;
/// two no-ops in its place: the step always takes result 3, its offline branch, and never goes on to the server login
/// (sub-state 0x39)
constexpr uint8_t POLICY_JUMP_NOPS[] = {0x90, 0x90};

/// in sub-state 0x37's transitions: result 3's target (mov dword [rax+8], 0x2a)
constexpr uint32_t RVA_OFFLINE_NEXT = 0xf95a0u;
/// the bytes there: the target is 0x2a, a one-button notice that the game is offline (FeSubStateOfflineModeWindow)
constexpr uint8_t OFFLINE_NEXT[] = {0xc7, 0x40, 0x08, 0x2a, 0x00, 0x00, 0x00};
/// the target's byte, 3 bytes in
constexpr uint32_t RVA_OFFLINE_TARGET = 0xf95a3u;
/// 0x47, the title menu (TopMenu), in its place: the offline branch skips the notice
constexpr uint8_t TITLE_MENU[] = {0x47};

/// in the title's logo step (FeSubStateTitleLogo; sub-states 0x13, 0x14 and 0x15 show the three logos), the code that
/// starts a logo: its fade-in (lea edx, [r8+0x66]; call) and the step's result 1, fading in (mov dword [rbx+0x20], 1).
/// each frame the step moves 1 to 2 (shown), 3 (fading out) and 4, done, which its one transition takes to the next
/// sub-state
constexpr uint32_t RVA_LOGO_START = 0xfd9e5u;
/// the bytes there
constexpr uint8_t LOGO_START[] = {0x41, 0x8d, 0x50, 0x66, 0xe8, 0x92, 0x01, 0xa0,
                                  0x00, 0xc7, 0x43, 0x20, 0x01, 0x00, 0x00, 0x00};
/// the result's value, 12 bytes in
constexpr uint32_t RVA_LOGO_RESULT = 0xfd9f1u;
/// 4, done, in its place: each logo ends as it starts. a button press during a logo ends it the same way, with result
/// 4; the game's flag for that is set only there, so a logo never starts by the other branch, shown in full
constexpr uint8_t LOGO_DONE[] = {0x04};

/// in DLNRD::SessionManager's scalar deleting destructor, which the game runs on its one session manager, a static
/// object, at exit: the call of the destructor itself (call rel32 to RVA_SM_DTOR)
constexpr uint32_t RVA_SM_DELETE_CALL = 0xa5b46fu;
/// the bytes there
constexpr uint8_t SM_DELETE_CALL[] = {0xe8, 0x4c, 0xfe, 0xff, 0xff};
/// the destructor
constexpr uint32_t RVA_SM_DTOR = 0xa5b2c0u;
/// in the destructor: the test that skips the repository's delete when the session manager holds none
/// (cmp [rbx+0xc0], rbp, with rbp 0; je)
constexpr uint32_t RVA_SM_REPOSITORY_TEST = 0xa5b3b9u;
/// the bytes there
constexpr uint8_t SM_REPOSITORY_TEST[] = {0x48, 0x39, 0xab, 0xc0, 0x00, 0x00, 0x00, 0x74, 0x33};
/// the session manager's pointer to its repository (DLNRD::SessionManagerRepository), at this offset
constexpr uint32_t SM_REPOSITORY = 0xc0u;
/// the repository's vtable, the first 8 bytes of a live repository
constexpr uint32_t RVA_REPOSITORY_VTABLE = 0x11accc0u;

}  // namespace ds2::game
