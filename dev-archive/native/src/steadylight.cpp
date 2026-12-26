// steadylight.cpp -- see steadylight.h.
#include "steadylight.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "common.h"
#include "settings.h"
#include "steadylight_math.h"
#include "ue.h"

namespace sh2vr::steadylight {
namespace {

// where the brightness settings sit inside a volume, asked from the engine's own description of its types, once
struct Layout {
    bool looked = false, ok = false;
    int lo = 0, hi = 0, up = 0, down = 0, bias = 0, method = 0;   // byte offsets from the volume
    int f_lo = 0, f_hi = 0, f_method = 0;                         // the "this volume sets it" flags: their bytes
    uint8_t m_lo = 0, m_hi = 0, m_method = 0;                     // and their bits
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
struct Kept { ue::Held v; float lo = 0, hi = 0, ours = 0; };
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
    }
    if (!g_kept.empty()) LOGI("%s steadylight: the game's own values put back in %d of %d volumes", TAG, n, (int)g_kept.size());
    g_kept.clear();
}

Wanted wanted() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_steadylight.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return parse("", settings::STEADYLIGHT_MODE, settings::STEADYLIGHT_POINT);
    char buf[64] = {};
    const size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    return parse(buf, 0, settings::STEADYLIGHT_POINT);
}

float g_check_in = 0.0f;
Wanted g_now{};
std::string g_last_text = "?";
int g_last_held = -1;

void look(const Wanted& w) {
    if (!layout()) return;
    auto* cm = API::get()->get_console_manager();
    auto* ext = cm != nullptr ? cm->find_variable(L"r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange") : nullptr;
    const bool steps = ext != nullptr && ext->get_int() != 0;

    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cmp = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    ue::Vec3 c{};
    const bool have_c = cmp != nullptr && ue::alive(*cmp) && ue::call_ret(*cmp, L"GetCameraLocation", {}, c);

    std::string text;
    int held = 0, looked = 0, around = 0;
    for (auto* v : API::UObjectHook::get_objects_by_class(volume_class(), false)) {
        if (looked >= settings::PLACELOG_MAX_VOLUMES) break;
        ++looked;
        const std::string name = short_name(v);
        const bool cutscene = name.find("/Cinematics/") != std::string::npos;
        const bool sets = flag(v, g_lay.f_lo, g_lay.m_lo) && flag(v, g_lay.f_hi, g_lay.m_hi);
        float lo = at<float>(v, g_lay.lo), hi = at<float>(v, g_lay.hi);

        if (w.mode >= 2 && sets && !cutscene) {
            Kept* k = kept_of(v);
            if (k != nullptr && (lo != k->ours || hi != k->ours)) { k->lo = lo; k->hi = hi; }   // the game wrote over ours: its new own values
            if (k == nullptr && !already_still(lo, hi)) { g_kept.push_back({}); k = &g_kept.back(); k->v.set(v); k->lo = lo; k->hi = hi; }
            if (k != nullptr) {
                k->ours = held_point(k->lo, k->hi, w.point, steps);
                at<float>(v, g_lay.lo) = k->ours; at<float>(v, g_lay.hi) = k->ours;
                if (at<float>(v, g_lay.lo) == k->ours && at<float>(v, g_lay.hi) == k->ours) ++held;   // read back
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
        char line[512];
        std::snprintf(line, sizeof line, "\n    %s: priority %.1f weight %.2f blend radius %.0f%s%s; brightness %s lowest %.4g highest %.4g%s; method %s %d; speed up %.2f down %.2f; bias %.2f",
                      name.c_str(), pri != nullptr ? *pri : 0.0f, wt != nullptr ? *wt : 0.0f, rad != nullptr ? *rad : 0.0f,
                      v->get_bool_property(L"bEnabled") ? "" : " (switched off)", cutscene ? " (cutscene: left alone)" : "",
                      sets ? "SET," : "not set,", lo, hi, kept_of(v) != nullptr ? " (HELD at one value by us)" : "",
                      flag(v, g_lay.f_method, g_lay.m_method) ? "set," : "not set,", (int)at<uint8_t>(v, g_lay.method),
                      at<float>(v, g_lay.up), at<float>(v, g_lay.down), at<float>(v, g_lay.bias));
        text += line;
    }
    if (text != g_last_text || held != g_last_held) {
        g_last_text = text; g_last_held = held;
        LOGI("%s steadylight: mode %d, point %.2f, the numbers are %s; %d volumes held at one brightness (read back), %d looked at, %d around the camera (method 0 histogram, 1 basic, 2 by hand):%s",
             TAG, w.mode, w.point, steps ? "exposure steps (EV100)" : "light levels", held, looked, around, text.empty() ? " none" : text.c_str());
    }
}

} // namespace

void tick(float delta) {
    g_check_in -= delta;
    if (g_check_in > 0.0f) return;
    g_check_in = settings::STEADYLIGHT_EVERY_S;
    const Wanted w = wanted();
    if (w.mode != g_now.mode || w.point != g_now.point) {
        LOGI("%s steadylight: %s (sh2vr_steadylight.txt), point %.2f", TAG,
             w.mode == 0 ? "off" : w.mode == 1 ? "LOG ONLY" : "HOLD: every volume's brightness range set to one value", w.point);
        if (w.mode < 2 && g_now.mode >= 2 && g_lay.ok) put_back();
        g_now = w; g_last_text = "?"; g_last_held = -1;
    }
    if (w.mode >= 1) look(w);
}

} // namespace sh2vr::steadylight
