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
API::UObject* g_look_view = nullptr;   // a look-turn was let through on this view part: cancel it at the next tick
bool g_look_pending = false;
float g_look_proof = -1.0f;            // counts down to the proof line
double g_look_yaw0 = 0.0;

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
        LOGI("%s firstperson: the game's turn %s on %s %s (%d so far)", TAG, ue::name_of((API::UObject*)fn).c_str(), ue::name_of(view).c_str(), settings::FIRST_PERSON_SKIP_LOOK_TURNS ? "refused (the head keeps the view)" : "seen and let through (skipping it froze the game)", g_turns_refused);
    if (settings::FIRST_PERSON_CANCEL_LOOK_TURNS && !settings::FIRST_PERSON_SKIP_LOOK_TURNS) { g_look_view = view; g_look_pending = true; }
    return !settings::FIRST_PERSON_SKIP_LOOK_TURNS;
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
bool g_player_view = false;
std::string g_holder = "none";
bool view_is_player() { return g_player_view; }
const char* view_holder() { return g_holder.c_str(); }
bool game_camera_go() { return g_go_retakes > 0 || g_go_gave_up; }

// the look-turn just let through is cancelled with the view part's own ResetLookOperation, and the control turn is
// measured before and FIRST_PERSON_TURN_PROOF_S after: the proof line says whether the view stayed
void cancel_look_turn(float delta) {
    API::UObject* pc = API::get()->get_player_controller(0);
    if (g_look_proof >= 0.0f) {
        g_look_proof -= delta;
        if (g_look_proof < 0.0f && pc != nullptr) {
            ue::Rot r{};
            if (ue::call_ret(pc, L"GetControlRotation", {}, r) && say()) {
                double d = r.yaw - g_look_yaw0; while (d > 180.0) d -= 360.0; while (d < -180.0) d += 360.0;
                LOGI("%s firstperson: %.1f s after the cancelled turn the game's view direction has turned %.1f degrees (%s)", TAG, settings::FIRST_PERSON_TURN_PROOF_S, d, d > -3.0 && d < 3.0 ? "it stayed: the cancel held" : "it TURNED: the cancel did not hold, or the stick turned it");
            }
        }
    }
    if (!g_look_pending) return;
    g_look_pending = false;
    if (!ue::alive(g_look_view) || pc == nullptr) return;
    ue::Rot r{};
    if (ue::call_ret(pc, L"GetControlRotation", {}, r)) g_look_yaw0 = r.yaw;
    // Who may cancel it: ResetLookOperation answers only to the object that asked for the turn [verified-live
    // 2026-12-09: a turn asked for as James was cancelled as James (answer 1); the game's own turn refused both
    // "nobody" and James]. The asker is not written anywhere we can read by name, but it listens for the turn's end:
    // the turn's handle (SHOperationEvents, the view part's LookOperation.OperationEvents) has an OnFinished list, and
    // whoever is on it is asked with.
    bool done = false; int tried = 0; std::string who = "nobody";
    auto try_as = [&](API::UObject* o) { bool ok = false; ++tried; if (ue::call_ret(g_look_view, L"ResetLookOperation", {ue::Arg(o)}, ok) && ok) { done = true; who = ue::name_of(o); } };
    if (auto* lo = ue::prop<uint8_t>(g_look_view, L"LookOperation")) {
        API::UObject* ev = *(API::UObject**)(lo + settings::LOOK_OPERATION_EVENTS_OFFSET);
        if (ue::alive(ev)) {
            // the handle is made INSIDE whoever asked: its outer is the asker [verified-live 2026-12-09: asked as James, the
            // handle sat in James; the street's own turn sat in WoodenDoorLFEvent_BP_C_1 and had no listener at all]
            if (API::UObject* outer = ev->get_outer(); ue::alive(outer)) try_as(outer);
            struct Arr { uint8_t* data; int32_t num; int32_t max; };
            struct Bound { int32_t index; int32_t serial; uint64_t name; };
            const Arr* list = (const Arr*)((uint8_t*)ev + settings::OPERATION_EVENTS_ONFINISHED_OFFSET);
            auto* all = API::FUObjectArray::get();
            for (int32_t k = 0; !done && list->data != nullptr && k < list->num && k < 8; ++k) {
                const Bound* bd = (const Bound*)(list->data + (size_t)k * sizeof(Bound));
                if (bd->index <= 0 || all == nullptr || bd->index >= all->get_object_count()) continue;
                auto* item = all->get_item(bd->index);
                API::UObject* o = item != nullptr ? item->object : nullptr;
                if (ue::alive(o)) try_as(o);
            }
            if (!done) { if (say()) LOGI("%s firstperson: the turn's handle %s has %d listener(s)", TAG, ue::name_of(ev).c_str(), list->num); }
        } else if (say()) LOGI("%s firstperson: the turn left no handle on the view part (already over, or it never started)", TAG);
    }
    if (!done) try_as(API::get()->get_local_pawn(0));
    if (!done) try_as(nullptr);
    g_look_proof = settings::FIRST_PERSON_TURN_PROOF_S;
    if (say()) LOGI("%s firstperson: the turn %s (ResetLookOperation asked %d time(s); it answered yes to: %s)", TAG, done ? "CANCELLED" : "could NOT be cancelled", tried, who.c_str());
}

void tick_fast(float delta) { cancel_look_turn(delta); }

void tick(float delta) {
    tick_fast(delta);
    g_since += delta;
    if (g_since < settings::FIRST_PERSON_CHECK_S) return;
    const float dt = g_since;
    g_since = 0.0f;
    check_file(dt);
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* pc = API::get()->get_player_controller(0);
    if (pawn == nullptr || pc == nullptr) { g_real = false; g_player_view = false; return; }
    hook_look_turns();
    API::UObject* vt = nullptr;
    if (!ue::call_ret(pc, L"GetViewTarget", {}, vt)) return;
    auto* exec_cls = ue::find_class(L"Class /Script/SHProto.SHCameraAnimationExecutive");
    const bool by_exec = vt != nullptr && exec_cls != nullptr && vt != pawn && vt->is_a(exec_cls);
    g_real = vt != nullptr && vt != pawn && !by_exec;
    g_player_view = vt != nullptr && vt == pawn;
    {
        std::string n = ue::name_of(vt);
        const size_t dot = n.rfind('.');
        g_holder = dot == std::string::npos ? n : n.substr(dot + 1);
    }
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
