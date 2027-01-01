// meleesound.cpp -- see meleesound.h. [compile-verified 2026-12-05] until it has run.
// Which step runs last (PROTOCOL §11): the notify's ProcessNotify is where the sound is asked for; the hook runs before
// it, so a refused call never reaches Wwise. Proof of effect: the report line counts calls seen, refused and passed.
#include "meleesound.h"

#include <atomic>
#include <cctype>
#include <mutex>
#include <set>
#include <string>

#include "common.h"
#include "meleesound_rule.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::meleesound {

namespace {
std::atomic<bool> g_melee{false};    // James in a melee attack now or a moment ago (set in tick, read in the hook)
float g_since = 0.0f, g_after = 99.0f, g_report = 0.0f;
bool g_hooked = false, g_hook_failed = false;
std::atomic<int> g_calls{0}, g_refused{0}, g_passed_in_melee{0}, g_put_back{0};
std::set<std::string> g_heard;       // event names heard during melee (logged once each)
int g_said = 0;
std::mutex g_mu;                     // the hook may be called off the game thread (notifies of parallel animation)


// 2027-01-01 (SH2-232): the event was asked of a field `AudioEvent`, which the notify does not have (it is a PARAMETER of
// ProcessNotify); the blueprint notify's own field is `Event`. So every name read "(no AudioEvent)" and nothing was ever
// refused (every kept log: "in melee 0 refused") [measured 2027-01-01, the connector]. Which are refused: meleesound_rule.h.
std::set<std::string> g_refused_names;
// HOW a sound is refused (b245). Up to b244 the hook answered "do not run the function": the game died at the first
// refused sound, an access violation in its script machine [measured 2027-01-01 04:22:10, b244, pretend headset: the
// log's last line is the first "refused", crash folder UECC-...4A2F91]. ProcessNotify is called from the notify's own
// blueprint, and the function itself is what reads its arguments out of the script: skipped, the script goes on in the
// middle of them. So the function always runs. Refusing = the notify's `Event` field is emptied BEFORE it runs (the
// blueprint hands that field over as the sound to play) and put back right AFTER it. Which step runs last: the
// blueprint reads the field inside the function's own argument reading, after this pre-hook; nothing else writes it.
thread_local API::UObject** t_slot = nullptr;
thread_local API::UObject* t_kept = nullptr;
bool on_process_notify_pre(API::UFunction*, API::UObject* notify, void*, void*) {
    ++g_calls;
    if (notify == nullptr) return true;
    const std::string who = ue::name_of(notify);
    const bool attack_anim = meleesound_rule::james_attack_animation(who);
    const bool in_attack = g_melee.load();
    if (!attack_anim && !in_attack) return true;
    auto** ev = ue::prop<API::UObject*>(notify, L"Event");
    const std::string name = (ev != nullptr && *ev != nullptr) ? ue::name_of(*ev) : std::string("(no event)");
    if (settings::MELEE_WHOOSH_MUTED && ev != nullptr && *ev != nullptr && t_slot == nullptr && meleesound_rule::refuse(who, name, in_attack)) {
        t_slot = ev; t_kept = *ev; *ev = nullptr;   // put back in on_process_notify_post
        const int n = ++g_refused;
        std::lock_guard<std::mutex> lk(g_mu);
        if (g_refused_names.size() < 60 && g_refused_names.insert(name).second && g_said++ < settings::MELEE_SOUND_LOG_MAX)
            LOGI("%s meleesound: refused %s (%s; %d refused so far)", TAG, name.c_str(), attack_anim ? "a sound of James's own attack animation" : "a swing's whoosh while he attacks", n);
        return true;
    }
    ++g_passed_in_melee;
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_heard.size() < 60 && g_heard.insert(name).second && g_said++ < settings::MELEE_SOUND_LOG_MAX)
        LOGI("%s meleesound: heard during a melee attack, kept: %s (notify %s)", TAG, name.c_str(), who.c_str());
    return true;
}
void on_process_notify_post(API::UFunction*, API::UObject*, void*, void*) {
    if (t_slot != nullptr) { *t_slot = t_kept; t_slot = nullptr; t_kept = nullptr; ++g_put_back; }
}

void hook() {
    if (g_hooked || g_hook_failed) return;
    auto* cls = ue::find_class(L"Class /Script/SHProto.AnimNotify_SHAkEvent");
    if (cls == nullptr) return;   // looked for again at the next check
    auto* fn = cls->find_function(L"ProcessNotify");
    g_hooked = fn != nullptr && fn->hook_ptr(on_process_notify_pre, on_process_notify_post);
    g_hook_failed = !g_hooked;
    LOGI("%s meleesound: hook on AnimNotify_SHAkEvent::ProcessNotify %s", TAG, g_hooked ? "set" : (fn == nullptr ? "NOT set (no such function)" : "FAILED"));
}
} // namespace

void tick(float delta) {
    if (!settings::MELEE_SOUND_ON) return;
    g_since += delta;
    g_after += delta;
    g_report += delta;
    if (g_since < settings::MELEE_SOUND_CHECK_S) return;
    g_since = 0.0f;
    hook();
    API::UObject* pawn = API::get()->get_local_pawn(0);
    auto** c = pawn != nullptr ? ue::prop<API::UObject*>(pawn, L"Combat") : nullptr;
    uint8_t mode = 255;
    if (c != nullptr && *c != nullptr && ue::call_ret(*c, L"GetCombatInputMode", {}, mode) &&
        (mode == settings::COMBAT_MODE_MELEE_ATTACK || mode == settings::COMBAT_MODE_MELEE_COMBO_READY))
        g_after = 0.0f;
    g_melee.store(g_after <= settings::MELEE_WHOOSH_AFTER_S);
    if (g_report >= settings::MELEE_SOUND_REPORT_S && g_hooked) {
        g_report = 0.0f;
        static int last = -1;
        const int calls = g_calls.load();
        std::lock_guard<std::mutex> lk(g_mu);
        if (calls != last && g_said++ < settings::MELEE_SOUND_LOG_MAX)
            LOGI("%s meleesound: report: the game's sound notify seen %d time(s) through its function; %d refused (their event put back %d time(s)), %d kept in melee", TAG, calls, g_refused.load(), g_put_back.load(), g_passed_in_melee.load());
        last = calls;
    }
}

} // namespace sh2vr::meleesound
