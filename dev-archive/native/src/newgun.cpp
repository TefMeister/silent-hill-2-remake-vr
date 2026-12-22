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
#include "newgun.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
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
constexpr const wchar_t* FILE_NAME = L"sh2vr_newgun.txt";
constexpr const wchar_t* PARTS_FILE = L"sh2vr_newgun_parts.txt";
constexpr const wchar_t* PICKUP_FILE = L"sh2vr_newgun_pickup.txt";   // one line: x y z yaw (world, cm and degrees): the revolver lies there until taken
constexpr const wchar_t* AMMO_FILE = L"sh2vr_newgun_ammo.txt";       // one ammo box a line: x y z yaw count
constexpr const wchar_t* AMMO_PARTS_FILE = L"sh2vr_newgun_ammo_parts.txt";   // the box's own look (optional; else AMMO_BOX_LOOK)
constexpr const char* AMMO_BOX_LOOK = "colour 0.45 0.30 0.12\ncube - 0 0 0  0 0 0  7.0 4.5 3.0\n";   // a small cardboard box
constexpr const wchar_t* STATE_FILE = L"sh2vr_newgun_state.txt";     // owned 0/1, rounds N, carried N, boxes <taken bits>: kept between runs
constexpr double PICKUP_REACH_CM = 30.0;   // the right hand this close + a fresh right grip takes it
constexpr float PICKUP_CHECK_S = 1.0f;
constexpr int MAX_BOXES = 16;              // the state file keeps "taken" as one bit a box
constexpr int BOX_ROUNDS_DEFAULT = 6;
constexpr int CARRIED_MAX = 999;
constexpr const wchar_t* BASE_CLASS = L"BlueprintGeneratedClass /Game/Game/Gameplay/Weapons/Pistol/WeaponPistol_BP.WeaponPistol_BP_C";
constexpr const wchar_t* BASE_ASSET = L"/Game/Game/Gameplay/Weapons/Pistol/WeaponPistol_BP.WeaponPistol_BP_C";   // the same class for the engine's loader
constexpr const wchar_t* BASE_ROW = L"Pistol";
constexpr int ATTACH_KEEP_WORLD = 1, ATTACH_SNAP = 2;   // EAttachmentRule
constexpr int SPAWN_ALWAYS = 1;       // ESpawnActorCollisionHandlingMethod::AlwaysSpawn
constexpr int SPACE_COMPONENT = 2;    // ERelativeTransformSpace::RTS_Component
constexpr int CYLINDER_ROUNDS = 6;
constexpr float DRAW_WAIT_S = 1.5f;   // how long the game's own pistol is waited for after the equip request
constexpr const wchar_t* LOOK_SOCKETS[] = {L"FX_muzzle", L"slide_joint", L"magazine_joint", L"magazine_socket_joint", L"trigger_joint", L"hammer_joint", L"root", L"Root"};
// the moving parts (the parts file's `set` lines override the degrees)
constexpr double DRUM_SWING_CM = 3.2;        // shapes only (no crane part): how far the drum stands out to the left while open
constexpr double SWING_DEG = -80.0;          // the crane's roll when the cylinder is open
constexpr double HAMMER_DEG = 38.0;          // the hammer's pitch when cocked (it is modelled DOWN)
constexpr double TRIGGER_DEG = -18.0;        // the trigger's pitch when pulled
constexpr double DRUM_STEP_DEG = 60.0;       // a sixth of a turn per shot
constexpr float HAMMER_DOWN_S = 0.06f;       // after a shot the hammer stays down this long,
constexpr float RECOCK_S = 0.20f;            // then comes back while the drum turns its sixth
constexpr float TRIGGER_BACK_S = 0.15f;      // the trigger lets go over this long
constexpr float SWING_S = 0.15f;             // the crane's swing out / in

