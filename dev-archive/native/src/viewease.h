// viewease.h -- THE VIEW NEVER JUMPS AROUND A VAULT, SQUEEZE, CRAWL OR CLIMB (SH2-231, F-803; 2027-01-01). Rule: easerule.h.
// sh2vr_noviewease.txt in the profile = off (the jumps as up to b242, to compare).
#pragma once

namespace sh2vr::viewease {

void look_for_file();                                                    // once a second
void on_pre_view(int view_index, void* position, bool is_double);        // in on_pre_calculate_stereo_view_offset, after everything that places the eye, before headwalk's reading
void tick(float delta);                                                  // game thread: one log line per glide

} // namespace sh2vr::viewease
