// ammocounter.cpp -- see ammocounter.h
#include "ammocounter.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

#include "ammo.h"
#include "bridge.h"
#include "buttons.h"
#include "common.h"
#include "controllers.h"
#include "gun.h"
#include "newgun.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::ammocounter {

namespace {
API::UObject* g_comp = nullptr;      // our WidgetComponent on the right controller
API::UObject* g_widget = nullptr;    // the game's own ammo read-out, a second copy of it
API::UObject* g_pawn = nullptr;      // the pawn the copy was made for
bool g_shown = false;
float g_file_in = 0.0f, g_retry_in = 0.0f;
int g_said = 0;
// on, then where it sits on the right controller: forward, right, up (cm), pitch, yaw, roll (degrees), size, brightness
constexpr int NV = 9;
float g_v[NV] = {1.0f, settings::AMMO_COUNTER_LOC[0], settings::AMMO_COUNTER_LOC[1], settings::AMMO_COUNTER_LOC[2],
                settings::AMMO_COUNTER_ROT[0], settings::AMMO_COUNTER_ROT[1], settings::AMMO_COUNTER_ROT[2], settings::AMMO_COUNTER_SCALE, settings::AMMO_COUNTER_BRIGHTNESS};
bool g_placed = false;
float g_further_right = 0.0f;        // cm, for a gun of ours that would hide the counter (newgun_impl.h's table)
API::UObject* g_gun = nullptr;       // what the read-out last showed: the gun, its rounds, the rounds carried
int g_rounds = -2, g_carried = -2;
float g_again_in = 0.0f;

void say(const char* line) {
    if (g_said >= 30) return;
    ++g_said;
    LOGI("%s ammo counter: %s", TAG, line);
}

// sh2vr_ammocounter.txt in the profile: `on forward right up pitch yaw roll size brightness`, read every 2 s (tuned while the game runs)
void read_file() {
    float v[NV] = {1.0f, settings::AMMO_COUNTER_LOC[0], settings::AMMO_COUNTER_LOC[1], settings::AMMO_COUNTER_LOC[2],
                   settings::AMMO_COUNTER_ROT[0], settings::AMMO_COUNTER_ROT[1], settings::AMMO_COUNTER_ROT[2], settings::AMMO_COUNTER_SCALE, settings::AMMO_COUNTER_BRIGHTNESS};
    const std::wstring p = appdata_dir() + L"/" + settings::PROFILE_DIR + L"/sh2vr_ammocounter.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        float r[NV] = {};
        const int n = fscanf_s(f, "%f %f %f %f %f %f %f %f %f", &r[0], &r[1], &r[2], &r[3], &r[4], &r[5], &r[6], &r[7], &r[8]);
        fclose(f);
        for (int k = 0; k < n && k < NV; ++k) v[k] = r[k];
    }
    bool changed = false;
    for (int k = 0; k < NV; ++k) { if (std::fabs(v[k] - g_v[k]) > 0.0005f) changed = true; g_v[k] = v[k]; }
    if (changed) {
        g_placed = false;
        LOGI("%s ammo counter: %s, at %.1f forward %.1f right %.1f up cm, turned %.0f %.0f %.0f, size %.3f, brightness %.1f", TAG, g_v[0] >= 0.5f ? "on" : "OFF", g_v[1], g_v[2], g_v[3], g_v[4], g_v[5], g_v[6], g_v[7], g_v[8]);
    }
}

void drop() {
    if (ue::alive(g_comp)) ue::call(g_comp, L"K2_DestroyComponent", {g_comp});
    g_comp = nullptr; g_widget = nullptr; g_shown = false; g_placed = false; g_gun = nullptr;
}

