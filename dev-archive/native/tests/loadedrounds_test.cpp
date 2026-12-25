// loadedrounds_test.cpp -- a gun that gains rounds in the hand (src/loadedrounds.h, SH2-124). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/loadedrounds.h"

using sh2vr::LoadedRounds;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static int pistol, shotgun;

// the game's list, as the game treats it: a shot writes it, a draw reads it
struct Game {
    LoadedRounds l; int list = 6, in_gun = 0, writes = 0;
    void frames(const void* gun, int n = 90) { for (int i = 0; i < n; ++i) { const int w = l.tick(gun, gun ? in_gun : -1, 1 / 90.0f); if (w >= 0) { list = w; ++writes; } } }
    void draw(const void* gun, int late = 0) { if (late) { in_gun = 0; frames(gun, late); } in_gun = list; frames(gun); }
    void shot(const void* gun) { list = --in_gun; frames(gun); }
    void load(const void* gun, int n) { in_gun += n; frames(gun); }
};

int main() {
    { Game g; g.draw(&shotgun); g.shot(&shotgun); g.shot(&shotgun); g.load(&shotgun, 1); g.frames(nullptr); g.draw(&shotgun); check(g.in_gun == 5, "a shell loaded by hand is still there after a put-away"); }
    { Game g; g.list = 1; g.draw(&pistol); g.shot(&pistol); g.load(&pistol, 10); g.frames(nullptr); g.draw(&pistol); check(g.in_gun == 10, "and so is a magazine in an empty pistol"); }
    { Game g; g.draw(&pistol); check(g.writes == 0, "a draw writes nothing"); }
    { Game g; g.draw(&pistol, 9); check(g.writes == 0 && g.list == 6, "nor when the game puts the rounds in a tenth of a second late"); }
    { Game g; g.draw(&pistol); g.in_gun = 0; g.frames(&pistol); check(g.list == 6, "a magazine taken out leaves the list alone"); g.in_gun = 6; g.frames(&pistol); check(g.list == 6, "and the same one back in changes nothing"); }
    { Game g; g.draw(&pistol); g.in_gun = 2; g.frames(&shotgun); check(g.writes == 0, "another gun in the hand is no reload"); g.in_gun = 9; g.frames(nullptr); check(g.writes == 0, "and an empty hand neither"); }
    std::printf("loadedrounds: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
