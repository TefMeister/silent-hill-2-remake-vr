// wirepaint_internal.h -- what wirepaint.cpp (game and render thread) and wirepaint_gpu.cpp (RHI thread) share.
#pragma once

#include <atomic>
#include <cstdint>

#include "settings.h"
#include "wirepaint.h"

namespace sh2vr::wirepaint {

enum Kind { RAY = 0, DEPTH = 1, HIT = 2, RADIANCE = 3, KINDS = 4 };   // the marker's height says which: 19 + 2 x kind

// one view's numbers: exactly the compute program's constant block (rows of 16 bytes)
struct ViewNumbers {
    float cam[3]; float factor;          // the eye, relative to the spans' anchor; full-size pixels per ray pixel
    float ax[3]; float p00;              // the view's right, up and forward in the world; the projection's four numbers
    float ay[3]; float p11;
    float az[3]; float p20;
    float view_size[2]; float p21; float pix;   // the view's full size; a ray pixel's half-width per cm of path
    float view_min[2]; uint32_t count; uint32_t test;   // the view's corner in the ray pictures' own pixels; spans; the test view
    float dark; float fog_cm; float znear; float hit_mode;   // znear > 0: the depth picture is the device's z
    float sharp; float sharp_cos; float pad2; float pad3;   // how far the ray is pulled to a level mirror's direction, and how near it must lie (a cosine)
};
static_assert(sizeof(ViewNumbers) == 128, "the constant block's layout");

struct Slot {
    ViewNumbers n{};
    int span_set = -1;                   // which span buffer this view was filled against
    uint32_t region_w = 0, region_h = 0; // the part of the pictures the pass covers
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

} // namespace sh2vr::wirepaint