float g_since = CHECK_S;
FILETIME g_seen{};
API::UObject* g_gun = nullptr;        // ours
API::UObject* g_theirs = nullptr;     // the game's own pistol actor ours stands in for (hidden meanwhile)
gunparts::Built g_look;               // the look's components (they die with the actor)
int g_rounds = CYLINDER_ROUNDS;       // the revolver's rounds while it is away
int g_carried = 0;                    // its own ammo, carried (never the pistol's)
unsigned g_boxes_taken = 0;           // one bit per line of the ammo file
bool g_was_in_hand = false;
float g_draw_wait = -1.0f;            // > 0: a draw waits for the game's pistol to be in the slot
bool g_owned = false, g_state_read = false;
API::UObject* g_pickup_root = nullptr;   // the pickup's own scene component (unattached: it stands where it is put)
API::UObject* g_pickup_owner = nullptr;  // the pawn it was made on (a new pawn after a load: made again)
gunparts::Built g_pickup_look;
ue::Vec3 g_pickup_at{};
float g_pickup_since = PICKUP_CHECK_S;
bool g_rg_was = false;
struct Box { ue::Vec3 at; double yaw = 0; int count = BOX_ROUNDS_DEFAULT; int index = 0; API::UObject* root = nullptr; gunparts::Built look; };
std::vector<Box> g_boxes;             // the ammo boxes not taken yet, lying in the world
API::UObject* g_boxes_owner = nullptr;
// the moving parts' state
bool g_open = false;                  // the cylinder is swung out
double g_swing = 0.0;                 // 0 shut .. 1 open
double g_turn = 0.0, g_turn_from = 0.0, g_turn_to = 0.0;   // the drum's turn, degrees
float g_shot_t = -1.0f;               // since the last shot, or -1
int g_last_rounds = -1;
double g_posed[4] = {1e9, 1e9, 1e9, 1e9};   // what the parts were last set to: hammer, trigger, swing, turn

std::wstring folder() { return appdata_dir() + L"\\" + settings::PROFILE_DIR; }
std::wstring file(const wchar_t* name) { return folder() + L"\\" + name; }
std::string text_of(const wchar_t* name) {
    std::ifstream f(file(name), std::ios::binary);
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
    ue::call_ret(w, L"IsFireReady", {}, ready);
    ue::call_ret(w, L"IsMeshHidden", {}, hidden);
    ue::Vec3 at{};
    ue::call_ret(w, L"K2_GetActorLocation", {}, at);
    LOGI("%s newgun: %s: %s | row %s | rounds %d of %d | on %s socket %s | owner character %s | fire ready %d | mesh hidden %d | at %.0f %.0f %.0f", TAG, who,
         ue::name_of(w).c_str(), row_of(w).c_str(), ammo::rounds(w), ammo::clip_size(w), ue::name_of(parent).c_str(), narrow(ue::str(sock)).c_str(),
         owner != nullptr ? "set" : "NULL", ready, hidden, at.x, at.y, at.z);
}

void status() {
    API::UObject* wm = manager();
    auto** slot = held_slot();
    API::FName eq{};
    if (wm != nullptr) ue::call_ret(wm, L"GetEquippedWeaponName", {}, eq);
    LOGI("%s newgun: status: the manager holds %s (its name for it: %s); the ranged part's gun: %s; ours in hand: %s; rounds kept %d; own ammo carried %d; parts %d (%d triangle(s) from files); boxes lying %d", TAG,
         slot != nullptr ? ue::name_of(*slot).c_str() : "no slot", narrow(ue::str(eq)).c_str(), ue::name_of(gun::equipped()).c_str(), in_hand() ? "YES" : "no", g_rounds, g_carried,
         (int)g_look.parts.size(), g_look.triangles, (int)g_boxes.size());
    describe("the game's", slot != nullptr && *slot != g_gun ? *slot : g_theirs);
    describe("ours", g_gun);
}

