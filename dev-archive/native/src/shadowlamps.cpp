// shadowlamps.cpp -- see shadowlamps.h.
#include "shadowlamps.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "common.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::shadowlamps {

namespace {
struct Lamp {
    API::UObject* comp = nullptr;
    bool game_casts = false;   // CastShadows as the game had it when first seen (before we touched it)
    bool ours_off = false;     // we switched its shadows off
    unsigned char mobility = 0;   // 0 static, 1 stationary, 2 movable
    double dist_m = 1.0e9;
};
std::vector<Lamp> g_lamps;
float g_check_in = 0.0f;
float g_scan_in = 0.0f;
int g_keep = -1;        // -1: no file (module asleep)
int g_said = 0;
std::string g_last_line;

int read_keep() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_shadowlamps.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return -1;
    int n = 0; const int got = fscanf_s(f, "%d", &n); fclose(f);
    if (got != 1 || n < 0) return 0;
    return n > 999 ? 999 : n;
}

bool casts(API::UObject* c) { return c->get_bool_property(L"CastShadows"); }

void set_casts(Lamp& l, bool on) {
    ue::call(l.comp, L"SetCastShadows", {on});
    l.ours_off = !on;
}

void restore_all() {
    int back = 0;
    for (Lamp& l : g_lamps) if (l.ours_off && ue::alive(l.comp)) { set_casts(l, true); ++back; }
    for (Lamp& l : g_lamps) l.ours_off = false;
    if (back > 0) LOGI("%s shadowlamps: %d lamp(s) given their shadows back", TAG, back);
}

// the flashlight's lights (an SHFlashlight owns them) and anything on James are torch.cpp's / the game's: left alone
bool is_ours_to_skip(API::UObject* comp, API::UObject* pawn) {
    static API::UClass* torch_cls = API::get()->find_uobject<API::UClass>(L"Class /Script/SHProto.SHFlashlight");
    API::UObject* owner = nullptr;
    if (!ue::call_ret(comp, L"GetOwner", {}, owner) || owner == nullptr) return false;
    if (owner == pawn) return true;
    return torch_cls != nullptr && owner->is_a(torch_cls);
}

// the full list of local lights (point, spot, rect): slow (walks every object), so only every SHADOWLAMPS_SCAN_S
void scan(API::UObject* pawn) {
    static API::UClass* cls = API::get()->find_uobject<API::UClass>(L"Class /Script/Engine.LocalLightComponent");
    if (cls == nullptr) return;
    LARGE_INTEGER t0, t1, fq; QueryPerformanceCounter(&t0); QueryPerformanceFrequency(&fq);
    std::vector<Lamp> next;
    int skipped = 0;
    for (API::UObject* c : cls->get_objects_matching(false)) {
        if (c == nullptr) continue;
        auto old = std::find_if(g_lamps.begin(), g_lamps.end(), [c](const Lamp& l) { return l.comp == c; });
        if (old != g_lamps.end()) { next.push_back(*old); continue; }   // known: keep what we knew (the game's own value)
        if (is_ours_to_skip(c, pawn)) { ++skipped; continue; }
        Lamp l; l.comp = c; l.game_casts = casts(c);
        auto* mob = ue::prop<unsigned char>(c, L"Mobility");
        l.mobility = mob != nullptr ? *mob : 0;
        next.push_back(l);
    }
    // lamps that vanished (a level unloaded) are simply dropped: their objects are gone
    g_lamps.swap(next);
    QueryPerformanceCounter(&t1);
    const double ms = 1000.0 * double(t1.QuadPart - t0.QuadPart) / double(fq.QuadPart);
    static size_t last_count = 0;
    const bool changed = g_lamps.size() != last_count; last_count = g_lamps.size();
    if (changed && g_said < 40) { ++g_said; LOGI("%s shadowlamps: scan: %zu local lights in memory (%d of the flashlight or James skipped), %.1f ms", TAG, g_lamps.size(), skipped, ms); }
}

