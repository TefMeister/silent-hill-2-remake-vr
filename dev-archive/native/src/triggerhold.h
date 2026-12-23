// triggerhold.h -- whose a held right trigger is, from the pull to the let-go, pure logic (2026-12-23, SH2-108;
// tests/triggerhold_test.cpp runs this very code; fire.cpp on_input uses it once a poll).
#pragma once

namespace sh2vr {

struct TriggerHold {
    enum Owner { GAMES, OURS, SPENT };
    Owner owner = GAMES;
    bool down = false;

    // one poll of the real trigger; true on the poll it goes down. Let go = nobody's, the next pull starts anew
    bool poll(bool trigger) {
        const bool fresh = trigger && !down;
        down = trigger;
        if (!trigger) owner = GAMES;
        return fresh;
    }
    void leave_to_game() { owner = GAMES; }
    void take() { owner = OURS; }      // this pull fires our gun
    // something is owed first (a lever, a rack, a magazine), or the pull was used up (the healing item): kept from the game
    // until it is let go, whatever happens meanwhile, and it fires nothing more. Until 2026-12-23 a blocked pull was given
    // up here, so a trigger still held when the lever was done went to the game (the gun lowered: it swaps to melee)
    void spend() { owner = SPENT; }

    bool kept_from_game() const { return owner != GAMES; }
    bool may_repeat() const { return owner == OURS; }   // an automatic gun goes on firing on this hold
};

} // namespace sh2vr
