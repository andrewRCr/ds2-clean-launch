// SPDX-License-Identifier: MIT

// leftover_test.cpp: tests of finding DS2 Clean Launch 1.0 in the game's folder (core/leftover.cpp)

#include "core/leftover.cpp"

#include "arc-modkit/test.h"

using namespace ds2;

// a folder of its own, holding a version.dll of n bytes with text (UTF-16, as 1.0 holds the log's name) at an offset
struct Folder {
    wchar_t path[MAX_PATH], dll[MAX_PATH];
    Folder() {
        wchar_t temp[MAX_PATH];
        GetTempPathW(MAX_PATH, temp);
        _snwprintf(path, MAX_PATH, L"%lscleanlaunch_leftover_%lu\\", temp, GetCurrentProcessId());
        _snwprintf(dll, MAX_PATH, L"%lsversion.dll", path);
        CreateDirectoryW(path, nullptr);
    }
    ~Folder() {
        DeleteFileW(dll);
        RemoveDirectoryW(path);
    }
    void put(DWORD n, const wchar_t *text, DWORD at) const {
        auto *data = (uint8_t *)VirtualAlloc(nullptr, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        memcpy(data + at, text, (wcslen(text) + 1) * sizeof *text);
        HANDLE f = CreateFileW(dll, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD w;
        WriteFile(f, data, n, &w, nullptr);
        CloseHandle(f);
        VirtualFree(data, 0, MEM_RELEASE);
    }
};

static void a_folder_without_a_version_dll_has_none() {
    Folder folder;
    CHECK(!has_leftover(folder.path));
}

static void finds_1_0() {
    Folder folder;
    folder.put(25088, L"%lsDS2_CleanLaunch.log", 0x42e0);
    CHECK(has_leftover(folder.path));
}

static void finds_the_name_at_the_very_end() {
    Folder folder;
    constexpr DWORD n = 0x1000;
    folder.put(n, L"DS2_CleanLaunch.log", n - (DWORD)sizeof L"DS2_CleanLaunch.log");
    CHECK(has_leftover(folder.path));
}

static void leaves_another_mods_version_dll_alone() {
    Folder folder;
    folder.put(25088, L"OtherMod.log", 0x42e0);
    CHECK(!has_leftover(folder.path));
    folder.put(2 * 1024 * 1024, L"DS2_CleanLaunch.log", 0x100);  // far larger than 1.0
    CHECK(!has_leftover(folder.path));
}

static const modkit::test::Case CASES[] = {
    CASE(a_folder_without_a_version_dll_has_none),
    CASE(finds_1_0),
    CASE(finds_the_name_at_the_very_end),
    CASE(leaves_another_mods_version_dll_alone),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
