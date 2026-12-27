// gputimer.cpp -- see gputimer.h.
#include "gputimer.h"

#include <windows.h>
#include <d3d12.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

#include "common.h"
#include "gputimer_math.h"
#include "settings.h"
#include "uevr/API.hpp"

namespace sh2vr::gputimer {

namespace {
// function-table places (the same count as cmdcount.cpp): IUnknown 3, ID3D12Object 4, DeviceChild 1, then the list's own
constexpr int L_CLOSE = 9, L_RESET = 10, L_DRAW = 12, L_DRAW_INDEXED = 13, L_DISPATCH = 14, L_VIEWPORTS = 21, L_SET_PSO = 25, L_SET_TARGETS = 46, L_EXEC_INDIRECT = 59;
constexpr unsigned SLOTS = settings::GPUTIMER_MAX_MARKS;   // clock marks kept: a ring, some tens of frames deep
constexpr int RING = 4;
constexpr int Q_EXECUTE = 10;                              // ID3D12CommandQueue::ExecuteCommandLists

using L = ID3D12GraphicsCommandList;

// b200 as first run (2026-12-27 03:25) cut the marks at the present call and paired them inside that cut: 240 ms of "work"
// in an 11 ms frame. The game's helper threads write the NEXT frame's drawing lists while this frame is still being
// finished, so a cut at the present call mixes two frames (the compute steps, written by the presenting thread alone,
// came out right: 10 ms). Now a list's marks stay together as a CHAIN, and a chain is only read once its list has been
// HANDED TO THE CARD (the queue's ExecuteCommandLists) before a copy-out.
struct Mark { unsigned long long id; unsigned long long key; unsigned a, b, c; };
std::vector<Mark> g_marks(SLOTS);                          // slot = id % SLOTS
std::atomic<unsigned long long> g_next{1};
struct Frame {
    std::vector<std::vector<unsigned long long>> chains;   // the chains handed to the card before this frame's copy-out
    unsigned long long lo = 0, hi = 0;                     // the ids the copy-out covers (hi excluded)
    bool resolved = false;
    ID3D12CommandAllocator* alloc = nullptr;
    ID3D12Resource* readback = nullptr;
};
Frame g_frames[RING];
int g_cur_i = 0;
std::atomic<bool> g_on{false}, g_hooked{false}, g_failed{false};
ID3D12QueryHeap* g_heap = nullptr;
L* g_own = nullptr;
ID3D12CommandQueue* g_queue = nullptr;
double g_ms_per_tick = 0.0;
ULONGLONG g_last_look = 0, g_last_report = 0;
unsigned g_frames_summed = 0, g_dropped = 0;
SRWLOCK g_lock = SRWLOCK_INIT;                             // guards g_submitted
std::vector<std::vector<unsigned long long>> g_submitted;  // chains handed to the card since the last copy-out

// what each list is doing right now (a list is written by one thread at a time, handed over closed)
struct ListState { std::atomic<void*> list{nullptr}; unsigned long long open = 0, pso = 0, stage = 0; std::vector<unsigned long long> chain; };
ListState g_lists[2048];
ListState* state_of(void* l, bool make = true) {
    unsigned i = (unsigned)(((uintptr_t)l >> 4) * 2654435761u) & 2047;
    for (int n = 0; n < 2048; ++n, i = (i + 1) & 2047) {
        void* have = g_lists[i].list.load(std::memory_order_relaxed);
        if (have == l) return &g_lists[i];
        if (have == nullptr) {
            if (!make) return nullptr;
            void* none = nullptr; if (g_lists[i].list.compare_exchange_strong(none, l) || none == l) return &g_lists[i];
        }
    }
    return nullptr;
}

void mark(L* l, ListState* st, unsigned long long key, unsigned a = 0, unsigned b = 0, unsigned c = 0) {
    if (l == g_own) return;
    const unsigned long long id = g_next.fetch_add(1, std::memory_order_relaxed);
    const unsigned slot = (unsigned)(id % SLOTS);
    g_marks[slot] = {id, key, a, b, c};
    l->EndQuery(g_heap, D3D12_QUERY_TYPE_TIMESTAMP, slot);
    st->chain.push_back(id);
    st->open = key;
}
inline void segment(L* l, unsigned long long key, unsigned a = 0, unsigned b = 0, unsigned c = 0) {
    if (!g_on.load(std::memory_order_relaxed)) return;
    ListState* st = state_of(l);
    if (st != nullptr && st->open != key) mark(l, st, key, a, b, c);
}

void (STDMETHODCALLTYPE* r_exec)(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*) = nullptr;
void STDMETHODCALLTYPE h_exec(ID3D12CommandQueue* q, UINT n, ID3D12CommandList* const* lists) {
    if (lists != nullptr) for (UINT i = 0; i < n; ++i) {
        ListState* st = state_of(lists[i], false);
        if (st == nullptr || st->chain.empty()) continue;
        AcquireSRWLockExclusive(&g_lock);
        g_submitted.emplace_back(std::move(st->chain));
        ReleaseSRWLockExclusive(&g_lock);
        st->chain.clear();
    }
    r_exec(q, n, lists);
}
HRESULT (STDMETHODCALLTYPE* r_close)(L*) = nullptr;
HRESULT (STDMETHODCALLTYPE* r_reset)(L*, ID3D12CommandAllocator*, ID3D12PipelineState*) = nullptr;
void (STDMETHODCALLTYPE* r_draw)(L*, UINT, UINT, UINT, UINT) = nullptr;
void (STDMETHODCALLTYPE* r_drawi)(L*, UINT, UINT, UINT, INT, UINT) = nullptr;
void (STDMETHODCALLTYPE* r_dispatch)(L*, UINT, UINT, UINT) = nullptr;
void (STDMETHODCALLTYPE* r_pso)(L*, ID3D12PipelineState*) = nullptr;
void (STDMETHODCALLTYPE* r_indirect)(L*, ID3D12CommandSignature*, UINT, ID3D12Resource*, UINT64, ID3D12Resource*, UINT64) = nullptr;
void (STDMETHODCALLTYPE* r_viewports)(L*, UINT, const D3D12_VIEWPORT*) = nullptr;
void (STDMETHODCALLTYPE* r_targets)(L*, UINT, const D3D12_CPU_DESCRIPTOR_HANDLE*, BOOL, const D3D12_CPU_DESCRIPTOR_HANDLE*) = nullptr;

HRESULT STDMETHODCALLTYPE h_close(L* l) {
    if (ListState* st = state_of(l)) {
        if (st->open != 0 && g_on.load(std::memory_order_relaxed)) mark(l, st, KEY_END);   // the last segment's end
        st->open = 0;
    }
    return r_close(l);
}
HRESULT STDMETHODCALLTYPE h_reset(L* l, ID3D12CommandAllocator* a, ID3D12PipelineState* p) {
    if (ListState* st = state_of(l)) { st->open = 0; st->pso = (unsigned long long)(uintptr_t)p; st->stage = 0; st->chain.clear(); }
    return r_reset(l, a, p);
}
void STDMETHODCALLTYPE h_pso(L* l, ID3D12PipelineState* p) { if (ListState* st = state_of(l)) st->pso = (unsigned long long)(uintptr_t)p; r_pso(l, p); }
void STDMETHODCALLTYPE h_viewports(L* l, UINT n, const D3D12_VIEWPORT* v) {
    if (n > 0 && v != nullptr) if (ListState* st = state_of(l))
        st->stage = stage_key((unsigned)v->Width, (unsigned)v->Height, (unsigned)v->TopLeftX, (unsigned)(st->stage & 0x1F));
    r_viewports(l, n, v);
}
void STDMETHODCALLTYPE h_targets(L* l, UINT n, const D3D12_CPU_DESCRIPTOR_HANDLE* c, BOOL single, const D3D12_CPU_DESCRIPTOR_HANDLE* d) {
    if (ListState* st = state_of(l)) st->stage = (st->stage & ~0x1Full) | ((n & 0xF) | (d != nullptr ? 0x10 : 0));
    r_targets(l, n, c, single, d);
}
inline unsigned long long draw_key(L* l) { ListState* st = state_of(l); return key_of(KIND_DRAW, st != nullptr ? st->stage : 0); }
inline unsigned long long pso_key(L* l, unsigned kind) { ListState* st = state_of(l); return key_of(kind, st != nullptr ? st->pso : 0); }
void STDMETHODCALLTYPE h_draw(L* l, UINT a, UINT b, UINT c, UINT d) { segment(l, draw_key(l)); r_draw(l, a, b, c, d); }
void STDMETHODCALLTYPE h_drawi(L* l, UINT a, UINT b, UINT c, INT d, UINT e) { segment(l, draw_key(l)); r_drawi(l, a, b, c, d, e); }
void STDMETHODCALLTYPE h_dispatch(L* l, UINT a, UINT b, UINT c) { segment(l, pso_key(l, KIND_COMPUTE), a, b, c); r_dispatch(l, a, b, c); }
void STDMETHODCALLTYPE h_indirect(L* l, ID3D12CommandSignature* s, UINT n, ID3D12Resource* a, UINT64 ao, ID3D12Resource* c, UINT64 co) {
    segment(l, pso_key(l, KIND_INDIRECT)); r_indirect(l, s, n, a, ao, c, co);
}

template <typename F>
bool swap_in(void** table, int slot, F hook, F* real) {
    DWORD was = 0;
    if (!VirtualProtect(&table[slot], sizeof(void*), PAGE_READWRITE, &was)) return false;
    *real = (F)table[slot];
    table[slot] = (void*)hook;
    VirtualProtect(&table[slot], sizeof(void*), was, &was);
    return true;
}

std::wstring profile_file(const wchar_t* name) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name; }
bool wanted() { return GetFileAttributesW(profile_file(L"sh2vr_gputimer.txt").c_str()) != INVALID_FILE_ATTRIBUTES; }

void install() {
    const auto* r = API::get()->param()->renderer;
    if (r == nullptr || r->renderer_type != UEVR_RENDERER_D3D12 || r->device == nullptr || r->command_queue == nullptr) { g_failed.store(true); LOGW("%s gputimer: no DirectX 12 device or queue from the injector", TAG); return; }
    auto* dev = (ID3D12Device*)r->device;
    g_queue = (ID3D12CommandQueue*)r->command_queue;
    UINT64 freq = 0;
    if (FAILED(g_queue->GetTimestampFrequency(&freq)) || freq == 0) { g_failed.store(true); LOGW("%s gputimer: the queue gives no clock", TAG); return; }
    g_ms_per_tick = 1000.0 / (double)freq;
    D3D12_QUERY_HEAP_DESC qh{}; qh.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP; qh.Count = SLOTS;
    if (FAILED(dev->CreateQueryHeap(&qh, IID_PPV_ARGS(&g_heap)))) { g_failed.store(true); LOGW("%s gputimer: no store for the clock marks", TAG); return; }
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC rd{}; rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; rd.Width = (UINT64)SLOTS * 8; rd.Height = 1; rd.DepthOrArraySize = 1; rd.MipLevels = 1;
    rd.SampleDesc.Count = 1; rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    bool ok = true;
    for (Frame& f : g_frames) {
        ok = ok && SUCCEEDED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&f.alloc)));
        ok = ok && SUCCEEDED(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&f.readback)));
    }
    ok = ok && SUCCEEDED(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_frames[0].alloc, nullptr, IID_PPV_ARGS(&g_own)));
    if (!ok) { g_failed.store(true); LOGW("%s gputimer: its own list or buffers could not be made", TAG); return; }
    g_own->Close();
    void** lt = *(void***)g_own;
    void** qt = *(void***)g_queue;
    ok = swap_in(qt, Q_EXECUTE, &h_exec, &r_exec);
    ok = swap_in(lt, L_CLOSE, &h_close, &r_close) && ok;
    ok = swap_in(lt, L_RESET, &h_reset, &r_reset) && ok;
    ok = swap_in(lt, L_DRAW, &h_draw, &r_draw) && ok;
    ok = swap_in(lt, L_DRAW_INDEXED, &h_drawi, &r_drawi) && ok;
    ok = swap_in(lt, L_DISPATCH, &h_dispatch, &r_dispatch) && ok;
    ok = swap_in(lt, L_SET_PSO, &h_pso, &r_pso) && ok;
    ok = swap_in(lt, L_EXEC_INDIRECT, &h_indirect, &r_indirect) && ok;
    ok = swap_in(lt, L_VIEWPORTS, &h_viewports, &r_viewports) && ok;
    ok = swap_in(lt, L_SET_TARGETS, &h_targets, &r_targets) && ok;
    g_cur_i = 0;
    g_hooked.store(true);
    LOGI("%s gputimer: timing the card's work step by step%s; the clock ticks %.0f times a second (sh2vr_gputimer.txt is in the profile)", TAG,
         ok ? "" : " (some steps could not be stood in for)", (double)freq);
}

