// steadyroof.h -- IS THERE A ROOF OVER THE VIEW? (2027-01-01, row SH2-160, for steadylight's brightness by place.)
//
// A handful of lines sent upwards from where the view stands: one straight up, four leaning outwards. How many meet
// something within reach says roof or sky; four level lines say whether walls stand around (b236: an awning has a roof too) (the rule is steadylight_math.h's read_place). The lines are the game's own
// (KismetSystemLibrary.LineTraceSingle, the visibility channel, the drawn triangles), the way decalhide.cpp asks.
// Reads only; changes nothing in the game.
#pragma once

#include "ue.h"

namespace sh2vr::steadyroof {

constexpr int RAYS = 5;    // upwards
constexpr int WALLS = 4;   // level, at head height (b236)

// false: could not ask (a function missing in this build, no player). `hits` = how many of RAYS met something.
// `walls` = how many of WALLS level lines met something within STEADYLIGHT_WALL_REACH_CM.
bool look(API::UObject* pawn, const ue::Vec3& from, int& hits, int& walls);   // game thread
// One line of the same kind for others (headwalk.cpp, SH2-235): 1 = it meets something, 0 = free, -1 = cannot be asked.
int line(API::UObject* pawn, const ue::Vec3& from, const ue::Vec3& to);   // game thread

} // namespace sh2vr::steadyroof
