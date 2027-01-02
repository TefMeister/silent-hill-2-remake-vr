// stripfill_internal.h -- what stripfill.cpp (game and render thread) and stripfill_gpu.cpp (RHI thread) share.
#pragma once

#include <atomic>
#include <cstdint>

#include "settings.h"
#include "stripfill.h"
#include "stripfill_math.h"

namespace sh2vr::stripfill {

enum Kind { FOG = 0, GRID0 = 1, GRID1 = 2, KINDS = 3 };   // the marker's height says which: 19 + 2 x kind

// one fill in flight: written by the render thread before its two copy passes are added, read by the RHI thread
struct Job {
    std::atomic<uint32_t> ready{0};
    uint32_t w = 0, h = 0, d = 0;        // the engine picture's size, as its description said
    int kind = 0;
    stripfill_math::Strips s;            // the strips to fill, pad included
};
extern Job g_jobs[settings::STRIPFILL_SLOTS];

// stripfill_gpu.cpp
struct GpuCounts { unsigned taken = 0, filled = 0, columns = 0, rows = 0, other_size = 0, no_seat = 0; };
GpuCounts gpu_counts();                  // since the last ask
bool gpu_failed(const char** why);

} // namespace sh2vr::stripfill
