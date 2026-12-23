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
#include "gun.h"
#include "gunparts.h"
#include "input.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::newgun {

namespace {
constexpr float CHECK_S = 0.25f;
constexpr const wchar_t* FILE_NAME = L"sh2vr_newgun.txt";            // the dev commands, one per write
constexpr const wchar_t* STATE_FILE = L"sh2vr_newgun_state.txt";     // owned 0/1, rounds N, carried N, boxes <taken bits> per gun: kept between runs
// each gun's own files are its stem + one of these
constexpr const wchar_t* PARTS_END = L"_parts.txt";
constexpr const wchar_t* PICKUP_END = L"_pickup.txt";           // one line: x y z yaw (world, cm and degrees): the gun lies there until taken
constexpr const wchar_t* AMMO_END = L"_ammo.txt";               // one ammo box a line: x y z yaw count
constexpr const wchar_t* AMMO_PARTS_END = L"_ammo_parts.txt";   // the box's own look (optional; else the gun's box_look)
constexpr double PICKUP_REACH_CM = 30.0;   // the right hand this close + a fresh right grip takes it
constexpr float PICKUP_CHECK_S = 1.0f;
constexpr int MAX_BOXES = 16;              // the state file keeps "taken" as one bit a box
constexpr int CARRIED_MAX = 999;
constexpr int CLIP_MAX = 64;               // the most rounds the state file may say are in a gun
constexpr int ATTACH_KEEP_WORLD = 1, ATTACH_SNAP = 2;   // EAttachmentRule
constexpr int SPAWN_ALWAYS = 1;       // ESpawnActorCollisionHandlingMethod::AlwaysSpawn
constexpr int SPACE_COMPONENT = 2;    // ERelativeTransformSpace::RTS_Component
constexpr float DRAW_WAIT_S = 1.5f;   // how long the game's own gun is waited for after the equip request
constexpr float SHOW_WAIT_S = 0.4f;   // a drawn gun is shown at the latest this long after the draw (the pack moves its mesh onto the arm every 0.2 s)
constexpr float WARM_AFTER_S = 4.0f;  // James in play this long: the guns he owns are made and kept hidden, so the first draw builds nothing
// socket names tried by the `sockets` print (the ones a gun's mesh does not have are left out)
constexpr const wchar_t* LOOK_SOCKETS[] = {L"FX_muzzle", L"slide_joint", L"magazine_joint", L"magazine_socket_joint", L"trigger_joint", L"hammer_joint", L"root", L"Root",
                                           L"bone_forearm", L"Holder_L", L"bone_root", L"FX_Chamber", L"FX_chamber", L"bone_shell", L"bone_trigger", L"bone_hammer", L"bone_barrel", L"bone_stock", L"FX_shell", L"bone_bolt"};
// the revolver's moving parts (the parts file's `set` lines override the degrees)
constexpr double DRUM_SWING_CM = 3.2;        // shapes only (no crane part): how far the drum stands out to the left while open
constexpr double SWING_DEG = -80.0;          // the crane's roll when the cylinder is open
constexpr double HAMMER_DEG = 38.0;          // the hammer's pitch when cocked (it is modelled DOWN)
constexpr double TRIGGER_DEG = -18.0;        // the trigger's pitch when pulled
constexpr double DRUM_STEP_DEG = 60.0;       // a sixth of a turn per shot
constexpr float HAMMER_DOWN_S = 0.06f;       // after a shot the hammer stays down this long,
constexpr float RECOCK_S = 0.20f;            // then comes back while the drum turns its sixth
constexpr float TRIGGER_BACK_S = 0.15f;      // the trigger lets go over this long
constexpr float SWING_S = 0.15f;             // the crane's swing out / in

using Clock = std::chrono::steady_clock;

// ---- the table of guns ----
enum class Motion { NONE, REVOLVER };
struct Def {
    const char* name;              // in the dev commands, the state file's keys and settings::HOLSTER_LONG_GUN
    const char* label;             // in the log
    const wchar_t* base_class;     // the game's class ours is a second actor of
    const wchar_t* base_asset;     // the same class for the engine's loader
    const wchar_t* base_row;       // the game's weapon row asked for first, so its own gun stands behind ours
    const char* class_word;        // in the class name of every gun of that class
    const wchar_t* stem;           // its files: <stem>_parts.txt, _pickup.txt, _ammo.txt, _ammo_parts.txt
    int clip;                      // rounds in the gun (the parts file's `set clip N` overrides)
    int box_rounds;                // an ammo box's rounds when its line names none
    const char* box_look;          // an ammo box's look when the gun has no _ammo_parts.txt
    Motion motion;
};
constexpr Def DEFS[] = {
    {"revolver", "the revolver", L"BlueprintGeneratedClass /Game/Game/Gameplay/Weapons/Pistol/WeaponPistol_BP.WeaponPistol_BP_C",
     L"/Game/Game/Gameplay/Weapons/Pistol/WeaponPistol_BP.WeaponPistol_BP_C", L"Pistol", "WeaponPistol", L"sh2vr_newgun", 6, 6,
     "colour 0.45 0.30 0.12\ncube - 0 0 0  0 0 0  7.0 4.5 3.0\n", Motion::REVOLVER},   // a small cardboard box
    // 2026-12-23: the lever-action sawn-off on the shotgun's class. Its clip is a stand-in number until Tefa says
    // how many shells it holds (asked 2026-12-22)
    {"sawnoff", "the sawn-off", L"BlueprintGeneratedClass /Game/Game/Gameplay/Weapons/Shotgun/WeaponShotgun_Alt_D_BP.WeaponShotgun_Alt_D_BP_C",
     L"/Game/Game/Gameplay/Weapons/Shotgun/WeaponShotgun_Alt_D_BP.WeaponShotgun_Alt_D_BP_C", L"Shotgun", "WeaponShotgun", L"sh2vr_newgun_sawnoff", 4, 4,   // Tefa 2026-12-23: "4 shells"
     "colour 0.50 0.10 0.08\ncube - 0 0 0  0 0 0  9.0 6.0 5.0\n", Motion::NONE},      // a red shell box
    // b176: the tommy gun on the pistol's class (tommy.cpp: a held trigger, a magazine by hand)
    {"tommy", "the tommy gun", L"BlueprintGeneratedClass /Game/Game/Gameplay/Weapons/Pistol/WeaponPistol_BP.WeaponPistol_BP_C",
     L"/Game/Game/Gameplay/Weapons/Pistol/WeaponPistol_BP.WeaponPistol_BP_C", L"Pistol", "WeaponPistol", L"sh2vr_newgun_tommy", 30, 30,
     "colour 0.30 0.32 0.20\ncube - 0 0 0  0 0 0  10.0 5.0 6.0\n", Motion::NONE},
};
constexpr int GUN_COUNT = (int)(sizeof(DEFS) / sizeof(DEFS[0]));

struct Box { ue::Vec3 at; double yaw = 0; int count = 0; int index = 0; API::UObject* root = nullptr; gunparts::Built look; };
struct Gun {
    const Def* def = nullptr;
    API::UObject* actor = nullptr;      // ours (in hand, or kept hidden while away)
    API::UObject* theirs = nullptr;     // the game's own gun ours stands in for (hidden meanwhile)
    gunparts::Built look;               // the look's components (they die with the actor)
    std::string look_text;              // the parts text the look was built from
    int rounds = 0;                     // its rounds while it is away
    int carried = 0;                    // its own ammo, carried (never the game's)
    unsigned boxes_taken = 0;           // one bit per line of the ammo file
    bool was_in_hand = false;
    float draw_wait = -1.0f;            // > 0: a draw waits for the game's gun to be in the slot
    bool owned = false;
    API::UObject* pickup_root = nullptr;   // the pickup's own scene component (unattached: it stands where it is put)
    API::UObject* pickup_owner = nullptr;  // the pawn it was made on (a new pawn after a load: made again)
    gunparts::Built pickup_look;
    ue::Vec3 pickup_at{};
    std::vector<Box> boxes;             // the ammo boxes not taken yet, lying in the world
    API::UObject* boxes_owner = nullptr;
    // the revolver's moving parts
    bool open = false;                  // the cylinder is swung out
    double swing = 0.0;                 // 0 shut .. 1 open
    double turn = 0.0, turn_from = 0.0, turn_to = 0.0;   // the drum's turn, degrees
    float shot_t = -1.0f;               // since the last shot, or -1
    int last_rounds = -1;
    double posed[4] = {1e9, 1e9, 1e9, 1e9};   // what the parts were last set to: hammer, trigger, swing, turn
    // b175
    float show_wait = -1.0f;            // > 0: drawn, still hidden until the pack has its mesh on the arm
    API::UObject* show_parent = nullptr;   // what its mesh hung on at the draw
    Clock::time_point show_t0{};
    API::UObject* warm_pawn = nullptr;  // the pawn it was last made ready for (once per pawn)
    std::string held_part; double held_deg = 0.0; bool held_set = false;   // `part <name> <deg>`
};
Gun g_guns[GUN_COUNT];
API::UObject* g_warm_pawn = nullptr;  // the pawn whose time in play g_warm_s counts
float g_warm_s = 0.0f;
bool g_guns_ready = false;
bool g_state_read = false;
bool g_keep = true;                   // a gun put away is kept, hidden, with its parts (false: destroyed, as until b173)
float g_since = CHECK_S;
float g_pickup_since = PICKUP_CHECK_S;
FILETIME g_seen{};
bool g_rg_was = false;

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

bool changed(const std::wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return false;
    if (CompareFileTime(&a.ftLastWriteTime, &g_seen) == 0) return false;
    g_seen = a.ftLastWriteTime;
    return true;
}

API::UObject* manager() {
    auto** c = ue::prop<API::UObject*>(gun::pawn(), L"Combat");
    auto* cls = ue::find_class(settings::WEAPON_MANAGER_CLASS);
    API::UObject* sub = nullptr;
    if (c == nullptr || *c == nullptr || cls == nullptr || !ue::call_ret(*c, L"FindSubcomponentByClass", {(API::UObject*)cls}, sub)) return nullptr;
    return ue::alive(sub) ? sub : nullptr;
}
API::UObject** held_slot() { return ue::prop<API::UObject*>(manager(), L"EquippedWeapon"); }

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
    pose(g, hammer, trigger, g.swing, g.turn);
}

