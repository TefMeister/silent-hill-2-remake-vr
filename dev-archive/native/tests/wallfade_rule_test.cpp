// wallfade_rule_test.cpp -- the head past a wall: how dark (src/wallfade_rule.h; SH2-235). Run by tests/run.sh. No game.
#include <cmath>
#include <cstdio>

#include "../src/wallfade_rule.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static bool near(double a, double b, double by = 1e-6) { return std::fabs(a - b) <= by; }

int main() {
    using namespace sh2vr::wallfade_rule;
    const Numbers n;
    const double dt = 1.0 / 72.0;

    // where the surface stands on the line
    {
        const double wall = 37.0;
        int asked = 0;
        const double at = first_hit([&](double cm) { ++asked; return cm >= wall; }, 80.0, 5);
        check(std::fabs(at - wall) <= 80.0 / 32.0, "a wall at 37 cm on an 80 cm line is found within 2.5 cm");
        check(asked == 6, "one line for the whole length and five halvings, no more");
        asked = 0;
        check(first_hit([&](double) { ++asked; return false; }, 80.0, 5) < 0.0, "a free line: nothing there");
        check(asked == 1, "a free line costs one line only");
        check(first_hit([](double) { return true; }, 0.0, 5) < 0.0, "a line of no length is never asked");
    }

    // how dark is wanted
    check(wanted(1, 20.0, 10.0) == 0.0, "within the free lean nothing is darkened, whatever the line says");
    check(wanted(1, 60.0, -1.0) == 0.0, "60 cm over a desk, the line at head height is free: nothing (Tefa's lean)");
    check(near(wanted(1, 80.0, -1.0), 0.5) && wanted(1, 100.0, -1.0) == 1.0, "through a chain-link fence the line is free: dark from 60 to 100 cm");
    check(wanted(1, 40.0, 60.0) == 0.0, "the head 20 cm in front of the wall: clear");
    check(near(wanted(1, 48.0, 60.0), 0.0), "12 cm in front of it: the darkening starts here");
    check(near(wanted(1, 60.0, 60.0), 0.5), "at the surface: half dark");
    check(near(wanted(1, 72.0, 60.0), 1.0), "12 cm through it: fully dark");
    check(wanted(1, 470.0, 60.0) == 1.0, "4.7 m past James behind the wall (measured on b241): dark");
    check(near(wanted(1, 100.0, 110.0), 1.0) && near(wanted(1, 90.0, 110.0), 0.75), "stopped by something unseen with a wall 110 cm on: the distance still darkens, the wall's nearness never lightens it");
    check(wanted(0, 39.0, 0.0) == 0.0 && near(wanted(0, 55.0, 0.0), 0.5) && wanted(0, 70.0, 0.0) == 1.0, "no line to ask: by the plain distance, 40 to 70 cm");

    // one walk into a wall and back
    {
        State s;
        // a kerb: stopped for two frames only
        step(s, true, true, 1.0, dt); step(s, true, true, 1.0, dt);
        check(s.dark == 0.0, "stopped for two frames (a kerb): nothing yet");
        step(s, true, false, 1.0, dt);
        check(s.blocked_s == 0.0 && s.dark == 0.0, "he went on: the count starts again");
        // the wall
        double worst = 0.0, was = 0.0;
        int frames = 0;
        while (s.dark < 1.0 && frames < 400) { step(s, true, true, 1.0, dt); worst = (std::max)(worst, s.dark - was); was = s.dark; ++frames; }
        check(s.dark == 1.0, "held in the wall: fully dark");
        check(frames * dt > 0.15 + 0.15 && frames * dt < 0.15 + 0.20, "dark 0.15 s of being stopped plus a sixth of a second later");
        check(worst <= n.per_s * dt + 1e-9, "never more than a twelfth in one frame");
        // the head comes back: the wanted darkness falls with it
        step(s, true, true, 0.5, dt);
        check(s.dark < 1.0 && s.dark > 0.9, "the head comes back: lighter, softly");
        for (int i = 0; i < 40; ++i) step(s, true, true, 0.0, dt);
        check(s.dark == 0.0, "the head in front of the wall again: the picture is back, though James still leans on it");
    }
    // a cutscene, a vault, a load takes James while it is dark
    {
        State s;
        for (int i = 0; i < 60; ++i) step(s, true, true, 1.0, dt);
        check(s.dark == 1.0, "dark in the wall");
        for (int i = 0; i < 13; ++i) step(s, false, true, 1.0, dt);
        check(s.dark == 0.0 && s.blocked_s == 0.0, "James is the game's: our darkness is gone in a sixth of a second");
    }
    {
        State s;
        for (int i = 0; i < 60; ++i) step(s, true, true, 1.0, dt);
        const double d = step(s, true, true, 1.0, 0.0);
        check(d == 1.0, "a frame of no length changes nothing");
    }
    check(stopped(1.7, 0.0) && stopped(1.7, 0.5) && !stopped(1.7, 1.6) && !stopped(0.0, 0.0), "stopped = asked to go and went less than half of it");

    std::printf("wallfade_rule: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
