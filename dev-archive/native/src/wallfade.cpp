// wallfade.cpp -- see wallfade.h.
#include "wallfade.h"

#include "common.h"
#include "cutscreen.h"
#include "headwalk.h"
#include "keyfile.h"
#include "settings.h"

namespace sh2vr::wallfade {

namespace {
bool g_off = false;
bool g_on = false;            // a darkness of ours is showing
float g_s = 0.0f;             // this one: how long
double g_darkest = 0.0, g_far_cm = 0.0;
int g_frames = 0, g_given = 0, g_said = 0;
bool say() { return g_said < settings::WALLFADE_SAY_MOST && ++g_said > 0; }

void over(const char* why) {
    cutscreen::shade_end();
    if (say()) LOGI("%s wallfade: the picture is back (%s) after %.1f s: darkest %.2f, the head at most %.0f cm from James; %d frame(s) shown, %d left to another fade", TAG, why, g_s, g_darkest, g_far_cm, g_frames, g_given);
    g_on = false;
}
} // namespace

void look_for_file() { g_off = keyfile::exists(settings::WALLFADE_OFF_FILE); }

void tick(float delta) {
    if (!settings::WALLFADE) return;
    const double dark = g_off || !headwalk::ours() ? 0.0 : headwalk::wall_dark();
    if (!(dark > 0.004)) {
        if (g_on) over(g_off ? "sh2vr_nowallfade.txt" : "the head is clear of it");
        return;
    }
    const double head = headwalk::wall_head_cm(), hit = headwalk::wall_hit_cm();
    if (!g_on) {
        g_on = true; g_s = 0.0f; g_darkest = 0.0; g_far_cm = 0.0; g_frames = g_given = 0;
        if (say()) {
            if (hit >= 0.0) LOGI("%s wallfade: the head goes through what stopped James (the head %.0f cm from him, the surface at %.0f cm): the picture darkens", TAG, head, hit);
            else LOGI("%s wallfade: the head is %.0f cm from a stopped James and no line at head height meets anything (a fence, a barrier nobody sees) or it cannot be asked: the picture darkens by the distance", TAG, head);
        }
    }
    g_s += delta;
    if (dark > g_darkest) g_darkest = dark;
    if (head > g_far_cm) g_far_cm = head;
    if (cutscreen::shade((float)dark)) ++g_frames; else ++g_given;
}

} // namespace sh2vr::wallfade
