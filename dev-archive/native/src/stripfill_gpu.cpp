// stripfill_gpu.cpp -- the RHI-thread half of stripfill (see stripfill.h): the source column and row taken into two
// small pictures of ours, the strips written from them. Copies only. [compile-verified 2027-01-02, NOT run]
#include <windows.h>

#include <d3d12.h>

#include <atomic>
#include <mutex>

#include "common.h"
#include "settings.h"
#include "stripfill_internal.h"

namespace sh2vr::stripfill {

Job g_jobs[settings::STRIPFILL_SLOTS];

namespace {
namespace math = stripfill_math;

std::mutex g_lock;                       // a frame's marker copies come one after the other; two lists may record at once
ID3D12Device* g_dev = nullptr;
std::atomic<const char*> g_why{nullptr};
std::atomic<bool> g_failed{false};
std::atomic<unsigned> g_taken{0}, g_filled{0}, g_columns{0}, g_rows{0}, g_other_size{0}, g_no_seat{0};

// Our pictures, one pair per size and format of engine picture: `col` is 2 wide (x 0 = the left strip's source column,
// x 1 = the right strip's), `row` is 2 high (y 0 = the top strip's source row, y 1 = the bottom's). Both rest in the
// state a copy may write. A pair is never freed while the card could still be reading it: only after it sat idle.
struct Seat { UINT64 w = 0; UINT h = 0; UINT d = 0; DXGI_FORMAT f = DXGI_FORMAT_UNKNOWN; ID3D12Resource* col = nullptr; ID3D12Resource* row = nullptr; ULONGLONG used = 0; };
Seat g_seats[settings::STRIPFILL_SEATS];
constexpr D3D12_RESOURCE_STATES REST = D3D12_RESOURCE_STATE_COPY_DEST;

bool fail(const char* why) { g_why.store(why); g_failed.store(true); return false; }

void transition(ID3D12GraphicsCommandList* l, ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
    D3D12_RESOURCE_BARRIER b{};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r; b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = from; b.Transition.StateAfter = to;
    l->ResourceBarrier(1, &b);
}

ID3D12Resource* make_3d(UINT64 w, UINT h, UINT d, DXGI_FORMAT f) {
    D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC t{};
    t.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE3D; t.Width = w; t.Height = h; t.DepthOrArraySize = static_cast<UINT16>(d);
    t.MipLevels = 1; t.Format = f; t.SampleDesc.Count = 1;
    ID3D12Resource* r = nullptr;
    if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, REST, nullptr, IID_PPV_ARGS(&r)))) return nullptr;
    return r;
}

Seat* seat_for(ID3D12GraphicsCommandList* l, const D3D12_RESOURCE_DESC& p, bool make) {
    const ULONGLONG now = GetTickCount64();
    Seat* empty = nullptr; Seat* idle = nullptr;   // a free seat, else the one idle longest (and long enough that the card is done with it)
    for (Seat& s : g_seats) {
        if (s.col == nullptr) { if (empty == nullptr) empty = &s; continue; }
        if (s.w == p.Width && s.h == p.Height && s.d == p.DepthOrArraySize && s.f == p.Format) { s.used = now; return &s; }
        if (now - s.used > settings::STRIPFILL_SEAT_IDLE_MS && (idle == nullptr || s.used < idle->used)) idle = &s;
    }
    if (empty != nullptr) idle = empty;
    if (!make) return nullptr;
    if (idle == nullptr) { g_no_seat.fetch_add(1, std::memory_order_relaxed); return nullptr; }
    if (g_dev == nullptr && FAILED(l->GetDevice(IID_PPV_ARGS(&g_dev)))) { fail("no device from the command list"); return nullptr; }
    if (idle->col != nullptr) { idle->col->Release(); idle->col = nullptr; }
    if (idle->row != nullptr) { idle->row->Release(); idle->row = nullptr; }
    ID3D12Resource* col = make_3d(2, p.Height, p.DepthOrArraySize, p.Format);
    ID3D12Resource* row = make_3d(p.Width, 2, p.DepthOrArraySize, p.Format);
    if (col == nullptr || row == nullptr) {
        if (col != nullptr) col->Release();
        if (row != nullptr) row->Release();
        fail("no picture of ours for a strip's source column and row");
        return nullptr;
    }
    idle->col = col; idle->row = row; idle->w = p.Width; idle->h = p.Height; idle->d = p.DepthOrArraySize; idle->f = p.Format; idle->used = now;
    LOGI("%s stripfill: our two small pictures for an engine picture of %llu x %u x %u, format %d (seat %d)", TAG, (unsigned long long)p.Width, p.Height, (unsigned)p.DepthOrArraySize, (int)p.Format, (int)(idle - g_seats));
    return idle;
}

