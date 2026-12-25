// volumeguard_test.cpp -- the stub that stands in front of the crash at exe + 0x2AE8984 (src/volumeguard_stub.h, SH2-079), really
// run, called the way the game calls it (rcx = manager, rdx = point, rbx = the asking object). Run by tests/run.sh. No game.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../src/nearpage.h"
#include "../src/volumeguard_stub.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

static void* g_got_manager; static void* g_got_point; static int g_real_calls;
static void* g_answer;
static void* real(void* manager, void* point) { ++g_real_calls; g_got_manager = manager; g_got_point = point; return g_answer; }

int main() {
    uint8_t* page = sh2vr::page_near(reinterpret_cast<const uint8_t*>(&main), 0x70000000ull);
    check(page != nullptr, "a page within reach");
    if (page == nullptr) return 1;
    const int64_t away = page - reinterpret_cast<const uint8_t*>(&main);
    check(away < INT32_MAX && away > INT32_MIN, "within a 32-bit call");

    volatile long missing = 0;
    uint8_t code[sh2vr::volumeguard_stub::SIZE];
    sh2vr::volumeguard_stub::write(code, reinterpret_cast<const void*>(&real), const_cast<const long*>(&missing), 0x61);
    std::memcpy(page, code, sizeof code);
    // the game's side of it, 0x80 further on: rbx = the asking object (r8 here), then the call, as at exe + 0x2AD1F1D
    uint8_t caller[] = {
        0x53,                                       // push rbx
        0x48, 0x83, 0xEC, 0x20,                     // sub  rsp, 0x20
        0x4C, 0x89, 0xC3,                           // mov  rbx, r8
        0xE8, 0, 0, 0, 0,                           // call the stub
        0x48, 0x83, 0xC4, 0x20,                     // add  rsp, 0x20
        0x5B, 0xC3,                                 // pop  rbx; ret
    };
    uint8_t* game = page + 0x80;
    const int32_t rel = static_cast<int32_t>(page - (game + 13));
    std::memcpy(caller + 9, &rel, 4);
    std::memcpy(game, caller, sizeof caller);
    DWORD old = 0;
    check(VirtualProtect(page, 0x1000, PAGE_EXECUTE_READ, &old) != 0, "the page may run");
    FlushInstructionCache(GetCurrentProcess(), page, 0x1000);
    auto ask = reinterpret_cast<void* (*)(void* manager, void* point, void* asker)>(game);

    uint8_t object[0x80] = {}; int manager = 0, point = 0, volume = 0;
    g_answer = &volume;
    check(ask(&manager, &point, object) == &volume, "a manager: the real function's answer comes back");
    check(g_real_calls == 1 && g_got_manager == &manager && g_got_point == &point, "and it got its own arguments");
    g_answer = nullptr;
    check(ask(&manager, &point, object) == nullptr && g_real_calls == 2, "a manager, no volume: null, as before");
    check(missing == 0, "nothing counted while there is a manager");

    object[0x60] = 0xFF; object[0x62] = 0xFF;       // the neighbours must not leak into the answer
    object[0x61] = 0;
    check(ask(nullptr, &point, object) == nullptr, "no manager, last answer outside: outside");
    object[0x61] = 1;
    check(ask(nullptr, &point, object) != nullptr, "no manager, last answer inside: still inside");
    check(g_real_calls == 2, "the real function was not called without a manager");
    check(missing == 2, "both counted");

    std::printf("volumeguard: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
