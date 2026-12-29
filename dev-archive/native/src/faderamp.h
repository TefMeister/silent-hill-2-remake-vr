// faderamp.h -- how dark the picture is to be this frame, and whose fade wins when the game sets one too (SH2-092, b198).
// Pure: tests/faderamp_test.cpp. Used by cutfade.cpp.
#pragma once

#include <cstdlib>
#include <cstring>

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

// The three numbers of a cutscene's end from a line like "lead=0.2 hold=0.15 in=0.3" (b216, to try them in the running game). A word that is
// missing, or a number that is none or outside 0 to 10, leaves what was there.
struct CutTune { float lead, hold, in; };
inline CutTune read_tune(const char* text, CutTune t) {
    struct { const char* word; float* to; } want[] = {{"lead=", &t.lead}, {"hold=", &t.hold}, {"in=", &t.in}};
    for (auto& w : want) {
        for (const char* p = text; p != nullptr && *p != 0; ++p) {
            if ((p != text && p[-1] > ' ') || std::strncmp(p, w.word, std::strlen(w.word)) != 0) continue;
            char* end = nullptr;
            const float v = std::strtof(p + std::strlen(w.word), &end);
            if (end != p + std::strlen(w.word) && v >= 0.0f && v <= 10.0f) *w.to = v;
            break;
        }
    }
    return t;
}

// While our black goes over into the game's own light colour at a cutscene's start (b216): how far it is on its way, 0 black to 1 the colour.
inline float into_light(float t, float seconds) { return seconds <= 0.0f || t >= seconds ? 1.0f : t <= 0.0f ? 0.0f : t / seconds; }

} // namespace sh2vr
