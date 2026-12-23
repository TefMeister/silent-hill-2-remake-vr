// stuckreload.cpp -- see stuckreload.h (F-554). Asks the game ten times a second; the animation only while it says 14.
#include "stuckreload.h"

#include "common.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::stuckreload {
namespace {
StuckReload g_rule;
float g_since = 0.0f;
int g_ended = 0;

int mode_of(API::UObject* combat) {
    uint8_t mode = 255;
    return ue::call_ret(combat, L"GetCombatInputMode", {}, mode) ? mode : -1;
}

// a montage on James's body; "could not ask" counts as playing, so a doubt never ends anything
bool animating(API::UObject* pawn) {
    auto** mesh = ue::prop<API::UObject*>(pawn, L"Mesh");
    if (mesh == nullptr || !ue::alive(*mesh)) return true;
    auto** anim = ue::prop<API::UObject*>(*mesh, L"AnimScriptInstance");
    if (anim == nullptr || !ue::alive(*anim)) return true;
    API::UObject* montage = nullptr;
    if (!ue::call_ret(*anim, L"GetCurrentActiveMontage", {}, montage)) return true;
    return montage != nullptr;
}
} // namespace

void tick(float delta) {
    if (!settings::STUCK_RELOAD_ON) return;
    g_since += delta;
    if (g_since < settings::STUCK_RELOAD_CHECK_S) return;
    const float passed = g_since;
    g_since = 0.0f;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    auto** combat = pawn != nullptr ? ue::prop<API::UObject*>(pawn, L"Combat") : nullptr;
    if (combat == nullptr || !ue::alive(*combat)) { g_rule = StuckReload{}; return; }
    const bool reloading = mode_of(*combat) == settings::COMBAT_MODE_RANGED_RELOAD;
    if (!g_rule.look(reloading, reloading && animating(pawn), passed, settings::STUCK_RELOAD_S, settings::STUCK_RELOAD_TRIES)) return;
    const bool called = ue::call(*combat, L"InteruptCombat", {});
    const int after = mode_of(*combat);
    if (++g_ended <= settings::STUCK_RELOAD_LOG_MAX || after == settings::COMBAT_MODE_RANGED_RELOAD)
        LOGI("%s stuckreload: the game sat in its reload with nothing playing for %.1f s: InteruptCombat() %s, its combat mode 14 -> %d%s (#%d)", TAG,
             settings::STUCK_RELOAD_S, called ? "called" : "NOT FOUND", after, after == settings::COMBAT_MODE_RANGED_RELOAD ? " STILL STUCK" : "", g_ended);
}

} // namespace sh2vr::stuckreload
