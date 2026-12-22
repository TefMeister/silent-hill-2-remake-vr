// settings_arms.h -- the numbers of the looser-arms steps (arms.cpp, ik.cpp; rows SH2-080 / SH2-063). Included at the
// end of settings.h.
#pragma once

namespace sh2vr::settings {

constexpr const wchar_t* ARMS_FILE = L"sh2vr_arms.txt";        // the switch file: no file = nothing changes
constexpr const wchar_t* ARMS_BONES_FILE = L"sh2vr_bones.txt";  // the probe's bone list
constexpr float ARMS_LOOK_S = 1.0f;                            // how often the file is read
constexpr double ARMS_STRETCH_CEILING_CM = 60.0;               // the file cannot ask for more stretch than this
constexpr double ARMS_SHOULDER_MAX_CM = 40.0;                  // nor move the arm copy further than this on any axis

} // namespace sh2vr::settings