// ---- the presenting thread: one frame's marks become times ----
struct Sum { double ms = 0; unsigned segments = 0; unsigned a = 0, b = 0, c = 0; };
std::unordered_map<unsigned long long, Sum> g_sums;
std::vector<Segment> g_segments;

void read_frame(Frame& f) {
    if (!f.resolved) { f.chains.clear(); return; }
    f.resolved = false;
    void* p = nullptr; D3D12_RANGE rr{0, (SIZE_T)SLOTS * 8};
    if (f.readback == nullptr || FAILED(f.readback->Map(0, &rr, &p)) || p == nullptr) { f.chains.clear(); return; }
    const unsigned long long* t = (const unsigned long long*)p;
    const unsigned long long max_ticks = (unsigned long long)(settings::GPUTIMER_MAX_SEGMENT_MS / g_ms_per_tick);
    static std::vector<unsigned long long> keys, ticks;
    for (const auto& chain : f.chains) {
        keys.clear(); ticks.clear();
        bool whole = true;
        for (unsigned long long id : chain) {
            const Mark& m = g_marks[id % SLOTS];
            if (m.id != id || id < f.lo || id >= f.hi) { whole = false; break; }   // written over since, or outside this copy-out
            keys.push_back(m.key); ticks.push_back(t[id % SLOTS]);
        }
        if (!whole) { ++g_dropped; continue; }
        g_segments.clear();
        g_dropped += chain_segments(keys.data(), ticks.data(), (unsigned)keys.size(), max_ticks, g_segments);
        for (const Segment& s : g_segments) {
            Sum& x = g_sums[s.key];
            x.ms += (double)s.ticks * g_ms_per_tick; ++x.segments;
            const Mark& m = g_marks[chain[s.at] % SLOTS];
            if ((unsigned long long)m.a * m.b * m.c > (unsigned long long)x.a * x.b * x.c) { x.a = m.a; x.b = m.b; x.c = m.c; }
        }
    }
    D3D12_RANGE none{0, 0}; f.readback->Unmap(0, &none);
    f.chains.clear();
    ++g_frames_summed;
}

