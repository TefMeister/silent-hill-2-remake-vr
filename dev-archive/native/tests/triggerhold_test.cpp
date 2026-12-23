// triggerhold_test.cpp -- the shipped src/triggerhold.h (whose a held trigger is) through whole holds, polled as
// fire.cpp's on_input polls it. The fault it was written for (SH2-108, DC-003): a trigger kept held through the
// sawn-off's lever reached the game the moment the lever was done. Build and run: bash dev-archive/native/tests/run.sh
#include <cstdio>
#include <string>

#include "../src/triggerhold.h"

using sh2vr::TriggerHold;

namespace {
int g_fail = 0;
void check(bool ok, const char* what, const std::string& got) { std::printf("%s  %-86s %s\n", ok ? "PASS" : "FAIL", what, got.c_str()); if (!ok) ++g_fail; }

// each letter is one poll:  . = trigger up   F = down, free to fire   B = down, something is owed (blocked)
//                           G = down, the game's own trigger (its aim stance, or no gun in hand)
// what comes out per poll:  - = the game sees no trigger   ! = a shot of ours   * = an automatic gun fires on
//                           g = the game sees the trigger  c = the empty click
std::string play(const char* polls, bool automatic = false) {
    TriggerHold h;
    std::string out;
    for (const char* p = polls; *p != 0; ++p) {
        const bool fresh = h.poll(*p != '.');
        if (*p == '.') { out += '-'; continue; }
        if (*p == 'B') { h.spend(); out += fresh ? 'c' : '-'; continue; }   // a blocked poll itself never shows the game the trigger
        char now = 0;
        if (fresh) { if (*p == 'G') h.leave_to_game(); else { h.take(); now = '!'; } }
        else if (automatic && h.may_repeat()) now = '*';
        out += now != 0 ? now : h.kept_from_game() ? '-' : 'g';
    }
    return out;
}
void expect(const char* polls, const char* want, const char* what, bool automatic = false) {
    const std::string got = play(polls, automatic);
    check(got == want, what, std::string(polls) + " -> " + got + (got == want ? "" : std::string("  (wanted ") + want + ")"));
}
} // namespace

int main() {
    expect("FFF.F", "!---!", "a pull fires once; let go and pulled again fires again");
    expect("FBBBFFF.", "!-------", "a shot, held through the lever: the game never sees the trigger");
    expect("FBBBFF.F", "!------!", "held through the lever, let go, pulled again: fires");
    expect("BBBFF.", "c-----", "pulled while the rack is owed, held until it is done: one click, never the game's");
    expect("FFFBBFFF.F", "!**------!", "the tommy gun: held through a new magazine it does not start by itself", true);
    expect("FFFF.", "!***-", "the tommy gun: a plain hold goes on firing", true);
    expect("GGG.", "ggg-", "the game's own trigger (aiming, no gun) passes untouched");
    expect("GGBBGG.F", "gg-----!", "the game's own shot leaves a lever owed: held on, it stays kept until let go");
    std::printf("triggerhold_test: %s\n", g_fail == 0 ? "all passed" : "FAILED");
    return g_fail == 0 ? 0 : 1;
}
