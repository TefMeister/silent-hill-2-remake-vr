// headwalk.h -- OUR OWN ROOMSCALE WALK in place of the injector's (SH2-224, SH2-003; 2027-01-01). The rule: leanrule.h.
// The injector's VR_RoomscaleMovement stays off; roomscale.cpp still decides WHEN James may be walked by the head.
// sh2vr_injectorwalk.txt in the profile = the injector's own walk again (the view is held back at a desk).
#pragma once

namespace sh2vr::headwalk {

bool ours();                                                            // our walk is the one in use (no sh2vr_injectorwalk.txt)
void look_for_file();                                                   // once a second, from roomscale.cpp
void tick(float delta, bool may_walk);                                  // game thread, EVERY frame
void reset();                                                           // James was the game's: the next lean starts free
void on_pre_view(int view_index, const void* position, bool is_double);   // LAST in on_pre_calculate_stereo_view_offset: the game's own eye
void on_post_view(int view_index, const void* position, bool is_double);  // FIRST in on_post_calculate_stereo_view_offset: the injector's eye
// SH2-235, for wallfade.cpp: the darkness wanted now (0 to 1), the head's level distance from James and where the surface stands on that line (cm; under 0 = not asked or free)
double wall_dark();
double wall_head_cm();
double wall_hit_cm();
void say_off(const char* why);                                          // roomscale.cpp: the walk ends; one line of what it did

} // namespace sh2vr::headwalk
