// skiphold.h -- the cutscene skip's button, between the finger and the game (SH2-092, b198). Pure: tests/skiphold_test.cpp.
//
// What the logs say (2026-12-20/21, b136 and b137) [measured]: a skip lands 3.0 s after the press (4 of 4: 3.02, 3.01, 3.01 and, on b135,
// about half a second after a finger had already let go). The picture was black after 1.5 s, so Tefa let go at 1.36, 1.37 and 1.47 s,
// taking it for done: no skip. And two holds of 3.00 and 3.40 s did nothing: both were pressed 0.53 and 0.93 s after the finger had last
// let go; every press that worked came later than that (2.08 s or more). So [hypothesis, fits 6 of 6]: a press that comes while the
// game's prompt is still going away is not counted.
//
// So: the picture darkens while the button is held; past `commit_at` of the way it is settled: the picture goes on to black by itself and the
// game goes on seeing the button held until the cutscene ends. And after a let-go the game sees no press for `again_s`, so that the one
// it does see counts.
#pragma once

namespace sh2vr {

struct SkipHold {
    float dark_s, commit_at, again_s, wait_s;
    SkipHold(float dark, float commit, float again, float wait) : dark_s(dark), commit_at(commit), again_s(again), wait_s(wait) {}

    float dark = 0.0f;           // how dark the picture is to be, 0 to 1
    bool settled = false;        // it will be skipped, whatever the finger does
    float settled_s = 0.0f;
    float since_up = 1000.0f;    // since the game last saw the button let go
    float seen_s = 0.0f;         // how long the game has seen it held in this go
    bool seen = false;           // the game sees it held

    struct Out {
        bool press = false;      // hold the button for the game although the finger let go
        bool keep_out = false;   // the game is not to see a press yet
        bool gave_up = false;    // settled, and the cutscene did not end: the picture comes back
        bool let_go = false;     // let go before it was settled: the picture comes back
    };

    void over() { dark = 0.0f; settled = false; settled_s = 0.0f; seen = false; seen_s = 0.0f; since_up = 1000.0f; m_spent = false; }   // the cutscene ended

    Out step(bool finger, float dt) {
        Out o;
        if (!finger) m_spent = false;
        const bool wants = settled || (finger && !m_spent);
        if (settled) {
            settled_s += dt;
            dark += dt / dark_s;
            if (settled_s > wait_s) { o.gave_up = true; settled = false; settled_s = 0.0f; dark = 0.0f; m_spent = finger; }
        } else if (wants) {
            dark += dt / dark_s;
            if (dark >= commit_at) { settled = true; settled_s = 0.0f; }
        } else {
            o.let_go = dark > 0.0f;
            dark = 0.0f;
        }
        if (dark > 1.0f) dark = 1.0f;

        const bool hold = settled || finger;   // what the game would see without the wait
        if (!seen && since_up < again_s) { o.keep_out = true; since_up += dt; seen_s = 0.0f; return o; }
        o.press = settled;
        if (hold) { seen = true; seen_s += dt; return o; }
        if (seen) { seen = false; since_up = 0.0f; o.keep_out = true; }   // from the very next look on
        since_up += dt;
        seen_s = 0.0f;
        return o;
    }

private:
    bool m_spent = false;   // this press was given up on: a new one is needed
};

} // namespace sh2vr
