// deathwatch_test.cpp -- the shipped src/deathwatch.h through whole stories, ticked as deathview.cpp ticks it (SH2-205, b226).
// Build and run: bash dev-archive/native/tests/run.sh deathwatch
#include <cmath>
#include <cstdio>

#include "../src/deathwatch.h"

using sh2vr::DeathWatch;
using sh2vr::eyes_over_floor;

namespace {
int g_fail = 0;
void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what); if (!ok) ++g_fail; }
constexpr float DT = 1.0f / 60.0f, BLACK_AT = 4.1f;

struct Play {
    DeathWatch w;
    int died = 0, black = 0, over = 0;
    float black_t = -1.0f;
    void run(bool known, bool same, float hp, int ticks = 1) {
        for (int i = 0; i < ticks; ++i) {
            const auto a = w.tick(known, same || i > 0, hp, DT, BLACK_AT);
            died += a == DeathWatch::DIED; black += a == DeathWatch::BLACK_NOW; over += a == DeathWatch::OVER;
            if (a == DeathWatch::BLACK_NOW) black_t = w.t;
        }
    }
};
} // namespace

int main() {
    { Play p; p.run(true, false, 100.0f, 60); p.run(true, true, 10.0f, 60); check(!p.w.dying && p.died == 0, "badly hurt is not dead");
      p.run(true, true, 0.0f); check(p.w.dying && p.died == 1, "health gone: dying in that very tick");
      p.run(true, true, 0.0f, 240); check(p.black == 0, "4.0 s after: no black yet: his fall is seen");
      p.run(true, true, 0.0f, 30); check(p.black == 1 && std::fabs(p.black_t - BLACK_AT) < 0.03f, "the black comes once, at its time");
      p.run(true, true, 0.0f, 300); check(p.black == 1 && p.died == 1, "said once each, however long he lies there");
      p.run(false, false, 0.0f); check(!p.w.dying && p.over == 1, "his world is gone: over");
      p.run(true, false, 0.0f, 30); check(!p.w.dying && p.died == 1, "the new James reads 0 before the game fills him in: not a death");
      p.run(true, true, 100.0f, 30); check(!p.w.dying, "he lives");
      p.run(true, true, 0.0f); check(p.died == 2, "and can die again"); }
    { Play p; p.run(true, false, 50.0f, 10); p.run(true, true, -8.0f); check(p.w.dying, "a blow bigger than what was left"); 
      p.run(true, true, 100.0f); check(!p.w.dying && p.over == 1, "given his health back in the same world: over"); }
    { Play p; p.run(true, false, 0.0f, 600); check(p.died == 0 && p.black == 0, "never seen alive: nothing at all"); }
    { Play p; p.run(true, false, 80.0f, 10); p.run(true, false, 0.0f); check(!p.w.dying, "another James in the tick the health reads 0: not this one's death"); }

    check(eyes_over_floor(166.0, 0.0, 0.0, 14.0) == 166.0, "standing: his eyes as they are");
    check(eyes_over_floor(8.0, 0.0, 0.0, 14.0) == 14.0, "eyes on the boards: lifted to 14 cm");
    check(eyes_over_floor(8.0, 0.0, -40.0, 14.0) == 54.0, "the player sits 40 cm lower than the centre point: the view still ends 14 cm over the floor");
    check(eyes_over_floor(8.0, 0.0, 10.0, 14.0) == 8.0, "the player stands taller: nothing to lift");
    check(eyes_over_floor(-300.0, -310.0, 0.0, 14.0) == -296.0, "a floor below the world's zero");
    std::printf(g_fail == 0 ? "ALL PASS\n" : "%d FAILED\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
