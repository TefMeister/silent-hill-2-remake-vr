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
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::meleesound {

namespace {
std::atomic<bool> g_melee{false};    // James in a melee attack now or a moment ago (set in tick, read in the hook)
float g_since = 0.0f, g_after = 99.0f, g_report = 0.0f;
bool g_hooked = false, g_hook_failed = false;
std::atomic<int> g_calls{0}, g_refused{0}, g_passed_in_melee{0};
std::set<std::string> g_heard;       // event names heard during melee (logged once each)
int g_said = 0;
std::mutex g_mu;                     // the hook may be called off the game thread (notifies of parallel animation)

std::string lower(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }

bool is_whoosh(const std::string& name) {
    const std::string n = lower(name);
    for (const char* w : settings::MELEE_WHOOSH_WORDS) if (n.find(w) != std::string::npos) return true;
    return false;
}

bool on_process_notify_pre(API::UFunction*, API::UObject* notify, void*, void*) {
    ++g_calls;
    if (!g_melee.load()) return true;
    auto** ev = ue::prop<API::UObject*>(notify, L"AudioEvent");
    const std::string name = (ev != nullptr && *ev != nullptr) ? ue::name_of(*ev) : std::string("(no AudioEvent)");
    if (settings::MELEE_WHOOSH_MUTED && is_whoosh(name)) {
        const int n = ++g_refused;
        std::lock_guard<std::mutex> lk(g_mu);
        if (n <= settings::MELEE_SOUND_LOG_MAX && g_said++ < settings::MELEE_SOUND_LOG_MAX) LOGI("%s meleesound: refused %s (the swing's whoosh; %d so far)", TAG, name.c_str(), n);
        return false;
    }
    ++g_passed_in_melee;
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_heard.size() < 60 && g_heard.insert(name).second && g_said++ < settings::MELEE_SOUND_LOG_MAX)
        LOGI("%s meleesound: heard during a melee attack, kept: %s (notify %s)", TAG, name.c_str(), ue::name_of(notify).c_str());
    return true;
}

void hook() {
    if (g_hooked || g_hook_failed) return;
    auto* cls = ue::find_class(L"Class /Script/SHProto.AnimNotify_SHAkEvent");
    if (cls == nullptr) return;   // looked for again at the next check
    auto* fn = cls->find_function(L"ProcessNotify");
    g_hooked = fn != nullptr && fn->hook_ptr(on_process_notify_pre, nullptr);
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
            LOGI("%s meleesound: report: the game's sound notify seen %d time(s) through its function; in melee %d refused, %d kept", TAG, calls, g_refused.load(), g_passed_in_melee.load());
        last = calls;
    }
}

} // namespace sh2vr::meleesound
