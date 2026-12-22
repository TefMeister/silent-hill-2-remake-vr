// wirepaint_math.h -- the painted power lines' geometry in plain numbers, the same steps the compute program takes
// (wirepaint_gpu.cpp's SHADER), so a test can hold them against a brute-force answer (tests/wirepaint_test.cpp).
// No engine, no DirectX. Lengths in cm.
#pragma once

#include <algorithm>
#include <cmath>

namespace sh2vr::wiremath {

struct V3 { double x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double len(V3 a) { return std::sqrt(dot(a, a)); }

// a hanging span: from P0 along the chord C to P0 + C, sagging by S at its middle
struct Span { V3 p0, c, s; };
inline V3 at(const Span& w, double u) { return w.p0 + w.c * u + w.s * (4.0 * u * (1.0 - u)); }
inline V3 tangent(const Span& w, double u) { return w.c + w.s * (4.0 * (1.0 - 2.0 * u)); }   // dB/du

// the ball every point of the span lies in (the cheap reject)
inline void ball(const Span& w, V3& centre, double& reach) {
    centre = w.p0 + w.c * 0.5 + w.s * 0.5;
    reach = 0.5 * len(w.c) + len(w.s);
}

constexpr int ROUNDS = 4;            // Newton rounds from each start
constexpr double STARTS[2] = {0.2, 0.8};   // two starts: a ray in the wire's own plane can pass the sagging curve twice
constexpr double STEP_WHEN_FLAT = 0.2;     // where the distance curves the wrong way (between the two passes): a plain step downhill

// the ray P + t D (D of length 1) against the span: where along the ray it passes closest (t), and how close (dist).
// Newton's steps on u for the span point's distance to the ray's line: with q = B(u) - P and q' = q less its part
// along D, half the squared distance has slope q'.T and curvature |T'|^2 + q'.B'' (T = dB/du, B'' = -8 S).
// 2026-12-22, the test's lessons: without the curvature term rays running nearly ALONG the wire overshoot; from one
// start in the middle a ray that passes the curve twice sits on the hump between the passes and never moves.
inline void closest(const Span& w, V3 p, V3 d, double& t, double& dist, double& u_out) {
    dist = 1e30; t = 0.0; u_out = 0.0;
    for (const double start : STARTS) {
        double u = start;
        for (int k = 0; k < ROUNDS; ++k) {
            const V3 q = at(w, u) - p, tg = tangent(w, u);
            const V3 qp = q - d * dot(q, d);
            const double b = dot(d, tg);
            const double slope = dot(qp, tg);
            const double curve = dot(tg, tg) - b * b - 8.0 * dot(qp, w.s);
            const double du = curve > 1e-9 * dot(w.c, w.c) ? -slope / curve : (slope > 0.0 ? -STEP_WHEN_FLAT : STEP_WHEN_FLAT);
            u = std::clamp(u + du, 0.0, 1.0);
        }
        const V3 q = at(w, u) - p;
        const double tt = dot(q, d);
        const double dd = len(q - d * tt);
        if (dd < dist) { dist = dd; t = tt; u_out = u; }
    }
}

// the share of a pixel's footprint (half-width foot at the wire) that a wire of radius r at distance dist covers
inline double cover(double dist, double r, double foot) {
    const double lo = std::max(dist - foot, -r), hi = std::min(dist + foot, r);
    return std::clamp((hi - lo) / (2.0 * foot), 0.0, 1.0);
}

} // namespace sh2vr::wiremath
