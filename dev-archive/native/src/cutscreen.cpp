// cutscreen.cpp -- see cutscreen.h.
// 2026-11-12, first run: setting VR_2DScreenMode from the engine tick (the game thread) the moment the opening cutscene
// began killed the game (access violation in the game under a UEVRBackend frame) [verified-live 2026-11-12, n=1]; the
// pack's own set_2D_mode carries the line "do not execute in game thread". The settings are now written by a short
// thread of our own, never from the tick.
#include "cutscreen.h"

#include <cmath>

#include <windows.h>

#include <atomic>
#include <string>
#include <thread>

#include "common.h"
#include "firstperson.h"
#include "realcam.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::cutscreen {

namespace {
constexpr const char* KEY_FLAT = "VR_2DScreenMode";
constexpr const char* KEY_FOLLOW = "UI_FollowView";
constexpr const char* KEY_SIZE = "UI_Size";
constexpr const char* KEY_DISTANCE = "UI_Distance";
float g_since = 0.0f;
bool g_flat = false;                 // the flat screen is on by our doing
std::atomic<bool> g_busy{false};     // the writer thread is at work
std::string g_follow, g_size, g_distance;   // what the screen's settings held before the cutscene
int g_said = 0;

// dev: a file named sh2vr_flat.txt in the profile forces the flat screen on in play (to try the injector's settings
// against the flat mode without waiting for a cutscene); looked for once a second, no file = nothing.
bool dev_forced() {
    static float since = 1.0f;
    static bool forced = false;
    since += settings::CUTSCENE_CHECK_S;
    if (since >= 1.0f) {
        since = 0.0f;
        const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_flat.txt";
        forced = GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
    }
    return forced;
}

bool in_cutscene() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return false;
    if (dev_forced()) return true;
    API::UObject* statics = ue::cdo(L"Class /Script/SHProto.SHCharacterStatics");
    if (statics == nullptr) return false;
    bool in = false;
    if (!ue::call_ret(statics, L"IsCharacterInCutscene", {ue::Arg(pawn)}, in)) return false;
    return in;
}

std::string num(float v) { return std::to_string(v); }

// Off the game thread: the screen's place first (a big screen that stays put, in front after a recentre), then the mode.
void write(bool on, std::string follow, std::string size, std::string distance) {
    std::thread([on, follow, size, distance] {
        auto* vr = API::get()->param()->vr;
        if (on) {
            vr->set_mod_value(KEY_FOLLOW, "false");
            vr->set_mod_value(KEY_SIZE, num(settings::CUTSCENE_SCREEN_SIZE).c_str());
            vr->set_mod_value(KEY_DISTANCE, num(settings::CUTSCENE_SCREEN_DISTANCE).c_str());
            vr->recenter_view();
            vr->set_mod_value(KEY_FLAT, "true");
            realcam::set_active(true);
        } else {
            realcam::set_active(false);
            vr->set_mod_value(KEY_FLAT, "false");
            vr->set_mod_value(KEY_FOLLOW, follow.c_str());
            vr->set_mod_value(KEY_SIZE, size.c_str());
            vr->set_mod_value(KEY_DISTANCE, distance.c_str());
        }
        g_busy.store(false);
    }).detach();
}
} // namespace

bool active() { return g_flat; }

