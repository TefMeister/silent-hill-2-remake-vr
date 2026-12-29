// places_wake.h -- the eye's place for places_wake.cpp, which asks whether a sleeping placed enemy is woken (SH2-149; the rule: wakerule.h)
#pragma once

namespace sh2vr::places::wake {

void on_view(const void* position, const void* rotation, bool is_double);   // the END of on_post_calculate_stereo_view_offset: what is really seen

} // namespace sh2vr::places::wake
