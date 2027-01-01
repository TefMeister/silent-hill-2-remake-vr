// settings_play.h -- the named numbers of padhold.cpp, camshake.cpp and doorpush.cpp (b126/b127, 2026-12-20); part of
// sh2vr::settings, split off settings.h when it reached 800 lines (included at its end).
#pragma once
#include "easerule.h"
#include "leanrule.h"
#include "wallfade_rule.h"

namespace sh2vr::settings {

// ---- no "controller disconnected" box in VR (padhold.cpp, SH2-062 / F-350, 2026-12-20) ----
constexpr const wchar_t* PADHOLD_OFF_FILE = L"sh2vr_padhold_off.txt";   // present = the pad slot is not held (to compare)
constexpr const wchar_t* PADBOX_OFF_FILE = L"sh2vr_padbox_off.txt";     // present = the box is only logged, not dismissed
constexpr const wchar_t* PADBOX_NATIVE_CLASS = L"Class /Script/GameBase.LostPadWidget";   // parent of LostPadWidget_BP_C
constexpr float PADHOLD_FILES_S = 1.0f;      // how often the two switch files are read
constexpr float PADWATCH_FIRST_S = 60.0f;     // DC-002: the first count of who reads the pad, this long after the first poll
constexpr float PADWATCH_AGAIN_S = 10.0f;     // and again only when something new was seen, at most this often
constexpr float START_EMPTY_MENU_S = 2.0f;    // a menu open earlier than this belongs to the load, not to the player (emptywatch.h)
// SH2-117 / SH2-118 (2026-12-25): the pad's direction buttons never reach the game in play: left / down / right draw the pistol,
// the shotgun, the rifle [verified-live 2026-12-25, connector, n=1: down = the shotgun 0.13 s later, combat state 2, the arm's own
// draw animation], and no button of ours is one (the map's own press is added after this)
constexpr bool DPAD_KEPT_IN_PLAY = true;
// the cause of both (2026-12-25, dangerdraw.cpp): an enemy near = "in danger" = the game draws the last used weapon, every second.
// While the hand is meant to be empty James is "not in danger" by the game's own switch
constexpr bool DANGER_DRAWS_NOTHING = true;
constexpr const wchar_t* ENEMIES_PART_CLASS = L"Class /Script/SHProto.SHEnemiesManageCmbSubcomp";
constexpr float DANGER_LOOK_S = 1.0f;        // and how often the switch is looked at again (a load brings a new James)
// and the injector's own "a thumb on the right rest turns the left stick into the direction buttons" goes off: with it a player
// whose thumb rests there does not walk, he draws a weapon
constexpr const char* INJECTOR_DPAD_KEY = "VR_DPadShifting";
constexpr int PADWATCH_LINES = 6;             // and never more lines than this in a run
constexpr const wchar_t* BEHIND_FILE = L"sh2vr_behind.txt";   // present = the game runs on behind other windows (test runs only; behind.cpp)
constexpr float PADBOX_LOOK_S = 0.5f;        // how often the box is looked for
constexpr float PADBOX_LOOK_UP_S = 0.25f;    // and while it is up
constexpr int PADBOX_TRIES = 3;              // pad A presses per box at most
constexpr float PADBOX_RETRY_S = 1.5f;       // between them
constexpr int PADBOX_PRESS_POLLS = 8;        // XInput polls pad A is held down for (about 0.1 s at the game's rate)
constexpr float PADBOX_SETTLE_S = 0.8f;      // after the box goes: wait before ReturnToGame, twice that before SetGamePaused
constexpr float PADBOX_CLEANUP_S = 4.0f;     // the clean-up window after a box we saw (never Tefa's own pause later)
constexpr int PADHOLD_LOG_MAX = 300;         // padhold / padbox log lines per run

// ---- no camera shake in VR (camshake.cpp, SH2-067, 2026-12-20) ----
constexpr const wchar_t* CAMSHAKE_MODIFIER_CLASS = L"Class /Script/Engine.CameraModifier_CameraShake";   // plays every shake
constexpr const wchar_t* CAMSHAKE_KEEP_FILE = L"sh2vr_camshake_keep.txt";   // present = shakes left on (to compare)
constexpr float CAMSHAKE_CHECK_S = 1.0f;     // how often the shake modifiers are checked (a new camera manager makes a new one)
constexpr int CAMSHAKE_LOG_MAX = 40;

// ---- push doors by hand (doorpush.cpp, SH2-085, 2026-12-20) ----
constexpr const wchar_t* DOORPUSH_MOVE_CLASS = L"Class /Script/SHProto.SHDoorMovementBaseComponent";   // its list holds the children's
constexpr const wchar_t* DOORPUSH_OFF_FILE = L"sh2vr_doorpush_off.txt";
constexpr float DOORPUSH_LIST_S = 0.5f;          // how often the doors near James are listed
constexpr float DOORPUSH_FILE_S = 1.0f;
constexpr double DOORPUSH_NEAR_CM = 300.0;       // a leaf whose origin is this close to James is checked every tick
constexpr double DOORPUSH_MARGIN_CM = 4.0;       // around the leaf's box: the hand counts as on the door
// The door takes AddPhysicForce only from about 6 a call: 5 moved nothing, 6 swung a closed leaf to 57 degrees in 0.5 s,
// 10 x 30 to 88 [measured 2026-12-20, pretend headset, connector calls, n=1 each]; the pack's 0.1 x hand speed stayed
// under that for a normal push (b127: 20 ticks, sum 139, the door never moved). So: the floor, plus a little per cm/s.
constexpr double DOORPUSH_FORCE_MIN = 6.0;       // any push along the swing gets at least this
constexpr double DOORPUSH_FORCE_PER_CM_S = 0.03; // plus this per cm/s of the hand along the swing
constexpr double DOORPUSH_FORCE_MAX = 12.0;
constexpr const wchar_t* DOORPUSH_TUNE_FILE = L"sh2vr_doorpush.txt";   // "min per_cm_s max" overrides the three while the game runs
constexpr double DOORPUSH_MIN_CM_S = 15.0;       // slower = a resting hand: no push
constexpr double DOORPUSH_JUMP_CM_S = 800.0;     // faster = a jump of the controller (recentre, teleport): ignored
constexpr int DOORPUSH_LOG_MAX = 200;
constexpr bool DOORPUSH_WEAPON = true;           // SH2-233: the held weapon pushes doors too (weaponline.h has its numbers)

// ---- the weapon in James's own hand through a vault, squeeze, crawl or climb (moveweapon.cpp, SH2-097) ----
constexpr bool MOVEWEAPON_ON = true;
constexpr const wchar_t* MOVEWEAPON_OFF_FILE = L"sh2vr_nomoveweapon.txt";   // present = off (looked for at every move's start)
constexpr float MOVEWEAPON_BACK_S = 1.0f;        // after the move the pack has this long to hang it on the VR arms again (it looks every 0.2 s)
constexpr int MOVEWEAPON_LOG_MAX = 200;

// ---- James dies in first person, the view rides his fall (deathview.cpp, SH2-205, b226) ----
constexpr bool DEATH_IN_FIRST_PERSON = true;
constexpr const wchar_t* DEATH_OFF_FILE = L"sh2vr_nodeathview.txt";   // present = the game's own death (looked for with each new James)
constexpr float DEATH_LOOK_S = 0.5f;             // how often a new James's health part is looked for until it is found
constexpr float DEATH_BLACK_AT_S = 4.1f;         // our black begins this long after: the game's own began 4.7 s after in Tefa's clip of 2026-12-31 (n=1)
constexpr float DEATH_BLACK_S = 0.5f;            // ... and takes this long
constexpr double DEATH_ABOVE_FLOOR_CM = 14.0;    // the view never lower than this over the floor he falls on
constexpr int DEATH_HOLD_VIEWS = 8;              // at most this many views (two a picture) drawn from his last own place before the ride begins
constexpr float DEATH_LET_GO_LOOK_S = 0.1f;
constexpr float DEATH_ALIVE_S = 0.5f;            // a living James this long without a load screen: our black goes
constexpr float DEATH_FADE_IN_S = 1.0f;
constexpr int DEATH_LOG_MAX = 80;

// ---- a gun just picked up goes into the hand (holsters.cpp + gungiven.h, SH2-206, b226) ----
constexpr const wchar_t* GIVEN_GUN_ROWS[] = {L"Pistol", L"Shotgun", L"Rifle"};   // the game's rows, as in HOLSTER_SPOTS
constexpr float GIVEN_GUN_LOOK_S = 0.05f;        // how often James's bag is asked (b227: 0.2 before; every picture while a gun is owed)
// b227 [ID SH2-206]: the picked-up gun's model stays in the hand until the real one is there (heldover.cpp)
constexpr double HELDOVER_MOVED_CM = 1.0;        // it has left its place
constexpr double HELDOVER_HAND_CM = 35.0;        // ... and is this near a hand's bone
constexpr double HELDOVER_STEADY_CM = 1.0;       // ... and rides with it: it moved less than this against the hand in one picture
constexpr int HELDOVER_LOOKS_LOGGED = 400;
constexpr float HELDOVER_MAX_S = 3.0f;           // no real gun by then: the copy goes, the hand opens
constexpr const wchar_t* HELDOVER_BONE_L = L"hand_l_bn";
constexpr const wchar_t* HELDOVER_BONE_R = L"hand_r_bn";
// b227 [ID SH2-205] (Tefa: "when he dies, the body must dissapear completely with hands too"): what is still on show at a death is looked
// for this long after it (deathhide.cpp)
constexpr float DEATH_HIDE_AT_S[] = {0.0f, 0.1f, 0.3f, 1.0f, 2.0f, 3.5f};
constexpr int DEATH_HIDE_NAMED = 12;             // so many of them by name in the log
// b227 [ID SH2-036]: the game's hurt colour, blur and red cross held at what they are at full health (hurtfx.cpp)
constexpr bool HURTFX_OFF = true;
constexpr const wchar_t* HURTFX_KEEP_FILE = L"sh2vr_hurtcolour_on.txt";   // present = the game's own hurt colour stays (looked for with each new James)
constexpr float HURTFX_FULL_HEALTH = 100.0f;     // at and over this the game itself has them all at 0 [measured 2026-12-31]
constexpr float HURTFX_AFTER_S = 3.0f;           // healed: held on while the game lets them run down
constexpr float HURTFX_SAY_S = 20.0f;
constexpr int HURTFX_LOG_MAX = 30;
constexpr float GIVEN_GUN_SETTLE_S = 3.0f;      // a new James this long: what his save puts in the bag is no gift
constexpr float GIVEN_GUN_TRY_S = 3.0f;          // the game may refuse the draw while the pick-up still runs: asked again this long, counted only while nothing of the game's is in the way

// headwalk.cpp (SH2-224, 2027-01-01): our own roomscale walk, with Tefa's free lean
constexpr bool HEADWALK_OURS = true;                                        // false = the injector's own walk, as up to b240
constexpr const wchar_t* HEADWALK_INJECTOR_FILE = L"sh2vr_injectorwalk.txt";   // present = the injector's walk for this run (to compare)
constexpr leanrule::Numbers HEADWALK_NUMBERS{25.0, 5.0, 8.0, 0.5, 120.0, 1.5};   // free cm, rest cm, rest cm/s, rest s, catch-up cm/s, times the head's speed
constexpr int HEADWALK_SAY_MOST = 300;                                      // log lines in one run
constexpr float HEADWALK_SAY_S = 2.0f;                                      // the "stopped by something" line at most this often
// wallfade.cpp (SH2-235, 2027-01-01): the head through what stopped James: the picture goes dark
constexpr bool WALLFADE = true;
constexpr const wchar_t* WALLFADE_OFF_FILE = L"sh2vr_nowallfade.txt";       // present = off (to compare)
constexpr wallfade_rule::Numbers WALLFADE_NUMBERS{25.0, 12.0, 12.0, 0.15, 6.0, 40.0, 70.0, 5, 60.0, 100.0};   // free cm; dark from this far before the surface; to this far through it; stopped for s; change a second; no line: from cm, to cm; halvings; the line free: from cm, to cm
constexpr int WALLFADE_SAY_MOST = 60;
// viewease.cpp (SH2-231, F-803, 2027-01-01): the view never jumps around a vault, squeeze, crawl or climb
constexpr bool VIEWEASE = true;
constexpr const wchar_t* VIEWEASE_OFF_FILE = L"sh2vr_noviewease.txt";       // present = off (to compare)
constexpr easerule::Numbers VIEWEASE_NUMBERS{4.0, 0.40, 0.12};              // a jump is over this many cm out of line; the glide's seconds; how soft it starts
constexpr float VIEWEASE_AFTER_S = 1.5f;                                    // watched this long after a move's end (the pack hands the view back up to 0.3 s late)
constexpr double VIEWEASE_GAP_S = 0.25;                                     // a frame this long after the last: no glide across it (a load, a stall)
constexpr int VIEWEASE_SAY_MOST = 200;
constexpr const wchar_t* VIEWTRACE_FILE = L"sh2vr_viewtrace.txt";          // viewtrace.cpp (a probe, SH2-231): present = every frame's view in the log
constexpr int VIEWTRACE_LINES = 3000;                                       // at most this many frames each time the file is put there
constexpr int HEADWALK_DISAGREE_SAY = 200;                                  // the "offsets disagree" line once in this many

} // namespace sh2vr::settings
