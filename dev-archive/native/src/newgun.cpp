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
// b168: the look. The gun's own mesh hidden; parts made from the engine's basic shapes, one component per part, placed
// in the gun mesh's own frame from a text file (so a part can be moved with the game running):
//   sh2vr_newgun_parts.txt, one part per line:  <cylinder|cube|sphere> <socket or -> x y z pitch yaw roll sx sy sz
#include "newgun.h"

#include <windows.h>

#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <cmath>

#include "ammo.h"
#include "controllers.h"
#include "input.h"
#include "gun.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::newgun {

namespace {
constexpr float CHECK_S = 0.25f;
constexpr const wchar_t* FILE_NAME = L"sh2vr_newgun.txt";
constexpr const wchar_t* PARTS_FILE = L"sh2vr_newgun_parts.txt";
constexpr const wchar_t* PICKUP_FILE = L"sh2vr_newgun_pickup.txt";   // one line: x y z yaw (world, cm and degrees): the revolver lies there until taken
constexpr const wchar_t* STATE_FILE = L"sh2vr_newgun_state.txt";     // owned 0/1, rounds N: kept between runs
constexpr double PICKUP_REACH_CM = 30.0;   // the right hand this close + a fresh right grip takes it
constexpr float PICKUP_CHECK_S = 1.0f;
constexpr const wchar_t* BASE_CLASS = L"BlueprintGeneratedClass /Game/Game/Gameplay/Weapons/Pistol/WeaponPistol_BP.WeaponPistol_BP_C";
constexpr const wchar_t* BASE_ROW = L"Pistol";
constexpr int ATTACH_KEEP_RELATIVE = 0, ATTACH_KEEP_WORLD = 1, ATTACH_SNAP = 2;   // EAttachmentRule
constexpr int SPAWN_ALWAYS = 1;       // ESpawnActorCollisionHandlingMethod::AlwaysSpawn
constexpr int SPACE_COMPONENT = 2;    // ERelativeTransformSpace::RTS_Component
constexpr int CYLINDER_ROUNDS = 6;
constexpr float DRAW_WAIT_S = 1.5f;   // how long the game's own pistol is waited for after the equip request
constexpr const wchar_t* LOOK_SOCKETS[] = {L"FX_muzzle", L"slide_joint", L"magazine_joint", L"magazine_socket_joint", L"trigger_joint", L"hammer_joint", L"root", L"Root"};

float g_since = CHECK_S;
FILETIME g_seen{};
API::UObject* g_gun = nullptr;        // ours
API::UObject* g_theirs = nullptr;     // the game's own pistol actor ours stands in for (hidden meanwhile)
struct Part { API::UObject* comp; std::string name; ue::Vec3 at; ue::Rot rot; };
std::vector<Part> g_parts;            // the look's components (they die with the actor)
constexpr double DRUM_SWING_CM = 3.2; // how far the drum stands out to the left while the cylinder is open
int g_rounds = CYLINDER_ROUNDS;       // the revolver's rounds while it is away
bool g_was_in_hand = false;
float g_draw_wait = -1.0f;            // > 0: a draw waits for the game's pistol to be in the slot
bool g_owned = false, g_state_read = false;
API::UObject* g_pickup_root = nullptr;   // the pickup's own scene component (unattached: it stands where it is put)
API::UObject* g_pickup_owner = nullptr;  // the pawn it was made on (a new pawn after a load: made again)
std::vector<API::UObject*> g_pickup_parts;
ue::Vec3 g_pickup_at{};
float g_pickup_since = PICKUP_CHECK_S;
bool g_rg_was = false;

std::wstring file(const wchar_t* name) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name; }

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
    LOGI("%s newgun: status: the manager holds %s (its name for it: %s); the ranged part's gun: %s; ours in hand: %s; rounds kept %d; parts %d", TAG,
         slot != nullptr ? ue::name_of(*slot).c_str() : "no slot", narrow(ue::str(eq)).c_str(), ue::name_of(gun::equipped()).c_str(), in_hand() ? "YES" : "no", g_rounds, (int)g_parts.size());
    describe("the game's", slot != nullptr && *slot != g_gun ? *slot : g_theirs);
    describe("ours", g_gun);
}

// ---- owned / rounds, kept between runs ----
void save_state() {
    std::ofstream f(file(STATE_FILE), std::ios::trunc);
    f << "owned " << (g_owned ? 1 : 0) << "\nrounds " << g_rounds << "\n";
}
void read_state() {
    g_state_read = true;
    std::ifstream f(file(STATE_FILE));
    std::string k; int v = 0;
    while (f >> k >> v) { if (k == "owned") g_owned = v != 0; else if (k == "rounds" && v >= 0 && v <= CYLINDER_ROUNDS) g_rounds = v; }
    LOGI("%s newgun: state: owned %d, %d round(s)", TAG, g_owned ? 1 : 0, g_rounds);
}

// ---- the look ----
void drop_parts() {
    for (auto& p : g_parts) if (ue::alive(p.comp)) ue::call(p.comp, L"K2_DestroyComponent", {p.comp});
    g_parts.clear();
}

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

