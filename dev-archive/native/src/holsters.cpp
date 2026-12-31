// holsters.cpp -- the weapons live on the body (2026-10-29, Fable; Tefa's "full VR button and body layout",
// mod-ideas games/silent-hill-2-remake.md, and today: "right grip: hold a weapon; let go and it goes back to its holster").
//
// Spots, all measured from the HEADSET (the standing rule: never on the body's joints), turned with the head's yaw
// only, never its tilt:
//   right hip      -> right grip: the handgun
//   right shoulder -> right grip: the shotgun
//   left shoulder  -> right grip: the rifle
//   right back     -> right grip: the melee weapon (plank, pipe, chainsaw: whatever the game has equipped as melee);
//                     2026-12-04, Tefa: it was at the left hip until then
//   left hip       -> right grip: the healing item (2026-12-04, Tefa; the lower back until then): a tap = the drink,
//                     the grip held and the hand dragged out of the spot = the syringe; the older text follows.
//   (lower back, until 2026-12-04) -> right grip: the healing item (2026-10-31, Tefa: like RE8's and RE2's sub weapon): a press puts the
//                     gun away and takes the drink, a press again = the syringe, a third = put back; it stays without the
//                     grip; RT uses it (the game's healing action); a weapon spot puts it back and draws the gun
// The left grip (2026-10-31 13:00; the map moved 2026-11-15): the map at the LEFT BACK (settings MAP_SPOT; twohand.cpp holds it; the right grip too = both hands), nothing at the left hip (the ammo's: reload.cpp's pistol
// magazine, the pack's shotgun and rifle rounds), the flashlight on LT.
// b055 (2026-12-04): the flashlight at the LEFT SHOULDER for the left grip: a press there takes it in the left hand, a
// press there again puts it back (the light at the head, as before); LT switches it only in the hand or at the spot.
//
// How it works, every frame on the game thread:
//   - the right hand inside a spot: one short buzz on the way in;
//   - the right grip PRESSED (the real controller, input.h) inside a spot with the hands empty: the spot's weapon is
//     equipped through the game's own weapon manager (SHWeaponManageCmbSubcomp.RequestEquipWeapon(row, Instant),
//     proven live 2026-10-24 for "Pistol"), and the layer remembers "holding";
//   - the right grip pressed in a spot again: the spot's own weapon in hand goes back (the game's own unequip, the
//     function's name is a setting, read live 2026-10-29); another spot's weapon is swapped for this one. Letting go
//     of the grip does NOTHING to the weapon (2026-10-31, Tefa: the "hold to keep it" rule is removed);
//   - the right grip HELD away from every spot with a gun out = "show the ammo" (showing_ammo(); never the aim stance,
//     which the button layer and the pack's main.lua no longer ask for);
//   - at the start, and after a load, a weapon the game put in the hand with no grip held is put back once, so the
//     hands begin empty (logged).
// A desk test: F6 sent to the game window is a pretend right grip (pressed / let go), since the simulator has no grip;
// the simulator's right controller is moved into a spot first. Proved on the simulator 2026-10-29: the hand in the right
// hip spot (0 cm) + F6 drew the Pistol, F6 again put it back; the left hip drew the IronPipe and put it back
// [verified-live 2026-10-29, simulator, n=1 each]. Not yet: the real grip, the headset, the hands beginning empty path.

#include "holsters.h"
#include "newgun.h"
#include "sawnoff.h"
#include "rhbolt.h"

#include "fire.h"

#include <atomic>
#include <cctype>
#include <chrono>
#include <initializer_list>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>

#include "common.h"
#include "dangerdraw.h"
#include "emptywatch.h"
#include "controllers.h"
#include "cutscreen.h"
#include "gun.h"
#include "gungiven.h"
#include "gunname.h"
#include "holsterfile.h"
#include "flyhold.h"
#include "ammo.h"
#include "buttons.h"
#include "input.h"
#include "loadscreen.h"
#include "reload.h"
#include "settings.h"
#include "settings_play.h"
#include "torch.h"
#include "ue.h"

