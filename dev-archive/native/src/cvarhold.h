// cvarhold.h -- keeps ONE chosen engine value in force after the game puts its own back (SH2-182, F-760, 2026-12-30).
// The game writes its DLSS mode's picture size (58) once or twice a run, some 15 s before a load screen goes up; the value from
// sh2vr_devcvars.txt was put only when the file changed, so play ran at 58 while 67 was chosen. Pure numbers, no engine:
// tests/cvarhold_test.cpp. A value that is written back again and again is left alone after MAX_PUTS answers within WINDOW_S:
// every answer makes the engine build its pictures anew, and a fight would be a hitch a second.
#pragma once

#include <cmath>

namespace sh2vr {

struct CvarHold {
    enum class Do { NOTHING, PUT, GIVE_UP };
    static constexpr int MAX_PUTS = 5;
    static constexpr float WINDOW_S = 60.0f;

    void arm(float want) { want_ = want; on_ = true; puts_ = 0; window_ = 0.0f; }
    void release() { on_ = false; }
    bool on() const { return on_; }
    float want() const { return want_; }

    // one look: `now` = what the engine holds, `dt` = seconds since the last look
    Do look(float now, float dt) {
        if (!on_) return Do::NOTHING;
        window_ += dt;
        if (window_ >= WINDOW_S) { window_ = 0.0f; puts_ = 0; }
        if (std::fabs(now - want_) < 0.001f) return Do::NOTHING;
        if (puts_ >= MAX_PUTS) { on_ = false; return Do::GIVE_UP; }
        ++puts_;
        return Do::PUT;
    }

private:
    float want_ = 0.0f, window_ = 0.0f;
    int puts_ = 0;
    bool on_ = false;
};

} // namespace sh2vr