void look() {
    drop_parts();
    if (!ue::alive(g_gun)) return;
    API::UObject* m = gun::mesh(g_gun);
    auto* cls = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    if (m == nullptr || cls == nullptr) { LOGW("%s newgun: look: no gun mesh / component class", TAG); return; }
    std::ifstream f(file(PARTS_FILE));
    if (!f) { LOGI("%s newgun: look: no %ls: the pistol's own mesh stays", TAG, PARTS_FILE); return; }
    std::string line;
    int made = 0, bad = 0;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        std::string shape, sock;
        ue::Vec3 at{}, sc{}; ue::Rot r{};
        std::string part_name;
        in >> shape;
        if (const size_t colon = shape.find(':'); colon != std::string::npos) { part_name = shape.substr(colon + 1); shape.resize(colon); }
        if (!(in >> sock >> at.x >> at.y >> at.z >> r.pitch >> r.yaw >> r.roll >> sc.x >> sc.y >> sc.z)) { ++bad; continue; }
        const std::wstring path = shape == "cube" ? L"StaticMesh /Engine/BasicShapes/Cube.Cube" : shape == "sphere" ? L"StaticMesh /Engine/BasicShapes/Sphere.Sphere" : L"StaticMesh /Engine/BasicShapes/Cylinder.Cylinder";
        auto* mesh = API::get()->find_uobject<API::UObject>(path);
        if (mesh == nullptr) { ++bad; continue; }
        ue::Transform t;
        API::UObject* comp = nullptr;
        if (!ue::call_ret(g_gun, L"AddComponentByClass", {(API::UObject*)cls, true, t, false}, comp) || comp == nullptr) { ++bad; continue; }
        ue::call(comp, L"SetStaticMesh", {mesh});
        ue::call(comp, L"SetCollisionEnabled", {(int32_t)0});
        const API::FName sn = sock == "-" ? ue::name(L"None") : ue::name(std::wstring(sock.begin(), sock.end()));
        ue::call(comp, L"K2_AttachToComponent", {m, sn, ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, false});
        ue::call(comp, L"K2_SetRelativeLocationAndRotation", {at, r, false});
        ue::call(comp, L"SetRelativeScale3D", {ue::Vec3{sc.x / 100.0, sc.y / 100.0, sc.z / 100.0}});   // the shapes are 100 cm: the file's sizes are cm
        ue::call(comp, L"SetVisibility", {true, false});
        g_parts.push_back({comp, part_name, at, r});
        ++made;
    }
    ue::call(g_gun, L"SetMeshHidden", {made > 0, gun::pawn()});
    uint8_t hidden = 2;
    ue::call_ret(g_gun, L"IsMeshHidden", {}, hidden);
    LOGI("%s newgun: look: %d part(s) made, %d line(s) not understood; the pistol's own mesh hidden %d", TAG, made, bad, hidden);
}

// one part of the parts file made on `owner`, hung on `parent`; nullptr when the line is not understood
API::UObject* make_part(API::UObject* owner, API::UObject* parent, const std::string& line) {
    std::istringstream in(line);
    std::string shape, sock;
    ue::Vec3 at{}, sc{}; ue::Rot r{};
    if (!(in >> shape >> sock >> at.x >> at.y >> at.z >> r.pitch >> r.yaw >> r.roll >> sc.x >> sc.y >> sc.z)) return nullptr;
    if (const size_t colon = shape.find(':'); colon != std::string::npos) shape.resize(colon);
    auto* cls = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    const std::wstring path = shape == "cube" ? L"StaticMesh /Engine/BasicShapes/Cube.Cube" : shape == "sphere" ? L"StaticMesh /Engine/BasicShapes/Sphere.Sphere" : L"StaticMesh /Engine/BasicShapes/Cylinder.Cylinder";
    auto* mesh = API::get()->find_uobject<API::UObject>(path);
    ue::Transform t;
    API::UObject* comp = nullptr;
    if (cls == nullptr || mesh == nullptr || !ue::call_ret(owner, L"AddComponentByClass", {(API::UObject*)cls, true, t, false}, comp) || comp == nullptr) return nullptr;
    ue::call(comp, L"SetStaticMesh", {mesh});
    ue::call(comp, L"SetCollisionEnabled", {(int32_t)0});
    ue::call(comp, L"K2_AttachToComponent", {parent, ue::name(L"None"), ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, false});
    ue::call(comp, L"K2_SetRelativeLocationAndRotation", {at, r, false});
    ue::call(comp, L"SetRelativeScale3D", {ue::Vec3{sc.x / 100.0, sc.y / 100.0, sc.z / 100.0}});
    return comp;
}

