// SPDX-License-Identifier: MIT

// game.cpp: finding the game's code by byte patterns and whole-function hashes

#include "core/game.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "arc-modkit/mem.h"
#include "arc-modkit/scan.h"
#include "core/game_patterns.h"

namespace ds2::game {
namespace {

enum Anchor {
    POLICY,
    POLICY_NEXT,
    TITLE_MENU,
    NOTICE_MADE,
    LOGO_START,
    LOGO_UPDATE,
    LOGO_NEXT,
    WARNING_START,
    WARNING_UPDATE,
    WARNING_NEXT,
    PROMPT,
    MANAGER_DTOR,
    REPOSITORY_CTOR,
    REPOSITORY_DTOR,
    ANCHORS
};

// each anchor's pattern and how far into its function it starts, in Anchor's order
constexpr struct {
    const char *text;
    uint32_t at;
} kAnchors[ANCHORS] = {
    {pat::kPolicyAnchor, pat::kPolicyAnchorAt},
    {pat::kPolicyNextAnchor, pat::kPolicyNextAnchorAt},
    {pat::kTitleMenuAnchor, 0},
    {pat::kNoticeMadeAnchor, 0},
    {pat::kLogoStartAnchor, pat::kLogoStartAnchorAt},
    {pat::kLogoUpdateAnchor, 0},
    {pat::kLogoNextAnchor, pat::kLogoNextAnchorAt},
    {pat::kWarningStartAnchor, pat::kWarningStartAnchorAt},
    {pat::kWarningUpdateAnchor, 0},
    {pat::kWarningNextAnchor, pat::kWarningNextAnchorAt},
    {pat::kPromptAnchor, pat::kPromptAnchorAt},
    {pat::kManagerDtorAnchor, pat::kManagerDtorAnchorAt},
    {pat::kRepositoryCtorAnchor, pat::kRepositoryCtorAnchorAt},
    {pat::kRepositoryDtorAnchor, pat::kRepositoryDtorAnchorAt},
};

// bytes in a function that this mod changes: what the game has there, and what the mod writes
struct Change {
    uint32_t at;
    uint32_t n;
    const uint8_t *was;
    const uint8_t *now;
};

int32_t i32_at(const uint8_t *p) {
    int32_t v;
    memcpy(&v, p, 4);
    return v;
}

// the address a rel32 at p leads to, for an instruction it ends
uint8_t *rel32_at(uint8_t *p) { return p + 4 + i32_at(p); }

// one search: the image, what was found in it, and where the reason for the first failure goes
struct Search {
    uint8_t *base, *text, *rdata;
    uint64_t loaded_at;
    uint32_t text_size, rdata_size;
    modkit::scan::Found found[ANCHORS];

    bool in_text(const uint8_t *p, size_t n) const {
        return p >= text && p < text + text_size && n <= (size_t)(text + text_size - p);
    }
    bool in_rdata(const uint8_t *p, size_t n) const {
        return p >= rdata && p < rdata + rdata_size && n <= (size_t)(rdata + rdata_size - p);
    }

    __attribute__((format(printf, 2, 3))) static bool fail(Place *out, const char *format, ...) {
        va_list ap;
        va_start(ap, format);
        vsnprintf(out->why, sizeof out->why, format, ap);
        va_end(ap);
        return false;
    }

    // the function whose anchor is a, if the anchor occurs once
    uint8_t *once(Anchor a, const char *what, Place *out) const {
        if (!found[a].count) fail(out, "%s not found", what);
        else if (found[a].count > 1) fail(out, "%s found %u times", what, (unsigned)found[a].count);
        else if (found[a].at < kAnchors[a].at) fail(out, "%s runs out of the code", what);
        else return text + found[a].at - kAnchors[a].at;
        return nullptr;
    }

