// stripfill_test.cpp -- the strips a head turn uncovers (src/stripfill_math.h, SH2-082), held against an answer worked
// out from angles alone. Run by tests/run.sh. No game.
#include <cmath>
#include <cstdio>
#include <initializer_list>

#include "../src/stripfill_math.h"

namespace m = sh2vr::stripfill_math;

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

static const double PI = 3.14159265358979323846;
static double rad(double deg) { return deg * PI / 180.0; }

// the engine's world: x forward, y right, z up; yaw grows to the right, pitch grows upward
static m::View view(double yaw_deg, double pitch_deg, double half_fov_x_deg, double half_fov_y_deg, double off_x = 0.0, double off_y = 0.0) {
    const double y = rad(yaw_deg), p = rad(pitch_deg);
    m::View v;
    v.az[0] = std::cos(p) * std::cos(y); v.az[1] = std::cos(p) * std::sin(y); v.az[2] = std::sin(p);
    v.ax[0] = -std::sin(y); v.ax[1] = std::cos(y); v.ax[2] = 0.0;
    v.ay[0] = -std::sin(p) * std::cos(y); v.ay[1] = -std::sin(p) * std::sin(y); v.ay[2] = std::cos(p);
    v.p00 = 1.0 / std::tan(rad(half_fov_x_deg)); v.p11 = 1.0 / std::tan(rad(half_fov_y_deg)); v.p20 = off_x; v.p21 = off_y;
    return v;
}

// the angle answer for a level turn with a centred view: column x looks at yaw_now + atan(nx * tan(half)); it is new
// when that lies outside yaw_last +- half
static int angle_count_right(double turn_deg, double half_deg, int w) {
    int n = 0;
    for (int x = w - 1; x >= 0; --x) {
        const double nx = (x + 0.5) / w * 2.0 - 1.0;
        const double at = turn_deg + std::atan(nx * std::tan(rad(half_deg))) * 180.0 / PI;
        if (at > half_deg) ++n; else break;
    }
    return n;
}

int main() {
    const int W = 223, H = 237;
    {   // standing still: nothing
        const m::View a = view(30.0, 5.0, 52.0, 50.0);
        const m::Strips s = m::strips(a, a, W, H);
        check(s.none(), "no turn, no strip");
    }
    for (double turn : {0.5, 2.8, 8.3, 20.0}) {   // a turn to the right uncovers the RIGHT edge, as many columns as the angles say
        const m::View last = view(100.0, 0.0, 52.0, 50.0), now = view(100.0 + turn, 0.0, 52.0, 50.0);
        const m::Strips s = m::strips(now, last, W, H);
        const int want = angle_count_right(turn, 52.0, W);
        check(s.right == want && s.left == 0 && s.top == 0 && s.bottom == 0, "a right turn: the right edge, the angle answer's width");
        const m::Strips back = m::strips(last, now, W, H);
        check(back.left == want && back.right == 0, "the same turn to the left: the left edge, the same width");
        if (s.right != want) std::printf("  turn %.1f: got %d, the angles say %d\n", turn, s.right, want);
    }
    {   // 8.3 degrees a frame (300 degrees a second at 36 frames) of a 104 degree view: a strip of real width
        const m::Strips s = m::strips(view(8.3, 0.0, 52.0, 50.0), view(0.0, 0.0, 52.0, 50.0), W, H);
        check(s.right >= 10 && s.right <= 30, "the recipe's shake uncovers ten to thirty fog columns a frame");
    }
    {   // looking up uncovers the TOP rows (row 0 is the top), looking down the bottom
        const m::Strips up = m::strips(view(0.0, 6.0, 52.0, 50.0), view(0.0, 0.0, 52.0, 50.0), W, H);
        check(up.top > 0 && up.bottom == 0 && up.left == 0 && up.right == 0, "a look up: the top rows");
        const m::Strips down = m::strips(view(0.0, -6.0, 52.0, 50.0), view(0.0, 0.0, 52.0, 50.0), W, H);
        check(down.bottom > 0 && down.top == 0, "a look down: the bottom rows");
        check(up.top == down.bottom, "up and down by the same angle: the same height");
    }
    {   // both at once: a column strip and a row strip
        const m::Strips s = m::strips(view(5.0, 4.0, 52.0, 50.0), view(0.0, 0.0, 52.0, 50.0), W, H);
        check(s.right > 0 && s.top > 0 && s.left == 0 && s.bottom == 0, "right and up: the right edge and the top");
    }
    {   // an eye whose view is off-centre (a headset's eye): the same turn, the strip still at the right, never at the left
        const m::View last = view(0.0, 0.0, 50.0, 50.0, 0.15, -0.05), now = view(4.0, 0.0, 50.0, 50.0, 0.15, -0.05);
        const m::Strips s = m::strips(now, last, W, H);
        check(s.right > 0 && s.left == 0, "an off-centre eye: a right turn is still the right edge");
        // brute force: every column's middle direction, put through last frame's view by hand
        int n = 0;
        for (int x = W - 1; x >= 0; --x) {
            double lx = 0.0, ly = 0.0;
            const bool in = m::in_last(now, last, (x + 0.5) / W * 2.0 - 1.0, 0.0, lx, ly);
            if (!in || lx > 1.0 || lx < -1.0) ++n; else break;
        }
        check(n == s.right, "and as wide as the point-by-point answer");
        double lx = 0.0, ly = 0.0;
        check(m::in_last(last, last, 0.3, -0.2, lx, ly) && std::fabs(lx - 0.3) < 1e-9 && std::fabs(ly + 0.2) < 1e-9, "a point put through its own view comes back where it was (the off-centre numbers cancel)");
    }
    {   // the padding and the limits
        m::Strips s; s.right = 5;
        check(m::padded(s, 1, W, H, 0.34) && s.right == 6 && s.left == 0 && s.top == 0, "a strip gets its pad, an edge without one gets none");
        check(m::right_from(s, W) == W - 7 && m::left_from(s) == 0, "filled from the first column further in");
        m::Strips cut; cut.left = 100;
        check(!m::padded(cut, 1, W, H, 0.34), "more than a third of the grid: a cut, nothing filled");
        const m::Strips about = m::strips(view(180.0, 0.0, 52.0, 50.0), view(0.0, 0.0, 52.0, 50.0), W, H);
        m::Strips a2 = about;
        check(about.left == W && !m::padded(a2, 1, W, H, 0.34), "an about-turn: everything is new, nothing filled");
    }
    std::printf("stripfill: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
