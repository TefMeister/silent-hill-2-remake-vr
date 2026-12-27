// SH2VR launcher: every fixed name, number and place in one table (code-shape rule: numbers get names).
#pragma once
#include <cstdint>

namespace cfg {

// The game
inline constexpr wchar_t STEAM_APP_ID[]      = L"2124490";
inline constexpr wchar_t GAME_EXE[]          = L"SHProto-Win64-Shipping.exe";
inline constexpr wchar_t PROFILE_NAME[]      = L"SHProto-Win64-Shipping";       // UEVR's profile folder name
inline constexpr wchar_t PAKS_MODS_REL[]     = L"SHProto\\Content\\Paks\\~mods"; // inside the game folder
inline constexpr wchar_t SAVEGAMES_REL[]     = L"SilentHill2\\Saved\\SaveGames"; // inside %LOCALAPPDATA%
inline constexpr wchar_t INPUT_REBIND_SAV[]  = L"InputRebinding.sav";           // the player's own button changes
inline constexpr wchar_t GAME_SETTINGS_REL[] = L"Config\\Windows\\GameUserSettings.ini";  // inside SilentHill2\Saved: DLSS, motion blur (upscaler.cpp)

// Our package, beside the launcher exe
inline constexpr wchar_t PKG_PROFILE[]       = L"package\\profile";  // -> %APPDATA%\UnrealVRMod\<PROFILE_NAME>
inline constexpr wchar_t PKG_PAKS[]          = L"package\\paks";     // -> <game>\<PAKS_MODS_REL>
inline constexpr wchar_t PKG_UEVR[]          = L"uevr";              // UEVR's own files, injected from here

// Our own folder for the install record, backups and the log
inline constexpr wchar_t OUR_DIR[]           = L"SH2VR";             // inside %LOCALAPPDATA%
inline constexpr wchar_t RECORD_FILE[]       = L"install-record.tsv";
inline constexpr wchar_t BACKUPS_DIR[]       = L"backups";
inline constexpr wchar_t LOG_FILE[]          = L"launcher.log";
inline constexpr wchar_t GAME_DIR_FILE[]     = L"game-folder.txt";   // remembered --game choice
inline constexpr wchar_t UEVR_DIR_FILE[]     = L"uevr-folder.txt";   // remembered --uevr choice (2026-12-05)
inline constexpr wchar_t WEAKER_PC_FILE[]    = L"weaker-pc.txt";     // remembered --weaker-pc choice: on / off (2026-12-18, SH2-070)
// The player's choices (2026-12-27, choices.h: SH2-171 to SH2-174)
inline constexpr wchar_t CHOICES_FILE[]       = L"choices.txt";            // remembered: mode, strength, ofxr, afw
inline constexpr wchar_t PROFILE_SWITCH_FILE[] = L"sh2vr_profile.txt";     // the mod's switch: vanilla / nightmare (native gameprofile.h)
inline constexpr wchar_t WARP_SWITCH_FILE[]   = L"sh2vr_warp.txt";         // there = the frame warp (AFW) comes on (native warp.h)
inline constexpr wchar_t SETTINGS_FILE[]      = L"sh2vr_devcvars.txt";     // THE SETTINGS FILE the player may edit (native devcvars.cpp reads it every second)
inline constexpr wchar_t PKG_PRESETS[]        = L"package\\presets";       // the five strength presets, beside the launcher
inline constexpr wchar_t OFXR_DIR_FILE[]      = L"ofxr-folder.txt";        // remembered: where the player unpacked OFXR-Bridge
inline constexpr wchar_t OFXR_TRAY_EXE[]      = L"OFXRBridgeTray.exe";
// Cheeky Foveated DLSS (2026-12-27, SH2-175): the player's own download of its UEVR zip, unpacked; we place its plugin files
inline constexpr wchar_t CHEEKY_DIR_FILE[]    = L"cheeky-folder.txt";      // remembered: where the player unpacked it
inline constexpr wchar_t CHEEKY_PLUGIN[]      = L"plugins\\CheekyFoveatedDLSS.dll";   // what proves the folder is the UEVR zip
inline constexpr const wchar_t* CHEEKY_PLACED[] = {L"plugins\\CheekyFoveatedDLSS.dll", L"plugins\\CheekyFoveatedDLSS", L"scripts\\cheeky_foveated_dlss.lua"};
inline constexpr wchar_t CHEEKY_ENABLE_FILE[] = L"data\\cheeky.txt";         // its own per-game switch: disableMod=0 / 1
inline constexpr wchar_t CHEEKY_SETUP_REL[]   = L"OpenXR\\CheekyOpenXRSetup.exe";   // its OpenXR layer's setup (PC-wide, needs a Yes click, run by the player)
inline constexpr wchar_t CHEEKY_PAGE[]        = L"https://github.com/ClarkCheekyKent/CheekyFoveatedDLSS/releases";
inline constexpr wchar_t OFXR_PAGE[]          = L"https://github.com/tig3rmast3r/OFXR-Bridge/releases";
inline constexpr uint32_t OFXR_SETTLE_MS      = 6'000;                     // its tray registers its OpenXR layer within a few seconds (12 s seen from a cold start, 2026-12-27: the game's own start takes longer)
inline constexpr wchar_t LESSDRAW_FILE[]     = L"sh2vr_lessdraw.txt"; // the plugin's "less to draw" switch in the profile: one number, read every few seconds

