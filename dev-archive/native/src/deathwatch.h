// deathwatch.h -- when James is dying, by his health alone, and what that asks for (SH2-205, b226, 2026-12-31).
// Pure: tests/deathwatch_test.cpp runs this very code; deathview.cpp feeds it once a tick.
#pragma once

namespace sh2vr {

struct DeathWatch {
    enum What { NOTHING, DIED, BLACK_NOW, OVER };

    bool lived = false;      // this James has been seen with health: a fresh one reads 0 for a moment before the game fills it in
    bool dying = false;
    bool black = false;      // the black was asked for
    float t = 0.0f;          // seconds since his health went

    // `known`: a player's health could be read this tick; `same`: it is the James of the tick before
    What tick(bool known, bool same, float health, float delta, float black_at_s) {
        if (!same || !known) {
            const bool was = dying;
            lived = dying = black = false;
            t = 0.0f;
            if (was) return OVER;
            if (!known) return NOTHING;
        }
        if (health > 0.0f) {
            const bool was = dying;
            lived = true; dying = black = false; t = 0.0f;
            return was ? OVER : NOTHING;
        }
        if (!lived) return NOTHING;
        if (!dying) { dying = true; t = 0.0f; return DIED; }
        t += delta;
        if (!black && t >= black_at_s) { black = true; return BLACK_NOW; }
        return NOTHING;
    }
};

// The view is James's eyes plus where the player's own head stands from the room's centre point (`head_up_cm`: under 0 = lower than it).
// With his eyes on the floor that sum can lie under the boards: the eye point is lifted just so far that the sum stays `above_cm` over it.
inline double eyes_over_floor(double eyes_z, double floor_z, double head_up_cm, double above_cm) {
    const double lowest = floor_z + above_cm - head_up_cm;
    return eyes_z > lowest ? eyes_z : lowest;
}

} // namespace sh2vr