void report() {
    if (g_frames_summed == 0) return;
    struct Row { unsigned long long key; Sum s; };
    std::vector<Row> rows; rows.reserve(g_sums.size());
    double total = 0;
    for (const auto& kv : g_sums) { rows.push_back({kv.first, kv.second}); total += kv.second.ms; }
    std::sort(rows.begin(), rows.end(), [](const Row& x, const Row& y) { return x.s.ms > y.s.ms; });
    const double fr = (double)g_frames_summed;
    FILE* out = nullptr;
    if (_wfopen_s(&out, profile_file(L"sh2vr_gputimer.tsv").c_str(), L"w") == 0 && out != nullptr) {
        std::fprintf(out, "# frames %u\ttotal ms a frame %.3f\tkinds %zu\tsegments dropped %u\n", g_frames_summed, total / fr, rows.size(), g_dropped);
        std::fprintf(out, "kind\tkey\tms a frame\tsegments a frame\thint\n");
        for (const Row& r : rows) {
            char hint[96];
            hint_of(r.key, r.s.a, r.s.b, r.s.c, hint, sizeof hint);
            std::fprintf(out, "%c\t%016llx\t%.4f\t%.2f\t%s\n", kind_letter(r.key), r.key, r.s.ms / fr, r.s.segments / fr, hint);
        }
        fclose(out);
    }
    char line[900]; int at = 0;
    for (size_t i = 0; i < rows.size() && i < 8 && at < (int)sizeof line - 90; ++i) {
        char hint[96]; hint_of(rows[i].key, rows[i].s.a, rows[i].s.b, rows[i].s.c, hint, sizeof hint);
        at += std::snprintf(line + at, sizeof line - at, "%s%c %s %.2f", i ? " | " : "", kind_letter(rows[i].key), hint, rows[i].s.ms / fr);
    }
    LOGI("%s gputimer: the card's timed work %.2f ms a frame in %zu kinds of step over %u frames (%u odd segments left out); the biggest: %s; all of them in sh2vr_gputimer.tsv",
         TAG, total / fr, rows.size(), g_frames_summed, g_dropped, line);
    g_sums.clear(); g_frames_summed = 0; g_dropped = 0;
}
} // namespace

