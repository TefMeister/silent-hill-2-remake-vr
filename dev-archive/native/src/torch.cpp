// torch.cpp -- see torch.h.
#include "torch.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "common.h"
#include "settings.h"
#include "torchdim.h"
#include "bridge.h"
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
API::UObject* g_mesh = nullptr;                   // b058: the flashlight's body (the actor's Mesh), turned in the hand
double g_mesh_base = 1.0e9;                       // b058: the yaw the pack last gave the body (1e9 = not seen yet)
double g_mesh_ours = 1.0e9;                       // b058: the yaw we put in its place
int g_said_lens = 0;
float g_game[2] = {-1.0f, -1.0f};                 // the brightness the game last wrote
float g_ours[2] = {-1.0f, -1.0f};                 // what we put in its place
float g_share = settings::TORCH_SHARE;
bool g_no_shadows = settings::TORCH_SHADOWS_OFF;
bool g_shadows_put_off = false;
int g_said_dim = 0;
int g_caught = 0, g_caught_was = 0, g_said_fade = 0;   // SH2-183: values dimmed after the game's tick, before the picture
float g_quiet = 0.0f;
DWORD g_thread = 0;                               // the game thread (tick's): the lights are touched from no other
bool g_in_hand = false;              // b055: taken in the left hand
// where the light sits on the left controller: settings.h, or the six numbers of sh2vr_torchhand.txt in the profile
// (`x y z pitch yaw roll`: cm and radians; read every 2 s, so it can be tuned while the game runs)
float g_hand_loc[3] = {settings::TORCH_HAND_LOC[0], settings::TORCH_HAND_LOC[1], settings::TORCH_HAND_LOC[2]};
float g_hand_rot[3] = {settings::TORCH_HAND_ROT[0], settings::TORCH_HAND_ROT[1], settings::TORCH_HAND_ROT[2]};
int g_placed = 0;                    // 0 = never touched by us (the pack's own start), 1 = on the left hand, 2 = put back at the head
constexpr uint32_t HAND_LEFT = 0, HAND_HMD = 2;   // UEVR's numbers

// the light on the left controller, or back at the head as the pack has it from the start (hand 2, no offsets)
void place() {
    const int want = g_in_hand ? 1 : (g_placed == 0 ? 0 : 2);
    if (want == 0 || g_light == nullptr) return;
    for (int k = 0; k < 2; ++k) {
        API::UObject* light = g_lights[k];
        if (light == nullptr || !ue::alive(light)) continue;
        if (want == 2 && k == 1) { API::UObjectHook::remove_motion_controller_state(light); continue; }   // the very-close light: back where the game has it
        auto* st = API::UObjectHook::get_or_add_motion_controller_state(light);
        if (st == nullptr) continue;
        UEVR_Vector3f loc{0, 0, 0};
        UEVR_Quaternionf rot{0, 0, 0, 1};
        if (want == 1) {
            loc = {g_hand_loc[0], g_hand_loc[1], g_hand_loc[2]};
            const float cx = std::cos(g_hand_rot[0] * 0.5f), sx = std::sin(g_hand_rot[0] * 0.5f);
            const float cy = std::cos(g_hand_rot[1] * 0.5f), sy = std::sin(g_hand_rot[1] * 0.5f);
            const float cz = std::cos(g_hand_rot[2] * 0.5f), sz = std::sin(g_hand_rot[2] * 0.5f);
            rot.w = cx * cy * cz + sx * sy * sz;
            rot.x = sx * cy * cz - cx * sy * sz;
            rot.y = cx * sy * cz + sx * cy * sz;
            rot.z = cx * cy * sz - sx * sy * cz;
        }
        st->set_hand(want == 1 ? HAND_LEFT : HAND_HMD);
        st->set_permanent(false);
        st->set_rotation_offset(&rot);
        st->set_location_offset(&loc);
    }
    if (want != g_placed) LOGI("%s torch: the flashlight's light %s", TAG, want == 1 ? "put on the left controller (in the hand)" : "put back at the head");
    g_placed = want;
}
float g_tell_in = 0.0f;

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
    float v[6] = {settings::TORCH_HAND_LOC[0], settings::TORCH_HAND_LOC[1], settings::TORCH_HAND_LOC[2], settings::TORCH_HAND_ROT[0], settings::TORCH_HAND_ROT[1], settings::TORCH_HAND_ROT[2]};
    const std::wstring ph = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_torchhand.txt";
    f = nullptr;
    if (_wfopen_s(&f, ph.c_str(), L"r") == 0 && f != nullptr) {
        float r[6] = {};
        const int n = fscanf_s(f, "%f %f %f %f %f %f", &r[0], &r[1], &r[2], &r[3], &r[4], &r[5]); fclose(f);
        if (n == 6) for (int k = 0; k < 6; ++k) v[k] = r[k];
    }
    bool changed = false;
    for (int k = 0; k < 3; ++k) {
        if (std::fabs(v[k] - g_hand_loc[k]) > 0.0005f || std::fabs(v[k + 3] - g_hand_rot[k]) > 0.0005f) changed = true;
        g_hand_loc[k] = v[k]; g_hand_rot[k] = v[k + 3];
    }
    if (changed) LOGI("%s torch: in the hand the light now sits at %.1f %.1f %.1f cm, turned %.2f %.2f %.2f rad", TAG, g_hand_loc[0], g_hand_loc[1], g_hand_loc[2], g_hand_rot[0], g_hand_rot[1], g_hand_rot[2]);
}

