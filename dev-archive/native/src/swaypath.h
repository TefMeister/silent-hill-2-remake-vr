// swaypath.h -- the steady head turn of devturn.cpp: there and back at one constant speed (no easing, so every frame moves the same).
#pragma once

#include <cmath>

namespace sh2vr::swaypath {

// degrees away from the middle after `t` seconds: 0, up to +amp, back through 0 to -amp, and round again, always `speed` degrees a second
inline double at(double t, double amp, double speed) {
    if (!(amp > 0.0) || !(speed > 0.0) || !(t >= 0.0)) return 0.0;
    const double way = std::fmod(t * speed, 4.0 * amp);
    if (way <= amp) return way;
    if (way <= 3.0 * amp) return 2.0 * amp - way;
    return way - 4.0 * amp;
}

} // namespace sh2vr::swaypath
