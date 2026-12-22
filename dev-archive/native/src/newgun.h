// newgun.h -- SH2-107 (2026-12-22): the stand-in revolver: a second gun of the pistol's class, spawned by the plugin and
// written into the game's "weapon in hand" pointer, with its own look (run-time parts: gunparts.h), its own rounds, a
// pickup in the world and the right hip's LONG press (holsters.cpp); its reload is revolver.cpp. Proven on the pretend
// headset, b167 - b171 (modding-notes/2026-12-22f). Part 3 (written with no game running, not run yet): parts from mesh
// files that move, its own ammo with ammo boxes, the draw without the game's pistol (modding-notes/2026-12-22g).
// Dev commands, one per write of sh2vr_newgun.txt in the profile:
//   draw | away | status | rounds N | own 0/1 | look | sockets | where | pickup | fire | spawn | swap | unswap | clip N | destroy
//   carried N (its own ammo) | boxes N (the taken bits; 0 = every ammo box lies again) | shot (the moving parts, no shot fired)
//   open 0/1 (the cylinder) | load (the pistol's class through the engine's loader, alone)
#pragma once

#include "common.h"
#include "ue.h"

namespace sh2vr::newgun {
void tick(float delta);
API::UObject* actor();   // our gun, or nullptr
bool in_hand();          // our gun is what the game's weapon manager holds
bool part_place(const char* name, ue::Vec3& out);   // a named part's place in the world (a parts line "mesh:drum ...")
void open_cylinder(bool open);   // the drum swung out to the left (on its crane), or back
bool pickup_in_reach();  // the right hand is within reach of the lying revolver or an ammo box: a right grip is the pickup's, not a holster's
bool owned();            // the revolver was picked up (or given by the dev command `own 1`)
int carried();           // its own ammo, carried (the plugin's count: never the pistol's rounds)
int take_carried(int n); // takes up to n of it; returns what was taken
void request_draw();     // the holster spot: into the hand (only when owned)
void request_away();     // the holster spot: back, its rounds kept
} // namespace sh2vr::newgun
