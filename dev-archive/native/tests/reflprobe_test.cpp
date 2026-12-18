// reflprobe_test.cpp -- the pure numbers of the reflections probe (src/reflprobe_math.h) on made-up rectangles (SH2-045).
// bash dev-archive/native/tests/run.sh runs it.
#include <cstdio>

#include "../src/reflprobe_math.h"

namespace {
int g_fail = 0;
void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what); if (!ok) ++g_fail; }
bool about(float a, float b) { return a - b < 0.00001f && b - a < 0.00001f; }
}  // namespace

int main() {
    using namespace sh2vr::reflprobe_math;

    // the engine's formula (read at exe + 0x4F0AC20): width/buffer/2, height/buffer/-2, (height/2 + top)/buffer, (width/2 + left)/buffer
    const Rect left{0, 0, 1792, 1904}, right{1792, 0, 3584, 1904};
    const ScaleBias l = scale_bias(3584, 1904, left), r = scale_bias(3584, 1904, right);
    check(about(l.v[0], 0.25f) && about(l.v[1], -0.5f) && about(l.v[2], 0.5f) && about(l.v[3], 0.25f), "left eye of a double-wide buffer: scale 0.25 / -0.5, centre 0.25 / 0.5");
    check(about(r.v[0], 0.25f) && about(r.v[3], 0.75f), "right eye: the same scale, centre at 0.75");
    check(close_to(l, l, 0.00002f) && !close_to(l, r, 0.00002f), "two eyes' numbers are told apart");
    check(scale_bias(0, 0, left).v[0] == 0.0f, "a buffer of no size gives zeros, no division by nothing");

    // the share of an eye's columns inside the stored bounds
    check(percent_inside(1792, 3584, 1792, 3584) == 100, "stored rectangle = the one drawn: every column has history");
    check(percent_inside(1792, 3584, 3072, 6144) == 29, "the 2026-12-18 picture: drawn 1792..3584, bounds from 3072: 29 % inside, 71 % without history");
    check(percent_inside(2458, 4916, 3072, 6144) == 75, "at 80 %: 75 % inside (a quarter of the eye was the mess)");
    check(percent_inside(0, 1792, 0, 3072) == 100, "the left eye inside its own full-size rectangle: all inside (why it would look fine)");
    check(percent_inside(0, 1792, 3072, 6144) == 0, "no overlap: none");
    check(percent_inside(5, 5, 0, 10) == 0, "an empty rectangle: none, no division by nothing");

    check(same(left, left) && !same(left, right) && width(right) == 1792 && height(right) == 1904, "rectangles compare and measure");

    std::printf("%s\n", g_fail ? "reflprobe_test: FAILED" : "reflprobe_test: all passed");
    return g_fail ? 1 : 0;
}