// ---- owned / rounds / own ammo, kept between runs ----
void save_state() {
    std::ofstream f(file(STATE_FILE), std::ios::trunc);
    f << "owned " << (g_owned ? 1 : 0) << "\nrounds " << g_rounds << "\ncarried " << g_carried << "\nboxes " << g_boxes_taken << "\n";
}
void read_state() {
    g_state_read = true;
    std::ifstream f(file(STATE_FILE));
    std::string k; long long v = 0;
    while (f >> k >> v) {
        if (k == "owned") g_owned = v != 0;
        else if (k == "rounds" && v >= 0 && v <= CYLINDER_ROUNDS) g_rounds = (int)v;
        else if (k == "carried" && v >= 0 && v <= CARRIED_MAX) g_carried = (int)v;
        else if (k == "boxes" && v >= 0) g_boxes_taken = (unsigned)v;
    }
    LOGI("%s newgun: state: owned %d, %d round(s) in it, %d of its own carried, ammo boxes taken (bits) %u", TAG, g_owned ? 1 : 0, g_rounds, g_carried, g_boxes_taken);
}

// ---- the look ----
void sockets() {   // the gun mesh's known sockets in the mesh's own frame: what the parts file's numbers are measured against
    API::UObject* m = gun::mesh(ue::alive(g_gun) ? g_gun : gun::equipped());
    if (m == nullptr) { LOGW("%s newgun: sockets: no gun mesh", TAG); return; }
    for (const wchar_t* s : LOOK_SOCKETS) {
        ue::Transform t{};
        if (!ue::call_ret(m, L"GetSocketTransform", {ue::name(s), SPACE_COMPONENT}, t)) continue;
        const ue::Rot r = gun::rot_of(t);
        LOGI("%s newgun: socket %ls in the mesh's frame: %.2f %.2f %.2f cm, pitch %.1f yaw %.1f roll %.1f", TAG, s, t.pos.x, t.pos.y, t.pos.z, r.pitch, r.yaw, r.roll);
    }
}

void reset_motion() {
    g_shot_t = -1.0f; g_last_rounds = -1; g_turn = g_turn_from = g_turn_to = 0.0;
    g_swing = g_open ? 1.0 : 0.0;
    for (double& d : g_posed) d = 1e9;
}

void look() {
    gunparts::destroy(g_look);
    reset_motion();
    if (!ue::alive(g_gun)) return;
    API::UObject* m = gun::mesh(g_gun);
    if (m == nullptr) { LOGW("%s newgun: look: no gun mesh", TAG); return; }
    const std::string text = text_of(PARTS_FILE);
    if (text.empty()) { LOGI("%s newgun: look: no %ls: the pistol's own mesh stays", TAG, PARTS_FILE); return; }
    gunparts::build(g_gun, m, text, folder(), g_look);
    const int made = (int)g_look.parts.size();
    ue::call(g_gun, L"SetMeshHidden", {made > 0, gun::pawn()});
    uint8_t hidden = 2;
    ue::call_ret(g_gun, L"IsMeshHidden", {}, hidden);
    LOGI("%s newgun: look: %d part(s) made (%d triangle(s) from mesh files), %d line(s) not understood or not made; moving: drum %s, crane %s, hammer %s, trigger %s; the pistol's own mesh hidden %d", TAG,
         made, g_look.triangles, g_look.bad, g_look.find("drum") ? "yes" : "no", g_look.find("crane") ? "yes" : "no", g_look.find("hammer") ? "yes" : "no", g_look.find("trigger") ? "yes" : "no", hidden);
}

