// modeguard_test.cpp -- the two calls of modeguard.cpp (SH2-145), really run: a caller as at exe + 0x2AD52A2 (rcx = the asker, then
// lea rcx, [rax + 0xC8] and the list question without a test), its call pointed at our jump. Run by tests/run.sh. No game.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../src/modeguard_calls.h"
#include "../src/nearpage.h"

namespace mc = sh2vr::modeguard_calls;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

struct List { uint8_t fallback; uint8_t pad[7]; void** data; int32_t num; };   // what exe + 0xB85740 reads
static bool list_says(const List* l) { for (int i = 0; i < l->num; ++i) if (l->data[i] != nullptr) return l->fallback == 0; return l->fallback != 0; }

alignas(16) static uint8_t g_manager[mc::NOTHING_SIZE], g_nothing[mc::NOTHING_SIZE];
static void* g_asker; static bool g_has; static int g_missing;
static uint8_t* stand_in(void* asker) { g_asker = asker; if (g_has) return g_manager; ++g_missing; return g_nothing; }

int main() {
    uint8_t* page = sh2vr::page_near(reinterpret_cast<const uint8_t*>(&main), 0x70000000ull);
    check(page != nullptr, "a page within reach");
    if (page == nullptr) return 1;
    uint8_t *jump = page, *real = page + 0x40, *list = page + 0x60, *game = page + 0x80;
    mc::write_jump(jump, reinterpret_cast<const void*>(&stand_in));
    const uint8_t ret_null[] = {0x31, 0xC0, 0xC3};                      // the game's own question without a game mode: null
    std::memcpy(real, ret_null, sizeof ret_null);
    mc::write_jump(list, reinterpret_cast<const void*>(&list_says));
    uint8_t caller[] = {
        0x48, 0x83, 0xEC, 0x28,                                         //  0 sub rsp, 0x28
        0xE8, 0, 0, 0, 0,                                               //  4 call the question
        0x48, 0x8D, 0x88, 0xC8, 0x00, 0x00, 0x00,                       //  9 lea rcx, [rax + 0xC8]
        0xE8, 0, 0, 0, 0,                                               // 16 call the list
        0x48, 0x83, 0xC4, 0x28, 0xC3,                                   // 21 add rsp, 0x28; ret
    };
    auto rel = [&](size_t at, const uint8_t* to) { const int32_t r = static_cast<int32_t>(to - (game + at + 5)); std::memcpy(caller + at + 1, &r, 4); };
    rel(4, real); rel(16, list);
    std::memcpy(game, caller, sizeof caller);
    check(mc::as_found(game + 4, real), "the call as found is known");
    check(!mc::as_found(game + 4, real + 1), "a call to something else is not");
    check(!mc::as_found(game + 16, list), "a call with a test or other code behind it is not");
    uint8_t other[sizeof caller]; std::memcpy(other, caller, sizeof other); other[11] = 0x89;
    std::memcpy(game + 0x40, other, sizeof other);
    check(!mc::as_found(game + 0x44, real), "one byte different behind it: not touched");
    rel(4, jump);                                                       // what install() does to the four bytes
    std::memcpy(game, caller, sizeof caller);
    DWORD old = 0;
    check(VirtualProtect(page, 0x1000, PAGE_EXECUTE_READ, &old) != 0, "the page may run");
    FlushInstructionCache(GetCurrentProcess(), page, 0x1000);
    auto tick = reinterpret_cast<bool (*)(void* asker)>(game);

    int me = 0, enemy = 0; void* one[] = {&enemy};
    auto* l = reinterpret_cast<List*>(g_manager + mc::LIST_AT);
    g_has = true; *l = {0, {}, one, 1};
    check(tick(&me) && g_asker == &me, "a manager with something in its list: yes, and the asker was handed on");
    *l = {0, {}, nullptr, 0};
    check(!tick(&me) && g_missing == 0, "a manager with an empty list: no, nothing counted");
    g_has = false;
    check(!tick(&me) && g_missing == 1, "no manager: no crash, the answer is no, counted once");
    bool clean = true; for (uint8_t b : g_nothing) clean = clean && b == 0;
    check(clean && mc::LIST_AT + sizeof(List) <= mc::NOTHING_SIZE, "the zeros reach past the list and stay zeros");
    std::printf("modeguard_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
