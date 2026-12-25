// rumblelog.cpp -- see rumblelog.h
#include "rumblelog.h"

#include <algorithm>

#include "common.h"

namespace sh2vr::rumblelog {

namespace {
constexpr int LINES_MAX = 400;               // a run's lines
constexpr ULONGLONG STILL_ON_EVERY_MS = 2000;   // while a rumble lasts: its strength now, this often
constexpr float FULL = 65535.0f;             // XInput's strongest

struct Run { bool on = false; ULONGLONG began = 0, said = 0; int calls = 0; WORD peak_low = 0, peak_high = 0; };
Run g_run;
int g_lines = 0;
bool room() { return g_lines++ < LINES_MAX; }
} // namespace

void on_set_state(unsigned user_index, const XINPUT_VIBRATION* vibration) {
    if (vibration == nullptr || user_index != 0) return;
    const WORD low = vibration->wLeftMotorSpeed, high = vibration->wRightMotorSpeed;
    const bool on = low != 0 || high != 0;
    const ULONGLONG now = GetTickCount64();
    if (on && !g_run.on) {
        g_run = {true, now, now, 0, 0, 0};
        if (room()) LOGI("%s rumble: the game starts one: strong motor %.3f, light motor %.3f", TAG, low / FULL, high / FULL);
    }
    if (g_run.on) {
        ++g_run.calls;
        g_run.peak_low = (std::max)(g_run.peak_low, low);
        g_run.peak_high = (std::max)(g_run.peak_high, high);
        if (on && now - g_run.said >= STILL_ON_EVERY_MS) {
            g_run.said = now;
            if (room()) LOGI("%s rumble: still on after %.1f s: strong %.3f, light %.3f", TAG, (now - g_run.began) / 1000.0, low / FULL, high / FULL);
        }
    }
    if (!on && g_run.on) {
        if (room()) LOGI("%s rumble: off after %.2f s: %d calls, strongest: strong %.3f, light %.3f", TAG, (now - g_run.began) / 1000.0, g_run.calls,
                         g_run.peak_low / FULL, g_run.peak_high / FULL);
        g_run.on = false;
    }
}

} // namespace sh2vr::rumblelog
