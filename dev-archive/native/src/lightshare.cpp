// lightshare.cpp -- see lightshare.h.
#include "lightshare.h"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "common.h"
#include "lightfresh.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::lightshare {

namespace {
using addr = uintptr_t;

// memory that is not ours: every read and write goes through these, and a fault is a "no", never a crash
bool peek(addr from, void* out, size_t n) {
    __try { std::memcpy(out, reinterpret_cast<const void*>(from), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template <typename T> bool rd(addr from, T& out) { return peek(from, &out, sizeof out); }

bool swap_slot(addr slot, addr value, addr& was) {
    __try { was = reinterpret_cast<addr>(InterlockedExchangePointer(reinterpret_cast<void* volatile*>(slot), reinterpret_cast<void*>(value))); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool count(addr object, int by) {   // the object's use count, at +8, the engine's own way (lock inc / lock xadd)
    __try {
        auto* c = reinterpret_cast<volatile LONG*>(object + settings::LIGHTSHARE_COUNT_OFFSET);
        if (by > 0) InterlockedIncrement(c); else InterlockedDecrement(c);
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

struct Image { addr base = 0; addr end = 0; };
Image image() {
    static Image im;
    if (im.base == 0) {
        const auto base = reinterpret_cast<addr>(GetModuleHandleW(nullptr));
        IMAGE_DOS_HEADER dos{}; IMAGE_NT_HEADERS64 nt{};
        if (base != 0 && rd(base, dos) && rd(base + dos.e_lfanew, nt)) { im.base = base; im.end = base + nt.OptionalHeader.SizeOfImage; }
    }
    return im;
}

int read_switch() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_lightshare.txt";
    FILE* f = nullptr; int m = settings::LIGHTSHARE_ON ? 1 : 0;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        int a = 0; if (fscanf_s(f, "%d", &a) == 1 && (a == 0 || a == 1)) m = a;
        fclose(f);
    }
    return m;
}

struct Eyes { addr left = 0; addr right = 0; };   // the two eyes' scene records

const char* g_refused = "";   // why the last look found no pair (logged when it changes)
void refuse(const char* why) { if (std::strcmp(g_refused, why) != 0) { g_refused = why; LOGI("%s lightshare: not sharing: %s", TAG, why); } }

// the local player's two per-eye scene records, or nothing. Every step is checked against what the program file says.
bool find_eyes(Eyes& out) {
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** player = ue::prop<API::UObject*>(pc, L"Player");
    if (player == nullptr || *player == nullptr) { refuse("no local player yet"); return false; }
    const addr lp = reinterpret_cast<addr>(*player);
    addr data = 0; int32_t num = 0, max = 0;
    if (!rd(lp + settings::LIGHTSHARE_VIEWSTATES_OFFSET, data) || !rd(lp + settings::LIGHTSHARE_VIEWSTATES_OFFSET + 8, num) || !rd(lp + settings::LIGHTSHARE_VIEWSTATES_OFFSET + 12, max))
    { refuse("the local player could not be read"); return false; }
    if (num != 2 || max < 2 || data == 0) { refuse("the local player does not hold two eye records (one view a frame, or not drawing in stereo yet)"); return false; }
    Eyes e;
    if (!rd(data + settings::LIGHTSHARE_REFERENCE_OFFSET, e.left) || !rd(data + settings::LIGHTSHARE_ELEMENT_SIZE + settings::LIGHTSHARE_REFERENCE_OFFSET, e.right))
    { refuse("the eye records' list could not be read"); return false; }
    if (e.left == 0 || e.right == 0 || e.left == e.right) { refuse("an eye record is missing"); return false; }
    const Image im = image();
    addr vl = 0, vr = 0;
    if (im.base == 0 || !rd(e.left, vl) || !rd(e.right, vr)) { refuse("an eye record could not be read"); return false; }
    if (vl != vr || vl != im.base + settings::LIGHTSHARE_VIEWSTATE_VTABLE_RVA)
    { refuse("the eye records are not the kind this was written for (another game version?)"); return false; }
    out = e;
    return true;
}

// one blocking-map object as the program file describes it: a function table inside the game's image, a small use
// count, an update counter that the per-view update keeps between 0 and 128
bool looks_like_a_map(addr m) {
    addr vt = 0; int32_t uses = 0, index = 0;
    const Image im = image();
    if (m == 0 || !rd(m, vt) || !rd(m + settings::LIGHTSHARE_COUNT_OFFSET, uses) || !rd(m + settings::LIGHTSHARE_UPDATE_INDEX_OFFSET, index)) return false;
    return vt > im.base && vt < im.end && uses >= 1 && uses <= settings::LIGHTSHARE_MAX_USES && index >= 0 && index <= 0x80;
}

enum class State { APART, SHARED };
State g_state = State::APART;
Eyes g_eyes;                 // SHARED: the records it was done on
addr g_shared = 0;           // SHARED: the left eye's map, now also the right eye's
addr g_own = 0;              // SHARED: the right eye's own map, kept alive by the count it already had
Eyes g_seen;                 // the pair seen at the last look
int g_same_looks = 0;        // looks in a row that found that same pair
float g_since_look = 0.0f;
int g_want = -1;
addr g_map_vt = 0;           // SHARED: the maps' function table, checked before the right eye's old map is given back
bool g_rebuild_due = false;  // the way back: the blocking map is to be rebuilt whole (the right eye's own heard no change while parted)
int g_rebuild_frames = 0;    // frames the full rebuild has still to stay on

// the right eye's old map, which no record points at any more: give back the one count we hold, the way the record's
// own destructor does (0x1437D4116..4136: lock xadd -1 on +8; the last user calls function 0 with 1 = delete). The
// engine deletes its records on the game thread too, after the render thread is done with them; nothing has reached
// this object since the share (only the right record's pointer led to it). Anything unexpected: left alone (a leak).
void release_orphan(addr m) {
    if (!settings::LIGHTSHARE_FREE_ORPHAN || m == 0) return;
    addr vt = 0; int32_t uses = 0;
    if (!rd(m, vt) || vt != g_map_vt || !rd(m + settings::LIGHTSHARE_COUNT_OFFSET, uses) || uses != 1)
    { LOGI("%s lightshare: the right eye's old map (0x%llX) is not as left; left alone", TAG, static_cast<unsigned long long>(m)); return; }
    __try {
        if (InterlockedDecrement(reinterpret_cast<volatile LONG*>(m + settings::LIGHTSHARE_COUNT_OFFSET)) == 0)
            reinterpret_cast<void(__fastcall*)(addr, int)>(*reinterpret_cast<addr*>(vt))(m, 1);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { LOGI("%s lightshare: giving back the right eye's old map faulted", TAG); return; }
    LOGI("%s lightshare: the right eye's old map (0x%llX) given back", TAG, static_cast<unsigned long long>(m));
}

// the old pair is the engine's now: its right record still holds the shared map with our extra count, which its own
// destructor gives back. Only the right eye's old map is ours to give back.
void forget() {
    release_orphan(g_own);
    g_state = State::APART; g_shared = 0; g_own = 0; g_same_looks = 0; g_map_vt = 0;
}

bool put_map(float v) {
    auto* cm = API::get()->get_console_manager();
    auto* c = cm != nullptr ? cm->find_variable(L"r.AOGlobalDistanceFieldForceFullUpdate") : nullptr;
    if (c == nullptr) return false;
    c->set(v);
    return true;
}

bool bounce_off() {   // the bounce light off: nothing reads the map (lightfresh waits the same way)
    auto* cm = API::get()->get_console_manager();
    auto* c = cm != nullptr ? cm->find_variable(L"r.Lumen.DiffuseIndirect.Allow") : nullptr;
    return c != nullptr && c->get_float() < 0.5f;
}

// every frame: the way back's full rebuild, on for LIGHTFRESH_MAP_FRAMES frames, whatever lightfresh's mode
void rebuild_tick() {
    if (g_rebuild_frames > 0) {
        if (--g_rebuild_frames == 0) { put_map(0.0f); LOGI("%s lightshare: the blocking map rebuilt whole after the way back", TAG); }
        return;
    }
    if (!g_rebuild_due || bounce_off()) return;
    g_rebuild_due = false;
    if (put_map(1.0f)) g_rebuild_frames = settings::LIGHTFRESH_MAP_FRAMES;
}

void share(const Eyes& e) {
    addr left_map = 0, right_map = 0;
    if (!rd(e.left + settings::LIGHTSHARE_MAP_OFFSET, left_map) || !rd(e.right + settings::LIGHTSHARE_MAP_OFFSET, right_map)) { refuse("the eyes' map pointers could not be read"); return; }
    if (left_map != 0 && left_map == right_map) { refuse("both eyes already hold one map (nothing to do)"); return; }
    addr vl = 0, vr = 0;
    if (!looks_like_a_map(left_map) || !looks_like_a_map(right_map) || !rd(left_map, vl) || !rd(right_map, vr) || vl != vr)
    { refuse("what the eye records point at does not look like two blocking maps (another game version?)"); return; }
    // the left map gets one more user first, then the right eye's pointer changes in one step. The right eye's own
    // map keeps the count it had (now ours), so it stays alive: nothing is freed while the render thread may hold it.
    if (!count(left_map, +1)) { refuse("the left eye's map could not be counted up"); return; }
    addr was = 0;
    if (!swap_slot(e.right + settings::LIGHTSHARE_MAP_OFFSET, left_map, was)) { count(left_map, -1); refuse("the right eye's pointer could not be written"); return; }
    g_state = State::SHARED; g_eyes = e; g_shared = left_map; g_own = was; g_map_vt = vl; g_refused = "";
    LOGI("%s lightshare: both eyes now read ONE blocking map (the left eye's, 0x%llX); the right eye's own (0x%llX) is kept for the way back",
         TAG, static_cast<unsigned long long>(left_map), static_cast<unsigned long long>(was));
    lightfresh::request(settings::LIGHTSHARE_REFRESH_AFTER_S, "the eyes began sharing one blocking map");   // the right eye's far-light store was traced against its old map
}

void part() {
    addr now = 0;
    if (rd(g_eyes.right + settings::LIGHTSHARE_MAP_OFFSET, now) && now == g_shared && g_own != 0) {
        addr was = 0;
        if (swap_slot(g_eyes.right + settings::LIGHTSHARE_MAP_OFFSET, g_own, was)) {
            count(g_shared, -1);
            g_rebuild_due = true;   // the right eye's own map heard no scene change while parted: rebuilt whole, in every lightfresh mode
            LOGI("%s lightshare: each eye reads its own blocking map again", TAG);
            lightfresh::request(settings::LIGHTSHARE_REFRESH_AFTER_S, "the eyes stopped sharing one blocking map");   // the right eye's own map sat unused meanwhile
        }
    } else {
        LOGI("%s lightshare: the shared state was no longer as left; nothing put back", TAG);
    }
    g_state = State::APART; g_shared = 0; g_own = 0;
}
} // namespace

bool shared() { return g_state == State::SHARED; }

// 2026-12-31 (SH2-160): one number out of each eye's scene record, for the place line's exposure. Read only.
bool eye_floats(unsigned offset, float& left, float& right) {
    Eyes e;
    return find_eyes(e) && rd(e.left + offset, left) && rd(e.right + offset, right);
}

void tick(float delta) {
    rebuild_tick();
    g_since_look += delta;
    if (g_since_look < settings::LIGHTSHARE_CHECK_S) return;
    g_since_look = 0.0f;

    const int want = read_switch();
    if (want != g_want) { g_want = want; LOGI("%s lightshare: the switch says %d (1 = both eyes share one blocking map, 0 = each its own)", TAG, want); }

    Eyes e;
    const bool have = find_eyes(e);

    if (g_state == State::SHARED) {
        // a look that found no pair (a load, the menu, no player for a moment) decides nothing: the records live on in
        // the player and stay shared. The old records are read only while the player's list shows them.
        if (!have) return;
        addr now = 0;
        const bool same = e.left == g_eyes.left && e.right == g_eyes.right && rd(g_eyes.right + settings::LIGHTSHARE_MAP_OFFSET, now) && now == g_shared;
        if (!same) {   // the list shows other records, or the right one holds another map: the old pair is the engine's now
            LOGI("%s lightshare: the eye records changed; starting over", TAG);
            forget();
        } else if (want == 0) part();
        return;
    }

    if (!have) { g_same_looks = 0; return; }
    if (e.left == g_seen.left && e.right == g_seen.right) ++g_same_looks; else { g_seen = e; g_same_looks = 1; }
    if (want == 1 && g_same_looks >= settings::LIGHTSHARE_STABLE_LOOKS) share(e);
}

} // namespace sh2vr::lightshare
