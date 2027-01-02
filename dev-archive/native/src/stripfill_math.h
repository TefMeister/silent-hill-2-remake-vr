// stripfill_math.h -- which columns and rows of a view-shaped grid a turn of the head uncovered since the last frame
// (stripfill.cpp, row SH2-082). Pure numbers, no engine: tests/stripfill_test.cpp holds it against an answer worked out
// from angles alone.
//
// The view, as the engine keeps it (row vectors): eye-to-world's first three rows are the eye's right, up and forward
// in the world; the projection gives clip x = x * p00 + z * p20, clip y = y * p11 + z * p21, clip w = z.
// A grid cell (x, y) of a W x H grid looks along ndc ((x + 0.5) / W * 2 - 1, 1 - (y + 0.5) / H * 2): column 0 is the
// left edge, row 0 the top. Only the turn is looked at, not the step the eye took: the far mist is what shows.
#pragma once

namespace sh2vr::stripfill_math {

struct View {
    double ax[3] = {}, ay[3] = {}, az[3] = {};   // the eye's right, up, forward in the world
    double p00 = 1.0, p11 = 1.0, p20 = 0.0, p21 = 0.0;
};

struct Strips {
    int left = 0, right = 0, top = 0, bottom = 0;   // how many columns / rows at each edge
    bool none() const { return left == 0 && right == 0 && top == 0 && bottom == 0; }
};

// where the direction of this frame's ndc point lay in last frame's view: false = behind the eye
inline bool in_last(const View& now, const View& last, double nx, double ny, double& lx, double& ly) {
    const double dx = (nx - now.p20) / now.p00, dy = (ny - now.p21) / now.p11;
    double w[3];
    for (int i = 0; i < 3; ++i) w[i] = dx * now.ax[i] + dy * now.ay[i] + now.az[i];
    const double x = w[0] * last.ax[0] + w[1] * last.ax[1] + w[2] * last.ax[2];
    const double y = w[0] * last.ay[0] + w[1] * last.ay[1] + w[2] * last.ay[2];
    const double z = w[0] * last.az[0] + w[1] * last.az[1] + w[2] * last.az[2];
    if (!(z > 1e-6)) return false;
    lx = last.p00 * x / z + last.p20; ly = last.p11 * y / z + last.p21;
    return true;
}

inline bool column_new(const View& now, const View& last, int x, int w, double ny) {
    double lx = 0.0, ly = 0.0;
    return !in_last(now, last, (x + 0.5) / w * 2.0 - 1.0, ny, lx, ly) || lx < -1.0 || lx > 1.0;
}
inline bool row_new(const View& now, const View& last, int y, int h, double nx) {
    double lx = 0.0, ly = 0.0;
    return !in_last(now, last, nx, 1.0 - (y + 0.5) / h * 2.0, lx, ly) || ly < -1.0 || ly > 1.0;
}

inline Strips count(const View& now, const View& last, int w, int h, double ny, double nx) {
    Strips s;
    while (s.left < w && column_new(now, last, s.left, w, ny)) ++s.left;
    if (s.left < w) while (s.right < w && column_new(now, last, w - 1 - s.right, w, ny)) ++s.right;
    while (s.top < h && row_new(now, last, s.top, h, nx)) ++s.top;
    if (s.top < h) while (s.bottom < h && row_new(now, last, h - 1 - s.bottom, h, nx)) ++s.bottom;
    return s;
}

// The run of new columns at each side and of new rows at top and bottom. What a turn uncovers is an L: a strip at one
// side, and (when the head also tilts) one along the top or bottom. But seen from last frame's view the far corners
// of this frame's view stick out a little as well: a level turn to the right makes the middle of the top and bottom
// rows "new" by a sliver, though their left part is not. So the columns are judged on the row FARTHEST from the row
// strip, and the rows on the column farthest from the column strip: there only the L itself is new.
inline Strips strips(const View& now, const View& last, int w, int h) {
    if (w < 4 || h < 4) return Strips{};
    const Strips mid = count(now, last, w, h, 0.0, 0.0);
    if (mid.left >= w || mid.top >= h) return mid;   // everything is new
    const double edge_y = 1.0 - 1.0 / h, edge_x = 1.0 - 1.0 / w;   // the middle of the last row / column, as ndc
    const double ny = mid.top > mid.bottom ? -edge_y : mid.bottom > mid.top ? edge_y : 0.0;
    const double nx = mid.right > mid.left ? -edge_x : mid.left > mid.right ? edge_x : 0.0;
    return count(now, last, w, h, ny, nx);
}

// each strip that is there widened by `pad` cells (the cell half in, half out, and the engine's own blend at the edge).
// false = a strip would take more than `max_share` of the grid: a cut or a jump, nothing is to be filled.
inline bool padded(Strips& s, int pad, int w, int h, double max_share) {
    if (s.left > 0) s.left += pad;
    if (s.right > 0) s.right += pad;
    if (s.top > 0) s.top += pad;
    if (s.bottom > 0) s.bottom += pad;
    const int max_w = static_cast<int>(w * max_share), max_h = static_cast<int>(h * max_share);
    return s.left <= max_w && s.right <= max_w && s.top <= max_h && s.bottom <= max_h && s.left + s.right < w - 1 && s.top + s.bottom < h - 1;
}

// the column (row) a strip is filled from: the first one further in
inline int left_from(const Strips& s) { return s.left; }
inline int right_from(const Strips& s, int w) { return w - 1 - s.right; }
inline int top_from(const Strips& s) { return s.top; }
inline int bottom_from(const Strips& s, int h) { return h - 1 - s.bottom; }

} // namespace sh2vr::stripfill_math