namespace sh2vr::holsters {


namespace {

struct Spot {
    const settings::HolsterSpot* def = nullptr;
    bool hand_in = false;
};
Spot g_spots[settings::HOLSTER_SPOT_COUNT];
bool g_holding = false;            // the right grip holds a weapon drawn from a spot
int g_holding_spot = -1;
int g_press_spot = -1;             // SH2-107: a press at a spot with two guns waits here: let go = the short one, held = the long one
float g_press_s = 0.0f;
bool g_started = false;            // the "hands begin empty" watch begun for this pawn
float g_play_s = 0.0f;             // since this pawn's first tick
EmptyWatch g_empty;                // after a load and after a put-away: a weapon nobody gripped for goes back (emptywatch.h)
API::UObject* g_pawn_seen = nullptr;
bool g_pretend_grip = false;       // F6
bool g_grip_was = false;
int g_logs = 0;
float g_status_in = 0.0f;
bool g_showing = false;           // the right grip held away from every spot with a gun out
int g_refusals_logged = 0;        // refused draws logged with the combat state

void say(const char* line) {
    if (g_logs >= settings::HOLSTER_LOG_MAX) return;
    ++g_logs;
    LOGI("%s holsters: %s", TAG, line);
}

// Everything here is measured in the HEADSET'S OWN TRACKING SPACE (UEVR's poses: metres, +X right, +Y up, -Z
// forward), not in the game's world: on the simulator the game's camera manager did not follow the headset (the
// camera location sat 1.5 m from the controllers, its rotation read 0,0,0) [measured 2026-10-29], and a spot built
// from it was never where the hand was. Head and hands from the same source agree everywhere.
struct TV { double x, y, z; };
TV rot_q(const UEVR_Quaternionf& q, TV v) {   // v turned by q: v + 2 * (q.xyz x (q.xyz x v + w v))
    const TV u{q.x, q.y, q.z};
    const TV t{u.y * v.z - u.z * v.y + q.w * v.x, u.z * v.x - u.x * v.z + q.w * v.y, u.x * v.y - u.y * v.x + q.w * v.z};
    return {v.x + 2.0 * (u.y * t.z - u.z * t.y), v.y + 2.0 * (u.z * t.x - u.x * t.z), v.z + 2.0 * (u.x * t.y - u.y * t.x)};
}
bool head_pose(TV& pos, UEVR_Quaternionf& rot) {
    UEVR_Vector3f p{};
    if (!flyhold::head_room(p, rot)) return false;   // 2026-12-22 (SH2-105): the real headset, or the kept one while the app's camera flies
    pos = {p.x, p.y, p.z};
    return true;
}
bool hand_pose(bool right, TV& pos) {
    const auto* vr = API::get()->param()->vr;
    if (vr == nullptr || !vr->is_hmd_active()) return false;
    UEVR_Vector3f p{};
    UEVR_Quaternionf q{};
    vr->get_grip_pose(right ? vr->get_right_controller_index() : vr->get_left_controller_index(), &p, &q);
    pos = {p.x, p.y, p.z};
    return true;
}
bool right_hand(TV& pos) { return hand_pose(true, pos); }
bool left_hand(TV& pos) { return hand_pose(false, pos); }
// the spot now, in tracking metres: from the head, along its yaw-only right / forward, and straight up
bool spot_tracking(const settings::HolsterSpot& s, TV& out) {
    TV h;
    UEVR_Quaternionf q;
    if (!head_pose(h, q)) return false;
    TV f = rot_q(q, {0, 0, -1});
    f.y = 0;
    const double len = std::sqrt(f.x * f.x + f.z * f.z);
    if (len < 1e-6) f = {0, 0, -1}; else { f.x /= len; f.z /= len; }
    const TV right{-f.z, 0, f.x};
    const double cm = 0.01;
    out = {h.x + right.x * s.right_cm * cm + f.x * s.forward_cm * cm,
           h.y + s.up_cm * cm,
           h.z + right.z * s.right_cm * cm + f.z * s.forward_cm * cm};
    return true;
}
double dist_cm(TV a, TV b) { return 100.0 * std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

API::UObject* weapon_manager() {
    auto** c = ue::prop<API::UObject*>(gun::pawn(), L"Combat");
    auto* cls = ue::find_class(settings::WEAPON_MANAGER_CLASS);
    API::UObject* sub = nullptr;
    if (c == nullptr || *c == nullptr || cls == nullptr || !ue::call_ret(*c, L"FindSubcomponentByClass", {(API::UObject*)cls}, sub)) return nullptr;
    return ue::alive(sub) ? sub : nullptr;
}

// the row to equip for a spot: the melee spot takes whatever melee weapon the game last had in hand
// (GetLastUsedMeleeWeapon, "IronPipe" on the prison-armory save, read live 2026-10-29)
bool row_for(API::UObject* wm, const settings::HolsterSpot& s, API::FName& out) {
    if (std::wstring_view(s.row) != settings::MELEE_ROW) { out = ue::name(s.row); return true; }
    API::FName n{};
    if (!ue::call_ret(wm, L"GetLastUsedMeleeWeapon", {}, n) || ue::is_none(n)) return false;
    out = n;
    return true;
}

bool equip(const settings::HolsterSpot& s, std::string& what) {
    API::UObject* wm = weapon_manager();
    if (wm == nullptr) { say("no weapon manager: cannot equip"); return false; }
    API::FName row{};
    if (!row_for(wm, s, row)) { say("the game has no melee weapon to draw"); return false; }
    what = narrow(ue::str(row));
    bool ok = false;
    return ue::call_ret(wm, L"RequestEquipWeapon", {row, true}, ok) && ok;
}

bool unequip() {
    API::UObject* wm = weapon_manager();
    if (wm == nullptr) { say("no weapon manager: cannot put the weapon back"); return false; }
    dangerdraw::before_away();   // SH2-117: an enemy near would have the game draw it again at once
    bool ok = false;
    return ue::call_ret(wm, settings::UNEQUIP_FN, {true}, ok) && ok;   // RequestUnequipWeapon(Instant) [read live 2026-10-29]
}

// the weapon manager's own name for what is in hand ("None" when empty)
std::string equipped_name(API::UObject* wm) {
    API::FName eq{};
    if (wm == nullptr || !ue::call_ret(wm, L"GetEquippedWeaponName", {}, eq)) return "?";
    const std::string s = narrow(ue::str(eq));
    return s == gunname::LENT_TEXT ? "None" : s;   // 2026-12-25 (SH2-127): a gun of ours carries the empty hand's name; here it stays "None"
}

// 2026-12-23 (SH2-111): something is in the hand, whatever it is. gun::equipped() alone knows ranged weapons only (ours too),
// the manager's name alone knows a melee weapon but calls a gun of ours "None" (smooth.cpp asks the same two questions)
bool hand_full(const std::string& name) { return gun::equipped() != nullptr || !(name.empty() || name == "None" || name == "?"); }

bool grip_now() { return g_pretend_grip || input::grip(true); }

// ---- the left grip's item: the map (held open); and the right hand's healing item ---------------------------------
enum class LeftItem { NONE, MAP };
LeftItem g_left = LeftItem::NONE;
bool g_map_seen = false;           // the map has shown since it was taken out
float g_map_out_s = 0.0f, g_map_gone_s = 0.0f;
float g_map_toggle_s = 99.0f;      // since the last map toggle: a second grab right after is ignored
bool g_map_closing = false;         // put away: the game's back pressed until the map is gone
float g_map_close_s = 0.0f;
int g_map_close_tries = 0;
// the healing item, in the RIGHT hand (the lower back spot)
std::atomic<bool> g_heal{false};   // read by fire::on_input on the input thread: RT is kept from the game while it is in hand
bool g_heal_syringe = false;       // held past HEAL_SYRINGE_HOLD_S: the syringe, else the drink
bool g_rt_was = false;             // RT's edge, read on the game thread (the input poll runs at its own pace)
const char* heal_name() { return g_heal_syringe ? "syringe" : "drink"; }
int g_heal_spot = -1;              // 2026-12-04: the spot the drink was taken from (the drag out of it = the syringe)
float g_heal_hold_s = -1.0f;       // 2026-11-16: since the press that took the drink out, while that grip is still held (-1 = not)
// 2026-12-05 (row SH2-040, Tefa 2026-12-04, worn): nothing comes to the hand at the PRESS any more. RG pressed at the left hip
// starts a take; RG let go still inside the spot = the drink; the hand LEAVING the spot with RG still held = the syringe.
bool g_heal_pending = false;
// the use, proven: the player's health read before RT and HEAL_CHECK_AFTER_S after the game's press ended
float g_heal_check_s = -1.0f;
float g_heal_before = -1.0f;
bool g_heal_used_syringe = false;
API::UObject* g_health = nullptr;  // the pawn's health component (found by its native class, owner = the pawn)
API::UObject* g_health_pawn = nullptr;

// ---- the healing item's model in the right hand (2026-10-31 evening) ----
API::UObject* g_heal_mesh = nullptr;   // the StaticMeshComponent on the right controller
bool g_heal_mesh_syringe = false;      // which model it shows
float g_heal_search_s = 0.0f;          // since the last search that found nothing

// DC-012 (2026-12-23): how long a take of the healing item holds the game up, said on the line each take has anyway
using Clock = std::chrono::steady_clock;
double ms_since(Clock::time_point t0) { return std::chrono::duration<double, std::milli>(Clock::now() - t0).count(); }
constexpr int HEAL_MISS_LINES = 6;     // a model that is not loaded is said this often in a run (it is looked for again every 10 s)

// a loaded StaticMesh whose own name ends with ".<short>" ("StaticMesh /Game/.../HealthDrink_01_B.HealthDrink_01_B")
API::UObject* find_static_mesh(std::initializer_list<const wchar_t*> shorts, bool log_misses) {
    auto* cls = ue::find_class(L"Class /Script/Engine.StaticMesh");
    if (cls == nullptr) return nullptr;
    const auto t0 = Clock::now();
    const auto all = API::UObjectHook::get_objects_by_class(cls, false);
    std::string candidates;
    int listed = 0;
    for (const wchar_t* sh : shorts) {
        const std::string want = "." + narrow(sh);
        for (API::UObject* o : all) {
            const std::string n = ue::name_of(o);
            if (n.size() >= want.size() && n.compare(n.size() - want.size(), want.size(), want) == 0) return o;
        }
    }
    const double ms = ms_since(t0);   // the search alone, without the list of look-alikes below
    static int misses = 0;
    if (!log_misses || misses++ >= HEAL_MISS_LINES) return nullptr;
    for (API::UObject* o : all) {
        const std::string n = ue::name_of(o);
        if ((n.find("Health") != std::string::npos || n.find("Syringe") != std::string::npos || n.find("Drink") != std::string::npos || n.find("Ampoule") != std::string::npos) && listed++ < 10) candidates += "; " + n;
    }
    LOGI("%s holsters: the healing item's model is not loaded (%zu static meshes looked at in %.2f ms); look-alikes:%s", TAG, all.size(), ms, candidates.empty() ? " none" : candidates.c_str());
    return nullptr;
}

void heal_mesh_off() {
    if (ue::alive(g_heal_mesh)) ue::call(g_heal_mesh, L"K2_DestroyComponent", {g_heal_mesh});
    g_heal_mesh = nullptr;
}

void heal_mesh_on(bool syringe) {
    if (ue::alive(g_heal_mesh) && g_heal_mesh_syringe == syringe) return;
    heal_mesh_off();
    if (g_heal_search_s > 0.0f) return;   // nothing was found a moment ago
    const auto t0 = Clock::now();
    API::UObject* asset = syringe ? find_static_mesh({settings::HEAL_SYRINGE_MESH_NAMES[0], settings::HEAL_SYRINGE_MESH_NAMES[1]}, true)
                                  : find_static_mesh({settings::HEAL_DRINK_MESH_NAME}, true);
    const double search_ms = ms_since(t0);
    if (asset == nullptr) { g_heal_search_s = settings::HEAL_MESH_SEARCH_RETRY_S; return; }
    API::UObject* ctrl = controllers::find(controllers::RIGHT);
    auto* cls = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    API::UObject* owner = nullptr;
    if (ctrl != nullptr) ue::call_ret(ctrl, L"GetOwner", {}, owner);
    if (cls == nullptr || owner == nullptr) return;
    ue::Transform t;
    API::UObject* comp = nullptr;
    if (!ue::call_ret(owner, L"AddComponentByClass", {(API::UObject*)cls, true, t, false}, comp) || comp == nullptr) return;
    ue::call(comp, L"SetStaticMesh", {asset});
    ue::call(comp, L"SetCollisionEnabled", {(int32_t)0});
    bool attached = false;
    ue::call_ret(comp, L"K2_AttachTo", {ctrl, ue::name(L""), (int32_t)0, false}, attached);
    ue::call(comp, L"K2_SetRelativeLocationAndRotation", {ue::Vec3{settings::HEAL_MESH_LOC[0], settings::HEAL_MESH_LOC[1], settings::HEAL_MESH_LOC[2]},
                                                           ue::Rot{settings::HEAL_MESH_ROT[0], settings::HEAL_MESH_ROT[1], settings::HEAL_MESH_ROT[2]}, false});   // (location, rotation, sweep); the hit result and teleport stay zero
    ue::call(comp, L"SetVisibility", {true});
    ue::call(comp, L"SetHiddenInGame", {false});
    g_heal_mesh = comp;
    g_heal_mesh_syringe = syringe;
    LOGI("%s holsters: the %s's model in the right hand: %s (the search %.2f ms, all of it %.2f ms)", TAG, syringe ? "syringe" : "drink", ue::name_of(asset).c_str(), search_ms, ms_since(t0));
}
bool g_pretend_lg = false;         // F5
bool g_pretend_at_torch = false;   // F4: "the left hand is at the flashlight's spot" (the simulator)
bool g_at_torch = false;
float g_torch_toggle_s = 99.0f;
bool g_lg_was = false;
const char* left_name(LeftItem i) { return i == LeftItem::MAP ? "map" : "nothing"; }
bool is_heal_spot(const settings::HolsterSpot& s) { return std::wstring_view(s.row) == settings::HEAL_ROW; }

// ---- the game's own healing action (2026-12-05, row SH2-040) ----
// Read from the exe on disk [inferred-static 2026-12-05]: the player's health settings hold TapHealingItem,
// ActionHealingRequiredHoldTime and HoldHealingItem (each item an SHHealingItemHandle: ItemHandle + HealingValue), and the
// healing notification has a "tap" row and a "hold" row. So the healing button (the pad's Y, ActionHealing) uses one item
// on a TAP and the other when HELD past the hold time; a short press shows the two rows (what Tefa saw: "the med count
// shows, the number stays the same"). The items component has no "use item" function a script can call (its whole list
// was read), and the healing executive is started from the game's C++ only: the button IS the game's own way in.
API::UObject* health_component(API::UObject* pawn) {
    if (pawn == g_health_pawn && ue::alive(g_health)) return g_health;
    g_health = nullptr;
    g_health_pawn = pawn;
    if (auto* hc = ue::find_class(L"Class /Script/SHProto.SHCharacterPlayHealthComponent"))
        for (auto* o : hc->get_objects_matching<API::UObject>(false)) {
            API::UObject* owner = nullptr;
            if (ue::alive(o) && ue::call_ret(o, L"GetOwner", {}, owner) && owner == pawn) { g_health = o; break; }
        }
    return g_health;
}
float health_value(API::UObject* health) {
    const float* v = health != nullptr ? ue::prop<float>(health, L"HealthValue") : nullptr;
    return v != nullptr ? *v : -1.0f;
}
// a SHHealingItemHandle field's item row name ("" when the field is not on the component): FDataTableRowHandle = {table, row}
std::string healing_row(API::UObject* health, const wchar_t* field) {
    auto* at = health != nullptr ? ue::prop<uint8_t>(health, field) : nullptr;
    if (at == nullptr) return "";
    const API::FName* row = reinterpret_cast<const API::FName*>(at + sizeof(void*));
    return narrow(ue::str(*row));
}
bool looks_like_syringe(const std::string& row) {
    std::string r = row;
    for (auto& c : r) c = (char)std::tolower((unsigned char)c);
    return r.find("syringe") != std::string::npos || r.find("ampoule") != std::string::npos || r.find("inject") != std::string::npos;
}
// how long the game's press lasts for the item in the hand; logs once what was read
int heal_press_ms(API::UObject* health, bool syringe, bool& hold) {
    static bool said = false;
    const float* t = health != nullptr ? ue::prop<float>(health, L"ActionHealingRequiredHoldTime") : nullptr;
    const float hold_s = (t != nullptr && *t > 0.05f && *t < 5.0f) ? *t : settings::HEAL_HOLD_DEFAULT_S;
    const std::string tap_row = healing_row(health, L"TapHealingItem"), hold_row = healing_row(health, L"HoldHealingItem");
    // the drink is the tap unless the game's own rows say the tap is the syringe
    const bool tap_is_syringe = !tap_row.empty() && looks_like_syringe(tap_row) && !looks_like_syringe(hold_row);
    hold = syringe != tap_is_syringe;
    if (!said) {
        said = true;
        LOGI("%s holsters: the game's healing action: hold time %.2f s (%s), tap row '%s', hold row '%s'%s", TAG, hold_s,
             t != nullptr ? "read from the health component" : "NOT on the health component: the default",
             tap_row.c_str(), hold_row.c_str(), tap_is_syringe ? " (the tap is the syringe: swapped)" : "");
    }
    return hold ? (int)(1000.0f * (hold_s + settings::HEAL_HOLD_MARGIN_S)) : settings::HEAL_TAP_MS;
}

void left_tick(float delta) {
    const bool lg = g_pretend_lg || input::grip(false);
    const bool pressed = lg && !g_lg_was;
    g_lg_was = lg;
    TV hand{};
    if (!left_hand(hand)) return;
    TV map_p;
    const bool at_map = spot_tracking(settings::MAP_SPOT, map_p) && dist_cm(hand, map_p) < holsterfile::enter_cm();
    // the map, a toggle (2026-10-31, Tefa: "LG ... get the map out from right hip so it stays in left hand and RG can grip
    // it and let go, left hand always stays on the map and putting it back in the right hip with LG closes it, so does X,
    // and LT and RT turn pages"; since 2026-11-15 at the LEFT BACK, settings MAP_SPOT): LG at the spot takes it out, LG there again puts it away; letting go of
    // the grip does nothing; Quest X (the game's own back) closes it too, noticed when the map stops showing
    g_map_toggle_s += delta;
    // the game's own truth first: a map on screen that the hand does not hold (opened by the d-pad, or our open and close
    // crossed) is taken into the left hand, so the grips never fall through to the game as its page buttons
    // 2026-10-31 fourth wear, "map still doesn't go away when LG is used again in right hip holster": the log showed
    // "put away" then, a second later, "on screen but not in the hand: taken into the left hand"; the d-pad press did not
    // close it (on the map screen the d-pad belongs to the map). Now putting it away presses the game's back (pad B,
    // Cancel) and presses it again every MAP_CLOSE_RETRY_S until the map is gone; nothing takes it back meanwhile.
    if (g_map_closing) {
        g_map_close_s += delta;
        if (!buttons::map_showing()) { g_map_closing = false; say("the map is gone from the screen"); }
        else if (g_map_close_s >= settings::MAP_CLOSE_RETRY_S) {
            g_map_close_s = 0.0f;
            if (++g_map_close_tries > settings::MAP_CLOSE_TRIES) { g_map_closing = false; say("the map would not close (the game's back pressed several times); left on screen"); }
            else { buttons::press_for_game(XINPUT_GAMEPAD_B, settings::HOLSTER_PRESS_POLLS); say("the map is still on screen: the game's back pressed again"); }
        }
    }
    if (g_left == LeftItem::NONE && !g_map_closing && buttons::map_showing() && g_map_toggle_s >= settings::MAP_TOGGLE_COOLDOWN_S) {
        g_left = LeftItem::MAP;
        g_map_seen = true;
        g_map_out_s = g_map_gone_s = 0.0f;
        buttons::keep_left_grip(true);
        say("the map is on screen but not in the hand: taken into the left hand");
    }
    const bool map_press = pressed && at_map && g_map_toggle_s >= settings::MAP_TOGGLE_COOLDOWN_S;
    if (map_press) g_map_toggle_s = 0.0f;
    if (map_press && g_left == LeftItem::NONE) {
        g_left = LeftItem::MAP;
        g_map_seen = false;
        g_map_out_s = 0.0f;
        g_map_gone_s = 0.0f;
        buttons::keep_left_grip(true);
        buttons::press_for_game(XINPUT_GAMEPAD_DPAD_UP, settings::HOLSTER_PRESS_POLLS);   // MapToggle
        say("left grip at the left back: the map is out, in the left hand (LG at the left back again or Quest X puts it away; RG = both hands; LT / RT turn pages)");
        gun::buzz(controllers::LEFT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
    } else if (map_press && g_left == LeftItem::MAP) {
        g_left = LeftItem::NONE;
        buttons::keep_left_grip(false);
        buttons::press_for_game(XINPUT_GAMEPAD_B, settings::HOLSTER_PRESS_POLLS);   // the game's back (Cancel) closes it
        g_map_closing = true; g_map_close_s = 0.0f; g_map_close_tries = 0;
        say("left grip at the left back again: the map is put away (the game's back)");
        gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S);
    }
    // ---- the flashlight (b055) ----
    TV torch_p;
    const bool was_at_torch = g_at_torch;
    g_at_torch = g_pretend_at_torch || (spot_tracking(settings::TORCH_SPOT, torch_p) && dist_cm(hand, torch_p) < (was_at_torch ? holsterfile::leave_cm() : holsterfile::enter_cm()));
    if (g_at_torch && !was_at_torch) gun::buzz(controllers::LEFT, settings::BUZZ_GRAB_AMP, settings::BUZZ_S);
    g_torch_toggle_s += delta;
    if (pressed && g_at_torch && !map_press && g_left == LeftItem::NONE && g_torch_toggle_s >= settings::TORCH_TOGGLE_COOLDOWN_S) {
        g_torch_toggle_s = 0.0f;
        const bool take = !torch::in_hand();
        torch::set_in_hand(take);
        say(take ? "left grip at the left shoulder: the flashlight is in the left hand (it stays without the grip; LT switches it; LG at the left shoulder again puts it back; no two-handed long gun meanwhile)"
                 : "left grip at the left shoulder again: the flashlight is put back (its light at the head; LT switches it with the hand at the left shoulder)");
        gun::buzz(controllers::LEFT, take ? settings::BUZZ_DONE_AMP : settings::BUZZ_DENY_AMP, settings::BUZZ_S);
    }
    buttons::flashlight_reachable(!settings::TORCH_LT_ONLY_IN_HAND_OR_AT_SPOT || torch::in_hand() || g_at_torch);
    if (g_left == LeftItem::MAP) {   // closed another way (Quest X, the game itself): the hand lets go of it too
        g_map_out_s += delta;
        const bool showing = buttons::map_showing();
        if (showing) { g_map_seen = true; g_map_gone_s = 0.0f; } else g_map_gone_s += delta;
        if ((g_map_seen && g_map_gone_s >= settings::MAP_GONE_S) || (!g_map_seen && g_map_out_s >= settings::MAP_NEVER_CAME_S)) {
            say(g_map_seen ? "the map closed by itself (Quest X or the game): the left hand is empty again" : "the map never came up: the left hand is empty again");
            g_left = LeftItem::NONE;
            buttons::keep_left_grip(false);
        }
    }
}


// ---- SH2-107: a spot's second gun (the plugin's own), and the two draws ----
bool g_force_game_row = false;   // b176: draw_short asked for the game's row whatever the spot's short gun is
// 2026-12-23: by the gun's name in newgun.cpp's table ("" = the spot has no second gun)
const char* long_gun(int spot) { return spot >= 0 && spot < settings::HOLSTER_SPOT_COUNT ? settings::HOLSTER_LONG_GUN[spot] : ""; }
const char* short_gun(int spot) { return spot >= 0 && spot < settings::HOLSTER_SPOT_COUNT ? settings::HOLSTER_SHORT_GUN[spot] : ""; }
// b176: "ours" = the plugin's own gun on either press of the spot
bool short_gun_owned(int spot) { return short_gun(spot)[0] != 0 && newgun::owned(short_gun(spot)); }
bool long_gun_owned(int spot) { return (long_gun(spot)[0] != 0 && newgun::owned(long_gun(spot))) || short_gun_owned(spot); }   // the spot holds two guns
bool long_gun_in_hand(int spot) { return (long_gun(spot)[0] != 0 && newgun::in_hand(long_gun(spot))) || (short_gun(spot)[0] != 0 && newgun::in_hand(short_gun(spot))); }
const char* ours_name(int spot) { return short_gun(spot)[0] != 0 && (newgun::in_hand(short_gun(spot)) || long_gun(spot)[0] == 0) ? short_gun(spot) : long_gun(spot); }
// how many of an item James carries (-1 = could not be asked): a weapon he owns counts [hypothesis: weapons are given
// through the same component's CollectItem, modding-notes/2026-12-22f; not read back yet]
int item_count(const API::FName& row) {
    auto** items = ue::prop<API::UObject*>(gun::pawn(), L"Items");
    int32_t n = -1;
    if (items == nullptr || !ue::alive(*items) || !ue::call_ret(*items, L"GetItemCount", {row}, n)) return -1;
    return n;
}
// `held`: the grip was kept held (the long press); false = the short press fell through to this gun
void draw_short(int spot, char* line, size_t size);
void draw_long(int spot, char* line, size_t size, bool held = true) {
    if (long_gun(spot)[0] == 0) {   // b176: the long press is the GAME's gun here (the left shoulder's rifle): its draw, with the long buzz
        gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::HOLSTER_LONG_BUZZ_S);
        LOGI("%s holsters: the long buzz sent to the right hand: the long press draws the game's own gun here", TAG);
        g_force_game_row = true;
        draw_short(spot, line, size);
        g_force_game_row = false;
        return;
    }
    newgun::request_draw(long_gun(spot));
    g_holding = true;
    g_holding_spot = spot;
    gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::HOLSTER_LONG_BUZZ_S);
    LOGI("%s holsters: the long buzz sent to the right hand (%.2f s, strength %.2f; the short draw's is %.2f s)", TAG, settings::HOLSTER_LONG_BUZZ_S, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
    if (held) std::snprintf(line, size, "right grip HELD at the %s: the long press: the %s drawn", narrow(g_spots[spot].def->name).c_str(), long_gun(spot));
    else std::snprintf(line, size, "right grip let go at the %s: the short press: the game has no gun for it, the %s drawn", narrow(g_spots[spot].def->name).c_str(), long_gun(spot));
}
// F-554: a draw the game refused is asked again for a moment
struct Retry { int spot = -1; float left = 0.0f, next = 0.0f; } g_retry;
void retry_tick(float delta, bool pressed) {
    if (g_retry.spot < 0) return;
    if (pressed || g_heal) { g_retry.spot = -1; return; }
    g_retry.left -= delta;
    if ((g_retry.next -= delta) > 0.0f) return;
    g_retry.next = settings::HOLSTER_RETRY_STEP_S;
    const auto& s = *g_spots[g_retry.spot].def;
    std::string what = narrow(s.row);
    if (equip(s, what)) {
        g_holding = true; g_holding_spot = g_retry.spot;
        gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
        LOGI("%s holsters: the refused draw came %.1f s later: drew the %s at the %s", TAG, settings::HOLSTER_RETRY_S - g_retry.left, what.c_str(), narrow(s.name).c_str());
        g_retry.spot = -1;
    } else if (g_retry.left <= 0.0f) {
        LOGI("%s holsters: the refused draw of the %s given up after %.1f s; the game's combat state: %s", TAG, what.c_str(), settings::HOLSTER_RETRY_S, fire::combat_state().c_str());
        g_retry.spot = -1;
    }
}
void draw_short(int spot, char* line, size_t size) {
    const auto& s = *g_spots[spot].def;
    if (!g_force_game_row && short_gun_owned(spot)) {   // b176: the short press is the plugin's own gun here (the tommy gun)
        newgun::request_draw(short_gun(spot));
        g_holding = true; g_holding_spot = spot;
        gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
        std::snprintf(line, size, "right grip let go at the %s: the short press: the %s drawn", narrow(s.name).c_str(), short_gun(spot));
        return;
    }
    const std::string had = equipped_name(weapon_manager());
    std::string what = narrow(s.row);
    const bool ok = equip(s, what);
    if (ok) { g_holding = true; g_holding_spot = spot; gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S); }
    else if (long_gun(spot)[0] != 0 && long_gun_owned(spot) && item_count(ue::name(s.row)) == 0) {
        // James has no gun of the game's for this spot yet, but he has ours: the short press draws that (as a long
        // press for a gun not owned does the short press's draw)
        draw_long(spot, line, size, false);
        LOGI("%s holsters: the game has no %s to draw: the spot's other gun instead", TAG, what.c_str());
        return;
    }
    std::snprintf(line, size, "right grip at the %s: %s %s (had: %s)", narrow(s.name).c_str(), ok ? "drew the" : "could not draw the", what.c_str(), had.c_str());
    // 2026-10-31 evening: after the shotgun ran empty on 10-31 every draw was refused; say what state the game was in
    if (!ok && item_count(ue::name(s.row)) != 0) g_retry = {spot, settings::HOLSTER_RETRY_S, settings::HOLSTER_RETRY_STEP_S};   // -1 = not known: asked again too
    if (!ok && g_refusals_logged++ < 5) LOGI("%s holsters: the game refused the draw; its combat state: %s", TAG, fire::combat_state().c_str());
}

// ---- SH2-206 (b226; Tefa, worn b225: "guns need to be just picked up and ready to fire straight away") ----
// A gun that was not in James's bag at the last look and is now has just been picked up: it is drawn at once, whatever the hand held.
// The game's own pick-up (its take, or its close look at the thing) runs in the bag's ItemExecutive: the draw waits until that is empty.
GunGiven g_given;
float g_given_look = 0.0f, g_given_left = 0.0f;
int g_given_gun = -1;
bool pickup_running() {
    auto** items = ue::prop<API::UObject*>(gun::pawn(), L"Items");
    auto** exe = items != nullptr && ue::alive(*items) ? ue::prop<API::UObject*>(*items, L"ItemExecutive") : nullptr;
    return exe != nullptr && *exe != nullptr && ue::alive(*exe);
}
void given_tick(float delta) {
    if ((g_given_look += delta) < (g_given_gun >= 0 ? 0.0f : settings::GIVEN_GUN_LOOK_S)) return;
    const float dt = g_given_look;
    g_given_look = 0.0f;
    // a save fills the bag a moment after its James is there: what comes in that time was his already
    if (g_play_s < settings::GIVEN_GUN_SETTLE_S || loadscreen::up() == 1) { g_given.new_player(); return; }
    int now[GunGiven::GUNS];
    for (int i = 0; i < GunGiven::GUNS; ++i) now[i] = item_count(ue::name(settings::GIVEN_GUN_ROWS[i]));
    if (const int fresh = g_given.look(now); fresh >= 0) {
        g_given_gun = fresh; g_given_left = settings::GIVEN_GUN_TRY_S;
        LOGI("%s holsters: James has just been given the %s: into the hand with it%s", TAG, narrow(settings::GIVEN_GUN_ROWS[fresh]).c_str(), pickup_running() ? ", as soon as the game's pick-up is over" : "");
    }
    if (g_given_gun < 0 || pickup_running() || cutscreen::active() || input::asleep()) return;
    const std::string want = narrow(settings::GIVEN_GUN_ROWS[g_given_gun]);
    int at = -1;
    for (int i = 0; i < settings::HOLSTER_SPOT_COUNT; ++i) if (g_spots[i].def != nullptr && narrow(g_spots[i].def->row) == want) at = i;
    std::string what = want;
    const bool there = equipped_name(weapon_manager()) == want;
    if (at >= 0 && (there || equip(*g_spots[at].def, what))) {
        if (g_heal) g_heal = false;
        g_heal_pending = false;
        g_holding = true; g_holding_spot = at; g_retry.spot = -1;
        gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
        LOGI("%s holsters: the %s just picked up is in the hand (%s); it goes to the %s", TAG, want.c_str(), there ? "the game drew it itself" : "drawn by us", narrow(g_spots[at].def->name).c_str());
        g_given_gun = -1;
    } else if ((g_given_left -= dt) <= 0.0f) {
        LOGW("%s holsters: the %s just picked up would not come into the hand within %.0f s; the game's combat state: %s", TAG, want.c_str(), settings::GIVEN_GUN_TRY_S, fire::combat_state().c_str());
        g_given_gun = -1;
    }
}

} // namespace

