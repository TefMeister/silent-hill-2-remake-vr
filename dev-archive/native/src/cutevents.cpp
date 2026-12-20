// cutevents.cpp -- the cutscene player's own events (camera cut, play, pause, stop, finished, the skip's fade), hooked.
// Split move-only from cutscreen.cpp on 2026-12-20 (tag pre-split-2026-12-20); see cutscreen.h.
#include "cutscreen.h"
#include "cutscreen_internal.h"

#include <string>

#include "settings.h"
#include "ue.h"

namespace sh2vr::cutscreen {

// ---- b119 (SH2-078): the cutscene player's own events --------------------------------------------------------------
// ACutscenePlayer binds its own native handlers to its sequence player's events with AddDynamic (the exe names them:
// "&ACutscenePlayer::OnLevelSequenceCameraCut", ...Play, ...Pause, ...Stop, ...Finished; and the skip widget's
// "&UCutsceneSkipWidget::OnSkipedFadeOutAnim") [inferred-static 2026-12-19, the exe's strings]. A dynamic delegate calls
// its handlers through ProcessEvent, so UEVR's function hook sees each one on the game thread, in the tick where it
// happens, before that frame is drawn. The hooks only set black and note the time; the switch itself stays in tick()
// and on our own thread (setting the flat screen from the game thread killed the game, 2026-11-12).
struct Ev { const wchar_t* cls; const wchar_t* fn; const char* say; };
const Ev EVENTS[] = {
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequenceCameraCut", "camera cut"},
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequencePlay", "play"},
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequencePause", "pause"},
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequenceStop", "stop"},
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequenceFinished", "finished"},
    {L"Class /Script/Cutscenes.CutsceneSkipWidget", L"OnSkipedFadeOutAnim", "the skip's fade-out ended"},
};
constexpr size_t N_EVENTS = sizeof(EVENTS) / sizeof(EVENTS[0]);
bool g_ev_hooked[N_EVENTS] = {};
int g_ev_tries = 0, g_ev_said = 0;
bool g_ev_start_black = false;   // a camera cut put the picture black and waits for the flat screen (tick: Fade::StartBlack)
bool g_ev_freeze = false;        // b122: a camera cut pinned the view on the last gameplay frame (tick: Fade::Freeze)
bool g_ev_end_black = false;     // Stop / Finished / the skip put it black while flat (tick: Fade::Early)
bool g_ev_now = false;           // something happened: the next tick looks at once, not after CUTSCENE_CHECK_S
bool g_ev_stopped = false;       // Stop / Finished came: a frozen sequence is not to be played on
bool g_ev_goes_on = false;       // a cutscene camera cut or a play while flat: a black before an end is lifted (the cutscene goes on: a sequence after a sequence)
API::UObject* g_ev_player = nullptr;   // the cutscene player of the last camera cut (for the pause switch)
double g_ev_clock = 0.0;               // seconds since the plugin started looking (the event lines' own clock)

bool manual_fade(float amount) {
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    if (cm == nullptr || !ue::alive(*cm)) return false;
    // SetManualCameraFade(FadeAmount, Color, bFadeAudio): set now, no animation, held until the next StartCameraFade.
    // b122: it writes the amount the view reads each frame, so it also works with the world paused (the engine's own
    // timed fade is moved on by the camera update, which a paused world skips [inferred, UE 5.1 source])
    return ue::call(*cm, L"SetManualCameraFade", {ue::Arg(amount), ue::Arg(ue::Color{0.0f, 0.0f, 0.0f, 1.0f}), ue::Arg(false)});
}
bool manual_black() { return manual_fade(1.0f); }

// The first parameter of a hooked function called through ProcessEvent. The hook is handed the FFrame (UE5: the
// FOutputDevice part 0x10, Node 0x10, Object 0x18, Code 0x20, Locals 0x28), and Locals holds the parameters. Node and
// Object are checked against what the hook was handed, so a different layout reads nothing rather than garbage.
API::UObject* first_object_param(API::UFunction* fn, API::UObject* obj, void* frame) {
    if (frame == nullptr) return nullptr;
    auto* f = static_cast<uint8_t*>(frame);
    if (*reinterpret_cast<void**>(f + 0x10) != (void*)fn || *reinterpret_cast<void**>(f + 0x18) != (void*)obj) return nullptr;
    uint8_t* locals = *reinterpret_cast<uint8_t**>(f + 0x28);
    if (locals == nullptr) return nullptr;
    API::UObject* o = *reinterpret_cast<API::UObject**>(locals);
    return ue::alive(o) ? o : nullptr;
}

size_t event_index(API::UFunction* fn) {
    for (size_t k = 0; k < N_EVENTS; ++k) {
        auto* cls = ue::find_class(EVENTS[k].cls);
        if (cls != nullptr && cls->find_function(EVENTS[k].fn) == fn) return k;
    }
    return N_EVENTS;
}

bool on_event_pre(API::UFunction* fn, API::UObject* obj, void* frame, void*) {
    const size_t k = event_index(fn);
    if (k >= N_EVENTS) return true;
    g_ev_now = true;
    std::string extra;
    if (k == 0) {   // the camera cut: black at once when it cuts to a camera that is not James's, and the flat screen is not on yet
        API::UObject* cam = first_object_param(fn, obj, frame);
        API::UObject* owner = nullptr;
        if (cam != nullptr) ue::call_ret(cam, L"GetOwner", {}, owner);
        API::UObject* pawn = API::get()->get_local_pawn(0);
        const bool cine = cam != nullptr && owner != nullptr && owner != pawn;
        extra = cam == nullptr ? " (the camera could not be read: nothing done)" : (" to " + ue::name_of(owner != nullptr ? owner : cam) + (cine ? "" : " (James: nothing done)"));
        if (cine && g_flat) g_ev_goes_on = true;
        if (cine && !g_flat && !g_ev_start_black && !g_ev_freeze && g_fade != Fade::Freeze && fade_wanted() && !dev_forced()) {
            if (g_fade == Fade::Idle && lastframe_wanted() != 0 && freeze_begin(owner)) {   // b123: only from idle   // b122: the last gameplay frame, frozen
                g_ev_freeze = true;
                g_ev_player = obj;
                extra += ": THE LAST GAMEPLAY FRAME HELD, a fade to black over it follows";
            } else if (manual_black()) {
                g_ev_start_black = true;
                g_ev_player = obj;
                extra += ": BLACK NOW, the flat screen follows";
            }
        }
    } else if (k == 1) {
        if (g_flat) g_ev_goes_on = true;
    } else if (k == 3 || k == 4 || k == 5) {
        if (k != 5) g_ev_stopped = true;   // a frozen sequence is not played on after this
        if (g_flat && !g_ev_end_black && g_fade != Fade::Holding && g_fade != Fade::ToBlack && fade_wanted() && manual_black()) {
            g_ev_end_black = true;   // the last frame, a stop or a skip, while flat: black at once
            extra = ": BLACK NOW, the flat screen goes off in it";
        }
    }
    if (g_ev_said < 200) { ++g_ev_said; LOGI("%s cutevent: %.2f s, %s (%s)%s | the game's flag %d | ours %d", TAG, g_ev_clock, EVENTS[k].say, ue::name_of(obj).c_str(), extra.c_str(), in_cutscene() ? 1 : 0, g_flat ? 1 : 0); }
    return true;   // the game's own handler runs as always
}

// b122: after the game's own camera-cut handler. If it handed the view to the cutscene's camera again while the last
// gameplay frame is to be held, the view goes back to James before this frame is drawn (else one cutscene frame shows).
void on_event_post(API::UFunction* fn, API::UObject*, void*, void*) {
    const size_t k = event_index(fn);
    // b124: the game's own handler of a stop, the finish or a skip may lift the black we set just before it (pre)
    if ((k == 3 || k == 4 || k == 5) && (g_ev_end_black || g_fade == Fade::Early || g_fade == Fade::Holding)) { manual_black(); return; }
    if (!g_ev_freeze || k != 0) return;
    API::UObject* pc = API::get()->get_player_controller(0);
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* vt = nullptr;
    if (pc == nullptr || pawn == nullptr || !ue::call_ret(pc, L"GetViewTarget", {}, vt) || vt == pawn) return;
    const bool v = view_to(pawn);
    if (fz_say()) LOGI("%s cutfreeze: the game's own camera-cut handler gave the view to %s: back to James (%s)", TAG, ue::name_of(vt).c_str(), v ? "made" : "REFUSED");
}

void hook_events() {
    if (!settings::CUTSCENE_EVENTS || g_ev_tries >= 600) return;   // looked for once a check for a minute, then left
    bool all = true;
    for (size_t k = 0; k < N_EVENTS; ++k) {
        if (g_ev_hooked[k]) continue;
        auto* cls = ue::find_class(EVENTS[k].cls);
        auto* fn = cls != nullptr ? cls->find_function(EVENTS[k].fn) : nullptr;
        if (fn == nullptr) { all = false; continue; }
        g_ev_hooked[k] = fn->hook_ptr(on_event_pre, on_event_post);
        LOGI("%s cutevent: hook on %ls::%ls %s", TAG, EVENTS[k].cls, EVENTS[k].fn, g_ev_hooked[k] ? "set" : "FAILED");
        if (!g_ev_hooked[k]) g_ev_tries = 600;   // a refused hook is not retried
        all = all && g_ev_hooked[k];
    }
    if (!all && ++g_ev_tries == 600) LOGW("%s cutevent: not every cutscene event could be hooked (see the lines above): the 0.1 s look does those", TAG);
}

} // namespace sh2vr::cutscreen
