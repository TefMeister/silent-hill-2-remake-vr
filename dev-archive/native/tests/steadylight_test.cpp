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

    const Defaults D{3, 0.5f, 1.0f, 0.4f};   // the test's own numbers, not the build's
    Wanted w = parse("", D, false);
    check(w.mode == 3 && near(w.point, 1.0f) && near(w.inside, 0.4f), "no file: the build's own: by place, the sky's point and the roof's point");
    w = parse("", Defaults{2, 0.5f, 1.0f, 0.4f}, false);
    check(w.mode == 2 && near(w.point, 0.5f), "no file, a build that holds at one point: that point");
    w = parse("2 0.3\n", D, true);
    check(w.mode == 2 && near(w.point, 0.3f), "mode and point");
    w = parse("1", D, true);
    check(w.mode == 1 && near(w.point, 0.5f), "mode alone keeps the default point");
    w = parse("2 7", D, true);
    check(w.mode == 2 && near(w.point, 0.5f), "a point outside 0..1 is not taken");
    w = parse("9", D, true);
    check(w.mode == 0, "an unknown mode is off, never a guess");
    w = parse("hold", D, true);
    check(w.mode == 0, "words are off");
    w = parse("", D, true);
    check(w.mode == 0, "an empty file is off: the way to switch a by-place build off");
    w = parse("0", D, true);
    check(w.mode == 0, "0 is off");
    w = parse("3", D, true);
    check(w.mode == 3 && near(w.point, 1.0f) && near(w.inside, 0.4f), "by place alone: both default points");
    w = parse("3 0.9 0.25", D, true);
    check(w.mode == 3 && near(w.point, 0.9f) && near(w.inside, 0.25f), "by place with both points");
    w = parse("3 0.9 4", D, true);
    check(w.mode == 3 && near(w.point, 0.9f) && near(w.inside, 0.4f), "an inside point outside 0..1 is not taken");

    // under a roof or under the sky: 5 lines upwards, 4 or more = roof, 1 or fewer = sky
    check(read_place(5, 5, 4, Place::OUTSIDE, 4, 1, 3) == Place::INSIDE && read_place(4, 5, 3, Place::OUTSIDE, 4, 1, 3) == Place::INSIDE, "a roof and walls around: a room");
    check(read_place(0, 5, 4, Place::INSIDE, 4, 1, 3) == Place::OUTSIDE && read_place(1, 5, 0, Place::INSIDE, 4, 1, 3) == Place::OUTSIDE, "nearly no line upwards met anything: the sky (one may meet a wall or a sign)");
    check(read_place(2, 5, 4, Place::INSIDE, 4, 1, 3) == Place::INSIDE && read_place(3, 5, 4, Place::OUTSIDE, 4, 1, 3) == Place::OUTSIDE, "in between decides nothing: the place stays");
    check(read_place(4, 5, 1, Place::OUTSIDE, 4, 1, 3) == Place::OUTSIDE && read_place(5, 5, 2, Place::OUTSIDE, 4, 1, 3) == Place::OUTSIDE, "b236: an awning on the street (a roof, open sides) is NOT a room: the street stays the street");
    check(read_place(5, 5, 2, Place::INSIDE, 4, 1, 3) == Place::INSIDE, "a wide hall (a roof, the walls far off) stays inside when James came in from inside");
    check(read_place(3, 5, 4, Place::UNKNOWN, 4, 1, 3) == Place::INSIDE && read_place(2, 5, 4, Place::UNKNOWN, 4, 1, 3) == Place::OUTSIDE && read_place(5, 5, 1, Place::UNKNOWN, 4, 1, 3) == Place::OUTSIDE, "the first look has to decide: a roof over more than half AND walls is inside");
    check(read_place(0, 0, 4, Place::INSIDE, 4, 1, 3) == Place::INSIDE, "no lines sent: nothing decided");

    PlaceState ps;
    check(place_step(ps, Place::UNKNOWN, 0.2f, 0.6f) == false && ps.now == Place::UNKNOWN, "no reading: still unknown");
    check(place_step(ps, Place::OUTSIDE, 0.2f, 0.6f) && ps.now == Place::OUTSIDE, "the first place is taken at once");
    check(!place_step(ps, Place::INSIDE, 0.2f, 0.6f) && !place_step(ps, Place::INSIDE, 0.2f, 0.6f) && ps.now == Place::OUTSIDE, "two looks of roof: not yet");
    check(place_step(ps, Place::INSIDE, 0.2f, 0.6f) && ps.now == Place::INSIDE, "the third in a row: inside");
    check(!place_step(ps, Place::OUTSIDE, 0.2f, 0.6f) && !place_step(ps, Place::INSIDE, 0.2f, 0.6f) && !place_step(ps, Place::OUTSIDE, 0.2f, 0.6f) && !place_step(ps, Place::OUTSIDE, 0.2f, 0.6f) && ps.now == Place::INSIDE,
          "a look back inside starts the count again");
    check(place_step(ps, Place::OUTSIDE, 0.2f, 0.6f) && ps.now == Place::OUTSIDE, "and three in a row do it");

    check(near(slide(0.4f, 1.0f, 0.1f, 1.5f), 0.4f + 0.1f / 1.5f), "the point slides up a little each step");
    check(near(slide(1.0f, 0.4f, 0.1f, 1.5f), 1.0f - 0.1f / 1.5f), "and down");
    check(near(slide(0.98f, 1.0f, 0.1f, 1.5f), 1.0f) && near(slide(0.41f, 0.4f, 0.1f, 1.5f), 0.4f), "never past where it is going");
    check(near(slide(0.4f, 1.0f, 0.1f, 0.0f), 1.0f), "no sliding time: at once");
    { float p = 0.4f; int n = 0; while (p < 1.0f && n < 100) { p = slide(p, 1.0f, 0.1f, 1.5f); ++n; } check(n == 9, "roof to sky (0.4 to 1): 0.9 s of a 1.5 s full slide"); }

    check(near(inside_fraction(1.0f, 1.0f, 0.2f), 0.0f) && near(inside_fraction(0.2f, 1.0f, 0.2f), 1.0f) && near(inside_fraction(0.6f, 1.0f, 0.2f), 0.5f), "how far under the roof the slide is: 0 sky, 1 roof, halfway in between");
    check(near(inside_fraction(0.1f, 1.0f, 0.2f), 1.0f) && near(inside_fraction(1.2f, 1.0f, 0.2f), 0.0f) && near(inside_fraction(0.5f, 0.5f, 0.5f), 0.0f), "never outside 0..1; the same point for both places = nothing to do");
    check(near(window_scale(1.0f, 0.5f, 0.0f), 1.0f) && near(window_scale(1.0f, 0.5f, 1.0f), 0.5f) && near(window_scale(1.0f, 0.5f, 0.5f), 0.75f), "the bright parts: the volume's own under the sky, the target under a roof, a straight line between");
    check(near(window_scale(0.8f, 0.5f, 0.0f), 0.8f), "a volume with its own value keeps it under the sky");

    check(near(wanted_exposure_steps(7.6f, -2.0f), 9.6f), "the street: held at step 7.6 with bias -2, the picture's exposure is 9.6 steps");
    check(holds(exposure_steps(0.00129f), 7.6f, -2.0f, 0.3f), "the street as measured stands where a hold at the highest puts it: outside does not change");
    check(!holds(exposure_steps(0.03125f), 4.84f, -2.0f, 0.3f), "the room as the game left it (5 steps) is NOT where the roof's point (6.84) puts it");
    check(near(held_point(3.0f, 7.6f, 0.4f, true), 4.84f), "the roof's point 0.4 in the mannequin house's range 3 to 7.6: step 4.84, 1.84 steps darker than the game's 3");

    std::printf("steadylight_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
