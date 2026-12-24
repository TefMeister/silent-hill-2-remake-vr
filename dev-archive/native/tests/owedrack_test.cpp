// owedrack_test.cpp -- the shipped src/owedrack.h (the rack a pistol still owes) through whole stories, ticked as rack.cpp
// ticks it. The fault it was written for (SH2-112, DC-010): a fresh magazine in an empty pistol, no rack, to the hip and
// out again: it fired. Build and run: bash dev-archive/native/tests/run.sh
#include <cstdio>

#include "../src/owedrack.h"

using sh2vr::OwedRack;

namespace {
int g_fail = 0;
void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what); if (!ok) ++g_fail; }

int james, james_after_a_load, pistol_a, pistol_b;   // only their addresses count
constexpr float DT = 1.0f / 72.0f;

struct Play {
    OwedRack r;
    const void* player = &james;
    int new_player = 0, game_reloaded = 0;
    void run(const void* pistol, int rounds, bool mag_out = false, int ticks = 72) {
        for (int i = 0; i < ticks; ++i) {
            const auto w = r.tick(player, pistol, rounds, mag_out, DT);
            new_player += w == OwedRack::NEW_PLAYER;
            game_reloaded += w == OwedRack::GAME_RELOADED;
        }
    }
    // the empty pistol, its magazine out, a new one in: reload.cpp says need() in the tick of the insert, before rack.cpp's tick
    void dry_reload(const void* pistol) { run(pistol, 0); run(pistol, 0, true); r.need(); run(pistol, 7); }
    bool blocks() const { return r.blocks(true); }
};
} // namespace

int main() {
    { Play p; p.dry_reload(&pistol_a); check(p.blocks() && p.game_reloaded == 0, "a magazine into the empty pistol: the trigger waits, our own rounds are no reload of the game's"); }
    { Play p; p.dry_reload(&pistol_a); p.run(nullptr, -1); p.run(&pistol_b, 7); check(p.blocks(), "SH2-112: put away and drawn again (a fresh actor): the slide is still owed"); }
    { Play p; p.dry_reload(&pistol_a); p.run(&pistol_b, 7); check(p.blocks(), "one pistol actor straight after the other, no empty hand between: still owed"); }
    { Play p; p.dry_reload(&pistol_a); p.run(nullptr, -1); check(!p.blocks() && p.r.owed, "put away: another gun's trigger is not held back meanwhile"); }
    { Play p; p.dry_reload(&pistol_a); p.r.racked(); p.run(nullptr, -1); p.run(&pistol_b, 7); check(!p.blocks(), "racked, put away, drawn: nothing owed"); }
    { Play p; p.dry_reload(&pistol_a); p.run(&pistol_a, 0, true); p.run(&pistol_a, 7); check(p.blocks() && p.game_reloaded == 0, "still owed, the magazine out and in again: still owed"); }
    { Play p; p.dry_reload(&pistol_a); p.run(nullptr, -1); p.run(&pistol_b, 0, false, 5); p.run(&pistol_b, 7); check(p.blocks() && p.game_reloaded == 0, "the fresh actor gets its rounds a few ticks after the draw: no reload, still owed"); }
    { Play p; p.dry_reload(&pistol_a); p.player = &james_after_a_load; p.run(&pistol_b, 7); check(!p.blocks() && p.new_player == 1, "a load with the pistol in the hand: forgotten, said once"); }
    { Play p; p.dry_reload(&pistol_a); p.run(nullptr, -1); p.player = &james_after_a_load; p.run(nullptr, -1); p.run(&pistol_b, 7); check(!p.blocks() && p.new_player == 1, "a load with the pistol put away: forgotten"); }
    { Play p; p.dry_reload(&pistol_a); p.player = nullptr; p.run(nullptr, -1); p.player = &james; p.run(&pistol_b, 7); check(!p.blocks(), "no player for a while, then one at the same address: forgotten"); }
    { Play p; p.dry_reload(&pistol_a); p.run(&pistol_a, 3); p.run(&pistol_a, 10); check(!p.blocks() && p.game_reloaded == 1, "the game's own reload (more rounds, our magazine never out): forgotten"); }
    { Play p; p.dry_reload(&pistol_a); check(!p.r.blocks(false) && p.r.blocks(true), "the headset off: the trigger is free; on again: still owed"); }
    { Play p; p.run(&pistol_a, 0); p.run(&pistol_a, 10); check(p.game_reloaded == 0 && p.new_player == 0, "nothing owed: a reload or the first player says nothing"); }
    std::printf("owedrack_test: %s\n", g_fail == 0 ? "all passed" : "FAILED");
    return g_fail == 0 ? 0 : 1;
}
