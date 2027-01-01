// newgun.h -- SH2-107 (2026-12-22): the stand-in revolver: a second gun of the pistol's class, spawned by the plugin and
// written into the game's "weapon in hand" pointer, with its own look (run-time parts: gunparts.h), its own rounds, a
// pickup in the world and the right hip's LONG press (holsters.cpp); its reload is revolver.cpp. Proven on the pretend
// headset, b167 - b171 (modding-notes/2026-12-22f). Part 3 (written with no game running, not run yet): parts from mesh
// files that move, its own ammo with ammo boxes, the draw without the game's pistol (modding-notes/2026-12-22g).
// Dev commands, one per write of sh2vr_newgun.txt in the profile:
//   draw | away | status | rounds N | own 0/1 | look | sockets | where | pickup | fire | spawn | swap | unswap | clip N | destroy
//   carried N (its own ammo) | boxes N (the taken bits; 0 = every ammo box lies again) | shot (the moving parts, no shot fired)
//   open 0/1 (the cylinder) | load (the pistol's class through the engine's loader, alone)
// Part 4 (2026-12-23): a table of guns. A command's first word may name the gun (`sawnoff draw`; none = the revolver):
//   revolver (the pistol's class) | sawnoff (the shotgun's class).  keep 0/1: a gun put away is kept hidden with its
//   parts (1, the default: the next draw builds nothing) or destroyed as until b173 (0).
#pragma once

#include "common.h"
#include "ue.h"

namespace sh2vr::newgun {
void tick(float delta);
// the guns are named as in the table of newgun.cpp: "revolver", "sawnoff"
API::UObject* actor();                  // the gun of ours in hand (whichever), or nullptr
API::UObject* actor(const char* gun);   // that gun's actor while it is in hand, or nullptr
bool in_hand();                         // a gun of ours is what the game's weapon manager holds
bool in_hand(const char* gun);
const char* name_in_hand();             // its name, or ""
float counter_right_cm();               // how much further right the ammo counter stands with it (0 with the game's guns)
bool part_place(const char* gun, const char* part, ue::Vec3& out);   // a named part's place in the world (a parts line "mesh:drum ...")
void open_cylinder(bool open);   // the revolver's drum swung out to the left (on its crane), or back
bool pickup_in_reach();          // the right hand is within reach of a lying gun or an ammo box: a right grip is the pickup's, not a holster's
bool owned(const char* gun);     // it was picked up (or given by the dev command `own 1`)
int carried(const char* gun);    // its own ammo, carried (the plugin's count: never the game's rounds)
int carried_in_hand();           // the same for the gun of ours in hand (0 with none)
int take_carried(const char* gun, int n);   // takes up to n of it; returns what was taken
void give_carried(const char* gun, int n);  // puts n back (a magazine taken out with rounds in it)
double setting(const char* gun, const char* key, double fallback);   // a `set` line of its parts file
bool turn_part(const char* gun, const char* part, double pitch_deg); // a named part turned from its rest by this pitch
bool show_part(const char* gun, const char* part, bool show);        // a named part shown or hidden
// b178 (newgun_hold.cpp): the left hand on the front handle of the one of ours in hand, and parts that slide
bool two_hands();                           // it has a front handle (a part named `foreend` or `foregrip`): twohand.cpp may hold it in two hands
ue::Vec3 barrel_axis();                     // its barrel in its mesh's own frame
bool front_place(ue::Vec3& place);          // the front handle's place in the world
bool front_spot(const ue::Transform& mesh_world, ue::Vec3& pos, ue::Quat& rot);   // where the left hand BONE goes, with the gun's mesh at mesh_world
bool slide_part(const char* gun, const char* part, double back_cm);   // a named part moved back along the barrel from its rest
bool shift_part(const char* gun, const char* part, double back_cm, double down_cm);   // b266: ... back along the barrel and straight down (a magazine on its way out)
void swing_part(const char* gun, double swing01);   // b266: the revolver's cylinder held this far out (0 shut .. 1 open); below 0 = the gun's own swing again
void request_draw(const char* gun);         // the holster spot: into the hand (only when owned); another of ours in hand steps aside first (SH2-109)
void request_away();                        // the holster spot: the one in hand back, its rounds kept
void player_reached();                      // a right grip at a holster: a gun the game took away is not given back any more (SH2-129)
bool draw_asked();                          // a draw was asked for just now (2026-12-25: the game's own gun comes first, and that one is wanted)
} // namespace sh2vr::newgun