    // fn is f, byte for byte but for its masked groups. a change already made counts as the game's own bytes, so the
    // fix that makes it can say so
    bool is(const uint8_t *fn, const pat::Function &f, Place *out, const Change *change = nullptr,
            size_t changes = 1) const {
        uint8_t code[512];
        if (!in_text(fn, f.size) || f.size > sizeof code) return fail(out, "%s runs out of the code", f.what);
        memcpy(code, fn, f.size);
        for (; change && changes; change++, changes--)
            if (!memcmp(code + change->at, change->now, change->n))
                memcpy(code + change->at, change->was, change->n);
        if (modkit::scan::masked_hash(code, f.size, f.masked, f.n_masked) != f.hash)
            return fail(out, "%s has changed", f.what);
        return true;
    }

    // the function whose anchor is a, checked to be f
    uint8_t *function(Anchor a, const pat::Function &f, Place *out, const Change *change = nullptr,
                      size_t changes = 1) const {
        uint8_t *fn = once(a, f.what, out);
        return fn && is(fn, f, out, change, changes) ? fn : nullptr;
    }

    void offline(OfflineCode *out) const {
        // skipping the login sends the title down its offline branch, so that branch is checked to the end first: to
        // the notice, and from there to the menu. if any of it isn't the game's own, neither place is used
        Place branch;
        const uint8_t *menu = function(TITLE_MENU, pat::kTitleMenu, &branch);
        const uint8_t *made = menu ? once(NOTICE_MADE, "the offline notice", &branch) : nullptr;
        uint8_t *table = nullptr;
        if (made) {
            out->title_menu = menu[pat::kTitleMenuNumber];
            const Change target = {pat::kOfflineTarget, 1, &pat::kOfflineNotice, &out->title_menu};
            if ((uint8_t)(pat::kOfflineNotice + made[pat::kNoticeToMenu]) != out->title_menu)
                fail(&branch, "the title menu's number differs in two places");
            else table = function(POLICY_NEXT, pat::kPolicyNext, &branch, &target);
        }
        if (!table) {
            out->jump = out->target = branch;
            return;
        }
        const Change jump = {pat::kPolicyJump, sizeof pat::kPolicyJumpWas, pat::kPolicyJumpWas, pat::kPolicyJumpNow};
        uint8_t *update = function(POLICY, pat::kPolicy, &out->jump, &jump);
        if (update) out->jump.at = update + pat::kPolicyJump;
        out->target.at = table + pat::kOfflineTarget;
    }

    void logos(LogoCode *out) const {
        Place *place = &out->jump;
        const uint8_t *table = function(LOGO_NEXT, pat::kLogoNext, place);
        if (!table || !function(LOGO_UPDATE, pat::kLogoUpdate, place)) return;
        const Change jump = {pat::kLogoJump, sizeof pat::kLogoJumpWas, pat::kLogoJumpWas, pat::kLogoJumpNow};
        uint8_t *start = function(LOGO_START, pat::kLogoStart, place, &jump);
        if (!start) return;
        if (start[pat::kLogoNoneDone] != table[pat::kLogoNextDone]) {
            fail(place, "the logos' end differs in two places");
            return;
        }
        place->at = start + pat::kLogoJump;
    }

    void warning(WarningCode *out) const {
        Place *place = &out->jump;
        const uint8_t *table = function(WARNING_NEXT, pat::kWarningNext, place);
        if (!table || !function(WARNING_UPDATE, pat::kWarningUpdate, place)) return;
        const Change jump = {pat::kWarningJump, sizeof pat::kWarningJumpWas, pat::kWarningJumpWas,
                             pat::kWarningJumpNow};
        uint8_t *start = function(WARNING_START, pat::kWarningStart, place, &jump);
        if (!start) return;
        if (start[pat::kWarningNoneDone] != table[pat::kWarningNextDone]) {
            fail(place, "the copyright warning's end differs in two places");
            return;
        }
        place->at = start + pat::kWarningJump;
    }