bool make(API::UObject* pawn) {
    API::UObject* ctrl = controllers::find(controllers::RIGHT);
    auto* comp_cls = ue::find_class(L"Class /Script/UMG.WidgetComponent");
    auto* widget_cls = ue::find_class(settings::AMMO_WIDGET_CLASS);
    API::UObject* lib = ue::cdo(L"Class /Script/UMG.WidgetBlueprintLibrary");
    API::UObject* pc = (API::UObject*)API::get()->get_player_controller(0);
    API::UObject* owner = nullptr;
    if (ctrl != nullptr) ue::call_ret(ctrl, L"GetOwner", {}, owner);
    if (ctrl == nullptr || owner == nullptr || comp_cls == nullptr || widget_cls == nullptr || lib == nullptr || pc == nullptr) {
        char line[160];
        std::snprintf(line, sizeof line, "not made yet: controller %d, its actor %d, the component class %d, the game's ammo widget class %d, the widget library %d, the player controller %d",
                      ctrl != nullptr, owner != nullptr, comp_cls != nullptr, widget_cls != nullptr, lib != nullptr, pc != nullptr);
        say(line);
        return false;
    }
    API::UObject* widget = nullptr;
    if (!ue::call_ret(lib, L"Create", {pawn, (API::UObject*)widget_cls, pc}, widget) || widget == nullptr) { say("the game would not make a copy of its ammo read-out"); return false; }
    ue::Transform t;
    API::UObject* comp = nullptr;
    if (!ue::call_ret(owner, L"AddComponentByClass", {(API::UObject*)comp_cls, true, t, false}, comp) || comp == nullptr) { say("the widget component could not be added"); return false; }
    bool attached = false;
    ue::call_ret(comp, L"K2_AttachTo", {ctrl, ue::name(L""), (int32_t)0, false}, attached);
    ue::call(comp, L"SetCollisionEnabled", {(int32_t)0});
    ue::call(comp, L"SetDrawAtDesiredSize", {true});
    ue::call(comp, L"SetTwoSided", {true});
    ue::call(comp, L"SetCastShadow", {false});
    ue::call(comp, L"SetWidget", {widget});
    // A copy made this way is not the HUD's: nobody told it whose it is (its OwnerCharacterPlay is empty and it draws
    // nothing), and it hides itself NotificationTime (2 s) after each change. Both set here [verified-live 2026-12-04:
    // with the owner set and the event below called it showed "10 | 42"; with the time raised it stayed].
    if (auto** owner_of = ue::prop<API::UObject*>(widget, L"OwnerCharacterPlay")) *owner_of = pawn;
    if (float* hide_after = ue::prop<float>(widget, L"NotificationTime")) *hide_after = settings::AMMO_WIDGET_NEVER_HIDES_S;
    g_comp = comp; g_widget = widget; g_pawn = pawn; g_placed = false; g_shown = true;
    LOGI("%s ammo counter: made: the game's own read-out (%s) on the right controller", TAG, ue::name_of(widget).c_str());
    return true;
}

void place() {
    if (g_placed || g_comp == nullptr) return;
    ue::call(g_comp, L"K2_SetRelativeLocationAndRotation", {ue::Vec3{g_v[1], g_v[2] + g_further_right, g_v[3]}, ue::Rot{g_v[4], g_v[5], g_v[6]}, false});
    ue::call(g_comp, L"SetRelativeScale3D", {ue::Vec3{g_v[7], g_v[7], g_v[7]}});
    ue::call(g_comp, L"SetTintColorAndOpacity", {ue::Color{g_v[8], g_v[8], g_v[8], 1.0f}});
    g_placed = true;
}

// F-598 (2026-12-25): the HUD's own flat read-out, away while a gun of ours is in the hand
ue::Held g_flat;
bool g_flat_away = false;
float g_flat_look_in = 0.0f;
void flat_tick(float delta) {
    if (!settings::FLAT_COUNTER_HIDDEN_WITH_OURS) return;
    if (g_flat.o != nullptr && !ue::valid(g_flat.get())) { g_flat.set(nullptr); g_flat_away = false; g_flat_look_in = 0.0f; }   // a new HUD: a new one, shown as the game likes
    const bool away = newgun::in_hand();
    if (away == g_flat_away && (g_flat.o != nullptr || !away)) return;
    if (g_flat.o == nullptr) {
        if ((g_flat_look_in -= delta) > 0.0f) return;
        g_flat_look_in = settings::FLAT_COUNTER_LOOK_S;
        auto* cls = ue::find_class(settings::AMMO_WIDGET_CLASS);
        if (cls == nullptr) return;
        for (auto* w : cls->get_objects_matching(false)) {
            const std::string name = ue::alive(w) ? ue::name_of(w) : std::string();
            // the living HUD's own: not our copy, not the pattern in the game's files every new HUD is made from
            if (w != g_widget && name.find("/Engine/Transient") != std::string::npos && name.find("WidgetTree") != std::string::npos && ue::valid(w)) g_flat.set(w);
        }
        if (g_flat.o == nullptr) return;
    }
    g_flat_away = away;
    ue::call(g_flat.o, L"SetVisibility", {(int32_t)(away ? settings::SLATE_COLLAPSED : settings::AMMO_WIDGET_VISIBLE)});
    static int said = 0;
    if (said++ < 12) LOGI("%s ammo counter: the game's flat read-out %s", TAG, away ? "taken away: it does not know the gun of ours in hand" : "is the game's again");
}
} // namespace

