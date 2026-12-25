// hitchlog.cpp -- see hitchlog.h.
#include "hitchlog.h"

#include <windows.h>
#include <d3d12.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>

#include "common.h"
#include "devicetable.h"
#include "hitchstat.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::hitchlog {

namespace {
using namespace hitchstat;
std::atomic<unsigned> g_n[KINDS];
std::atomic<long long> g_ticks[KINDS];
std::atomic<unsigned> g_ever[KINDS];         // since the counting began: 0 programs after a whole level = the hook sees nothing
std::atomic<bool> g_on{false};
bool g_hooked = false, g_failed = false;     // the presenting thread only, from here on
long long g_freq = 0, g_last = 0, g_sum_at = 0;
ULONGLONG g_look_ms = 0;
float g_long_ms = settings::HITCHLOG_LONG_MS;
int g_lines = 0;
Stat g_stat;
std::atomic<float> g_x{0.0f}, g_y{0.0f}, g_z{0.0f}, g_speed{0.0f};   // James, from the game thread

long long now() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }
struct Timed {
    What w; long long t0;
    explicit Timed(What what) : w(what), t0(g_on.load(std::memory_order_relaxed) ? now() : 0) {}
    ~Timed() { if (t0 == 0) return; g_ticks[w].fetch_add(now() - t0, std::memory_order_relaxed); g_n[w].fetch_add(1, std::memory_order_relaxed); g_ever[w].fetch_add(1, std::memory_order_relaxed); }
    Timed(const Timed&) = delete;
    Timed& operator=(const Timed&) = delete;
};

using D = ID3D12Device;
HRESULT (STDMETHODCALLTYPE* r_gfx)(D*, const D3D12_GRAPHICS_PIPELINE_STATE_DESC*, REFIID, void**) = nullptr;
HRESULT (STDMETHODCALLTYPE* r_comp)(D*, const D3D12_COMPUTE_PIPELINE_STATE_DESC*, REFIID, void**) = nullptr;
HRESULT (STDMETHODCALLTYPE* r_stream)(ID3D12Device2*, const D3D12_PIPELINE_STATE_STREAM_DESC*, REFIID, void**) = nullptr;
HRESULT (STDMETHODCALLTYPE* r_committed)(D*, const D3D12_HEAP_PROPERTIES*, D3D12_HEAP_FLAGS, const D3D12_RESOURCE_DESC*, D3D12_RESOURCE_STATES, const D3D12_CLEAR_VALUE*, REFIID, void**) = nullptr;
HRESULT (STDMETHODCALLTYPE* r_placed)(D*, ID3D12Heap*, UINT64, const D3D12_RESOURCE_DESC*, D3D12_RESOURCE_STATES, const D3D12_CLEAR_VALUE*, REFIID, void**) = nullptr;
HRESULT (STDMETHODCALLTYPE* r_reserved)(D*, const D3D12_RESOURCE_DESC*, D3D12_RESOURCE_STATES, const D3D12_CLEAR_VALUE*, REFIID, void**) = nullptr;
HRESULT (STDMETHODCALLTYPE* r_heap)(D*, const D3D12_HEAP_DESC*, REFIID, void**) = nullptr;

