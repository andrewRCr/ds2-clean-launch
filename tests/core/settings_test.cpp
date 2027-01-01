// SPDX-License-Identifier: MIT

// settings_test.cpp: tests of reading DS2_CleanLaunch.ini (core/settings.cpp)

#include "core/settings.cpp"

#include <stdio.h>
#include <string.h>

#include "arc-modkit/test.h"

using namespace ds2;

// the settings an ini holding text gives
static Settings read(const char *text) {
    wchar_t dir[MAX_PATH], path[MAX_PATH];
    GetTempPathW(MAX_PATH, dir);
    _snwprintf(path, MAX_PATH, L"%lscleanlaunch_settings_%lu.ini", dir, GetCurrentProcessId());
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD w;
    WriteFile(f, text, (DWORD)strlen(text), &w, nullptr);
    CloseHandle(f);
    Settings s = read_settings(path);
    DeleteFileW(path);
    return s;
}

static void a_missing_file_gives_every_default() {
    Settings s = read_settings(L"C:\\no such folder\\DS2_CleanLaunch.ini");
    CHECK(s.offline_start && s.skip_logos && s.no_white_flash && s.clean_exit && s.log);
}

static void a_missing_line_gives_its_default() {
    Settings s = read("[main]\r\nskip_logos=0\r\n");
    CHECK(s.offline_start && !s.skip_logos && s.no_white_flash && s.clean_exit && s.log);
}

static void each_setting_turns_off_alone() {
    Settings s = read("[main]\r\noffline_start=0\r\n");
    CHECK(!s.offline_start && s.skip_logos && s.no_white_flash && s.clean_exit && s.log);
    s = read("[main]\r\nno_white_flash=0\r\n");
    CHECK(s.offline_start && s.skip_logos && !s.no_white_flash && s.clean_exit && s.log);
    s = read("[main]\r\nclean_exit=0\r\n");
    CHECK(s.offline_start && s.skip_logos && s.no_white_flash && !s.clean_exit && s.log);
    s = read("[main]\r\nlog=0\r\n");
    CHECK(s.offline_start && s.skip_logos && s.no_white_flash && s.clean_exit && !s.log);
}

static void the_title_prompt_is_skipped_unless_turned_off() {
    CHECK(read_settings(L"C:\\no such folder\\DS2_CleanLaunch.ini").skip_title_prompt);
    CHECK(read("[main]\r\nskip_logos=1\r\n").skip_title_prompt);
    Settings s = read("[main]\r\nskip_title_prompt=0\r\n");
    CHECK(!s.skip_title_prompt && s.offline_start && s.skip_logos && s.no_white_flash && s.clean_exit && s.log);
}

static const modkit::test::Case CASES[] = {
    CASE(a_missing_file_gives_every_default),
    CASE(a_missing_line_gives_its_default),
    CASE(each_setting_turns_off_alone),
    CASE(the_title_prompt_is_skipped_unless_turned_off),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