// ---- the pickups: a gun's parts lying in the world at the file's place, and the ammo boxes, until the right hand takes them ----
API::UObject* scene_root(API::UObject* pawn, ue::Vec3 at, ue::Rot r) {
    auto* scene = ue::find_class(L"Class /Script/Engine.SceneComponent");
    ue::Transform t;
    API::UObject* root = nullptr;
    if (scene == nullptr || !ue::call_ret(pawn, L"AddComponentByClass", {(API::UObject*)scene, true, t, false}, root) || root == nullptr) return nullptr;
    ue::call(root, L"K2_SetWorldLocationAndRotation", {at, r, false});
    return root;
}
void drop_root(API::UObject*& root, gunparts::Built& look) {
    gunparts::destroy(look);
    if (ue::alive(root)) ue::call(root, L"K2_DestroyComponent", {root});
    root = nullptr;
}
void drop_pickup(Gun& g) { drop_root(g.pickup_root, g.pickup_look); }
void make_pickup(Gun& g, API::UObject* pawn) {
    drop_pickup(g);
    std::ifstream pf(file(g, PICKUP_END));
    double yaw = 0.0;
    if (!pf || !(pf >> g.pickup_at.x >> g.pickup_at.y >> g.pickup_at.z)) return;
    pf >> yaw;
    g.pickup_root = scene_root(pawn, g.pickup_at, ue::Rot{0.0, yaw, 90.0});   // rolled 90: it lies on its side
    if (g.pickup_root == nullptr) { LOGW("%s newgun: pickup: no root component", TAG); return; }
    gunparts::build(pawn, g.pickup_root, text_of(file(g, PARTS_END)), folder(), g.pickup_look);
    g.pickup_owner = pawn;
    LOGI("%s newgun: PICKUP: %s lies at %.0f %.0f %.0f (yaw %.0f), %d part(s)", TAG, g.def->label, g.pickup_at.x, g.pickup_at.y, g.pickup_at.z, yaw, (int)g.pickup_look.parts.size());
}
void drop_boxes(Gun& g) {
    for (auto& b : g.boxes) drop_root(b.root, b.look);
    g.boxes.clear();
}
void make_boxes(Gun& g, API::UObject* pawn) {
    drop_boxes(g);
    g.boxes_owner = pawn;
    std::istringstream all(text_of(file(g, AMMO_END)));
    std::string own_look = text_of(file(g, AMMO_PARTS_END));
    if (own_look.empty()) own_look = g.def->box_look;
    std::string line;
    int index = 0;
    while (std::getline(all, line) && index < MAX_BOXES) {
        std::istringstream in(line);
        Box b;
        if (line.empty() || line[0] == '#' || !(in >> b.at.x >> b.at.y >> b.at.z)) continue;
        in >> b.yaw >> b.count;
        if (b.count <= 0) b.count = g.def->box_rounds;
        b.index = index++;
        if ((g.boxes_taken >> b.index) & 1u) continue;
        b.root = scene_root(pawn, b.at, ue::Rot{0.0, b.yaw, 0.0});
        if (b.root == nullptr) continue;
        gunparts::build(pawn, b.root, own_look, folder(), b.look);
        g.boxes.push_back(std::move(b));
    }
    if (index > 0) LOGI("%s newgun: AMMO of %s: %d box(es) in the file, %d lying in the world (the rest were taken)", TAG, g.def->label, index, (int)g.boxes.size());
}
double reach_to(const ue::Vec3& hand, const ue::Vec3& at) { return std::sqrt((hand.x - at.x) * (hand.x - at.x) + (hand.y - at.y) * (hand.y - at.y) + (hand.z - at.z) * (hand.z - at.z)); }
void draw(Gun& g);
void pickup_tick(float delta) {
    API::UObject* pawn = gun::pawn();
    const bool rg = input::grip(true);
    const bool pressed = rg && !g_rg_was;
    g_rg_was = rg;
    if (pawn == nullptr) {
        for (auto& g : g_guns) { if (g.pickup_root != nullptr) drop_pickup(g); if (!g.boxes.empty()) drop_boxes(g); g.boxes_owner = nullptr; }
        return;
    }
    g_pickup_since += delta;
    const bool check = g_pickup_since >= PICKUP_CHECK_S;
    if (check) g_pickup_since = 0.0f;
    for (auto& g : g_guns) {
        if (g.owned && g.pickup_root != nullptr) drop_pickup(g);
        if (!check) continue;
        if (!g.owned && (!ue::alive(g.pickup_root) || g.pickup_owner != pawn)) { g.pickup_root = nullptr; g.pickup_look = gunparts::Built{}; make_pickup(g, pawn); }
        bool boxes_gone = g.boxes_owner != pawn;
        for (auto& b : g.boxes) if (!ue::alive(b.root)) boxes_gone = true;
        if (boxes_gone) { for (auto& b : g.boxes) { b.root = nullptr; b.look = gunparts::Built{}; } make_boxes(g, pawn); }   // a new pawn after a load: the old components died with the old one
    }
    if (!pressed) return;
    ue::Vec3 hand{}; ue::Rot hr{};
    if (!gun::controller(controllers::RIGHT, hand, hr)) return;
    // one press takes one thing: an ammo box of any gun first, then a lying gun
    for (auto& g : g_guns) {
        for (size_t i = 0; i < g.boxes.size(); ++i) {
            const double d = reach_to(hand, g.boxes[i].at);
            if (!ue::alive(g.boxes[i].root) || d > PICKUP_REACH_CM) continue;
            const int before = g.carried;
            g.carried = std::min(CARRIED_MAX, g.carried + g.boxes[i].count);
            g.boxes_taken |= 1u << g.boxes[i].index;
            save_state();
            LOGI("%s newgun: AMMO BOX TAKEN at %.0f cm: %s's own ammo carried %d -> %d", TAG, d, g.def->label, before, g.carried);
            drop_root(g.boxes[i].root, g.boxes[i].look);
            g.boxes.erase(g.boxes.begin() + (std::ptrdiff_t)i);
            gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
            return;
        }
    }
    for (auto& g : g_guns) {
        if (g.owned || !ue::alive(g.pickup_root)) continue;
        const double d = reach_to(hand, g.pickup_at);
        if (d > PICKUP_REACH_CM) { LOGI("%s newgun: right grip %.0f cm from %s's pickup (needs %.0f): not taken", TAG, d, g.def->label, PICKUP_REACH_CM); continue; }
        g.owned = true;
        save_state();
        drop_pickup(g);
        gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
        LOGI("%s newgun: PICKED UP at %.0f cm: %s is owned now and goes into the hand", TAG, d, g.def->label);
        draw(g);
        return;
    }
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
    if (ue::alive(g.actor)) {   // kept from the last time: hung again (the hand's parent may be another by now); whoever draws it shows it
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
    if (ue::alive(g.actor)) ue::call(g.actor, L"K2_DestroyActor", {});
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
    if (!spawn(g)) return;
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

void draw(Gun& g) {
    if (out(g)) { LOGI("%s newgun: draw: already in hand", TAG); return; }
    if (Gun* other = gun_out()) { LOGW("%s newgun: draw: %s is in hand: it goes away first (one of ours at a time)", TAG, other->def->label); return; }
    API::UObject* wm = manager();
    auto** slot = held_slot();
    if (wm == nullptr || slot == nullptr) { LOGW("%s newgun: draw: no weapon manager", TAG); return; }
    if (ue::alive(*slot) && of_class(*slot, g)) { finish_draw(g); return; }
    bool ok = false;
    ue::call_ret(wm, L"RequestEquipWeapon", {ue::name(g.def->base_row), true}, ok);
    LOGI("%s newgun: draw: asked the game for its %ls first (it said %d)", TAG, g.def->base_row, ok ? 1 : 0);
    if (!ok) { finish_draw(g); return; }   // the game has none to give (or will not now): ours alone, no waiting
    g.draw_wait = DRAW_WAIT_S;
}

void away(Gun& g) {
    if (!out(g)) { LOGI("%s newgun: away: not in hand", TAG); return; }
    g.rounds = ammo::rounds(g.actor);
    save_state();
    swap(g, false, false);   // the game's own gun back in the slot, still hidden, so the game's unequip is its ordinary one
    put_by(g);
    bool ok = false;
    if (API::UObject* wm = manager()) ue::call_ret(wm, settings::UNEQUIP_FN, {true}, ok);
    if (!ok) { auto** slot = held_slot(); if (slot != nullptr && ue::alive(*slot)) ue::call(*slot, L"SetActorHiddenInGame", {false}); }   // the game kept its gun out: it must be seen
    LOGI("%s newgun: AWAY: %s put away with %d round(s) (%s); the game's unequip said %d", TAG, g.def->label, g.rounds, ue::alive(g.actor) ? "kept, hidden" : "destroyed", ok ? 1 : 0);
    status(g);
}

// every frame: the game took the slot back by itself (its own unequip, a weapon switch, a load)
void watch(Gun& g) {
    if (g.actor == nullptr) return;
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
    put_by(g);   // b176: kept, hidden, like a put-away of our own (the next draw builds nothing)
    g.theirs = nullptr;
    g.was_in_hand = false;
    save_state();
    if (ue::alive(theirs) && (slot == nullptr || *slot != theirs)) ue::call(theirs, L"K2_DestroyActor", {});   // the hidden one nobody holds any more
    LOGI("%s newgun: the game took the slot back by itself: %s cleared away, %d round(s) kept", TAG, g.def->label, g.rounds);
}

void fire(Gun& g) {
    if (!ue::alive(g.actor)) { LOGW("%s newgun: fire: no gun of ours", TAG); return; }
    using FireFn = bool (*)(API::UObject*, bool);
    const int before = ammo::rounds(g.actor);
    auto fn = reinterpret_cast<FireFn>((*reinterpret_cast<void***>(g.actor))[settings::WEAPON_VSLOT_FIRE / sizeof(void*)]);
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
} // namespace

API::UObject* actor() { Gun* g = gun_out(); return g != nullptr && ue::alive(g->actor) ? g->actor : nullptr; }
API::UObject* actor(const char* gun) { Gun* g = by_name(gun); return g != nullptr && out(*g) && ue::alive(g->actor) ? g->actor : nullptr; }
bool in_hand() { return gun_out() != nullptr; }
bool in_hand(const char* gun) { Gun* g = by_name(gun); return g != nullptr && out(*g); }
const char* name_in_hand() { Gun* g = gun_out(); return g != nullptr ? g->def->name : ""; }
bool part_place(const char* gun, const char* name, ue::Vec3& place) {
    Gun* g = by_name(gun);
    if (g == nullptr) return false;
    for (auto& p : g->look.parts) if (p.name == name && ue::alive(p.comp)) return ue::call_ret(p.comp, L"K2_GetComponentLocation", {}, place);
    return false;
}
void open_cylinder(bool open) { if (Gun* g = by_name("revolver")) g->open = open; }   // animate() swings it
bool pickup_in_reach() {
    ready_guns();
    ue::Vec3 hand{}; ue::Rot hr{};
    if (!gun::controller(controllers::RIGHT, hand, hr)) return false;
    for (const auto& g : g_guns) {
        for (const auto& b : g.boxes) if (ue::alive(b.root) && reach_to(hand, b.at) <= PICKUP_REACH_CM) return true;
        if (!g.owned && ue::alive(g.pickup_root) && reach_to(hand, g.pickup_at) <= PICKUP_REACH_CM) return true;
    }
    return false;
}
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
    Gun* g = by_name(gun);
    if (g == nullptr) { LOGW("%s newgun: no gun of ours is called '%s'", TAG, gun); return; }
    if (g->owned) draw(*g); else LOGI("%s newgun: no %s to draw: it has not been picked up", TAG, g->def->name);
}
void request_away() { if (Gun* g = gun_out()) away(*g); }

void tick(float delta) {
    if (!g_state_read) read_state();
    for (auto& g : g_guns) watch(g);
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