HRESULT STDMETHODCALLTYPE h_gfx(D* d, const D3D12_GRAPHICS_PIPELINE_STATE_DESC* a, REFIID i, void** o) { Timed t(PROGRAMS); return r_gfx(d, a, i, o); }
HRESULT STDMETHODCALLTYPE h_comp(D* d, const D3D12_COMPUTE_PIPELINE_STATE_DESC* a, REFIID i, void** o) { Timed t(PROGRAMS); return r_comp(d, a, i, o); }
HRESULT STDMETHODCALLTYPE h_stream(ID3D12Device2* d, const D3D12_PIPELINE_STATE_STREAM_DESC* a, REFIID i, void** o) { Timed t(PROGRAMS); return r_stream(d, a, i, o); }
HRESULT STDMETHODCALLTYPE h_committed(D* d, const D3D12_HEAP_PROPERTIES* p, D3D12_HEAP_FLAGS f, const D3D12_RESOURCE_DESC* a, D3D12_RESOURCE_STATES s, const D3D12_CLEAR_VALUE* c, REFIID i, void** o) { Timed t(MEMORY); return r_committed(d, p, f, a, s, c, i, o); }
HRESULT STDMETHODCALLTYPE h_placed(D* d, ID3D12Heap* h, UINT64 at, const D3D12_RESOURCE_DESC* a, D3D12_RESOURCE_STATES s, const D3D12_CLEAR_VALUE* c, REFIID i, void** o) { Timed t(MEMORY); return r_placed(d, h, at, a, s, c, i, o); }
HRESULT STDMETHODCALLTYPE h_reserved(D* d, const D3D12_RESOURCE_DESC* a, D3D12_RESOURCE_STATES s, const D3D12_CLEAR_VALUE* c, REFIID i, void** o) { Timed t(MEMORY); return r_reserved(d, a, s, c, i, o); }
HRESULT STDMETHODCALLTYPE h_heap(D* d, const D3D12_HEAP_DESC* a, REFIID i, void** o) { Timed t(HEAPS); return r_heap(d, a, i, o); }

template <typename F>
bool swap_in(void** table, int slot, F hook, F* real) {
    DWORD was = 0;
    if (!VirtualProtect(&table[slot], sizeof(void*), PAGE_READWRITE, &was)) return false;
    *real = reinterpret_cast<F>(table[slot]);   // first: a call may come through the new entry at once
    InterlockedExchangePointer(&table[slot], reinterpret_cast<void*>(hook));
    VirtualProtect(&table[slot], sizeof(void*), was, &was);
    return true;
}

bool install() {
    const auto* r = API::get()->param()->renderer;
    if (r == nullptr || r->renderer_type != UEVR_RENDERER_D3D12 || r->device == nullptr) return false;
    auto* dev = static_cast<ID3D12Device*>(r->device);
    void** t = *reinterpret_cast<void***>(dev);
    bool ok = swap_in(t, devicetable::GRAPHICS_PROGRAM, &h_gfx, &r_gfx);
    ok = swap_in(t, devicetable::COMPUTE_PROGRAM, &h_comp, &r_comp) && ok;
    ok = swap_in(t, devicetable::COMMITTED, &h_committed, &r_committed) && ok;
    ok = swap_in(t, devicetable::HEAP, &h_heap, &r_heap) && ok;
    ok = swap_in(t, devicetable::PLACED, &h_placed, &r_placed) && ok;
    ok = swap_in(t, devicetable::RESERVED, &h_reserved, &r_reserved) && ok;
    ID3D12Device2* d2 = nullptr;
    if (SUCCEEDED(dev->QueryInterface(IID_PPV_ARGS(&d2))) && d2 != nullptr) {
        ok = swap_in(*reinterpret_cast<void***>(d2), devicetable::STREAM_PROGRAM, &h_stream, &r_stream) && ok;
        d2->Release();
    }
    return ok;
}

// the switch file: < 0 not there, else the long frame in ms
float wanted() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::HITCHLOG_FILE;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return -1.0f;
    float ms = 0.0f;
    const bool read = fscanf_s(f, "%f", &ms) == 1 && ms >= 5.0f && ms <= 500.0f;
    std::fclose(f);
    return read ? ms : settings::HITCHLOG_LONG_MS;
}

void look() {
    const float w = wanted();
    const bool on = w > 0.0f;
    if (on) g_long_ms = w;
    if (on == g_on.load()) return;
    if (on && !g_hooked) {
        LARGE_INTEGER f; QueryPerformanceFrequency(&f); g_freq = f.QuadPart;
        g_hooked = install();
        if (!g_hooked) { g_failed = true; LOGW("%s hitchlog: the graphics device could not be listened to: nothing is counted", TAG); return; }
    }
    for (int k = 0; k < KINDS; ++k) { g_n[k].store(0); g_ticks[k].store(0); g_ever[k].store(0); }
    g_stat = Stat{}; g_last = 0; g_sum_at = now();
    g_on.store(on);
    LOGI("%s hitchlog: %s", TAG, on ? "on: long frames are written down" : "off (the file is gone)");
    if (on) LOGI("%s hitchlog: a long frame is %.1f ms or more", TAG, g_long_ms);
}

