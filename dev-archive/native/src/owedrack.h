// owedrack.h -- the rack the game's pistol still owes, kept while the pistol is put away (2026-12-23, SH2-112;
// tests/owedrack_test.cpp runs this very code; rack.cpp asks it once a tick). The game makes a fresh pistol actor at every
// draw, so the debt cannot live with the actor: it is James's one pistol's. The sawn-off's lever and the tommy gun's bolt
// stay owed across a put-away in the same way.
// It is forgotten when the slide is racked, when the player is another one (a load, a death, another save), or when the
// game's own reload filled the gun in the hand (the headset off: ours is kept out of the way then).
#pragma once

namespace sh2vr {

struct OwedRack {
    enum What { NOTHING, NEW_PLAYER, GAME_RELOADED };
    static constexpr float SETTLE_S = 0.5f;   // a fresh pistol's rounds and pose may be set by the game a moment after the draw

    bool owed = false;
    const void* player = nullptr;   // whose pistol it is
    const void* pistol = nullptr;   // the game's pistol in the hand this tick (nullptr: put away, or another gun)
    float held_s = 0.0f;            // this pistol actor has been in the hand this long
    int rounds = -1;                // its rounds at the last tick; -1 = nothing to compare with

    void need() { owed = true; }
    void racked() { owed = false; }
    bool settled() const { return pistol != nullptr && held_s >= SETTLE_S; }
    // only the pistol in the hand waits for its slide, and only with the headset on: put away it must not hold back
    // another gun's trigger, and on the flat screen there is no hand to rack it with
    bool blocks(bool headset) const { return owed && pistol != nullptr && headset; }

    What tick(const void* player_now, const void* pistol_now, int rounds_now, bool mag_out, float delta) {
        const bool same = pistol_now != nullptr && pistol_now == pistol;
        held_s = same ? held_s + delta : 0.0f;
        pistol = pistol_now;
        const int before = settled() ? rounds : -1;
        rounds = pistol != nullptr && !mag_out ? rounds_now : -1;   // our own magazine out and in is no reload of the game's
        What what = NOTHING;
        if (player_now != player) { player = player_now; what = NEW_PLAYER; }
        else if (before >= 0 && rounds > before) what = GAME_RELOADED;
        if (what == NOTHING || !owed) return NOTHING;
        owed = false;
        return what;
    }
};

} // namespace sh2vr