int marker_kind(const D3D12_RESOURCE_DESC& d) {
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE3D || d.Width != settings::STRIPFILL_MARK_W || d.Height < settings::STRIPFILL_MARK_H0) return -1;
    const UINT k = d.Height - settings::STRIPFILL_MARK_H0;
    if (k % settings::STRIPFILL_MARK_H_STEP != 0 || k / settings::STRIPFILL_MARK_H_STEP >= KINDS) return -1;
    return static_cast<int>(k / settings::STRIPFILL_MARK_H_STEP);
}

D3D12_TEXTURE_COPY_LOCATION whole(ID3D12Resource* r) {
    D3D12_TEXTURE_COPY_LOCATION at{}; at.pResource = r; at.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; at.SubresourceIndex = 0;
    return at;
}

// the fill this copy belongs to, and that the picture in hand is the one it was made for
const Job* job_for(unsigned slot, int kind, const D3D12_RESOURCE_DESC& p) {
    if (slot >= static_cast<unsigned>(settings::STRIPFILL_SLOTS)) return nullptr;
    const Job& j = g_jobs[slot];
    if (j.ready.load(std::memory_order_acquire) == 0 || j.kind != kind) return nullptr;
    if (p.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE3D || p.Width != j.w || p.Height != j.h || p.DepthOrArraySize != j.d || p.SampleDesc.Count != 1) { g_other_size.fetch_add(1, std::memory_order_relaxed); return nullptr; }
    return &j;
}

// the engine's picture, readable by a copy right now: the source column of each side strip and the source row of the top / bottom strip
void take(ID3D12GraphicsCommandList* l, ID3D12Resource* pic, const Job& j, CopyFn real) {
    const D3D12_RESOURCE_DESC p = pic->GetDesc();
    Seat* s = seat_for(l, p, true);
    if (s == nullptr) return;
    const D3D12_TEXTURE_COPY_LOCATION from = whole(pic), col = whole(s->col), row = whole(s->row);
    const UINT w = j.w, h = j.h, d = j.d;
    if (j.s.left > 0) { const UINT x = static_cast<UINT>(math::left_from(j.s)); const D3D12_BOX b{x, 0, 0, x + 1, h, d}; real(l, &col, 0, 0, 0, &from, &b); }
    if (j.s.right > 0) { const UINT x = static_cast<UINT>(math::right_from(j.s, static_cast<int>(w))); const D3D12_BOX b{x, 0, 0, x + 1, h, d}; real(l, &col, 1, 0, 0, &from, &b); }
    if (j.s.top > 0) { const UINT y = static_cast<UINT>(math::top_from(j.s)); const D3D12_BOX b{0, y, 0, w, y + 1, d}; real(l, &row, 0, 0, 0, &from, &b); }
    if (j.s.bottom > 0) { const UINT y = static_cast<UINT>(math::bottom_from(j.s, static_cast<int>(h))); const D3D12_BOX b{0, y, 0, w, y + 1, d}; real(l, &row, 0, 1, 0, &from, &b); }
    g_taken.fetch_add(1, std::memory_order_relaxed);
}