void summary() {
    const Stat& s = g_stat;
    LOGI("%s hitchlog: %u frames, %u long (%.2f %%), the worst %.0f ms. Made in or just before them, long | ordinary frames: programs %.0f %% | %.1f %%, "
         "pictures and buffers %.0f %% | %.1f %%, blocks of card memory %.0f %% | %.1f %%, parts of the world %.0f %% | %.1f %%. Since it is on: %u programs, %u pictures and buffers, %u blocks",
         TAG, s.frames, s.longs, s.frames > 0 ? 100.0 * s.longs / s.frames : 0.0, s.worst, s.share_long(PROGRAMS), s.share_other(PROGRAMS), s.share_long(MEMORY), s.share_other(MEMORY),
         s.share_long(HEAPS), s.share_other(HEAPS), s.share_long(PARTS), s.share_other(PARTS), g_ever[PROGRAMS].load(), g_ever[MEMORY].load(), g_ever[HEAPS].load());
}
} // namespace

void on_present() {
    if (g_failed) return;
    const ULONGLONG ms = GetTickCount64();
    if (ms - g_look_ms >= 2000) { g_look_ms = ms; look(); }
    if (!g_on.load(std::memory_order_relaxed)) return;
    const long long t = now();
    if (g_last == 0) { g_last = t; return; }
    Frame f;
    f.ms = static_cast<float>(1000.0 * static_cast<double>(t - g_last) / static_cast<double>(g_freq));
    g_last = t;
    for (int k = 0; k < KINDS; ++k) { f.n[k] = g_n[k].exchange(0); f.took[k] = static_cast<float>(1000.0 * static_cast<double>(g_ticks[k].exchange(0)) / static_cast<double>(g_freq)); }
    if (g_stat.add(f, g_long_ms, settings::HITCHLOG_BREAK_MS) && g_lines < settings::HITCHLOG_LINES_MAX) {
        ++g_lines;
        const Frame w = g_stat.window();
        LOGI("%s hitchlog: long %.1f ms (before it %.1f, %.1f); in these three: %u program(s) %.1f ms, %u picture(s) or buffer(s) %.1f ms, %u block(s) %.1f ms, %u part(s) of the world; James at %.0f %.0f %.0f, %.0f cm/s",
             TAG, w.ms, g_stat.last[1].ms, g_stat.last[2].ms, w.n[PROGRAMS], w.took[PROGRAMS], w.n[MEMORY], w.took[MEMORY], w.n[HEAPS], w.took[HEAPS], w.n[PARTS], g_x.load(), g_y.load(), g_z.load(), g_speed.load());
    }
    if (static_cast<double>(t - g_sum_at) >= settings::HITCHLOG_SUMMARY_S * static_cast<double>(g_freq)) { g_sum_at = t; summary(); g_stat.clear(); }
}

void tick(float delta) {
    if (!g_on.load(std::memory_order_relaxed)) return;
    static int s_parts = -1;
    static bool s_have = false;
    const int parts = ue::levels_now();
    if (parts >= 0 && s_parts >= 0 && parts != s_parts) { const unsigned d = static_cast<unsigned>(std::abs(parts - s_parts)); g_n[PARTS].fetch_add(d); g_ever[PARTS].fetch_add(d); }
    s_parts = parts;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    ue::Vec3 p;
    if (pawn == nullptr || !ue::call_ret(pawn, L"K2_GetActorLocation", {}, p)) { s_have = false; g_speed.store(0.0f); return; }
    const double dx = p.x - g_x.load(), dy = p.y - g_y.load();
    if (s_have && delta > 0.0f) g_speed.store(static_cast<float>(std::sqrt(dx * dx + dy * dy) / delta));
    s_have = true;
    g_x.store(static_cast<float>(p.x)); g_y.store(static_cast<float>(p.y)); g_z.store(static_cast<float>(p.z));
}

} // namespace sh2vr::hitchlog