// the four moving parts set to where they belong now; the engine is only asked when a value changed
void pose(double hammer, double trigger, double swing, double turn) {
    const double want[4] = {hammer, trigger, swing, turn};
    const bool moved[4] = {std::fabs(want[0] - g_posed[0]) > 1e-4, std::fabs(want[1] - g_posed[1]) > 1e-4, std::fabs(want[2] - g_posed[2]) > 1e-4, std::fabs(want[3] - g_posed[3]) > 1e-4};
    for (int i = 0; i < 4; ++i) g_posed[i] = want[i];
    auto set = [](gunparts::Part* p, ue::Vec3 at, ue::Rot r) { if (p != nullptr && ue::alive(p->comp)) ue::call(p->comp, L"K2_SetRelativeLocationAndRotation", {at, r, false}); };
    if (moved[0]) if (auto* p = g_look.find("hammer")) set(p, p->at, {p->rot.pitch + g_look.get("hammer_deg", HAMMER_DEG) * hammer, p->rot.yaw, p->rot.roll});
    if (moved[1]) if (auto* p = g_look.find("trigger")) set(p, p->at, {p->rot.pitch + g_look.get("trigger_deg", TRIGGER_DEG) * trigger, p->rot.yaw, p->rot.roll});
    if (moved[2]) if (auto* p = g_look.find("crane")) set(p, p->at, {p->rot.pitch, p->rot.yaw, p->rot.roll + g_look.get("swing_deg", SWING_DEG) * swing});
    if (moved[2] || moved[3]) if (auto* p = g_look.find("drum")) {
        if (p->on_crane) set(p, p->at, {p->rot.pitch, p->rot.yaw, p->rot.roll + turn});   // it rides on the crane and turns about the barrel's line
        else set(p, {p->at.x, p->at.y - DRUM_SWING_CM * swing, p->at.z - 1.0 * swing}, p->rot);   // the shapes' drum: it only stands out
    }
}

void shot_seen() {
    g_shot_t = 0.0f;
    g_turn_from = g_turn = g_turn_to;   // a shot before the last turn ended: that turn is taken as done
    g_turn_to = g_turn_from + g_look.get("drum_step_deg", DRUM_STEP_DEG);
}

void animate(float delta) {
    if (!ue::alive(g_gun) || g_look.parts.empty()) return;
    const int n = ammo::rounds(g_gun);
    if (g_last_rounds > 0 && n == g_last_rounds - 1 && !g_open) shot_seen();   // one round less with the cylinder shut = a shot
    g_last_rounds = n;
    double hammer = n > 0 ? 1.0 : 0.0, trigger = 0.0;   // at rest: cocked while there is a round, down when empty
    if (g_shot_t >= 0.0f) {
        g_shot_t += delta;
        const double k = std::clamp((double)(g_shot_t - HAMMER_DOWN_S) / RECOCK_S, 0.0, 1.0);
        hammer = n > 0 ? k : 0.0;
        g_turn = g_turn_from + (g_turn_to - g_turn_from) * k;
        trigger = std::clamp(1.0 - (double)g_shot_t / TRIGGER_BACK_S, 0.0, 1.0);
        if (k >= 1.0 && trigger <= 0.0) { g_shot_t = -1.0f; g_turn = g_turn_to = g_turn_from = std::fmod(g_turn_to, 360.0); }
    }
    const double step = (double)delta / SWING_S;
    g_swing = g_open ? std::fmin(1.0, g_swing + step) : std::fmax(0.0, g_swing - step);
    pose(hammer, trigger, g_swing, g_turn);
}

