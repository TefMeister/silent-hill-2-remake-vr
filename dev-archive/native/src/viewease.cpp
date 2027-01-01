// viewease.cpp -- see viewease.h and easerule.h.
// Which step runs last: the game (the pack's view switch, the game's camera animation, our own ride of James's eyes)
// decides the eye; this runs after all of them, in the injector's own "before the view is built" call, and hands on
// the eye the injector then adds the head to. Nothing places the eye after it. Its proof: the log line per glide says
// how far the game's eye jumped in one frame and how far the eye handed on went in that frame; viewtrace shows both.
// Only near a move (from its beginning to VIEWEASE_AFTER_S after its end), never in a death or a cutscene.
#include "viewease.h"

#include <chrono>
#include <cmath>
#include <cstring>

#include "common.h"
#include "easerule.h"
#include "keyfile.h"
#include "settings.h"
#include "traversalview.h"
#include "uevr/API.hpp"

namespace sh2vr::viewease {

namespace {
bool g_off = false;
easerule::State g_s;
double g_fix[3]{};                       // this frame's change, for the second eye
std::chrono::steady_clock::time_point g_t;
bool g_have_t = false;
// for the log line (written in the tick, not in the view call)
int g_glides_said = 0, g_said = 0;
double g_jump_cm = 0.0, g_went_cm = 0.0; bool g_new = false;

void read3(const void* p, bool is_double, double out[3]) {
    if (is_double) { std::memcpy(out, p, 3 * sizeof(double)); return; }
    float f[3]; std::memcpy(f, p, sizeof f); out[0] = f[0]; out[1] = f[1]; out[2] = f[2];
}
void write3(void* p, bool is_double, const double in[3]) {
    if (is_double) { std::memcpy(p, in, 3 * sizeof(double)); return; }
    const float f[3] = {(float)in[0], (float)in[1], (float)in[2]}; std::memcpy(p, f, sizeof f);
}
} // namespace

void look_for_file() { g_off = keyfile::exists(settings::VIEWEASE_OFF_FILE); }

void on_pre_view(int view_index, void* position, bool is_double) {
    if (position == nullptr || !settings::VIEWEASE || g_off) return;
    double in[3]; read3(position, is_double, in);
    if (view_index != 0) {   // the second eye of the same frame: the same change
        if (g_s.have && g_s.left > 0.0) { const double out[3] = {in[0] + g_fix[0], in[1] + g_fix[1], in[2] + g_fix[2]}; write3(position, is_double, out); }
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    const double dt = g_have_t ? std::chrono::duration<double>(now - g_t).count() : 0.0;
    g_t = now; g_have_t = true;
    if (dt > settings::VIEWEASE_GAP_S) { g_s = easerule::State{}; g_fix[0] = g_fix[1] = g_fix[2] = 0.0; return; }   // a long gap (a load, a stall): start clean
    if (!traversalview::near_move()) {   // not near a move: nothing is changed, but the eye's last place and step are kept, so a move's very first frame can be judged
        for (int i = 0; i < 3; ++i) { g_s.step[i] = g_s.have ? in[i] - g_s.in[i] : 0.0; g_s.in[i] = g_s.shown[i] = in[i]; g_fix[i] = 0.0; }
        g_s.have = true; g_s.left = 0.0;
        return;
    }
    const double was[3] = {g_s.shown[0], g_s.shown[1], g_s.shown[2]}, in_was[3] = {g_s.in[0], g_s.in[1], g_s.in[2]};
    const bool had = g_s.have; const int glides = g_s.glides;
    double out[3];
    easerule::frame(g_s, in, dt, out, settings::VIEWEASE_NUMBERS);
    for (int i = 0; i < 3; ++i) g_fix[i] = out[i] - in[i];
    if (had && g_s.glides != glides) {
        g_jump_cm = std::sqrt((in[0] - in_was[0]) * (in[0] - in_was[0]) + (in[1] - in_was[1]) * (in[1] - in_was[1]) + (in[2] - in_was[2]) * (in[2] - in_was[2]));
        g_went_cm = std::sqrt((out[0] - was[0]) * (out[0] - was[0]) + (out[1] - was[1]) * (out[1] - was[1]) + (out[2] - was[2]) * (out[2] - was[2]));
        g_new = true;
    }
    if (g_s.left > 0.0) write3(position, is_double, out);
}

void tick(float) {
    if (!g_new) return;
    g_new = false; ++g_glides_said;
    if (g_said < settings::VIEWEASE_SAY_MOST) {
        ++g_said;
        LOGI("%s viewease: near a move the game's eye jumped %.1f cm in one frame; the eye handed on went %.1f cm in that frame and glides the rest over %.2f s (glide %d of this run)",
             TAG, g_jump_cm, g_went_cm, settings::VIEWEASE_NUMBERS.glide_s, g_glides_said);
    }
}

} // namespace sh2vr::viewease
