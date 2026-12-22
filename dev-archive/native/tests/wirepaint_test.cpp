// wirepaint_test.cpp -- the painted power lines' closest-approach steps against a brute-force answer (no game).
// Random rays against random hanging spans: the Newton answer must agree with 20,000 samples along the span.
#include <cstdio>
#include <random>

#include "../src/wirepaint_math.h"

using namespace sh2vr::wiremath;

int main() {
    std::mt19937 rng(20261222);
    std::uniform_real_distribution<double> uni(-1.0, 1.0);
    int fails = 0, cases = 0, near = 0, soft = 0;
    double worst = 0.0;
    for (int n = 0; n < 4000; ++n) {
        Span w;
        w.p0 = {uni(rng) * 3000, uni(rng) * 3000, 600 + uni(rng) * 300};
        const double length = 300 + (uni(rng) + 1) * 1500;   // 3 to 33 m
        const double yaw = uni(rng) * 3.14159;
        w.c = {std::cos(yaw) * length, std::sin(yaw) * length, uni(rng) * 0.08 * length};
        w.s = {uni(rng) * 0.005 * length, uni(rng) * 0.005 * length, -(uni(rng) + 1) * 0.03 * length};   // sag up to 6 % of the chord, mostly down
        // a ray from the road (z = 0) towards a point near the span, the way a reflected ray goes
        const V3 p{uni(rng) * 2000, uni(rng) * 2000, 0};
        const double off = n % 2 == 0 ? 60.0 : 4.0;   // half the rays pass within a few cm: the ones that paint
        const V3 aim = at(w, (uni(rng) + 1) * 0.5) + V3{uni(rng) * off, uni(rng) * off, uni(rng) * off};
        V3 d = aim - p;
        d = d * (1.0 / len(d));
        double t = 0, dist = 0, u = 0;
        closest(w, p, d, t, dist, u);
        // brute force: the nearest of many points of the span to the ray's line
        double best = 1e30;
        for (int k = 0; k <= 20000; ++k) {
            const V3 q = at(w, k / 20000.0) - p;
            const double tt = dot(q, d);
            best = std::min(best, len(q - d * tt));
        }
        ++cases;
        const double miss = std::fabs(dist - best);
        worst = std::max(worst, miss);
        // (the brute force samples every 0.16 cm at most, so it can be that much over)
        // what is asked: never closer than the truth (a wire painted where none is), and right to a tenth of a wire's
        // width wherever the wire is near enough to paint (under 8 cm); further out only "far" matters
        if (best < 8.0) ++near;
        if (dist < best - 0.2 || (best < 8.0 && miss > 5.0)) {
            if (++fails <= 5) std::printf("  case %d: our steps %.3f cm, brute force %.3f cm (u %.3f, t %.0f)\n", n, dist, best, u, t);
        } else if (best < 8.0 && miss > 0.15) ++soft;   // a ray along the wire that lands a cm or two off: a slightly thin pixel
    }
    // the cover: a wire wider than the footprint covers it all, a thin one its share, a far one none
    const bool c1 = std::fabs(cover(0.0, 5.0, 1.0) - 1.0) < 1e-9;
    const bool c2 = std::fabs(cover(0.0, 1.0, 4.0) - 0.25) < 1e-9;
    const bool c3 = cover(10.0, 1.0, 4.0) == 0.0;
    const bool c4 = std::fabs(cover(4.0, 1.0, 4.0) - 0.125) < 1e-9;   // half the wire inside the footprint's edge
    if (!(c1 && c2 && c3 && c4)) { ++fails; std::printf("  cover: %d %d %d %d\n", c1, c2, c3, c4); }
    if (soft * 500 > near) { ++fails; std::printf("  %d of %d near rays land over 0.15 cm off: more than 2 in 1000\n", soft, near); }
    std::printf("wirepaint: %d near rays a little off (allowed: 2 in 1000, none over 5 cm)\n", soft);
    std::printf("wirepaint: %d rays against hanging spans (%d within 8 cm), worst miss anywhere %.2f cm, %d fail%s\n", cases, near, worst, fails, fails == 1 ? "" : "s");
    return fails == 0 ? 0 : 1;
}
