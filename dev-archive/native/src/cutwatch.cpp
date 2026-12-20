// cutwatch.cpp -- the game's cutscene state read out: the camera at rest, the cutscene players, the time left, the trace.
// Split move-only from cutscreen.cpp on 2026-12-20 (tag pre-split-2026-12-20); see cutscreen.h.
#include "cutscreen.h"
#include "cutscreen_internal.h"

#include <cmath>
#include <string>

#include "firstperson.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::cutscreen {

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
    // b116 (SH2-078): with James holding the view a still camera is at rest wherever it stands (the opening's end:
    // 140 cm behind him and still, the 2 s wait ran out every time) [verified-live 2026-12-19, n=1]
    const bool rest = (g_settle_still >= 2 && (near_him || firstperson::view_is_player())) || g_settle_s >= settings::CUTSCENE_SETTLE_MAX_S;
    if (rest && g_said < 40) { ++g_said; LOGI("%s cutscreen: the game's camera came to rest %.1f s after the cutscene (%.0f cm from James at its end, it travelled %.0f cm against him since, now %.0f cm from him%s): the flat screen goes off now", TAG, g_settle_s, g_settle_first, g_settle_travel, std::sqrt(off.x * off.x + off.y * off.y + off.z * off.z), g_settle_still >= 2 && near_him ? "" : g_settle_still >= 2 ? "; still, James holds the view" : "; NOT at rest near him, the wait ran out"); }
    return rest;
}

// b118 (SH2-078, Tefa 2026-12-19 on b117: "judging by what i saw on the monitor, the 2d view to VR starts more than 5
// seconds too early"): James gets the view back before the cutscene's picture ends, so the view alone is not the end.
// The game's own cutscene players (class /Script/Cutscenes.CutscenePlayer) say IsPlaying: any of them = still on.
// -1 = none found.
API::UObject* g_playing_cp = nullptr;   // the last cutscene player found playing
int cutscene_playing() {
    static API::UClass* cls = nullptr;
    if (cls == nullptr) cls = ue::find_class(L"Class /Script/Cutscenes.CutscenePlayer");
    if (cls == nullptr) return -1;
    int found = 0;
    for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(o)) continue;
        bool on = false;
        if (!ue::call_ret(o, L"IsPlaying", {}, on)) continue;
        ++found;
        if (on) { g_playing_cp = o; return 1; }
    }
    return found > 0 ? 0 : -1;
}

// b119: seconds left in the playing cutscene's sequence (its LevelSequenceActor's SequencePlayer: GetEndTime minus
// GetCurrentTime, each an FQualifiedFrameTime = frame, sub-frame, rate). False when it cannot be read.
struct QualifiedFrameTime { int32_t frame; float sub; int32_t num; int32_t den; };
static_assert(sizeof(QualifiedFrameTime) == 16);
bool sequence_left(double& left) {
    if (cutscene_playing() != 1 || !ue::alive(g_playing_cp)) return false;
    auto** actor = ue::prop<API::UObject*>(g_playing_cp, L"LevelSequenceActor");
    if (actor == nullptr || !ue::alive(*actor)) return false;
    auto** sp = ue::prop<API::UObject*>(*actor, L"SequencePlayer");
    if (sp == nullptr || !ue::alive(*sp)) return false;
    QualifiedFrameTime now{}, end{};
    if (!ue::call_ret(*sp, L"GetCurrentTime", {}, now) || !ue::call_ret(*sp, L"GetEndTime", {}, end)) return false;
    if (now.num <= 0 || now.den <= 0) return false;
    left = ((double)end.frame - (double)now.frame - (double)now.sub) * (double)now.den / (double)now.num;
    return true;
}

// b118: two more answers for the trace: the controller's IsMoveInputIgnored, and whether James's own mesh plays a
// scripted move (AnimInstance.IsAnyMontagePlaying). -1 = could not ask.
int move_ignored() {
    API::UObject* pc = API::get()->get_player_controller(0);
    bool v = false;
    return pc != nullptr && ue::call_ret(pc, L"IsMoveInputIgnored", {}, v) ? (v ? 1 : 0) : -1;
}
int james_montage() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    auto** mesh = pawn != nullptr ? ue::prop<API::UObject*>(pawn, L"Mesh") : nullptr;
    if (mesh == nullptr || !ue::alive(*mesh)) return -1;
    API::UObject* ai = nullptr;
    if (!ue::call_ret(*mesh, L"GetAnimInstance", {}, ai) || !ue::alive(ai)) return -1;
    bool v = false;
    return ue::call_ret(ai, L"IsAnyMontagePlaying", {}, v) ? (v ? 1 : 0) : -1;
}

// b115 (row SH2-078, Tefa 2026-12-19: "the cutscene end also ends with the game playing in 2d for a few seconds, with
// default weapon holding like in flat game"): a line whenever one of these changes, from a cutscene's start until
// CUTSCENE_TRACE_AFTER_S after the game's flag drops: the game's flag, who holds the view, James's own input mode
// (the pack's second cutscene switch reads it), the injector's flat screen, ours. The time is from the flag's last change.
int g_t_flag = -1, g_t_mode = -2, g_t_ours = -1, g_t_said = 0, g_t_play = -2, g_t_ign = -2, g_t_mont = -2;
std::string g_t_holder, g_t_flat;
float g_t_since = 0.0f, g_t_after = -1.0f;
void trace(float dt, bool flag) {
    if (g_t_said >= 600) return;
    g_t_since += dt;
    if (flag) g_t_after = 0.0f;
    else if (g_t_after >= 0.0f) { g_t_after += dt; if (g_t_after > settings::CUTSCENE_TRACE_AFTER_S) g_t_after = -1.0f; }
    const int f = flag ? 1 : 0;
    if (f != g_t_flag) g_t_since = 0.0f;
    if (g_t_after < 0.0f && f == g_t_flag) return;   // not around a cutscene
    int mode = -1;
    uint8_t m = 0;
    if (API::UObject* pawn = API::get()->get_local_pawn(0); pawn != nullptr && ue::call_ret(pawn, L"GetGameplayInputMode", {}, m)) mode = m;
    const std::string holder = firstperson::view_holder();
    const std::string flat = API::VR::get_mod_value<std::string>(KEY_FLAT);
    const int ours = g_flat ? 1 : 0;
    const int play = cutscene_playing(), ign = move_ignored(), mont = james_montage();
    if (f == g_t_flag && mode == g_t_mode && holder == g_t_holder && flat == g_t_flat && ours == g_t_ours && play == g_t_play && ign == g_t_ign && mont == g_t_mont) return;
    ++g_t_said;
    LOGI("%s cuttrace: +%.2f s since the flag became %d | the game's cutscene flag %d | the view held by %s%s | James's input mode %d | the injector's flat screen %s | ours %d | a cutscene player playing %d | move input ignored %d | James in a scripted move %d%s",
         TAG, g_t_since, f, f, holder.c_str(), firstperson::view_is_player() ? " (James)" : "", mode, flat.substr(0, 5).c_str(), ours, play, ign, mont, g_busy.load() ? " (switching)" : "");
    g_t_flag = f; g_t_mode = mode; g_t_holder = holder; g_t_flat = flat; g_t_ours = ours; g_t_play = play; g_t_ign = ign; g_t_mont = mont;
}

} // namespace sh2vr::cutscreen
