// firstperson.cpp -- see firstperson.h. [compile-verified 2026-12-05] until it has run.
// Which step runs last (PROTOCOL §11): the view the headset shows is the player camera manager's view of its view
// target, read by the injector each frame AFTER the engine tick. The game sets the view target inside its tick; we set
// it back at the next check in ours (pre-engine tick), so the engine's camera update of that same frame already uses
// James. A game that sets it every frame would win; the re-take count below says so instead of fighting it.
#include "firstperson.h"

#include <windows.h>

#include <string>

#include "common.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::firstperson {

namespace {
float g_since = 0.0f;
bool g_file_off = false;      // sh2vr_gamecam.txt in the profile: the game keeps its camera (A/B)
float g_file_since = 1.0f;
bool g_real = false;          // the last look: a real cutscene's camera holds the view
int g_said = 0;
// one "go" of the camera-animation actor: from its first hold to FIRST_PERSON_GO_END_S without one
int g_go_retakes = 0;
bool g_go_gave_up = false;
float g_go_quiet = 0.0f;
bool g_pending_check = false; // re-measure at the next look: did the hand-back hold?
int g_last_mode = -1;
bool g_hooks_tried = false;
int g_turns_refused = 0;

bool say() { return g_said < settings::FIRST_PERSON_LOG_MAX && ++g_said > 0; }

void check_file(float delta) {
    g_file_since += delta;
    if (g_file_since < 1.0f) return;
    g_file_since = 0.0f;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_gamecam.txt";
    const bool off = GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
    if (off != g_file_off && say()) LOGI("%s firstperson: sh2vr_gamecam.txt %s: the game's camera %s", TAG, off ? "found" : "gone", off ? "is left alone (A/B)" : "is handled again");
    g_file_off = off;
}

bool in_cutscene(API::UObject* pawn) {
    API::UObject* statics = ue::cdo(L"Class /Script/SHProto.SHCharacterStatics");
    bool in = false;
    return statics != nullptr && ue::call_ret(statics, L"IsCharacterInCutscene", {ue::Arg(pawn)}, in) && in;
}

bool in_sync_action(API::UObject* pawn) {
    API::UObject* statics = ue::cdo(L"Class /Script/SHProto.SHCharacterStatics");
    bool in = false;
    return statics != nullptr && ue::call_ret(statics, L"IsCharacterInSyncAction", {ue::Arg(pawn)}, in) && in;
}

// the game's "look at this" turns, refused in play (firstperson.h, 3)
bool on_look_turn_pre(API::UFunction* fn, API::UObject* view, void*, void*) {
    if (!on() || g_real) return true;
    ++g_turns_refused;
    if (g_turns_refused <= settings::FIRST_PERSON_TURN_LOG_MAX && say())
        LOGI("%s firstperson: the game's turn %s on %s refused (the head keeps the view; %d so far)", TAG, ue::name_of((API::UObject*)fn).c_str(), ue::name_of(view).c_str(), g_turns_refused);
    return false;
}

void hook_look_turns() {
    if (g_hooks_tried || !settings::FIRST_PERSON_REFUSE_LOOK_TURNS) return;
    auto* cls = ue::find_class(L"Class /Script/SHProto.SHCharacterPlayViewComponent");
    if (cls == nullptr) return;   // looked for again at the next check
    g_hooks_tried = true;
    for (const wchar_t* n : settings::FIRST_PERSON_LOOK_TURNS) {
        auto* fn = cls->find_function(n);
        const bool ok = fn != nullptr && fn->hook_ptr(on_look_turn_pre, nullptr);
        if (say()) LOGI("%s firstperson: hook on SHCharacterPlayViewComponent::%ls %s", TAG, n, ok ? "set" : (fn == nullptr ? "NOT set (no such function)" : "FAILED"));
    }
}

const char* mode_name(int m) {
    if (m == settings::COMBAT_MODE_SYNCHED_ACTION) return "a paired move (SynchedAction)";
    if (m == settings::COMBAT_MODE_STRUGGLE) return "an enemy's GRAB (Struggle)";
    return "other";
}

// job SH2-043's recorder: every live grab / paired-move action an enemy holds right now, by its full name (its outer
// names the enemy and the asset it came from)
void list_actions(const char* when) {
    for (const wchar_t* c : settings::FIRST_PERSON_ACTION_CLASSES) {
        auto* cls = ue::find_class(c);
        if (cls == nullptr) { if (say()) LOGI("%s grabwatch: %s: %ls not loaded", TAG, when, c); continue; }
        int n = 0;
        for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
            if (!ue::alive(o)) continue;
            if (++n <= 6 && say()) LOGI("%s grabwatch: %s: %s", TAG, when, ue::name_of(o).c_str());
        }
        if (say()) LOGI("%s grabwatch: %s: %d live object(s) of %ls", TAG, when, n, c);
    }
}