void tick(float delta) {
    if (!settings::AMMO_COUNTER_ON) return;
    flat_tick(delta);
    g_file_in -= delta;
    if (g_file_in <= 0.0f) { g_file_in = 2.0f; read_file(); }
    API::UObject* pawn = gun::pawn();
    if (pawn == nullptr) { g_comp = nullptr; g_widget = nullptr; g_pawn = nullptr; g_shown = false; return; }   // the level took them with it
    if (g_comp != nullptr && (!ue::alive(g_comp) || !ue::alive(g_widget) || pawn != g_pawn)) drop();

    // a gun in the hand, in play (no menu, no cutscene: the pack says when the hands are hidden)
    const bool want = g_v[0] >= 0.5f && gun::equipped() != nullptr && !buttons::menu_open() && !bridge::hands_hidden();
    if (want && g_comp == nullptr) {
        g_retry_in -= delta;
        if (g_retry_in > 0.0f) return;
        g_retry_in = 2.0f;
        if (!make(pawn)) return;
    }
    if (g_comp == nullptr) return;
    if (want != g_shown) {
        g_shown = want;
        ue::call(g_comp, L"SetVisibility", {want, false});
        ue::call(g_comp, L"SetHiddenInGame", {!want, false});
    }
    if (!want) return;
    if (const float r = newgun::counter_right_cm(); r != g_further_right) { g_further_right = r; g_placed = false; }
    place();
    // The copy is not listening to the game (the HUD's own one is bound by the HUD): its numbers are refreshed by
    // the game's own event whenever the gun, its rounds or the rounds carried change, and once a second besides
    API::UObject* w = gun::equipped();
    const bool ours = newgun::in_hand();   // b178: a gun of ours has its own count; the game's read-out would show the pistol's or the shotgun's
    const int rounds = ammo::rounds(w), carried = ours ? newgun::carried_in_hand() : ammo::carried(w);
    g_again_in -= delta;
    const bool changed = w != g_gun || rounds != g_rounds || carried != g_carried;
    if (changed || g_again_in <= 0.0f) {
        g_gun = w; g_rounds = rounds; g_carried = carried; g_again_in = 1.0f;
        auto** combat = ue::prop<API::UObject*>(pawn, L"Combat");
        auto* wm_cls = ue::find_class(settings::WEAPON_MANAGER_CLASS);
        API::UObject* wm = nullptr;
        if (combat != nullptr && *combat != nullptr && wm_cls != nullptr && ue::call_ret(*combat, L"FindSubcomponentByClass", {(API::UObject*)wm_cls}, wm) && ue::alive(wm))
            ue::call(g_widget, L"ProcessEquippedWeaponModifiedEvent", {wm});
        // an empty gun's 0 is painted red by an animation of the read-out; the HUD's own gets its white back when it shows itself anew,
        // our copy never hides and so stayed red for every gun after it (SH2-041, 2026-12-25)
        for (const auto& [field, n] : {std::pair{L"NotificationText_CurrentAmmo", rounds}, std::pair{L"NotificationText_InventoryAmmo", carried}})
            if (auto** text = ue::prop<API::UObject*>(g_widget, field); n > 0 && text != nullptr && ue::alive(*text)) ue::call(*text, L"SetColorAndOpacity", {ue::Color{}});
        if (ours) {   // after the game's own refresh, over its two numbers (the read-out's own text fields)
            auto** now = ue::prop<API::UObject*>(g_widget, L"NotificationText_CurrentAmmo");
            auto** kept = ue::prop<API::UObject*>(g_widget, L"NotificationText_InventoryAmmo");
            const bool ok = now != nullptr && kept != nullptr && ue::alive(*now) && ue::alive(*kept) && ue::set_number_text(*now, rounds) && ue::set_number_text(*kept, carried);
            static int said = 0;
            if (said < 12 && (changed || !ok)) { ++said; LOGI("%s ammo counter: %s in hand: its own numbers %d | %d %s", TAG, newgun::name_in_hand(), rounds, carried, ok ? "shown" : "could NOT be shown"); }
        }
    }
}

} // namespace sh2vr::ammocounter
