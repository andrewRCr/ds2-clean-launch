// SPDX-License-Identifier: MIT

// quit_fix.cpp: the game no longer crashes as it quits when Mod Engine blocks its network access (part of clean exit)
//
// the game keeps its network session manager (DLNRD::SessionManager) in a static object and deletes it at exit; it
// holds a repository (DLNRD::SteamSessionManagerRepository) in memory the game frees as it shuts down. with its network up,
// the game deletes the session manager just after its window closes, before that memory is freed. when Mod Engine
// blocks network access (its WSAStartup stub fails), the delete comes only after the memory has been released, and the
// destructor's call through the repository's vtable reads freed memory: an access violation, and on Windows an error
// box. the destructor already skips a null repository, so just before it runs, a repository whose memory is gone, or
// holds something other than a repository, is set to null. everything else runs as the game wrote it, and at exit
// nothing is lost by not freeing memory that is already gone.

#include "features/quit_fix.h"

#include "arc-modkit/hook.h"
#include "arc-modkit/log.h"
#include "arc-modkit/mem.h"

namespace ds2::quit_fix {
namespace {

game::QuitCode g_code;  // what apply() was given, for the hook

// the destructor's call, sent here: rcx is the session manager, as for the destructor
void h_destructor(uint8_t *session_manager) {
    auto *pointer = (uintptr_t *)(session_manager + g_code.repository);
    uintptr_t repository = 0;
    modkit::read(pointer, &repository);
    if (forget_dead_repository(pointer, g_code.repository_vtable))
        modkit::log::line(1, "clean exit: the session manager's repository (%p) was already freed; left out of its "
                             "delete",
                          (void *)repository);
    ((void (*)(uint8_t *))g_code.destructor)(session_manager);
}

}  // namespace

bool forget_dead_repository(uintptr_t *pointer, uintptr_t repository_vtable) {
    uintptr_t repository = 0, vtable = 0;
    if (!modkit::read(pointer, &repository) || !repository) return false;
    if (modkit::read((const void *)repository, &vtable) && vtable == repository_vtable) return false;
    *pointer = 0;
    return true;
}

Patch apply(const game::QuitCode &code) {
    if (!code.call.at) return Patch::differs;
    g_code = code;
    return modkit::redirect_call(code.call.at, (const void *)h_destructor) ? Patch::applied : Patch::failed;
}

}  // namespace ds2::quit_fix
