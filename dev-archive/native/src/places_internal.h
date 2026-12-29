// places_internal.h -- between places.cpp and the files that do the placing (places_enemy.cpp; places_item.cpp later).
#pragma once

#include <string>

#include "places.h"

namespace sh2vr::places {

bool say();   // places.cpp: this part's log lines are counted (settings::PLACES_LOG_MAX a run)

namespace enemy {
void tick(float delta, const List& list);          // makes what is due, holds the sleeping ones on their places
void list_changed(const List& list);               // a line gone: its figure goes; a place or facing changed: a sleeping figure is moved
void reset();                                      // everything of ours destroyed; made again by the next ticks
bool wake(const Place& p, const char* why);        // its mind switched on: from then on it is the game's
std::string status(const Place& p);                // one plain sentence for the `status` command
} // namespace enemy

} // namespace sh2vr::places
