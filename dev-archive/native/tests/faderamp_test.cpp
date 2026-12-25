// faderamp_test.cpp -- the cutscene fades (src/faderamp.h, SH2-092). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/faderamp.h"

using namespace sh2vr;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    FadeRamp r;
    check(r.value() == 0.0f && !r.step(1.0f), "not started: nothing");
    r.start(1.0f, 0.0f, 1.0f, false);
    check(r.value() == 1.0f, "begins fully dark");
    r.step(0.25f);
    check(r.value() > 0.74f && r.value() < 0.76f, "a quarter of the way");
    check(!r.step(0.5f), "not done yet");
    check(r.step(0.5f) && !r.on, "done, said once");
    check(!r.step(0.5f), "and not again");
    r.start(0.4f, 1.0f, 0.1f, true);
    check(r.value() > 0.39f, "an end that begins while the skip has it half dark never gets lighter");
    float last = r.value(); bool lighter = false;
    for (int k = 0; k < 30; ++k) { r.step(1 / 72.0f); lighter = lighter || r.value() < last; last = r.value(); }
    check(!lighter && r.on && r.value() == 1.0f, "and stays black");
    r.start(0.0f, 1.0f, 0.0f, true);
    check(r.value() == 1.0f, "no seconds = at once");

    check(at_view(-1.0f, 0.0f, false, true) == AtView::LEAVE, "nothing wanted: left alone");
    check(at_view(1.0f, 1.0f, true, true) == AtView::LEAVE, "ours and black: nothing to do");
    check(at_view(1.0f, 0.0f, true, true) == AtView::PUT_BACK, "lifted: put back");
    check(at_view(1.0f, 0.3f, false, true) == AtView::PUT_BACK, "the game set a lighter one: put back");
    check(at_view(1.0f, 1.0f, false, true) == AtView::PUT_BACK, "the game's own full white over our black: ours");
    check(at_view(0.4f, 1.0f, false, true) == AtView::LEAVE, "we fade in while the game is still dark: the game's");
    check(at_view(0.4f, 0.0f, false, true) == AtView::PUT_BACK, "we fade in and the game's track says clear: ours, no jump to full picture");
    check(at_view(1.0f, 1.0f, true, false) == AtView::PUT_BACK, "black, ours, but switched off by the game: put back");
    check(at_view(-1.0f, 1.0f, true, false) == AtView::LEAVE, "nothing wanted and off: left alone");

    // b199 (Tefa 2026-12-25: "game's own light"): in which colour a cutscene ends
    check(light_end(false, true, false), "the scene fades to a light colour by itself: it ends in that");
    check(!light_end(false, false, false), "a dark fade of its own, or none seen: black");
    check(!light_end(false, true, true), "skipped, already dimmed to black: it stays black, no jump to light");
    check(!light_end(true, true, false), "the switch file asks for black: black");
    std::printf("faderamp: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
