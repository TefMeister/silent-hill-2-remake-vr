// steadylight_test.cpp -- the held brightness and the switch file's text (src/steadylight_math.h, SH2-160). Run by tests/run.sh. No game.
#include <cmath>
#include <cstdio>

#include "../src/steadylight_math.h"

using namespace sh2vr::steadylight;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static bool near(float a, float b) { return std::fabs(a - b) < 1e-4f * (1.0f + std::fabs(b)); }

int main() {
    check(near(held_point(1.0f, 100.0f, 0.5f, false), 10.0f), "light levels: halfway between 1 and 100 is 10");
    check(near(held_point(2.0f, 8.0f, 0.5f, true), 5.0f), "exposure steps: halfway between 2 and 8 is 5");
    check(near(held_point(-3.0f, 5.0f, 0.5f, true), 1.0f), "exposure steps may be below nought");
    check(near(held_point(0.03f, 8.0f, 0.0f, false), 0.03f) && near(held_point(0.03f, 8.0f, 1.0f, false), 8.0f), "the ends are the volume's own");
    check(near(held_point(8.0f, 0.03f, 0.0f, false), 0.03f), "ends the wrong way round are turned");
    check(near(held_point(1.0f, 100.0f, 7.0f, false), 100.0f) && near(held_point(1.0f, 100.0f, -1.0f, false), 1.0f), "a point outside 0..1 is held at the end");
    check(near(held_point(0.0f, 4.0f, 0.5f, false), 2.0f), "a lowest of nought: a straight line, no logarithm of nought");
    for (float p = 0.0f; p <= 1.0f; p += 0.1f) {
        const float v = held_point(0.5f, 6.0f, p, false);
        check(v >= 0.5f - 1e-5f && v <= 6.0f + 1e-5f, "always inside the volume's own range");
    }
    check(already_still(1.0f, 1.0f) && already_still(1200.0f, 1200.05f) && !already_still(1.0f, 1.01f), "one value already");

    check(near(exposure_steps(0.03125f), 5.0f), "the mannequin room: 5 steps = the lowest brightness step 3, less the bias -2");
    check(std::fabs(exposure_steps(0.00129f) - 9.6f) < 0.01f, "the street: 9.6 steps = the highest brightness step 7.6, less the bias -2");
    check(near(exposure_steps(1.0f), 0.0f) && near(exposure_steps(0.0f), 0.0f) && near(exposure_steps(-3.0f), 0.0f), "1 is nought steps; nought or less is no reading, never a logarithm of it");
    check(std::fabs((exposure_steps(0.00129f) - exposure_steps(0.03125f)) - 4.6f) < 0.01f, "street against room: 4.6 steps, a picture 24 times brighter in the room");

    Wanted w = parse("", 0, 0.5f);
    check(w.mode == 0 && near(w.point, 0.5f), "no text: the build's own");
    w = parse("2 0.3\n", 0, 0.5f);
    check(w.mode == 2 && near(w.point, 0.3f), "mode and point");
    w = parse("1", 0, 0.5f);
    check(w.mode == 1 && near(w.point, 0.5f), "mode alone keeps the default point");
    w = parse("2 7", 0, 0.5f);
    check(w.mode == 2 && near(w.point, 0.5f), "a point outside 0..1 is not taken");
    w = parse("9", 2, 0.5f);
    check(w.mode == 0, "an unknown mode is off, never a guess");
    w = parse("hold", 2, 0.5f);
    check(w.mode == 0, "words are off");

    std::printf("steadylight_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
