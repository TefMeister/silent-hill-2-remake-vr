// owedlong_test.cpp -- an owed pump or bolt over a put-away (src/owedlong.h, SH2-125). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/owedlong.h"

using sh2vr::OwedLong;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static int james, other;

// the pack's scripts, as they treat the lock: a shot sets it, the pump clears it, a gun out of the hand clears it (a frame late)
struct Scripts {
    OwedLong o; bool gate = false, deaf = false; int hand = OwedLong::NONE, told = 0; const void* who = &james;
    void frames(int n = 60) {
        for (int i = 0; i < n; ++i) {
            const int t = o.tick(who, hand, gate, 1 / 60.0f);
            if (t != OwedLong::NONE) { ++told; if (!deaf && t == hand) gate = true; }
        }
    }
    void take(int gun) { hand = gun; frames(1); gate = false; frames(); }
    void shot() { gate = true; frames(); }
    void pump() { gate = false; frames(); }
    bool fires() const { return !gate && !o.waits(); }
};

int main() {
    using K = OwedLong;
    { Scripts s; s.take(K::SHOTGUN); check(s.fires() && s.told == 0, "a gun that owes nothing fires at once"); s.shot(); check(!s.fires(), "after a shot the pump is owed"); s.take(K::NONE); s.take(K::SHOTGUN); check(!s.fires() && s.told == 1, "still owed after a put-away, told once"); s.pump(); check(s.fires(), "pumped: it fires"); s.take(K::NONE); s.take(K::SHOTGUN); check(s.fires(), "and nothing is owed any more"); }
    { Scripts s; s.take(K::RIFLE); s.shot(); s.take(K::SHOTGUN); check(s.fires(), "the rifle's bolt does not hold back the shotgun"); s.shot(); s.pump(); s.take(K::RIFLE); check(!s.fires(), "the rifle still owes"); s.pump(); check(s.fires(), "worked: it fires"); }
    { Scripts s; s.take(K::RIFLE); s.shot(); s.take(K::NONE); s.hand = K::RIFLE; s.gate = false; s.frames(3); check(!s.fires(), "no shot in the moment before the scripts know"); }
    { Scripts s; s.take(K::RIFLE); s.shot(); s.take(K::NONE); s.who = &other; s.take(K::RIFLE); check(s.fires(), "another James (a load) owes nothing"); }
    { Scripts s; s.take(K::SHOTGUN); s.shot(); s.take(K::NONE); s.deaf = true; s.take(K::SHOTGUN); check(!s.fires(), "scripts that do not answer: it waits"); s.frames(240); check(s.fires(), "but not for ever"); }
    { Scripts s; s.take(K::SHOTGUN); s.shot(); for (int i = 0; i < 5; ++i) { s.take(K::NONE); s.take(K::SHOTGUN); } check(!s.fires(), "five times away and out: still owed"); }
    std::printf("owedlong: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