// ---- the pickups: the gun's parts lying in the world at the file's place, and the ammo boxes, until the right hand takes them ----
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
void drop_pickup() { drop_root(g_pickup_root, g_pickup_look); }
void make_pickup(API::UObject* pawn) {
    drop_pickup();
    std::ifstream pf(file(PICKUP_FILE));
    double yaw = 0.0;
    if (!pf || !(pf >> g_pickup_at.x >> g_pickup_at.y >> g_pickup_at.z)) return;
    pf >> yaw;
    g_pickup_root = scene_root(pawn, g_pickup_at, ue::Rot{0.0, yaw, 90.0});   // rolled 90: it lies on its side
    if (g_pickup_root == nullptr) { LOGW("%s newgun: pickup: no root component", TAG); return; }
    gunparts::build(pawn, g_pickup_root, text_of(PARTS_FILE), folder(), g_pickup_look);
    g_pickup_owner = pawn;
    LOGI("%s newgun: PICKUP lies at %.0f %.0f %.0f (yaw %.0f), %d part(s)", TAG, g_pickup_at.x, g_pickup_at.y, g_pickup_at.z, yaw, (int)g_pickup_look.parts.size());
}
void drop_boxes() {
    for (auto& b : g_boxes) drop_root(b.root, b.look);
    g_boxes.clear();
}
void make_boxes(API::UObject* pawn) {
    drop_boxes();
    g_boxes_owner = pawn;
    std::istringstream all(text_of(AMMO_FILE));
    std::string own_look = text_of(AMMO_PARTS_FILE);
    if (own_look.empty()) own_look = AMMO_BOX_LOOK;
    std::string line;
    int index = 0;
    while (std::getline(all, line) && index < MAX_BOXES) {
        std::istringstream in(line);
        Box b;
        if (line.empty() || line[0] == '#' || !(in >> b.at.x >> b.at.y >> b.at.z)) continue;
        in >> b.yaw >> b.count;
        if (b.count <= 0) b.count = BOX_ROUNDS_DEFAULT;
        b.index = index++;
        if ((g_boxes_taken >> b.index) & 1u) continue;
        b.root = scene_root(pawn, b.at, ue::Rot{0.0, b.yaw, 0.0});
        if (b.root == nullptr) continue;
        gunparts::build(pawn, b.root, own_look, folder(), b.look);
        g_boxes.push_back(std::move(b));
    }
    if (index > 0) LOGI("%s newgun: AMMO: %d box(es) in the file, %d lying in the world (the rest were taken)", TAG, index, (int)g_boxes.size());
}
double reach_to(const ue::Vec3& hand, const ue::Vec3& at) { return std::sqrt((hand.x - at.x) * (hand.x - at.x) + (hand.y - at.y) * (hand.y - at.y) + (hand.z - at.z) * (hand.z - at.z)); }
void draw();
void pickup_tick(float delta) {
    API::UObject* pawn = gun::pawn();
    const bool rg = input::grip(true);
    const bool pressed = rg && !g_rg_was;
    g_rg_was = rg;
    if (pawn == nullptr) { if (g_pickup_root != nullptr) drop_pickup(); if (!g_boxes.empty()) drop_boxes(); g_boxes_owner = nullptr; return; }
    if (g_owned && g_pickup_root != nullptr) drop_pickup();
    g_pickup_since += delta;
    if (g_pickup_since >= PICKUP_CHECK_S) {
        g_pickup_since = 0.0f;
        if (!g_owned && (!ue::alive(g_pickup_root) || g_pickup_owner != pawn)) { g_pickup_root = nullptr; g_pickup_look = gunparts::Built{}; make_pickup(pawn); }
        bool boxes_gone = g_boxes_owner != pawn;
        for (auto& b : g_boxes) if (!ue::alive(b.root)) boxes_gone = true;
        if (boxes_gone) { for (auto& b : g_boxes) { b.root = nullptr; b.look = gunparts::Built{}; } make_boxes(pawn); }   // a new pawn after a load: the old components died with the old one
    }
    if (!pressed) return;
    ue::Vec3 hand{}; ue::Rot hr{};
    if (!gun::controller(controllers::RIGHT, hand, hr)) return;
    for (size_t i = 0; i < g_boxes.size(); ++i) {
        const double d = reach_to(hand, g_boxes[i].at);
        if (!ue::alive(g_boxes[i].root) || d > PICKUP_REACH_CM) continue;
        const int before = g_carried;
        g_carried = std::min(CARRIED_MAX, g_carried + g_boxes[i].count);
        g_boxes_taken |= 1u << g_boxes[i].index;
        save_state();
        LOGI("%s newgun: AMMO BOX TAKEN at %.0f cm: its own ammo carried %d -> %d", TAG, d, before, g_carried);
        drop_root(g_boxes[i].root, g_boxes[i].look);
        g_boxes.erase(g_boxes.begin() + (std::ptrdiff_t)i);
        gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
        break;
    }
    if (g_owned || !ue::alive(g_pickup_root)) return;
    const double d = reach_to(hand, g_pickup_at);
    if (d > PICKUP_REACH_CM) { LOGI("%s newgun: right grip %.0f cm from the pickup (needs %.0f): not taken", TAG, d, PICKUP_REACH_CM); return; }
    g_owned = true;
    save_state();
    drop_pickup();
    gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
    LOGI("%s newgun: PICKED UP at %.0f cm: the revolver is owned now and goes into the hand", TAG, d);
    draw();
}

