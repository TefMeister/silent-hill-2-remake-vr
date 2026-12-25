// hitchstat.h -- the sums of hitchlog.cpp, apart so a test can run them (tests/hitchstat_test.cpp). Pure: no game, no UEVR.
#pragma once

#include <array>
#include <cstddef>

namespace sh2vr::hitchstat {

enum What { PROGRAMS, MEMORY, HEAPS, PARTS, KINDS };   // graphics programs made; pictures and buffers made; blocks of card memory; parts of the world come or gone

struct Frame {
    float ms = 0.0f;                       // from the last shown frame to this one
    std::array<unsigned, KINDS> n{};       // how many of each in it
    std::array<float, KINDS> took{};       // the milliseconds inside those calls, all threads together (PARTS: none)
};

// A long frame's cause may lie in the frames before it (the game thread and the graphics thread run ahead of the picture), so a frame is
// judged with the BACK frames before it. The same is counted for the ordinary frames: a cause has to stand out against those.
struct Stat {
    static constexpr size_t BACK = 2;
    std::array<Frame, BACK + 1> last{};
    unsigned frames = 0, longs = 0;
    std::array<unsigned, KINDS> with_long{}, with_other{};   // frames that had any of it, themselves or in the BACK before
    float worst = 0.0f;

    Frame window() const {   // the last frame and the BACK before it, added up; ms = the last one's
        Frame w; w.ms = last[0].ms;
        for (const Frame& f : last) for (size_t k = 0; k < KINDS; ++k) { w.n[k] += f.n[k]; w.took[k] += f.took[k]; }
        return w;
    }
    // true = a long one. break_ms: longer is no hitch but a load or a pause: remembered, not counted
    bool add(const Frame& f, float long_ms, float break_ms) {
        for (size_t i = BACK; i > 0; --i) last[i] = last[i - 1];
        last[0] = f;
        if (f.ms > break_ms) return false;
        ++frames;
        const bool is_long = f.ms >= long_ms;
        if (is_long) { ++longs; if (f.ms > worst) worst = f.ms; }
        const Frame w = window();
        for (size_t k = 0; k < KINDS; ++k) if (w.n[k] > 0) ++(is_long ? with_long : with_other)[k];
        return is_long;
    }
    float share_long(size_t k) const { return longs > 0 ? 100.0f * with_long[k] / longs : 0.0f; }
    float share_other(size_t k) const { return frames > longs ? 100.0f * with_other[k] / (frames - longs) : 0.0f; }
    void clear() { const auto keep = last; *this = Stat{}; last = keep; }
};

} // namespace sh2vr::hitchstat