// The game writes the brightness itself now and then (switching on, the flicker near a monster): whatever it wrote
// is taken as its own value and the share of it put in its place, so its own changes still show, dimmer.
void hold(int k, bool before_picture) {
    API::UObject* light = g_lights[k];
    if (light == nullptr) return;
    float* now = ue::prop<float>(light, L"Intensity");
    if (now == nullptr) return;
    torchdim::Lamp l{g_game[k], g_ours[k]};
    const bool put = torchdim::step(l, *now, g_share);
    g_game[k] = l.game; g_ours[k] = l.ours;
    if (!put) return;
    if (before_picture) ++g_caught;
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
        auto** mesh = a->get_property_data<API::UObject*>(L"Mesh");
        g_mesh = mesh != nullptr ? *mesh : nullptr;
        g_mesh_base = g_mesh_ours = 1.0e9;
        return light != nullptr ? *light : nullptr;
    }
    return nullptr;
}
// b058 (Tefa 2026-12-04, live): in the hand the pack leaves the body turned ~20 degrees too far right; whatever yaw the
// pack gives it, ours is that plus TORCH_MESH_YAW_EXTRA. A yaw that is not ours is the pack's new one (a new take).
void turn_body() {
    if (g_mesh == nullptr || !ue::alive(g_mesh)) return;
    auto* rot = g_mesh->get_property_data<ue::Rot>(L"RelativeRotation");
    if (rot == nullptr) return;
    if (!g_in_hand) {
        if (g_mesh_ours < 1.0e8 && std::fabs(rot->yaw - g_mesh_ours) < 0.01 && g_mesh_base < 1.0e8) {   // back as the pack had it
            ue::call(g_mesh, L"K2_SetRelativeRotation", {ue::Rot{rot->pitch, g_mesh_base, rot->roll}, false});
        }
        g_mesh_base = g_mesh_ours = 1.0e9;
        return;
    }
    if (std::fabs(rot->yaw - g_mesh_ours) < 0.01) return;   // ours still stands
    g_mesh_base = rot->yaw;
    g_mesh_ours = g_mesh_base + settings::TORCH_MESH_YAW_EXTRA;
    ue::call(g_mesh, L"K2_SetRelativeRotation", {ue::Rot{rot->pitch, g_mesh_ours, rot->roll}, false});
    LOGI("%s torch: the flashlight's body in the hand turned %.1f degrees (the pack had %.1f)", TAG, settings::TORCH_MESH_YAW_EXTRA, g_mesh_base);
}

