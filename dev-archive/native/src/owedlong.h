// owedlong.h -- the pump or bolt the game's shotgun and rifle still owe, kept while the gun is put away (2026-12-25, SH2-125;
// tests/owedlong_test.cpp runs this very code). The pack's scripts hold the lock itself ("the gate") and forget it the moment the
// gun leaves the hand; here it is remembered per gun, and the scripts are told again at the next draw. The pistol's slide
// (owedrack.h) and our own guns keep theirs in the same way.
#pragma once

namespace sh2vr {

struct OwedLong {
    enum Kind { NONE = -1, SHOTGUN = 0, RIFLE = 1 };
    static constexpr float SETTLE_S = 0.3f;    // the scripts see a new gun a moment after the hand has it; until then the gate is the last gun's
    static constexpr float ASK_EVERY_S = 0.5f;
    static constexpr float GIVE_UP_S = 3.0f;   // scripts that never answer (the pump by hand switched off): the gun must fire again

    bool owed[2] = {false, false};
    bool telling = false;           // the gun in the hand owes, and the scripts do not know yet
    const void* player = nullptr;
    int hand = NONE;
    float held_s = 0.0f, ask_s = 0.0f;

    bool waits() const { return telling; }   // no shot meanwhile

    // once a tick; the kind to tell the scripts about, or NONE
    int tick(const void* player_now, int kind, bool gate, float delta) {
        if (player_now != player) { *this = OwedLong{}; player = player_now; }   // a load, a death, another save
        if (kind != hand) {
            hand = kind;
            held_s = ask_s = 0.0f;
            telling = kind != NONE && owed[kind];
            return NONE;
        }
        if (kind == NONE) return NONE;
        held_s += delta;
        if (held_s < SETTLE_S) return NONE;
        if (telling && gate) telling = false;
        if (telling && held_s > GIVE_UP_S) { telling = false; owed[kind] = false; }
        if (telling) {
            if ((ask_s -= delta) > 0.0f) return NONE;
            ask_s = ASK_EVERY_S;
            return kind;
        }
        owed[kind] = gate;
        return NONE;
    }
};

} // namespace sh2vr
