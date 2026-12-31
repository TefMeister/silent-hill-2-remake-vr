// gungiven_test.cpp -- the shipped src/gungiven.h (a gun just picked up goes into the hand) through whole stories (SH2-206, b226).
// Build and run: bash dev-archive/native/tests/run.sh gungiven
#include <cstdio>

#include "../src/gungiven.h"

using sh2vr::GunGiven;

namespace {
int g_fail = 0;
void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what); if (!ok) ++g_fail; }
int look(GunGiven& g, int a, int b, int c) { const int now[GunGiven::GUNS] = {a, b, c}; return g.look(now); }
} // namespace

int main() {
    { GunGiven g; check(look(g, 0, 0, 0) == -1, "nothing yet"); check(look(g, 0, 0, 0) == -1, "still nothing");
      check(look(g, 1, 0, 0) == 0, "the pistol taken: into the hand"); check(look(g, 1, 0, 0) == -1, "said once");
      check(look(g, 1, 1, 0) == 1, "then the shotgun"); check(look(g, 1, 1, 1) == 2, "then the rifle"); }
    { GunGiven g; check(look(g, 1, 1, 0) == -1, "a save with two guns: no gift"); check(look(g, 1, 1, 1) == 2, "the third found later is one"); }
    { GunGiven g; check(look(g, -1, -1, -1) == -1 && look(g, 1, 0, 0) == -1, "could not be asked, then he has it: taken down only"); }
    { GunGiven g; look(g, 0, 0, 0); check(look(g, -1, 0, 0) == -1, "one look fails"); check(look(g, 1, 0, 0) == 0, "and the gift is still seen after it"); }
    { GunGiven g; look(g, 0, 0, 0); look(g, 1, 0, 0); g.new_player(); check(look(g, 1, 0, 0) == -1, "a load: what he has is his"); }
    { GunGiven g; look(g, 0, 0, 0); look(g, 1, 0, 0); check(look(g, 0, 0, 0) == -1 && look(g, 1, 0, 0) == 0, "taken from him and found again"); }
    std::printf(g_fail == 0 ? "ALL PASS\n" : "%d FAILED\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
