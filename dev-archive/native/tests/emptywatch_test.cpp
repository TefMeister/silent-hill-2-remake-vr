// emptywatch_test.cpp -- the hand stays empty (src/emptywatch.h; SH2-117, SH2-118). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/emptywatch.h"

using namespace sh2vr;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static constexpr float DT = 1 / 90.0f;

struct Run { int backs = 0, gave_up = 0; bool full = false; };
// s seconds at 90 a second; at `comes` a weapon comes into the hand, at `his` (under 0 = never) the player does something
static Run run(EmptyWatch& w, float s, float comes, float his = -1.0f, bool goes_back = true, bool full = false) {
    Run r; r.full = full; bool came = false, did = false;
    for (float t = 0; t < s; t += DT) {
        if (!came && comes >= 0 && t >= comes) { r.full = true; came = true; }
        const bool now = !did && his >= 0 && t >= his; if (now) did = true;
        const auto d = w.tick(DT, r.full, now);
        if (d == EmptyWatch::PUT_BACK) { ++r.backs; if (goes_back) r.full = false; }
        if (d == EmptyWatch::GAVE_UP) ++r.gave_up;
    }
    return r;
}

int main() {
    { EmptyWatch w; w.after_load(); check(run(w, 40, 10).backs == 1 && w.on(), "a weapon 10 s after the load goes back"); }
    { EmptyWatch w; w.after_load(); check(run(w, 400, 330).backs == 1, "and so does one after five and a half minutes"); }
    { EmptyWatch w; w.after_load(); check(run(w, 40, 0).backs == 1, "a weapon there from the start goes back"); }
    { EmptyWatch w; w.after_load(); const auto a = run(w, 10, 5, 4.5f); check(a.backs == 0 && a.full && !w.on(), "a weapon half a second after the player's grip is his"); }
    { EmptyWatch w; w.after_load(); check(run(w, 20, 15, 5).backs == 1, "ten seconds after his grip it is not"); }
    { EmptyWatch w; w.after_load(); const auto a = run(w, 20, 5, -1, false); check(a.backs == EmptyWatch::TRIES && a.gave_up == 1 && !w.on(), "a weapon that will not go is asked four times, then left"); }
    { EmptyWatch w; w.after_load(); int n = 0; for (int i = 0; i < 9; ++i) n += run(w, 8, 1).backs; check(n == 9 && w.on(), "one that comes again and again goes back every time"); }
    { EmptyWatch w; w.after_put_away(); int n = 0;                // the grip that puts away; 0.3 s until it shows; the game draws at 0.8 s
      bool full = true, away = false, came = false;
      for (float t = 0; t < 4; t += DT) {
          if (!away && t > 0.3f) { away = true; full = false; }
          if (!came && t > 0.8f) { came = true; full = true; }
          if (w.tick(DT, full, false) == EmptyWatch::PUT_BACK) { ++n; full = false; } }
      check(n == 1, "the put-away itself is not taken for a weapon that came; the one the game draws goes back"); }
    { EmptyWatch w; w.tick(DT, true, true); w.after_put_away(); w.tick(DT, false, false); check(run(w, 6, 0.3f).backs == 1, "the grip that put the weapon away does not make the next one his"); }
    { EmptyWatch w; w.after_put_away(); const auto a = run(w, 6, -1, -1, true, true); check(a.backs == 0 && !w.on(), "a put-away that never happened leaves the weapon alone"); }
    { EmptyWatch w; w.after_load(); run(w, 3, 1, 0.8f);           // his gun; then the game takes it for a ladder and hands it back
      bool touched = false; for (float t = 0; t < 12; t += DT) touched |= w.tick(DT, t < 2 || t > 6, false) != EmptyWatch::NOTHING;
      check(!touched, "a gun of his that the game takes and hands back is left alone"); }
    { EmptyWatch w; check(run(w, 5, 1).backs == 0, "no watch, nothing done"); }
    std::printf("emptywatch: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