namespace {
// 2026-12-04, b057 (Tefa's two pictures of 2026-12-04 01:17: "double vision comes back with some flickering neon
// lights"): in them a flat, darker copy of the game's picture lies over the menu layer's rectangle (it ends in a
// straight edge at the right, the 3D picture goes on beyond it), with the syringe hint and the red hurt edge showing.
// Not reproduced on the simulator. This writes down, with the time, every change of the things that can put a flat
// picture or a dark sheet on that layer, so the next time he says "now" the log says which one moved:
// the injector's flat-screen switch and the menu layer's settings (whoever changed them), the game's "in a cutscene"
// answer, and the player's health crossing the hurt effect's range.
std::string g_w_flat, g_w_follow, g_w_size, g_w_dist;
int g_w_cut = -1, g_w_said = 0;
void watch() {
    if (g_w_said >= 400) return;
    const std::string flat = API::VR::get_mod_value<std::string>(KEY_FLAT), follow = API::VR::get_mod_value<std::string>(KEY_FOLLOW);
    const std::string size = API::VR::get_mod_value<std::string>(KEY_SIZE), dist = API::VR::get_mod_value<std::string>(KEY_DISTANCE);
    if (flat != g_w_flat || follow != g_w_follow || size != g_w_size || dist != g_w_dist) {
        if (!g_w_flat.empty()) { ++g_w_said; LOGI("%s watch: the menu layer changed: flat screen %s -> %s, follows the head %s -> %s, size %s -> %s, distance %s -> %s%s", TAG, g_w_flat.c_str(), flat.c_str(), g_w_follow.c_str(), follow.c_str(), g_w_size.c_str(), size.c_str(), g_w_dist.c_str(), dist.c_str(), g_busy.load() ? " (our cutscene screen at work)" : " (our cutscene screen was not at work)"); }
        g_w_flat = flat; g_w_follow = follow; g_w_size = size; g_w_dist = dist;
    }
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return;
    API::UObject* statics = ue::cdo(L"Class /Script/SHProto.SHCharacterStatics");
    bool in = false;
    const int cut = (statics != nullptr && ue::call_ret(statics, L"IsCharacterInCutscene", {ue::Arg(pawn)}, in) && in) ? 1 : 0;
    if (cut != g_w_cut) { if (g_w_cut >= 0) { ++g_w_said; LOGI("%s watch: the game says the player is %s a cutscene", TAG, cut ? "IN" : "out of"); } g_w_cut = cut; }
    // the pawn's health component, by its native class (the pawn has no property of that name to read it from)
    API::UObject* health = nullptr;
    if (auto* hc = ue::find_class(L"Class /Script/SHProto.SHCharacterPlayHealthComponent"))
        for (auto* o : hc->get_objects_matching<API::UObject>(false)) { API::UObject* owner = nullptr; if (ue::alive(o) && ue::call_ret(o, L"GetOwner", {}, owner) && owner == pawn) { health = o; break; } }
    static int said_found = 0;
    if (said_found == 0) { said_found = 1; LOGI("%s watch: the player's health component %s", TAG, health != nullptr ? "found" : "NOT found (no health lines)"); }
    float hp = 100.0f;
    static float last_hp = -1000.0f;
    // read from the component's own field: the game's GetHealthValue called from here gave nothing usable (seen live: 15 by the connector, no line from us)
    const float* hv = health != nullptr ? ue::prop<float>(health, L"HealthValue") : nullptr;
    if (hv != nullptr) hp = *hv;
    if (hv != nullptr && (hp - last_hp >= 10.0f || last_hp - hp >= 10.0f)) {
        if (last_hp > -999.0f) { ++g_w_said; LOGI("%s watch: health %.0f (was %.0f)%s", TAG, hp, last_hp, hp < 25.0f ? ": badly hurt, the game's red hurt effect at its strongest" : ""); }
        last_hp = hp;
    }
}
} // namespace