// ---- the gun ----
bool spawn() {
    if (ue::alive(g_gun)) return true;
    API::UObject* pawn = gun::pawn();
    auto* cls = ue::find_class(BASE_CLASS);
    if (cls == nullptr) {   // James has no pistol on this save: the class is not in memory, the engine loads it for us
        cls = ue::load_class(BASE_ASSET);
        LOGI("%s newgun: spawn: the pistol's class was not in memory: %s", TAG, cls != nullptr ? "loaded by us" : "and could NOT be loaded");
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
    g_gun = a;
    g_look = gunparts::Built{};
    // hang it where the game's own pistol hangs, if one is out; else on the pawn's mesh at the class's own socket
    API::UObject* parent = nullptr; API::FName sock = ue::name(L"hand_r_socket");
    auto** slot = held_slot();
    API::UObject* root = nullptr;
    if (slot != nullptr && ue::alive(*slot) && ue::call_ret(*slot, L"K2_GetRootComponent", {}, root) && root != nullptr) {
        ue::call_ret(root, L"GetAttachParent", {}, parent);
        ue::call_ret(root, L"GetAttachSocketName", {}, sock);
    }
    if (parent == nullptr) { auto** m = ue::prop<API::UObject*>(pawn, L"Mesh"); parent = m != nullptr ? *m : nullptr; }
    if (parent != nullptr) ue::call(a, L"K2_AttachToComponent", {parent, sock, ATTACH_SNAP, ATTACH_SNAP, ATTACH_KEEP_WORLD, false});
    LOGI("%s newgun: spawned %s", TAG, ue::name_of(a).c_str());
    return true;
}

void swap(bool in) {
    auto** slot = held_slot();
    if (slot == nullptr) { LOGW("%s newgun: swap: no weapon manager slot", TAG); return; }
    if (in) {
        if (!ue::alive(g_gun)) { LOGW("%s newgun: swap: spawn first", TAG); return; }
        if (*slot == g_gun) return;
        g_theirs = *slot;
        if (ue::alive(g_theirs)) ue::call(g_theirs, L"SetActorHiddenInGame", {true});
        *slot = g_gun;
        g_was_in_hand = true;
    } else {
        if (*slot != g_gun) return;
        *slot = ue::alive(g_theirs) ? g_theirs : nullptr;
        if (ue::alive(g_theirs)) ue::call(g_theirs, L"SetActorHiddenInGame", {false});
        g_theirs = nullptr;
        g_was_in_hand = false;
    }
    LOGI("%s newgun: %s", TAG, in ? "ours swapped INTO the manager's slot" : "the game's own gun put back");
}

void destroy_ours() {
    if (ue::alive(g_gun)) ue::call(g_gun, L"K2_DestroyActor", {});
    g_gun = nullptr;
    g_look = gunparts::Built{};
    g_open = false;
}

void finish_draw() {   // the game's pistol is in the slot (or the game has none: the slot is empty): ours takes the place
    if (!spawn()) return;
    swap(true);
    if (auto* p = ue::prop<int32_t>(g_gun, L"WeaponClipSize")) *p = CYLINDER_ROUNDS;
    ammo::fill(g_gun, g_rounds);
    look();
    LOGI("%s newgun: DRAWN: the revolver is the weapon in hand, %d round(s), %d of its own carried%s", TAG, g_rounds, g_carried, ue::alive(g_theirs) ? "" : " (ALONE: no gun of the game's stands behind it)");
    status();
}

void draw() {
    if (in_hand()) { LOGI("%s newgun: draw: already in hand", TAG); return; }
    API::UObject* wm = manager();
    auto** slot = held_slot();
    if (wm == nullptr || slot == nullptr) { LOGW("%s newgun: draw: no weapon manager", TAG); return; }
    if (ue::alive(*slot) && gun::is_pistol(*slot)) { finish_draw(); return; }
    bool ok = false;
    ue::call_ret(wm, L"RequestEquipWeapon", {ue::name(BASE_ROW), true}, ok);
    LOGI("%s newgun: draw: asked the game for its %ls first (it said %d)", TAG, BASE_ROW, ok ? 1 : 0);
    if (!ok) { finish_draw(); return; }   // the game has no pistol to give (or will not now): ours alone, no waiting
    g_draw_wait = DRAW_WAIT_S;
}

void away() {
    if (!in_hand()) { LOGI("%s newgun: away: not in hand", TAG); return; }
    g_rounds = ammo::rounds(g_gun);
    save_state();
    swap(false);          // the game's own pistol back in the slot, so the game's unequip is its ordinary one
    destroy_ours();
    bool ok = false;
    if (API::UObject* wm = manager()) ue::call_ret(wm, settings::UNEQUIP_FN, {true}, ok);
    LOGI("%s newgun: AWAY: the revolver put away with %d round(s); the game's unequip said %d", TAG, g_rounds, ok ? 1 : 0);
    status();
}

// every frame: the game took the slot back by itself (its own unequip, a weapon switch, a load)
void watch() {
    if (g_gun == nullptr) return;
    auto** slot = held_slot();
    if (ue::alive(g_gun) && slot != nullptr && *slot == g_gun) return;
    if (!g_was_in_hand && ue::alive(g_gun)) return;   // spawned by the probe's own command, not yet swapped in
    if (ue::alive(g_gun)) { const int n = ammo::rounds(g_gun); if (n >= 0) g_rounds = n; }
    API::UObject* theirs = g_theirs;
    destroy_ours();
    g_theirs = nullptr;
    g_was_in_hand = false;
    save_state();
    if (ue::alive(theirs) && (slot == nullptr || *slot != theirs)) ue::call(theirs, L"K2_DestroyActor", {});   // the hidden one nobody holds any more
    LOGI("%s newgun: the game took the slot back by itself: ours cleared away, %d round(s) kept", TAG, g_rounds);
}

void fire() {
    if (!ue::alive(g_gun)) { LOGW("%s newgun: fire: no gun of ours", TAG); return; }
    using FireFn = bool (*)(API::UObject*, bool);
    const int before = ammo::rounds(g_gun);
    auto fn = reinterpret_cast<FireFn>((*reinterpret_cast<void***>(g_gun))[settings::WEAPON_VSLOT_FIRE / sizeof(void*)]);
    const bool r = fn(g_gun, true);
    LOGI("%s newgun: fire: the weapon's own fire said %d; rounds %d -> %d", TAG, r ? 1 : 0, before, ammo::rounds(g_gun));
}

void run(const std::string& line) {
    std::istringstream in(line);
    std::string cmd; int n = 0;
    in >> cmd; in >> n;
    LOGI("%s newgun: command '%s'", TAG, line.c_str());
    if (cmd == "draw") draw();
    else if (cmd == "away") away();
    else if (cmd == "spawn") { spawn(); status(); }
    else if (cmd == "swap") { swap(true); status(); }
    else if (cmd == "unswap") { swap(false); status(); }
    else if (cmd == "fire") fire();
    else if (cmd == "look") look();
    else if (cmd == "sockets") sockets();
    else if (cmd == "rounds") { g_rounds = n; if (ue::alive(g_gun)) ammo::fill(g_gun, n); }
    else if (cmd == "clip" && ue::alive(g_gun)) { if (auto* p = ue::prop<int32_t>(g_gun, L"WeaponClipSize")) *p = n; status(); }
    else if (cmd == "status") status();
    else if (cmd == "own") { g_owned = n != 0; save_state(); LOGI("%s newgun: owned %d", TAG, g_owned ? 1 : 0); }
    else if (cmd == "where") { ue::Vec3 h{}; ue::Rot r{}; if (gun::controller(controllers::RIGHT, h, r)) LOGI("%s newgun: the right hand is at %.0f %.0f %.0f (world)", TAG, h.x, h.y, h.z); }
    else if (cmd == "pickup") { if (API::UObject* p = gun::pawn()) make_pickup(p); }
    else if (cmd == "destroy") { swap(false); destroy_ours(); status(); }
    // part 3
    else if (cmd == "carried") { g_carried = std::clamp(n, 0, CARRIED_MAX); save_state(); LOGI("%s newgun: its own ammo carried: %d", TAG, g_carried); }
    else if (cmd == "boxes") { g_boxes_taken = (unsigned)std::max(n, 0); save_state(); if (API::UObject* p = gun::pawn()) make_boxes(p); }   // boxes 0 = every box lies again
    else if (cmd == "shot") { if (g_look.parts.empty()) LOGW("%s newgun: shot: no parts", TAG); else { shot_seen(); LOGI("%s newgun: a pretend shot for the moving parts: the drum turns %.0f -> %.0f degrees", TAG, g_turn_from, g_turn_to); } }
    else if (cmd == "open") { open_cylinder(n != 0); LOGI("%s newgun: the cylinder %s", TAG, n != 0 ? "swung out" : "shut"); }
    else if (cmd == "load") { auto* c = ue::load_class(BASE_ASSET); LOGI("%s newgun: load: the pistol's class through the engine's loader: %s", TAG, c != nullptr ? ue::name_of((API::UObject*)c).c_str() : "NOT loaded"); }
    else LOGW("%s newgun: not understood (or no gun of ours yet)", TAG);
}
} // namespace

