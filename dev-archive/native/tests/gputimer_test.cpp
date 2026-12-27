// gputimer_test.cpp -- keys and marks-to-segments of the card timer (src/gputimer_math.h, SH2-163). Run by tests/run.sh. No game.
#include <cstdio>
#include <cstring>

#include "../src/gputimer_math.h"

using namespace sh2vr::gputimer;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    check(kind_of(key_of(KIND_COMPUTE, 0x1A3FBA925C0ull)) == KIND_COMPUTE && kind_letter(key_of(KIND_DRAW, 5)) == 'D', "the kind rides in the key");
    check(key_of(KIND_DRAW, 0) != KEY_END, "a draw into an unknown picture is not the end mark");
    check(key_of(KIND_COMPUTE, 7) != key_of(KIND_INDIRECT, 7), "the same program as compute and as indirect are two keys");
    char h[96];
    hint_of(key_of(KIND_DRAW, stage_key(1225, 1336, 1228, 3 | 0x10)), 0, 0, 0, h, sizeof h);
    check(std::strcmp(h, "draws into 1225x1336 at 1228, 3 colour + depth") == 0, "a picture shape reads back");
    hint_of(key_of(KIND_COMPUTE, 99), 154, 167, 1, h, sizeof h);
    check(std::strcmp(h, "compute, largest job 154x167x1 groups") == 0, "a compute hint");
    check(stage_key(1225, 1336, 0, 1) != stage_key(1225, 1336, 1228, 1), "the two eyes of one sheet are two shapes");

    int A = 0, B = 0;   // two lists
    const void* la = &A; const void* lb = &B;
    // list A: draw from 100, compute from 160, closed at 200. List B (recorded in between): compute from 150, closed at 400.
    const void* lists[] = {la, lb, la, la, lb};
    const unsigned long long kd = key_of(KIND_DRAW, 1), kc = key_of(KIND_COMPUTE, 2);
    const unsigned long long keys[] = {kd, kc, kc, KEY_END, KEY_END};
    const unsigned long long t[] = {100, 150, 160, 200, 400};
    std::vector<Segment> s;
    unsigned dropped = segments_of(lists, keys, t, 5, 1000, s);
    check(dropped == 0 && s.size() == 3, "three segments from five marks");
    check(s[0].key == kd && s[0].ticks == 60 && s[0].at == 0, "list A's draws: to its own next mark, not list B's");
    check(s[1].key == kc && s[1].ticks == 40 && s[1].at == 2, "list A's compute: to its close");
    check(s[2].key == kc && s[2].ticks == 250 && s[2].at == 1, "list B's compute");

    // a list used again after its close: the end mark starts nothing
    const void* l2[] = {la, la, la, la};
    const unsigned long long k2[] = {kd, KEY_END, kc, KEY_END};
    const unsigned long long t2[] = {10, 20, 500, 530};
    s.clear(); dropped = segments_of(l2, k2, t2, 4, 1000, s);
    check(dropped == 0 && s.size() == 2 && s[0].ticks == 10 && s[1].ticks == 30, "the gap between a close and the next use is nobody's time");

    // a clock that runs backwards, and a segment too long to be one frame's: left out and counted
    const void* l3[] = {la, la, lb, lb};
    const unsigned long long k3[] = {kd, KEY_END, kc, KEY_END};
    const unsigned long long t3[] = {50, 40, 0, 5000};
    s.clear(); dropped = segments_of(l3, k3, t3, 4, 1000, s);
    check(dropped == 2 && s.empty(), "odd segments are left out, never guessed");

    // an open segment with no next mark (the list was still being written at the frame's end): nothing
    const void* l4[] = {la};
    s.clear(); dropped = segments_of(l4, &kd, t, 1, 1000, s);
    check(dropped == 0 && s.empty(), "a mark alone is no segment");

    // a chain: one list's own marks in order
    const unsigned long long kk[] = {kd, kc, kd, KEY_END, kc, KEY_END};
    const unsigned long long tt[] = {100, 130, 170, 180, 900, 950};
    s.clear(); dropped = chain_segments(kk, tt, 6, 1000, s);
    check(dropped == 0 && s.size() == 4 && s[0].ticks == 30 && s[1].ticks == 40 && s[2].ticks == 10 && s[3].ticks == 50 && s[3].at == 4, "a chain: each mark to the next, the end mark starts none");
    const unsigned long long tb[] = {100, 90, 5000, 5001, 1, 2};
    s.clear(); dropped = chain_segments(kk, tb, 6, 1000, s);
    check(dropped == 2 && s.size() == 2, "a chain: a clock running backwards and an over-long segment are left out");
    s.clear(); check(chain_segments(kk, tt, 1, 1000, s) == 0 && s.empty(), "a chain of one mark is nothing");

    std::printf("gputimer_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
