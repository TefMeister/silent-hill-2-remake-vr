// torch.cpp -- see torch.h.
#include "torch.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "common.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::torch {

namespace {
API::UObject* g_light = nullptr;
float g_since = 1.0f;
bool g_off = false;
double g_eye[2][3] = {};
unsigned g_eye_frame[2] = {0, 0};
unsigned g_frame = 0;
int g_said = 0;
// b052: the brightness and the shadows (Tefa, 2026-12-03, in the headset)
API::UObject* g_lights[2] = {nullptr, nullptr};   // LightMain, VeryCloseSpotlight
float g_game[2] = {-1.0f, -1.0f};                 // the brightness the game last wrote
float g_ours[2] = {-1.0f, -1.0f};                 // what we put in its place
float g_share = settings::TORCH_SHARE;
bool g_no_shadows = settings::TORCH_SHADOWS_OFF;
bool g_shadows_put_off = false;
int g_said_dim = 0;

void read_file() {
    float share = settings::TORCH_SHARE, off = settings::TORCH_SHADOWS_OFF ? 1.0f : 0.0f;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_torch.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        float a = 0, b = 0; const int n = fscanf_s(f, "%f %f", &a, &b); fclose(f);
        if (n >= 1 && a >= 0.01f && a <= 4.0f) share = a;
        if (n >= 2) off = b;
    }
    if (std::fabs(share - g_share) > 0.0005f) {   // a new share: from the game's own value, not from ours
        g_share = share;
        for (int k = 0; k < 2; ++k) g_ours[k] = -1.0f;
        LOGI("%s torch: the flashlight's brightness is now %.0f%% of the game's own", TAG, g_share * 100.0f);
    }
    g_no_shadows = off >= 0.5f;
}

// The game writes the brightness itself now and then (switching on, the flicker near a monster): whatever it wrote
// is taken as its own value and the share of it put in its place, so its own changes still show, dimmer.
void hold(int k) {
    API::UObject* light = g_lights[k];
    if (light == nullptr) return;
    float* now = ue::prop<float>(light, L"Intensity");
    if (now == nullptr) return;
    if (g_ours[k] >= 0.0f && std::fabs(*now - g_ours[k]) <= 0.002f * (g_ours[k] > 1.0f ? g_ours[k] : 1.0f)) return;   // still ours
    if (g_ours[k] < 0.0f && g_game[k] >= 0.0f && std::fabs(*now - g_game[k] * g_share) <= 0.002f) { g_ours[k] = *now; return; }
    g_game[k] = *now;
    if (std::fabs(g_share - 1.0f) < 0.0005f) { g_ours[k] = *now; return; }
    g_ours[k] = g_game[k] * g_share;
    ue::call(light, L"SetIntensity", {g_ours[k]});
    if (g_said_dim < 30) { ++g_said_dim; LOGI("%s torch: light %d: the game's %.1f -> %.1f", TAG, k, g_game[k], g_ours[k]); }
}

bool kept_off() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_notorchfix.txt";
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// pawn.Items.EquipmentActors -> the SHFlashlight -> LightMain (read in place: the array is the game's, never copied)
API::UObject* find_light(API::UObject** very_close) {
    *very_close = nullptr;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return nullptr;
    auto** items = pawn->get_property_data<API::UObject*>(L"Items");
    if (items == nullptr || *items == nullptr) return nullptr;
    struct RawArray { API::UObject** data; int32_t count; int32_t capacity; };
    auto* arr = (*items)->get_property_data<RawArray>(L"EquipmentActors");
    if (arr == nullptr || arr->data == nullptr) return nullptr;
    static API::UClass* cls = API::get()->find_uobject<API::UClass>(L"Class /Script/SHProto.SHFlashlight");
    if (cls == nullptr) return nullptr;
    for (int32_t i = 0; i < arr->count; ++i) {
        API::UObject* a = arr->data[i];
        if (a == nullptr || !a->is_a(cls)) continue;
        auto** light = a->get_property_data<API::UObject*>(L"LightMain");
        auto** close = a->get_property_data<API::UObject*>(L"VeryCloseSpotlight");
        if (close != nullptr) *very_close = *close;
        return light != nullptr ? *light : nullptr;
    }
    return nullptr;
}
} // namespace

void tick(float delta) {
    ++g_frame;
    g_since += delta;
    if (g_since >= 2.0f) {
        g_since = 0.0f;
        g_off = kept_off();
        read_file();
        if (g_light == nullptr || !ue::alive(g_light)) {
            g_light = find_light(&g_lights[1]);
            g_lights[0] = g_light;
            for (int k = 0; k < 2; ++k) g_game[k] = g_ours[k] = -1.0f;
            g_shadows_put_off = false;
            if (g_light != nullptr && g_said < 5) { ++g_said; LOGI("%s torch: the flashlight's main light found: brightness %.0f%% of the game's, shadows %s%s", TAG, g_share * 100.0f, g_no_shadows ? "off" : "as the game has them", settings::TORCH_BETWEEN_EYES && !g_off ? ", put between the eyes" : ""); }
        }
        if (g_light != nullptr) {   // every 2 s: the game may switch them back on
            if (g_no_shadows) { ue::call(g_light, L"SetCastShadows", {false}); g_shadows_put_off = true; }
            else if (g_shadows_put_off) { ue::call(g_light, L"SetCastShadows", {true}); g_shadows_put_off = false; }
        }
    }
    if (g_light == nullptr || !ue::alive(g_light)) { g_light = nullptr; return; }
    hold(0);
    if (g_lights[1] != nullptr && ue::alive(g_lights[1])) hold(1);
}

void on_post_view(int view_index, void* position) {
    if (!settings::TORCH_BETWEEN_EYES || g_off || g_light == nullptr || position == nullptr) return;
    const int e = view_index & 1;
    std::memcpy(g_eye[e], position, sizeof g_eye[e]);   // FVector, three doubles (UE5)
    g_eye_frame[e] = g_frame;
    const int o = e ^ 1;
    if (g_eye_frame[o] == 0 || g_frame - g_eye_frame[o] > 2) return;   // the other eye not seen lately: leave it
    const ue::Vec3 mid{(g_eye[0][0] + g_eye[1][0]) * 0.5, (g_eye[0][1] + g_eye[1][1]) * 0.5, (g_eye[0][2] + g_eye[1][2]) * 0.5};
    ue::call(g_light, L"K2_SetWorldLocation", {mid, false});   // (location, sweep); the hit result and teleport stay zero
}

} // namespace sh2vr::torch
