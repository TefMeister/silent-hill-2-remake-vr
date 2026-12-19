// pausediff.cpp -- see pausediff.h. Which bytes of the right eye's view and of its view family are one steady value
// while the game is paused and another steady value while it is not.
#include "pausediff.h"

#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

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
    bool fresh_pause = false;                  // render thread only: forget the paused looks at the next paused look
    void make(size_t bytes) {
        n = bytes;
        for (int s = 0; s < 2; ++s) { value[s] = new uint8_t[n](); varies[s] = new uint8_t[n](); }
        scratch = new uint8_t[n]();
    }
};
Track g_view2[2], g_family2[2];   // [0] the left eye, [1] the right (b104: both, to see whether only one stands still)
#define g_view g_view2[1]
#define g_family g_family2[1]
bool g_made = false;
std::atomic<int> g_state{-1};      // -1 = do not sample (settling, or unknown); 0 not paused; 1 paused
std::atomic<bool> g_on{false};
std::atomic<bool> g_busy{false};   // the render thread is inside sample()
std::atomic<bool> g_new_pause{false};   // a new pause began: its looks start from nothing (b103), so "steady while paused" means within ONE pause

bool peek(uintptr_t from, void* out, size_t n) {
    __try { std::memcpy(out, reinterpret_cast<const void*>(from), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void feed(Track& t, uintptr_t at, int state) {
    if (at == 0 || !peek(at, t.scratch, t.n)) return;
    if (state == 1 && t.fresh_pause) { t.fresh_pause = false; t.samples[1] = 0; std::memset(t.varies[1], 0, t.n); }
    if (t.samples[state]++ == 0) { std::memcpy(t.value[state], t.scratch, t.n); return; }
    for (size_t i = 0; i < t.n; ++i) if (t.scratch[i] != t.value[state][i]) t.varies[state][i] = 1;
}

float g_settle = 0.0f, g_say_in = 0.0f;
int g_last = -1;
unsigned g_said_at[2] = {0, 0};

void say(const Track& t, const char* what) {
    std::vector<std::string> lines(1);
    int found = 0, total = 0;
    for (size_t i = 0; i < t.n; ++i) {
        if (t.varies[0][i] || t.varies[1][i] || t.value[0][i] == t.value[1][i]) continue;
        ++total;
        if (found >= settings::PAUSEDIFF_MAX_SAID) continue;
        if (found > 0 && found % settings::PAUSEDIFF_PER_LINE == 0) lines.emplace_back();
        char b[40];
        sprintf_s(b, "%s+0x%zX %02X>%02X", lines.back().empty() ? "" : ", ", i, t.value[0][i], t.value[1][i]);
        lines.back() += b; ++found;
    }
    LOGI("%s pausediff: %s, %u looks not paused and %u paused: %d byte(s) steady in each and different between (offset not-paused>paused), %d listed over %zu line(s)%s",
         TAG, what, t.samples[0], t.samples[1], total, found, found ? lines.size() : size_t{0}, found ? ":" : ": none");
    if (found) for (size_t k = 0; k < lines.size(); ++k) LOGI("%s pausediff: %s, different %zu/%zu: %s", TAG, what, k + 1, lines.size(), lines[k].c_str());
}

// b103: the bytes that MOVE in play and stand STILL through one whole pause (a stopped clock, a frame counter, a
// last-frame camera that is no longer brought up to date). The first report cannot see these: it wants a byte steady in both.
void say_frozen(const Track& t, const char* what) {
    std::vector<std::string> lines(1);
    int ranges = 0, listed = 0; size_t bytes = 0;
    for (size_t i = 0; i < t.n; ) {
        if (!(t.varies[0][i] && !t.varies[1][i])) { ++i; continue; }
        size_t j = i;
        while (j + 1 < t.n && t.varies[0][j + 1] && !t.varies[1][j + 1]) ++j;
        bytes += j - i + 1;
        if (ranges < settings::PAUSEDIFF_MAX_SAID) {
            if (listed > 0 && listed % settings::PAUSEDIFF_PER_LINE == 0) lines.emplace_back();
            char b[48];
            if (j == i) sprintf_s(b, "%s+0x%zX", lines.back().empty() ? "" : ", ", i);
            else sprintf_s(b, "%s+0x%zX..0x%zX", lines.back().empty() ? "" : ", ", i, j);
            lines.back() += b; ++listed;
        }
        ++ranges; i = j + 1;
    }
    LOGI("%s pausediff: %s, moving in play and still through this pause (%u looks): %zu byte(s) in %d run(s), %d listed over %zu line(s)%s",
         TAG, what, t.samples[1], bytes, ranges, listed, listed ? lines.size() : size_t{0}, listed ? ":" : ": none");
    if (listed) for (size_t k = 0; k < lines.size(); ++k) LOGI("%s pausediff: %s, still %zu/%zu: %s", TAG, what, k + 1, lines.size(), lines[k].c_str());
}

} // namespace

void sample(uintptr_t view, int eye) {
    if (!g_on.load(std::memory_order_relaxed)) return;
    const int state = g_state.load(std::memory_order_relaxed);
    if (state < 0 || view == 0) return;
    g_busy.store(true, std::memory_order_release);
    if (g_new_pause.exchange(false)) for (int e = 0; e < 2; ++e) { g_view2[e].fresh_pause = true; g_family2[e].fresh_pause = true; }
    uintptr_t family = 0;
    eye = eye ? 1 : 0;
    feed(g_view2[eye], view, state);
    if (peek(view, &family, sizeof family)) feed(g_family2[eye], family, state);   // FSceneView's first member is its family
    g_busy.store(false, std::memory_order_release);
}

void tick(float delta, bool probe_on) {
    if (!probe_on) { g_on.store(false); g_state.store(-1); return; }
    if (!g_made) { for (int e = 0; e < 2; ++e) { g_view2[e].make(VIEW_N); g_family2[e].make(FAMILY_N); } g_made = true; }
    g_on.store(true);
    API::UObject* pawn = API::get()->get_local_pawn(0);
    bool p = false;
    int now = -1;
    if (pawn != nullptr && ue::call_ret(ue::cdo(L"Class /Script/Engine.GameplayStatics"), L"IsGamePaused", {pawn}, p)) now = p ? 1 : 0;
    if (now != g_last) { g_last = now; g_settle = settings::PAUSEDIFF_SETTLE_S; g_state.store(-1); }
    else if (g_settle > 0.0f) { g_settle -= delta; if (g_settle <= 0.0f) { if (now == 1) g_new_pause.store(true); g_state.store(now); } }
    g_say_in -= delta;
    if (g_say_in > 0.0f) return;
    g_say_in = settings::PAUSEDIFF_SAY_S;
    if (g_busy.load(std::memory_order_acquire)) return;   // read the tables next time
    if (g_view.samples[0] < settings::PAUSEDIFF_MIN_LOOKS || g_view.samples[1] < settings::PAUSEDIFF_MIN_LOOKS) return;
    if (g_view.samples[0] == g_said_at[0] && g_view.samples[1] == g_said_at[1]) return;
    g_said_at[0] = g_view.samples[0]; g_said_at[1] = g_view.samples[1];
    say(g_view, "the right eye's view");
    say(g_family, "its view family");
    if (g_last == 1) { say_frozen(g_view, "the right eye's view"); say_frozen(g_family, "its view family"); }
    say(g_view2[0], "the LEFT eye's view");
    if (g_last == 1) say_frozen(g_view2[0], "the LEFT eye's view");
}

} // namespace sh2vr::pausediff
