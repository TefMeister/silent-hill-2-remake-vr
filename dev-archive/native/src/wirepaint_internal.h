// wirepaint_internal.h -- what wirepaint.cpp (game and render thread) and wirepaint_gpu.cpp (RHI thread) share.
#pragma once

#include <atomic>
#include <cstdint>

#include "settings.h"
#include "wirepaint.h"

namespace sh2vr::wirepaint {

enum Kind { RAY = 0, DEPTH = 1, HIT = 2, RADIANCE = 3, KINDS = 4, FINAL = 4, MARKS = 5 };   // the marker's height says which: 19 + 2 x kind (FINAL: the picture the reflections function hands back, b154)

// one view's numbers: exactly the compute program's constant block (rows of 16 bytes)
struct ViewNumbers {
    float cam[3]; float factor;          // the eye, relative to the spans' anchor; full-size pixels per ray pixel
    float ax[3]; float p00;              // the view's right, up and forward in the world; the projection's four numbers
    float ay[3]; float p11;
    float az[3]; float p20;
    float view_size[2]; float p21; float pix;   // the view's full size; a ray pixel's half-width per cm of path
    float view_min[2]; uint32_t count; uint32_t test;   // the view's corner in the ray pictures' own pixels; spans; the test view
    float dark; float fog_cm; float znear; float hit_mode;   // znear > 0: the depth picture is the device's z
    float sharp; float sharp_cos; float second; float pad3;   // how far the ray is pulled to a level mirror's direction, and how near it must lie (a cosine); second = 1: the pass after the smoothing
};
static_assert(sizeof(ViewNumbers) == 128, "the constant block's layout");

struct Slot {
    ViewNumbers n{};
    int span_set = -1;                   // which span buffer this view was filled against
    uint32_t region_w = 0, region_h = 0; // the part of the pictures the pass covers
    // b154: the second pass (after the engine's smoothing) and the cost keys, as the switch file stood when the view was filled
    ViewNumbers n2{};                    // the second pass's numbers (a full-size pixel's footprint, mirror direction only)
    int32_t rect[4] = {};                // the view's rectangle in the full-size buffer
    uint32_t trace_w = 0, trace_h = 0;   // the trace pictures' own size (which of our picture sets holds this view's copies)
    uint32_t after = 0;                  // 1 = the second pass is asked for this view
    uint32_t first = 1;                  // 0 = the first pass paints nothing ("after 2": the second pass alone)
    uint32_t final_rel = 0;              // 1 = the handed-back picture is counted from 0,0 like the trace pictures
    std::atomic<uint32_t> ready{0};      // 1 once filled (the render thread), read by the RHI thread
};
extern Slot g_slots[settings::WIREPAINT_SLOTS];

// a span as the compute program reads it (64 bytes), relative to the set's anchor
struct GpuSpan { float p0[3]; float radius; float c[3]; float reach; float s[3]; float pad0; float centre[3]; float pad1; };
static_assert(sizeof(GpuSpan) == 64, "the span's layout");

// wirepaint_gpu.cpp
bool gpu_write_spans(int set, const GpuSpan* spans, int count);   // game thread: the set's buffer (made on first use) filled
bool gpu_failed(const char** why);
void gpu_probe(int ask);   // a new number = read a grid of pixels of the four copies back and write them to the log
void gpu_counts(unsigned& painted, unsigned& taken, unsigned& skipped_list, unsigned& skipped_other);   // since the last ask
unsigned gpu_after_count();   // views the second pass painted since the last ask

} // namespace sh2vr::wirepaint