// the engine's picture, writable by a copy right now: every column and row of the strips written from ours
void fill(ID3D12GraphicsCommandList* l, ID3D12Resource* pic, const Job& j, CopyFn real) {
    const D3D12_RESOURCE_DESC p = pic->GetDesc();
    Seat* s = seat_for(l, p, false);
    if (s == nullptr) return;   // nothing was taken for this size: nothing to write
    const D3D12_TEXTURE_COPY_LOCATION to = whole(pic), col = whole(s->col), row = whole(s->row);
    const UINT w = j.w, h = j.h, d = j.d;
    const bool cols = j.s.left > 0 || j.s.right > 0, rows = j.s.top > 0 || j.s.bottom > 0;
    const UINT left = static_cast<UINT>(j.s.left), right = static_cast<UINT>(j.s.right), top = static_cast<UINT>(j.s.top), bottom = static_cast<UINT>(j.s.bottom);
    if (cols) transition(l, s->col, REST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    if (cols && rows) {
        // the corners: the source row was taken before the side strips were filled, so its own strip columns still hold
        // the raw light. They get the source column's cell of that row, as the picture's own corner will.
        for (int side = 0; side < 2; ++side) {
            const UINT n = side == 0 ? left : right;
            for (int edge = 0; edge < 2; ++edge) {
                if ((edge == 0 ? top : bottom) == 0) continue;
                const UINT y = static_cast<UINT>(edge == 0 ? math::top_from(j.s) : math::bottom_from(j.s, static_cast<int>(h)));
                const D3D12_BOX b{static_cast<UINT>(side), y, 0, static_cast<UINT>(side) + 1, y + 1, d};
                for (UINT i = 0; i < n; ++i) real(l, &row, side == 0 ? i : w - 1 - i, static_cast<UINT>(edge), 0, &col, &b);
            }
        }
    }
    if (rows) transition(l, s->row, REST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    unsigned n_cols = 0, n_rows = 0;
    { const D3D12_BOX b{0, 0, 0, 1, h, d}; for (UINT i = 0; i < left; ++i, ++n_cols) real(l, &to, i, 0, 0, &col, &b); }
    { const D3D12_BOX b{1, 0, 0, 2, h, d}; for (UINT i = 0; i < right; ++i, ++n_cols) real(l, &to, w - 1 - i, 0, 0, &col, &b); }
    { const D3D12_BOX b{0, 0, 0, w, 1, d}; for (UINT i = 0; i < top; ++i, ++n_rows) real(l, &to, 0, i, 0, &row, &b); }
    { const D3D12_BOX b{0, 1, 0, w, 2, d}; for (UINT i = 0; i < bottom; ++i, ++n_rows) real(l, &to, 0, h - 1 - i, 0, &row, &b); }
    if (cols) transition(l, s->col, D3D12_RESOURCE_STATE_COPY_SOURCE, REST);
    if (rows) transition(l, s->row, D3D12_RESOURCE_STATE_COPY_SOURCE, REST);
    g_filled.fetch_add(1, std::memory_order_relaxed);
    g_columns.fetch_add(n_cols, std::memory_order_relaxed);
    g_rows.fetch_add(n_rows, std::memory_order_relaxed);
}
} // namespace

bool on_copy(ID3D12GraphicsCommandList* l, const D3D12_TEXTURE_COPY_LOCATION* dst, unsigned dst_x, const D3D12_TEXTURE_COPY_LOCATION* src, const D3D12_BOX* box, CopyFn real) {
    // our copies are all of one cell: anything else is not looked at further
    if (box == nullptr || box->right - box->left != 1 || box->bottom - box->top != 1 || dst == nullptr || src == nullptr || dst->pResource == nullptr || src->pResource == nullptr) return false;
    const D3D12_RESOURCE_DESC dd = dst->pResource->GetDesc();
    const int into = marker_kind(dd);
    int from = -1;
    if (into < 0) { from = marker_kind(src->pResource->GetDesc()); if (from < 0) return false; }
    // from here on the copy is ours: it is never made as it stands (the marker holds nothing)
    std::lock_guard<std::mutex> hold(g_lock);
    if (g_failed.load()) return true;
    if (into >= 0) {
        if (const Job* j = job_for(dst_x, into, src->pResource->GetDesc())) take(l, src->pResource, *j, real);
        return true;
    }
    if (const Job* j = job_for(box->left, from, dd)) fill(l, dst->pResource, *j, real);
    return true;
}

GpuCounts gpu_counts() {
    GpuCounts c;
    c.taken = g_taken.exchange(0); c.filled = g_filled.exchange(0); c.columns = g_columns.exchange(0); c.rows = g_rows.exchange(0);
    c.other_size = g_other_size.exchange(0); c.no_seat = g_no_seat.exchange(0);
    return c;
}

bool gpu_failed(const char** why) { if (why != nullptr) *why = g_why.load(); return g_failed.load(); }

} // namespace sh2vr::stripfill
