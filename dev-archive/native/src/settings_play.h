// settings_play.h -- the named numbers of padhold.cpp, camshake.cpp and doorpush.cpp (b126/b127, 2026-12-20); part of
// sh2vr::settings, split off settings.h when it reached 800 lines (included at its end).
#pragma once

namespace sh2vr::settings {

// ---- no "controller disconnected" box in VR (padhold.cpp, SH2-062 / F-350, 2026-12-20) ----
constexpr const wchar_t* PADHOLD_OFF_FILE = L"sh2vr_padhold_off.txt";   // present = the pad slot is not held (to compare)
constexpr const wchar_t* PADBOX_OFF_FILE = L"sh2vr_padbox_off.txt";     // present = the box is only logged, not dismissed
constexpr const wchar_t* PADBOX_NATIVE_CLASS = L"Class /Script/GameBase.LostPadWidget";   // parent of LostPadWidget_BP_C
constexpr float PADHOLD_FILES_S = 1.0f;      // how often the two switch files are read
constexpr float PADWATCH_FIRST_S = 60.0f;     // DC-002: the first count of who reads the pad, this long after the first poll
constexpr float PADWATCH_AGAIN_S = 10.0f;     // and again only when something new was seen, at most this often
constexpr float START_EMPTY_WATCH_S = 25.0f;  // SH2-118: a weapon the game hands out this long after a load goes back (it came within 25 s in 20 of 91 kept runs)
constexpr float START_EMPTY_MENU_S = 2.0f;    // a menu open earlier than this belongs to the load, not to the player
constexpr int PADWATCH_LINES = 6;             // and never more lines than this in a run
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


} // namespace sh2vr::settings
