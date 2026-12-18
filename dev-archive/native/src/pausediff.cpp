// pausediff.cpp -- see pausediff.h. Which bytes of the right eye's view and of its view family are one steady value
// while the game is paused and another steady value while it is not.
#include "pausediff.h"

#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>

#include "common.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::pausediff {
namespace {

constexpr size_t VIEW_N = settings::PAUSEDIFF_VIEW_BYTES, FAMILY_N = settings::PAUSEDIFF_FAMILY_BYTES;

struct Track {                 // one block of memory, looked at in two states
    size_t n = 0;
    uint8_t* value[2] = {nullptr, nullptr};    // the first value seen in state 0 (not paused) / 1 (paused)
    uint8_t* varies[2] = {nullptr, nullptr};   // 1 = the byte changed inside that state: not a flag
    unsigned samples[2] = {0, 0};
    uint8_t* scratch = nullptr;
    void make(size_t bytes) {
        n = bytes;
        for (int s = 0; s < 2; ++s) { value[s] = new uint8_t[n](); varies[s] = new uint8_t[n](); }
        scratch = new uint8_t[n]();
    }
};
Track g_view, g_family;
bool g_made = false;
std::atomic<int> g_state{-1};      // -1 = do not sample (settling, or unknown); 0 not paused; 1 paused
std::atomic<bool> g_on{false};
std::atomic<bool> g_busy{false};   // the render thread is inside sample()

bool peek(uintptr_t from, void* out, size_t n) {
    __try { std::memcpy(out, reinterpret_cast<const void*>(from), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void feed(Track& t, uintptr_t at, int state) {
    if (at == 0 || !peek(at, t.scratch, t.n)) return;
    if (t.samples[state]++ == 0) { std::memcpy(t.value[state], t.scratch, t.n); return; }
    for (size_t i = 0; i < t.n; ++i) if (t.scratch[i] != t.value[state][i]) t.varies[state][i] = 1;
}

float g_settle = 0.0f, g_say_in = 0.0f;
int g_last = -1;
unsigned g_said_at[2] = {0, 0};

void say(const Track& t, const char* what) {
    std::string out;
    int found = 0;
    for (size_t i = 0; i < t.n && found < settings::PAUSEDIFF_MAX_SAID; ++i) {
        if (t.varies[0][i] || t.varies[1][i] || t.value[0][i] == t.value[1][i]) continue;
        char b[40];
        sprintf_s(b, "%s+0x%zX %02X>%02X", found ? ", " : "", i, t.value[0][i], t.value[1][i]);
        out += b; ++found;
    }
    LOGI("%s pausediff: %s, %u looks not paused and %u paused: %d byte(s) steady in each and different between (offset not-paused>paused): %s",
         TAG, what, t.samples[0], t.samples[1], found, found ? out.c_str() : "none");
}

} // namespace

void sample(uintptr_t view) {
    if (!g_on.load(std::memory_order_relaxed)) return;
    const int state = g_state.load(std::memory_order_relaxed);
    if (state < 0 || view == 0) return;
    g_busy.store(true, std::memory_order_release);
    uintptr_t family = 0;
    feed(g_view, view, state);
    if (peek(view, &family, sizeof family)) feed(g_family, family, state);   // FSceneView's first member is its family
    g_busy.store(false, std::memory_order_release);
}

void tick(float delta, bool probe_on) {
    if (!probe_on) { g_on.store(false); g_state.store(-1); return; }
    if (!g_made) { g_view.make(VIEW_N); g_family.make(FAMILY_N); g_made = true; }
    g_on.store(true);
    API::UObject* pawn = API::get()->get_local_pawn(0);
    bool p = false;
    int now = -1;
    if (pawn != nullptr && ue::call_ret(ue::cdo(L"Class /Script/Engine.GameplayStatics"), L"IsGamePaused", {pawn}, p)) now = p ? 1 : 0;
    if (now != g_last) { g_last = now; g_settle = settings::PAUSEDIFF_SETTLE_S; g_state.store(-1); }
    else if (g_settle > 0.0f) { g_settle -= delta; if (g_settle <= 0.0f) g_state.store(now); }
    g_say_in -= delta;
    if (g_say_in > 0.0f) return;
    g_say_in = settings::PAUSEDIFF_SAY_S;
    if (g_busy.load(std::memory_order_acquire)) return;   // read the tables next time
    if (g_view.samples[0] < settings::PAUSEDIFF_MIN_LOOKS || g_view.samples[1] < settings::PAUSEDIFF_MIN_LOOKS) return;
    if (g_view.samples[0] == g_said_at[0] && g_view.samples[1] == g_said_at[1]) return;
    g_said_at[0] = g_view.samples[0]; g_said_at[1] = g_view.samples[1];
    say(g_view, "the right eye's view");
    say(g_family, "its view family");
}

} // namespace sh2vr::pausediff
