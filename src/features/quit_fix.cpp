// SPDX-License-Identifier: MIT

// quit_fix.cpp: the game no longer crashes as it quits when Mod Engine blocks its network access (part of clean exit)
//
// the game keeps its network session manager (DLNRD::SessionManager) in a static object and deletes it at exit; it
// holds a repository (DLNRD::SessionManagerRepository) in memory the game frees as it shuts down. with its network up,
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
#include "core/game.h"

namespace ds2::quit_fix {
namespace {

uintptr_t g_dtor;     // the game's destructor
uintptr_t g_vtable;  // the repository's vtable

// the destructor's call, sent here: rcx is the session manager, as for the destructor
void h_sm_dtor(uint8_t *session_manager) {
    uintptr_t repository = 0;
    modkit::read(session_manager + game::SM_REPOSITORY, &repository);
    if (forget_dead_repository(session_manager, g_vtable))
        modkit::log::line(1, "clean exit: the session manager's repository (%p) was already freed; left out of its "
                             "delete",
                          (void *)repository);
    ((void (*)(uint8_t *))g_dtor)(session_manager);
}

}  // namespace

bool forget_dead_repository(uint8_t *session_manager, uintptr_t repository_vtable) {
    uintptr_t repository = 0, vtable = 0;
    if (!modkit::read(session_manager + game::SM_REPOSITORY, &repository) || !repository) return false;
    if (modkit::read((const void *)repository, &vtable) && vtable == repository_vtable) return false;
    *(uintptr_t *)(session_manager + game::SM_REPOSITORY) = 0;
    return true;
}

Patch apply(uint8_t *base) {
    // the destructor's null test is what makes a null repository safe, so it is checked too
    if (!modkit::bytes_at(base, game::RVA_SM_DELETE_CALL, game::SM_DELETE_CALL) ||
        !modkit::bytes_at(base, game::RVA_SM_REPOSITORY_TEST, game::SM_REPOSITORY_TEST))
        return Patch::differs;
    g_dtor = (uintptr_t)base + game::RVA_SM_DTOR;
    g_vtable = (uintptr_t)base + game::RVA_REPOSITORY_VTABLE;
    return modkit::redirect_call(base + game::RVA_SM_DELETE_CALL, (const void *)h_sm_dtor) ? Patch::applied
                                                                                            : Patch::failed;
}

}  // namespace ds2::quit_fix
