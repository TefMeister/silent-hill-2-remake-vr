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

// 2026-12-29 (F-779): a gun picked up NEW has no entry in that list before its first shot, and nothing of the game's makes one on
// asking. What was loaded into it by hand is kept here, and given back when the same kind of gun comes into the hand again empty.
// Forgotten when the list has the gun after all, when the game kept the rounds itself, and at another James (a death, a load).
// Not covered: a save made between the loading and the first shot.
// A PLACED gun comes with rounds in it (Tefa 2026-12-29: "loaded with 7 bullets"): `comes_with` owes them to a gun nobody drew yet.
// It is said again for every new James who owns the gun, so a save before the first shot does not leave it empty.
struct OwedRounds {
    const void* kind = nullptr;   // the gun's class
    int owed = 0;
    const void* gun = nullptr;
    float held_s = 0.0f;
    bool looked = true;           // this draw was already judged

    // b229 (SH2-206): this gun's own rounds are on their way: it is not an empty gun, its slide stays home meanwhile
    bool filling(const void* now, const void* now_kind, int rounds) const { return now != nullptr && now == gun && !looked && owed > 0 && now_kind == kind && rounds == 0; }

    void forget() { kind = nullptr; owed = 0; }
    void owe(const void* k, int rounds) { kind = k; owed = rounds; looked = true; }   // it is in the hand now: judged at the next draw
    void comes_with(const void* k, int rounds) { if (owed <= 0) { kind = k; owed = rounds; looked = false; } }   // rounds loaded by hand rule over it
    // once a frame: the gun in the hand (nullptr = none), its class, its rounds, is it in the game's list; the count to give back, or -1
    int tick(const void* now, const void* now_kind, int rounds, bool listed, float delta) {
        if (now != gun) { gun = now; held_s = 0.0f; looked = false; return -1; }
        held_s += delta;
        if (now == nullptr || owed <= 0 || now_kind != kind) return -1;
        if (listed) { forget(); return -1; }
        if (looked || held_s < LoadedRounds::SETTLE_S) return -1;
        looked = true;
        const int back = owed;
        if (rounds != 0) { forget(); return -1; }
        return back;
    }
};

} // namespace sh2vr
