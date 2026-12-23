// stuckreload_test.cpp -- the shipped rule of src/stuckreload.h (when the game's reload state counts as stuck, F-554),
// fed with the very sequences the watcher read off the running game on 2026-12-23, ten looks a second.
// Build and run: bash dev-archive/native/tests/run.sh
#include <cstdio>
#include <string>

#include "../src/stuckreload.h"

namespace {
int g_fail = 0;
void check(bool ok, const char* what, const std::string& got) { std::printf("%s  %-92s %s\n", ok ? "PASS" : "FAIL", what, got.c_str()); if (!ok) ++g_fail; }

constexpr float LOOK = 0.1f, LIMIT = 0.6f;
constexpr int MOST = 3;

// each letter is one look:  . = not reloading   A = reloading, an animation plays   S = reloading, nothing plays
// what comes out: the looks at which the state was ended, counted from 1 ("8," = at the eighth)
std::string play(const std::string& looks) {
    sh2vr::StuckReload r;
    std::string out;
    for (size_t i = 0; i < looks.size(); ++i)
        if (r.look(looks[i] != '.', looks[i] == 'A', LOOK, LIMIT, MOST)) out += std::to_string(i + 1) + ",";
    return out;
}
std::string n(char c, int count) { return std::string((size_t)count, c); }
} // namespace

int main() {
    std::string got = play("...." + n('A', 3) + n('S', 8));
    check(got == "12," || got == "13,", "a shot with the game's shotgun: 0.3 s of move, then nothing: ended about 0.6 s later, once", got);
    got = play(n('A', 7) + n('S', 3) + n('.', 10));
    check(got.empty(), "a chambering at the draw: 0.7 s of move, 0.3 s of tail, over by itself: left alone", got.empty() ? "never" : got);
    got = play(n('A', 40));
    check(got.empty(), "a long reload move still playing after 4 s: left alone", got.empty() ? "never" : got);
    got = play(n('S', 5) + "A" + n('S', 5) + ".");
    check(got.empty(), "a move that starts again inside the wait begins the wait anew", got.empty() ? "never" : got);
    got = play(n('.', 60));
    check(got.empty(), "no reload at all: never", got.empty() ? "never" : got);
    got = play(n('S', 100));
    int calls = 0;
    for (char c : got) if (c == ',') ++calls;
    check(calls == MOST, "a call that does not help: tried three times, then left alone", got);
    got = play(n('S', 100) + "." + n('S', 8));
    calls = 0;
    for (char c : got) if (c == ',') ++calls;
    check(calls == MOST + 1, "the next stuck state after that is ended again", got);
    std::printf("stuckreload_test: %s\n", g_fail == 0 ? "all passed" : "FAILED");
    return g_fail == 0 ? 0 : 1;
}
