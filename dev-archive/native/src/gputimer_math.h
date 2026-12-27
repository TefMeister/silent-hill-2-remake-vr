// gputimer_math.h -- the pure parts of gputimer.cpp (keys, and marks turned into segments), tested by
// tests/gputimer_test.cpp. No game, no Direct3D.
#pragma once

#include <cstdio>
#include <unordered_map>
#include <vector>

namespace sh2vr::gputimer {

constexpr unsigned KIND_DRAW = 1, KIND_COMPUTE = 2, KIND_INDIRECT = 3;
constexpr unsigned long long KEY_END = 0;   // a list's closing mark: ends a segment, starts none

inline unsigned long long key_of(unsigned kind, unsigned long long value) { return ((unsigned long long)kind << 62) | (value & 0x3FFFFFFFFFFFFFFFull); }
inline unsigned kind_of(unsigned long long key) { return (unsigned)(key >> 62); }
inline char kind_letter(unsigned long long key) { const char c[] = {'-', 'D', 'C', 'I'}; return c[kind_of(key)]; }

// a picture shape: width and height (14 bits each), left edge in 4-pixel steps (12 bits), then 5 bits: colour targets + 16 for depth
inline unsigned long long stage_key(unsigned w, unsigned h, unsigned left, unsigned targets) {
    return ((((unsigned long long)(w & 0x3FFF)) | ((unsigned long long)(h & 0x3FFF) << 14) | ((unsigned long long)((left >> 2) & 0xFFF) << 28)) << 5) | (targets & 0x1F);
}

inline void hint_of(unsigned long long key, unsigned a, unsigned b, unsigned c, char* out, size_t size) {
    const unsigned long long v = key & 0x3FFFFFFFFFFFFFFFull;
    switch (kind_of(key)) {
    case KIND_DRAW: {
        const unsigned t = (unsigned)(v & 0x1F); const unsigned long long s = v >> 5;
        std::snprintf(out, size, "draws into %ux%u at %u, %u colour%s", (unsigned)(s & 0x3FFF), (unsigned)((s >> 14) & 0x3FFF), (unsigned)((s >> 28) & 0xFFF) * 4, t & 0xF, (t & 0x10) ? " + depth" : "");
        break; }
    case KIND_COMPUTE: std::snprintf(out, size, "compute, largest job %ux%ux%u groups", a, b, c); break;
    case KIND_INDIRECT: std::snprintf(out, size, "indirect work"); break;
    default: std::snprintf(out, size, "end"); break;
    }
}

struct Segment { unsigned long long key; unsigned long long ticks; unsigned at; };   // `at`: the index of the mark that started it

// The marks of one frame, in the order they were handed out: lists[i] put a mark of keys[i] and the card reached it at t[i].
// A segment runs from a mark to the NEXT mark of the same list. Left out and counted: a clock that ran backwards, and a
// segment longer than max_ticks (a mark that belongs to another frame). Returns how many were left out.
inline unsigned segments_of(const void* const* lists, const unsigned long long* keys, const unsigned long long* t, unsigned n,
                            unsigned long long max_ticks, std::vector<Segment>& out) {
    static thread_local std::unordered_map<const void*, unsigned> last;
    last.clear();
    unsigned dropped = 0;
    for (unsigned i = 0; i < n; ++i) {
        auto it = last.find(lists[i]);
        if (it != last.end() && keys[it->second] != KEY_END) {
            const unsigned p = it->second;
            if (t[i] >= t[p] && t[i] - t[p] <= max_ticks) out.push_back({keys[p], t[i] - t[p], p});
            else ++dropped;
        }
        last[lists[i]] = i;
    }
    return dropped;
}

// One list's marks in the order it wrote them (a CHAIN): a segment runs from each mark to the next; the end mark starts
// none. Left out and counted: a clock that ran backwards, a segment longer than max_ticks. `at` = the mark's place in the chain.
inline unsigned chain_segments(const unsigned long long* keys, const unsigned long long* t, unsigned n, unsigned long long max_ticks, std::vector<Segment>& out) {
    unsigned dropped = 0;
    for (unsigned i = 0; i + 1 < n; ++i) {
        if (keys[i] == KEY_END) continue;
        if (t[i + 1] >= t[i] && t[i + 1] - t[i] <= max_ticks) out.push_back({keys[i], t[i + 1] - t[i], i});
        else ++dropped;
    }
    return dropped;
}

} // namespace sh2vr::gputimer
