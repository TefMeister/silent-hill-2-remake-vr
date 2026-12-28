// pictureseats.h -- which of a few seats holds our work pictures of a size, and which seat a NEW size may take.
// No engine, no game: tests/pictureseats_test.cpp. (wirepaint_gpu.cpp, rows SH2-065, 2026-12-28)
//
// The fault this cures: the wire painting had six seats for the whole run and never gave one back. The inventory's own
// small views and one change of the inner picture size filled them; from then on nothing was painted until the game was
// started again, without a word in the log. Tefa's run of 2026-12-28: size 58 -> 67 at 00:44:02, and of 2880 views in
// 20 s 0 were painted, to the end of the run.
// Now a new size takes the seat that has been idle longest, once it has been idle long enough that the graphics card
// can no longer be working with its pictures.
#pragma once

#include <cstdint>

namespace sh2vr::seats {

struct Seat {
    bool taken = false;
    bool stale = false;        // its pictures are of an old format: not found any more, given away once idle
    uint64_t w = 0; uint32_t h = 0; const void* with = nullptr;   // the size, and what else must be the same
    uint64_t used_ms = 0;
};

constexpr uint64_t IDLE_MS = 2000;   // the card is at most a few frames behind

inline int find(const Seat* s, int n, uint64_t w, uint32_t h, const void* with = nullptr) {
    for (int i = 0; i < n; ++i) if (s[i].taken && !s[i].stale && s[i].w == w && s[i].h == h && s[i].with == with) return i;
    return -1;
}

// an empty seat, else the one idle longest (its pictures must be let go first: `taken` is still set), else -1
inline int seat_for_new(const Seat* s, int n, uint64_t now_ms) {
    int best = -1;
    for (int i = 0; i < n; ++i) {
        if (!s[i].taken) return i;
        if (now_ms < s[i].used_ms + IDLE_MS) continue;
        if (best < 0 || s[i].used_ms < s[best].used_ms) best = i;
    }
    return best;
}

} // namespace sh2vr::seats
