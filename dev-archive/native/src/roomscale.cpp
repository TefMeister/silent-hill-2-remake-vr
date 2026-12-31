// roomscale.cpp -- see roomscale.h.
#include "roomscale.h"
#include <cmath>
#include "roomrule.h"
#include "loadscreen.h"
#include "keyfile.h"
#include "deathview.h"
#include "cutscreen.h"

#include "flyhold.h"

#include <atomic>
#include <string>
#include <thread>

#include "common.h"
#include "firstperson.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::roomscale {

namespace {
constexpr const char* KEY = "VR_RoomscaleMovement";
float g_since = 0.0f, g_file = 0.0f;
bool g_was_off = true;              // at the last look James was not the player's (true at the start: the first look is a taking over)
bool g_off_file = false;            // sh2vr_noroomscale.txt is there
std::atomic<bool> g_busy{false};
int g_said = 0;

bool in_cutscene(API::UObject* pawn) {
    API::UObject* statics = ue::cdo(L"Class /Script/SHProto.SHCharacterStatics");
    bool in = false;
    return statics != nullptr && ue::call_ret(statics, L"IsCharacterInCutscene", {ue::Arg(pawn)}, in) && in;
}

// why the game is steering James right now, or nullptr when it is not
const char* game_steers() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return "no James yet";
    if (loadscreen::up() == 1) return "the load screen";
    if (cutscreen::active()) return "a cutscene on the flat screen";   // the injector walks him there too (its source, 2026-12-31)
    if (deathview::dying()) return "James is dying";
    bool paused = false;
    if (ue::call_ret(ue::cdo(L"Class /Script/Engine.GameplayStatics"), L"IsGamePaused", {ue::Arg(pawn)}, paused) && paused) return "the game is paused";
    if (flyhold::holding()) return "the fly camera (Enhanced VR Presence)";   // 2026-12-22 (SH2-105): the head flies, James stays
    API::UObject* pc = API::get()->get_player_controller(0);
    bool ignored = false;
    if (pc != nullptr && ue::call_ret(pc, L"IsMoveInputIgnored", {}, ignored) && ignored) return "movement input ignored";
    if (in_cutscene(pawn)) return "in a cutscene";
    // memory spots: the game's camera takes over and James is no longer the view target [measured 2026-11-13]
    if (!pawn->get_bool_property(L"bIsLocalViewTarget")) return "the camera is the game's";
    // 2026-12-05: firstperson.cpp hands that view back to James, so the line above no longer sees memory spots
    if (firstperson::game_camera_go()) return "the game's camera animation (handed back to James)";
    // squeezes, crawls, vaults: the movement component's mode goes from walking (1) to custom (6) for exactly the
    // traversal [measured 2026-11-13: 9 squeezes, CurrentlyPlayingTraversal set over the same 2 s]
    auto** move = pawn->get_property_data<API::UObject*>(L"CharacterMovement");
    if (move != nullptr && *move != nullptr) {
        const auto* mode = (*move)->get_property_data<uint8_t>(L"MovementMode");
        if (mode != nullptr && *mode == settings::ROOMSCALE_CUSTOM_MOVEMENT_MODE) return "a traversal (custom movement)";
        // pushing a cart or a cupboard: with the head moving him the push never ends (the pack's own finding, main.lua)
        auto** push = (*move)->get_property_data<API::UObject*>(L"PushableComponent");
        if (push != nullptr && *push != nullptr) return "pushing something";
    }
    return nullptr;
}

// off the game thread, like every injector setting this plugin writes
void write(const std::string& value) {
    g_busy.store(true);
    std::thread([value] { API::get()->param()->vr->set_mod_value(KEY, value.c_str()); g_busy.store(false); }).detach();
}
} // namespace

// 2026-12-31 (SH2-003): the setting is DECIDED here at every look and never taken from what was found. Until b232 it was
// put back to "what it had before"; UEVR saves live values into config.txt, so an "off" of ours saved in a cutscene or a
// pause was the "before" of every later start, and roomscale stayed off (config copies: on 2026-11-13, off 2026-11-22).
void tick(float delta) {
    if (!settings::ROOMSCALE_STEPS_ASIDE) return;
    g_since += delta;
    g_file += delta;
    if (g_since < settings::ROOMSCALE_CHECK_S) return;
    g_since = 0.0f;
    if (g_file >= settings::ROOMSCALE_FILE_S) { g_file = 0.0f; g_off_file = keyfile::exists(settings::ROOMSCALE_OFF_FILE); }
    if (g_busy.load()) return;
    const char* why = g_off_file ? "sh2vr_noroomscale.txt" : game_steers();
    const bool want = why == nullptr;
    if (want && g_was_off) {
        const auto o = API::VR::get_standing_origin();
        const auto h = API::VR::get_pose(API::VR::get_hmd_index()).position;
        const double dx = h.x - o.x, dz = h.z - o.z;
        const bool centre = roomrule::centre_first(dx, dz, settings::ROOMSCALE_STEP_MAX_CM);
        if (centre) { auto n = o; n.x = h.x; n.z = h.z; API::VR::set_standing_origin(n); }
        if (g_said < 200) { ++g_said; LOGI("%s roomscale: on (James is the player's; the head stands %.0f cm from the room's centre point%s)", TAG, std::sqrt(dx * dx + dz * dz) * 100.0, centre ? ": centred, James stays" : ""); }
    } else if (!want && !g_was_off && g_said < 200) {
        ++g_said; LOGI("%s roomscale: off (%s)", TAG, why);
    }
    g_was_off = !want;
    const std::string live = API::VR::get_mod_value<std::string>(KEY);
    if (roomrule::must_write(want, live)) write(want ? "true" : "false");
}

} // namespace sh2vr::roomscale