// b058: the dark spot in the middle of the beam is the game's lens pattern: its light profile and its light function
void lens_pattern_off() {
    if (!settings::TORCH_NO_LENS_PATTERN || g_light == nullptr || !ue::alive(g_light)) return;
    auto** ies = g_light->get_property_data<API::UObject*>(L"IESTexture");
    auto** fn = g_light->get_property_data<API::UObject*>(L"LightFunctionMaterial");
    bool did = false;
    if (ies != nullptr && *ies != nullptr) { ue::call(g_light, L"SetIESTexture", {(API::UObject*)nullptr}); did = true; }
    if (fn != nullptr && *fn != nullptr) { ue::call(g_light, L"SetLightFunctionMaterial", {(API::UObject*)nullptr}); did = true; }
    if (did && g_said_lens < 5) { ++g_said_lens; LOGI("%s torch: the lens pattern (the dark spot in the beam) taken off the main light", TAG); }
}
} // namespace

void set_in_hand(bool in_hand) {
    if (in_hand == g_in_hand) return;
    g_in_hand = in_hand;
    g_tell_in = 0.0f;
    place();
}
bool in_hand() { return g_in_hand; }

void tick(float delta) {
    ++g_frame;
    g_since += delta;
    // the pack places it (sh2vr_bridge.lua sets its "Light Location"): said on a change and once a second, so a pack
    // that started with another saved value, or a new pawn's light, ends where we say
    g_tell_in -= delta;
    if (g_tell_in <= 0.0f) { g_tell_in = 1.0f; bridge::tell_lua("sh2vr_light", g_in_hand ? "hand" : "head"); }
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
        place();   // every 2 s too: a new pawn's light, or a pack that placed it again
        if (g_light != nullptr) {   // every 2 s: the game may switch them back on
            lens_pattern_off();
            if (g_no_shadows) { ue::call(g_light, L"SetCastShadows", {false}); g_shadows_put_off = true; }
            else if (g_shadows_put_off) { ue::call(g_light, L"SetCastShadows", {true}); g_shadows_put_off = false; }
        }
    }
    if (g_light == nullptr || !ue::alive(g_light)) { g_light = nullptr; return; }
    turn_body();
    g_thread = GetCurrentThreadId();
    hold(0, false);
    if (g_lights[1] != nullptr && ue::alive(g_lights[1])) hold(1, false);
    if (g_caught != g_caught_was) { g_caught_was = g_caught; g_quiet = 0.0f; }
    else if (g_caught > 0 && (g_quiet += delta) > 0.5f) {   // the fade is over: say how many of its values never reached the picture
        if (g_said_fade < 20) { ++g_said_fade; LOGI("%s torch: a fade is over: %d value(s) of the game's dimmed before the picture (light now %.1f)", TAG, g_caught, g_ours[0]); }
        g_caught = g_caught_was = 0;
    }
}

void on_post_view(int view_index, void* position) {
    // SH2-183: the last look at the brightness, after the game's tick has written its own and before the picture is drawn
    if (g_light != nullptr && g_thread == GetCurrentThreadId() && ue::alive(g_light)) {
        hold(0, true);
        if (g_lights[1] != nullptr && ue::alive(g_lights[1])) hold(1, true);
    }
    if (!settings::TORCH_BETWEEN_EYES || g_off || g_in_hand || g_light == nullptr || position == nullptr) return;   // in the hand: the pack's placement stands
    const int e = view_index & 1;
    std::memcpy(g_eye[e], position, sizeof g_eye[e]);   // FVector, three doubles (UE5)
    g_eye_frame[e] = g_frame;
    const int o = e ^ 1;
    if (g_eye_frame[o] == 0 || g_frame - g_eye_frame[o] > 2) return;   // the other eye not seen lately: leave it
    const ue::Vec3 mid{(g_eye[0][0] + g_eye[1][0]) * 0.5, (g_eye[0][1] + g_eye[1][1]) * 0.5, (g_eye[0][2] + g_eye[1][2]) * 0.5};
    ue::call(g_light, L"K2_SetWorldLocation", {mid, false});   // (location, sweep); the hit result and teleport stay zero
}

} // namespace sh2vr::torch