// ---- the pickup: the same parts lying in the world at the file's place, until the right hand takes them ----
void drop_pickup() {
    for (auto* c : g_pickup_parts) if (ue::alive(c)) ue::call(c, L"K2_DestroyComponent", {c});
    g_pickup_parts.clear();
    if (ue::alive(g_pickup_root)) ue::call(g_pickup_root, L"K2_DestroyComponent", {g_pickup_root});
    g_pickup_root = nullptr;
}
void make_pickup(API::UObject* pawn) {
    drop_pickup();
    std::ifstream pf(file(PICKUP_FILE));
    double yaw = 0.0;
    if (!pf || !(pf >> g_pickup_at.x >> g_pickup_at.y >> g_pickup_at.z)) return;
    pf >> yaw;
    auto* scene = ue::find_class(L"Class /Script/Engine.SceneComponent");
    ue::Transform t;
    if (scene == nullptr || !ue::call_ret(pawn, L"AddComponentByClass", {(API::UObject*)scene, true, t, false}, g_pickup_root) || g_pickup_root == nullptr) { LOGW("%s newgun: pickup: no root component", TAG); return; }
    ue::call(g_pickup_root, L"K2_SetWorldLocationAndRotation", {g_pickup_at, ue::Rot{0.0, yaw, 90.0}, false});   // rolled 90: it lies on its side
    std::ifstream f(file(PARTS_FILE));
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (API::UObject* c = make_part(pawn, g_pickup_root, line)) g_pickup_parts.push_back(c);
    }
    g_pickup_owner = pawn;
    LOGI("%s newgun: PICKUP lies at %.0f %.0f %.0f (yaw %.0f), %d part(s)", TAG, g_pickup_at.x, g_pickup_at.y, g_pickup_at.z, yaw, (int)g_pickup_parts.size());
}
void draw();
void pickup_tick(float delta) {
    API::UObject* pawn = gun::pawn();
    const bool rg = input::grip(true);
    const bool pressed = rg && !g_rg_was;
    g_rg_was = rg;
    if (pawn == nullptr || g_owned) { if (g_pickup_root != nullptr) drop_pickup(); return; }
    g_pickup_since += delta;
    if (g_pickup_since >= PICKUP_CHECK_S) {
        g_pickup_since = 0.0f;
        if (!ue::alive(g_pickup_root) || g_pickup_owner != pawn) { g_pickup_root = nullptr; g_pickup_parts.clear(); make_pickup(pawn); }
    }
    if (!pressed || !ue::alive(g_pickup_root)) return;
    ue::Vec3 hand{}; ue::Rot hr{};
    if (!gun::controller(controllers::RIGHT, hand, hr)) return;
    const double dx = hand.x - g_pickup_at.x, dy = hand.y - g_pickup_at.y, dz = hand.z - g_pickup_at.z;
    const double d = std::sqrt(dx * dx + dy * dy + dz * dz);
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
    g_parts.clear();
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
    g_parts.clear();
}

void finish_draw() {   // the game's pistol is in the slot: ours takes its place
    if (!spawn()) return;
    swap(true);
    if (auto* p = ue::prop<int32_t>(g_gun, L"WeaponClipSize")) *p = CYLINDER_ROUNDS;
    ammo::fill(g_gun, g_rounds);
    look();
    LOGI("%s newgun: DRAWN: the revolver is the weapon in hand, %d round(s)", TAG, g_rounds);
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
    else LOGW("%s newgun: not understood (or no gun of ours yet)", TAG);
}
} // namespace

API::UObject* actor() { return ue::alive(g_gun) ? g_gun : nullptr; }
bool part_place(const char* name, ue::Vec3& out) {
    for (auto& p : g_parts) if (p.name == name && ue::alive(p.comp)) return ue::call_ret(p.comp, L"K2_GetComponentLocation", {}, out);
    return false;
}
void open_cylinder(bool open) {
    for (auto& p : g_parts) if (p.name == "drum" && ue::alive(p.comp))
        ue::call(p.comp, L"K2_SetRelativeLocationAndRotation", {ue::Vec3{p.at.x, p.at.y - (open ? DRUM_SWING_CM : 0.0), p.at.z - (open ? 1.0 : 0.0)}, p.rot, false});
}
bool pickup_in_reach() {
    if (g_owned || !ue::alive(g_pickup_root)) return false;
    ue::Vec3 hand{}; ue::Rot hr{};
    if (!gun::controller(controllers::RIGHT, hand, hr)) return false;
    const double dx = hand.x - g_pickup_at.x, dy = hand.y - g_pickup_at.y, dz = hand.z - g_pickup_at.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz) <= PICKUP_REACH_CM;
}
bool owned() { return g_owned; }
void request_draw() { if (g_owned) draw(); else LOGI("%s newgun: the chest spot is empty: the revolver has not been picked up", TAG); }
void request_away() { away(); }
bool in_hand() { auto** s = held_slot(); return s != nullptr && g_gun != nullptr && *s == g_gun; }

void tick(float delta) {
    if (!g_state_read) read_state();
    watch();
    pickup_tick(delta);
    if (g_draw_wait > 0.0f) {
        g_draw_wait -= delta;
        auto** slot = held_slot();
        if (slot != nullptr && ue::alive(*slot) && gun::is_pistol(*slot)) { g_draw_wait = -1.0f; finish_draw(); }
        else if (g_draw_wait <= 0.0f) { LOGW("%s newgun: draw: the game's pistol never came into the slot (not owned?): ours alone, if its class is loaded", TAG); finish_draw(); }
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
