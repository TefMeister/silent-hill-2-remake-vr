// steadyroof.h -- IS THERE A ROOF OVER THE VIEW? (2027-01-01, row SH2-160, for steadylight's brightness by place.)
//
// A handful of lines sent upwards from where the view stands: one straight up, four leaning outwards. How many meet
// something within reach says roof or sky (the rule is steadylight_math.h's read_place). The lines are the game's own
// (KismetSystemLibrary.LineTraceSingle, the visibility channel, the drawn triangles), the way decalhide.cpp asks.
// Reads only; changes nothing in the game.
#pragma once

#include "ue.h"

namespace sh2vr::steadyroof {

constexpr int RAYS = 5;

// false: could not ask (a function missing in this build, no player). `hits` = how many of RAYS met something.
bool look(API::UObject* pawn, const ue::Vec3& from, int& hits);   // game thread

} // namespace sh2vr::steadyroof
