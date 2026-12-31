// tickguard_test.cpp -- the function-table entry of tickguard.cpp (SH2-145), really run: an object whose table holds a tick, the entry
// pointed at a stand-in that leaves the tick out when "the world has no game mode", exactly as tickguard.cpp's stand-ins do.
// Run by tests/run.sh. No game.
#include <windows.h>

#include <cstdint>
#include <cstdio>

#include "../src/tickguard_slots.h"

namespace ts = sh2vr::tickguard_slots;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

struct Thing { void** table; bool has_mode; int ticks; float last; uintptr_t third, fourth; };
static void real_tick(void* self, float delta, uintptr_t third, uintptr_t fourth) { auto* t = static_cast<Thing*>(self); ++t->ticks; t->last = delta; t->third = third; t->fourth = fourth; }
static void other_tick(void*, float, uintptr_t, uintptr_t) {}
static ts::Tick g_real = nullptr;
static int g_left_out = 0;
static void stand_in(void* self, float delta, uintptr_t third, uintptr_t fourth) {
    if (static_cast<Thing*>(self)->has_mode) { g_real(self, delta, third, fourth); return; }
    ++g_left_out;
}
static void tick_through_table(Thing& t, float delta) { reinterpret_cast<ts::Tick>(t.table[3])(&t, delta, 7, 9); }

int main() {
    // a function table on a read-only page, as the game's tables are
    void** table = static_cast<void**>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    check(table != nullptr, "a page for the table");
    if (table == nullptr) return 1;
    for (int i = 0; i < 8; ++i) table[i] = reinterpret_cast<void*>(&other_tick);
    table[3] = reinterpret_cast<void*>(&real_tick);
    DWORD old = 0;
    VirtualProtect(table, 0x1000, PAGE_READONLY, &old);

    Thing t{table, true, 0, 0.0f, 0, 0};
    tick_through_table(t, 0.5f);
    check(t.ticks == 1 && t.last == 0.5f && t.third == 7 && t.fourth == 9, "before: the game's tick runs with all four values");

    check(!ts::point(&table[2], reinterpret_cast<void*>(&real_tick), reinterpret_cast<void*>(&stand_in)), "an entry that holds something else is refused");
    check(table[2] == reinterpret_cast<void*>(&other_tick), "and left as it was");

    g_real = &real_tick;
    check(ts::point(&table[3], reinterpret_cast<void*>(&real_tick), reinterpret_cast<void*>(&stand_in)), "the entry that holds the tick is pointed at the stand-in");
    MEMORY_BASIC_INFORMATION mbi{};
    VirtualQuery(table, &mbi, sizeof mbi);
    check(mbi.Protect == PAGE_READONLY, "the table's page is read-only again");

    tick_through_table(t, 0.25f);
    check(t.ticks == 2 && t.last == 0.25f && t.third == 7 && t.fourth == 9 && g_left_out == 0, "with a game mode: the game's tick, untouched");
    t.has_mode = false;
    tick_through_table(t, 0.125f);
    tick_through_table(t, 0.125f);
    check(t.ticks == 2 && g_left_out == 2, "without a game mode: left out and counted");
    t.has_mode = true;
    tick_through_table(t, 1.0f);
    check(t.ticks == 3 && t.last == 1.0f, "the game mode back: the tick runs again");

    check(!ts::point(&table[3], reinterpret_cast<void*>(&real_tick), reinterpret_cast<void*>(&stand_in)), "a second go finds the entry changed and touches nothing");
    check(!ts::point(reinterpret_cast<void**>(static_cast<uintptr_t>(8)), nullptr, nullptr), "an address that cannot be read is a no, not a crash");

    std::printf("tickguard_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
