// viewshape.h -- the engine's view matrices known by their shape (4 x 4 of doubles, row vectors). Pure numbers.
// Moved here from wirepaint.cpp on 2027-01-02 (move-only) so stripfill.cpp reads the view the same way.
#pragma once

#include <cmath>

namespace sh2vr::viewshape {

// a perspective projection: clip w = the eye's z, nothing in the places a projection leaves empty
inline bool is_projection(const double* m) {
    return m[11] == 1.0 && m[15] == 0.0 && m[3] == 0.0 && m[7] == 0.0 && m[1] == 0.0 && m[4] == 0.0 &&
           m[0] > 0.2 && m[0] < 20.0 && m[5] > 0.2 && m[5] < 20.0 && std::fabs(m[8]) < 1.0 && std::fabs(m[9]) < 1.0;
}

// a turn and a move, nothing else: three unit rows at right angles, the last column 0 0 0 1
inline bool is_rigid(const double* m) {
    if (m[3] != 0.0 || m[7] != 0.0 || m[11] != 0.0 || m[15] != 1.0) return false;
    for (int r = 0; r < 3; ++r) {
        const double l = m[r * 4] * m[r * 4] + m[r * 4 + 1] * m[r * 4 + 1] + m[r * 4 + 2] * m[r * 4 + 2];
        if (!(std::fabs(l - 1.0) < 1e-3)) return false;
    }
    const double d01 = m[0] * m[4] + m[1] * m[5] + m[2] * m[6], d02 = m[0] * m[8] + m[1] * m[9] + m[2] * m[10], d12 = m[4] * m[8] + m[5] * m[9] + m[6] * m[10];
    return std::fabs(d01) < 1e-3 && std::fabs(d02) < 1e-3 && std::fabs(d12) < 1e-3;
}

// b's turn is a's turned back (a turn's inverse is its transpose): the world-to-eye and eye-to-world pair
inline bool turns_back(const double* a, const double* b) {
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c) if (std::fabs(a[r * 4 + c] - b[c * 4 + r]) > 1e-3) return false;
    return true;
}

} // namespace sh2vr::viewshape
