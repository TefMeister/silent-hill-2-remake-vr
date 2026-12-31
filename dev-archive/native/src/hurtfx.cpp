// hurtfx.cpp -- see hurtfx.h.
// Which step runs last (PROTOCOL 11): the game's health part writes the numbers in its own tick; the view callback comes after every tick of
// the picture and before the renderer takes the numbers over. What the game had written since our last 0 is read first, for the proof.
#include "hurtfx.h"

#include <windows.h>

#include <string>

#include "common.h"
#include "deathview.h"
#include "settings.h"
#include "settings_play.h"
#include "ue.h"

namespace sh2vr::hurtfx {

namespace {
constexpr const wchar_t* NUMBERS[] = {L"OveralIntensity", L"MaskIntensity", L"SecondMaskIntensity", L"RedCrossFactor", L"RedCrossIntensity", L"TintIntensity", L"Desaturation", L"RadialBlurForce", L"ShadowsMax", L"IntensityGlobal"};   // the game's own spelling
constexpr const char* PARENT = "PostprocessingDamage_Heavy";
ue::Held g_health, g_effect;
std::string g_others;   // what else the health part owns, for the log
bool g_keep = false, g_first = true;
float g_find = 0.0f, g_after = 0.0f, g_say = 0.0f, g_most = 0.0f, g_left = 0.0f;
int g_said = 0, g_pictures = 0;
bool g_due = false;   // once a picture, before its first view
constexpr int CHECK_EVERY = 100;

float value(API::UObject* m, const wchar_t* n) { float v = 0.0f; ue::call_ret(m, L"K2_GetScalarParameterValue", {ue::name(n)}, v); return v; }
} // namespace

void tick(float delta) {
    if (!settings::HURTFX_OFF) return;
    API::UObject* h = deathview::health_part();
    if (h == nullptr) return;
    if (g_health.get() != h) { g_health.set(h); g_effect.set(nullptr); g_find = 0.0f; g_after = 0.0f; g_first = true; g_keep = GetFileAttributesW((appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::HURTFX_KEEP_FILE).c_str()) != INVALID_FILE_ATTRIBUTES; }
    if (g_effect.get() == nullptr) {
        if ((g_find -= delta) > 0.0f) return;
        g_find = 1.0f;
        auto* cls = ue::find_class(L"Class /Script/Engine.MaterialInstanceDynamic");
        if (cls == nullptr) return;
        // by its parent's name: the health part can own a second picture effect (its blow handlers), which has none of these numbers
        std::string others;
        for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
            if (o->get_outer() != h || !ue::alive(o)) continue;
            auto** of = ue::prop<API::UObject*>(o, L"Parent");
            const std::string parent = of != nullptr && *of != nullptr ? ue::name_of(*of) : "?";
            if (parent.find(PARENT) != std::string::npos) g_effect.set(o); else others += (others.empty() ? "" : "; ") + parent;
        }
        if (others != g_others) { g_others = others; if (g_said++ < settings::HURTFX_LOG_MAX) LOGI("%s hurtfx: other picture effects of this James's health, left alone: %s", TAG, others.empty() ? "none" : others.c_str()); }
        if (g_effect.get() == nullptr) return;
        if (g_said++ < settings::HURTFX_LOG_MAX) LOGI("%s hurtfx: this James's hurt effect: %s%s", TAG, ue::name_of(g_effect.get()).c_str(), g_keep ? "; LEFT ON (sh2vr_hurtcolour_on.txt)" : "; held at what it is at full health");
    }
    const float* hp = ue::prop<float>(h, L"HealthValue");
    if (hp == nullptr) return;
    if (*hp < settings::HURTFX_FULL_HEALTH) g_after = settings::HURTFX_AFTER_S; else g_after -= delta;
    if (g_after <= 0.0f || g_keep) { g_first = true; return; }
    g_due = true;
    if ((g_say += delta) >= settings::HURTFX_SAY_S && g_pictures > 0) {
        if (g_said++ < settings::HURTFX_LOG_MAX) LOGI("%s hurtfx: health %.0f: held at 0 over %d picture(s); the most the game had put back by the next picture was %.3f, the most left when one was drawn %.3f", TAG, *hp, g_pictures, g_most, g_left);
        g_say = 0.0f; g_pictures = 0; g_most = g_left = 0.0f;
    }
}

void on_pre_view() {
    if (!g_due) return;
    g_due = false;
    if (!settings::HURTFX_OFF || g_keep || g_after <= 0.0f || g_health.get() == nullptr || g_health.get() != deathview::health_part()) return;
    API::UObject* m = g_effect.get();
    if (m == nullptr) return;
    const float was = value(m, NUMBERS[0]);
    if (g_first) {
        g_first = false;
        std::string s;
        char b[64];
        for (const wchar_t* n : NUMBERS) { std::snprintf(b, sizeof b, " %s %.3f", narrow(n).c_str(), value(m, n)); s += b; }
        if (g_said++ < settings::HURTFX_LOG_MAX) LOGI("%s hurtfx: he is hurt; the game's numbers were:%s", TAG, s.c_str());
    } else if (was > g_most) g_most = was;
    for (const wchar_t* n : NUMBERS) ue::call(m, L"SetScalarParameterValue", {ue::name(n), 0.0f});
    if (g_pictures++ % CHECK_EVERY == 0) if (const float left = value(m, NUMBERS[0]); left > g_left) g_left = left;
}

} // namespace sh2vr::hurtfx
