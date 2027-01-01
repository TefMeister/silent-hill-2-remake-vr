// weaponline.h -- WHERE THE HELD WEAPON IS, AS A FEW POINTS ON A LINE (SH2-233, 2027-01-01).
// Tefa: "weapon collision so i can push a door open with the tip of the weapon, or any part of it."
// The hand's door push (doorpush.cpp, SH2-085) asks whether a point is on a door leaf. A weapon gives it more points:
// the game tells each weapon part's middle and the radius of the ball around it (GetComponentBounds, every kind of
// mesh has it). A weapon is held at or near one end, so its line runs from the hand through that middle: the tip lies
// one radius past the middle, a long gun's butt one radius before it (behind the hand).
// Pure numbers, no game: tests/weaponline_test.cpp runs this very code.
#pragma once

#include <algorithm>
#include <cmath>

namespace sh2vr::weaponline {

struct P { double x = 0, y = 0, z = 0; };

struct Numbers {
    double reach_of_radius = 0.9;   // the ball is a little larger than the weapon: its end is taken at this share
    double reach_max_cm = 110.0;    // a ball blown up by the game (some parts have a doubled one) never reaches further from the middle
    double hand_at_middle_cm = 3.0; // the hand this close to the middle: no direction to be had, the middle alone
    double butt_from_cm = 12.0;     // a butt point only when it lies at least this far behind the hand (a pistol has none)
    double swing_cm_s = 250.0;      // a point faster than this is a swing: the melee's business, not a door push (the pack swings from 2.5 m/s)
};

enum { MIDDLE = 0, TIP = 1, BUTT = 2, MOST = 3 };

// Fills out[MIDDLE], out[TIP], out[BUTT]; `has` says which are there. Returns how many.
inline int points(const P& hand, const P& middle, double radius_cm, P out[MOST], bool has[MOST], const Numbers& n = Numbers{}) {
    has[MIDDLE] = has[TIP] = has[BUTT] = false;
    if (!(radius_cm > 0.0) || !std::isfinite(radius_cm)) return 0;
    out[MIDDLE] = middle; has[MIDDLE] = true;
    const double dx = middle.x - hand.x, dy = middle.y - hand.y, dz = middle.z - hand.z;
    const double d = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (!(d > n.hand_at_middle_cm)) return 1;
    const double reach = (std::min)(radius_cm * n.reach_of_radius, n.reach_max_cm);
    const double ux = dx / d, uy = dy / d, uz = dz / d;
    out[TIP] = {middle.x + ux * reach, middle.y + uy * reach, middle.z + uz * reach}; has[TIP] = true;
    if (reach - d >= n.butt_from_cm) { out[BUTT] = {middle.x - ux * reach, middle.y - uy * reach, middle.z - uz * reach}; has[BUTT] = true; return 3; }
    return 2;
}

inline bool swing(double speed_cm_s, const Numbers& n = Numbers{}) { return speed_cm_s > n.swing_cm_s; }

} // namespace sh2vr::weaponline
