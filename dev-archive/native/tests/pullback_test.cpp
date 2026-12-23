// pullback_test.cpp -- the shipped src/pullback.h (the tommy gun's bolt) through whole pulls, with the pistol slide's
// numbers from settings.h (follow 0.6, back at 0.97, home at 0.3). Build and run: bash dev-archive/native/tests/run.sh
#include <cstdio>
#include <vector>

#include "../src/pullback.h"

using sh2vr::PullBack;

namespace {
constexpr double FULL = 8.0, FOLLOW = 0.6, BACK_AT = 0.97, HOME_AT = 0.3;
int g_fail = 0;
void check(bool ok, const char* what, double got) { std::printf("%s  %-72s %.3f\n", ok ? "PASS" : "FAIL", what, got); if (!ok) ++g_fail; }

struct Run { int back = 0, home = 0; double most = 0; };
// the hand goes to each place in turn, 12 ticks on the way and 12 held there (72 a second)
Run run(PullBack& p, const std::vector<double>& places) {
    Run r;
    double at = 0;
    for (double to : places) {
        const double from = at;
        for (int i = 1; i <= 24; ++i) {
            at = i <= 12 ? from + (to - from) * i / 12 : to;
            const auto w = p.hold(at, FULL, FOLLOW, BACK_AT, HOME_AT);
            r.back += w == PullBack::FULLY_BACK;
            r.home += w == PullBack::HOME;
            if (p.travel > r.most) r.most = p.travel;
        }
    }
    return r;
}
} // namespace

int main() {
    { PullBack p; const Run r = run(p, {8, 0}); check(r.back == 1 && r.home == 1, "back and forward: once fully back, once home", r.back * 10 + r.home); }
    { PullBack p; const Run r = run(p, {8}); check(r.back == 1 && r.home == 0 && p.let_go() == PullBack::HOME, "back, then let go: home", r.back * 10 + r.home); }
    { PullBack p; const Run r = run(p, {5}); check(r.back == 0 && p.let_go() == PullBack::NOTHING, "half a pull let go: nothing", r.most); }
    { PullBack p; const Run r = run(p, {5, 0, 5, 0}); check(r.back == 0 && r.home == 0, "half pulls back and forth never count", r.most); }
    { PullBack p; const Run r = run(p, {8, 5, 8, 0}); check(r.back == 1 && r.home == 1, "a wobble at the back counts once", r.back * 10 + r.home); }
    { PullBack p; const Run r = run(p, {20}); check(r.most <= 1.0, "pulled far past the end: the part stops at its end", r.most); }
    { PullBack p; const Run r = run(p, {-6}); check(r.most <= 0.0 && p.travel >= 0.0, "pushed forward from rest: it stays home", p.travel); }
    { PullBack p; const Run r = run(p, {8, 0, 8, 0}); check(r.back == 2 && r.home == 2, "two pulls in one hold: two", r.back * 10 + r.home); }
    { PullBack p; run(p, {5}); int n = 0; while (p.travel > 0 && n < 100) { p.spring(0.1); ++n; } check(p.travel == 0.0 && n <= 10, "let go half way: it springs home (ticks)", n); }
    { PullBack p; const auto w = p.hold(5, 0, FOLLOW, BACK_AT, HOME_AT); check(w == PullBack::NOTHING && p.travel == 0.0, "a full pull of 0 cm: no division, no move", p.travel); }
    std::printf("%s\n", g_fail == 0 ? "ALL PASS" : "SOME FAILED");
    return g_fail == 0 ? 0 : 1;
}