// b075: the flat screen waits for the game's camera to come to rest. When a cutscene ends the game brings its camera
// back to James over a moment; with the flat screen already off, that glide was the wearer's own view ("i think the
// game took over my camera again", Tefa worn, 2026-12-09; "you need to see the end of a cutscene"). Measured here each
// look: where the game's camera is against James; at rest = it moved under CUTSCENE_SETTLE_CM against him for two
// looks running, or CUTSCENE_SETTLE_MAX_S has passed. The log says how far it travelled and how long it took.
bool g_settling = false;
float g_settle_s = 0.0f;
int g_settle_still = 0;
double g_settle_first = -1.0, g_settle_travel = 0.0;
ue::Vec3 g_settle_last{};
bool camera_at_rest(float dt) {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    ue::Vec3 c{}, j{};
    if (pawn == nullptr || cm == nullptr || !ue::alive(*cm) || !ue::call_ret(*cm, L"GetCameraLocation", {}, c) || !ue::call_ret(pawn, L"K2_GetActorLocation", {}, j)) return true;
    const ue::Vec3 off{c.x - j.x, c.y - j.y, c.z - j.z};
    g_settle_s += dt;
    if (g_settle_first < 0.0) { g_settle_first = std::sqrt(off.x * off.x + off.y * off.y + off.z * off.z); g_settle_last = off; return false; }
    const double dx = off.x - g_settle_last.x, dy = off.y - g_settle_last.y, dz = off.z - g_settle_last.z, moved = std::sqrt(dx * dx + dy * dy + dz * dz);
    g_settle_last = off; g_settle_travel += moved;
    g_settle_still = moved < settings::CUTSCENE_SETTLE_CM ? g_settle_still + 1 : 0;
    // near him, or it has made its jump back (the headset's own place in the room is part of this distance, so "near" alone may never come)
    const bool near_him = std::sqrt(off.x * off.x + off.y * off.y) < settings::CUTSCENE_NEAR_CM || std::sqrt(off.x * off.x + off.y * off.y + off.z * off.z) < g_settle_first - settings::CUTSCENE_JUMP_CM;
    const bool rest = (g_settle_still >= 2 && near_him) || g_settle_s >= settings::CUTSCENE_SETTLE_MAX_S;
    if (rest && g_said < 40) { ++g_said; LOGI("%s cutscreen: the game's camera came to rest %.1f s after the cutscene (%.0f cm from James at its end, it travelled %.0f cm against him since, now %.0f cm from him%s): the flat screen goes off now", TAG, g_settle_s, g_settle_first, g_settle_travel, std::sqrt(off.x * off.x + off.y * off.y + off.z * off.z), g_settle_still >= 2 && near_him ? "" : "; NOT at rest near him, the wait ran out"); }
    return rest;
}

void tick(float delta) {
    if (!settings::CUTSCENE_FLAT_SCREEN) return;
    g_since += delta;
    if (g_since < settings::CUTSCENE_CHECK_S) return;
    const float looked = g_since;
    g_since = 0.0f;
    watch();
    if (g_busy.load()) return;
    bool want = in_cutscene();
    // 2026-12-05 (row SH2-008, firstperson.cpp): the game calls a vault a cutscene too. Only a real cutscene's camera
    // puts the picture on the flat screen; while James or the camera-animation actor holds the view it stays first
    // person. Once flat, flat to the cutscene's end, as before.
    static bool said_kept = false;
    if (want && !g_flat && firstperson::on() && !firstperson::real_cutscene_camera() && !dev_forced()) {
        if (!said_kept && g_said < 40) { ++g_said; LOGI("%s cutscreen: the game says cutscene, but no cutscene camera holds the view: first person (a vault or an interaction)", TAG); }
        said_kept = true;
        want = false;
    }
    if (!want && !in_cutscene()) said_kept = false;
    if (!want && g_flat && settings::CUTSCENE_SETTLE_MAX_S > 0.0f) {   // the cutscene is over: wait for the camera
        if (!g_settling) { g_settling = true; g_settle_s = 0.0f; g_settle_still = 0; g_settle_first = -1.0; g_settle_travel = 0.0; }
        if (!camera_at_rest(looked)) return;
    }
    g_settling = false;
    if (want == g_flat) {
        // the pack locks the screen to the head in its own cutscene state: ours stays put
        if (g_flat && API::VR::get_mod_value<std::string>(KEY_FOLLOW).rfind("true", 0) == 0) {
            g_busy.store(true);
            std::thread([] { API::get()->param()->vr->set_mod_value(KEY_FOLLOW, "false"); g_busy.store(false); }).detach();
        }
        return;
    }
    if (want) {
        if (API::VR::get_mod_value<std::string>(KEY_FLAT).rfind("true", 0) == 0) return;   // already flat: not ours
        g_follow = API::VR::get_mod_value<std::string>(KEY_FOLLOW);
        g_size = API::VR::get_mod_value<std::string>(KEY_SIZE);
        g_distance = API::VR::get_mod_value<std::string>(KEY_DISTANCE);
    }
    if (g_said < 40) { ++g_said; LOGI("%s cutscreen: cutscene %s, flat screen going %s", TAG, want ? "began" : "ended", want ? "on" : "off"); }
    g_flat = want;
    g_busy.store(true);
    write(want, g_follow, g_size, g_distance);
}

} // namespace sh2vr::cutscreen