API::UObject* actor() { return ue::alive(g_gun) ? g_gun : nullptr; }
bool part_place(const char* name, ue::Vec3& out) {
    for (auto& p : g_look.parts) if (p.name == name && ue::alive(p.comp)) return ue::call_ret(p.comp, L"K2_GetComponentLocation", {}, out);
    return false;
}
void open_cylinder(bool open) { g_open = open; }   // animate() swings it
bool pickup_in_reach() {
    ue::Vec3 hand{}; ue::Rot hr{};
    if (!gun::controller(controllers::RIGHT, hand, hr)) return false;
    for (const auto& b : g_boxes) if (ue::alive(b.root) && reach_to(hand, b.at) <= PICKUP_REACH_CM) return true;
    return !g_owned && ue::alive(g_pickup_root) && reach_to(hand, g_pickup_at) <= PICKUP_REACH_CM;
}
bool owned() { return g_owned; }
int carried() { return g_carried; }
int take_carried(int n) {
    const int took = std::clamp(n, 0, g_carried);
    if (took > 0) { g_carried -= took; save_state(); }
    return took;
}
void request_draw() { if (g_owned) draw(); else LOGI("%s newgun: no revolver to draw: it has not been picked up", TAG); }
void request_away() { away(); }
bool in_hand() { auto** s = held_slot(); return s != nullptr && g_gun != nullptr && *s == g_gun; }

void tick(float delta) {
    if (!g_state_read) read_state();
    watch();
    pickup_tick(delta);
    animate(delta);
    if (g_draw_wait > 0.0f) {
        g_draw_wait -= delta;
        auto** slot = held_slot();
        if (slot != nullptr && ue::alive(*slot) && gun::is_pistol(*slot)) { g_draw_wait = -1.0f; finish_draw(); }
        else if (g_draw_wait <= 0.0f) { LOGW("%s newgun: draw: the game said yes but its pistol never came into the slot: ours alone", TAG); finish_draw(); }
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
