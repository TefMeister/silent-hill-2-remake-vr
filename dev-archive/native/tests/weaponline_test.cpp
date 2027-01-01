// weaponline_test.cpp -- the held weapon as points on a line (src/weaponline.h; SH2-233). Run by tests/run.sh. No game.
#include <cmath>
#include <cstdio>

#include "../src/weaponline.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static bool near(double a, double b, double by = 1e-6) { return std::fabs(a - b) <= by; }

int main() {
    using namespace sh2vr::weaponline;
    P out[MOST]; bool has[MOST];
    // a steel pipe, 80 cm, held at its end: the middle 40 cm in front of the hand, the ball 42 cm
    check(points({0, 0, 100}, {40, 0, 100}, 42.0, out, has) == 2, "a pipe held at its end: its middle and its tip");
    check(has[MIDDLE] && has[TIP] && !has[BUTT], "no butt behind the hand");
    check(near(out[TIP].x, 40 + 37.8) && near(out[TIP].y, 0) && near(out[TIP].z, 100), "the tip 0.9 of the ball past the middle, on the line from the hand");
    // a rifle, 110 cm, the grip 20 cm behind its middle
    check(points({0, 0, 100}, {0, 20, 100}, 58.0, out, has) == 3, "a rifle: middle, tip and butt");
    check(near(out[TIP].y, 20 + 52.2) && near(out[BUTT].y, 20 - 52.2), "the tip in front, the butt 32 cm behind the hand");
    // a pistol: the middle 6 cm from the hand, a 12 cm ball
    check(points({0, 0, 0}, {6, 0, 0}, 12.0, out, has) == 2 && !has[BUTT], "a pistol has a tip and no butt");
    // the hand at the very middle
    check(points({0, 0, 0}, {1, 1, 1}, 30.0, out, has) == 1 && has[MIDDLE], "the hand at the middle: the middle alone, no direction made up");
    // a ball the game blew up
    points({0, 0, 0}, {50, 0, 0}, 400.0, out, has);
    check(near(out[TIP].x, 160.0), "a blown-up ball never reaches more than 110 cm from the middle");
    check(points({0, 0, 0}, {50, 0, 0}, 0.0, out, has) == 0 && points({0, 0, 0}, {50, 0, 0}, std::nan(""), out, has) == 0, "no ball, no points");
    // any direction
    points({10, 10, 10}, {10, 10, 50}, 40.0, out, has);
    check(near(out[TIP].z, 86.0) && near(out[TIP].x, 10.0), "a weapon pointing up: the tip above");
    check(swing(300.0) && !swing(200.0), "a point over 2.5 m/s is a swing, left to the melee");
    std::printf("weaponline: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
