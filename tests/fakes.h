// SPDX-License-Identifier: MIT

// fakes.h: what several tests share: a page of made-up game code, and the game's own exe mapped as Windows maps it,
// its functions ready to run on made-up objects

#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>

#include "arc-modkit/test.h"
#include "core/game.h"

/// a page of memory standing in for the game's code, read-only as the game's is, for a fix to change
struct CodePage {
    uint8_t *base;
    CodePage() { base = (uint8_t *)VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
    ~CodePage() { VirtualFree(base, 0, MEM_RELEASE); }
    /// put n bytes at an offset, before protect()
    /// @return where they are
    uint8_t *put(uint32_t at, const void *bytes, size_t n) { return (uint8_t *)memcpy(base + at, bytes, n); }
    /// make the page as the game's code is
    void protect() const {
        DWORD old;
        VirtualProtect(base, 0x1000, PAGE_EXECUTE_READ, &old);
    }
};

/// where the exe is linked to load, which the pointers in a file mapped by hand are relative to
inline constexpr uint64_t EXE_BASE = 0x140000000ull;

/// the exe at path mapped as Windows maps it: its headers and sections at their RVAs, its relocations not applied
/// @return the image, or nullptr if it can't be read
inline uint8_t *map_exe(const char *path) {
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return nullptr;
    DWORD n = GetFileSize(f, nullptr), got = 0;
    uint8_t *file = (uint8_t *)VirtualAlloc(nullptr, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    bool ok = file && ReadFile(f, file, n, &got, nullptr) && got == n;
    CloseHandle(f);
    if (!ok) return nullptr;
    auto *nt = (IMAGE_NT_HEADERS64 *)(file + *(uint32_t *)(file + 0x3c));
    uint8_t *img = (uint8_t *)VirtualAlloc(nullptr, nt->OptionalHeader.SizeOfImage, MEM_RESERVE | MEM_COMMIT,
                                           PAGE_READWRITE);
    memcpy(img, file, nt->OptionalHeader.SizeOfHeaders);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
        memcpy(img + sec[i].VirtualAddress, file + sec[i].PointerToRawData,
               sec[i].SizeOfRawData < sec[i].Misc.VirtualSize ? sec[i].SizeOfRawData : sec[i].Misc.VirtualSize);
    VirtualFree(file, 0, MEM_RELEASE);
    return img;
}

/// apply the relocations of an exe map_exe mapped, as Windows does when it loads an image away from EXE_BASE
/// @return how many
inline uint32_t relocate(uint8_t *img) {
    auto *nt = (IMAGE_NT_HEADERS64 *)(img + *(uint32_t *)(img + 0x3c));
    const IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    const uint64_t delta = (uint64_t)img - EXE_BASE;
    uint32_t done = 0;
    for (uint32_t at = 0; at + sizeof(IMAGE_BASE_RELOCATION) <= dir.Size;) {
        auto *block = (IMAGE_BASE_RELOCATION *)(img + dir.VirtualAddress + at);
        if (block->SizeOfBlock < sizeof *block) break;
        auto *entry = (uint16_t *)(block + 1);
        for (uint32_t i = 0; i < (block->SizeOfBlock - sizeof *block) / 2; i++) {
            if (entry[i] >> 12 != IMAGE_REL_BASED_DIR64) continue;
            uint8_t *p = img + block->VirtualAddress + (entry[i] & 0xfff);
            uint64_t v;
            memcpy(&v, p, 8);
            v += delta;
            memcpy(p, &v, 8);
            done++;
        }
        at += block->SizeOfBlock;
    }
    return done;
}

/// make a mapped exe's code runnable, all of it: some of the game's sits in a second section, past its data
inline void make_runnable(uint8_t *img) {
    auto *nt = (IMAGE_NT_HEADERS64 *)(img + *(uint32_t *)(img + 0x3c));
    DWORD old;
    modkit::test::check(VirtualProtect(img, nt->OptionalHeader.SizeOfImage, PAGE_EXECUTE_READWRITE, &old),
                        "the exe's code can run");
}

/// make the game's function at `at` jump to ours
inline void stand_in(uint8_t *at, const void *ours) {
    const uint8_t jump[] = {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};  // mov rax, ours; jmp rax
    memcpy(at, jump, sizeof jump);
    memcpy(at + 2, &ours, 8);
}

/// the game's own exe that --exe names, mapped, or nullptr with the case skipped if none is named
inline uint8_t *real_game() {
    const char *exe = modkit::test::option("--exe");
    if (!exe) return modkit::test::skip("no --exe: the real code isn't checked"), nullptr;
    uint8_t *img = map_exe(exe);
    modkit::test::check(img != nullptr, "the exe that --exe names is mapped");
    return img;
}