    void prompt(PromptCode *out) const {
        Place *place = &out->jump;
        const Change press[] = {
            {pat::kPromptJump, sizeof pat::kPromptJumpWas, pat::kPromptJumpWas, pat::kPromptJumpNow},
            {pat::kPromptSound, sizeof pat::kPromptSoundWas, pat::kPromptSoundWas, pat::kPromptSoundNow}};
        const Change wait = {pat::kShownJump, sizeof pat::kShownJumpWas, pat::kShownJumpWas, pat::kShownJumpNow};
        uint8_t *update = function(PROMPT, pat::kPrompt, place, press, 2);
        uint8_t *shown = update ? rel32_at(update + pat::kPromptShownCall) : nullptr;
        if (!shown || !is(shown, pat::kShown, place, &wait) ||
            !is(rel32_at(update + pat::kPromptPressedCall), pat::kPressed, place))
            return;
        out->shown = shown + pat::kShownJump;
        out->sound = update + pat::kPromptSound;
        place->at = update + pat::kPromptJump;
    }

    void quit(QuitCode *out) const {
        Place *place = &out->call;
        uint8_t *dtor = function(MANAGER_DTOR, pat::kManagerDtor, place);
        if (!dtor) return;
        const int32_t field = i32_at(dtor + pat::kRepositoryAt[0]);
        for (uint32_t at : pat::kRepositoryAt)
            if (i32_at(dtor + at) != field) {
                fail(place, "the repository's place differs in two places");
                return;
            }
        const uint8_t *vtable = rel32_at(dtor + pat::kManagerVtable);
        uint64_t slot = 0;
        if (!in_rdata(vtable, 8 * (pat::kManagerDeleteSlot + 1))) {
            fail(place, "the session manager's vtable not found");
            return;
        }
        memcpy(&slot, vtable + 8 * pat::kManagerDeleteSlot, 8);
        uint8_t *remove = base + (slot - loaded_at);
        if (!is(remove, pat::kManagerDelete, place)) return;
        uint8_t *call = remove + pat::kManagerDeleteCall;
        if (rel32_at(call + 1) != dtor) {
            fail(place, "the session manager's delete already goes elsewhere");
            return;
        }
        uint8_t *repository_ctor = function(REPOSITORY_CTOR, pat::kRepositoryCtor, place);
        uint8_t *repository_dtor = repository_ctor ? function(REPOSITORY_DTOR, pat::kRepositoryDtor, place) : nullptr;
        if (!repository_dtor) return;
        const uint8_t *repository = rel32_at(repository_ctor + pat::kRepositoryCtorVtable);
        if (repository != rel32_at(repository_dtor + pat::kRepositoryDtorVtable) || !in_rdata(repository, 8)) {
            fail(place, "the repository's vtable differs in two places");
            return;
        }
        out->destructor = (uintptr_t)dtor;
        out->repository_vtable = (uintptr_t)repository;
        out->repository = (uint32_t)field;
        place->at = call;
    }
};

}  // namespace

Code find(uint8_t *base, uint64_t loaded_at) {
    Code out;
    Search s = {};
    s.base = base, s.loaded_at = loaded_at;
    uint32_t text = 0, rdata = 0;
    if (!modkit::scan::section(base, ".text", &text, &s.text_size) ||
        !modkit::scan::section(base, ".rdata", &rdata, &s.rdata_size)) {
        Place *const places[] = {&out.offline.jump, &out.offline.target, &out.logos.jump, &out.warning.jump,
                                 &out.prompt.jump,  &out.quit.call};
        for (Place *p : places) Search::fail(p, "no code to search");
        return out;
    }
    s.text = base + text, s.rdata = base + rdata;
    modkit::scan::Pattern patterns[ANCHORS];
    for (int i = 0; i < ANCHORS; i++) modkit::scan::parse(kAnchors[i].text, &patterns[i]);
    modkit::scan::find(s.text, s.text_size, patterns, ANCHORS, s.found);
    s.offline(&out.offline);
    s.logos(&out.logos);
    s.warning(&out.warning);
    s.prompt(&out.prompt);
    s.quit(&out.quit);
    return out;
}

}  // namespace ds2::game
