// emptywatch_test.cpp -- the hand stays empty (src/emptywatch.h; SH2-117, SH2-118). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/emptywatch.h"

using namespace sh2vr;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

// runs s seconds at 90 a second; the hand is full from from_s to until a put-back; returns the put-backs asked
static int run(EmptyWatch& w, float s, float from_s, bool takes = true, int* gave_up = nullptr) {
    int n = 0; bool full = false, came = false;
    for (float t = 0; t < s; t += 1 / 90.0f) {
        if (!came && t >= from_s) { full = true; came = true; }
        const auto d = w.tick(1 / 90.0f, full, false);
        if (d == EmptyWatch::PUT_BACK) { ++n; if (takes) full = false; }
        if (d == EmptyWatch::GAVE_UP && gave_up != nullptr) ++*gave_up;
    }
    return n;
}

int main() {
    { EmptyWatch w; w.after_load(25); check(run(w, 40, 10) == 1 && !w.on(), "a weapon 10 s after the load goes back once, then the watch ends"); }
    { EmptyWatch w; w.after_load(25); check(run(w, 40, 0) == 1, "a weapon there from the start goes back"); }
    { EmptyWatch w; w.after_load(25); check(run(w, 40, 30) == 0, "after the watch the game's weapon is left alone"); }
    { EmptyWatch w; w.after_load(25); w.tick(0.01f, false, true); check(!w.on() && run(w, 5, 1) == 0, "the player's grip ends the watch: what he draws stays"); }
    { int up = 0; EmptyWatch w; w.after_load(25); check(run(w, 20, 5, false, &up) == EmptyWatch::TRIES && up == 1 && !w.on(), "a weapon that will not go: 4 tries, said once, never a loop"); }
    { EmptyWatch w; w.after_put_away(); int n = 0;                // 0.3 s until the put-away shows, then empty, then the game draws at 0.8 s
      bool full = true, away = false, came = false; for (float t = 0; t < 4; t += 1 / 90.0f) { if (!away && t > 0.3f) { away = true; full = false; } if (!came && t > 0.8f) { came = true; full = true; }
          if (w.tick(1 / 90.0f, full, false) == EmptyWatch::PUT_BACK) { ++n; full = false; } }
      check(n == 1, "the put-away itself is not taken for a weapon that came; the one the game draws goes back"); }
    { EmptyWatch w; w.after_put_away(); check(run(w, 6, 3) == 0, "a weapon 3 s after a put-away is left alone"); }
    { EmptyWatch w; check(run(w, 5, 1) == 0, "no watch, nothing done"); }
    std::printf("emptywatch: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
