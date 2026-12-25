// loadedrounds.h -- when did the gun in the hand GAIN rounds? (2026-12-25, SH2-124; tests/loadedrounds_test.cpp runs this very code)
// The game keeps a list of the rounds in every stored gun (SHRangedCmbSubcomp.WeaponsAmmoCounts) and writes it only when a
// shot is fired. A reload by hand writes the gun alone: put away before the first shot, the gun came back with the old count
// and the ammo was spent [verified-live 2026-12-25, robot: the pistol 10 -> 0, the shotgun 5 -> 4]. So: a rise seen while the
// same gun is in the hand goes into the list too. A fall is never written: a shot does that itself, and a magazine that is out
// goes back in when the gun is put away.
#pragma once

namespace sh2vr {

struct LoadedRounds {
    static constexpr float SETTLE_S = 0.3f;   // the game puts a drawn gun's rounds in by itself: that rise is not a reload
    const void* gun = nullptr;
    int last = -1;
    float held_s = 0.0f;

    // once a frame: the game's own gun in the hand (nullptr = none, or one of ours) and its rounds; the count to write, or -1
    int tick(const void* now, int rounds, float delta) {
        if (now != gun) { gun = now; last = rounds; held_s = 0.0f; return -1; }
        const int was = last;
        last = rounds;
        held_s += delta;
        return now != nullptr && was >= 0 && rounds > was && held_s >= SETTLE_S ? rounds : -1;
    }
};

} // namespace sh2vr
