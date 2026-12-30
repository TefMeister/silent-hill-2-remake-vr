// devturn.h -- A DEV HELPER (2026-12-22, F-505 / SH2-101): turn the VR view from a file, for unattended runs on the
// REAL headset, which lies on the desk and cannot be turned by a script.
// What failed (do not repeat): the pack told to turn James, a pad turn through the connector, a pack Lua event, and
// (b147-b150) the injector's rotation offset turned by 60 degrees: its value changed in the log, the picture did not.
// b151: `sh2vr_turn.txt` in the profile holds "<degrees> [mode]" and is read every half second; while it is there the
// view is HELD turned by that many degrees (+ = right) about the world's up axis; the file away = no turn.
// 2026-12-30: "<degrees> <mode> <sway> <speed>": the view turns steadily to and fro about that direction, `sway` degrees to each side at
// `speed` degrees a second (swaypath.h): a slow look round nobody has to make, the same every time (the shimmer, SH2-082).
//   mode 0 (default): the turn is added to the engine's view rotation in on_pre_calculate_stereo_view_offset, AFTER the
//       pack's on_early write (its decoupled yaw) and BEFORE the injector adds the headset: everything downstream
//       (the eyes' offsets, the pack's body yaw, our own post steps) sees one turned view.
//   mode 1: the turn is made on the injector's RESULT in on_post_calculate_stereo_view_offset: the eye's place is
//       swung about the camera's origin (kept from the pre call) and the yaw added, so the two eyes stay a true pair.
// Which step runs last: mode 0 the injector's own view maths (it only ADDS the headset to what we wrote); mode 1 we do,
// after every other post step of this plugin. Proof: the log line carries the yaw in and out for both eyes, and two
// eye pictures 90 degrees apart. No file = nothing. Never part of play.
#pragma once

namespace sh2vr::devturn {

void tick(float delta);   // game thread
void on_pre_view(int view_index, void* position, void* rotation, bool is_double);    // game thread, after the plugin's other pre steps
void on_post_view(int view_index, void* position, void* rotation, bool is_double);   // game thread, after the plugin's other post steps

} // namespace sh2vr::devturn
