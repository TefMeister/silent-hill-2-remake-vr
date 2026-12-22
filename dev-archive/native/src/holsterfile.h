// holsterfile.h -- the body spots' places and reach from a file of their own (2026-12-22, row SH2-105 step 3).
// Until now the spots were a fixed table (settings.h HOLSTER_SPOTS) and the reach two fixed numbers; Enhanced VR
// Presence's Holsters tab needs them tunable while the game runs.
// The file `sh2vr_holsters.txt` in the profile, read once a second, one "key numbers" a line, all in cm:
//   right_hip <right> <up> <forward>        from the headset, along its left / right turn only (as the table)
//   right_shoulder ... left_shoulder ... left_hip ... right_back ...
//   reach <enter> <leave>                   the hand counts as in a spot inside <enter>, out of it past <leave>
// No file, or a key the file lacks = the table's own number, so nothing changes until a value is set. What sits in
// a spot (which weapon row, the healing item) stays the table's: only places and reach are tunable.
// The MCP Game Bridge offers each as holster.<spot>_right / _up / _fwd, holster.enter, holster.leave (gamevalues.cpp),
// and the right hand's distance to each spot as holster.<spot>_dist, so a change can be proven by a number.
#pragma once

#include "common.h"
#include "settings.h"

namespace sh2vr::holsterfile {

void tick(float delta);                          // game thread, before holsters::tick uses the spots
const settings::HolsterSpot& spot(int i);        // 0..HOLSTER_SPOT_COUNT-1: the table's spot with the file's place
double enter_cm();
double leave_cm();
void note_dist(int i, double cm);                // holsters.cpp: the right hand's distance to spot i this tick
double dist_cm(int i);                           // any thread; < 0 = not measured yet

} // namespace sh2vr::holsterfile
