// newgun.cpp -- see newgun.h.
//
// b167 (2026-12-22, pretend headset) [verified-live 2026-12-22, n=1 run]: a second WeaponPistol_BP_C made with the
// engine's deferred spawn, hung where the game's pistol hangs and written into SHWeaponManageCmbSubcomp.EquippedWeapon
// IS the weapon in hand to the game: the ranged part names it as its gun, the weapon's own fire shoots it, the
// headset's right trigger fires it through fire.cpp (OnFirePerformed and the shell ran), its rounds count down apart
// from the real pistol's. Its row name reads None. When the game unequips, it detaches whatever sits in the slot and
// spawns a FRESH pistol at the next equip (rounds from the game's own store: 10, not ours), so:
//   - draw: the game equips its Pistol, then ours takes the slot and the game's actor waits, hidden;
//   - away: the game's actor goes back into the slot BEFORE the game's unequip, ours is destroyed, its rounds kept here;
//   - the game unequipping by itself with ours in the slot: ours and the hidden one are both cleared away.
// b168: the look. The gun's own mesh hidden; parts from a text file, one component per part, placed in the gun mesh's
// own frame (so a part can be moved with the game running): sh2vr_newgun_parts.txt (gunparts.h says how a line reads).
//
// Part 3 (2026-12-22 evening, written with NO game running) [compile-verified 2026-12-22; nothing below has run]:
//   - the parts may come from mesh files (gunparts.cpp), and four named ones move: `hammer` and `trigger` with a shot,
//     the `drum` a sixth of a turn per shot, the `crane` swings the drum out for the reload. The numbers that say how
//     far are `set` lines of the parts file (swing_deg, hammer_deg, trigger_deg, drum_step_deg), so a wrong direction
//     is put right with the game running;
//   - its OWN ammo: a count kept by the plugin (the state file's `carried`), filled from ammo boxes lying at the places
//     of sh2vr_newgun_ammo.txt (x y z yaw count, one box a line), each taken once by a right grip like the gun itself.
//     The pistol's rounds are no longer spent (revolver.cpp asks here);
//   - the draw WITHOUT the game's pistol: when the game says no to its own Pistol (James has none), ours goes into the
//     empty slot alone, and the pistol's class is loaded by us when it is not in memory (ue::load_class).
//
// Part 4 (2026-12-23, written with NO game running) [compile-verified 2026-12-23; not run yet]:
//   - a TABLE of guns (DEFS) and a state block per gun (Gun): the revolver on the pistol's class and the sawn-off on the
//     shotgun's. At most one of ours is in the slot at a time. A dev command's first word may name the gun (none = the
//     revolver); the state file keeps the revolver's plain keys and prefixed ones for the others (`sawnoff.owned 1`);
//   - the draw's hitch (40 - 55 ms at every draw, measured 2026-12-22): at the put-away our actor is no longer destroyed
//     but KEPT, hidden, with its parts; the next draw shows it again and builds nothing (`keep 0` = as before, to
//     compare). The parts are built again only when the parts text changed, a part died, or `look` is sent. Every draw
//     logs how long it took.
// b175 (2026-12-23, after b174 ran on the real headset: first draw 115 ms, every later one 0.2 - 0.5 ms):
//   - the FIRST draw's cost moved to the level's start: a gun James owns is made, given its look and kept hidden a few
//     seconds after he is in play (`warm`), so no draw builds anything;
//   - a drawn gun stays hidden until the VR pack has moved its mesh from the body's hand onto the VR arm (the pack
//     does that every 200 ms: until then the parts hung at the hip, then jumped), at most SHOW_WAIT_S;
//   - the put-away no longer shows the game's own gun for the frames before the game takes it away;
//   - hammer and trigger move on every gun that has those parts; `part <name> <degrees>` holds a named part turned
//     (for pictures; `part - 0` lets go).
#include "newgun.h"
#include "bridge.h"
#include "moveweapon.h"
#include "traversalview.h"

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "ammo.h"
#include "controllers.h"
#include "fileseen.h"
#include "gameprofile.h"
#include "gun.h"
#include "devhit.h"
#include "gunname.h"
#include "gunparts.h"
#include "input.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

#include "newgun_impl.h"

