// heldover_live.h -- what heldover.cpp offers (the rule and the why: heldover.h).
#pragma once

#include "common.h"
#include "heldover.h"

namespace sh2vr {

namespace heldover {   // heldover.cpp
void watch(API::UObject* pickup, const double lay[3], bool taking);   // places_item.cpp: every tick, for a gun of ours that lies there
void taken(const char* grip);                                         // James has it in his bag now; the hand closes in this grip of the pack's
void tick(float delta);
void drop(const char* why);
bool on();
} // namespace heldover

} // namespace sh2vr
