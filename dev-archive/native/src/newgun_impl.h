// newgun_impl.h -- what newgun.cpp (the guns) and newgun_lying.cpp (the lying pickups and ammo boxes) share:
// the numbers, the table of guns, a gun's state block, and the few calls one file makes into the other.
// Split out of newgun.cpp on 2026-12-23, move-only (tag pre-split-2026-12-23). newgun_hold.cpp (two hands, sliding parts; b178) uses it too; nothing else does.
#pragma once

#include <windows.h>

#include <chrono>
#include <string>
#include <string_view>
#include <vector>

#include "common.h"
#include "gunparts.h"
#include "ue.h"

namespace sh2vr::newgun::detail {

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
    float counter_right_cm = 0.0f; // the ammo counter further right than Tefa's place, for a gun too wide for it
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
     "colour 0.30 0.32 0.20\ncube - 0 0 0  0 0 0  10.0 5.0 6.0\n", Motion::NONE, 5.0f},   // 2026-12-25: its body hid the rounds (seen in the headset picture)
};
constexpr int GUN_COUNT = (int)(sizeof(DEFS) / sizeof(DEFS[0]));

struct Box { ue::Vec3 at; double yaw = 0; int count = 0; int index = 0; API::UObject* root = nullptr; gunparts::Built look; };
struct Gun {
    const Def* def = nullptr;
    ue::Kept actor;                     // ours (in hand, or kept hidden while away); by its name, never a bare address (SH2-204)
    ue::Kept theirs;                    // the game's own gun ours stands in for (hidden meanwhile)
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
    double swing_held = -1.0;           // >= 0: held there by Enhanced VR Presence's pull (newgun::swing_part); -1 = the gun's own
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
// ---- newgun.cpp ----
extern Gun g_guns[GUN_COUNT];
void ready_guns();
std::wstring folder();
std::wstring file(const Gun& g, const wchar_t* end);
std::string text_of(const std::wstring& path);
void save_state();
void draw(Gun& g);
Gun* gun_out();   // the one of ours in the manager's slot, or nullptr
// ---- newgun_lying.cpp ----
void make_pickup(Gun& g, API::UObject* pawn);
void make_boxes(Gun& g, API::UObject* pawn);
void pickup_tick(float delta);

} // namespace sh2vr::newgun::detail
