// easerule_test.cpp -- the view never jumps around a vault (src/easerule.h; SH2-231). Run by tests/run.sh. No game.
// The frames are the ones recorded on the pretend headset, b242, 2027-01-01 04:07:06 (the game's eye, y and z, cm).
#include <cmath>
#include <cstdio>

#include "../src/easerule.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

// the largest difference between one frame's step and the mean of its neighbours' steps (what the eye sees as a jerk)
static double jerk(const double* y, const double* z, int n) {
    double worst = 0.0;
    for (int i = 2; i < n - 1; ++i) {
        const double sy = y[i] - y[i - 1], sz = z[i] - z[i - 1];
        const double ay = ((y[i - 1] - y[i - 2]) + (y[i + 1] - y[i])) / 2, az = ((z[i - 1] - z[i - 2]) + (z[i + 1] - z[i])) / 2;
        const double d = std::sqrt((sy - ay) * (sy - ay) + (sz - az) * (sz - az));
        if (d > worst) worst = d;
    }
    return worst;
}

int main() {
    using namespace sh2vr::easerule;
    const double dt = 1.0 / 84.0;
    {   // standing, then walking steadily: nothing is changed
        State s; double out[3]; bool same = true;
        for (int i = 0; i < 200; ++i) {
            const double in[3] = {0.0, i < 50 ? 0.0 : (i - 50) * 0.02 * (i < 150 ? i - 50 : 100) / 100.0 * 100.0 / 100.0, 180.0};
            frame(s, in, dt, out);
            if (out[0] != in[0] || out[1] != in[1] || out[2] != in[2]) same = false;
        }
        check(same && s.glides == 0, "a steady or gently changing eye is handed on untouched");
    }
    {   // the recorded vault start: 20 still frames, the three bad ones, then the vault's own 2 cm a frame
        double y[120], z[120], oy[120], oz[120];
        int n = 0;
        for (int i = 0; i < 20; ++i) { y[n] = 31140.2 + 0.6 * i; z[n] = 186.0; ++n; }
        const double by = y[n - 1];
        y[n] = by - 14.1; z[n] = 178.5; ++n;       // frame 121: 14 cm back, 7.6 down
        y[n] = by + 15.7; z[n] = 177.5; ++n;       // frame 122: 30 forward
        y[n] = by + 24.6; z[n] = 176.5; ++n;       // frame 123: 9 more
        while (n < 120) { y[n] = y[n - 1] + 2.0; z[n] = z[n - 1] - 0.3; ++n; }
        State s; double out[3];
        for (int i = 0; i < n; ++i) { const double in[3] = {-9800.0, y[i], z[i]}; frame(s, in, dt, out); oy[i] = out[1]; oz[i] = out[2]; }
        const double before = jerk(y, z, n), after = jerk(oy, oz, n);
        std::printf("the vault's start: out of line %.1f cm as recorded, %.1f cm as handed on\n", before, after);
        check(before > 30.0, "the recording holds the jerk (over 30 cm out of line)");
        check(after < 4.0, "handed on, no frame is more than 4 cm out of line");
        bool back = false;
        for (int i = 20; i < n; ++i) if (oy[i] < oy[i - 1] - 2.5) back = true;
        check(!back, "the eye handed on never goes more than 2.5 cm back (it went 14)");
        check(std::fabs(oy[n - 1] - y[n - 1]) < 1e-9 && std::fabs(oz[n - 1] - z[n - 1]) < 1e-9, "after the glide the eye shown IS the eye wanted, though it kept moving");
        check(s.left == 0.0, "the glide is over");
        int at = 0;
        for (int i = 20; i < n; ++i) if (std::fabs(oy[i] - y[i]) > 1e-9) at = i;
        check((at - 20) * dt < 0.75, "the eyes are one again within three quarters of a second of the first bad frame");
    }
    {   // the recorded end: the eye goes 19 cm back and 8.5 up in one frame, then stands
        double y[80], z[80], oy[80], oz[80]; int n = 0;
        for (int i = 0; i < 20; ++i) { y[n] = 31336.0 - 0.25 * i; z[n] = 172.0 + 0.7 * i / 10.0; ++n; }
        while (n < 80) { y[n] = 31317.5; z[n] = 181.4; ++n; }
        State s; double out[3];
        for (int i = 0; i < n; ++i) { const double in[3] = {-9813.0, y[i], z[i]}; frame(s, in, dt, out); oy[i] = out[1]; oz[i] = out[2]; }
        const double before = jerk(y, z, n), after = jerk(oy, oz, n);
        std::printf("the vault's end: out of line %.1f cm as recorded, %.1f cm as handed on\n", before, after);
        check(before > 8.0 && after < 3.0, "the one-frame jump back becomes a glide");
        check(oy[n - 1] == y[n - 1] && oz[n - 1] == z[n - 1], "and ends exactly where the game's eye is");
    }
    {   // a second jump in the middle of a glide starts it again from where the eye shown is
        State s; double out[3];
        const double a[3] = {0, 0, 0}, b[3] = {0, 20, 0}, c[3] = {0, -10, 0};
        frame(s, a, dt, out); frame(s, a, dt, out); frame(s, b, dt, out);
        const double first = out[1];
        for (int i = 0; i < 5; ++i) frame(s, b, dt, out);
        const double mid = out[1];
        frame(s, c, dt, out);
        check(first > 0.0 && first < 3.0 && mid > first && mid < 20.0, "a 20 cm jump: the first frame goes under 3 cm of it");
        check(out[1] < mid && out[1] > mid - 4.0 && s.glides >= 2, "a jump the other way in the middle: the eye turns gently from where it is");
        for (int i = 0; i < 60; ++i) frame(s, c, dt, out);
        check(out[1] == -10.0, "and arrives");
    }
    std::printf("easerule: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
