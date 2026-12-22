// newgun.h -- SH2-107 (2026-12-22): the stand-in revolver: a second gun of the pistol's class, spawned by the plugin and
// written into the game's "weapon in hand" pointer, with its own look (run-time parts), its own rounds, a pickup in the
// world and a holster spot (holsters.cpp); its reload is revolver.cpp. Proven on the pretend headset, b167 - b171
// (modding-notes/2026-12-22f). Dev commands, one per write of sh2vr_newgun.txt in the profile:
//   draw | away | status | rounds N | own 0/1 | look | sockets | where | pickup | fire | spawn | swap | unswap | clip N | destroy
#pragma once

#include "common.h"
#include "ue.h"

namespace sh2vr::newgun {
void tick(float delta);
API::UObject* actor();   // our gun, or nullptr
bool in_hand();          // our gun is what the game's weapon manager holds
bool part_place(const char* name, ue::Vec3& out);   // a named part's place in the world (a parts line "cylinder:drum ...")
void open_cylinder(bool open);
bool pickup_in_reach();  // the right hand is within reach of the lying revolver: a right grip is the pickup's, not a holster's
bool owned();            // the revolver was picked up (or given by the dev command `own 1`)
void request_draw();     // the holster spot: into the hand (only when owned)
void request_away();     // the holster spot: back, its rounds kept                      // the part named drum swung out to the left, or back
} // namespace sh2vr::newgun
