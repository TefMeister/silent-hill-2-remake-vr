// devturn.h -- A DEV HELPER (2026-12-22): turn the VR view from a file, for unattended runs on the REAL headset.
// The headset lies on the desk and cannot be turned by a script; the pack's input library owns the view's direction
// (its `decoupledYaw`, moved only by the right stick), so neither turning James nor a pad turn through the connector
// moves it (tried 2026-12-22). `sh2vr_turn.txt` in the profile with one number = turn the view by that many degrees
// (+ = right): the injector's own rotation offset is turned about the headset's up axis; the file is deleted. No file =
// nothing. Never part of play. (b147's first try, the pack told to turn James, moved nothing.)
#pragma once

namespace sh2vr::devturn {

void tick(float delta);   // game thread

} // namespace sh2vr::devturn
