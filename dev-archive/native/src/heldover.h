// heldover.h -- THE GUN JUST PICKED UP NEVER LEAVES THE HAND (SH2-206, b227, 2026-12-31).
// Tefa on b225: "guns need to be just picked up and ready to fire straight away"; on b226: "sort of, see the video": the game's pickup
// vanished from the hand 0.8 s after he had it, the hand stayed empty for a second, then the real pistol came. The game hides a pickup
// the moment it is in the bag, and gives the gun only when its pick-up is over. So from the moment the pickup sits in the hand a copy of
// its model hangs on the VR hand in its place, until the real gun is there.
// This part is the rule alone, pure numbers: tests/heldover_test.cpp. The live part is heldover.cpp.
#pragma once


namespace sh2vr {

struct HeldOver {
    enum class Do { NOTHING, SWAP, GIVE_BACK, DROP };
    double moved_cm, hand_cm, steady_cm;   // it left its place by this much; it is this near a hand; it moved less than this against the hand since the last look
    float max_s;                           // the real gun does not come: the copy goes after this long
    bool on = false, owned = false, known = false;
    float t = 0.0f;
    double last[3] = {0, 0, 0}, near_cm = 1e9;

    void reset() { on = owned = known = false; t = 0.0f; near_cm = 1e9; }
    // a look while it lies there or is being taken. taking: the game's pick-up runs; at: the pickup's place seen from the nearest hand
    Do look(bool taking, double moved, double from_hand, const double (&at)[3]) {
        if (owned) return Do::NOTHING;
        if (!taking) { const bool back = on; reset(); return back ? Do::GIVE_BACK : Do::NOTHING; }   // broken off: it lies there again
        if (on) return Do::NOTHING;
        double d = 0;
        for (int i = 0; i < 3; ++i) d += (at[i] - last[i]) * (at[i] - last[i]);
        const bool steady = known && d <= steady_cm * steady_cm;
        for (int i = 0; i < 3; ++i) last[i] = at[i];
        known = true; near_cm = from_hand;
        if (moved < moved_cm || from_hand > hand_cm || !steady) return Do::NOTHING;
        on = true;
        return Do::SWAP;
    }
    // it is in the bag. SWAP: the copy was not there yet and the last look had it at a hand
    Do taken() {
        const bool late = !on && known && near_cm <= hand_cm;
        owned = on || late; on = owned; t = 0.0f;
        return late ? Do::SWAP : Do::NOTHING;
    }
    Do after(bool real_gun_in_hand, float dt) {
        if (!on || !owned) return Do::NOTHING;
        t += dt;
        if (!real_gun_in_hand && t < max_s) return Do::NOTHING;
        const float was = t;
        reset(); t = was;
        return Do::DROP;
    }
};

} // namespace sh2vr