bool holding() { return g_holding; }
bool showing_ammo() { return g_showing; }
bool heal_in_hand() { return g_heal.load(); }
std::string in_hand() { return equipped_name(weapon_manager()); }   // 2026-11-15: smooth.cpp switches by it
bool map_held() { return g_left == LeftItem::MAP; }
bool left_hand_to_spot_cm(double right_cm, double up_cm, double forward_cm, double& out_cm) {
    const settings::HolsterSpot s{L"", right_cm, up_cm, forward_cm, L""};
    TV hand{}, p{};
    if (!left_hand(hand) || !spot_tracking(s, p)) return false;
    out_cm = dist_cm(hand, p);
    return true;
}
bool left_grip() { return g_pretend_lg || input::grip(false); }
bool right_grip() { return grip_now(); }

void on_message(UINT msg, WPARAM wparam) {
    if (msg != WM_KEYDOWN && msg != WM_SYSKEYDOWN) return;
    if (wparam == settings::HOLSTER_TEST_KEY) {
        g_pretend_grip = !g_pretend_grip;
        say(g_pretend_grip ? "F6: pretend right grip PRESSED" : "F6: pretend right grip let go");
    }
    if (wparam == settings::TORCH_TEST_KEY) {
        g_pretend_at_torch = !g_pretend_at_torch;
        say(g_pretend_at_torch ? "F4: pretend the left hand is AT the flashlight's spot" : "F4: the left hand's real place again");
    }
    if (wparam == settings::HOLSTER_LEFT_TEST_KEY) {
        g_pretend_lg = !g_pretend_lg;
        say(g_pretend_lg ? "F5: pretend LEFT grip PRESSED" : "F5: pretend LEFT grip let go");
    }
}

