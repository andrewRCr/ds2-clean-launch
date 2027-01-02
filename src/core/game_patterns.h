// SPDX-License-Identifier: MIT

// game_patterns.h: byte patterns and whole-function hashes for Dark Souls II: Scholar of the First Sin (Steam)
//
// each anchor is a short pattern that occurs once in the game's code, with ?? for call targets, the addresses of
// globals and the bytes this mod changes, so a game another copy of these fixes has already changed is still found.
// each function the mod changes or relies on is also checked whole by a hash (modkit::scan::masked_hash) that leaves
// out its call targets and the addresses of globals, at the offsets listed. the comments give the RVAs in the 2022
// Steam build (PE timestamp 0x6322ef1d), for reading along in a disassembly; the mod uses none of them.
//
// the title screen runs a list of sub-states (FeSubState* classes in FeStateTitle's list), each with a number, an
// update that sets a result, and a table of which sub-state each result leads to.

#pragma once

#include <stddef.h>
#include <stdint.h>

namespace ds2::pat {

/// a function of the game's: its size, and its hash with the 4-byte groups at `masked` left out
struct Function {
    const char *what;        ///< what the log calls it
    uint32_t size;           ///< its size in bytes, at most 512
    uint64_t hash;           ///< modkit::scan::masked_hash of it
    const uint16_t *masked;  ///< the offsets of the groups left out, ascending
    size_t n_masked;         ///< how many
};

/// a Function, its count of masked groups taken from the array
template <size_t N>
constexpr Function function(const char *what, uint32_t size, uint64_t hash, const uint16_t (&masked)[N]) {
    return {what, size, hash, masked, N};
}

// ---- offline start --------------------------------------------------------------------------------------------------

/// in sub-state 0x37's update (FeSubStateTitleUserPolicy; 0xf9040), at +0x30: the test of a flag saved with the
/// system data, the player having once declined the online terms; the jump that skips the offline branch while it's 0;
/// and that branch's result, 3
inline constexpr char kPolicyAnchor[] = "80 b8 6e 13 00 00 00 ?? ?? c7 41 10 03 00 00 00";
inline constexpr uint32_t kPolicyAnchorAt = 0x30;
/// the update up to its first early way out, 0x37's whole path once the jump is gone
inline constexpr uint16_t kPolicyMasked[] = {13, 30};
inline constexpr Function kPolicy = function("the login step", 107, 0x9541005a0faf20a6ull, kPolicyMasked);
inline constexpr uint32_t kPolicyJump = 0x37;                 ///< the jump, in the update
inline constexpr uint8_t kPolicyJumpWas[] = {0x74, 0x12};     ///< je, past the offline branch
inline constexpr uint8_t kPolicyJumpNow[] = {0x90, 0x90};     ///< two no-ops: the offline branch, always

/// in 0x37's table of where each result leads (0xf9510), at +0x3d: result 2, to 0x38
inline constexpr char kPolicyNextAnchor[] =
    "c7 40 08 38 00 00 00 c6 40 0c 01 c7 40 10 ff ff ff ff 48 89 28 c7 40 20 02 00 00 00";
inline constexpr uint32_t kPolicyNextAnchorAt = 0x3d;
/// that table: result 3 leads to 0x2a, result 4 to the server login, 0x39
inline constexpr uint16_t kPolicyNextMasked[] = {38, 45, 128, 211};
inline constexpr Function kPolicyNext =
    function("the login step's table", 303, 0x91d74195720d597eull, kPolicyNextMasked);
inline constexpr uint32_t kOfflineTarget = 0x93;  ///< result 3's target, in the table
inline constexpr uint8_t kOfflineNotice = 0x2a;   ///< it: a one-button notice that the game is offline

/// the title menu's constructor (FeSubStateTitleTopMenu; 0xfd650), all of it: it stores the menu's number. seven of the
/// title's sub-states have one with the same bytes but for the number, so the pattern holds it.
inline constexpr char kTitleMenuAnchor[] =
    "48 8d 05 ?? ?? ?? ?? 66 c7 41 08 00 00 48 c7 41 0c 47 00 00 00 48 89 01 48 8b c1 c3";
inline constexpr uint16_t kTitleMenuMasked[] = {3};
inline constexpr Function kTitleMenu = function("the title menu", 28, 0x4229dad170a47c43ull, kTitleMenuMasked);
inline constexpr uint32_t kTitleMenuNumber = 0x11;  ///< the menu's number, in the constructor

/// in the function that makes the title's list (0xf72e0), at 0xf7ad2: sub-state 0x2a (FeSubStateOfflineModeWindow) made
/// with its number and the number it leads to, the title menu's, as the first plus a byte. that function makes every
/// sub-state of the title, so it isn't checked whole; the number has to agree with the menu's constructor instead.
inline constexpr char kNoticeMadeAnchor[] =
    "ba 2a 00 00 00 4c 8b ce 48 8b c8 44 8d 42 ?? f3 0f 11 74 24 20 e8 ?? ?? ?? ??";
inline constexpr uint32_t kNoticeToMenu = 14;  ///< that byte, in the anchor

// ---- the logo skip --------------------------------------------------------------------------------------------------

/// in the function that starts a logo (FeSubStateTitleLogo; 0xfd980), at +0x5f: its fade-in, and the step's result
inline constexpr char kLogoStartAnchor[] = "45 33 c0 0f 57 db 41 8d 50 66 e8 ?? ?? ?? ?? c7 43 20 ?? 00 00 00";
inline constexpr uint32_t kLogoStartAnchorAt = 0x5f;
inline constexpr uint16_t kLogoStartMasked[] = {19, 26, 60, 67, 106};
inline constexpr Function kLogoStart = function("the logos' start", 136, 0x2bb91ef315d4dc93ull, kLogoStartMasked);
inline constexpr uint32_t kLogoJump = 0x10;           ///< the jump it takes when there is no logo to show
inline constexpr uint8_t kLogoJumpWas[] = {0x74};     ///< je, to the result it sets then
inline constexpr uint8_t kLogoJumpNow[] = {0xeb};     ///< jmp: there is never one to show
inline constexpr uint32_t kLogoNoneDone = 0x7e;       ///< that result: done

/// the logo's update (0xfebf0), at its start: it moves fading in to shown, fading out and done, and leaves done alone
inline constexpr char kLogoUpdateAnchor[] =
    "40 53 48 83 ec 20 48 8b d9 8b 49 20 ff c9 0f 84 ?? ?? ?? ?? ff c9 0f 84";
inline constexpr uint16_t kLogoUpdateMasked[] = {39,  48,  71,  99,  127, 154, 184, 193,
                                                 216, 264, 291, 300, 323, 357, 380};
inline constexpr Function kLogoUpdate = function("the logos' update", 404, 0x32190e767298ddf5ull, kLogoUpdateMasked);

/// in the logo's table (0xfe0a0), at +0x3f: its one result, done, to the next sub-state
inline constexpr char kLogoNextAnchor[] = "48 8d 4f 20 49 89 01 49 89 49 18 41 c7 41 20 04 00 00 00";
inline constexpr uint32_t kLogoNextAnchorAt = 0x3f;
inline constexpr uint16_t kLogoNextMasked[] = {25, 59};
inline constexpr Function kLogoNext = function("the logos' table", 116, 0x1fc545e4458c7c59ull, kLogoNextMasked);
inline constexpr uint32_t kLogoNextDone = 0x4e;  ///< done, in the table

/// in the start of the copyright warning (FeSubStateWarningNoCopy; 0xfded0), the title's step before the logos, at +0x13:
/// the game's number for its edition asked for and tested, the jump to showing the warning, taken where it is 0, and the
/// step's result
inline constexpr char kWarningStartAnchor[] = "ff 50 40 85 c0 ?? ?? c7 43 10 04 00 00 00";
inline constexpr uint32_t kWarningStartAnchorAt = 0x13;
inline constexpr uint16_t kWarningStartMasked[] = {12, 42, 67, 85};
inline constexpr Function kWarningStart =
    function("the copyright warning's start", 125, 0x776d1198c94f9e11ull, kWarningStartMasked);
inline constexpr uint32_t kWarningJump = 0x18;                 ///< the jump, in the start
inline constexpr uint8_t kWarningJumpWas[] = {0x74, 0x0d};     ///< je, to where the warning fades in
inline constexpr uint8_t kWarningJumpNow[] = {0x90, 0x90};     ///< two no-ops: no edition shows it
inline constexpr uint32_t kWarningNoneDone = 0x1d;             ///< the result it sets then: done

/// the warning's update (0xff360), at its start: it moves fading in to shown, fading out and done, as the logos' does, and
/// leaves done alone
inline constexpr char kWarningUpdateAnchor[] =
    "48 89 5c 24 08 57 48 83 ec 20 48 8b 05 ?? ?? ?? ?? 8b 51 10 48 8b d9 48 8b b8 f0 00 00 00 ff ca";
inline constexpr uint16_t kWarningUpdateMasked[] = {13, 55, 89, 114, 146, 168};
inline constexpr Function kWarningUpdate =
    function("the copyright warning's update", 191, 0x5fea21a97d8a88b9ull, kWarningUpdateMasked);

/// in the warning's table (0xfe7b0), at +0x3f: its one result, done, to the next sub-state
inline constexpr char kWarningNextAnchor[] = "48 8d 4f 10 49 89 01 49 89 49 18 41 c7 41 20 04 00 00 00";
inline constexpr uint32_t kWarningNextAnchorAt = 0x3f;
inline constexpr uint16_t kWarningNextMasked[] = {25, 59};
inline constexpr Function kWarningNext =
    function("the copyright warning's table", 116, 0xa3f2d6f3f62e6011ull, kWarningNextMasked);
inline constexpr uint32_t kWarningNextDone = 0x4e;  ///< done, in the table

// ---- the title prompt -----------------------------------------------------------------------------------------------

/// in the update of the title's first sub-state (FeSubStateTitleMain; 0xfed90), at +0xd8: the test for a button, the
/// jump past what a press does, and the first thing it does
inline constexpr char kPromptAnchor[] = "48 8b cb e8 ?? ?? ?? ?? 84 c0 ?? ?? ?? ?? ?? ?? 48 8d 4b 18 e8";
inline constexpr uint32_t kPromptAnchorAt = 0xd8;
inline constexpr uint16_t kPromptMasked[] = {16,  60,  82,  99,  118, 140, 153, 180, 204, 220, 237,
                                             245, 250, 268, 287, 308, 320, 330, 340, 379, 389, 412};
inline constexpr Function kPrompt = function("the title's prompt", 433, 0xa314d71c16f32e83ull, kPromptMasked);
inline constexpr uint32_t kPromptJump = 0xe2;  ///< the jump, in the update
inline constexpr uint8_t kPromptJumpWas[] = {0x0f, 0x84, 0x8b, 0x00, 0x00, 0x00};  ///< je, past what a press does
inline constexpr uint8_t kPromptJumpNow[] = {0x66, 0x0f, 0x1f, 0x44, 0x00, 0x00};  ///< a no-op: always a press

/// what a press does, in order: the title's own music stops, the prompt's text shows it was pressed and the menu's music
/// starts (0xf3d00), then the button's sound starts. the sub-state keeps hold of that sound, waits for its end with two
/// more results and stops it as it leaves. here it takes hold: with that passed over there is nothing to wait for or stop,
/// and the sound plays on by itself, as most of the game's menu sounds do
inline constexpr uint32_t kPromptSound = 0x138;
inline constexpr uint8_t kPromptSoundWas[] = {0x48, 0x8d};  ///< lea rcx, [rbx + 0x38], the first of three instructions
inline constexpr uint8_t kPromptSoundNow[] = {0xeb, 0x0a};  ///< jmp, past the three

/// the test it makes first, that the title has come up (0xf37f0), and the one for a button (0xff420)
inline constexpr uint32_t kPromptShownCall = 204;  ///< the first one's call, its displacement in the update
inline constexpr uint16_t kShownMasked[] = {19};
inline constexpr Function kShown = function("the title's ready test", 41, 0xa5e7ea1502b184eeull, kShownMasked);
inline constexpr uint32_t kShownJump = 0x19;  ///< in it, the jump to "no" while the title is still fading in
inline constexpr uint8_t kShownJumpWas[] = {0x74, 0x07};  ///< je
inline constexpr uint8_t kShownJumpNow[] = {0x90, 0x90};  ///< two no-ops: ready as soon as there is a title
inline constexpr uint32_t kPromptPressedCall = 220;  ///< the second one's
inline constexpr uint16_t kPressedMasked[] = {7, 16, 39};
inline constexpr Function kPressed = function("the title's button test", 69, 0x4ac322595eef5cc3ull, kPressedMasked);

// ---- the quit fix ---------------------------------------------------------------------------------------------------

/// in the destructor of DLNRD::SessionManager (0xa5b2c0), which the game runs on its one session manager, a static
/// object, at exit, at +0xf9: the test that skips the repository's delete when the session manager holds none
inline constexpr char kManagerDtorAnchor[] = "48 39 ab c0 00 00 00 74 33 e8 ?? ?? ?? ?? 4c 8b f0 48 8b b3 c0 00 00 00";
inline constexpr uint32_t kManagerDtorAnchorAt = 0xf9;
inline constexpr uint16_t kManagerDtorMasked[] = {39, 49, 61, 124, 184, 198, 259, 320, 332, 343, 352, 365, 393};
inline constexpr Function kManagerDtor =
    function("the session manager's destructor", 397, 0xfa2295e6fc278c14ull, kManagerDtorMasked);
inline constexpr uint32_t kManagerVtable = 39;  ///< the displacement of the manager's vtable, in the destructor
/// the repository pointer's offset in the session manager, at each place the destructor uses it
inline constexpr uint32_t kRepositoryAt[] = {0xfc, 0x10d, 0x131};

/// the session manager's scalar deleting destructor (0xa5b460), its vtable's second entry: many of the game's classes
/// have one with the same bytes, so it is found there rather than by a pattern
inline constexpr uint32_t kManagerDeleteSlot = 1;
inline constexpr uint16_t kManagerDeleteMasked[] = {16, 29};
inline constexpr Function kManagerDelete =
    function("the session manager's delete", 47, 0x4d65644551d78a2full, kManagerDeleteMasked);
inline constexpr uint32_t kManagerDeleteCall = 0x0f;  ///< its call of the destructor

/// in the constructor of the repository (DLNRD::SteamSessionManagerRepository; 0xa6ea60), at +0x21: its vtable stored
inline constexpr char kRepositoryCtorAnchor[] =
    "48 8d 05 ?? ?? ?? ?? 48 89 03 33 ff 48 89 bb 88 00 00 00 e8 ?? ?? ?? ?? 48 89 44 24 48";
inline constexpr uint32_t kRepositoryCtorAnchorAt = 0x21;
inline constexpr uint16_t kRepositoryCtorMasked[] = {28, 36, 53, 72, 90, 116, 123, 128, 149};
inline constexpr Function kRepositoryCtor =
    function("the repository's constructor", 168, 0xfb25a3da03562f34ull, kRepositoryCtorMasked);
inline constexpr uint32_t kRepositoryCtorVtable = 36;  ///< the vtable's displacement, in the constructor

/// in the repository's destructor (0xa6eb10), at +0x1b: the same vtable stored again
inline constexpr char kRepositoryDtorAnchor[] =
    "48 8d 05 ?? ?? ?? ?? 48 89 01 48 8b b9 88 00 00 00 48 85 ff 74 30 48 8d 4f 08 e8";
inline constexpr uint32_t kRepositoryDtorAnchorAt = 0x1b;
inline constexpr uint16_t kRepositoryDtorMasked[] = {30, 54, 80, 92, 111};
inline constexpr Function kRepositoryDtor =
    function("the repository's destructor", 115, 0xc4ffe37175fb3b76ull, kRepositoryDtorMasked);
inline constexpr uint32_t kRepositoryDtorVtable = 30;  ///< the vtable's displacement, in the destructor

}  // namespace ds2::pat
