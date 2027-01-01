// steadylight.cpp -- see steadylight.h.
#include "steadylight.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "common.h"
#include "lightshare.h"
#include "settings.h"
#include "steadylight_math.h"
#include "steadyroof.h"
#include "ue.h"

namespace sh2vr::steadylight {
namespace {

// where the brightness settings sit inside a volume, asked from the engine's own description of its types, once
struct Layout {
    bool looked = false, ok = false;
    int lo = 0, hi = 0, up = 0, down = 0, bias = 0, method = 0;   // byte offsets from the volume
    int f_lo = 0, f_hi = 0, f_method = 0;                         // the "this volume sets it" flags: their bytes
    uint8_t m_lo = 0, m_hi = 0, m_method = 0;                     // and their bits
    int sh_at = 0, f_sh = 0; uint8_t m_sh = 0;                    // b238: the same for the dark parts (shadow contrast)
    bool le = false; int le_at = 0, f_le = 0; uint8_t m_le = 0;   // b237: the local exposure's highlight contrast and its flag (not in every engine version)
};
Layout g_lay;

bool flag_of(API::UStruct* st, const wchar_t* name, int base, int* byte, uint8_t* mask) {
    auto* p = static_cast<API::FBoolProperty*>(st->find_property(name));
    if (p == nullptr) return false;
    *byte = base + p->get_offset() + (int)p->get_byte_offset();
    *mask = (uint8_t)p->get_byte_mask();
    return *mask != 0;
}
bool field_of(API::UStruct* st, const wchar_t* name, int base, int* at) {
    auto* p = st->find_property(name);
    if (p == nullptr) return false;
    *at = base + p->get_offset();
    return true;
}

API::UClass* volume_class() { return ue::find_class(L"Class /Script/Engine.PostProcessVolume"); }

bool layout() {
    if (g_lay.looked) return g_lay.ok;
    auto* cls = volume_class();
    auto* st = API::get()->find_uobject<API::UScriptStruct>(L"ScriptStruct /Script/Engine.PostProcessSettings");
    if (cls == nullptr || st == nullptr) return false;   // not loaded yet: ask again next time
    g_lay.looked = true;
    auto* settings = cls->find_property(L"Settings");
    if (settings == nullptr) { LOGW("%s steadylight: the volume has no Settings in this build: nothing done", TAG); return false; }
    const int base = settings->get_offset();
    g_lay.ok = field_of(st, L"AutoExposureMinBrightness", base, &g_lay.lo) && field_of(st, L"AutoExposureMaxBrightness", base, &g_lay.hi) &&
               field_of(st, L"AutoExposureSpeedUp", base, &g_lay.up) && field_of(st, L"AutoExposureSpeedDown", base, &g_lay.down) &&
               field_of(st, L"AutoExposureBias", base, &g_lay.bias) && field_of(st, L"AutoExposureMethod", base, &g_lay.method) &&
               flag_of(st, L"bOverride_AutoExposureMinBrightness", base, &g_lay.f_lo, &g_lay.m_lo) &&
               flag_of(st, L"bOverride_AutoExposureMaxBrightness", base, &g_lay.f_hi, &g_lay.m_hi) &&
               flag_of(st, L"bOverride_AutoExposureMethod", base, &g_lay.f_method, &g_lay.m_method);
    g_lay.le = g_lay.ok && field_of(st, L"LocalExposureHighlightContrastScale", base, &g_lay.le_at) &&
               flag_of(st, L"bOverride_LocalExposureHighlightContrastScale", base, &g_lay.f_le, &g_lay.m_le) &&
               field_of(st, L"LocalExposureShadowContrastScale", base, &g_lay.sh_at) &&
               flag_of(st, L"bOverride_LocalExposureShadowContrastScale", base, &g_lay.f_sh, &g_lay.m_sh);
    if (g_lay.ok) LOGI("%s steadylight: the bright parts' own setting (local exposure, highlight contrast) %s", TAG, g_lay.le ? "found" : "is NOT in this build's volume: the window stays as bright as it is");
    if (!g_lay.ok) LOGW("%s steadylight: a brightness setting is missing from this build's volume: nothing done", TAG);
    else LOGI("%s steadylight: the volume's brightness settings found (lowest at +0x%X, highest at +0x%X)", TAG, g_lay.lo, g_lay.hi);
    return g_lay.ok;
}

template <typename T> T& at(API::UObject* v, int off) { return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(v) + off); }
bool flag(API::UObject* v, int byte, uint8_t mask) { return (at<uint8_t>(v, byte) & mask) != 0; }

std::string short_name(API::UObject* o) {
    std::string n = ue::name_of(o);
    const auto sp = n.find(' ');
    return sp == std::string::npos ? n : n.substr(sp + 1);
}

// a volume we changed: its own two values (to put back), and what we wrote (to see the game writing over it)
struct Kept { ue::Held v; float lo = 0, hi = 0, ours = 0; bool le_in = false, le_flag = false; float le_own = 1.0f, le_ours = 1.0f; bool sh_in = false, sh_flag = false; float sh_own = 1.0f, sh_ours = 1.0f; };
std::vector<Kept> g_kept;

Kept* kept_of(API::UObject* v) {
    for (auto& k : g_kept) if (k.v.o == v && k.v.get() == v) return &k;
    return nullptr;
}

void put_back() {
    int n = 0;
    for (auto& k : g_kept) {
        API::UObject* v = k.v.get();
        if (v == nullptr) continue;
        // only where our value still stands: a value the game wrote since is its own
        if (at<float>(v, g_lay.lo) == k.ours && at<float>(v, g_lay.hi) == k.ours) { at<float>(v, g_lay.lo) = k.lo; at<float>(v, g_lay.hi) = k.hi; ++n; }
        if (g_lay.le && k.le_in && at<float>(v, g_lay.le_at) == k.le_ours) {
            at<float>(v, g_lay.le_at) = k.le_own;
            if (k.le_flag) at<uint8_t>(v, g_lay.f_le) |= g_lay.m_le; else at<uint8_t>(v, g_lay.f_le) &= (uint8_t)~g_lay.m_le;
        }
        if (g_lay.le && k.sh_in && at<float>(v, g_lay.sh_at) == k.sh_ours) {
            at<float>(v, g_lay.sh_at) = k.sh_own;
            if (k.sh_flag) at<uint8_t>(v, g_lay.f_sh) |= g_lay.m_sh; else at<uint8_t>(v, g_lay.f_sh) &= (uint8_t)~g_lay.m_sh;
        }
    }
    if (!g_kept.empty()) LOGI("%s steadylight: the game's own values put back in %d of %d volumes", TAG, n, (int)g_kept.size());
    g_kept.clear();
}

Wanted wanted() {
    const Defaults d{settings::STEADYLIGHT_MODE, settings::STEADYLIGHT_POINT, settings::STEADYLIGHT_OUTSIDE, settings::STEADYLIGHT_INSIDE};
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_steadylight.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return parse("", d, false);
    char buf[64] = {};
    const size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    return parse(buf, d, true);
}

float g_check_in = 0.0f;
Wanted g_now{};
std::string g_last_text = "?";
int g_last_held = -1;

// by place (mode 3): where the view is, and the point the hold stands at right now (-1: no place known yet, nothing held)
PlaceState g_place;
float g_point = -1.0f;
float g_roof_in = 0.0f;
bool g_steps = false;          // the volumes' numbers are exposure steps (asked at every look)
// the proof: the strongest held volume around the view, and whether the picture's exposure stands where it puts it
bool g_have_expect = false;
float g_expect_step = 0.0f, g_expect_bias = 0.0f;
float g_since_moved = 0.0f;
int g_proof = -1;              // -1 not said yet, 0 said "does not hold", 1 said "holds"

const char* place_word(Place p) { return p == Place::INSIDE ? "UNDER A ROOF" : p == Place::OUTSIDE ? "UNDER THE SKY" : "not known yet"; }

// the point every volume is held at right now; below nought = hold nothing
float point_now(const Wanted& w) { return w.mode == 2 ? w.point : w.mode == 3 ? g_point : -1.0f; }

// one kept volume written (again): its own values followed when the game wrote over ours. True when ours stands, read back
bool hold_one(Kept& k, API::UObject* v, float point) {
    const float lo = at<float>(v, g_lay.lo), hi = at<float>(v, g_lay.hi);
    if (lo != k.ours || hi != k.ours) { k.lo = lo; k.hi = hi; }   // the game wrote over ours (or the first time): its own values
    k.ours = held_point(k.lo, k.hi, point, g_steps);
    at<float>(v, g_lay.lo) = k.ours; at<float>(v, g_lay.hi) = k.ours;
    return at<float>(v, g_lay.lo) == k.ours && at<float>(v, g_lay.hi) == k.ours;
}

// b237: the bright parts (the street through a window) pulled down while under a roof; the volume's own back under the sky
void local_one(API::UObject* v, int where, int fbyte, uint8_t mask, bool& in, bool& own_flag, float& own, float& ours, float target, float fraction) {
    const float cur = at<float>(v, where);
    if (!in || cur != ours) { own = cur; own_flag = flag(v, fbyte, mask); in = true; }   // the first time, or the game wrote over ours
    if (fraction <= 0.0f) {
        ours = own; at<float>(v, where) = own;
        if (!own_flag) at<uint8_t>(v, fbyte) &= (uint8_t)~mask;
        return;
    }
    ours = window_scale(own_flag ? own : 1.0f, target, fraction);
    at<float>(v, where) = ours;
    at<uint8_t>(v, fbyte) |= mask;
}
// `fraction` 0 under the sky .. 1 under a roof; below nought = no place known, both the volume's own.
// b238 (Tefa on b236, with two pictures: "way too much difference"): under the sky the DARK parts are lifted the same way,
// so a room seen from the street is not a black hole.
void window_one(Kept& k, API::UObject* v, float fraction) {
    if (!g_lay.le) return;
    local_one(v, g_lay.le_at, g_lay.f_le, g_lay.m_le, k.le_in, k.le_flag, k.le_own, k.le_ours, settings::STEADYLIGHT_WINDOW, fraction);
    local_one(v, g_lay.sh_at, g_lay.f_sh, g_lay.m_sh, k.sh_in, k.sh_flag, k.sh_own, k.sh_ours, settings::STEADYLIGHT_DOORWAY, fraction < 0.0f ? 0.0f : 1.0f - fraction);
}
float fraction_now(const Wanted& w) { return w.mode == 3 && g_point >= 0.0f ? inside_fraction(g_point, w.point, w.inside) : -1.0f; }

// between two looks: the volumes we already hold follow the sliding point (no search through the world here)
void write_kept(float point, float fraction) {
    for (auto& k : g_kept) if (API::UObject* v = k.v.get()) { hold_one(k, v, point); window_one(k, v, fraction); }
}

bool camera_at(ue::Vec3& c) {
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cmp = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    return cmp != nullptr && ue::alive(*cmp) && ue::call_ret(*cmp, L"GetCameraLocation", {}, c);
}

void look(const Wanted& w) {
    if (!layout()) return;
    auto* cm = API::get()->get_console_manager();
    auto* ext = cm != nullptr ? cm->find_variable(L"r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange") : nullptr;
    g_steps = ext != nullptr && ext->get_int() != 0;
    const float point = point_now(w);
    std::erase_if(g_kept, [](const Kept& k) { return k.v.get() == nullptr; });   // volumes that left with their part of the world

    ue::Vec3 c{};
    const bool have_c = camera_at(c);

    std::string text;
    int held = 0, looked = 0, around = 0;
    bool expect = false;
    float best_pri = -1e30f;
    for (auto* v : API::UObjectHook::get_objects_by_class(volume_class(), false)) {
        if (looked >= settings::PLACELOG_MAX_VOLUMES) break;
        ++looked;
        const std::string name = short_name(v);
        const bool cutscene = name.find("/Cinematics/") != std::string::npos;
        const bool sets = flag(v, g_lay.f_lo, g_lay.m_lo) && flag(v, g_lay.f_hi, g_lay.m_hi);
        float lo = at<float>(v, g_lay.lo), hi = at<float>(v, g_lay.hi);

        if (point >= 0.0f && sets && !cutscene) {
            Kept* k = kept_of(v);
            if (k == nullptr && !already_still(lo, hi)) { g_kept.push_back({}); k = &g_kept.back(); k->v.set(v); k->lo = lo; k->hi = hi; k->ours = lo - 1.0f; }
            if (k != nullptr) {
                if (hold_one(*k, v, point)) ++held;   // read back
                window_one(*k, v, fraction_now(w));
                lo = k->lo; hi = k->hi;
            }
        }

        // the log: only the volumes whose box holds the camera (or that reach everywhere)
        bool here = v->get_bool_property(L"bUnbound");
        if (!here && have_c) {
            ue::Vec3 mid, half;
            if (ue::call(v, L"GetActorBounds", {false, ue::Arg(&mid), ue::Arg(&half), false}))
                here = std::fabs(c.x - mid.x) <= half.x && std::fabs(c.y - mid.y) <= half.y && std::fabs(c.z - mid.z) <= half.z;
        }
        if (!here) continue;
        ++around;
        const float* pri = ue::prop<float>(v, L"Priority");
        const float* wt = ue::prop<float>(v, L"BlendWeight");
        const float* rad = ue::prop<float>(v, L"BlendRadius");
        const Kept* kk = kept_of(v);
        if (kk != nullptr && v->get_bool_property(L"bEnabled") && (pri != nullptr ? *pri : 0.0f) > best_pri) {
            best_pri = pri != nullptr ? *pri : 0.0f;
            expect = true; g_expect_step = kk->ours; g_expect_bias = at<float>(v, g_lay.bias);
        }
        char line[512];
        std::snprintf(line, sizeof line, "\n    %s: priority %.1f weight %.2f blend radius %.0f%s%s; brightness %s lowest %.4g highest %.4g%s; method %s %d; speed up %.2f down %.2f; bias %.2f; bright parts x%.2f%s, dark parts x%.2f",
                      name.c_str(), pri != nullptr ? *pri : 0.0f, wt != nullptr ? *wt : 0.0f, rad != nullptr ? *rad : 0.0f,
                      v->get_bool_property(L"bEnabled") ? "" : " (switched off)", cutscene ? " (cutscene: left alone)" : "",
                      sets ? "SET," : "not set,", lo, hi, kk != nullptr ? " (HELD at one value by us)" : "",
                      flag(v, g_lay.f_method, g_lay.m_method) ? "set," : "not set,", (int)at<uint8_t>(v, g_lay.method),
                      at<float>(v, g_lay.up), at<float>(v, g_lay.down), at<float>(v, g_lay.bias),
                      g_lay.le ? std::round(at<float>(v, g_lay.le_at) * 20.0f) / 20.0f : 1.0f, g_lay.le && flag(v, g_lay.f_le, g_lay.m_le) ? " (set)" : "",
                      g_lay.le ? std::round(at<float>(v, g_lay.sh_at) * 20.0f) / 20.0f : 1.0f);
        text += line;
    }
    g_have_expect = expect;
    if (text != g_last_text || held != g_last_held) {
        g_last_text = text; g_last_held = held;
        LOGI("%s steadylight: mode %d, the view is %s, held point %.2f, the numbers are %s; %d volumes held at one brightness (read back), %d looked at, %d around the camera (method 0 histogram, 1 basic, 2 by hand):%s",
             TAG, w.mode, w.mode == 3 ? place_word(g_place.now) : "not asked", point, g_steps ? "exposure steps (EV100)" : "light levels", held, looked, around, text.empty() ? " none" : text.c_str());
    }
}

// mode 3, every frame: the roof asked a few times a second, the point sliding to the place's own
void by_place(const Wanted& w, float delta) {
    g_roof_in -= delta;
    if (g_roof_in <= 0.0f) {
        g_roof_in = settings::STEADYLIGHT_ROOF_EVERY_S;
        ue::Vec3 c{};
        int hits = 0, walls = 0;
        if (camera_at(c) && steadyroof::look(API::get()->get_local_pawn(0), c, hits, walls)) {
            const Place reading = read_place(hits, steadyroof::RAYS, walls, g_place.now, settings::STEADYLIGHT_ROOF_INSIDE_FROM, settings::STEADYLIGHT_ROOF_OUTSIDE_TO, settings::STEADYLIGHT_WALLS_FROM);
            if (place_step(g_place, reading, settings::STEADYLIGHT_ROOF_EVERY_S, settings::STEADYLIGHT_PLACE_HOLD_S))
                LOGI("%s steadylight: the view is now %s (%d of %d lines upwards met something, %d of %d level ones); the held point goes to %.2f", TAG, place_word(g_place.now), hits,
                     steadyroof::RAYS, walls, steadyroof::WALLS, g_place.now == Place::INSIDE ? w.inside : w.point);
        }
    }
    if (g_place.now == Place::UNKNOWN) return;
    const float want = g_place.now == Place::INSIDE ? w.inside : w.point;
    const float next = g_point < 0.0f ? want : slide(g_point, want, delta, settings::STEADYLIGHT_SLIDE_S);
    if (next == g_point) return;
    g_point = next;
    g_since_moved = 0.0f; g_proof = -1;
    if (g_lay.ok) write_kept(g_point, fraction_now(w));
}

// the proof of effect: once the point has stood a while, does the picture's exposure stand where the held value puts it?
void proof(const Wanted& w) {
    if (point_now(w) < 0.0f || !g_have_expect || !g_steps || g_since_moved < settings::STEADYLIGHT_PROOF_AFTER_S) return;
    float left = 0.0f, right = 0.0f;
    if (!lightshare::eye_floats(settings::PLACELOG_EXPOSURE_OFFSET, left, right) || left <= 0.0f) return;
    const float read = exposure_steps(left), wantd = wanted_exposure_steps(g_expect_step, g_expect_bias);
    const int ok = holds(read, g_expect_step, g_expect_bias, settings::STEADYLIGHT_HOLDS_WITHIN) ? 1 : 0;
    if (ok == g_proof) return;
    g_proof = ok;
    LOGI("%s steadylight: the picture's exposure reads %.2f steps (left %.5g, right %.5g); the strongest held volume around the view puts it at %.2f (step %.2f less its bias %.2f): %s",
         TAG, read, left, right, wantd, g_expect_step, g_expect_bias, ok ? "IT HOLDS" : "it does NOT hold (another volume blends in, something else sets the exposure, or the hold does not reach the picture)");
}

} // namespace

void tick(float delta) {
    g_since_moved += delta;
    g_check_in -= delta;
    const bool full = g_check_in <= 0.0f;
    if (full) {
        g_check_in = settings::STEADYLIGHT_EVERY_S;
        const Wanted w = wanted();
        if (w.mode != g_now.mode || w.point != g_now.point || w.inside != g_now.inside) {
            LOGI("%s steadylight: %s (sh2vr_steadylight.txt), point %.2f, under a roof %.2f", TAG,
                 w.mode == 0 ? "off" : w.mode == 1 ? "LOG ONLY" : w.mode == 2 ? "HOLD: every volume's brightness range set to one value" :
                 "BY PLACE: every volume's brightness held at one value under the sky and a darker one under a roof; nothing follows the look", w.point, w.inside);
            if (w.mode < 2 && g_now.mode >= 2 && g_lay.ok) put_back();
            g_now = w; g_last_text = "?"; g_last_held = -1; g_point = -1.0f; g_since_moved = 0.0f; g_proof = -1;
        }
    }
    if (g_now.mode == 3) by_place(g_now, delta);
    if (!full) return;
    if (g_now.mode >= 1) look(g_now);
    if (g_now.mode >= 2) proof(g_now);
}

} // namespace sh2vr::steadylight
