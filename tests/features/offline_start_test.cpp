// SPDX-License-Identifier: MIT

// offline_start_test.cpp: tests of offline start's two changes and its network block (features/offline_start.cpp), the
// block on this program's own imports and on the game's. which calls are refused is tested in arc-modkit

#include <winsock2.h>

#include "features/offline_start.cpp"

#include "../fakes.h"

using namespace ds2;

// the two places as the game has them, on a page of made-up code, and as found there
struct Title {
    CodePage page;
    game::OfflineCode code;
    explicit Title(uint8_t notice = 0x2a) {
        code.jump.at = page.put(0x37, "\x74\x12", 2);
        code.target.at = page.put(0x93, &notice, 1);
        code.title_menu = 0x47;
        page.protect();
    }
};

static void takes_the_offline_branch_straight_to_the_menu() {
    Title t;
    offline_start::Result r = offline_start::apply(t.code);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::applied);
    CHECK(!memcmp(t.code.jump.at, "\x90\x90", 2));
    CHECK(*t.code.target.at == 0x47);
}

static void changes_nothing_where_the_login_step_wasnt_found() {
    Title t;
    t.code.jump.at = nullptr;
    offline_start::Result r = offline_start::apply(t.code);
    CHECK(r.no_login == Patch::differs && r.no_notice == Patch::not_tried);
    CHECK(*t.code.target.at == 0x2a);
}

static void keeps_the_notice_where_its_number_isnt_as_expected() {
    Title t(0x2b);
    offline_start::Result r = offline_start::apply(t.code);
    CHECK(r.no_login == Patch::applied && r.no_notice == Patch::differs);
    CHECK(*t.code.target.at == 0x2b);
}

static void leaves_changes_already_made_alone() {
    Title t;
    offline_start::apply(t.code);
    offline_start::Result r = offline_start::apply(t.code);
    CHECK(r.no_login == Patch::already && r.no_notice == Patch::already);
    CHECK(!memcmp(t.code.jump.at, "\x90\x90", 2) && *t.code.target.at == 0x47);
}

static void this_programs_connections_are_refused() {
    WSADATA data;
    CHECK(!WSAStartup(MAKEWORD(2, 2), &data));
    CHECK(!offline_start::block_network((uint8_t *)GetModuleHandleW(nullptr)));
    sockaddr_in a = {};
    a.sin_family = AF_INET, a.sin_port = htons(50031);
    a.sin_addr.s_addr = htonl(0xc0000201);  // 192.0.2.1, kept for examples
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    CHECK(s != INVALID_SOCKET);
    CHECK(connect(s, (const sockaddr *)&a, sizeof a) == SOCKET_ERROR && WSAGetLastError() == WSAENETUNREACH);
    closesocket(s);
}

static void every_way_out_of_the_real_game_is_refused() {
    uint8_t *img = real_game();
    if (!img) return;
    CHECK(!offline_start::block_network(img));
    // connect, sendto, getaddrinfo, gethostbyname and gethostbyaddr, all it imports that reach out
    const modkit::network::Refused r = modkit::network::refused(img);
    CHECK(r.calls == 5 && r.refused == 5);
    CHECK(modkit::import_slot(img, "ws2_32.dll", "connect", 4) == (void **)(img + 0x1aae624));
    VirtualFree(img, 0, MEM_RELEASE);
}

static const modkit::test::Case CASES[] = {
    CASE(takes_the_offline_branch_straight_to_the_menu),
    CASE(changes_nothing_where_the_login_step_wasnt_found),
    CASE(keeps_the_notice_where_its_number_isnt_as_expected),
    CASE(leaves_changes_already_made_alone),
    CASE(this_programs_connections_are_refused),
    CASE(every_way_out_of_the_real_game_is_refused),
};

int main(int argc, char **argv) { return modkit::test::run(CASES, argc, argv); }
