// faderamp.h -- how dark the picture is to be this frame, and whose fade wins when the game sets one too (SH2-092, b198).
// Pure: tests/faderamp_test.cpp. Used by cutfade.cpp.
#pragma once

namespace sh2vr {

struct FadeRamp {   // from one darkness to another over some seconds; hold = stay at the last one, else done
    float from = 0.0f, to = 0.0f, seconds = 0.0f, t = 0.0f;
    bool on = false, hold = false;

    void start(float a, float b, float s, bool h) { from = a; to = b; seconds = s; hold = h; t = 0.0f; on = true; }
    void stop() { on = false; }
    float value() const {
        if (!on) return 0.0f;
        if (seconds <= 0.0f || t >= seconds) return to;
        return from + (to - from) * (t / seconds);
    }
    bool step(float dt) {   // true = it ended just now and does not hold
        if (!on) return false;
        t += dt;
        if (hold || t < seconds) return false;
        on = false;
        return true;
    }
};

// At the last step before the view is drawn. `want` = ours (under 0 = none), `there` = the darkness found, `ours` = the colour found is the
// one we wrote (nobody else has set a fade since), `on` = the camera's fade is switched on (off = the view does not read it at all).
enum class AtView { LEAVE, PUT_BACK };
inline AtView at_view(float want, float there, bool ours, bool on) {
    if (want < 0.0f) return AtView::LEAVE;
    if (!on) return AtView::PUT_BACK;
    const bool same = there > want - 0.004f && there < want + 0.004f;
    if (ours && same) return AtView::LEAVE;
    if (!ours && there > want) return AtView::LEAVE;   // the game's own fade is the darker one: its scene, its fade
    return AtView::PUT_BACK;
}

// The colour a cutscene ends in (b199, Tefa 2026-12-25: "game's own light"): the game's own when this scene fades to a light one. Not when
// the picture is already dimmed by us (a skip goes to black: no jump from black to light), nor when the switch file asks for black.
inline bool light_end(bool black_asked, bool game_light, bool dark_already) { return !black_asked && game_light && !dark_already; }

} // namespace sh2vr
