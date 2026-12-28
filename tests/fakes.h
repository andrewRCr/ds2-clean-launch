// SPDX-License-Identifier: MIT

// fakes.h: what several tests share: a made-up image of the game's memory, and the game's own exe mapped as Windows
// maps it

#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>

#include "core/game.h"

// the start of the session manager's scalar deleting destructor, made up: a frame (sub rsp, 0x28), no-ops up to the
// destructor's call, the call as the game has it, then add rsp, 0x28 and ret
inline constexpr uint32_t RVA_SM_DELETE = 0xa5b460u;
// a stand-in for the destructor: mov byte [rcx+0xc8], 1; ret, so a test sees that it ran
inline constexpr uint8_t SM_DTOR_STAND_IN[] = {0xc6, 0x81, 0xc8, 0x00, 0x00, 0x00, 0x01, 0xc3};

// a made-up image of the game's memory, holding the code the patches expect, writable as the game's code is not and
// executable for the quit fix's stand-ins
struct Image {
    uint8_t *base;
    size_t size = 0xb00000;
    Image() {
        base = (uint8_t *)VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        memcpy(base + ds2::game::RVA_POLICY_TEST, ds2::game::POLICY_TEST, sizeof ds2::game::POLICY_TEST);
        memcpy(base + ds2::game::RVA_OFFLINE_NEXT, ds2::game::OFFLINE_NEXT, sizeof ds2::game::OFFLINE_NEXT);
        memcpy(base + ds2::game::RVA_LOGO_START, ds2::game::LOGO_START, sizeof ds2::game::LOGO_START);
        uint8_t *d = base + RVA_SM_DELETE;
        memcpy(d, "\x48\x83\xec\x28", 4);
        memset(d + 4, 0x90, ds2::game::RVA_SM_DELETE_CALL - RVA_SM_DELETE - 4);
        memcpy(base + ds2::game::RVA_SM_DELETE_CALL, ds2::game::SM_DELETE_CALL, sizeof ds2::game::SM_DELETE_CALL);
        memcpy(base + ds2::game::RVA_SM_DELETE_CALL + 5, "\x48\x83\xc4\x28\xc3", 5);
        memcpy(base + ds2::game::RVA_SM_DTOR, SM_DTOR_STAND_IN, sizeof SM_DTOR_STAND_IN);
        memcpy(base + ds2::game::RVA_SM_REPOSITORY_TEST, ds2::game::SM_REPOSITORY_TEST,
               sizeof ds2::game::SM_REPOSITORY_TEST);
    }
    ~Image() { VirtualFree(base, 0, MEM_RELEASE); }
};

// the exe mapped as Windows maps it: its headers and sections at their RVAs. these patches hold no addresses, so its
// relocations aren't needed.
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
