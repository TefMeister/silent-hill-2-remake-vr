// viewtrace.cpp -- see viewtrace.h. A probe in its own file: archived when SH2-231 is closed.
#include "viewtrace.h"

#include <chrono>

#include "common.h"
#include "keyfile.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::viewtrace {

namespace {
bool g_on = false;
int g_lines = 0;
double g_was[3]{}; bool g_have_was = false;
std::chrono::steady_clock::time_point g_t;
} // namespace

void look_for_file() {
    const bool there = keyfile::exists(settings::VIEWTRACE_FILE);
    if (there && !g_on) { g_lines = 0; g_have_was = false; LOGI("%s viewtrace: on (at most %d frames)", TAG, settings::VIEWTRACE_LINES); }
    if (!there && g_on) LOGI("%s viewtrace: off after %d frames", TAG, g_lines);
    g_on = there;
}

void on_view(const double game_eye[3], const double mid[3], const double room_offset_m[2]) {
    if (!g_on || g_lines >= settings::VIEWTRACE_LINES) return;
    const auto now = std::chrono::steady_clock::now();
    const double ms = g_have_was ? std::chrono::duration<double, std::milli>(now - g_t).count() : 0.0;
    g_t = now;
    ue::Vec3 j{};
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn != nullptr) ue::call_ret(pawn, L"K2_GetActorLocation", {}, j);
    const double sx = g_have_was ? mid[0] - g_was[0] : 0.0, sy = g_have_was ? mid[1] - g_was[1] : 0.0, sz = g_have_was ? mid[2] - g_was[2] : 0.0;
    g_was[0] = mid[0]; g_was[1] = mid[1]; g_was[2] = mid[2]; g_have_was = true;
    ++g_lines;
    // "vt" lines are read by a script (dev-archive/tools/viewtrace.py): frame, ms since the last, the view, its step, the game's eye, James, the room offset
    LOGI("%s vt %d %.1f view %.1f %.1f %.1f step %.2f %.2f %.2f eye %.1f %.1f %.1f james %.1f %.1f %.1f room %.1f %.1f",
         TAG, g_lines, ms, mid[0], mid[1], mid[2], sx, sy, sz, game_eye[0], game_eye[1], game_eye[2], j.x, j.y, j.z, room_offset_m[0] * 100.0, room_offset_m[1] * 100.0);
}

} // namespace sh2vr::viewtrace
