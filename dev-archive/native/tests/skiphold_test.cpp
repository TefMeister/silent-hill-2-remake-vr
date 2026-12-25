// skiphold_test.cpp -- the cutscene skip's button (src/skiphold.h, SH2-092). Run by tests/run.sh. No game.
// The game's side is a model made from the holds in Tefa's logs: see skiphold.h.
#include <cstdio>
#include <initializer_list>

#include "../src/skiphold.h"

using sh2vr::SkipHold;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

struct Game {   // counts a press only when it comes at least 1.5 s after the last let-go; needs 2.5 s of it; skips 3.0 s after it began
    float need = 2.5f, land = 3.0f, prompt = 1.5f;
    bool never = false;
    bool was = false, counts = false, skipped = false;
    float up = 1000.0f, held = 0.0f, t = 0.0f;
    void look(bool down, float dt) {
        if (down && !was) { counts = up >= prompt && !never; held = 0.0f; t = 0.0f; }
        if (!down && was) { up = 0.0f; if (held < need) counts = false; }
        if (down) held += dt; else up += dt;
        t += dt;
        if (counts && t >= land && held >= need) skipped = true;
        was = down;
    }
};

struct World {
    SkipHold h{1.5f, 0.8f, 2.1f, 5.0f};
    Game g;
    bool raw = false;   // true = the old way: the game sees the finger and nothing else
    float clock = 0.0f, skip_at = -1.0f, darkest = 0.0f;
    int gave_up = 0, let_go = 0;
    void go(bool finger, float s) {
        for (float t = 0.0f; t < s && !g.skipped; t += 1 / 72.0f) {
            const auto o = h.step(finger, 1 / 72.0f);
            gave_up += o.gave_up; let_go += o.let_go;
            if (h.dark > darkest) darkest = h.dark;
            g.look(raw ? finger : (finger || o.press) && !o.keep_out, 1 / 72.0f);
            clock += 1 / 72.0f;
            if (g.skipped) { skip_at = clock; h.over(); }
        }
    }
};

int main() {
    {   // the model gives what the log gave: 1.37 s, 0.53 s off, 3.00 s, 2.75 s off, 1.36 s, 0.93 s off, 3.40 s: nothing; 2.08 s off, then held: a skip
        World w; w.raw = true;
        w.go(true, 1.37f); w.go(false, 0.53f); w.go(true, 3.00f); w.go(false, 2.75f); w.go(true, 1.36f); w.go(false, 0.93f); w.go(true, 3.40f);
        check(!w.g.skipped, "the old way: the four holds of 00:07 do nothing");
        w.go(false, 2.08f); w.go(true, 3.2f);
        check(w.g.skipped, "the old way: the fifth lands");
    }
    for (float s : {1.36f, 1.37f, 1.47f, 2.0f, 3.5f}) {
        World w; w.go(true, s); w.go(false, 6.0f);
        check(w.g.skipped && w.skip_at < 3.2f, "let go once it looks dark: the skip lands all the same");
        check(w.gave_up == 0, "and nothing is given up");
    }
    {
        World w; w.go(true, 0.6f);
        check(w.h.dark > 0.35f && w.h.dark < 0.45f, "held 0.6 s: 40 per cent dark");
        w.go(false, 4.0f);
        check(!w.g.skipped && w.let_go == 1 && w.h.dark == 0.0f, "let go early: no skip, the picture comes back once");
    }
    {   // a short press, then a real one right after it: the one the old way lost
        World w; w.go(true, 0.6f); w.go(false, 0.5f); w.go(true, 1.6f); w.go(false, 8.0f);
        check(w.g.skipped, "pressed again half a second later: it still lands");
        check(w.skip_at < 0.6f + 2.2f + 3.1f, "as soon as the game takes a press again");
        check(w.gave_up == 0, "before the wait runs out");
    }
    {   // a cutscene the game does not let anyone skip
        World w; w.g.never = true; w.go(true, 9.0f);
        check(w.gave_up == 1, "never skipped: given up once");
        check(w.h.dark == 0.0f, "the picture is back although the finger still holds");
        w.go(false, 0.2f); w.go(true, 0.6f);
        check(w.h.dark > 0.3f, "a new press darkens again");
    }
    {   // nothing pressed: the game's button is left alone
        SkipHold h{1.5f, 0.8f, 2.1f, 5.0f};
        bool touched = false;
        for (int k = 0; k < 720; ++k) { const auto o = h.step(false, 1 / 72.0f); touched = touched || o.press || o.keep_out || o.let_go || o.gave_up; }
        check(!touched && h.dark == 0.0f, "no finger, nothing done");
    }
    {   // the cutscene ends while it is settled: the button must not reach the game in play
        SkipHold h{1.5f, 0.8f, 2.1f, 5.0f};
        for (int k = 0; k < 144; ++k) h.step(true, 1 / 72.0f);
        check(h.settled && h.seen_s > 1.9f, "settled, and the game has seen two seconds of it");
        h.over();
        const auto o = h.step(false, 1 / 72.0f);
        check(!o.press && !o.keep_out && h.dark == 0.0f, "over: hands off the button");
    }
    std::printf("skiphold: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
