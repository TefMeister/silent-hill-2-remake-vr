// reflprobe_math.h -- the pure numbers of reflprobe.cpp (no Windows, no game), so tests/reflprobe_test.cpp can run them.
#pragma once

#include <cmath>

namespace sh2vr::reflprobe_math {

struct Rect { int min_x = 0, min_y = 0, max_x = 0, max_y = 0; };
inline bool same(const Rect& a, const Rect& b) { return a.min_x == b.min_x && a.min_y == b.min_y && a.max_x == b.max_x && a.max_y == b.max_y; }
inline int width(const Rect& r) { return r.max_x - r.min_x; }
inline int height(const Rect& r) { return r.max_y - r.min_y; }

// Unreal's FSceneView::GetScreenPositionScaleBias(BufferSize, ViewRect) on D3D (projection sign +1): the four numbers
// that turn a screen position (-1..1) into a place (0..1) in a buffer of that size. Order as the engine stores them:
// x scale, y scale, y bias, x bias.
struct ScaleBias { float v[4] = {0, 0, 0, 0}; };
inline ScaleBias scale_bias(int buffer_x, int buffer_y, const Rect& r) {
    ScaleBias s;
    if (buffer_x <= 0 || buffer_y <= 0) return s;
    const float inv_x = 1.0f / static_cast<float>(buffer_x), inv_y = 1.0f / static_cast<float>(buffer_y);
    s.v[0] = static_cast<float>(width(r)) * inv_x / 2.0f;
    s.v[1] = static_cast<float>(height(r)) * inv_y / -2.0f;
    s.v[2] = (static_cast<float>(height(r)) / 2.0f + static_cast<float>(r.min_y)) * inv_y;
    s.v[3] = (static_cast<float>(width(r)) / 2.0f + static_cast<float>(r.min_x)) * inv_x;
    return s;
}
inline bool close_to(const ScaleBias& a, const ScaleBias& b, float tolerance) {
    for (int i = 0; i < 4; ++i) if (std::fabs(a.v[i] - b.v[i]) > tolerance) return false;
    return true;
}

// With a still camera a pixel finds its own place in the history. The blend step accepts the history only where
// that place lies inside the STORED rectangle's bounds (HistoryUVMinMax). So the share of this frame's columns that
// lie inside the stored rectangle is the share of the eye that gets history at all; the rest takes the no-history
// path. 100 = all of it, 0 = none. (Rows the same way.)
inline int percent_inside(int now_min, int now_max, int stored_min, int stored_max) {
    const int span = now_max - now_min;
    if (span <= 0) return 0;
    const int lo = now_min > stored_min ? now_min : stored_min;
    const int hi = now_max < stored_max ? now_max : stored_max;
    const int in = hi > lo ? hi - lo : 0;
    return static_cast<int>((static_cast<long long>(in) * 100 + span / 2) / span);
}

} // namespace sh2vr::reflprobe_math
