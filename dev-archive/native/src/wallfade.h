// wallfade.h -- THE HEAD PAST A WALL: the picture goes dark there (SH2-235, 2027-01-01).
// Our own roomscale walk (headwalk.cpp) never holds the view back, so the head can go through what stopped James: a
// wall, a locked door, a cupboard. headwalk.cpp says how dark the picture should be (the rule: wallfade_rule.h); this
// file only shows it, with the game's own camera fade that the cutscene screen, the load black and the death use.
//
// Which step runs last: this tick is the LAST in the frame to ask for a darkness (after loadblack, deathview and
// cutscreen), and it asks in a way that gives way: the darker of what another of ours asked for in this frame, and
// nothing at all while the game's own fade stands (cutscreen::shade). The darkness asked for is then put back before
// each view is drawn like every other of ours (cutscreen::fade_at_view). It proves itself: one line when it starts and
// one when it is over (how long, how dark, how far the head was, how many frames were left to another fade).
// sh2vr_nowallfade.txt in the profile = off.
#pragma once

namespace sh2vr::wallfade {

void look_for_file();      // once a second, from headwalk.cpp
void tick(float delta);    // game thread, every frame, AFTER cutscreen::tick

} // namespace sh2vr::wallfade
