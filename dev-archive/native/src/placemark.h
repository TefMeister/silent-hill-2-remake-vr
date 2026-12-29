// placemark.h -- where the mark of a kill stands: one spot far under the world for every id of the list (SH2-149; places_mark.cpp).
// Pure: no game, no UEVR; tests/places_test.cpp runs this very code.
#pragma once

#include <cstdlib>
#include <string>

#include "settings_places.h"

namespace sh2vr::places {

// PL-001 -> 100, 0, -50000; PL-002 -> 200, 0, -50000 ... The id, never the enemy's place: a line may be moved, its kill stays its own
inline bool mark_place(const std::string& id, double out[3]) {
    const long n = id.size() > 3 && id.compare(0, 3, "PL-") == 0 ? std::strtol(id.c_str() + 3, nullptr, 10) : 0;
    if (n <= 0) return false;
    out[0] = n * settings::PLACES_MARK_STEP_CM; out[1] = 0.0; out[2] = settings::PLACES_MARK_Z;
    return true;
}
inline bool mark_is_at(const double at[3], const double where[3]) {   // half a step is far from the next id's
    for (int i = 0; i < 3; ++i) if (at[i] - where[i] > settings::PLACES_MARK_NEAR_CM || where[i] - at[i] > settings::PLACES_MARK_NEAR_CM) return false;
    return true;
}

} // namespace sh2vr::places
