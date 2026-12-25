// dangerdraw.h -- the game does not draw a weapon for a player whose hand is meant to be empty (2026-12-25, SH2-117 / SH2-118).
#pragma once

namespace sh2vr::dangerdraw {

// Once a frame, from the holsters: true = the hand is meant to be empty. Only a change (and a look once a second) writes.
void tick(float delta, bool meant_empty);
// Right before a weapon is put away: thrown a frame later the game had already asked for the weapon again (b183, 3 of 3).
void before_away();

} // namespace sh2vr::dangerdraw