void tick(float delta) {
    if (!settings::HOLSTERS_ON) return;
    API::UObject* pawn = gun::pawn();
    if (pawn == nullptr) { g_started = false; g_pawn_seen = nullptr; g_press_spot = -1; g_holding = false; g_heal = false; g_heal_pending = false; g_heal_check_s = -1.0f; g_heal_mesh = nullptr; return; }
    if (pawn != g_pawn_seen) { g_pawn_seen = pawn; g_given.new_player(); g_given_gun = -1; g_retry.spot = -1; g_started = false; g_press_spot = -1; g_holding = false; g_holding_spot = -1; g_left = LeftItem::NONE; g_heal = false; g_heal_pending = false; g_heal_check_s = -1.0f; buttons::keep_left_grip(false); }
    left_tick(delta);
    holsterfile::tick(delta);   // 2026-12-22 (SH2-105): the spots' places and the reach from sh2vr_holsters.txt; no file = the table
    for (int i = 0; i < settings::HOLSTER_SPOT_COUNT; ++i) g_spots[i].def = &holsterfile::spot(i);

    const bool grip = grip_now();
    const bool pressed = grip && !g_grip_was && !rhbolt::claims_rg() && !sawnoff::claims_rg() && !newgun::pickup_in_reach();   // 2026-12-22 (SH2-107): a grip on the lying revolver takes it, nothing else   // (2026-11-01: with the rifle locked, RG is the bolt)
    const bool released = !grip && g_grip_was, squeezed = grip && !g_grip_was;
    g_grip_was = grip;
    if (input::asleep()) g_press_spot = -1;   // SH2-131: a press the menu cut short draws nothing

    retry_tick(delta, pressed);
    given_tick(delta);

    // the hands begin empty: a weapon the game put in the hand with no grip held goes back once per pawn
    if (!g_started) {
        g_started = true;
        g_empty.after_load();
        g_play_s = 0.0f;
    }
    g_play_s += delta;
    if (g_empty.on()) {
        const std::string name = equipped_name(weapon_manager());
        // a NEW squeeze (the one that put the weapon away is still held), a draw of ours on its way, or, once in play, what the
        // game itself gives a weapon for: a menu, the trigger, interact, a cutscene (buttons.cpp)
        const bool his = squeezed || g_holding || newgun::draw_asked() || (g_play_s > settings::START_EMPTY_MENU_S && buttons::may_bring_weapon());
        const auto what = g_empty.tick(delta, hand_full(name), his);
        char w[160];
        if (what == EmptyWatch::PUT_BACK) {
            const bool ours = newgun::in_hand();      // ours never comes by itself; if one ever does, it goes its own way
            if (ours) newgun::request_away();
            std::snprintf(w, sizeof w, "the game drew the %s by itself: %s (try %d)", ours ? "plugin's gun" : name.c_str(), ours || unequip() ? "put back, the hand stays empty" : "could not put it back", g_empty.tries);
            LOGI("%s holsters: %s", TAG, w);   // not say(): its lines run out in a long run
            LOGI("%s holsters: ... %.0f s into play; %s; the game's combat state: %s", TAG, g_play_s, buttons::last_seen_by_game().c_str(), fire::combat_state().c_str());
        } else if (what == EmptyWatch::GAVE_UP) say("a weapon the game drew by itself will not go back: left in the hand");
    }
    dangerdraw::tick(delta, g_empty.on());

    TV hand{};
    const bool have_hand = right_hand(hand);
    int in_spot = -1;
    double nearest = 1e9;
    if (have_hand) {
        for (int i = 0; i < settings::HOLSTER_SPOT_COUNT; ++i) {
            TV p;
            if (!spot_tracking(*g_spots[i].def, p)) continue;
            const double d = dist_cm(hand, p);
            nearest = std::fmin(nearest, d);
            holsterfile::note_dist(i, d);
            const bool was = g_spots[i].hand_in;
            g_spots[i].hand_in = was ? d < holsterfile::leave_cm() : d < holsterfile::enter_cm();
            if (g_spots[i].hand_in && !was && !g_holding) gun::buzz(controllers::RIGHT, settings::BUZZ_GRAB_AMP, settings::BUZZ_S);
            if (g_spots[i].hand_in && in_spot < 0) in_spot = i;
        }
    }

    char line[200];
    if (pressed && in_spot >= 0) newgun::player_reached();
    if (pressed && in_spot >= 0 && is_heal_spot(*g_spots[in_spot].def)) {
        // the lower back (2026-10-31 fourth wear, Tefa: "this is supposed to holster the gun and have the medicine out
        // without rg being held, then RT to use it. right now i had both pistol and the syrenge in the same hand"):
        // a press puts the gun away and the drink in the hand, a press again swaps it for the syringe, a third puts it back
        if (!g_heal) {
            if (const std::string had = equipped_name(weapon_manager()); hand_full(had)) {   // SH2-111: a melee weapon too
                const bool ok = unequip();
                if (ok) { g_empty.after_put_away(); g_holding = false; g_holding_spot = -1; }   // the drink is in this hand: no weapon by itself
                std::snprintf(line, sizeof line, "right grip at the healing spot: %s the %s%s", ok ? "put away" : "could not put away", had == "None" || had == "?" ? "gun" : had.c_str(), ok ? " first" : "");
                say(line);
            }
            g_heal_spot = in_spot;
            if (settings::HEAL_TAKE_ON_RELEASE) {
                // 2026-12-05: nothing in the hand yet; the let-go or the drag decides (below)
                g_heal_pending = true;
                say("right grip at the healing spot (the left hip): let go here = the drink; keep holding and take the hand out = the syringe");
            } else {
                g_heal = true;
                g_heal_syringe = false;
                say("right grip at the healing spot (the left hip): the drink is out (stays without the grip; held and dragged out of the spot = the syringe; RG there again = put back; RT uses it)");
                gun::buzz(controllers::RIGHT, settings::BUZZ_GRAB_AMP, settings::BUZZ_S);
                g_heal_hold_s = 0.0f;   // 2026-11-16: kept held past HEAL_SYRINGE_HOLD_S = the syringe (below)
            }
        } else if (settings::HEAL_PRESS_CYCLES && !g_heal_syringe) {
            g_heal_syringe = true;
            say("right grip at the healing spot again: the drink swapped for the syringe");
            gun::buzz(controllers::RIGHT, settings::BUZZ_GRAB_AMP, settings::BUZZ_S);
        } else {
            g_heal = false;
            g_heal_hold_s = -1.0f;
            say(settings::HEAL_PRESS_CYCLES ? "right grip at the healing spot a third time: the syringe goes back unused"
                                            : "right grip at the healing spot again: the healing item goes back unused");
            gun::buzz(controllers::RIGHT, settings::BUZZ_DENY_AMP, settings::BUZZ_S);
        }
    } else if (pressed && in_spot >= 0) {
        // a spot: its own weapon in hand goes back; anything else (empty hands, another spot's weapon) draws this one
        const auto& s = *g_spots[in_spot].def;
        if (g_heal) { g_heal = false; std::snprintf(line, sizeof line, "a weapon spot with the %s out: it goes back unused", heal_name()); say(line); }
        g_heal_pending = false;
        API::UObject* wm = weapon_manager();
        API::FName row{};
        const std::string in_hand = equipped_name(wm);
        const bool own = wm != nullptr && row_for(wm, s, row) && in_hand == narrow(ue::str(row));
        g_press_spot = -1;
        if (long_gun_in_hand(in_spot)) {   // SH2-107: the spot's second gun (the plugin's own) goes back like the first
            dangerdraw::before_away();
            newgun::request_away();
            g_empty.after_put_away();
            g_holding = false; g_holding_spot = -1;
            gun::buzz(controllers::RIGHT, settings::BUZZ_DENY_AMP, settings::BUZZ_S);
            std::snprintf(line, sizeof line, "right grip at the %s: put back the %s", narrow(s.name).c_str(), ours_name(in_spot));
        } else if (own) {
            const bool ok = unequip();
            std::snprintf(line, sizeof line, "right grip at the %s: %s the %s", narrow(s.name).c_str(), ok ? "put back" : "could not put back", in_hand.c_str());
            if (ok) { g_empty.after_put_away(); g_holding = false; g_holding_spot = -1; gun::buzz(controllers::RIGHT, settings::BUZZ_DENY_AMP, settings::BUZZ_S); }
        } else if (long_gun_owned(in_spot)) {
            // two guns live here: the let-go (short) or the hold (long) decides, below
            g_press_spot = in_spot;
            g_press_s = 0.0f;
            std::snprintf(line, sizeof line, "right grip at the %s: let go = the %s, kept held %.1f s = the %s", narrow(s.name).c_str(), short_gun_owned(in_spot) ? short_gun(in_spot) : narrow(s.row).c_str(), settings::HOLSTER_LONG_PRESS_S, long_gun(in_spot)[0] != 0 ? long_gun(in_spot) : narrow(s.row).c_str());
        } else {
            draw_short(in_spot, line, sizeof line);
        }
        say(line);
    } else if (pressed && in_spot < 0 && settings::HOLSTER_LOG_EMPTY_GRIPS && gun::equipped() == nullptr) {
        say("right grip with the hand away from every spot: nothing drawn");
    }

    // SH2-107: a spot with two guns: the grip let go = the short press's gun; held HOLSTER_LONG_PRESS_S = the long one
    // (wherever the hand is by then: the press was in the spot)
    if (g_press_spot >= 0) {
        const int sp = g_press_spot;
        if (!grip) { g_press_spot = -1; draw_short(sp, line, sizeof line); say(line); }
        else if ((g_press_s += delta) >= settings::HOLSTER_LONG_PRESS_S) { g_press_spot = -1; draw_long(sp, line, sizeof line); say(line); }
    }

    if (g_heal_search_s > 0.0f) g_heal_search_s -= delta;
    const bool rt = input::right_trigger();
    const bool rt_pressed = rt && !g_rt_was;
    g_rt_was = rt;
    // 2026-11-16 (Tefa, b028: "holding LG doesn't bring out the syringe, pressing LG cycles through them, first med drink, then
    // syringe, 3rd tap puts the syringe away"): the grip that took the drink out, kept held, turns it into the syringe; a
    // press again puts either back (HEAL_PRESS_CYCLES = true: the old press-press-press cycle)
    if (g_heal_pending) {
        const bool inside = g_heal_spot >= 0 && g_heal_spot < settings::HOLSTER_SPOT_COUNT && g_spots[g_heal_spot].hand_in;
        if (!grip) {
            g_heal_pending = false;
            if (inside) {
                g_heal = true;
                g_heal_syringe = false;
                say("right grip let go inside the healing spot: the drink is in the hand (RT uses it; RG at the spot again puts it back)");
                gun::buzz(controllers::RIGHT, settings::BUZZ_GRAB_AMP, settings::BUZZ_S);
            } else {
                say("right grip let go away from the healing spot: nothing taken");
            }
        } else if (!inside && have_hand) {
            g_heal_pending = false;
            g_heal = true;
            g_heal_syringe = true;
            say("right grip held and the hand out of the healing spot: the syringe is in the hand (it stays without the grip; RT uses it)");
            gun::buzz(controllers::RIGHT, settings::BUZZ_GRAB_AMP, settings::BUZZ_S);
        }
    }
    if (g_heal_hold_s >= 0.0f) {
        if (!g_heal || !grip) g_heal_hold_s = -1.0f;   // let go inside the spot = a tap: the drink stays in the hand
        else if (settings::HEAL_SYRINGE_BY_DRAG) {
            // 2026-12-04: the grip still held and the hand out of the spot it was taken from = the syringe; from then on
            // the grip may be let go, it stays in the hand
            const bool out = g_heal_spot < 0 || g_heal_spot >= settings::HOLSTER_SPOT_COUNT || !g_spots[g_heal_spot].hand_in;
            if (out && have_hand && !g_heal_syringe) {
                g_heal_syringe = true;
                g_heal_hold_s = -1.0f;
                say("right grip held and the hand dragged out of the spot: the drink swapped for the syringe (it stays without the grip; RT uses it)");
                gun::buzz(controllers::RIGHT, settings::BUZZ_GRAB_AMP, settings::BUZZ_S);
            }
        } else if ((g_heal_hold_s += delta) >= settings::HEAL_SYRINGE_HOLD_S && !g_heal_syringe) {
            g_heal_syringe = true;
            g_heal_hold_s = -1.0f;
            say("right grip kept held at the healing spot: the drink swapped for the syringe");
            gun::buzz(controllers::RIGHT, settings::BUZZ_GRAB_AMP, settings::BUZZ_S);
        }
    }
    if (g_heal && rt_pressed) {
        // RT with the healing item in hand never reaches the game, and never fires (fire::on_input asks heal_in_hand())
        // 2026-12-05: a TAP for one item, HELD past the game's hold time for the other (see health_component above);
        // until b059 it was a 3-poll press, which only showed the healing rows (Tefa 2026-12-04)
        API::UObject* health = health_component(pawn);
        bool hold = false;
        const int ms = heal_press_ms(health, g_heal_syringe, hold);
        buttons::press_for_game_ms(XINPUT_GAMEPAD_Y, ms);   // ActionHealing
        g_heal_before = health_value(health);
        g_heal_used_syringe = g_heal_syringe;
        g_heal_check_s = (float)ms / 1000.0f + settings::HEAL_CHECK_AFTER_S;
        std::snprintf(line, sizeof line, "RT: the %s: the game's healing action %s for %d ms (health %.0f before)", heal_name(), hold ? "HELD" : "tapped", ms, g_heal_before);
        say(line);
        gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
        g_heal = false;
    }

    if (g_heal_check_s >= 0.0f && (g_heal_check_s -= delta) < 0.0f) {
        const float after = health_value(health_component(pawn));
        std::snprintf(line, sizeof line, "the %s's use, checked: health %.0f -> %.0f: %s", g_heal_used_syringe ? "syringe" : "drink", g_heal_before, after,
                      after < 0.0f || g_heal_before < 0.0f ? "health not readable" : after > g_heal_before + 0.5f ? "USED (the game healed)" : "NOT used (or health was full)");
        say(line);
    }
    if (g_heal) heal_mesh_on(g_heal_syringe); else if (g_heal_mesh != nullptr) heal_mesh_off();

    // the right grip held away from every spot with a gun out: show the ammo (never the aim stance); letting go of the
    // grip does nothing to the weapon; not while the grip holds the healing item
    const bool show = grip && in_spot < 0 && !g_heal && !buttons::menu_open() && gun::equipped() != nullptr;
    if (show && !g_showing) {
        API::UObject* w = gun::equipped();
        std::snprintf(line, sizeof line, "right grip held with the gun out: show the ammo, %d in the gun of %d, %d carried (the on-screen counter is still to come)",
                      ammo::rounds(w), ammo::clip_size(w), newgun::in_hand() ? newgun::carried_in_hand() : ammo::carried(w));   // the revolver's own ammo
        say(line);
    } else if (!show && g_showing && released) {
        say("right grip let go: the ammo hides again; the weapon stays in the hand");
    }
    g_showing = show;

    g_status_in -= delta;
    if (g_status_in <= 0.0f) {
        g_status_in = settings::HOLSTER_STATUS_S;
        // the weapon manager's own name for what is in hand ("None" when empty); gun::equipped() knows ranged weapons only
        const std::string eq_name = equipped_name(weapon_manager());
        std::snprintf(line, sizeof line, "status: drawn=%d showing ammo=%d spot=%s hand in=%s (nearest spot %.0f cm) equipped=%s grip=%d%s left hand: %s heal: %s", g_holding ? 1 : 0, g_showing ? 1 : 0,
                      g_holding_spot >= 0 ? narrow(g_spots[g_holding_spot].def->name).c_str() : "-",
                      in_spot >= 0 ? narrow(g_spots[in_spot].def->name).c_str() : "-", have_hand ? nearest : -1.0,
                      eq_name.c_str(), grip ? 1 : 0, g_pretend_grip ? " (F6)" : "", torch::in_hand() ? "flashlight" : left_name(g_left), g_heal ? heal_name() : "-");
        LOGI("%s holsters: %s", TAG, line);
    }
}

} // namespace sh2vr::holsters
