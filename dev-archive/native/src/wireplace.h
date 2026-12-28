// wireplace.h -- WHERE a loaded power line hangs, and which lines the painting pass gets (row SH2-065, 2026-12-28).
// No engine, no game: tests/wireplace_test.cpp.
//
// The fault this cures. Tefa 2026-12-27: "i only saw wire reflections in the car park, then road to town and town itself
// there were none". The game loads a stretch of street first and puts it into the world a while later. Until then a part
// answers "where are you?" with the world's zero point. The mod asked each cable once, in the first scan that found it,
// and kept that answer: every cable that loaded while James walked was laid at 0 0 0. Read from his own log of 2026-12-26:
// 0 wires near him on the whole way to town where the level files have up to 218, 0 in the town where they have 200 to 430.
// At the car park the level already stood when he got control, so there it was right.
// So: a cable is asked again in every scan, and one that still answers zero waits.
//
// Second, smaller fault. The pass takes 160 spans and got the ones nearest to James. In the busiest streets (over 430
// within 80 m) that threw away 26 to 59 spans that show in puddles 7 to 10 m ahead, and kept low ones that show in none.
// Now the ones whose puddle is nearest go first: the same number of spans, so the same cost.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sh2vr::wireplace {

struct Where { double at[3] = {}, rot[3] = {}, sc[3] = {1, 1, 1}; };

constexpr double SAME_CM = 0.5, SAME_TURN = 0.01, SAME_SCALE = 0.001;   // closer than this = it has not moved

// a part that is loaded but not in the world yet: no place and no turn at all. (No cable of the game stands at 0 0 0:
// read from all its level files, 2026-12-28.)
inline bool in_world(const Where& w) {
    for (int i = 0; i < 3; ++i) if (w.at[i] != 0.0 || w.rot[i] != 0.0) return true;
    return false;
}

inline bool same(const Where& a, const Where& b) {
    for (int i = 0; i < 3; ++i)
        if (std::fabs(a.at[i] - b.at[i]) > SAME_CM || std::fabs(a.rot[i] - b.rot[i]) > SAME_TURN || std::fabs(a.sc[i] - b.sc[i]) > SAME_SCALE) return false;
    return true;
}

// the same wire twice. The game's own level files hold 179 cables a second time (Lamps_EastCity), a millimetre beside the first,
// and after a death or a load the old world's stay a while: painted twice, a wire comes out darker and uses up two places
constexpr double TWIN_CM = 2.0, TWIN_TURN = 0.5;
inline bool twins(const Where& a, const Where& b) {
    for (int i = 0; i < 3; ++i) if (std::fabs(a.at[i] - b.at[i]) > TWIN_CM || std::fabs(a.rot[i] - b.rot[i]) > TWIN_TURN) return false;
    return true;
}

enum class Do { KEEP, PLACE, WAIT };   // as it is; lay its spans (again); no spans: not in the world yet

// known: this cable has spans in the world, of the mesh `known_mesh`, laid at `was`
inline Do step(bool known, int known_mesh, const Where& was, int mesh, const Where& now) {
    if (!in_world(now)) return Do::WAIT;
    return known && known_mesh == mesh && same(was, now) ? Do::KEEP : Do::PLACE;
}

// How far from James (cm, along the ground) the puddle lies that shows him a point: the point `up` over the ground and
// `away` from him, his eyes `eye` over the same ground, the ground level and the puddle a flat mirror.
inline double puddle_at(double away, double up, double eye) { return away * eye / (eye + std::max(up, 1.0)); }

// the nearest puddle that shows any of a span: its ends and three points between (a, b and the ground in one space)
inline double span_puddle(const double a[3], const double b[3], const double james[2], double ground, double eye) {
    double best = 1e30;
    for (int k = 0; k <= 4; ++k) {
        const double u = k * 0.25;
        const double x = a[0] + (b[0] - a[0]) * u - james[0], y = a[1] + (b[1] - a[1]) * u - james[1], z = a[2] + (b[2] - a[2]) * u;
        best = std::min(best, puddle_at(std::sqrt(x * x + y * y), z - ground, eye));
    }
    return best;
}

} // namespace sh2vr::wireplace
