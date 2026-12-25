// moveweapon.cpp -- see moveweapon.h. [compile-verified 2026-12-25] until it has run.
// Which step runs last (PROTOCOL 11): the renderer reads the visible switch when it draws, after this tick; ik.cpp's hiding of
// the arms reaches the weapon only while it hangs on them, and by then it does not. Every switch is read back in the log.
#include "moveweapon.h"

#include <windows.h>

#include <string>

#include "bridge.h"
#include "common.h"
#include "gun.h"
#include "ik.h"
#include "movehold.h"
#include "settings.h"
#include "settings_play.h"
#include "traversalview.h"
#include "ue.h"

namespace sh2vr::moveweapon {

namespace {
MoveHold g_hold{settings::MOVEWEAPON_BACK_S};
bool g_move = false;            // the last word sent to the pack
bool g_on = true;               // this move is done the new way (the off file was not there at its start)
API::UObject* g_mesh = nullptr; // the weapon's visible part, as this move found it
bool g_put_off = false;         // its visible switch is off by our hand
int g_said = 0, g_switched = 0;
bool say() { return g_said < settings::MOVEWEAPON_LOG_MAX && ++g_said > 0; }

bool flag(API::UObject* o, const wchar_t* name, bool if_unread) {
    if (!ue::alive(o)) return if_unread;
    auto* p = o->get_class()->find_property(name);
    return p == nullptr ? if_unread : static_cast<API::FBoolProperty*>(p)->get_value_from_object(o);
}
void show(API::UObject* mesh, bool on) {   // with all that hangs on it, as ik.cpp does when the arms come back
    ue::call(mesh, L"SetVisibility", {on, true});
    g_put_off = !on;
    ++g_switched;
}
void describe(const char* when) {
    if (!say()) return;
    API::UObject* actor = gun::held();
    if (actor == nullptr) { LOGI("%s moveweapon: %s: nothing in hand", TAG, when); return; }
    API::UObject* root = nullptr; API::UObject* at = nullptr;
    ue::call_ret(actor, L"K2_GetRootComponent", {}, root);
    if (auto** p = ue::prop<API::UObject*>(gun::mesh(actor), L"AttachParent")) at = *p;
    LOGI("%s moveweapon: %s: %s hangs on %s%s; its visible switch %d, hidden in the game %d, its actor hidden by the game %d", TAG, when,
         ue::name_of((API::UObject*)actor->get_class()).c_str(), at == nullptr ? "nothing" : ue::name_of(at).c_str(),
         at != nullptr && at == root ? " (its own place in James's hand)" : ik::holds(gun::mesh(actor)) ? " (the VR arms)" : "",
         flag(gun::mesh(actor), L"bVisible", false) ? 1 : 0, flag(gun::mesh(actor), L"bHiddenInGame", false) ? 1 : 0, flag(actor, L"bHidden", false) ? 1 : 0);
}
} // namespace

bool away() { return g_move && g_on; }
bool busy() { return g_on && (g_move || g_hold.managing); }

void tick(float delta) {
    if (!settings::MOVEWEAPON_ON) return;
    const bool in_move = traversalview::own_body();
    if (in_move != g_move) {
        if (in_move) {
            const bool on = GetFileAttributesW((appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::MOVEWEAPON_OFF_FILE).c_str()) == INVALID_FILE_ATTRIBUTES;
            if (on != g_on) LOGI("%s moveweapon: %s", TAG, on ? "on again" : "OFF (its off file is there): the weapon goes away with the VR arms in a move, the b196 way");
            g_on = on; g_mesh = nullptr; g_put_off = false; g_switched = 0;
        }
        g_move = in_move;
        if (g_on) {
            bridge::tell_lua("sh2vr_move", in_move ? "1" : "0");   // the pack hangs the weapon home / back in this same call
            describe(in_move ? "a move begins" : "the move is over");
        }
    }
    if (!g_on || (!g_move && !g_hold.managing)) return;
    API::UObject* mesh = gun::mesh(gun::held());
    if (mesh != g_mesh) {   // put away, drawn or destroyed on the way: the one we had switched off is given back as it was
        if (g_put_off && ue::alive(g_mesh)) show(g_mesh, true);
        g_mesh = mesh; g_put_off = false;
    }
    if (mesh == nullptr) { if (!g_move) g_hold.managing = false; return; }
    const bool arms_shown = !traversalview::arms_hidden() && !bridge::hands_hidden();
    const MoveHold::Do what = g_hold.look(g_move, traversalview::body_drawn(), ik::holds(mesh), arms_shown, flag(mesh, L"bVisible", true), delta);
    if (what != MoveHold::Do::NOTHING) {
        const bool on = what == MoveHold::Do::SHOW;
        show(mesh, on);
        if (say()) LOGI("%s moveweapon: %s: the weapon %s (read back: visible %d; switched %d time(s) this move)", TAG, g_move ? "in the move" : "after the move", on ? "SHOWN" : "hidden", flag(mesh, L"bVisible", !on) ? 1 : 0, g_switched);
    }
    if (!g_move && !g_hold.managing) {
        if (g_hold.timed_out) LOGW("%s moveweapon: %.1f s after the move the weapon is still not on the VR arms: shown where it is", TAG, g_hold.after_s);
        else if (say()) LOGI("%s moveweapon: the weapon is back on the VR arms %.2f s after the move", TAG, g_hold.after_s);
    }
}

} // namespace sh2vr::moveweapon
