// viewtrace.h -- A PROBE: every frame's view, in one log line, while sh2vr_viewtrace.txt is in the profile (SH2-231, 2027-01-01).
// For "a little jerk, just a few frames, where the picture pulls back and forth" at a vault: where the picture is drawn
// from (the middle of the injector's two eyes), where the game's own eye is, where James is, and the head's offset in
// the room, frame by frame. Measures only; at most VIEWTRACE_LINES lines for each time the file is put there.
#pragma once

namespace sh2vr::viewtrace {

void look_for_file();                                              // once a second
void on_view(const double game_eye[3], const double mid[3], const double room_offset_m[2]);   // from headwalk's whole view

} // namespace sh2vr::viewtrace