namespace sh2vr::newgun {

namespace detail {
Gun g_guns[GUN_COUNT];
API::UObject* g_warm_pawn = nullptr;  // the pawn whose time in play g_warm_s counts
float g_warm_s = 0.0f;
bool g_guns_ready = false;
bool g_state_read = false;
bool g_keep = true;                   // a gun put away is kept, hidden, with its parts (false: destroyed, as until b173)
bool g_names = true;   // 2026-12-25 (SH2-127): ours carry the empty hand's name (gunname.h)
float g_since = CHECK_S;
FileSeen g_seen;

void ready_guns() {
    if (g_guns_ready) return;
    g_guns_ready = true;
    for (int i = 0; i < GUN_COUNT; ++i) { g_guns[i].def = &DEFS[i]; g_guns[i].rounds = DEFS[i].clip; }
}
Gun* by_name(std::string_view name) {
    ready_guns();
    for (auto& g : g_guns) if (name == g.def->name) return &g;
    return nullptr;
}

double ms_since(Clock::time_point t0) { return std::chrono::duration<double, std::milli>(Clock::now() - t0).count(); }

std::wstring folder() { return appdata_dir() + L"\\" + settings::PROFILE_DIR; }
std::wstring file(const wchar_t* name) { return folder() + L"\\" + name; }
std::wstring file(const Gun& g, const wchar_t* end) { return folder() + L"\\" + g.def->stem + end; }
std::string text_of(const std::wstring& path) {
    std::ifstream f(path, std::ios::binary);
    return f ? std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()) : std::string();
}

bool changed(const std::wstring& p) {   // a line left from an earlier run is not run at the next start (F-606, SH2-138)
    WIN32_FILE_ATTRIBUTE_DATA a{};
    const bool there = GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a) != 0;
    return g_seen.changed(there, (static_cast<unsigned long long>(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime);
}

API::UObject* manager() {
    auto** c = ue::prop<API::UObject*>(gun::pawn(), L"Combat");
    auto* cls = ue::find_class(settings::WEAPON_MANAGER_CLASS);
    API::UObject* sub = nullptr;
    if (c == nullptr || *c == nullptr || cls == nullptr || !ue::call_ret(*c, L"FindSubcomponentByClass", {(API::UObject*)cls}, sub)) return nullptr;
    return ue::alive(sub) ? sub : nullptr;
}
API::UObject** held_slot() { return ue::prop<API::UObject*>(manager(), L"EquippedWeapon"); }

// SH2-114 (F-555), the cause, 2026-12-25: when the GAME empties the hand (the save menu, a scene) it destroys the actor it finds in its
// slot, and that is ours. A destroyed actor stays in memory for up to a minute: it still answers, but has no name, hangs on nothing
// and none of its pieces is drawn. Kept "for the next draw" it came out as an invisible gun
// SH2-204: what this module removes is kept by its name; a bare address here must not compile
static_assert(std::is_same_v<decltype(Gun::actor), ue::Kept> && std::is_same_v<decltype(Gun::theirs), ue::Kept>);
bool dead(API::UObject* a) {
    // asked from outside: the engine runs no function of a destroyed object, its own IsActorBeingDestroyed comes back "no" (b189, 3 of 3)
    return !ue::valid(a);
}
void forget(Gun& g) {   // the actor is gone or going: the next look makes a new one, hidden and ready (WARM_AFTER_S)
    g.actor = nullptr;
    g.look = gunparts::Built{};
    g.look_text.clear();
    g.open = false;
    g.warm_pawn = nullptr;
}

// 2026-12-25 (SH2-129): the game empties the hand for its save menu and afterwards gives back "the pistol": the one that stood behind
// ours. The gun James held comes back instead, unless the player reached for a holster since
struct GiveBack {
    Gun* gun = nullptr;
    API::UObject* pawn = nullptr;
    unsigned long long player_at = 0;   // the last right grip at a holster: from then on the hand is as the player wants it
    void game_took(Gun& g) { if (GetTickCount64() - player_at > settings::GIVE_BACK_PLAYER_MS) { gun = &g; pawn = gun::pawn(); } }
    void player() { gun = nullptr; player_at = GetTickCount64(); }
} g_give_back;

bool out(const Gun& g) { auto** s = held_slot(); return s != nullptr && g.actor != nullptr && *s == g.actor; }
Gun* gun_out() {   // the one of ours in the manager's slot, or nullptr
    ready_guns();
    auto** s = held_slot();
    if (s == nullptr || *s == nullptr) return nullptr;
    for (auto& g : g_guns) if (g.actor == *s) return &g;
    return nullptr;
}
// a gun of the class this one of ours stands in for (the game's own, or ours)
bool of_class(API::UObject* w, const Gun& g) {
    return ue::alive(w) && ue::name_of((API::UObject*)w->get_class()).find(g.def->class_word) != std::string::npos;
}

std::string row_of(API::UObject* w) {
    API::FName n{};
    return ue::alive(w) && ue::call_ret(w, L"GetItemDataRowName", {}, n) ? narrow(ue::str(n)) : "?";
}

void describe(const char* who, API::UObject* w) {
    if (!ue::alive(w)) { LOGI("%s newgun: %s: none", TAG, who); return; }
    API::UObject* root = nullptr; API::UObject* parent = nullptr; API::FName sock{}; API::UObject* owner = nullptr;
    ue::call_ret(w, L"K2_GetRootComponent", {}, root);
    if (root != nullptr) { ue::call_ret(root, L"GetAttachParent", {}, parent); ue::call_ret(root, L"GetAttachSocketName", {}, sock); }
    ue::call_ret(w, L"GetOwnerCharacter", {}, owner);
    uint8_t ready = 2, hidden = 2;
    // 2026-12-23: only a ranged weapon is asked (a plank standing behind ours has no IsFireReady: one refusal line a status)
    if (auto* cls = w->get_class(); cls != nullptr && cls->find_function(L"IsFireReady") != nullptr) ue::call_ret(w, L"IsFireReady", {}, ready);
    ue::call_ret(w, L"IsMeshHidden", {}, hidden);
    ue::Vec3 at{};
    ue::call_ret(w, L"K2_GetActorLocation", {}, at);
    LOGI("%s newgun: %s: %s | row %s | rounds %d of %d | on %s socket %s | owner character %s | fire ready %d | mesh hidden %d | at %.0f %.0f %.0f", TAG, who,
         ue::name_of(w).c_str(), row_of(w).c_str(), ammo::rounds(w), ammo::clip_size(w), ue::name_of(parent).c_str(), narrow(ue::str(sock)).c_str(),
         owner != nullptr ? "set" : "NULL", ready, hidden, at.x, at.y, at.z);
}

void status(Gun& g) {
    API::UObject* wm = manager();
    auto** slot = held_slot();
    API::FName eq{};
    if (wm != nullptr) ue::call_ret(wm, L"GetEquippedWeaponName", {}, eq);
    LOGI("%s newgun: status (%s): the manager holds %s (its name for it: %s); the ranged part's gun: %s; ours in hand: %s; rounds kept %d; own ammo carried %d; parts %d (%d triangle(s) from files); boxes lying %d; our actor %s", TAG,
         g.def->name, slot != nullptr ? ue::name_of(*slot).c_str() : "no slot", narrow(ue::str(eq)).c_str(), ue::name_of(gun::equipped()).c_str(), out(g) ? "YES" : "no", g.rounds, g.carried,
         (int)g.look.parts.size(), g.look.triangles, (int)g.boxes.size(), !ue::alive(g.actor) ? "none" : out(g) ? "in the slot" : "kept, hidden");
    describe("the game's", slot != nullptr && *slot != g.actor ? *slot : g.theirs);
    describe("ours", g.actor);
}

// ---- owned / rounds / own ammo, kept between runs ----
// the revolver's keys are plain (as b173 wrote them); every other gun's carry its name: `sawnoff.owned 1`
void save_state() {
    std::ofstream f(file(STATE_FILE), std::ios::trunc);
    for (int i = 0; i < GUN_COUNT; ++i) {
        const Gun& g = g_guns[i];
        const std::string pre = i == 0 ? std::string() : std::string(g.def->name) + ".";
        f << pre << "owned " << (g.owned ? 1 : 0) << "\n" << pre << "rounds " << g.rounds << "\n" << pre << "carried " << g.carried << "\n" << pre << "boxes " << g.boxes_taken << "\n";
    }
}
void read_state() {
    ready_guns();
    g_state_read = true;
    std::ifstream f(file(STATE_FILE));
    std::string k; long long v = 0;
    while (f >> k >> v) {
        Gun* g = &g_guns[0];
        if (const size_t dot = k.find('.'); dot != std::string::npos) { g = by_name(k.substr(0, dot)); k = k.substr(dot + 1); }
        if (g == nullptr) continue;
        if (k == "owned") g->owned = v != 0;
        else if (k == "rounds" && v >= 0 && v <= CLIP_MAX) g->rounds = (int)v;
        else if (k == "carried" && v >= 0 && v <= CARRIED_MAX) g->carried = (int)v;
        else if (k == "boxes" && v >= 0) g->boxes_taken = (unsigned)v;
    }
    for (const auto& g : g_guns)
        LOGI("%s newgun: state%s%s: owned %d, %d round(s) in it, %d of its own carried, ammo boxes taken (bits) %u", TAG, &g == &g_guns[0] ? "" : " of ", &g == &g_guns[0] ? "" : g.def->label,
             g.owned ? 1 : 0, g.rounds, g.carried, g.boxes_taken);
}

// ---- the look ----
void sockets(Gun& g) {   // the gun mesh's sockets in the mesh's own frame: what the parts file's numbers are measured against
    API::UObject* m = gun::mesh(ue::alive(g.actor) ? g.actor : gun::equipped());
    if (m == nullptr) { LOGW("%s newgun: sockets: no gun mesh", TAG); return; }
    LOGI("%s newgun: sockets of %s (%s):", TAG, ue::name_of(m).c_str(), ue::alive(g.actor) ? g.def->label : "the gun in hand");
    for (const wchar_t* s : LOOK_SOCKETS) {
        bool there = false;
        ue::Transform t{};
        if (!ue::call_ret(m, L"DoesSocketExist", {ue::name(s)}, there) || !there) continue;
        if (!ue::call_ret(m, L"GetSocketTransform", {ue::name(s), SPACE_COMPONENT}, t)) continue;
        const ue::Rot r = gun::rot_of(t);
        LOGI("%s newgun: socket %ls in the mesh's frame: %.2f %.2f %.2f cm, pitch %.1f yaw %.1f roll %.1f", TAG, s, t.pos.x, t.pos.y, t.pos.z, r.pitch, r.yaw, r.roll);
    }
}

void reset_motion(Gun& g) {
    g.shot_t = -1.0f; g.last_rounds = -1; g.turn = g.turn_from = g.turn_to = 0.0;
    g.swing = g.open ? 1.0 : 0.0;
    for (double& d : g.posed) d = 1e9;
}

void look(Gun& g) {
    const auto t0 = Clock::now();
    gunparts::destroy(g.look);
    g.look_text.clear();
    reset_motion(g);
    if (!ue::alive(g.actor)) return;
    API::UObject* m = gun::mesh(g.actor);
    if (m == nullptr) { LOGW("%s newgun: look: no gun mesh", TAG); return; }
    const std::string text = text_of(file(g, PARTS_END));
    if (text.empty()) { LOGI("%s newgun: look: no %ls%ls: the game's own mesh stays", TAG, g.def->stem, PARTS_END); return; }
    gunparts::build(g.actor, m, text, folder(), g.look);
    g.look_text = text;
    const int made = (int)g.look.parts.size();
    ue::call(g.actor, L"SetMeshHidden", {made > 0, gun::pawn()});
    uint8_t hidden = 2;
    ue::call_ret(g.actor, L"IsMeshHidden", {}, hidden);
    LOGI("%s newgun: look: %d part(s) made (%d triangle(s) from mesh files), %d line(s) not understood or not made; moving: drum %s, crane %s, hammer %s, trigger %s; the game's own mesh hidden %d; built in %.1f ms", TAG,
         made, g.look.triangles, g.look.bad, g.look.find("drum") ? "yes" : "no", g.look.find("crane") ? "yes" : "no", g.look.find("hammer") ? "yes" : "no", g.look.find("trigger") ? "yes" : "no", hidden, ms_since(t0));
}
// the look as it stands is still the parts file's: every part alive and the text the same
bool look_stands(Gun& g, const std::string& text) {
    if (g.look.parts.empty() || text != g.look_text) return false;
    for (const auto& p : g.look.parts) if (!ue::alive(p.comp)) return false;
    return true;
}

// the four moving parts set to where they belong now; the engine is only asked when a value changed
void pose(Gun& g, double hammer, double trigger, double swing, double turn) {
    const double want[4] = {hammer, trigger, swing, turn};
    const bool moved[4] = {std::fabs(want[0] - g.posed[0]) > 1e-4, std::fabs(want[1] - g.posed[1]) > 1e-4, std::fabs(want[2] - g.posed[2]) > 1e-4, std::fabs(want[3] - g.posed[3]) > 1e-4};
    for (int i = 0; i < 4; ++i) g.posed[i] = want[i];
    auto set = [](gunparts::Part* p, ue::Vec3 at, ue::Rot r) { if (p != nullptr && ue::alive(p->comp)) ue::call(p->comp, L"K2_SetRelativeLocationAndRotation", {at, r, false}); };
    if (moved[0]) if (auto* p = g.look.find("hammer")) set(p, p->at, {p->rot.pitch + g.look.get("hammer_deg", HAMMER_DEG) * hammer, p->rot.yaw, p->rot.roll});
    if (moved[1]) if (auto* p = g.look.find("trigger")) set(p, p->at, {p->rot.pitch + g.look.get("trigger_deg", TRIGGER_DEG) * trigger, p->rot.yaw, p->rot.roll});
    if (moved[2]) if (auto* p = g.look.find("crane")) set(p, p->at, {p->rot.pitch, p->rot.yaw, p->rot.roll + g.look.get("swing_deg", SWING_DEG) * swing});
    if (moved[2] || moved[3]) if (auto* p = g.look.find("drum")) {
        if (p->on_crane) set(p, p->at, {p->rot.pitch, p->rot.yaw, p->rot.roll + turn});   // it rides on the crane and turns about the barrel's line
        else set(p, {p->at.x, p->at.y - DRUM_SWING_CM * swing, p->at.z - 1.0 * swing}, p->rot);   // the shapes' drum: it only stands out
    }
}

void shot_seen(Gun& g) {
    g.shot_t = 0.0f;
    g.turn_from = g.turn = g.turn_to;   // a shot before the last turn ended: that turn is taken as done
    g.turn_to = g.turn_from + g.look.get("drum_step_deg", DRUM_STEP_DEG);
}

void animate(Gun& g, float delta) {
    if (!out(g) || !ue::alive(g.actor) || g.look.parts.empty()) return;
    if (!g.held_part.empty() && !g.held_set) {   // `part <name> <deg>`: a named part held turned (its pitch), for pictures
        g.held_set = true;
        if (auto* p = g.look.find(g.held_part.c_str()); p != nullptr && ue::alive(p->comp)) ue::call(p->comp, L"K2_SetRelativeLocationAndRotation", {p->at, ue::Rot{p->rot.pitch + g.held_deg, p->rot.yaw, p->rot.roll}, false});
        for (double& d : g.posed) d = 1e9;
    }
    const int n = ammo::rounds(g.actor);
    if (g.last_rounds > 0 && n == g.last_rounds - 1 && !g.open) shot_seen(g);   // one round less with the cylinder shut = a shot
    g.last_rounds = n;
    double hammer = n > 0 ? 1.0 : 0.0, trigger = 0.0;   // at rest: cocked while there is a round, down when empty
    if (g.shot_t >= 0.0f) {
        g.shot_t += delta;
        const double k = std::clamp((double)(g.shot_t - HAMMER_DOWN_S) / RECOCK_S, 0.0, 1.0);
        hammer = n > 0 ? k : 0.0;
        g.turn = g.turn_from + (g.turn_to - g.turn_from) * k;
        trigger = std::clamp(1.0 - (double)g.shot_t / TRIGGER_BACK_S, 0.0, 1.0);
        if (k >= 1.0 && trigger <= 0.0) { g.shot_t = -1.0f; g.turn = g.turn_to = g.turn_from = std::fmod(g.turn_to, 360.0); }
    }
    const double step = (double)delta / SWING_S;
    g.swing = g.open ? std::fmin(1.0, g.swing + step) : std::fmax(0.0, g.swing - step);
    pose(g, hammer, trigger, g.swing_held >= 0.0 ? g.swing_held : g.swing, g.turn);   // b266: Enhanced VR Presence's pull holds the cylinder part-way
}

// ---- the gun ----
// hung where the game's own gun hangs, if one is out; else on the pawn's mesh at the hand's socket
void attach(Gun& g) {
    API::UObject* pawn = gun::pawn();
    API::UObject* parent = nullptr; API::FName sock = ue::name(L"hand_r_socket");
    auto** slot = held_slot();
    API::UObject* root = nullptr;
    if (slot != nullptr && ue::alive(*slot) && *slot != g.actor && ue::call_ret(*slot, L"K2_GetRootComponent", {}, root) && root != nullptr) {
        ue::call_ret(root, L"GetAttachParent", {}, parent);
        ue::call_ret(root, L"GetAttachSocketName", {}, sock);
    }
    if (parent == nullptr) { auto** m = ue::prop<API::UObject*>(pawn, L"Mesh"); parent = m != nullptr ? *m : nullptr; }
    if (parent != nullptr) ue::call(g.actor, L"K2_AttachToComponent", {parent, sock, ATTACH_SNAP, ATTACH_SNAP, ATTACH_KEEP_WORLD, false});
}

bool spawn(Gun& g) {
    if (!dead(g.actor)) {   // kept from the last time: hung again (the hand's parent may be another by now); whoever draws it shows it
        attach(g);
        return true;
    }
    g.actor = nullptr;
    g.look = gunparts::Built{};
    g.look_text.clear();
    API::UObject* pawn = gun::pawn();
    auto* cls = ue::find_class(g.def->base_class);
    if (cls == nullptr) {   // James has no gun of that class on this save: the class is not in memory, the engine loads it for us
        cls = ue::load_class(g.def->base_asset);
        LOGI("%s newgun: spawn: the class of the game's %ls was not in memory: %s", TAG, g.def->base_row, cls != nullptr ? "loaded by us" : "and could NOT be loaded");
    }
    auto* gs = ue::cdo(L"Class /Script/Engine.GameplayStatics");
    if (pawn == nullptr || cls == nullptr || gs == nullptr) { LOGW("%s newgun: spawn: no pawn / class / statics (%p %p %p)", TAG, (void*)pawn, (void*)cls, (void*)gs); return false; }
    ue::Transform t{};
    ue::call_ret(pawn, L"K2_GetActorLocation", {}, t.pos);
    API::UObject* a = nullptr;
    if (!ue::call_ret(gs, L"BeginDeferredActorSpawnFromClass", {pawn, (API::UObject*)cls, t, SPAWN_ALWAYS, pawn}, a) || a == nullptr) { LOGW("%s newgun: spawn: the engine made no actor", TAG); return false; }
    if (auto** oc = ue::prop<API::UObject*>(a, L"OwnerCharacter")) *oc = pawn;   // before BeginPlay, as the game's own spawn would
    API::UObject* done = nullptr;
    ue::call_ret(gs, L"FinishSpawningActor", {a, t}, done);
    g.actor = a;
    if (g_names) gunname::lend(a);   // 2026-12-25 (SH2-127): without a name the first dodge crashes the game
    ue::call(a, L"SetActorHiddenInGame", {true});   // hidden until a draw shows it
    attach(g);
    LOGI("%s newgun: spawned %s (%s)", TAG, ue::name_of(a).c_str(), g.def->label);
    return true;
}

void swap(Gun& g, bool in, bool show_theirs = true) {
    auto** slot = held_slot();
    if (slot == nullptr) { LOGW("%s newgun: swap: no weapon manager slot", TAG); return; }
    if (in) {
        if (!ue::alive(g.actor)) { LOGW("%s newgun: swap: spawn first", TAG); return; }
        if (*slot == g.actor) return;
        g.theirs = *slot;
        if (ue::alive(g.theirs)) ue::call(g.theirs, L"SetActorHiddenInGame", {true});
        *slot = g.actor;
        g.was_in_hand = true;
    } else {
        if (*slot != g.actor) return;
        *slot = ue::alive(g.theirs) ? g.theirs : nullptr;
        if (show_theirs && ue::alive(g.theirs)) ue::call(g.theirs, L"SetActorHiddenInGame", {false});
        g.theirs = nullptr;
        g.was_in_hand = false;
        g.show_wait = -1.0f;
    }
    LOGI("%s newgun: %s", TAG, in ? "ours swapped INTO the manager's slot" : "the game's own gun put back");
}

void destroy_ours(Gun& g) {
    if (ue::alive(g.actor)) ue::destroy_actor(g.actor, "newgun.cpp");
    g.actor = nullptr;
    g.look = gunparts::Built{};
    g.look_text.clear();
    g.open = false;
}
// put away: kept, hidden, with its parts (the next draw builds nothing), or destroyed as until b173
void put_by(Gun& g) {
    g.open = false;
    if (g_keep && ue::alive(g.actor)) ue::call(g.actor, L"SetActorHiddenInGame", {true});
    else destroy_ours(g);
}

void finish_draw(Gun& g) {   // the game's gun is in the slot (or the game has none: the slot is empty): ours takes the place
    const auto t0 = Clock::now();
    const bool kept = ue::alive(g.actor);
    if (!spawn(g)) {   // no gun of ours to show: whatever the game has in the slot must be seen (step_aside left it hidden)
        if (auto** slot = held_slot(); slot != nullptr && ue::alive(*slot)) ue::call(*slot, L"SetActorHiddenInGame", {false});
        return;
    }
    swap(g, true);
    const bool stands = look_stands(g, text_of(file(g, PARTS_END)));
    if (stands) reset_motion(g); else look(g);
    const int clip = std::clamp((int)g.look.get("clip", g.def->clip), 1, CLIP_MAX);
    if (auto* p = ue::prop<int32_t>(g.actor, L"WeaponClipSize")) *p = clip;
    g.rounds = std::clamp(g.rounds, 0, clip);
    ammo::fill(g.actor, g.rounds);
    g.show_parent = nullptr;
    if (API::UObject* m = gun::mesh(g.actor)) ue::call_ret(m, L"GetAttachParent", {}, g.show_parent);
    g.show_wait = SHOW_WAIT_S;
    g.show_t0 = Clock::now();
    LOGI("%s newgun: DRAWN: %s is the weapon in hand, %d round(s) of %d, %d of its own carried%s; the draw took %.1f ms (the actor %s, the parts %s)", TAG, g.def->label, g.rounds, clip, g.carried,
         ue::alive(g.theirs) ? "" : " (ALONE: no gun of the game's stands behind it)", ms_since(t0), kept ? "kept from before" : "made new", stands ? "kept" : "built");
    status(g);
}

// the one of ours in hand leaves it: its rounds kept, the game's own gun back in the slot, still hidden (or the slot empty)
void step_aside(Gun& g) {
    g.rounds = ammo::rounds(g.actor);
    save_state();
    swap(g, false, false);
    put_by(g);
}

unsigned long long g_draw_asked_at = 0;
void draw(Gun& g) {
    g_give_back.gun = nullptr;
    g_draw_asked_at = GetTickCount64();
    if (out(g)) { LOGI("%s newgun: draw: already in hand", TAG); return; }
    API::UObject* wm = manager();
    auto** slot = held_slot();
    if (wm == nullptr || slot == nullptr) { LOGW("%s newgun: draw: no weapon manager", TAG); return; }
    for (auto& o : g_guns) if (&o != &g) o.draw_wait = -1.0f;   // the last one asked for is the one that comes
    // SH2-109 (2026-12-23): another of ours in hand makes room by itself (until then the draw stopped here and only the buzz
    // came). The game's gun behind it is back in the slot by then, so the rest is the game's ordinary change of weapon
    if (Gun* other = gun_out()) {
        step_aside(*other);
        LOGI("%s newgun: draw: %s steps aside with %d round(s) for %s", TAG, other->def->label, other->rounds, g.def->label);
    }
    if (ue::alive(*slot) && of_class(*slot, g)) { finish_draw(g); return; }
    bool ok = false;
    ue::call_ret(wm, L"RequestEquipWeapon", {ue::name(g.def->base_row), true}, ok);
    LOGI("%s newgun: draw: asked the game for its %ls first (it said %d)", TAG, g.def->base_row, ok ? 1 : 0);
    if (!ok) { finish_draw(g); return; }   // the game has none to give (or will not now): ours alone, no waiting
    g.draw_wait = DRAW_WAIT_S;
}

void away(Gun& g) {
    if (!out(g)) { LOGI("%s newgun: away: not in hand", TAG); return; }
    step_aside(g);   // the game's own gun is back in the slot, still hidden, so the game's unequip is its ordinary one
    bool ok = false;
    if (API::UObject* wm = manager()) ue::call_ret(wm, settings::UNEQUIP_FN, {true}, ok);
    if (!ok) { auto** slot = held_slot(); if (slot != nullptr && ue::alive(*slot)) ue::call(*slot, L"SetActorHiddenInGame", {false}); }   // the game kept its gun out: it must be seen
    LOGI("%s newgun: AWAY: %s put away with %d round(s) (%s); the game's unequip said %d", TAG, g.def->label, g.rounds, ue::alive(g.actor) ? "kept, hidden" : "destroyed", ok ? 1 : 0);
    status(g);
}

// every frame: the game took the slot back by itself (its own unequip, a weapon switch, a load)
void watch(Gun& g) {
    if (!g.actor.was_set()) return;
    auto** slot = held_slot();
    if (ue::alive(g.actor) && slot != nullptr && *slot == g.actor) return;
    if (!g.was_in_hand) {
        if (ue::alive(g.actor)) return;   // kept hidden while away, or spawned by the probe's own command and not yet swapped in
        g.actor = nullptr; g.look = gunparts::Built{}; g.look_text.clear();
        LOGI("%s newgun: the kept %s went with its level: made new at the next draw", TAG, g.def->name);
        return;
    }
    if (ue::alive(g.actor)) { const int n = ammo::rounds(g.actor); if (n >= 0) g.rounds = n; }
    API::UObject* theirs = g.theirs;
    const bool died = dead(g.actor);
    if (died) forget(g); else put_by(g);   // b176: kept, hidden, like a put-away of our own (the next draw builds nothing); b189: not a dead one
    g.theirs = nullptr;
    g.was_in_hand = false;
    g_give_back.game_took(g);
    save_state();
    if (ue::alive(theirs) && (slot == nullptr || *slot != theirs)) ue::destroy_actor(theirs, "newgun.cpp");   // the hidden one nobody holds any more
    LOGI("%s newgun: the game took the slot back by itself: %s cleared away, %d round(s) kept%s", TAG, g.def->label, g.rounds, died ? "; the game destroyed it: a new one is made" : "");
}

void fire(Gun& g) {
    if (!ue::alive(g.actor)) { LOGW("%s newgun: fire: no gun of ours", TAG); return; }
    using FireFn = bool (*)(API::UObject*, bool);
    const int before = ammo::rounds(g.actor);
    auto fn = reinterpret_cast<FireFn>((*reinterpret_cast<void***>(g.actor.get()))[settings::WEAPON_VSLOT_FIRE / sizeof(void*)]);
    const bool r = fn(g.actor, true);
    LOGI("%s newgun: fire: the weapon's own fire said %d; rounds %d -> %d", TAG, r ? 1 : 0, before, ammo::rounds(g.actor));
}

// a line's first word may name the gun (`sawnoff draw`); none = the revolver
void run(const std::string& line) {
    std::istringstream in(line);
    std::string cmd; int n = 0;
    in >> cmd;
    Gun* named = by_name(cmd);
    if (named != nullptr) in >> cmd;
    Gun& g = named != nullptr ? *named : g_guns[0];
    in >> n;
    LOGI("%s newgun: command '%s' (%s)", TAG, line.c_str(), g.def->label);
    if (cmd == "draw") draw(g);
    else if (cmd == "away") away(g);
    else if (cmd == "spawn") { if (spawn(g)) ue::call(g.actor, L"SetActorHiddenInGame", {false}); status(g); }
    else if (cmd == "swap") { swap(g, true); status(g); }
    else if (cmd == "unswap") { swap(g, false); status(g); }
    else if (cmd == "fire") fire(g);
    else if (cmd == "look") look(g);
    else if (cmd == "sockets") sockets(g);
    else if (cmd == "rounds") { g.rounds = std::clamp(n, 0, CLIP_MAX); if (ue::alive(g.actor)) ammo::fill(g.actor, g.rounds); }
    else if (cmd == "clip" && ue::alive(g.actor)) { if (auto* p = ue::prop<int32_t>(g.actor, L"WeaponClipSize")) *p = n; status(g); }
    else if (cmd == "status") status(g);
    else if (cmd == "own") { g.owned = n != 0; save_state(); LOGI("%s newgun: %s owned %d", TAG, g.def->label, g.owned ? 1 : 0); }
    else if (cmd == "where") { ue::Vec3 h{}; ue::Rot r{}; if (gun::controller(controllers::RIGHT, h, r)) LOGI("%s newgun: the right hand is at %.0f %.0f %.0f (world)", TAG, h.x, h.y, h.z); }
    else if (cmd == "pickup") { if (API::UObject* p = gun::pawn()) make_pickup(g, p); }
    else if (cmd == "destroy") { swap(g, false); destroy_ours(g); status(g); }
    // part 3
    else if (cmd == "carried") { g.carried = std::clamp(n, 0, CARRIED_MAX); save_state(); LOGI("%s newgun: %s's own ammo carried: %d", TAG, g.def->label, g.carried); }
    else if (cmd == "boxes") { g.boxes_taken = (unsigned)std::max(n, 0); save_state(); if (API::UObject* p = gun::pawn()) make_boxes(g, p); }   // boxes 0 = every box lies again
    else if (cmd == "shot") { if (g.look.parts.empty()) LOGW("%s newgun: shot: no parts", TAG); else { shot_seen(g); LOGI("%s newgun: a pretend shot for the moving parts: the drum turns %.0f -> %.0f degrees", TAG, g.turn_from, g.turn_to); } }
    else if (cmd == "open") { g.open = n != 0; LOGI("%s newgun: the cylinder %s", TAG, n != 0 ? "swung out" : "shut"); }
    else if (cmd == "load") { auto* c = ue::load_class(g.def->base_asset); LOGI("%s newgun: load: the class of the game's %ls through the engine's loader: %s", TAG, g.def->base_row, c != nullptr ? ue::name_of((API::UObject*)c).c_str() : "NOT loaded"); }
    // part 4
    else if (cmd == "names") {   // 2026-12-25 (SH2-127): names 0 = ours nameless as until b187 (a dodge crashes the game), 1 = the lent name again
        g_names = n != 0;
        for (auto& o : g_guns) if (ue::alive(o.actor)) { if (g_names) gunname::lend(o.actor); else gunname::take_back(o.actor); LOGI("%s newgun: names %d: %s is now '%s'", TAG, n, o.def->label, row_of(o.actor).c_str()); }
    }
    else if (cmd == "hit") { std::istringstream again(line); std::string w, kind; float points = 5.0f; while (again >> w && w != "hit") {} again >> kind >> points; devhit::hit(kind, points); }
    else if (cmd == "keep") { g_keep = n != 0; LOGI("%s newgun: a gun put away is %s", TAG, g_keep ? "KEPT, hidden, with its parts" : "destroyed (as until b173)"); }
    else if (cmd == "part") {   // part <name> <degrees>: that part held turned by its pitch;  part - 0 = let go
        std::istringstream again(line);
        std::string w, name; double deg = 0.0;
        while (again >> w && w != "part") {}
        again >> name >> deg;
        if (!g.held_part.empty()) if (auto* p = g.look.find(g.held_part.c_str()); p != nullptr && ue::alive(p->comp)) ue::call(p->comp, L"K2_SetRelativeLocationAndRotation", {p->at, p->rot, false});
        g.held_part = name == "-" ? std::string() : name; g.held_deg = deg; g.held_set = false;
        for (double& d : g.posed) d = 1e9;
        LOGI("%s newgun: part '%s' of %s %s", TAG, name.c_str(), g.def->label, g.held_part.empty() ? "let go" : g.look.find(name.c_str()) != nullptr ? "held turned" : "is not in the parts file");
    }
    else if (cmd == "warm") { g.warm_pawn = nullptr; g_warm_s = WARM_AFTER_S; LOGI("%s newgun: %s made ready again at the next tick (if owned and not there)", TAG, g.def->label); }
    else LOGW("%s newgun: not understood (or no gun of ours yet)", TAG);
}
} // namespace detail
using namespace detail;

API::UObject* actor() { Gun* g = gun_out(); return g != nullptr && ue::alive(g->actor) ? g->actor : nullptr; }
API::UObject* actor(const char* gun) { Gun* g = by_name(gun); return g != nullptr && out(*g) && ue::alive(g->actor) ? g->actor : nullptr; }
bool in_hand() { return gun_out() != nullptr; }
bool in_hand(const char* gun) { Gun* g = by_name(gun); return g != nullptr && out(*g); }
const char* name_in_hand() { Gun* g = gun_out(); return g != nullptr ? g->def->name : ""; }
float counter_right_cm() { Gun* g = gun_out(); return g != nullptr ? g->def->counter_right_cm : 0.0f; }
bool part_place(const char* gun, const char* name, ue::Vec3& place) {
    Gun* g = by_name(gun);
    if (g == nullptr) return false;
    for (auto& p : g->look.parts) if (p.name == name && ue::alive(p.comp)) return ue::call_ret(p.comp, L"K2_GetComponentLocation", {}, place);
    return false;
}
void open_cylinder(bool open) { if (Gun* g = by_name("revolver")) g->open = open; }   // animate() swings it
bool owned(const char* gun) { Gun* g = by_name(gun); return g != nullptr && g->owned; }
int carried(const char* gun) { Gun* g = by_name(gun); return g != nullptr ? g->carried : 0; }
int carried_in_hand() { Gun* g = gun_out(); return g != nullptr ? g->carried : 0; }
void give_carried(const char* gun, int n) { if (Gun* g = by_name(gun); g != nullptr && n > 0) { g->carried = std::min(CARRIED_MAX, g->carried + n); save_state(); } }
double setting(const char* gun, const char* key, double fallback) { Gun* g = by_name(gun); return g != nullptr ? g->look.get(key, fallback) : fallback; }
bool turn_part(const char* gun, const char* part, double pitch_deg) {
    Gun* g = by_name(gun);
    gunparts::Part* p = g != nullptr ? g->look.find(part) : nullptr;
    return p != nullptr && ue::alive(p->comp) && ue::call(p->comp, L"K2_SetRelativeLocationAndRotation", {p->at, ue::Rot{p->rot.pitch + pitch_deg, p->rot.yaw, p->rot.roll}, false});
}
bool show_part(const char* gun, const char* part, bool show) {
    Gun* g = by_name(gun);
    gunparts::Part* p = g != nullptr ? g->look.find(part) : nullptr;
    if (p != nullptr) p->off = !show;
    return p != nullptr && ue::alive(p->comp) && ue::call(p->comp, L"SetVisibility", {show, false});
}
int take_carried(const char* gun, int n) {
    Gun* g = by_name(gun);
    if (g == nullptr) return 0;
    const int took = std::clamp(n, 0, g->carried);
    if (took > 0) { g->carried -= took; save_state(); }
    return took;
}
void request_draw(const char* gun) {
    if (gameprofile::vanilla()) return;   // SH2-146: the vanilla profile has no guns of ours
    Gun* g = by_name(gun);
    if (g == nullptr) { LOGW("%s newgun: no gun of ours is called '%s'", TAG, gun); return; }
    if (g->owned) draw(*g); else LOGI("%s newgun: no %s to draw: it has not been picked up", TAG, g->def->name);
}
void player_reached() { g_give_back.player(); }
void request_away() { if (Gun* g = gun_out()) away(*g); }
bool draw_asked() { return g_draw_asked_at != 0 && GetTickCount64() - g_draw_asked_at < (unsigned long long)((DRAW_WAIT_S + 0.5f) * 1000.0f); }

// F-555 (2026-12-23): the sawn-off was once found with all its pieces switched off: it fired and reloaded unseen, through every
// put-away and draw, until it was made anew [verified-live 2026-12-23, robot, n=1; the cause not found]. Whatever hides the arms
// hides all that hangs on them, a gun of ours too, and a gun moved off the arms meanwhile misses the switching on. So: the
// pieces of every gun of ours looked at once a second, and one switched off by somebody else switched on again, with a line
void pieces_tick(float delta) {
    static float since = 0.0f;
    static int said = 0;
    if ((since += delta) < settings::GUN_PIECES_CHECK_S) return;
    since = 0.0f;
    if (bridge::hands_hidden() || traversalview::arms_hidden() || moveweapon::busy()) return;   // the arms are gone on purpose: so is what they hold
    for (auto& g : g_guns) {
        if (!ue::alive(g.actor)) continue;
        if (!out(g) && dead(g.actor)) {   // destroyed a moment after the hand was emptied
            LOGI("%s newgun: the kept %s was destroyed by the game: a new one is made", TAG, g.def->name);
            forget(g);
            continue;
        }
        int found = 0;
        for (auto& p : g.look.parts) {
            bool seen = true;
            if (p.off || !ue::alive(p.comp) || !ue::call_ret(p.comp, L"IsVisible", {}, seen) || seen) continue;
            ue::call(p.comp, L"SetVisibility", {true, false});
            ue::call(p.comp, L"SetHiddenInGame", {false, false});
            ++found;
        }
        if (found > 0 && said++ < 20) LOGW("%s newgun: %d of %d piece(s) of %s were switched off by somebody else (%s): switched on again", TAG, found, (int)g.look.parts.size(), g.def->label, out(g) ? "in hand" : "put away");
    }
}

void tick(float delta) {
    if (gameprofile::vanilla()) return;   // SH2-146: no pickup laid, no dev command read, nothing of ours spawned
    if (!g_state_read) read_state();
    pieces_tick(delta);
    for (auto& g : g_guns) watch(g);
    if (g_give_back.gun != nullptr) {
        auto** slot = held_slot();
        if (gun::pawn() != g_give_back.pawn) g_give_back.gun = nullptr;   // another save, another James
        else if (slot != nullptr && ue::alive(*slot)) {
            Gun& back = *g_give_back.gun;
            g_give_back.gun = nullptr;
            if (of_class(*slot, back) && gun_out() == nullptr) {
                LOGI("%s newgun: the game gives back its %ls: %s takes its place again", TAG, back.def->base_row, back.def->label);
                finish_draw(back);
            }
        }
    }
    pickup_tick(delta);
    // b175: James in play for WARM_AFTER_S: every gun he owns that is not there yet is made, given its look and kept hidden
    API::UObject* pawn_now = gun::pawn();
    if (pawn_now != g_warm_pawn) { g_warm_pawn = pawn_now; g_warm_s = 0.0f; }
    else if (pawn_now != nullptr) g_warm_s += delta;
    for (auto& g : g_guns) {
        if (g_keep && g.owned && pawn_now != nullptr && g_warm_s >= WARM_AFTER_S && g.warm_pawn != pawn_now && g.draw_wait <= 0.0f) {
            g.warm_pawn = pawn_now;
            if (!ue::alive(g.actor) && gun_out() == nullptr && manager() != nullptr) {
                const auto t0 = Clock::now();
                if (spawn(g)) { look(g); LOGI("%s newgun: %s made ready and kept hidden (%.1f ms, %d part(s)): its first draw builds nothing", TAG, g.def->label, ms_since(t0), (int)g.look.parts.size()); }
            }
        }
        // b175: a drawn gun is shown once the pack has moved its mesh onto the VR arm (or the time is up)
        if (g.show_wait > 0.0f) {
            g.show_wait -= delta;
            API::UObject* parent = nullptr;
            if (API::UObject* m = gun::mesh(g.actor)) ue::call_ret(m, L"GetAttachParent", {}, parent);
            const bool moved = parent != nullptr && parent != g.show_parent;
            if (!out(g)) g.show_wait = -1.0f;
            else if (moved || g.show_wait <= 0.0f) {
                g.show_wait = -1.0f;
                ue::call(g.actor, L"SetActorHiddenInGame", {false});
                LOGI("%s newgun: %s shown %.0f ms after the draw (%s); its mesh hangs on %s", TAG, g.def->label, ms_since(g.show_t0), moved ? "the pack has put it on the arm" : "the time was up: nobody moved its mesh", ue::name_of(parent).c_str());
            }
        }
        animate(g, delta);
        if (g.draw_wait <= 0.0f) continue;
        g.draw_wait -= delta;
        auto** slot = held_slot();
        if (slot != nullptr && ue::alive(*slot) && of_class(*slot, g)) { g.draw_wait = -1.0f; finish_draw(g); }
        else if (g.draw_wait <= 0.0f) { LOGW("%s newgun: draw: the game said yes but its %ls never came into the slot: ours alone", TAG, g.def->base_row); finish_draw(g); }
    }
    g_since += delta;
    if (g_since < CHECK_S) return;
    g_since = 0.0f;
    const std::wstring p = file(FILE_NAME);
    if (!changed(p)) return;
    std::ifstream f(p);
    std::string line;
    if (std::getline(f, line) && !line.empty()) run(line);
}

} // namespace sh2vr::newgun