// The faster DLSS for RTX 20/30 cards (2026-12-25, SH2-076, oldercard.cpp): a separate tool the player fetches himself
inline constexpr wchar_t GAME_EXE_REL[]      = L"SHProto\\Binaries\\Win64";   // inside the game folder: where the exe is
inline constexpr wchar_t OLDER_CARD_FILE[]    = L"older-card.txt";     // remembered: on / off (off = never mentioned again)
inline constexpr wchar_t SM86_PAGE[]         = L"https://github.com/sdli1995/dlssg_for_sm86/releases";
inline constexpr wchar_t SM86_INI[]          = L"dlssg_sm86.ini";
inline constexpr wchar_t SM86_DIR[]          = L"dlssg_sm86";
inline constexpr const wchar_t* SM86_WRITTEN[] = {L"logs", L"jit"};  // what the tool itself writes into its folder

// Files the player may have tuned (UEVR's own overlay writes them): placed only when missing.
inline constexpr const wchar_t* KEEP_IF_PRESENT[] = {L"config.txt", L"cameras.txt", L"imgui.ini"};

// UEVR injection, the same order as praydog's uevr-frontend (MIT): runtime loader first, then the backend.
inline constexpr wchar_t RUNTIME_OPENXR[]    = L"openxr_loader.dll";
inline constexpr wchar_t RUNTIME_OPENVR[]    = L"openvr_api.dll";
inline constexpr wchar_t UEVR_BACKEND[]      = L"UEVRBackend.dll";
inline constexpr wchar_t UEVR_NULLIFIER[]    = L"UEVRPluginNullifier.dll";
inline constexpr char    NULLIFIER_EXPORT[]  = "nullify";
inline constexpr wchar_t RUNTIME_KEY[]       = L"Frontend_RequestedRuntime";
// 2026-11-25 (SH2-032): the start values written with the runtime line before every inject. The plugin switches both on
// a few seconds into the headset's drawing (ghostfix.cpp, warp.cpp); UEVR saves the live values at a normal quit, and a
// start with either one crashes (the ghosting fix: the start crash of 2026-11-22; method 3: Virtual Desktop refuses the
// per-eye pictures and the game dies about 10 s after the inject).
// b058 (Tefa 2026-12-04, worn): VR_NativeStereoFix on cures the double picture (the DLSS ghost, SH2-017/042) on Godlike/Ultra.
// b061 (Tefa 2026-12-05, on Medium: "the perfomance is great!!" with it off; "switch off the native stereo fix to start
// automatically"): written OFF every start. It takes effect
// only from the start, so it is written here every start
inline constexpr const wchar_t* START_SAFE[][2] = {{L"VR_GhostingFix", L"false"}, {L"VR_RenderingMethod", L"0"}, {L"VR_NativeStereoFix", L"false"}};

// The OpenXR Simulator (the pretend headset), for runs with nobody's headset on
inline constexpr wchar_t SIM_JSON_REL[]      = L"Programs\\OpenXR-Simulator\\openxr_simulator.json";  // in %LOCALAPPDATA%
inline constexpr wchar_t DIRECT_LAUNCH_ARGS[] = L"-windowed -ResX=1280 -ResY=720";

// Timings
inline constexpr uint32_t WAIT_PROCESS_MS    = 180'000;  // Steam start + the game's own start
inline constexpr uint32_t WAIT_WINDOW_MS     = 180'000;  // first-launch shader compile can take minutes
inline constexpr uint32_t INJECT_DELAY_MS    = 8'000;    // after the window shows; to tune on the first live run
inline constexpr uint32_t POLL_MS            = 500;
inline constexpr uint32_t REMOTE_THREAD_MS   = 30'000;   // LoadLibrary inside the game
inline constexpr uint32_t CLOSE_AFTER_OK_MS  = 4'000;    // a double-clicked window stays this long after success

}  // namespace cfg
