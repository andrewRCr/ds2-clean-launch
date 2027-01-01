// SPDX-License-Identifier: MIT

// settings.cpp: reading DS2_CleanLaunch.ini

#include "core/settings.h"

#include "arc-modkit/ini.h"

namespace ds2 {

Settings read_settings(const wchar_t *path) {
    using modkit::ini::get_int;
    Settings s;
    s.offline_start = get_int(path, L"main", L"offline_start", s.offline_start) != 0;
    s.skip_logos = get_int(path, L"main", L"skip_logos", s.skip_logos) != 0;
    s.skip_title_prompt = get_int(path, L"main", L"skip_title_prompt", s.skip_title_prompt) != 0;
    s.no_white_flash = get_int(path, L"main", L"no_white_flash", s.no_white_flash) != 0;
    s.clean_exit = get_int(path, L"main", L"clean_exit", s.clean_exit) != 0;
    s.log = get_int(path, L"main", L"log", s.log) != 0;
    return s;
}

}  // namespace ds2
