// pictureseats_test.cpp -- a new picture size always gets a seat in the end (src/pictureseats.h, SH2-065). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/pictureseats.h"

using namespace sh2vr::seats;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

struct Room {
    static constexpr int N = 6;
    Seat s[N]; int let_go = 0;
    int ask(uint64_t w, uint32_t h, uint64_t now) {   // as wirepaint_gpu.cpp does it
        int i = find(s, N, w, h);
        if (i < 0) { i = seat_for_new(s, N, now); if (i < 0) return -1; if (s[i].taken) ++let_go; s[i] = {}; s[i].taken = true; s[i].w = w; s[i].h = h; }
        s[i].used_ms = now;
        return i;
    }
};

int main() {
    {   // Tefa's run of 2026-12-28: the street at 58, the inventory's four sizes, then the inner size goes to 67
        Room r; uint64_t t = 1000;
        for (int f = 0; f < 200; ++f, t += 14) { r.ask(1212, 664, t); r.ask(2424, 1328, t); }
        for (int f = 0; f < 100; ++f, t += 14) { r.ask(558, 314, t); r.ask(1116, 628, t); r.ask(1116, 314, t); r.ask(2232, 628, t); }
        for (int f = 0; f < 300; ++f, t += 14) { r.ask(1212, 664, t); r.ask(2424, 1328, t); }
        check(r.let_go == 0, "six sizes: nobody is sent away");
        int painted = 0, first = -1;
        for (int f = 0; f < 1000; ++f, t += 14) { const bool ok = r.ask(1416, 772, t) >= 0 && r.ask(2832, 1544, t) >= 0; painted += ok; if (ok && first < 0) first = f; }
        check(first == 0, "the new size is painted at once: the inventory's seats had been idle");
        check(painted == 1000 && r.let_go == 2, "and in every frame after, two seats given over once");
    }
    {   // every seat in use to the last moment
        Room r; uint64_t t = 0;
        for (int f = 0; f < 100; ++f, t += 14) for (int k = 0; k < 6; ++k) r.ask(100 + k, 50, t);
        int first = -1;
        for (int f = 0; f < 400; ++f, t += 14) if (r.ask(999, 50, t) >= 0 && first < 0) first = f;
        check(first * 14 >= (int)IDLE_MS - 28 && first * 14 <= (int)IDLE_MS + 28, "all six just used: the new size waits until the card is surely done, then gets one");
    }
    {
        Seat s[2]; s[0].taken = s[1].taken = true; s[0].w = 5; s[0].h = 5; s[1].w = 6; s[1].h = 6; s[0].used_ms = 100; s[1].used_ms = 50;
        check(seat_for_new(s, 2, 10000) == 1, "the one idle longest goes");
        s[0].stale = true;
        check(find(s, 2, 5, 5) == -1, "a seat with pictures of an old format is not found");
        int a = 0, b = 0; s[1].with = &a;
        check(find(s, 2, 6, 6, &b) == -1 && find(s, 2, 6, 6, &a) == 1, "the same size with something else beside it is another seat");
    }
    std::printf("pictureseats: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
