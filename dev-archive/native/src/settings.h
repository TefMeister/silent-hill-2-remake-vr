// settings.h -- every number the plugin uses, named, in one place (code-shape rule: no bare numbers in the code).
#pragma once

namespace sh2vr::settings {

// How often the heartbeat line is written to the UEVR log while the game runs (seconds).
constexpr float HEARTBEAT_S = 5.0f;
constexpr int SELFPROF_TOP = 6;   // the heartbeat's cost line names this many of our modules, biggest first

// Where jbusfield's saved parameter files live, under %APPDATA%: the same folder UEVR keeps the profile in.
constexpr const wchar_t* PROFILE_DIR = L"UnrealVRMod\\SHProto-Win64-Shipping";
constexpr const wchar_t* PARAMS_SUBDIR = L"data";

// ---- animation (animation.lua) ----
constexpr int MAX_BONE_DEPTH = 64;            // a guard for the walk up to the root bone
constexpr double HIDDEN_BONE_SCALE = 0.001;   // the Lua's scale for bones that should not show

// ---- hands (hands.lua) ----
constexpr float HANDS_RETRY_S = 1.0f;         // the Lua tried to create the hands once a second (setInterval 1000)
constexpr double HAND_BOUNDS_SCALE = 16.0;    // component.BoundsScale = 16.0: never culled at arm's length
constexpr const char* HANDS_PROFILE = "Main"; // the first (only) profile in hands_parameters.json
constexpr int HANDS_TYPE_FOREARMS = 2;        // main.lua HandsType: None 1, Forearms 2, IK Arms 3 (Tefa plays with 3)
constexpr const wchar_t* LEFT_SOURCE = L"Left";    // controllers.lua sourceNames: the MotionSource of each controller
constexpr const wchar_t* RIGHT_SOURCE = L"Right";

// ---- the IK arms (ik.lua's locals; the names there are kept) ----
constexpr double IK_MIN_SWING_DEG = 0.02;              // IK_MIN_SWING_DEG
constexpr double IK_MIN_TWIST_DEG = 0.02;              // IK_MIN_TWIST_DEG
constexpr double IK_ALIGN_SWING_DEADBAND_DEG = 0.0;    // ALIGN_SWING_DEADBAND_DEG (0.6 only while a scope is active)
constexpr double FOREARM_TWIST_MAX_DEG = 100.0;        // FOREARM_TWIST_MAX_DEG_DEFAULT
constexpr bool SLEEVE_ON = false;                      // sleeve.cpp (2026-12-03): the cuff's share of the hand's bend and twist grows the further the hand is turned (sh2vr_sleeve.txt, first number). OFF until worn: on the simulator, which cannot roll a hand, the old rule showed no hand through the cloth and this one opened the cuff towards the eye
constexpr double SLEEVE_BEND_FROM_DEG = 30.0;          // up to this bend of the hand against the forearm the cuff follows as before
constexpr double SLEEVE_BEND_TO_DEG = 70.0;            // ... and from here on by SLEEVE_BEND_SHARE of the bend
constexpr double SLEEVE_BEND_SHARE = 0.85;
constexpr double SLEEVE_TWIST_FROM_DEG = 50.0;         // the same for the hand's twist about the forearm
constexpr double SLEEVE_TWIST_TO_DEG = 110.0;
constexpr double SLEEVE_TWIST_SHARE = 0.9;
constexpr bool SLEEVE_ELBOW_ON = false;                // sleeve.cpp, the elbow version ([ID SH2-034], 2026-12-09; sleeve_math.h): past a bend of the wrist the elbow swings to the side that straightens it, so the forearm turns with the hand (sh2vr_sleeve.txt, 9th number). OFF until tried on Tefa's hand
constexpr double SLEEVE_ELBOW_FROM_DEG = 35.0;         // up to this bend of the hand against the forearm the elbow stays where the IK put it
constexpr double SLEEVE_ELBOW_TO_DEG = 75.0;           // ... and from here on it goes SLEEVE_ELBOW_SHARE of the way to the least-bend side
constexpr double SLEEVE_ELBOW_SHARE = 0.8;
constexpr double SLEEVE_ELBOW_MAX_DEG = 60.0;          // the furthest the elbow swings about the line shoulder -> hand
constexpr double SLEEVE_ELBOW_SIDE_MIN = 0.15;         // the hand pointing down the line shoulder -> hand has no side to prefer: the rule fades out between these two (the sideways part of its unit direction)
constexpr double SLEEVE_ELBOW_SIDE_FULL = 0.35;
constexpr double SLEEVE_ELBOW_SMOOTH_ALPHA = 0.8;      // how much of the last tick's swing is kept (the elbow glides, as the IK's own pole does)
constexpr float SLEEVE_LOG_S = 5.0f;                   // the log line's pace when the file's 8th number asks for it
constexpr double IK_POLE_MIN_LEN = 0.15;               // the pole projection too short to trust (the non-aggressive path)
constexpr double IK_CTRL_POLE_MIN_LEN = 0.25;          // upProjLen > 0.25 before the controller's up steers the elbow
constexpr double IK_OUTWARD_FRACTION = 0.35;           // outwardDist = upperLen * 0.35
constexpr double IK_POLE_SMOOTH_ALPHA_BASE = 0.72;     // POLE_SMOOTH_ALPHA_BASE
constexpr double IK_POLE_SMOOTH_ALPHA_NEAR = 0.90;     // POLE_SMOOTH_ALPHA_NEAR
constexpr double IK_POLE_SMOOTH_NEAR_LEN = 0.30;       // POLE_SMOOTH_NEAR_LEN
constexpr double IK_DIR_SMOOTH_ALPHA = 0.2;            // nlerpSmoothDir alpha for the arm directions (smoothing > 0 only)
constexpr double IK_POLE_DIR_SMOOTH_ALPHA = 0.4;       // and for the pole
constexpr float IK_TELL_LUA_S = 1.0f;                  // how often the plugin names its arm mesh to the Lua pack

// ---- finger poses (fingers.cpp; hands_animation.lua) ----
constexpr float FINGER_LERP_S = 0.1f;        // animDuration: a finger curls or opens in 0.1 s
constexpr int TRIGGER_PRESSED_OVER = 100;    // bRightTrigger > 100 (of 255) counts as pulled
constexpr const char* THUMBREST_LEFT = "/actions/default/in/ThumbrestTouchLeft";     // the thumb rests when touched
constexpr const char* THUMBREST_RIGHT = "/actions/default/in/ThumbrestTouchRight";

// the frame warp (warp.cpp): config.txt keeps rendering method 0, the plugin switches to 3 once the picture is up
constexpr bool TORCH_BETWEEN_EYES = false;    // torch.cpp: OFF: the per-eye shadow is parallax of a light at the eyes, not a lag (Tefa, warp off: same; 2026-11-13)
constexpr bool ROOMSCALE_STEPS_ASIDE = true;   // roomscale.cpp: roomscale off while the game steers James (2026-11-13)
constexpr float ROOMSCALE_CHECK_S = 0.1f;       // how often that is asked (a vault starts fast)
constexpr uint8_t ROOMSCALE_CUSTOM_MOVEMENT_MODE = 6;   // EMovementMode MOVE_Custom: the game's traversals
constexpr bool TORCH_SHADOWS_OFF = true;      // torch.cpp, b052: the flashlight's main light casts no shadows (Tefa 2026-12-03 in the headset: "fine", "i want these shadows kept off please"; 1.2 ms measured)
constexpr float TORCH_SHARE = 0.20f;          // torch.cpp, b058: 20% (Tefa 2026-12-04 in the headset, with the lens pattern off: "20% brightness is what i'm after"; b052 was 25% with the pattern on); sh2vr_torch.txt: share, then 1/0 for shadows off
constexpr int BOUNCE_MODE = 0;                // 2026-12-06 Tefa: "bounce on everywhere" (the same look across the board; about 64 fps in the armory on the headset). bounce.cpp, b052: the bounce light (r.Lumen.DiffuseIndirect.Allow). 0 the game's own, 1 off where the fog is thin (indoors), 2 always off; sh2vr_bounce.txt overrides
constexpr float BOUNCE_THIN_BELOW = 0.6f;     // the fog's VolumetricFogExtinctionScale under this = thin fog, the bounce light goes off (the prison gun room reads 0.29)
constexpr float BOUNCE_THICK_ABOVE = 0.9f;    // over this = thick fog, the bounce light stays on: off, the town's fog disappears (the town start reads 2.32)
constexpr float BOUNCE_CHECK_S = 1.0f;        // how often the fog is looked at
constexpr int BOUNCE_SAME_CHECKS = 2;         // checks in a row that must agree before it is switched
// lightfresh.cpp, b059 (2026-12-05, row SH2-035): both eyes' light stores refreshed after a load, a big jump, a part of the world loading
constexpr int LIGHTFRESH_MODE = 2;               // 0 never, 1 after loads and big jumps, 2 also when a part of the world loads or unloads; sh2vr_lightfresh.txt overrides
constexpr float LIGHTFRESH_CHECK_S = 1.0f;       // how often the settings file, the bounce light and the loaded parts are looked at
constexpr float LIGHTFRESH_JUMP_CM = 3000.0f;    // the player moved further than this in one frame = a jump (8 m steps left both eyes level, 60 m steps did not: measured)
constexpr float LIGHTFRESH_AFTER_LOAD_S = 2.0f;  // the first refresh this long after the player is there again
constexpr float LIGHTFRESH_SECOND_S = 10.0f;     // and a second one this long after (the world goes on loading after a load)
constexpr float LIGHTFRESH_AFTER_JUMP_S = 1.0f;  // after a jump or the bounce light coming on
constexpr float LIGHTFRESH_JUMP_SECOND_S = 7.0f; // and a second one this long after a jump (1 s alone was too early: one eye stayed behind, 3 of 3)
constexpr float LIGHTFRESH_AFTER_STREAM_S = 1.5f;   // after a part of the world loaded
constexpr float LIGHTFRESH_STREAM_QUIET_S = 20.0f;  // at most one refresh this often for parts loading (each is one ~10 ms frame)
constexpr int LIGHTFRESH_MAP_FRAMES = 2;         // frames the blocking map's full rebuild is on (10 ms each, measured held on)
constexpr float LIGHTFRESH_GAP_S = 0.5f;         // then this long, so the far-light store is traced against the fresh map
constexpr int LIGHTFRESH_STORE_FRAMES = 2;       // frames the far-light store's full refresh is on (1.2 ms each)
// b065 (2026-12-09, SH2-035): the after-load refreshes wait for the game's load screen to leave (it holds "PRESS ANY BUTTON TO
// PLAY" with the player already there; three refreshes behind it left both eyes dark, 15 against 48, pretend headset b064).
// The class read from the program file (a native class, never unloads) [inferred-static 2026-12-09]; that it IS the press
// screen is what the next run's log shows ("lightfresh: the load screen went away after N s"; the widget list at each load).
constexpr bool LIGHTFRESH_WAIT_FOR_LOAD_SCREEN = true;
constexpr const wchar_t* LOAD_SCREEN_WIDGET_CLASS = L"Class /Script/SHProto.SHLoadingScreenWidget";   // its own fields: BackgroundMovie_img, HintText_lbl, LoadingHints, HintMaxTime
constexpr float LIGHTFRESH_SCREEN_MAX_HOLD_S = 300.0f;   // held longer than this: let go by time and said in the log (a wrong class or one that stays up hidden must never stop the refreshes for good)
constexpr int LIGHTFRESH_WIDGET_LIST_MAX = 16;   // at each load (the first 8) the on-screen widget classes are logged, at most this many: finds the right one if the class above is not it
constexpr bool LIGHTFRESH_STORE_ONLY_WHEN_SHARED = true;   // b064: while both eyes share one blocking map, the refresh skips the map's 2 x 10 ms rebuild (pretend headset 2026-12-09: the store alone levelled both eyes after 2 of 2 loads and a 240 m jump; the map step added <1 %)
// lightshare.cpp, b063 (2026-12-09, row SH2-035): the right eye reads the left eye's blocking map (the engine's own sharing route). Offsets read from the program file, dev-archive/recon/2026-12-09-shared-light-store/
constexpr bool LIGHTSHARE_ON = true;                          // ON from b064 (pretend headset 2026-12-09: one map updated once a frame, eyes level through 3 jumps, 320 m, 4 loads, 2 menu trips); sh2vr_lightshare.txt (0 / 1) overrides, read live
constexpr float LIGHTSHARE_CHECK_S = 1.0f;                    // how often the switch and the eye records are looked at
constexpr int LIGHTSHARE_STABLE_LOOKS = 3;                    // looks in a row that must find the same two eye records before anything is written
constexpr float LIGHTSHARE_REFRESH_AFTER_S = 1.0f;            // a light-store refresh this long after sharing starts or stops
constexpr unsigned LIGHTSHARE_VIEWSTATES_OFFSET = 0xD0;       // the local player's list of per-eye scene records (found live 2026-12-05, n=3 starts)
constexpr unsigned LIGHTSHARE_ELEMENT_SIZE = 0x38;            // one entry of that list
constexpr unsigned LIGHTSHARE_REFERENCE_OFFSET = 0x8;         // the record's address inside an entry
constexpr unsigned long long LIGHTSHARE_VIEWSTATE_VTABLE_RVA = 0x69E6538;   // the scene record's function table (its constructor at 0x1437D0440 writes it): the check that these ARE scene records of this game version
constexpr unsigned LIGHTSHARE_MAP_OFFSET = 0x25A0;            // scene record -> counted pointer to its blocking map (constructor 0x1437D0B28..B65; the per-view update reads it at 0x143384D6E)
constexpr unsigned LIGHTSHARE_COUNT_OFFSET = 0x8;             // the map object's use count (lock inc [rax+8] at 0x1437D0B65)
constexpr unsigned LIGHTSHARE_UPDATE_INDEX_OFFSET = 0x248;    // the map object's update counter, kept 0..128 by the per-view update (0x143384D96..DB0)
constexpr int LIGHTSHARE_MAX_USES = 8;                        // a use count above this is not a fresh per-eye map: leave it alone
constexpr bool LIGHTSHARE_FREE_ORPHAN = false;               // new eye records: give back the right eye's old map the way the record's destructor does (0x1437D4116..4136); false = leave it (a leak, never a crash)
constexpr bool TUNING_ON = true;              // tuning.cpp: the cheaper rendering values Tefa could not see (2026-11-13)
constexpr int LESSDRAW_LEVEL = 1;             // tuning.cpp, less to draw (2026-12-10, b079): 0 off, 1, 2, 3 (3 = + small things' shadows start nearer: out of the default since b087, Tefa saw shadows pop in); sh2vr_lessdraw.txt overrides
// shadowlamps.cpp, b080 (2026-12-10, row SH2-049): shadows on the nearest N lamps only; OFF unless sh2vr_shadowlamps.txt is in the profile
constexpr float SHADOWLAMPS_CHECK_S = 1.0f;          // how often the switch file and the distances are looked at
constexpr float SHADOWLAMPS_SCAN_S = 10.0f;          // how often the full list of lights is rebuilt (walks every object: slow)
constexpr float SHADOWLAMPS_COUNT_RADIUS_M = 40.0f;  // the log counts lamps this near James
constexpr double SHADOWLAMPS_SWAP_MARGIN_M = 2.0;    // a lit lamp stays lit this far past the cutoff (no flicker between two lamps)
// rdgworkers.cpp, b086 (2026-12-10, row SH2-049): the render graph's pass lists replayed by worker threads; a TEST, OFF unless sh2vr_rdgworkers.txt holds 1
constexpr float RDGWORKERS_CHECK_S = 2.0f;            // how often the switch file is looked for
constexpr unsigned RDGWORKERS_RVA = 0x3FEA038;         // `xor r8d, r8d` before FRDGBuilder::Execute's call of QueueAsyncCommandListSubmit (found 2026-12-10, note 2026-12-10h)
constexpr unsigned short RDGWORKERS_OFF = 0x3345;      // the game's own first two bytes there: 45 33 (c0) = xor r8d, r8d = priority Disabled
constexpr unsigned short RDGWORKERS_ON = 0x8B44;       // ours: 44 8B (c0) = mov r8d, eax = priority Normal (eax is 1 there)
constexpr unsigned RDGWORKERS_BEFORE = 19;             // the checked bytes start this far before the two
constexpr unsigned char RDGWORKERS_AROUND[] = {0xB8, 0x01, 0x00, 0x00, 0x00, 0x4C, 0x89, 0x6D, 0x20, 0x89, 0x45, 0x28, 0x45, 0x33, 0xC9, 0x0F, 0x28, 0x45, 0x20,
                                               0x45, 0x33, 0xC0, 0x66, 0x0F, 0x7F, 0x85, 0xA0, 0x00, 0x00, 0x00, 0xE8};   // mov eax,1 ... xor r9d,r9d ... [the two] ... call
// reflprobe.cpp, b099 (2026-12-18, row SH2-045): what the Lumen reflections' blend step is handed for each eye; a MEASURING switch, OFF unless sh2vr_reflprobe.txt holds 1 or 2.
// Every number read from the program file with nothing running (dev-archive/tools/exexref, modding-notes/2026-12-18e); the exe's SHA-1 then: d1c47e0f56925cfbbdfaf5b1ccd4fa9cca0a670e
constexpr float REFLPROBE_CHECK_S = 2.0f;                 // how often the switch file is looked for, and a full line per eye record printed
constexpr int REFLPROBE_SLOTS = 4;                        // eye records kept apart (two eyes; room for a scene capture's)
constexpr unsigned REFLPROBE_STEP_RVA = 0x350C3D0;        // UpdateHistoryReflections (names the texture "Lumen.Reflections.NumHistoryFramesAccumulated" at 0x350C44C)
constexpr unsigned REFLPROBE_CALL_RVA = 0x3505B95;        // its ONE caller: E8 36 68 00 00, inside RenderLumenReflections (0x3504590)
constexpr unsigned char REFLPROBE_STEP_HEAD[] = {0x48, 0x8B, 0xC4, 0x4C, 0x89, 0x48, 0x20, 0x4C, 0x89, 0x40, 0x18, 0x55, 0x53, 0x41, 0x56, 0x41};   // the step's first 16 bytes
constexpr unsigned REFLPROBE_VIEW_RECT = 0x2478;          // the view: the rectangle it is drawn with this frame (4 whole numbers; copied to the eye record at 0x350CF89..CFBC)
constexpr unsigned REFLPROBE_VIEW_STATE = 0x2488;         // the view: its eye record (0x350C4CA)
constexpr unsigned REFLPROBE_VIEW_CAMERA_CUT = 0x199C;    // the view: camera cut this frame (0x350C4FC: history not used)
constexpr unsigned REFLPROBE_VIEW_FLAGS = 0xA490;         // the view: a byte of flags
constexpr float PLACELOG_EVERY_S = 1.0f;                   // placelog: one line a second (Tefa's headset screenshots carry the second in their name)
constexpr int PLACELOG_MAX_VOLUMES = 2000;                // placelog: post-process volumes looked at per line, at most
constexpr size_t PAUSEDIFF_VIEW_BYTES = 0xB100;            // pausediff: bytes of the view looked at (the flag byte the probe reads sits at 0xA490; from b112 past the kept pictures of the frame before: 0xAC18, 0xAC78, 0xAC98 with its rectangle at 0xACB0, 0xAE28)
constexpr size_t PAUSEDIFF_FAMILY_BYTES = 0x800;           // pausediff: bytes of the view family looked at
constexpr float PAUSEDIFF_SETTLE_S = 0.5f;                 // pausediff: no looks for this long after the pause state changes
constexpr float PAUSEDIFF_SAY_S = 10.0f;                   // pausediff: a result line at most this often
constexpr unsigned PAUSEDIFF_MIN_LOOKS = 120;              // pausediff: looks needed in each state before a result
constexpr int PAUSEDIFF_MAX_SAID = 4000;                   // pausediff: offsets (or runs) listed per report, at most (b113: was 60, which hid everything past view + 0x1890; fault F-485)
constexpr int PAUSEDIFF_PER_LINE = 24;                     // pausediff: offsets (or runs) per log line; a report goes over as many lines as it needs (b113: the logger cuts a long line off)
constexpr unsigned char REFLPROBE_FLAG_READ_ONLY = 0x01;  //   bit 0: the eye record must not be written this frame (0x350CF77: the step stores nothing)
constexpr unsigned char REFLPROBE_FLAG_TRANSFORMS_RESET = 0x08;   // bit 3: last frame's camera is not valid (0x350C509: history not used)
constexpr unsigned REFLPROBE_SCENE_EXTENT = 0x10;         // the scene textures: the buffers' size, two whole numbers (0x350C8D3)
constexpr unsigned REFLPROBE_STATE_RECT = 0x12F0;         // the eye record: the reflections' stored rectangle (read 0x350C8DD..8FC, written 0x350CF97..CFBC; no other writer in the renderer)
constexpr unsigned REFLPROBE_STATE_SCALE = 0x1300;        // the eye record: the stored four scale numbers (read 0x350C872, written 0x350CFDE from the engine's function at 0x4F0AC20)
constexpr unsigned REFLPROBE_STATE_HISTORY = 0x1310;      // the eye record: the stored reflection picture (0x350C4DA)
constexpr unsigned REFLPROBE_DESC_SLOT = 2;               // that picture's "describe yourself" call: function table +0x10 (0x350C51A)
constexpr unsigned REFLPROBE_DESC_EXTENT = 0x34;          // the size inside what it returns (0x350C521, 0x350C52E)
constexpr unsigned REFLPROBE_TEMPORAL_RVA = 0x7E190BC;    // r.Lumen.Reflections.Temporal's number as the step reads it (0x350C4B5); 1 in the file
constexpr unsigned long long REFLPROBE_IMAGE_SPAN = 0x8B6B000;   // the program's size in memory: a function address outside it is never called
constexpr unsigned long long REFLPROBE_REACH = 0x70000000;       // how far from the call our 44-byte stub may sit (a 32-bit call reaches 0x7FFFFFFF)
constexpr float REFLPROBE_SCALE_TOLERANCE = 0.00002f;     // two scale numbers this near count as the same
// decalhide.cpp, b085 (2026-12-10, row SH2-049): decals nobody can see are not drawn; OFF unless sh2vr_decalhide.txt is in the profile
constexpr double DECALHIDE_EDGE_CM = 150.0;          // the neighbour lines run this far past the decal's edges (the file's 2nd number)
constexpr double DECALHIDE_NEAR_M = 6.0;             // a decal this near the eye is always drawn (the file's 3rd number)
constexpr double DECALHIDE_VIEW_H_DEG = 42.0;        // "the middle of the view": this far to each side of straight ahead (4th number); the Quest 3 shows about 54
constexpr double DECALHIDE_VIEW_V_DEG = 38.0;        // and this far up and down (5th number); the Quest 3 shows about 48
constexpr float DECALHIDE_QUIET_S = 1.0f;            // none of a decal's surfaces drawn on screen for this long before it goes out (6th number)
constexpr float DECALHIDE_SETTLE_S = 0.25f;          // a decal must have been in the middle of the view this long before it may go out
constexpr double DECALHIDE_PAD_CM = 30.0;            // the lines reach this far past the decal's own depth, both ways
constexpr double DECALHIDE_MOVED_CM = 1.0;           // a decal found this far from where it was is a moving one: never ours again
constexpr float DECALHIDE_OUT_FADE = 1000.0f;        // the fade size that takes a decal out (the game's own is 0.01 on every decal)
constexpr unsigned DECALHIDE_DRAWN_OFFSET = 0x33C;      // a mesh component's "last drawn" time (found live 2026-12-10: 1500 meshes read twice 3 s apart)
constexpr unsigned DECALHIDE_ON_SCREEN_OFFSET = 0x340;  // its "last drawn on screen" time, -1000 = never (the same reading)
constexpr int DECALHIDE_SELF_CHECKS = 300;              // surfaces on which the stamps are checked against the engine's function before anything is taken out
constexpr int DECALHIDE_MAX_SURFACES = 12;             // a decal touching more meshes than this is too vague to judge: always drawn
constexpr double DECALHIDE_BOX_EDGE_CM = 25.0;          // the decal's box is widened by this when meshes are matched by their boxes
constexpr float DECALHIDE_MESH_SCAN_S = 15.0f;          // how often the list of meshes is rebuilt (walks every object)
constexpr int DECALHIDE_BOXES_PER_FRAME = 400;          // mesh boxes read a frame
constexpr int DECALHIDE_BOX_MATCH_PER_FRAME = 6;        // decals matched against the mesh boxes a frame (each walks the whole list)
constexpr float DECALHIDE_FILE_S = 1.0f;             // how often the switch file is read
constexpr float DECALHIDE_SCAN_S = 5.0f;             // how often the full decal list is rebuilt (walks every object)
constexpr float DECALHIDE_REPORT_S = 1.0f;           // the log line
constexpr int DECALHIDE_RESOLVE_PER_FRAME = 30;      // new decals looked up a frame (five lines each)
constexpr int DECALHIDE_VERIFY_PER_FRAME = 10;       // known decals whose place is read again a frame
constexpr int DECALHIDE_LEARN_PER_FRAME = 40;        // surfaces asked "drawn lately?" a frame beyond the ones needed
constexpr int DECALHIDE_HIDES_PER_FRAME = 60;        // at most this many taken out in one frame (putting back has no limit)
constexpr float CMDCOUNT_REPORT_S = 1.0f;            // cmdcount.cpp (b081): how often the per-frame command counts are logged
constexpr bool BENTNORMAL_OFF = false;           // b109, SH2-045: the bounce light's bent-normal step off (tuning.cpp: the paused right eye read it unfilled); sh2vr_bentnormal.txt in the profile brings the game's own back
constexpr float BENTNORMAL_CHECK_S = 1.0f;        // how often it is looked at (the game writes its own back at loads)
constexpr int BENTNORMAL_MAX_SAID = 40;           // log lines about it per run
// b110: NOT a cure after all (start 1 of b109 clean at 5 pauses, start 2 the faint second picture at 7 of 7 with the step off): each switch only moves which leftovers the unfilled read picks up. Off again; the code stays for the next test.
constexpr unsigned RDGLIST_CREATE_RVA = 0x1071CA0;   // rdglist.cpp: FRDGBuilder::CreateTexture (found from the call at exe + 0x35A1940 that makes "Lumen.ScreenProbeGather.ScreenBentNormal")
constexpr size_t RDGLIST_DESC_BYTES = 48;            // of a MADE picture's description kept per line (the size sits at + 0x20)
constexpr unsigned RDGLIST_REGISTER_RVA = 0x3FFF360; // rdglist.cpp: FRDGBuilder::RegisterExternalTexture(kept picture, name, flags) (found 2026-12-19 from the two callers that fall back on the name L"External": exe + 0x3FFF650 jumps here)
constexpr unsigned RDGLIST_EVERY_RVA = 0x1069160;    // rdglist.cpp: the frame-picture record's own constructor (this, name, description, flags): EVERY picture of a frame passes here, also the ones whose making is built into the caller (the DLSS output "DLSSOutputSceneColor" at exe + 0x12A0AA0, which the making function never sees)
constexpr size_t RDGLIST_KEPT_BYTES = 72;            // of a HANDED-IN picture's own description kept per line (name pointer at + 0, size at + 0x34, read at exe + 0x3FFF3F2)
constexpr size_t RDGLIST_KEPT_EXTENT_OFFSET = 0x34;  // width then height in a kept picture's description
constexpr size_t RDGLIST_EXTENT_OFFSET = 0x20;       // width then height, two 32-bit numbers (read at exe + 0x1071CB8)
constexpr size_t RDGLIST_NAME_CHARS = 64;            // of the picture's name kept per line
constexpr int RDGLIST_DEFAULT = 6000;                // pictures listed per ask when the file names no number
constexpr int RDGLIST_MAX = 20000;                   // the most one list holds
constexpr float RDGLIST_LOOK_S = 0.5f;               // how often the ask file is looked for
constexpr float RDGLIST_MAX_S = 3.0f;                // a list is saved after this long even when not full
constexpr unsigned REFLWIPE_COLOUR_CALL_RVA = 0x350553A;    // reflwipe.cpp: the call that makes "Lumen.Reflections.ResolvedSpecularIndirect" (its E8 byte), in the Lumen reflections function exe + 0x3504590
constexpr unsigned REFLWIPE_VARIANCE_CALL_RVA = 0x35055BD;  // reflwipe.cpp: the call that makes "Lumen.Reflections.ResolveVariance"
constexpr unsigned REFLWIPE_RADIANCE_CALL_RVA = 0x350528E;  // reflwipe.cpp (b114, level 2): the call that makes "Lumen.Reflections.TraceRadiance" (half size, never wiped by the engine)
constexpr unsigned REFLWIPE_HIT_CALL_RVA = 0x3505368;       // reflwipe.cpp (b114, level 2): the call that makes "Lumen.Reflections.TraceHit"
constexpr unsigned REFLWIPE_COUNT_CALL_RVA = 0x350C4B0;     // reflwipe.cpp (b114, level 3): the call that makes "Lumen.Reflections.NumHistoryFramesAccumulated" (in the time blend exe + 0x350C3D0)
constexpr unsigned REFLWIPE_WIPE_RVA = 0x40290C0;           // reflwipe.cpp: the engine's whole-picture wipe (builder, picture, colour), the one it uses on the two sister pictures at exe + 0x3505B44 / + 0x3505B56
constexpr unsigned long long REFLWIPE_DRAWABLE_BIT = 1;     // reflwipe.cpp: "can be drawn to" in a picture description's first 8 bytes (the engine sets the same bit on the same two descriptions at exe + 0x3505AE7 / + 0x3505B08)
constexpr int REFLWIPE_DEFAULT_LEVEL = 2;                   // reflwipe.cpp (b115, Tefa 2026-12-19: "full Lumen reflections with the wipe always on"): the level with NO switch file; a file with 0 = off, 1 / 3 = that level
constexpr float REFLWIPE_LOOK_S = 0.5f;                     // reflwipe.cpp: how often the switch file is looked for
constexpr float REFLWIPE_SAY_S = 30.0f;                     // reflwipe.cpp: a count line at most this often while on
constexpr unsigned long long RDGLIST_REACH = 0x70000000ull;   // how far from the function a stub page is looked for (a 32-bit jump)
constexpr int TUNING_MAX_TRIES = 3;          // tries in a row before a value that does not take is left alone
constexpr float STALL_LOG_MS = 100.0f;        // plugin.cpp: a frame longer than this is logged with its time (Tefa's freezes)
constexpr float TUNING_CHECK_S = 5.0f;        // how often they are looked at again (the game writes its own back)
constexpr bool WARP_AUTO_ON = false;   // b052 (Tefa 2026-12-03: "i really think we have to drop the AFW for now"): the frame warp stays off unless sh2vr_warp.txt is in the profile; when true, sh2vr_nowarp.txt keeps it off
constexpr const char* WARP_MODE = "3";        // warp.cpp: the warp's mode, set with the switch (2 = Tefa's "dome" jitter near James; 3 since b041)
constexpr float WARP_AFTER_S = 10.0f;         // seconds of the headset drawing before the switch (a start with 3 crashes)
constexpr bool START_SAFE_ON = true;          // startsafe.cpp: the two settings below put back in config.txt as the DLL loads (SH2-032)
constexpr const char* START_SAFE[][2] = {{"VR_GhostingFix", "false"}, {"VR_RenderingMethod", "0"}, {"VR_NativeStereoFix", "false"}};   // b058 on (cured the double picture on Godlike, Tefa 2026-12-04); b061 OFF (Tefa 2026-12-05, Medium: "switch off the native stereo fix to start automatically")   // a start with either crashes
constexpr bool GHOSTFIX_AUTO_ON = false;   // b075, Tefa worn 2026-12-09: "can we turn off the Ghostin Fix? i just did and it looks fine for now". Was true:      // ghostfix.cpp: the injector's ghosting fix switched on after the start (on from the start = the start crash)
constexpr float GHOSTFIX_AFTER_S = 20.0f;     // seconds of the headset drawing before the switch (the crash came within ~2 s of the injector's first pick, at the start of drawing)
constexpr unsigned GHOSTFIX_READBACK_MS = 1000; // how long after the switch the value is read back and logged
constexpr bool WARP_NEAR_SCALE_ON = true;     // warpscale.cpp: stand in the injector's call to the frame warp
constexpr float WARP_NEAR_SCALE = 1.0f;       // how many times larger the scene is described to the warp (1 = untouched; sh2vr_warpscale.txt overrides)
constexpr float WARP_NEAR_SCALE_MIN = 0.1f;   // what the file may ask for
constexpr float WARP_NEAR_SCALE_MAX = 100.0f;
constexpr float WARP_TURN_DEG_PER_FRAME = 0.0f;   // warpscale.cpp: a mode 2 call is made as mode 3 while the view turns faster than this (0 = never; second number in the file)
constexpr float WARP_HAND_M_PER_S = 0.0f;         // ... or while a controller moves through the room faster than this (0 = never; third number in the file)
constexpr float WARP_HAND_SPEED_GLITCH = 15.0f;   // a "speed" above this is a tracking jump, not a hand
constexpr int WARP_TURN_HOLD_FRAMES = 12;         // how many frames mode 3 stays after the last fast frame
constexpr float WARP_REPORT_S = 10.0f;
constexpr int HANDPASTE_MODE = 0;                 // handpaste.cpp: 0 off, 1 on, 2 on with the tint (4th number in the file)
constexpr bool DEBAND_ON = false;                 // deband.cpp: the fog's contour lines (8-bit steps) smoothed and grained; OFF since b043: measured 2026-11-22, it reaches only the made-up pictures (the drawn eye has already left when our code runs), and half the frames is no cure. File sh2vr_deband.txt "on radius threshold grain [test view]" switches it on for tests
constexpr bool DEBAND_COPY_PROBE = false;            // deband.cpp, b053: log the first big 8-bit texture copies (who copies what, on which thread); for finding the injector's copy without the warp
constexpr int DEBAND_COPY_PROBE_LINES = 24;
constexpr float DEBAND_RADIUS_PX = 12.0f;         // how far around a pixel the four samples are taken (pixels of the eye's picture)
constexpr float DEBAND_THRESHOLD_LEVELS = 1.0f;   // only where the four average out to within this many 8-bit levels of the pixel and none is more than three times that away (a slow gradient, not a texture)
constexpr float DEBAND_GRAIN_LEVELS = 1.0f;       // the fine grain added there, in levels (triangular)
constexpr bool HANDPASTE_BOX_ON = true;           // b044: the pass draws and copies only a box around the hands, arms and weapon (the whole 2688 x 2880 picture cost 0.8 ms a frame on the real headset, 72 -> 67 a second)
constexpr float HANDPASTE_BOX_MARGIN = 0.10f;     // the box is this much wider all round (share of the picture)
constexpr float HANDPASTE_BOX_AHEAD_M = 0.9f;     // a weapon reaches this far along where the controller points, and
constexpr float HANDPASTE_BOX_ASIDE_M = 0.3f;     // this far behind it, above and below it
constexpr float HANDPASTE_BLOCKED_NEARER = 0.60f;  // b045, mode 3: the other eye "cannot see" a spot when what it sees in that direction is nearer than this share of the spot's distance
constexpr float DEBAND_SMOOTH = 0.0f;             // deband.cpp (b045): how much of the four-pixel average is taken (0 = none, grain only: Tefa 2026-11-22, the smoothing read as more fog); 6th number in the file
constexpr int OWNMASK_MODE = 0;                   // ownmask.cpp, 2026-12-03: our own "what moves" picture handed to the warp in its both mode. 0 off (until proven in the headset), 1 / 2 tests (nothing / everything moves), 3 = near and drawn as a moving object (10th number in the file)
constexpr float OWNMASK_NEAR_M = 1.5f;            // mode 3: nearer than this may be "moving"; everything beyond is still for the warp (shown one tick old)
constexpr float VELFIX_TIMES = 1.6f;              // velstats.cpp, the probe and the candidate fix: a near pixel's velocity is "far longer" than its motion vector beyond this many times ...
constexpr float VELFIX_FLOOR = 0.004f;            // ... plus this much (picture units, the picture is 2 wide)
constexpr float OWNMASK_BAR = 0.004f;             // mode 4 (b049): the hand test's own bar, the unit of the far bar (the 6th number of the file replaces it when it is not 0)
constexpr float OWNMASK_BAR_FIRST = 3.0f;         // ... the far bar right beyond the near line, in times that unit (15th number in the file)
constexpr float OWNMASK_BAR_GROW_PER_M = 0.5f;    // ... it grows by this many units for every metre beyond the near line (12th number)
constexpr float OWNMASK_BAR_CAP = 6.0f;           // ... to at most this many units (13th number)
constexpr bool HANDPASTE_NEAR_GUARD = false;      // b051, the dark hand, DISPROVED as a cure 2026-12-03 (bad pictures 10.6 in 100 with it against 3.8 without, and 9.1 with no repaint at all: the repaint hides part of the fault, it does not make it). Kept as a switch: the mode 3 patch repaint leaves a pixel where the other eye's fresh depth shows a near thing on this pixel's line of sight (16th number in sh2vr_warpscale.txt, 0 = off, as b045-b050)
constexpr bool HANDPASTE_IN_MODE3 = true;         // b042, 2026-11-22: the hands' own pass also after a warp call in mode 3 (9th number in the file, 0 = off); there the warp's own hands are striped and speckled on made-up pictures and it leaves an edge band and holes beside them
constexpr const wchar_t* HANDPASTE_SHADER_FILE = L"sh2vr_handpaste.hlsl";   // a file of this name in the profile replaces the built-in pixel program, re-read when it changes (development only)
constexpr float HANDPASTE_MAX_SHIFT = 0.15f;      // the largest shift of a hand in one made-up picture (share of the picture: a tracking jump is not followed)
constexpr float HANDPASTE_MAX_TURN_DEG = 25.0f;   // a hand that turned or moved more than this in one frame is a tracking jump: not followed
constexpr float HANDPASTE_MAX_STEP_M = 0.25f;
constexpr float HANDPASTE_BLEND_M = 0.15f;        // between the two hands their moves are blended over this distance
constexpr float HANDPASTE_AGAINST_ROOM = 0.004f;  // a pixel is hand or weapon when it moves against the room by more than this (the picture is 2 wide; 6th number in the file, 0 = closeness alone)
constexpr bool HANDPASTE_REACH_ON = false;        // OFF since 2026-11-14 01:55: the lines along the controller's axes cut a pipe and the shotgun's pump in two (Tefa's clips); to be redone from the held weapon's real size
constexpr float HANDPASTE_WEAPON_RADIUS = 0.16f;  // hands and weapon = within this of the line a controller points along or stands up along (metres)
constexpr float HANDPASTE_ARM_RADIUS = 0.22f;     // ... or within this of the line from the controller to that shoulder
constexpr float HANDPASTE_SHOULDER[3] = {0.20f, -0.25f, 0.05f};   // a shoulder against the head: out, down, back (metres)
constexpr int HANDPASTE_CARRY = 1;                // how a made-up picture's hands are carried: 1 = by the hand THE GAME DREW in the two frames (drawnpose.cpp, 2026-11-18), 0 = by the raw controller (b020-b029); 7th number in the file
constexpr int HANDPASTE_KEEP_FRAMES = 3;         // 2026-11-19: a refused carry repeats the hand's last good one for at most this many made-up pictures in a row (7th number 1); 7th number 2 = the raw controller at once, as b032
constexpr float HANDPASTE_CARRY_MAX_DIFFER_M = 0.05f;   // the drawn hand's carry further than this from the raw controller's = something is wrong (a convention, a mismatched frame): the raw one is used and counted
constexpr bool DRAWNPOSE_ON = true;               // drawnpose.cpp: every view's place and both drawn hands recorded for the render thread
constexpr float DRAWNPOSE_KEY_TOL_M = 1e-6f;      // a view's place matches a record within this (times the coordinate's size: a few float steps; the two are built from the same numbers)
constexpr double DRAWNPOSE_ORIGIN_TOL_M = 2e-4;   // the warp measures its views from its own origin (learned live): a record fits a call when record minus call is that shift within this
constexpr int DRAWNPOSE_ORIGIN_CONFIRM = 3;       // the same shift in this many calls running = the origin
constexpr int DRAWNPOSE_ORIGIN_DROP = 30;         // this many calls running with no fitting record = the origin moved (a load): learned again
constexpr int DRAWNPOSE_HAND_TICKS = 0;            // the hands paired with a view: those of the same record (0), or of the record this many ticks later (8th number in the file; a test switch)
constexpr float DRAWNPOSE_TURN_TOL = 2e-5f;       // ... and its turn (the numbers of the view axis) within this: about a thousandth of a degree
constexpr float HANDPASTE_FILL_STEP = 0.006f;     // the search for the background beyond the warp's leftover copy moves at least this share of the picture a step (16 steps); 2026-11-19: with the head still it had moved 0 and left the old gun
constexpr float HANDPASTE_NEAR_M = 1.0f;          // nearer than this and marked moving by the game = hands and weapon (5th number)            // how often the module's counts are logged

// ---- the button layer (buttons.cpp, 2026-10-29) ----
constexpr bool BUTTONS_LAYER_ON = true;        // one layer decides what the game sees; off = the raw pad as before
constexpr bool QUICK_TURN_ON = false;          // right stick up = quick turn (Tefa: a setting, off by default)
constexpr int STICK_DODGE_AT = 20000;          // the right stick this far up (of 32767) = quick turn (the dodge is the stick's click since 2026-11-15)
// the menu button (the pad's START), 2026-11-15, the shared Visceral layout (Tefa 2026-11-14: "menu tap = journal /
// objectives; menu held 0.3 s = pause menu"). Silent Hill 2 has no journal button: its memos are in the inventory, so a
// tap = the inventory (the game's BACK), a hold = the pause menu (the game's START).
constexpr unsigned long long MENU_HOLD_MS = 300;
// 2026-11-15 (/lm, simulator + VR Bench): OFF. A 0.6 s hold of the Quest menu button reached the game as a short START
// (the hold was never seen; it opened the inventory like a tap), so with this on the menu button could no longer pause.
// UEVR seems to pass the button as a pulse [hypothesis]: needs the button's real state from UEVR's own action first.
// 2026-12-04, b055 (Tefa: "do the 2 others"): ON again, read from the injector's OWN menu-button action instead of the
// pad's START. The tap / hold only takes a press over once that action has been seen pressed in this run; until then
// (a runtime that never reports it) the pad's START passes as it is = the game's pause, as on b028 to b054. While a
// press is ours, and MENU_GRACE_MS after it is let go, the pad's own START is kept from the game (a pulse the
// injector may send at the press or at the release would otherwise open or close the pause menu by itself).
constexpr bool MENU_TAP_HOLD_ON = true;
constexpr const char* MENU_BUTTON_ACTION = "/actions/default/in/SystemButton";   // UEVR's name for the left controller's menu button
constexpr unsigned long long MENU_GRACE_MS = 400;
constexpr int MENU_BUTTON_LOG_MAX = 40;        // "the menu button was down N ms" lines, per run
constexpr int BUTTONS_PULSE_POLLS = 3;         // a pressed button the game must see for this many polls (flashlight, quick turn)
constexpr int BUTTONS_LOG_MAX = 80;            // log lines about translated presses, per run
constexpr int BUTTONS_MODE_LOG_MAX = 600;     // the MENU / PLAY and "Quest X is back" lines, counted apart from the presses (2026-12-04)
constexpr int BUTTONS_LOG_EVERY_POLLS = 60;    // a held dodge is logged this often
// the widgets that take the controls (the menu check); class paths read live 2026-10-29 [verified-live]
constexpr const wchar_t* MENU_WIDGET_CLASS = L"WidgetBlueprintGeneratedClass /Game/Game/UI/GameplayMenu/GameplayMenu_Widget.GameplayMenu_Widget_C";       // inventory, map, memos, examine: lives on, HAS THE FOCUS while open
constexpr const wchar_t* SAVE_MENU_WIDGET_CLASS = L"WidgetBlueprintGeneratedClass /Game/Game/UI/GameplaySaveMenu/GameplaySaveMenu_Widget.GameplaySaveMenu_Widget_C";   // the save points' menu: same kind
// 2026-12-04, b056: the pause menu by its NATIVE parent class (its blueprint class InGameMenuWidget_BP_C is unloaded and
// loaded again between pauses; a lookup by name that fails costs 85 ms: ue.cpp find_class). The engine's object list
// gives a parent class's list the instances of its children too [verified-live 2026-12-04: asked for SHFlashlight,
// got the Flashlight_BP_C].
constexpr const wchar_t* PAUSE_WIDGET_CLASS = L"Class /Script/SHProto.SHInGameMenuWidget";               // the pause menu (RESUME / LOAD / SETTINGS ...): EXISTS only while open
constexpr const wchar_t* MAP_SECTION_CLASS = L"WidgetBlueprintGeneratedClass /Game/Game/UI/GameplayMenu/Sections/MenuSectionMap_Widget.MenuSectionMap_Widget_C";   // the map (d-pad up): IsVisible() only while open; its parent menu reports no focus then

// ---- the Quest 3 face buttons as the pad sees them (2026-10-31, Tefa in the headset: "quest 3 X Y B A xbox in same order
// B Y X A"; the log agrees: Quest X ejected the magazine through the pad's B) [verified-live 2026-10-31, headset]. Tefa's
// plan names QUEST letters, so the mod reads these two names, never the pad letters directly.
constexpr const char* VR_GRIP_ACTION = "/actions/default/in/Grip";   // UEVR's own grip action (input::grip)
constexpr unsigned short QUEST_X = 0x2000;   // XINPUT_GAMEPAD_B: Quest X (left, lower) = back in the menus
constexpr unsigned short QUEST_B = 0x4000;   // XINPUT_GAMEPAD_X: Quest B (right, upper) = the pistol's magazine out

// ---- the weapons on the body (holsters.cpp, 2026-10-29) ----
constexpr bool HOLSTERS_ON = true;
constexpr const wchar_t* HEAL_ROW = L"";   // a spot with this row holds the healing item, not a weapon
struct HolsterSpot { const wchar_t* name; double right_cm, up_cm, forward_cm; const wchar_t* row; };   // from the headset; the weapon row
constexpr HolsterSpot HOLSTER_SPOTS[] = {
    {L"right hip", 20.0, -35.0, 10.0, L"Pistol"},
    {L"right shoulder", 15.0, -10.0, -10.0, L"Shotgun"},
    {L"left shoulder", -15.0, -10.0, -10.0, L"Rifle"},
    // 2026-12-04 (Tefa: "place the melee weapon in the back right spot, to be taken out with RG tap, and move the med drink
    // and syrenge to left hip"): the two swapped places. The left hip is still the LEFT hand's ammo pouch (reload.cpp):
    // which hand reaches decides what comes out
    {L"left hip", -20.0, -35.0, 10.0, HEAL_ROW},
    // the healing item (2026-10-31, Tefa: "move the health drink and syringe to the lower back and little to the right like
    // re8 right now and sub weapon in re2"): RE2's BACK spot (0.12 right, as low as the hip, 0.30 behind); no weapon row
    // 2026-11-16 (Tefa, b028: the map "comes out of the medicine one"): 12 -> 22 cm right, and the map 22 cm left, so the two
    // back spots no longer overlap (each takes the hand within 18 cm; 24 cm apart they shared the middle, and a spot 30 cm
    // behind moves sideways about 15 cm when the head turns 30 degrees, since the spots follow the head's turn)
    {L"right back", 22.0, -35.0, -30.0, L"Melee"},
};
constexpr int HOLSTER_SPOT_COUNT = 5;
// 2026-12-22 (SH2-107 part 3; Tefa the same day: "so extra gunsm long press RG in respective areas. short press for
// tommy gun, long for rifle. short pistol long revolver, short shotgun long lever action sawn off."): a gun spot holds
// TWO guns. The right grip let go before HOLSTER_LONG_PRESS_S = the short press's gun; kept held that long = the long
// press's gun, with a longer buzz the moment it trips. A spot whose second gun is not owned yet draws at the press as
// before (nothing to tell apart), and a press with that spot's own gun in hand still puts it back at once.
//   right hip: short = the pistol, long = the revolver;  right shoulder: short = the shotgun, long = the sawn-off;
//   left shoulder: short = the tommy gun, long = the rifle (until the tommy gun exists both are the rifle).
// The chest spot of b170 / b171 (REVOLVER_SPOT 0 / -15 / 18) is gone.
constexpr float HOLSTER_LONG_PRESS_S = 0.4f;
// 2026-12-23 (F-554): a draw the game refuses (still busy with a chambering, or its reload state being ended) is asked again
// every HOLSTER_RETRY_STEP_S for HOLSTER_RETRY_S; a new press of the grip ends the asking
constexpr float HOLSTER_RETRY_S = 1.5f, HOLSTER_RETRY_STEP_S = 0.1f;
// the game's reload state (GetCombatInputMode 14) on with nothing playing for STUCK_RELOAD_S = stuck: stuckreload.cpp ends it.
// The game's own tail after a move was 0.13 to 0.33 s [measured 2026-12-23, n=9]
constexpr bool STUCK_RELOAD_ON = true;
constexpr int COMBAT_MODE_RANGED_RELOAD = 14, STUCK_RELOAD_TRIES = 3, STUCK_RELOAD_LOG_MAX = 12;
constexpr float STUCK_RELOAD_S = 0.6f, STUCK_RELOAD_CHECK_S = 0.1f;
constexpr float GUN_PIECES_CHECK_S = 1.0f;   // F-555: the pieces of our own guns looked at this often (newgun.cpp pieces_tick)
constexpr float HOLSTER_LONG_BUZZ_S = 0.18f;   // the buzz when the long press trips (the short draw's is BUZZ_S)
// the plugin's own gun on each spot's LONG press, by the spot's place in HOLSTER_SPOTS ("" = none yet).
// To come: "sawn-off" at the right shoulder; the left shoulder is the other way round (the NEW gun, the tommy gun,
// takes the short press and the game's rifle moves to the long one): that needs a short-press entry here too.
// b176: a spot's SHORT press may be the plugin's own gun too ("" = the game's row): the left shoulder's short press is
// the tommy gun and the game's rifle moves to the long press there (Tefa 2026-12-22: "short press for tommy gun, long
// for rifle"). While the tommy gun is not owned the spot draws the rifle at the press, as before.
constexpr const char* HOLSTER_SHORT_GUN[] = {"", "", "tommy", "", ""};
constexpr float TOMMY_INTERVAL_S = 0.09f;   // the tommy gun's pace with the trigger held (about 670 rounds a minute)
constexpr const char* HOLSTER_LONG_GUN[] = {"revolver", "sawnoff", "", "", ""};   // 2026-12-23 (b175): the sawn-off at the right shoulder (names as in newgun.cpp's table)
constexpr const wchar_t* MELEE_ROW = L"Melee";   // a spot with this row draws the game's last-used melee weapon (IronPipe, WoodenPlank, Chainsaw...)
constexpr double HOLSTER_ENTER_CM = 18.0, HOLSTER_LEAVE_CM = 26.0;   // the hand counts as in the spot / out of it
constexpr const wchar_t* WEAPON_MANAGER_CLASS = L"Class /Script/SHProto.SHWeaponManageCmbSubcomp";
constexpr const wchar_t* UNEQUIP_FN = L"RequestUnequipWeapon";      // read live 2026-10-29; see holsters.cpp for the fallback
constexpr unsigned HOLSTER_TEST_KEY = 0x75;   // VK_F6: a pretend right grip, for the simulator (no grip there)
constexpr unsigned HOLSTER_LEFT_TEST_KEY = 0x74;   // VK_F5: a pretend LEFT grip
// the left grip's items (2026-10-29, Tefa's table; 2026-10-31 Tefa: "ammo pouch needs to be on the left hip, can the map
// go to right shoulder with LG activating it?"): the map at the right shoulder; the left hip is the ammo's only (the
// pistol magazine, the shotgun and rifle rounds one by one); the left shoulder's flashlight stays on LT for now.
// The healing item is the RIGHT hand's since 2026-10-31 (the lower back spot above; the game itself heals with the right
// hand): a right grip press there takes the drink out, keep holding and it is the syringe, RT uses what is in the hand
// (the game's one healing action, Y), letting go of the grip puts it back unused.
// 2026-11-15: the map moves to the LEFT BACK spot, the shared layout of every Visceral mod (Tefa 2026-11-13: "map at the
// back holster - same for SH2 by the way"; 2026-11-14: "Map = LEFT back holster"). The mirror of the lower back's
// healing spot, as RE2 b208's BACK_LEFT mirrors its BACK_RIGHT. Its own spot, apart from the right hand's table above, so
// a right grip there never draws anything. (2026-10-31 to 11-15 it was at the right hip.)
constexpr HolsterSpot MAP_SPOT = {L"left back", -22.0, -35.0, -30.0, L""};   // 2026-11-16: -12 -> -22 (see the lower back)
// ---- the flashlight taken in the hand (2026-12-04, b055; the settled layout of 2026-10-25: "left shoulder | left grip:
// flashlight: take it in the hand / put it back on the shoulder ... With it in the hand, no two-handed weapons", "left
// trigger, flashlight in the hand: on / off", "left trigger, left hand at the left-shoulder spot: on / off while it
// sits on the shoulder") ----
// The spot is the rifle's (the RIGHT hand's) left shoulder: the hand that reaches decides. Put away, the light stays
// where it has been since the start: at the head (Tefa, b052: "fine").
constexpr HolsterSpot TORCH_SPOT = {L"left shoulder", -15.0, -10.0, -10.0, L""};
// The light itself on the left controller, by the injector's own attachment (torch.cpp). The pack's "OffHand" numbers
// (main.lua attachLightToController): its own call did not move the light when the setting was changed from our side
// (seen live 2026-12-04: the model went to the hand, the beam stayed), so the plugin places the light itself.
constexpr float TORCH_HAND_LOC[3] = {-2.4f, -6.8f, -0.8f};
constexpr float TORCH_HAND_ROT[3] = {0.38f, 0.28f, 0.0f};   // radians (pitch, yaw, roll into a quaternion); b058: yaw 0.28 tuned live by Tefa 2026-12-04 (the pack's -0.59 put the beam ~50 degrees left)
// b058 (Tefa 2026-12-04, live): the flashlight's body in the hand turned this many degrees (yaw) from where the pack puts it, and the
// game's lens pattern (the dark spot in the middle of the beam: its light profile and light function) taken off the main light
constexpr double TORCH_MESH_YAW_EXTRA = -20.0;
constexpr bool TORCH_NO_LENS_PATTERN = true;
constexpr float TORCH_TOGGLE_COOLDOWN_S = 0.6f;   // a second left grip press this soon after a take / put back is ignored
// true = the list's rule: LT switches the flashlight only with it in the hand or with the left hand at the spot;
// false = LT alone switches it anywhere (b028 to b054)
constexpr bool TORCH_LT_ONLY_IN_HAND_OR_AT_SPOT = true;
constexpr unsigned TORCH_TEST_KEY = 0x73;         // VK_F4: "the left hand is at the flashlight's spot", for the simulator (its hands sit by the head)
constexpr float MAP_TOGGLE_COOLDOWN_S = 1.0f;   // after taking the map out or putting it away, LG at the hip is ignored this long (14:32: put away, out again 0.4 s later)
constexpr float MAP_CLOSE_RETRY_S = 1.0f;   // putting it away: the game's back again this often while the map still shows
constexpr int MAP_CLOSE_TRIES = 5;          // and this many times at most
constexpr float MAP_GONE_S = 0.5f;          // the map not showing this long after it showed: closed another way (Quest X)
constexpr float MAP_NEVER_CAME_S = 3.0f;    // taken out but never showed in this long: give up
constexpr bool HEAL_PRESS_CYCLES = false;   // 2026-11-16: false = tap drink, held = syringe, tap again = back; true = press cycles drink, syringe, back
// 2026-12-04 (Tefa: "tap RG to take it out, Hold RG and drag the hand out of the activation zone to get the syrenge,
// after it's in right hand can let go of RG and it will stay equipped. RT to use both drink and syringe"): true = the
// grip that took the drink out, still held when the hand LEAVES the spot, turns it into the syringe; false = the
// 2026-11-16 rule (held HEAL_SYRINGE_HOLD_S at the spot)
constexpr bool HEAL_SYRINGE_BY_DRAG = true;
constexpr float HEAL_SYRINGE_HOLD_S = 0.5f;    // (Tefa 2026-10-31: "2 seconds feels like forever") the right grip held this long at the lower back: the drink becomes the syringe
// 2026-10-31 evening (Tefa 10-31: "medicine also didn't work"; the log: the buzz, nothing in the hand): the item's own model in
// the right hand, found among the game's loaded static meshes by these names (the pack's attachment keys
// ItemBase_BP_C_HealthDrink_01_B / ItemBase_BP_C_Syringe_03_A). Not found = a log line listing what is loaded.
constexpr const wchar_t* HEAL_DRINK_MESH_NAME = L"HealthDrink_01_B";
constexpr const wchar_t* HEAL_SYRINGE_MESH_NAMES[] = {L"Syringe_03_A", L"Syringe_02_A"};
constexpr double HEAL_MESH_LOC[3] = {4.0, 0.0, -2.0};   // on the right controller; guesses, to tune in the headset
constexpr double HEAL_MESH_ROT[3] = {0.0, 0.0, 0.0};
constexpr float HEAL_MESH_SEARCH_RETRY_S = 10.0f;      // a name not loaded is looked for again after this long
// 2026-12-05 (row SH2-040, Tefa 2026-12-04, worn: the drink on RG RELEASED inside the left hip spot, the syringe only once
// the hand LEAVES the spot with RG held; RT "goes away, the med count shows, the number stays the same"):
constexpr bool HEAL_TAKE_ON_RELEASE = true;     // false = the 2026-12-04 rule (the drink at the press)
// RT presses the game's healing action (Y) as a TAP for one item and HELD past the game's ActionHealingRequiredHoldTime
// for the other (holsters.cpp, health_component); a 3-poll press only showed the healing rows
constexpr int HEAL_TAP_MS = 150;                // the tap: long enough for several game frames, far below any hold time
constexpr float HEAL_HOLD_DEFAULT_S = 1.0f;     // the hold time when the health component does not carry it [guess]
constexpr float HEAL_HOLD_MARGIN_S = 0.3f;      // held this much longer than the game's hold time
constexpr float HEAL_CHECK_AFTER_S = 4.0f;      // health read again this long after the press ended (the use animation)
// 2026-12-05 (meleesound.cpp, row SH2-040): the melee swing's whoosh refused at the game's sound notify; hits stay
constexpr bool MELEE_SOUND_ON = true;           // the hook and the recorder
constexpr bool MELEE_WHOOSH_MUTED = true;       // false = only record what plays during melee
constexpr const char* MELEE_WHOOSH_WORDS[] = {"swing", "whoosh", "woosh", "swoosh", "swish"};   // in the event's name, any case [guess until the first run names it]
constexpr float MELEE_WHOOSH_AFTER_S = 1.5f;    // a swing's sound may start just after the combat mode changes back
constexpr float MELEE_SOUND_CHECK_S = 0.1f;
constexpr float MELEE_SOUND_REPORT_S = 30.0f;
constexpr int MELEE_SOUND_LOG_MAX = 120;
constexpr int COMBAT_MODE_MELEE_ATTACK = 10;    // ESHCombatInputModeEnum (see COMBAT_MODE_STRUGGLE below)
constexpr int COMBAT_MODE_MELEE_COMBO_READY = 11;
constexpr int HOLSTER_PRESS_POLLS = 3;        // how many pad polls a press the game must see lasts
constexpr int HOLSTER_LOG_MAX = 80;
constexpr bool HOLSTER_LOG_EMPTY_GRIPS = true;
constexpr float HOLSTER_STATUS_S = 5.0f;
// the right grip held away from every spot with a gun out = "show the ammo" (2026-10-31, Tefa: "show ammo counter and
// optionally the crosshair while RG is held, without it triggering the AIM stance"); the on-screen part is still to come
constexpr bool SHOW_CROSSHAIR_ON_GRIP = false;   // the optional crosshair while the grip is held (not built yet)

// ---- the ammo counter on the right side of the gun (ammocounter.cpp, 2026-12-04, b056) ----
constexpr bool AMMO_COUNTER_ON = true;
constexpr const wchar_t* AMMO_WIDGET_CLASS = L"WidgetBlueprintGeneratedClass /Game/Game/UI/GameplayHUD/RangedWeaponDetails/RangedWeaponDetails_Widget.RangedWeaponDetails_Widget_C";
constexpr int AMMO_WIDGET_VISIBLE = 4;                               // ESlateVisibility::SelfHitTestInvisible, as the game has it
constexpr float AMMO_COUNTER_LOC[3] = {-1.0f, 10.0f, 6.0f};          // on the right controller: forward, right, up (cm): Tefa 2026-12-04, "pulled back about 5cm, up 3cm and to the right 4 cm" (from 4 6 3); sh2vr_ammocounter.txt overrides
// The game's own flat read-out in its HUD (its menu option AmmoWidgetVisibility: Off, On, Dynamic) knows only the game's guns: with one of
// ours in hand it shows the pistol's or the shotgun's numbers (F-598, seen 2026-12-25, b188). Taken away meanwhile, back after
constexpr bool FLAT_COUNTER_HIDDEN_WITH_OURS = true;
constexpr float FLAT_COUNTER_LOOK_S = 1.0f;           // how often the HUD's read-out is looked for while it is not known
constexpr float AMMO_COUNTER_ROT[3] = {0.0f, 180.0f, 0.0f};          // pitch, yaw, roll (degrees): turned back towards the player
constexpr float AMMO_COUNTER_SCALE = 0.05f;
// The read-out is drawn unlit; at 1 it is a dark grey against a wall the flashlight lights (seen live), at 8 a light grey
constexpr float AMMO_COUNTER_BRIGHTNESS = 8.0f;
constexpr float AMMO_WIDGET_NEVER_HIDES_S = 1.0e9f;   // the game's read-out hides itself after its NotificationTime (2 s): ours never

// ---- two hands on one thing (twohand.cpp, 2026-10-31, from praydog's original SH2 profile) ----
constexpr bool TWO_HAND_ON = true;
constexpr double TWO_HAND_BARREL_AXIS[3] = {0.0, 1.0, 0.0};   // the long guns' barrel in the gun mesh's own frame (praydog: forward turned 90 deg about up); checked live by the press log
constexpr double TWO_HAND_MIN_CM = 12.0, TWO_HAND_MAX_CM = 90.0;   // the left hand this far from the right to take the gun's front
constexpr double TWO_HAND_CONE_DEG = 50.0;    // and within this angle of the barrel (40 let the simulator's rifle in at exactly 40, 2026-10-31)
constexpr bool TWO_HAND_AIM_AT_DRAWN_HAND = true;   // aim at the drawn left hand, not the controller point
constexpr bool TWO_HAND_TURN_RIGHT = true;   // the drawn right hand turns with the two-handed long gun
constexpr bool TWO_HAND_LOCK_LEFT = true;    // the drawn left hand stays on the gun's line at its starting distance (until the pump is built)
// 2026-10-31 evening (Tefa: "is there a way to lock the left hand onto a pump handle and rifle front, right now i can
// move my wrist freely"): the drawn left hand also takes its TURN from the gun, the turn it had against the gun at the
// grab, kept from then on (the wrist no longer follows the controller). On the shotgun it slides back along the gun
// with the controller, up to TWO_HAND_PUMP_SLIDE_CM, so the hand rides the pump; on the rifle it stays put.
constexpr bool TWO_HAND_LOCK_TURN = true;
constexpr bool PUMP_NEEDS_LT = true;   // 2026-11-16 (Tefa): the hand slides with the pump, and the pump counts a pull, only while LT is held
constexpr double TWO_HAND_PUMP_SLIDE_CM = 10.0;   // the pack's pump counts 8 cm of pull (shotgun_pump.lua PUMP_TRAVEL)
// 2026-11-06 (Fable; Tefa's 11-06 wear: the left hand "stuck on to" the long gun, sliding and clipping): the arm mesh's bones are
// solved at the pre-tick and only refreshed by the game at the component's own tick, while the gun is turned at view time
// toward the FRESH controller; so the drawn hand always sat one frame behind the drawn gun. Now the gun is DRAWN aimed at
// the drawn left hand (the bone as the game refreshed it this frame), and only the hand's NEXT target comes from the gun
// aimed at the controller. The gun then lags the real hand by one frame like the hands already do, and the hand sits on it.
constexpr bool TWO_HAND_DRAW_AT_DRAWN_HAND = true;
// 2026-11-19: each view starts from the gun's own place in the right hand (read at the grab), not from the last view's
// result, so no turn can build up (the gun that "curls up by itself"); false = the old way, for an A/B
constexpr bool TWO_HAND_FROM_ITS_PLACE = true;
constexpr bool RH_DRAW_WHERE_SOLVED = true;          // the locked rifle the same: drawn where the hands were solved for (one frame back)
constexpr double MAP_TWO_HAND_TILT_DEG = 45.0; // praydog's tilt of the two-handed map
// 2026-11-05 (frontgrip.cpp; Tefa: "use the games own grip independant of the wrist"): the left hand bone and fingers
// in the game's own aim-pose grip on the long gun's front, read once per gun with the capture key, saved in
// data/sh2vr_front_grips.json. A gun with no saved grip keeps the old lock above.
constexpr bool FRONT_GRIP_ON = true;
constexpr unsigned FRONT_GRIP_CAPTURE_KEY = 0x71;   // VK_F2: capture the game's grip on the long gun in hand (the game aiming)
constexpr const wchar_t* FRONT_GRIP_HAND_BONE = L"hand_l_bn";
constexpr int FRONT_GRIP_FINGER_DEPTH = 6;   // how far up a bone may be below the hand to count as a finger
constexpr const wchar_t* FRONT_GRIP_SOCKET = L"Holder_L";   // the gun's own left-hand spot (the game's IK puts the hand bone there)
// the pack's finger poses, until the game's are captured. 2026-11-15 (/pd): the pack's "grip_left_weapon_shotgun" names two
// shapes its hands_parameters.json never defines (left_grip_weapon_shotgun, left_trigger_weapon_shotgun), so it posed
// nothing and the left hand kept its open pose on the pump: the 11-06 screenshots' palm up, fingers spread
// [inferred-static 2026-11-15, the file read]. The rifle's fore-end grip is complete and is the same kind of hold.
constexpr const char* FRONT_GRIP_POSE_SHOTGUN = "grip_left_weapon_rifle_offhand";
constexpr const char* FRONT_GRIP_POSE_RIFLE = "grip_left_weapon_rifle_offhand";
constexpr double FRONT_GRIP_CAPTURE_MATCH_CM = 1.0;          // the body's hand this close to Holder_L = the game's grip, fingers worth keeping
constexpr float TWO_HAND_REPORT_S = 3.0f;
constexpr int TWO_HAND_LOG_MAX = 80;

// ---- every blur and screen effect off in VR (screenfx.cpp, 2026-11-05; the standing VR rule) ----
// The engine's console settings, put back every few seconds when the game resets them (its graphics menu). A name this
// build does not have is logged once and left alone. Not covered here: the game's own screen overlays (blood on the
// screen, the low-health tint), which are post-process materials, not settings.
struct ScreenFx { const wchar_t* name; float value; const char* what; };
constexpr bool SCREEN_FX_OFF = true;
// 2026-11-12 (cutscreen.cpp): cutscenes on a flat screen in front of the player, checked this often
constexpr bool CUTSCENE_FLAT_SCREEN = true;
constexpr float CUTSCENE_CHECK_S = 0.1f;
constexpr double CUTSCENE_NEAR_CM = 80.0;           // b079: ... AND it is within this of James, sideways. Tefa worn on b077: "still see james for a few frames then it glichily gives the camera back to me"; the log: at rest 155 cm from him when the flat screen went off (first person is about 40)
constexpr double CUTSCENE_JUMP_CM = 40.0;           // ... or it has come this much nearer to him than it was at the cutscene's end
constexpr double CUTSCENE_SETTLE_CM = 2.0;          // b075: the game's camera moved less than this against James between two looks = at rest
constexpr int CUTSCENE_PLAYER_VIEW_LOOKS = 3;        // b115 (SH2-078): the game still says cutscene but James has held the view this many looks running (CUTSCENE_CHECK_S each): the cutscene is over for the flat screen
constexpr float CUTSCENE_TRACE_AFTER_S = 10.0f;      // b115 (SH2-078): the cuttrace lines run from a cutscene's start until this long after the game's flag drops
constexpr float CUTSCENE_SETTLE_MAX_S = 2.0f;
// b117 (SH2-078, Tefa 2026-12-19: "yes, add the fade to black around the switch"): the switch between the flat screen and VR
// (both ways) happens in black: the game's own camera fade to black, the switch, a hold while the injector rebuilds its
// view, then back. sh2vr_nofade.txt in the profile = no fade (to compare).
constexpr bool CUTSCENE_FADE = true;
constexpr float CUTSCENE_FADE_OUT_S = 0.25f;
constexpr float CUTSCENE_FADE_HOLD_S = 0.6f;         // black this long after our switch thread has finished (b119: 0.3 -> 0.6, Tefa: "it is ok to extend the fade")
// b119 (Tefa on b118, the monitor: "the camera got handed back about a second or less before the fade"): the game's flag drops
// exactly at the cutscene sequence's last frame (the opening: 6561 frames at 30 = 218.7 s, the flag 218.7 s), but the
// camera comes back during its last second. So the black comes this long before the sequence's end, and holds until
// the game lets go (at most CUTSCENE_EARLY_MAX_S, then it fades back in anyway).
constexpr double CUTSCENE_FADE_LEAD_S = 1.5;
constexpr float CUTSCENE_EARLY_MAX_S = 5.0f;
// b134 [ID SH2-092] (Tefa 2026-12-20, worn b131: "this way we can always have the cutscene end be black and fade the game
// world in over like 3 seconds, longer if needed"): at a cutscene's END the world fades in over this long; the flat
// screen fades out over CUTSCENE_END_FADE_OUT_S when the sequence has CUTSCENE_FADE_LEAD_S left (was 0.25 s, a cut).
// b136 (Tefa worn b135: "for cutscene end ... just a quick 0.1 second fade out for the last frame ... and then after the
// 0.1s fade out of cutscene fade the game world in in 1 second"): 3.0 -> 1.0 in, 1.2 -> 0.1 out.
constexpr float CUTSCENE_END_FADE_IN_S = 1.0f;
constexpr float CUTSCENE_END_FADE_OUT_S = 0.1f;
// b134 [ID SH2-092] (Tefa: "for skip a cutscene ... can we make this skip button dim the 2d screen as it gets full and go
// completely to 0 at 95%?"): the skip button's ring (BaseSkipWidget_BP_C, a UCWProgressWidget: its float Percent 0..1,
// read live 2026-12-20 through the connector) darkens the picture as it fills: black at CUTSCENE_SKIP_DIM_FULL. Let go
// early and the picture comes back. The game's camera fade, so it is in the flat picture. sh2vr_noskipdim.txt = off.
constexpr bool CUTSCENE_SKIP_DIM = true;
constexpr float CUTSCENE_SKIP_DIM_FROM = 0.01f;
// b135: the ring's Percent never moved on b134 (no "skip held" line in Tefa's skip). So the hold is also timed here: the
// skip button held (Quest X or the right stick's click while it is the game's B) for this share of the game's own
// SkipHoldTime (read from the CutsceneSkipWidget; CUTSCENE_SKIP_HOLD_DEFAULT_S when none is found).
constexpr float CUTSCENE_SKIP_HOLD_DEFAULT_S = 2.0f;
// b136 (Tefa worn b135: "has to darken quicker, so at 50 % the picture is also 50% dark"; the log: two skips each came
// 0.45-0.5 s AFTER the button was let go with the picture fully dark, so the picture came back for that half second):
// black after this long held (the game's hold is not used any more), and once black it stays black until the skip's
// stop comes, at most CUTSCENE_SKIP_BLACK_WAIT_S after the button is let go.
constexpr float CUTSCENE_SKIP_DARK_S = 1.5f;
constexpr float CUTSCENE_SKIP_BLACK_WAIT_S = 1.5f;
constexpr float CUTSCENE_SKIP_DIM_FULL = 0.95f;
constexpr const wchar_t* CUTSCENE_SKIP_WIDGET_CLASS = L"WidgetBlueprintGeneratedClass /Game/Game/UI/Menu/MenuSkip/BaseSkipWidget_BP.BaseSkipWidget_BP_C";
// b136 (Tefa worn b135: "the cutscene started with a flicker, can you make the cutscene fade in over one second from black?"): 0.4 -> 1.0
constexpr float CUTSCENE_FADE_IN_S = 1.0f;       // the longest the flat screen waits for it after a cutscene (0 = no wait, as before)
// b119 (the build library's b119; SH2-078, Tefa on b118: "we have to figure out how to change camera from frame 1 on start
// and end when exactly when it ends"): the game's cutscene player says it itself. Its own handlers of the sequence's
// events (ACutscenePlayer::OnLevelSequenceCameraCut / Play / Pause / Stop / Finished, bound with AddDynamic, so called
// through the engine's ProcessEvent: hookable) are hooked. The first camera cut to a camera that is not James's puts the
// picture black at once, in that same frame (SetManualCameraFade), and the flat screen switches at the next tick with no
// fade-out before it. Stop / Finished (the last frame, or a skip) and the skip widget's end of its own fade-out put it
// black at once too, while the flat screen is on. CUTSCENE_EVENTS false = b118's behaviour.
constexpr bool CUTSCENE_EVENTS = true;
constexpr float CUTSCENE_START_BLACK_MAX_S = 1.5f;   // a camera cut's black gives up (fades back in) if the flat screen has not come on by then
constexpr float CUTSCENE_HEAD_WAIT_MAX_S = 3.0f;     // the fade back in at a cutscene's start waits for James's head (shadows.cpp) at most this long
constexpr float CUTSCENE_FROZEN_GRACE_S = 2.0f;     // b120: after the frozen first frame plays on, it counts as a cutscene this long while the game's own flag is still off
// b119, THE FROZEN FIRST FRAME (Tefa 2026-12-19, during the /pd: "maybe there is a way to just hold the 1st and the last
// frame of a cutscene, like freeze it. it is ok to have like a up to 5 second gap of fade to black going in and coming
// out of a cutscene if it makes it nice and smoothe experience"): the cutscene's sequence is paused at its first camera
// cut, in black, and plays on only when the fade back in begins, so it is seen from its first frame. ON by default (his
// ask); sh2vr_nocutpause.txt in the profile = off. Risks, none tried: the game's own handler of the pause runs too, and
// sound the sequence started on its own may run on (lips out of step) [hypothesis]; the log's "cutevent" lines say.
// The last frame needs no freeze: the black comes on it (Finished), and the game is past the cutscene after it.
constexpr const wchar_t* CUTSCENE_NOPAUSE_FILE = L"sh2vr_nocutpause.txt";
// b122 (SH2-081, Tefa 2026-12-19: "can the last frame of gameplay be frozen when going in to a cutscene, instead of the
// first frame of the cutscene"; "it has to be one i can look around in, otherwise a frozen still would cause motion
// sickness"; a switch beside b120's first-frame freeze: "7 ok"). The file in the profile = at a cutscene's first camera
// cut the view stays where it was on the last gameplay frame (James's camera part cut loose and pinned there, the view
// handed back to James for that frame), the world paused, the head still free; a fade to black over the frozen world,
// then b120's way on (the switch in black, the cutscene's first frame, the fade in). "2" in the file = the world keeps
// moving (no pause), the view still pinned.
constexpr const wchar_t* CUTSCENE_LASTFRAME_FILE = L"sh2vr_cutlastframe.txt";
// b135 [ID SH2-092] (Tefa worn b134: "when the picture freezes it freezes everything and everyone in it, so we have to
// make just the last frozen frame fade to black in the first 0.1 seconds, not a flash but a very quick fade ... keep
// the sound going"): no clear hold, a 0.1 s fade. The sound: sh2vr_cutlastframe.txt "2" (the world runs on) and
// sh2vr_nocutpause.txt (the cutscene plays on behind the fade), both in the profile since 2026-12-20 23:2x.
constexpr float CUTSCENE_FREEZE_HOLD_S = 0.0f;   // frozen and clear this long before the fade begins
constexpr float CUTSCENE_FREEZE_FADE_S = 0.1f;   // the fade to black over the frozen world
constexpr float CUTSCENE_FREEZE_MAX_S = 3.0f;    // a freeze still on after this is ended whatever happened (a guard)
constexpr float CUTSCENE_FREEZE_UNPAUSE_RETRY_S = 5.0f;   // b123: an unpause the game refused is tried again every frame this long
// With the sequence frozen (start) or the cutscene over (end), the black is held this long after our switch: the
// injector rebuilds its pictures and, on the frame-warp method, runs 90 frames in its fallback mode after every flat
// screen change (UEVR AFW source, VR.cpp:2777-2780) [inferred-static 2026-12-19]: that settling happens in the dark.
// Without the freeze (the off file) the start keeps CUTSCENE_FADE_HOLD_S, which costs less of the cutscene.
constexpr float CUTSCENE_SETTLE_HOLD_S = 1.5f;
// Tefa 2026-11-12: "flat screen should stay put on a floating big screen" (the injector's UI_Size / UI_Distance; play has 2 / 2)
// Tefa 2026-11-12 23:2x, first wear: "screen has to be further from me by quite a bit, at least a meter further": 3.0 -> 4.5; 2026-11-13 01:5x, second wear: "one more meter" -> 5.5
constexpr float CUTSCENE_SCREEN_SIZE = 3.5f;
constexpr float CUTSCENE_SCREEN_DISTANCE = 5.5f;
// b128 (SH2-078): when the flat screen goes off, the injector's panel shows its last flat picture (the cutscene's last
// shot) for a frame or two before it is redrawn [measured 2026-12-20b run3, n=1 picture]: the panel is shrunk to a dot
// before the switch and given its size back after this long.
constexpr float CUTSCENE_END_PANEL_DOT = 0.05f;
constexpr int CUTSCENE_END_PANEL_HOLD_MS = 150;
// shadows.cpp: the head and the game's own shadow come back this long after a cutscene began (a change on its first frames crashed the game)
// b119 (SH2-078, "why it crashed"): the crash was found the next night (modding-notes/2026-11-12c, section 2026-11-13):
// at a cutscene's start the game builds an animated copy of the material in James's EYEBALL slot; with our invisible
// material there it animated that (black eyes) and crashed (2 in 3 runs; 4 of 4 clean with the eyeballs left alone).
// b012 cured it: the eyeball slot is never touched, the eyes are hidden by bone. This 1 s wait was put in the night
// before, against a cause then not known, and is a leftover guard. Kept: whether the game builds such copies for the
// other head slots too is not known, and from b119 it is not seen (the start is black and frozen for
// CUTSCENE_SETTLE_HOLD_S = 1.5 s, and the fade back in waits for the head).
constexpr float CUTSCENE_BODY_DELAY_S = 1.0f;
// 2026-11-12 (realcam.cpp): while flat, the cutscene camera's own view angle and one picture for both eyes
constexpr bool CUTSCENE_REAL_CAMERA = true;
// 2026-12-05 (firstperson.cpp, row SH2-008): the game never takes the camera in play. The camera-animation actor's
// hold on the view is handed back to James; only a real cutscene's camera puts the picture on the flat screen; the
// game's "look at this" turns are refused in play. sh2vr_gamecam.txt in the profile switches it off for an A/B.
constexpr bool FIRST_PERSON_IN_PLAY = true;
constexpr float FIRST_PERSON_CHECK_S = 0.05f;      // how often the view's holder is read (a vault starts fast)
constexpr int FIRST_PERSON_MAX_RETAKES = 6;        // hand-backs in one go before we leave it to the game and say so
constexpr float FIRST_PERSON_GO_END_S = 1.0f;      // this long without the camera animation holding the view = its go is over
constexpr int FIRST_PERSON_LOG_MAX = 300;
constexpr bool FIRST_PERSON_REFUSE_LOOK_TURNS = true;   // the hooks are set (each turn is logged)
constexpr bool FIRST_PERSON_SKIP_LOOK_TURNS = false;    // false since b068: skipping LookOperationLoc from the hook FROZE the game within 0.3 s, the first time one came (2026-12-09 23:08, after the street cutscene of the town start) [verified-live, n=1]. The turn is let through and only logged until a way that does not skip the call is found
constexpr int FIRST_PERSON_TURN_LOG_MAX = 40;
constexpr bool FIRST_PERSON_CANCEL_LOOK_TURNS = true;  // b070: the turn is let through (its caller gets the handle it expects), then cancelled at our next tick with the view part's own ResetLookOperation; the control turn 0.4 s later is logged as the proof
constexpr float FIRST_PERSON_TURN_PROOF_S = 1.5f;      // the turn that still took Tefa's view on b070 had not moved at 0.4 s
constexpr size_t LOOK_OPERATION_EVENTS_OFFSET = 8;     // SHViewLookOperation.OperationEvents [verified-live 2026-12-09: the type's own field list]
constexpr size_t OPERATION_EVENTS_ONFINISHED_OFFSET = 40;   // SHOperationEvents.OnFinished, a list of {object number, serial, function name} [the offset verified-live; the entry's layout is the engine's FScriptDelegate, inferred]
constexpr int TRAVERSAL_VIEW_MODE = 2;                 // b071, Tefa 2026-12-09 after seeing the glide (the view sat 2 m behind James through a squeeze): "let's try the head option for vaulting". 0 the game's own view, 1 glide, 2 the view between James's eyes for the move (sh2vr_traversal.txt)
constexpr bool TRAVERSAL_VIEW_HIDE_ARMS = false;   // b079, Tefa worn 2026-12-10: the body removed "and just arms left for the duration of any vault". Was true (b071-b078):       // Tefa, the same evening: "the VR ones dissapear too late": hidden from the move's first look (20 ms), not at the Lua's 200 ms check
constexpr const wchar_t* TRAVERSAL_VIEW_EYE_L = L"eye_l";   // James's own eye bones [verified-live 2026-12-09: in the body's bone list]
constexpr const wchar_t* TRAVERSAL_VIEW_EYE_R = L"eye_r";
constexpr const wchar_t* TRAVERSAL_VIEW_ARM_END = L"SpringEndpoint";   // the engine's name for a camera arm's end
constexpr double TRAVERSAL_VIEW_RETURN_NEAR_CM = 55.0; // b072: after a move the game's camera arm is still stretched (45 to 93 cm from James measured 2026-12-09); the view stays at the eyes until the arm's end is this near
constexpr float TRAVERSAL_VIEW_RETURN_WAIT_S = 2.0f;   // ... or this long has passed
constexpr float TRAVERSAL_VIEW_RETURN_BLEND_S = 1.0f;   // b088 (Tefa worn b078: the end "teleports camera back to me, instead of doing it as smoothly as the beginning"; the arm's end was 26-39 cm away, glided in 0.35 s): 1 s; sh2vr_traversal.txt 6th number in hundredths. Was 0.35f; // then it glides from the eyes onto the arm's end in this time (0 = the old jump)
constexpr bool TRAVERSAL_VIEW_NO_CAMERA_ANIM = false;   // OFF since b075: with the spots' camera animation taken out James went INTO the squeeze and straight back out again, 5 of 6 times (b073/b074, worn: in at yaw 180 to about 1 m, back at yaw 0; b072 with the animation crossed every time) [measured 2026-12-09/10, the watcher's trace]. The flash it was built against was ours (b074). Was true in b073/b074: b073: the spots near James lose their camera animation, so the game's camera never takes the view for the one white frame (sh2vr_traversal.txt, 4th number; a spot emptied stays so until its level loads again)
constexpr float TRAVERSAL_VIEW_SPOTS_S = 0.25f;        // how often the spots the pawn's traversal part manages are gone over
constexpr size_t CAMERA_ANIM_CLASS_OFFSET = 0;         // SHCameraAnimationData.CameraAnimationExeClass and .CameraAnimationAsset [verified-live 2026-12-09: the type's field list]
constexpr size_t CAMERA_ANIM_ASSET_OFFSET = 48;
constexpr size_t SOFT_REF_PATH_OFFSET = 16;            // inside a soft reference: 16 bytes of cache, then the package name and the asset name (8 bytes each), then an empty text [verified-live 2026-12-09: a memory read of a squeeze's two references]
constexpr double TRAVERSAL_VIEW_SQUEEZE_CENTRE = 0.7;   // b076: in a squeeze the view sits this share of the way from the eyes to the body's middle line, sideways only (sh2vr_traversal.txt, 5th number, 0 to 100)
// b135 (Tefa 2026-12-20, worn b133: "can you raise the camera for crawl another 8 cm and for squeeze 10 cm?"): 7 -> 15; squeeze 0 -> 10
constexpr double TRAVERSAL_VIEW_SQUEEZE_LIFT_CM = 10.0;
// b135 (Tefa worn b134: "if you can make the squeeze camera move forward about 10cm gradually and then midway through
// ... move it back i think that would cure it"): in a squeeze the view moves this far along James's way through the
// gap (his velocity), out and back on a half sine over TRAVERSAL_VIEW_SQUEEZE_S (a squeeze is about 2.0 s, 8 of 8 on
// 2026-12-20). Live: sh2vr_squeeze.txt "forward_cm lift_cm" in the profile.
constexpr double TRAVERSAL_VIEW_SQUEEZE_FORWARD_CM = 10.0;
constexpr double TRAVERSAL_VIEW_SQUEEZE_S = 2.0;
constexpr double TRAVERSAL_VIEW_CRAWL_LIFT_CM = 15.0;     // b088, Tefa worn b078: "when crawling, camera should be about 7 cm higher"; the eye point lifted in a crawl, faded out on the way back (sh2vr_traversal.txt 7th number, cm)
constexpr float TRAVERSAL_VIEW_COOLDOWN_S = 1.5f;       // back on in b079 = what Tefa wore in b077 and called all good: with it the squeeze ended on the far side (-8082) in one go and the spot read unavailable 1 then 0 [verified-live 2026-12-10, n=2 moves]. b078 (0 s) was built and never installed. Earlier note:      // 0 = never closed. b077 closed a spot for 1.5 s after its move, built on my reading that squeezes ran back by themselves; Tefa 2026-12-10: he went through and back on purpose ("i did try it a bunch of times that is all good"). [disproved]; the code stays, unused
constexpr double TRAVERSAL_VIEW_RIDE_OK_CM = 12.0;     // the proof line: the game's camera within this of where it was sent one frame before (a head moving 3 m/s covers 4 cm a frame)
constexpr bool TRAVERSAL_VIEW_HIDE_BODY = true;    // b079, the same words. Was false (b071-b078):       // traversalview.cpp (b070, Tefa 2026-12-09: "Smooth glide, body hidden"): the body out of the eyes' picture while a vault, squeeze, crawl or climb plays
// b131 [ID SH2-088], Tefa 2026-12-20: "can we hide VR arms and use James real arms and body visible while vaulting? if
// not, then completely turned off for now". In a vault or a climb (Type 3, 4) James's body stays drawn, his own arms are
// shown from the move's first look (the pack shows them too, up to 0.3 s later) and kept shown until our VR arms come
// back, and our VR arms are hidden. His head stays invisible by material (shadows.cpp). b133 [ID SH2-093] (Tefa, worn b132:
// "vault feels amazing now! can you do the same for squeeze and crawl as well?"): squeezes and crawls the same way now. sh2vr_vaultbody_off.txt in the profile = the b130 way (nothing of either shown), live.
constexpr bool TRAVERSAL_VIEW_OWN_BODY_IN_VAULTS = true;
// b132 [ID SH2-088], Tefa worn b131 2026-12-20 (a window sill): "it looks good when body is visible, but after pressing the
// interact button, i can see James coat for just a frame or 2". The body is kept invisible this long at the move's start,
// then drawn. And: "after i get control of the camera again, i only have his left hand visible ... about 2-3 seconds
// later hands pop in to correct": the VR arms now come back when the move is over, not after the view's glide back.
constexpr float TRAVERSAL_VIEW_OWN_BODY_DELAY_S = 0.10f;
constexpr const wchar_t* TRAVERSAL_VIEW_JAMES_ARM_BONES[] = {L"upperarm_l_bn", L"upperarm_r_bn"};   // the pack's pawnUpperArmLeft/Right (data/pawn_parameters.json)
constexpr float TRAVERSAL_VIEW_CHECK_S = 0.02f;       // how often the traversal part is read (a vault's lean comes within half a second)
constexpr float TRAVERSAL_VIEW_END_S = 0.15f;          // this long without a move playing = it is over, the body is drawn again
constexpr int TRAVERSAL_VIEW_LOG_MAX = 200;
constexpr int TRAVERSAL_VIEW_PROBE_FRAMES = 12;        // b089 probe: this many ticks logged after a move ends, at the glide's end and after the hand-back
constexpr int TRAVERSAL_VIEW_PROBE_MAX = 600;          // ... and no more lines than this in one run
constexpr float TRAVERSAL_VIEW_PROBE_GLIDE_FROM = 0.9f; // ... the glide's last tenth
constexpr float TRAVERSAL_VIEW_PROBE_JUMP_DOT = 0.9962f; // b091: the turn offset counts as jumped when one tick turns it more than about 10 degrees (cos of half of it)
// the player's view component's turns (names read from the exe 2026-12-05; none has a "finished" signal)
constexpr const wchar_t* FIRST_PERSON_LOOK_TURNS[] = {L"LookAtLocationAbsolute", L"LookAtRotationAbsolute", L"LookOperationComp", L"LookOperationLoc", L"LookOperationRot"};
// ESHCombatInputModeEnum, counted from the exe's name list [inferred-static 2026-12-05; cross-checked: RangedAim 12 ->
// RangedFire 13 matches the 12 -> 13 seen live on 2026-10-24, and the aim-allowed set {2,3,10,11,15,19}]
constexpr int COMBAT_MODE_SYNCHED_ACTION = 16;
constexpr int COMBAT_MODE_STRUGGLE = 17;
// row SH2-043's recorder: the enemy-side action classes listed at a grab (the game's names for its grab: "Struggle")
constexpr const wchar_t* FIRST_PERSON_ACTION_CLASSES[] = {L"Class /Script/SHProto.SHAIAction_Struggle", L"Class /Script/SHProto.SHAIAction_Sync", L"Class /Script/SHProto.SHAIAction_Finisher"};
// b066 (2026-12-09, SH2-043): enemy grabs off (grabsoff.cpp); proven on the scripted first-encounter Lying Figure
// ---- grabsoff.cpp (row SH2-043, 2026-12-09): enemy grabs off for the ordinary enemies ----
constexpr bool GRABS_OFF = true;
constexpr float GRABS_OFF_CHECK_S = 0.25f;          // how often new enemies are looked for
constexpr const wchar_t* GRABS_OFF_ENEMIES[] = {L"LyingFigure", L"Mannequin", L"Nurse"};   // enemy class names holding one of these; bosses are not in it (Tefa 2026-12-09)
constexpr const wchar_t* GRABS_OFF_ATTACK_CLASS = L"AISynchroAttack";   // a grab attack's class or parent holds this [verified-live 2026-12-09]
constexpr const wchar_t* GRABS_OFF_SKIP_CLASS = L"Maria";               // the grabs on Maria are left alone
constexpr const wchar_t* GRABS_OFF_FIRST_ENCOUNTER_TAG = L"ai.anim.Attack.FirstEncounter";
constexpr float GRABS_OFF_RANGE_MIN = -2.0f, GRABS_OFF_RANGE_MAX = -1.0f;   // a range no distance is in (the game keeps 0..-1)
constexpr const wchar_t* GRABS_OFF_NOT_AS_SUBSTITUTE[] = {L"Vault", L"Kneel", L"Counter", L"Panic", L"Crawl", L"Skitter", L"FallBack", L"Custom", L"Maria", L"EASY_", L"HARD_"};   // attacks of special moments (or of another difficulty): never forced in a grab's place
constexpr int GRABS_OFF_TAGS_MAX = 64;              // a tag list longer than this is not ours to touch
constexpr int GRABS_OFF_SAVED_MAX = 400;            // kept old ranges before the dead ones are dropped
constexpr int GRABS_OFF_LOG_MAX = 400;
constexpr ScreenFx SCREEN_FX_CVARS[] = {
    {L"r.MotionBlurQuality", 0.0f, "motion blur"},
    {L"r.MotionBlur.Amount", 0.0f, "motion blur (amount)"},
    {L"r.DepthOfFieldQuality", 0.0f, "depth of field"},
    {L"r.FilmGrain", 0.0f, "film grain"},
    {L"r.SceneColorFringeQuality", 0.0f, "colour fringing"},
    {L"r.LensFlareQuality", 0.0f, "lens flares"},
    {L"r.Upscale.Panini.D", 0.0f, "Panini lens distortion"},
    // 2026-11-05, the optimiser: vsync only paces the desktop window in VR; off saved 1.2-1.6 ms a frame (simulator, n=2)
    {L"r.VSync", 0.0f, "desktop vsync"},
    // 2026-12-05 (row SH2-036): each eye's picture has darker corners (a thing near an eye's edge 10 to 30 % darker than in
    // the other eye's middle, measured at one place on b059; r.Tonemapper.Quality 0 changed that pattern, live the same
    // night). The engine's lens vignette (the camera's VignetteIntensity, 0.4 unless a level says otherwise) is drawn by
    // the tonemapper only at quality 2 and up (its help text: "0: basic tonemapper only, 2: + Vignette, 4: + Grain,
    // 5: + GrainJitter = full quality (default)") [inferred-static: the engine's own text, not this exe's code]. 1 drops
    // the vignette and the film grain (already off above) and nothing else on that list. Not the game's two red-edge
    // options (Low Health Vignette, Splatter Vignette: post-process materials, row SH2-036's other half).
    {L"r.Tonemapper.Quality", 1.0f, "the lens vignette (each eye's darker corners)"},
};
constexpr float SCREEN_FX_CHECK_S = 2.0f;
constexpr int SCREEN_FX_LOOKS = 30;        // checks a missing name is looked for (30 x 2 s = the first minute)
constexpr int SCREEN_FX_LOG_PER_VAR = 3;   // a value the game keeps putting back is logged this many times, then quietly fixed

// ---- shooting without the aim stance (fire.cpp) ----
constexpr unsigned FIRE_PROBE_KEY = 0x78;   // VK_F9: the probe key, sent to the game window from the session
constexpr unsigned FIRE_FORCE_READY_KEY = 0x7A; // VK_F11 (F10 is a Windows system key and arrives differently): toggles answering "ready" to the game's fire-ready check
constexpr float FIRE_PROBE_REPORT_S = 1.0f; // how long after the probe the shot count is reported
constexpr unsigned FIRE_DIRECT_KEY = 0x72;  // VK_F3 (was F8 until 2026-10-31: F8 is the 21 Sacraments patch's own on/off key): door B, the weapon's own fire called straight
constexpr bool FIRE_LOWERED_ON = true;      // the right trigger fires a lowered gun through door B (Tefa: the RE2 way)
constexpr float FIRE_MIN_INTERVAL_S = 0.15f; // our own pace between lowered pistol shots (door B skips the game's cooldown)
// 2026-10-31 evening (Tefa 10-31: "fire rate is still really fast"): the long guns' own pace. The real gate is the pump / the
// bolt (the pack's scripts, through the bridge's gate); these are the floor under it, and they cover the moment
// before the pack's "pump owed" reaches the plugin. Guesses, to tune in the headset.
constexpr float FIRE_MIN_INTERVAL_SHOTGUN_S = 0.8f;
constexpr float FIRE_MIN_INTERVAL_RIFLE_S = 1.0f;
// the empty gun's click (Tefa 10-31, fault 5): the trigger on an empty gun plays this and never calls the weapon's fire
// (the pack's pistol reload uses the same event for its dry fire; no shotgun / rifle event is known yet)
constexpr const wchar_t* DRY_CLICK_EVENT = L"AkAudioEvent /Game/WWiseAudio/Events/Characters/James/James_Weapons/Pistol/Play_Wpn_Pistol_Shot_No_Ammo.Play_Wpn_Pistol_Shot_No_Ammo";
constexpr float BUZZ_CLICK_AMP = 0.25f;
constexpr int FIRE_LOWERED_LOG_FIRST = 20;  // how many lowered shots get a full log line
constexpr unsigned FIRE_TRIGGER_TEST_KEY = 0x76; // VK_F7: a pretend trigger pull through the same path (the simulator's pad never reaches the plugin)
// The fire gate, read offline from this build's code (modding-notes/2026-10-24d-the-fire-gate.md) [inferred-static
// 2026-10-24]; fire.cpp checks each against the game's own UFunction answers before it touches anything.
constexpr size_t RANGED_IN_AIM_FLAG = 0x118;          // SHRangedCmbSubcomp: the byte IsInRangedAim() returns; 0 ends RequestManualFire at once
constexpr size_t WEAPON_FIRE_READY_MIN = 0x690;       // SHItemWeaponRanged: float; IsFireReady() = held item's raise value >= this
constexpr size_t WEAPON_VSLOT_IS_FIRE_READY = 0x718;  // the virtual IsFireReady the fire path calls (not the UFunction)
constexpr size_t WEAPON_VSLOT_FIRE = 0x750;           // the weapon's own fire(bool manual): rounds check, trace, shot; no aim check
constexpr unsigned long long GIVE_BACK_PLAYER_MS = 1000;  // the hand emptied within this of a grip at a holster = the player did it (newgun.cpp, SH2-129)
constexpr size_t WEAPON_ROW_NAME_AT = 0x328;          // the weapon's row name, a plain field the game's tables are looked up by (gunname.cpp, SH2-127)

// ---- no crosshair (crosshair.cpp) ----
constexpr const wchar_t* CROSSHAIR_WIDGET_CLASS =   // the game's HUD crosshair, as reticule_parameters.json names it
    L"WidgetBlueprintGeneratedClass /Game/Game/UI/GameplayHUD/Crosshairs/CrosshairContainer_WidgetBP.CrosshairContainer_WidgetBP_C";
constexpr float CROSSHAIR_FIND_S = 1.0f;       // how often the list of crosshair widgets is refreshed (a new HUD makes new ones)
constexpr int SLATE_COLLAPSED = 1;             // ESlateVisibility: Visible 0, Collapsed 1, Hidden 2, HitTestInvisible 3, SelfHitTestInvisible 4

// ---- no dim box after a cutscene (fadepanel.cpp, SH2-083, 2026-12-20) ----
constexpr const wchar_t* FADEPANEL_WIDGET_CLASS =   // the game's HUD fade panel: a full-screen dark sheet, a box on UEVR's menu plane
    L"WidgetBlueprintGeneratedClass /Game/Game/UI/GameplayHUD/Fade/GameplayFade_WidgetBP.GameplayFade_WidgetBP_C";
constexpr float FADEPANEL_FIND_S = 1.0f;       // how often the list of fade panels (and the switch file) is read
constexpr const wchar_t* FADEPANEL_KEEP_FILE = L"sh2vr_fadepanel_keep.txt";   // present = the game's panel left alone (to compare)

// ---- the manual-reload port (ammo.cpp; modding-notes/2026-10-24b-manual-reloads-re8-recipe-design.md) ----
// LukasBlaster7's "MCP-confirmed" numbers for the game build he had [reported]:
constexpr int ROUNDS_LIST_MAX = 64, ROUNDS_LIST_COUNT_MAX = 200;   // the game's list of stored guns' rounds (ammo.cpp): more entries or rounds than this = not that list
constexpr size_t CLIP_ROUNDS_OFFSET = 0xBB4;   // the rounds in the gun, an int on the weapon (HasAnyAmmoInClip reads it)
constexpr const char* RELOAD_GUN_CLASSES[] = {"WeaponPistol_BP_C", "WeaponShotgun_Alt_D_BP_C", "WeaponRifle_BP_C"};
constexpr int CLIP_SIZE_FALLBACK = 10;                  // the pistol's WeaponClipSize when the property cannot be read
constexpr const wchar_t* AMMO_ROW_FALLBACK = L"HandgunAmmo";   // the carried-ammo item row when the weapon does not name one

// ---- the manual reloads, the RE8 recipe (rack.cpp, reload.cpp, ghosthand.cpp; 2026-10-24) ----
// distances in the game's centimetres; Lukas's numbers for his build [reported]; the hand fits are the pack's sliders
constexpr const wchar_t* PISTOL_CLASS = L"WeaponPistol_BP_C";
constexpr const wchar_t* SLIDE_SOCKET = L"slide_joint";
constexpr const wchar_t* MAG_SOCKET = L"magazine_joint";
constexpr const wchar_t* MUZZLE_SOCKET = L"FX_muzzle";
constexpr const wchar_t* MAG_BONES[] = {L"magazine_joint", L"magazine_socket_joint"};   // hidden while the magazine is out
constexpr bool RACK_NEEDS_LT = false;        // 2026-10-31 fourth wear: the grab alone holds the slide (was: LT held to pull)
constexpr double RACK_HOME_AT = 0.3;         // the pull back below this share of the travel after it was pulled: home
constexpr double SLIDE_GRAB_CM = 22.0;       // the left controller this close to the slide takes it (left grip)
constexpr double SLIDE_TRAVEL_CM = 12.0;     // a full pull
constexpr double RACK_PULLED_AT = 0.97;      // travel that counts as fully back
constexpr double RACK_FOLLOW = 0.6;          // how fast the slide follows the hand, per tick
constexpr double RACK_SPRING_STEP = 0.1;     // how fast a let-go slide springs forward, per tick
constexpr double SLIDE_HAND_LOC[3] = {0.0, 0.0, 0.0};   // the hand on the slide, in the slide socket's frame (the pack's sliders)
constexpr double SLIDE_HAND_ROT[3] = {0.0, 0.0, 90.0};  // pitch, yaw, roll: roll 90 = the palm on top of the slide
constexpr bool MAG_HAND_STAYS = true;        // after an insert the left hand stays on the magazine while LG is held (fourth wear)
constexpr double MAG_DOCK_CM = 18.0;         // a magazine this close to its seat goes in
constexpr double HIP_RIGHT_CM = -20.0, HIP_UP_CM = -35.0, HIP_FORWARD_CM = 10.0;   // the ammo spot from the headset (the pack's holster)
constexpr double HIP_ENTER_CM = 18.0, HIP_LEAVE_CM = 28.0;
constexpr double HAND_MAG_LOC[3] = {4.0, 1.5, -2.0};    // the magazine on the left controller (the pack's fit)
constexpr double HAND_MAG_ROT[3] = {-15.0, 90.0, 0.0};
constexpr const wchar_t* HAND_MAG_MESH = L"StaticMesh /Game/Game/Art/Items/Handgun/HandgunAmmoClosed_01_A.HandgunAmmoClosed_01_A";
// 2026-10-31 evening (Tefa 10-31: "the mag looks like the actual ammo box from the game and not the pistol mag"): the hand
// magazine is a copy of the pistol's own model with every part but the magazine shrunk away and hidden (LukasBlaster7's
// eject visual, main.lua showOnlyPistolMagazine); HAND_MAG_MESH above stays as the invisible carrier of the fit, and is
// shown only when the copy cannot be made.
constexpr bool HAND_MAG_FROM_PISTOL = true;
constexpr const wchar_t* HAND_MAG_BONE = L"magazine_joint";
constexpr const wchar_t* HAND_MAG_KEEP[] = {L"magazine_joint", L"magazine_socket_joint"};
constexpr const wchar_t* HAND_MAG_ANCESTORS[] = {L"Holder", L"offset_joint"};   // kept unhidden (shrunk only), or the magazine under them would hide too
constexpr float HAND_MAG_BOUNDS_SCALE = 16.0f;
constexpr float RELOAD_GRAB_COOLDOWN_S = 0.5f;
constexpr float BUZZ_GRAB_AMP = 0.5f, BUZZ_DONE_AMP = 1.0f, BUZZ_DENY_AMP = 0.3f, BUZZ_S = 0.08f, BUZZ_HZ = 1000.0f;
// rhbolt.cpp (2026-11-01, from Visceral RE8's right-hand bolt): LT locks the rifle in the left hand, RG works the bolt
constexpr bool RH_BOLT_ON = true;
constexpr double RH_LOCK_FOLLOW_S = 0.4;     // locked: the rifle trails the left controller this slowly (time for ~63% of the way)
constexpr double RH_GLIDE_S = 0.15;          // the right hand gliding from the grip onto the bolt, and back
constexpr double RH_HANDOVER_S = 0.3;        // LT let go: the gun eased back to where UEVR / twohand.cpp put it
constexpr double RH_BOLT_TRAVEL_CM = 8.0;    // the right controller's pull for a full bolt stroke (RE8: 8 cm)
constexpr double RH_BOLT_BACK_AT = 0.95;     // this much of the stroke = pulled back
constexpr double RH_BOLT_HOME_AT = 0.2;      // and back under this = home: one cycle
constexpr const wchar_t* RH_BOLT_SOCKET = L"bone_lock";   // the rifle mesh's bolt bone (LukasBlaster7's MCP finding)
constexpr double RH_BOLT_HAND_NUDGE_CM[3] = {0.0, 0.0, 0.0};   // the drawn right hand's place from bone_lock, the gun mesh's axes: first try on it
constexpr float RH_REPORT_S = 1.0f;          // the "status" proof line while locked
constexpr bool GHOST_HAND_ON = true;         // the Ghost Hand BeG0nE recorder (the rule for any mod with hand gestures)
constexpr double GHOST_MAP_MIN_CM = 15.0;    // the hands this far apart give the world-to-room turn; closer keeps the last one

// ---- shadows.cpp (2026-11-06): the player's shadows in VR, read live through the connector ---------------------------
constexpr bool SHADOWS_ON = true;
constexpr float SHADOWS_EVERY_S = 1.0f;              // how often the three fixes are checked and re-applied
constexpr bool SHADOWS_WEAPON_ON_TORCH = true;       // the weapon in hand on the torch's lighting channel (0), lit and shadowed by it
constexpr bool SHADOWS_COPY_ON_TORCH = true;        // the hidden shadow body on channel 0 too: false b040-b129 (its hair shadowed the walls from a torch at the eyes); true again b130 (SH2-084: the first-enemy room's window lights shadow channel 0 only; the torch casts no shadows since b052); sh2vr_shadowcopy_ch1only.txt = channel 1 alone
constexpr bool SHADOWS_HEAD_IN_SHADOW = true;        // the head hidden by material instead of by bone, so a hidden copy of the body casts a complete shadow
constexpr const wchar_t* SHADOWS_HEAD_BONE = L"neck_02_bn";   // the bone the pack collapses to hide the head (main.lua hideHead)
constexpr const wchar_t* SHADOWS_INVISIBLE_MATERIAL = L"MaterialInstanceConstant /Game/GBK/MaterialInstances/MI_Invisible.MI_Invisible";   // the game's own, on three of James's slots already
// a body material slot whose material's name carries one of these words is part of the head (read live 2026-11-06: Lacrimal, Teeth, EyeShadow,
// Skin_Face, FacialHair, Eyes, Hair x8, Eyebrows; the hands are "Skin_Hands", the clothes Shirt / Jacket / Pants: none match)
constexpr const char* SHADOWS_HEAD_MATERIAL_WORDS[] = {"Lacrimal", "Teeth", "Eye", "Face", "Hair"};
// 2026-11-13 (the UEVR connector): at a cutscene's start the game builds "<slot material>_Animated" for the eyeball slot
// (CH_James_Eyes_Animated); with our invisible material there it built MI_Invisible_Animated: black eyes, and very
// likely the crash at the opening cutscene. The eyeballs keep the game's own material (they sit at the VR camera).
constexpr const char* SHADOWS_HEAD_KEEP_WORDS[] = {"_Eyes."};
// ...and in play they are hidden by their bones instead (b010 showed the eyeballs floating in front of the camera; the
// bones read with the UEVR connector 2026-11-13: eye_l / eye_r / eye_Lt / eye_Rt; hidden live, the eyeballs went, nothing else)
constexpr const wchar_t* SHADOWS_EYE_BONES[] = {L"eye_l", L"eye_r", L"eye_Lt", L"eye_Rt"};

// ---- smooth.cpp (2026-11-15): weapon smoothing, the proper one -------------------------------------------------------
// Tefa 2026-11-14: "yeah let's build a proper one"; melee "just less to get rid of the hand shaking, but not enough to
// make melee feel sluggish". A One Euro filter on the right hand (and so the arm and what it holds), the same numbers as
// Visceral RE8's visceral_re8_hand_smooth.lua: strength 0..10 -> cut-off when still = 12 Hz * 0.65^strength.
constexpr bool SMOOTH_ON = true;
constexpr double SMOOTH_GUN_STRENGTH = 4.0;     // a gun in hand: Village's default (2.1 Hz when still, ~75 ms settling)
constexpr double SMOOTH_MELEE_STRENGTH = 1.5;   // a melee weapon: light, shake only (~6.3 Hz when still)
constexpr double SMOOTH_CUTOFF_TOP_HZ = 12.0, SMOOTH_CUTOFF_STEP = 0.65;
constexpr double SMOOTH_BETA_ROT = 6.0;         // the cut-off's rise per rad/s of turn, at strength 0
constexpr double SMOOTH_BETA_POS = 0.20;        // and per cm/s of move (Village: 20 per m/s)
constexpr double SMOOTH_BETA_STEP = 0.8;        // each strength step keeps this much of the rise
constexpr double SMOOTH_D_CUTOFF_HZ = 1.0;      // the speed estimate's own cut-off
constexpr double SMOOTH_SNAP_CM = 50.0, SMOOTH_SNAP_RAD = 1.0;   // a jump bigger than this in one frame is taken as it is
constexpr double SMOOTH_DT_MIN = 1.0 / 500, SMOOTH_DT_MAX = 0.1;
constexpr double SMOOTH_STILL_RAD_S = 0.35;     // "held still" for the proof line
constexpr float SMOOTH_REPORT_S = 10.0f;        // the proof line while smoothing
constexpr float SMOOTH_KIND_EVERY_S = 0.2f;     // what is in hand, looked up five times a second

} // namespace sh2vr::settings

#include "settings_play.h"   // 2026-12-20: the pad slot, camera shake, door push (split off at 800 lines)
#include "settings_wirepaint.h"   // 2026-12-22: the painted power-line reflections (SH2-065)
#include "settings_world.h"   // 2026-12-25: the missing-manager guard, the black behind the load screen, the long frames (b196)
#include "settings_arms.h"   // 2026-12-22: the looser-arms steps (SH2-080 / SH2-063)
