// eyesearch.h -- when to look (again) for the place of the eye's matrices in the engine's view: often at first, then four
// times a second, and NEVER given up. No engine, no game: tests/eyesearch_test.cpp. (wirepaint.cpp, rows SH2-065, F-759, 2026-12-28)
//
// The fault this cures: the search stopped for good after 200 misses, and the misses of a whole run were added up, also
// when the eye had been found in between. Every moment the camera is over 100 m from James costs a few. Tefa stood in the
// street with 0 of 2880 views painted, and a restart was the only way back.
#pragma once

#include <cstdint>

namespace sh2vr::eyesearch {

constexpr int EAGER = 200;           // this many misses in a row are tried at every call (about two seconds)
constexpr uint64_t SLOW_MS = 250;    // from then on, so often: a try reads a few KB, nothing beside a frame

struct Search {
    int missed = 0;                  // in a row: a find sets it back
    uint64_t last_ms = 0;
    bool due(uint64_t now_ms) const { return missed < EAGER || now_ms >= last_ms + SLOW_MS; }
    // true = worth a line in the log: the first miss, and the one after which the search goes slow
    bool miss(uint64_t now_ms) { last_ms = now_ms; if (missed < EAGER) { ++missed; return missed == 1 || missed == EAGER; } return false; }
    void found() { missed = 0; last_ms = 0; }
    bool slow() const { return missed >= EAGER; }
};

} // namespace sh2vr::eyesearch
