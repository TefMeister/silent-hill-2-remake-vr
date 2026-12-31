// ammo.cpp -- see ammo.h
#include "ammo.h"
#include "gun.h"
#include "loadedrounds.h"
#include "newgun.h"

#include <cstring>
#include <string>

#include "settings.h"
#include "ue.h"

namespace sh2vr::ammo {

namespace {
int g_checks = 0, g_disagree = 0;
bool g_filling = false;        // the gun in the hand gets its own rounds in a moment
int g_pistol_comes_with = 0;   // waits for the pistol to be in the hand: its class is only known then
} // namespace

bool known_gun(API::UObject* weapon) {
    if (!ue::alive(weapon)) return false;
    const std::string cls = ue::name_of((API::UObject*)weapon->get_class());
    for (const char* name : settings::RELOAD_GUN_CLASSES)
        if (cls.find(name) != std::string::npos) return true;
    return false;
}

int rounds(API::UObject* weapon) {
    if (!known_gun(weapon)) return -1;
    int32_t n = 0;
    std::memcpy(&n, (const uint8_t*)weapon + settings::CLIP_ROUNDS_OFFSET, sizeof n);
    return n;
}

void check(API::UObject* weapon, const char* when) {
    const int n = rounds(weapon);
    if (n < 0) return;
    uint8_t any = 2;   // 2 = the game's function could not be asked
    ue::call_ret(weapon, L"HasAnyAmmoInClip", {}, any);
    ++g_checks;
    const bool agree = any == 2 || (any == 1) == (n > 0);
    if (!agree) ++g_disagree;
    LOGI("%s ammo: %s: %d round(s) at +0x%X, the game says ammo in clip %d -> %s (%d of %d checks disagreed)", TAG, when, n,
         (unsigned)settings::CLIP_ROUNDS_OFFSET, any, agree ? "agree" : "DISAGREE", g_disagree, g_checks);
}


void set_rounds(API::UObject* weapon, int n) {
    if (!known_gun(weapon)) return;
    const int32_t v = n < 0 ? 0 : n;
    std::memcpy((uint8_t*)weapon + settings::CLIP_ROUNDS_OFFSET, &v, sizeof v);
}

int clip_size(API::UObject* weapon) {
    auto* p = ue::prop<int32_t>(weapon, L"WeaponClipSize");
    return p != nullptr && *p > 0 ? *p : settings::CLIP_SIZE_FALLBACK;
}

namespace {
API::UObject* items() {
    auto** i = ue::prop<API::UObject*>(API::get()->get_local_pawn(0), L"Items");
    return i != nullptr && ue::alive(*i) ? *i : nullptr;
}
API::FName ammo_row(API::UObject* weapon) {   // WeaponAmmoItem is an FDataTableRowHandle: the table pointer, then the row name
    auto* p = weapon != nullptr ? weapon->get_property_data<uint8_t>(L"WeaponAmmoItem") : nullptr;
    if (p != nullptr) {
        API::FName n;
        std::memcpy(&n, p + sizeof(void*), sizeof n);
        if (!ue::is_none(n)) return n;
    }
    return ue::name(settings::AMMO_ROW_FALLBACK);
}
} // namespace

int carried(API::UObject* weapon) {
    API::UObject* it = items();
    int32_t n = -1;
    if (it == nullptr || !ue::call_ret(it, L"GetItemCount", {ammo_row(weapon)}, n)) return -1;
    return n < 0 || n > 100000 ? -1 : n;
}

int take_carried(API::UObject* weapon, int n) {
    if (n <= 0) return 0;
    API::UObject* it = items();
    if (it == nullptr) return 0;
    const int before = carried(weapon);
    if (before == 0) return 0;
    if (before > 0 && n > before) n = before;
    if (!ue::call(it, L"RemoveItem", {ammo_row(weapon), (int32_t)n, false})) return 0;
    const int after = carried(weapon);
    return before >= 0 && after >= 0 ? before - after : n;
}

void out_of_ammo_visual(API::UObject* weapon, bool empty) {
    if (!gun::is_pistol(weapon)) return;   // 2026-12-23: the empty pose is the pistol's alone (a refusal line per sawn-off draw before)
    auto** m = ue::prop<API::UObject*>(weapon, L"Mesh");
    auto** anim = m != nullptr && ue::alive(*m) ? ue::prop<API::UObject*>(*m, L"AnimScriptInstance") : nullptr;
    if (anim != nullptr && ue::alive(*anim)) ue::call(*anim, L"SetOutOfAmmo", {empty});
}

void fill(API::UObject* weapon, int n) {
    set_rounds(weapon, n);
    out_of_ammo_visual(weapon, n <= 0);
    check(weapon, "filled");
}

namespace {
// The game's list of the rounds in every stored gun: a map from the weapon's row name to a count, 20 bytes an entry (name 8,
// count 4, the map's own links 8), found by name on the ranged combat part [verified-live 2026-12-25: pistol, shotgun, rifle
// and "None" in it; recon/2026-12-25-pictures-and-empty-hand/roundslist.py]. Only an entry that is there is written.
struct RoundsEntry { int32_t name[2]; int32_t count; int32_t links[2]; };
static_assert(sizeof(RoundsEntry) == 20 && sizeof(API::FName) == 8);
struct RoundsMap { RoundsEntry* data; int32_t num, max; };

RoundsEntry* listed_gun() {
    API::UObject* sub = gun::ranged_part();
    auto** combat = ue::prop<API::UObject*>(gun::pawn(), L"Combat");
    auto* cls = ue::find_class(settings::WEAPON_MANAGER_CLASS);
    API::UObject* manager = nullptr;
    API::FName row{};
    if (sub == nullptr || combat == nullptr || *combat == nullptr || cls == nullptr) return nullptr;
    if (!ue::call_ret(*combat, L"FindSubcomponentByClass", {(API::UObject*)cls}, manager) || !ue::alive(manager)) return nullptr;
    if (!ue::call_ret(manager, L"GetEquippedWeaponName", {}, row) || ue::is_none(row)) return nullptr;
    auto* map = sub->get_property_data<RoundsMap>(L"WeaponsAmmoCounts");
    if (map == nullptr || map->data == nullptr || map->num < 1 || map->num > settings::ROUNDS_LIST_MAX || map->max < map->num) return nullptr;
    for (int i = 0; i < map->num; ++i)
        if (std::memcmp(map->data[i].name, &row, sizeof row) == 0) return &map->data[i];
    return nullptr;
}
} // namespace

bool filling() { return g_filling; }

void pistol_comes_with(int n) { g_pistol_comes_with = n > settings::ROUNDS_LIST_COUNT_MAX ? settings::ROUNDS_LIST_COUNT_MAX : n; }

void tick(float delta) {
    static LoadedRounds seen;
    static OwedRounds owed;
    static API::UObject* pawn_was = nullptr;
    static int said = 0;
    if (API::UObject* pawn = gun::pawn(); pawn != pawn_was) { pawn_was = pawn; owed.forget(); g_pistol_comes_with = 0; }
    API::UObject* w = newgun::in_hand() ? nullptr : gun::equipped();   // ours keep their own count
    const int n = w != nullptr ? rounds(w) : -1;
    const int write = seen.tick(n < 0 ? nullptr : w, n, delta);
    const void* kind = n < 0 ? nullptr : (const void*)w->get_class();
    if (g_pistol_comes_with > 0 && n >= 0 && gun::is_pistol(w)) {
        owed.comes_with(kind, g_pistol_comes_with);
        LOGI("%s ammo: the placed pistol is in the hand with %d round(s): it comes with %d, given if it is empty and was never fired", TAG, n, g_pistol_comes_with);
        g_pistol_comes_with = 0;
    }
    if (const int back = owed.tick(n < 0 ? nullptr : w, kind, n, owed.owed > 0 && kind == owed.kind && listed_gun() != nullptr, delta); back > 0) {
        fill(w, back);
        LOGI("%s ammo: a never-fired gun was empty in the hand: its %d round(s) are in it (F-779, SH2-151)", TAG, back);
    }
    g_filling = owed.filling(n < 0 ? nullptr : w, kind, n);
    if (g_filling) out_of_ammo_visual(w, false);   // the game shows a gun with 0 rounds with its slide locked back
    if (write < 0) return;
    RoundsEntry* e = listed_gun();
    if (e == nullptr || e->count < 0 || e->count > settings::ROUNDS_LIST_COUNT_MAX || write > settings::ROUNDS_LIST_COUNT_MAX) {
        owed.owe(kind, write);
        if (said++ < 40) LOGI("%s ammo: loaded by hand: %d round(s) in the gun; the game's list has no entry for it yet (a new gun): kept by us until its first shot", TAG, write);
        return;
    }
    const int was = e->count;
    e->count = write;
    if (said++ < 40) LOGI("%s ammo: loaded by hand: %d round(s) in the gun, the game's list %d -> %d (kept through a put-away)", TAG, write, was, write);
}

} // namespace sh2vr::ammo
