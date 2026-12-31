// farshare_core.h -- the pure part of farshare.cpp (SH2-091): the list the far-light store's update is handed, with the right eye's
// stores swapped for the left eye's, and "was this store's grid placed in this frame already". No game, no UEVR:
// tests/farshare_test.cpp runs it.
#pragma once

#include <cstddef>
#include <cstdint>

namespace sh2vr::farshare_core {

// The update's third value (read at exe + 0x350E1E0 .. 0x350E1FB): a list with room for four entries inside itself; when it grew, its
// entries lie elsewhere and the address is at + 0x40; the count at + 0x48. An entry = two addresses: the STORE (inside an eye's
// record) and where this frame's lookup values for it go.
constexpr size_t LIST_ELSEWHERE = 0x40, LIST_COUNT = 0x48, ENTRY_SIZE = 16;
constexpr int LIST_MOST = 16;   // more than this is not a list we know: left alone

// the two stores inside an eye's record (exe + 0x35A0D65 / + 0x35A0E51 add these to the record's address)
constexpr size_t STORE_MAIN = 0x1348, STORE_SECOND = 0x13C8;

// Every entry whose store is one of the RIGHT record's becomes the same store of the LEFT record. `reach` 1 = the main store only,
// 2 = both. Returns how many entries were changed.
inline int swap_stores(void* list, uintptr_t left, uintptr_t right, int reach) {
    if (list == nullptr || left == 0 || right == 0 || left == right || reach <= 0) return 0;
    auto* base = static_cast<uint8_t*>(list);
    const int32_t n = *reinterpret_cast<const int32_t*>(base + LIST_COUNT);
    if (n <= 0 || n > LIST_MOST) return 0;
    uint8_t* elsewhere = *reinterpret_cast<uint8_t**>(base + LIST_ELSEWHERE);
    uint8_t* entries = elsewhere != nullptr ? elsewhere : base;
    int changed = 0;
    for (int32_t i = 0; i < n; ++i) {
        auto* store = reinterpret_cast<uintptr_t*>(entries + i * ENTRY_SIZE);
        if (*store == right + STORE_MAIN) { *store = left + STORE_MAIN; ++changed; }
        else if (reach >= 2 && *store == right + STORE_SECOND) { *store = left + STORE_SECOND; ++changed; }
    }
    return changed;
}

// A few stores and the frame each was last placed in. placed() says "already placed in this frame" and remembers the frame otherwise.
struct Placed {
    static constexpr int N = 8;
    uintptr_t store[N] = {};
    uint32_t frame[N] = {};
    int next = 0;
    bool placed(uintptr_t s, uint32_t f) {
        for (int i = 0; i < N; ++i) if (store[i] == s) { if (frame[i] == f) return true; frame[i] = f; return false; }
        store[next] = s; frame[next] = f; next = (next + 1) % N;
        return false;
    }
};

// the two records count frames by themselves; a store written by both needs the same count (read a moment apart: one frame of slack)
inline bool counts_agree(uint32_t left, uint32_t right) { const uint32_t d = left > right ? left - right : right - left; return d <= 1; }

} // namespace sh2vr::farshare_core
