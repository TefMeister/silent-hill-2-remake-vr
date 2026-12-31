// places_internal.h -- between places.cpp and the files that do the placing (places_enemy.cpp, places_item.cpp) and the waking (places_wake.cpp).
#pragma once

#include <string>

#include "places.h"
#include "ue.h"

namespace sh2vr::places {

bool say();   // places.cpp: this part's log lines are counted (settings::PLACES_LOG_MAX a run)
bool level_loaded(const std::string& map);   // places.cpp: this part of the world is loaded ("" = any)
double cm_from(const ue::Vec3& at, const Place& p);

namespace enemy {
void tick(float delta, const List& list);          // makes what is due, holds the sleeping ones on their places
void list_changed(const List& list);               // a line gone: its figure goes; a place or facing changed: a sleeping figure is moved
void reset();                                      // everything of ours destroyed; made again by the next ticks
bool wake(const Place& p, const char* why);        // its mind switched on: from then on it is the game's
std::string status(const Place& p);                // one plain sentence for the `status` command
struct Sleeper { API::UObject* figure = nullptr; ue::Vec3 at{}; double health = -1.0; float asleep_s = 0.0f; };
bool asleep(const Place& p, Sleeper& out);         // is it asleep on its place, and where, for the wake checks (read only)
void hit(const Place& p, float points);            // dev: hurt by James the game's own way (its health part's ReceiveDamage)
} // namespace enemy

namespace mark {   // places_mark.cpp: the kill of an id, kept by the game's own save
bool there(const std::string& id);
bool set(const std::string& id);
void clear(const std::string& id);                 // dev: `reset`
} // namespace mark

namespace item {
void tick(float delta, const List& list);          // lays what is due, takes away what James owns, notices a taking
void list_changed(const List& list);
void reset();
std::string status(const Place& p);
} // namespace item

namespace move {   // places_move.cpp: a thing of the game's own, taken to another place
void tick(float delta, const List& list);
void list_changed(const List& list);
std::string status(const Place& p);
} // namespace move

namespace remove {   // places_remove.cpp: a thing of the game's own, taken out of sight and reach with what lies in it
void tick(float delta, const List& list);
void list_changed(const List& list);
std::string status(const Place& p);
} // namespace remove

namespace drawer {   // places_drawer.cpp: the game's own drawers, and a thing of ours in one
API::UObject* at(const double where[3]);                              // the drawer standing there, or null
bool place_now(API::UObject* drawer, const Place& p, ue::Vec3& out);  // where p lies with the drawer as it stands now
std::string hang(API::UObject* drawer, API::UObject* item);           // hung on its moving part, the game's own way; what came of it, for the log
} // namespace drawer

} // namespace sh2vr::places