void check(API::UObject* pawn) {
    ue::Vec3 me{};
    if (!ue::call_ret(pawn, L"K2_GetActorLocation", {}, me)) return;
    std::vector<Lamp*> cand;   // shadow casters the game made, that we may switch: stationary or movable
    int near_all = 0, near_cast = 0, near_mob[3] = {0, 0, 0}, near_cast_mob[3] = {0, 0, 0};
    int dead = 0;
    for (Lamp& l : g_lamps) {
        if (!ue::alive(l.comp)) { ++dead; l.comp = nullptr; continue; }
        ue::Vec3 p{};
        if (!ue::call_ret(l.comp, L"K2_GetComponentLocation", {}, p)) continue;
        const double dx = p.x - me.x, dy = p.y - me.y, dz = p.z - me.z;
        l.dist_m = std::sqrt(dx * dx + dy * dy + dz * dz) / 100.0;
        const int m = l.mobility <= 2 ? l.mobility : 2;
        if (l.dist_m <= settings::SHADOWLAMPS_COUNT_RADIUS_M) {
            ++near_all; ++near_mob[m];
            if (l.game_casts) { ++near_cast; ++near_cast_mob[m]; }
        }
        if (l.game_casts && l.mobility != 0) cand.push_back(&l);
    }
    if (dead > 0) g_lamps.erase(std::remove_if(g_lamps.begin(), g_lamps.end(), [](const Lamp& l) { return l.comp == nullptr; }), g_lamps.end());

    int kept = 0, off = 0, reoffed = 0, newly_off = 0, newly_on = 0;
    if (g_keep > 0) {
        std::sort(cand.begin(), cand.end(), [](const Lamp* a, const Lamp* b) { return a->dist_m < b->dist_m; });
        const double cutoff = cand.size() > size_t(g_keep) ? cand[g_keep - 1]->dist_m : 1.0e9;
        for (Lamp* l : cand) {
            // a lamp already lit stays lit a little past the cutoff, so two lamps at nearly the same distance do not
            // swap their shadows back and forth as James walks (each switch costs the lamp a new shadow picture)
            const double limit = l->ours_off ? cutoff : cutoff + settings::SHADOWLAMPS_SWAP_MARGIN_M;
            const bool want_on = l->dist_m <= limit;
            if (want_on) {
                ++kept;
                if (l->ours_off) { set_casts(*l, true); ++newly_on; }
            } else {
                ++off;
                if (!l->ours_off) { set_casts(*l, false); ++newly_off; }
                else if (casts(l->comp)) { set_casts(*l, false); ++reoffed; }   // the game switched it back on
            }
        }
    } else {
        restore_all();
    }
    char line[400];
    std::snprintf(line, sizeof line,
        "within %.0f m: %d lamps (static %d, stationary %d, movable %d), %d cast shadows (static %d, stationary %d, movable %d); keep %d: %d lit, %d put off",
        settings::SHADOWLAMPS_COUNT_RADIUS_M, near_all, near_mob[0], near_mob[1], near_mob[2], near_cast,
        near_cast_mob[0], near_cast_mob[1], near_cast_mob[2], g_keep, kept, off);
    if (line != g_last_line || newly_off + newly_on + reoffed > 0) {
        LOGI("%s shadowlamps: %s (this check: %d off, %d back on, %d the game had switched on again)", TAG, line, newly_off, newly_on, reoffed);
        g_last_line = line;
    }
}
} // namespace

void tick(float delta) {
    g_check_in -= delta;
    if (g_check_in > 0.0f) return;
    g_check_in = settings::SHADOWLAMPS_CHECK_S;
    const int keep = read_keep();
    if (keep < 0) {   // no file: asleep; anything we switched off goes back first
        if (g_keep >= 0) { restore_all(); g_lamps.clear(); g_last_line.clear(); LOGI("%s shadowlamps: switch file gone, module asleep", TAG); }
        g_keep = -1;
        return;
    }
    if (keep != g_keep) { LOGI("%s shadowlamps: keep shadows on the nearest %d lamp(s)%s", TAG, keep, keep == 0 ? " (0 = count only, the game's own shadows)" : ""); g_scan_in = 0.0f; }
    g_keep = keep;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return;
    g_scan_in -= settings::SHADOWLAMPS_CHECK_S;
    if (g_scan_in <= 0.0f) { g_scan_in = settings::SHADOWLAMPS_SCAN_S; scan(pawn); }
    check(pawn);
}

} // namespace sh2vr::shadowlamps