void record_mode(API::UObject* pawn, API::UObject* vt) {
    auto** c = ue::prop<API::UObject*>(pawn, L"Combat");
    API::UObject* combat = c != nullptr ? *c : nullptr;
    uint8_t mode = 255;
    if (combat == nullptr || !ue::call_ret(combat, L"GetCombatInputMode", {}, mode)) return;
    const int m = mode;
    if (m == g_last_mode) return;
    const bool watched = m == settings::COMBAT_MODE_SYNCHED_ACTION || m == settings::COMBAT_MODE_STRUGGLE;
    const bool was = g_last_mode == settings::COMBAT_MODE_SYNCHED_ACTION || g_last_mode == settings::COMBAT_MODE_STRUGGLE;
    if ((watched || was) && say())
        LOGI("%s grabwatch: combat input mode %d -> %d (%s); the game's own 'in a paired move': %d; the view held by %s", TAG, g_last_mode, m, watched ? mode_name(m) : "out of it", in_sync_action(pawn) ? 1 : 0, ue::name_of(vt).c_str());
    if (m == settings::COMBAT_MODE_STRUGGLE || m == settings::COMBAT_MODE_SYNCHED_ACTION) list_actions(mode_name(m));
    g_last_mode = m;
}
} // namespace

bool on() { return settings::FIRST_PERSON_IN_PLAY && !g_file_off; }
bool real_cutscene_camera() { return g_real; }
bool game_camera_go() { return g_go_retakes > 0 || g_go_gave_up; }

void tick(float delta) {
    g_since += delta;
    if (g_since < settings::FIRST_PERSON_CHECK_S) return;
    const float dt = g_since;
    g_since = 0.0f;
    check_file(dt);
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* pc = API::get()->get_player_controller(0);
    if (pawn == nullptr || pc == nullptr) { g_real = false; return; }
    hook_look_turns();
    API::UObject* vt = nullptr;
    if (!ue::call_ret(pc, L"GetViewTarget", {}, vt)) return;
    auto* exec_cls = ue::find_class(L"Class /Script/SHProto.SHCameraAnimationExecutive");
    const bool by_exec = vt != nullptr && exec_cls != nullptr && vt != pawn && vt->is_a(exec_cls);
    g_real = vt != nullptr && vt != pawn && !by_exec;
    record_mode(pawn, vt);

    // proof of effect: the hand-back of the last look, re-measured
    if (g_pending_check) {
        g_pending_check = false;
        if (say()) LOGI("%s firstperson: after the hand-back the view is held by %s (%s)", TAG, ue::name_of(vt).c_str(), vt == pawn ? "James: it held" : "NOT James: the game took it again");
    }
    if (!by_exec) {
        g_go_quiet += dt;
        if (g_go_quiet >= settings::FIRST_PERSON_GO_END_S && (g_go_retakes > 0 || g_go_gave_up)) {
            if (say()) LOGI("%s firstperson: the camera animation's go is over (%d hand-back(s)%s)", TAG, g_go_retakes, g_go_gave_up ? ", given up on" : "");
            g_go_retakes = 0;
            g_go_gave_up = false;
        }
        return;
    }
    g_go_quiet = 0.0f;
    if (!on() || g_go_gave_up) return;
    if (g_go_retakes >= settings::FIRST_PERSON_MAX_RETAKES) {
        g_go_gave_up = true;
        if (say()) LOGW("%s firstperson: the game took the view back %d times in one go: left to the game for this go (the camera animation re-asserts itself; the next step is upstream of it)", TAG, g_go_retakes);
        return;
    }
    ++g_go_retakes;
    const bool cut = in_cutscene(pawn);
    const bool ok = ue::call(pc, L"SetViewTargetWithBlend", {ue::Arg(pawn), ue::Arg(0.0f), ue::Arg((int32_t)0), ue::Arg(0.0f), ue::Arg(false)});
    g_pending_check = ok;
    if (say()) LOGI("%s firstperson: the game's camera animation took the view (%s; the game's cutscene flag %d): %s", TAG, ue::name_of(vt).c_str(), cut ? 1 : 0, ok ? "handed back to James" : "the hand-back call was REFUSED");
}

} // namespace sh2vr::firstperson