void on_present() {
    const ULONGLONG now = GetTickCount64();
    if (now - g_last_look >= 2000) {
        g_last_look = now;
        const bool want = wanted();
        if (want && !g_hooked.load() && !g_failed.load()) install();
        if (g_hooked.load() && want != g_on.load()) {
            g_on.store(want);
            LOGI("%s gputimer: %s", TAG, want ? "ON" : "off (the stand-ins stay, they mark nothing)");
            if (!want) { g_sums.clear(); g_frames_summed = 0; }
        }
    }
    if (!g_hooked.load() || !g_on.load()) return;

    // the chains handed to the card since the last copy-out: copied out by our own list, behind everything submitted so far
    const int next_i = (g_cur_i + 1) % RING;
    read_frame(g_frames[next_i]);          // the oldest frame: its copy-out was asked for RING - 1 presents ago
    Frame& f = g_frames[g_cur_i];
    g_cur_i = next_i;
    AcquireSRWLockExclusive(&g_lock);
    f.chains.swap(g_submitted);
    ReleaseSRWLockExclusive(&g_lock);
    unsigned long long lo = ~0ull, hi = 0;
    for (const auto& c : f.chains) for (unsigned long long id : c) { if (id < lo) lo = id; if (id + 1 > hi) hi = id + 1; }
    f.lo = lo; f.hi = hi;
    if (hi > lo && hi - lo < SLOTS && SUCCEEDED(f.alloc->Reset()) && SUCCEEDED(g_own->Reset(f.alloc, nullptr))) {
        const unsigned a0 = (unsigned)(lo % SLOTS), n = (unsigned)(hi - lo);
        const unsigned first = (std::min)(n, SLOTS - a0);   // the ring may wrap: one or two runs, each to its own place in the buffer
        g_own->ResolveQueryData(g_heap, D3D12_QUERY_TYPE_TIMESTAMP, a0, first, f.readback, (UINT64)a0 * 8);
        if (n > first) g_own->ResolveQueryData(g_heap, D3D12_QUERY_TYPE_TIMESTAMP, 0, n - first, f.readback, 0);
        g_own->Close();
        ID3D12CommandList* one = g_own;
        r_exec(g_queue, 1, &one);
        f.resolved = true;
    } else {
        if (hi > lo) g_dropped += (unsigned)f.chains.size();   // more marks between two presents than the ring holds
        f.chains.clear();
    }
    if (now - g_last_report >= (ULONGLONG)(settings::GPUTIMER_REPORT_S * 1000.0f)) { g_last_report = now; report(); }
}

} // namespace sh2vr::gputimer
