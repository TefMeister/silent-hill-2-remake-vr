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
    // a new gun, not in the list (F-779): loaded, put away, drawn again
    {
        sh2vr::OwedRounds o; int in_gun = 10, given = 0; bool listed = false;
        auto frames = [&](const void* gun, const void* kind, int n = 60) { for (int i = 0; i < n; ++i) if (const int b = o.tick(gun, kind, in_gun, listed, 1 / 90.0f); b > 0) { in_gun = b; ++given; } };
        frames(&pistol, &g_pass); o.owe(&g_pass, 10); frames(&pistol, &g_pass); check(given == 0 && in_gun == 10, "nothing is given while it stays in the hand");
        frames(nullptr, nullptr); in_gun = 0; frames(&shotgun, &g_fail); check(given == 0 && in_gun == 0, "another kind of gun gets nothing");
        frames(nullptr, nullptr); frames(&pistol, &g_pass); check(given == 1 && in_gun == 10, "drawn again empty: its rounds are back");
        in_gun = 0; frames(&pistol, &g_pass); check(given == 1, "shot empty in the hand: not given a second time in the same draw");
        o.owe(&g_pass, 7); frames(nullptr, nullptr); in_gun = 3; frames(&pistol, &g_pass); check(given == 1 && o.owed == 0, "the game kept some itself: ours is forgotten");
        o.owe(&g_pass, 7); listed = true; frames(&pistol, &g_pass); check(o.owed == 0, "in the list after its first shot: ours is forgotten");
        listed = false; o.owe(&g_pass, 7); o.forget(); frames(nullptr, nullptr); in_gun = 0; frames(&pistol, &g_pass); check(given == 1, "another James: nothing is owed");
    }
    // a placed gun comes with seven in it (SH2-151, Tefa 2026-12-29)
    {
        sh2vr::OwedRounds o; int in_gun = 0, given = 0; bool listed = false;
        auto frames = [&](const void* gun, const void* kind, int n = 60) { for (int i = 0; i < n; ++i) if (const int b = o.tick(gun, kind, in_gun, listed, 1 / 90.0f); b > 0) { in_gun = b; ++given; } };
        o.comes_with(&g_pass, 7); frames(&pistol, &g_pass, 10); check(given == 0, "not before the game had its moment with the drawn gun");
        frames(&pistol, &g_pass); check(given == 1 && in_gun == 7, "its first draw: seven in it");
        in_gun = 0; frames(&pistol, &g_pass); check(given == 1, "the magazine taken out in the hand: no second seven");
        o.forget(); listed = true; o.comes_with(&g_pass, 7); frames(nullptr, nullptr); frames(&pistol, &g_pass); check(given == 1 && o.owed == 0, "a gun that was fired once and is empty gets nothing after a load");
        listed = false; in_gun = 4; o.comes_with(&g_pass, 7); frames(nullptr, nullptr); frames(&pistol, &g_pass); check(given == 1 && in_gun == 4 && o.owed == 0, "nor one that holds some");
        in_gun = 0; o.comes_with(&g_pass, 7); frames(nullptr, nullptr); frames(&pistol, &g_pass); check(given == 2 && in_gun == 7, "saved before the first shot, loaded: the seven are there again");
        o.owe(&g_pass, 10); o.comes_with(&g_pass, 7); check(o.owed == 10, "rounds loaded by hand rule over the seven");
        frames(&pistol, &g_pass, 200); o.forget(); in_gun = 0; frames(&pistol, &g_pass); o.comes_with(&g_pass, 7); frames(&pistol, &g_pass, 3); check(given == 3 && in_gun == 7, "already in the hand when it is said: given at once");
    }
    // b229 (Tefa, b228: "reappears with the slide pulled back"): while its seven are on their way it is not an empty gun
    {
        sh2vr::OwedRounds o; int in_gun = 0; const float dt = 1 / 90.0f;
        o.tick(nullptr, nullptr, -1, false, dt);
        check(!o.filling(nullptr, nullptr, -1), "no gun in the hand: nothing on its way");
        o.comes_with(&g_pass, 7);
        int waited = 0;
        for (int i = 0; i < 60 && in_gun == 0; ++i) { if (const int b = o.tick(&pistol, &g_pass, in_gun, false, dt); b > 0) in_gun = b; else if (o.filling(&pistol, &g_pass, in_gun)) ++waited; else check(false, "every picture until the seven are in says: on their way"); }
        check(in_gun == 7 && waited > 20, "from its first picture in the hand to the seven");
        check(!o.filling(&pistol, &g_pass, in_gun), "seven in it: over");
        check(!o.filling(&pistol, &g_pass, 0), "shot empty later: that IS an empty gun, its slide stays back");
        sh2vr::OwedRounds none; none.tick(&pistol, &g_pass, 0, false, dt);
        check(!none.filling(&pistol, &g_pass, 0), "an empty gun nobody owes anything is empty");
        o.comes_with(&g_pass, 7); o.tick(&shotgun, &g_fail, 0, false, dt);
        check(!o.filling(&shotgun, &g_fail, 0), "another gun in the hand is not the one");
    }
    std::printf("loadedrounds: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
