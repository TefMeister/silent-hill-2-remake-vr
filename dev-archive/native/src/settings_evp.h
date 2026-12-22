// settings_evp.h -- the numbers of Enhanced VR Presence's game half (evplink.cpp, gamevalues.cpp, holsterfile.cpp;
// row SH2-105, 2026-12-22). Its own file: settings.h is past its size budget.
#pragma once

namespace sh2vr::settings {

// ---- the link (evplink.cpp) ----
constexpr const wchar_t* EVP_FOLDER = L"evp";                 // beside the game's program; the app looks there (Link.cs DataDir)
constexpr const wchar_t* EVP_SAID_FILE = L"evp.json";         // written by the app
constexpr const wchar_t* EVP_STATE_FILE = L"evp_state.json";  // written here
constexpr const wchar_t* EVP_OFF_FILE = L"sh2vr_noevp.txt";   // in the profile: no link, no bridge, nothing started
constexpr const char* EVP_GAME = "silent-hill-2";
constexpr int EVP_POLL_MS = 50;                // evp.json looked at this often (the pace of the other games' parts)
constexpr int EVP_STATE_EVERY = 5;             // evp_state.json written every 5th look (four times a second)
constexpr unsigned long long EVP_STALE_MS = 2000;   // evp.json older than this = the app is gone
constexpr float EVP_SAMPLE_S = 0.05f;          // the head and hands sampled on the game thread this often
constexpr float EVP_GUN_S = 0.25f;             // the gun in hand asked of the game this often
constexpr const char* EVP_GUN_WORDS[] = {"Pistol", "Shotgun", "Rifle"};   // in the weapon's class name: gun 1, 2, 3
constexpr const char* EVP_GUN_NAMES[] = {"", "the pistol", "the shotgun", "the rifle"};

// ---- the fly camera's hold (flyhold.cpp) ----
constexpr float FLY_LOG_S = 1.0f;             // while flying: one measuring line this often

// ---- the bridge (gamevalues.cpp) ----
constexpr const char* BRIDGE_HOST = "Silent Hill 2 VR (sh2vr)";
constexpr const char* BRIDGE_SERIES = "v0.1.0";

// ---- the holster spots' file (holsterfile.cpp) ----
constexpr const wchar_t* HOLSTERS_FILE = L"sh2vr_holsters.txt";   // in the profile; no file = settings.h's table
constexpr float HOLSTERS_LOOK_S = 1.0f;        // how often the file is read
constexpr const char* HOLSTER_KEYS[] = {"right_hip", "right_shoulder", "left_shoulder", "left_hip", "right_back"};   // HOLSTER_SPOTS' order
constexpr const char* HOLSTER_REACH_KEY = "reach";   // `reach <enter cm> <leave cm>`
constexpr double HOLSTER_RIGHT_LO_CM = -60.0, HOLSTER_RIGHT_HI_CM = 60.0;
constexpr double HOLSTER_UP_LO_CM = -120.0, HOLSTER_UP_HI_CM = 20.0;
constexpr double HOLSTER_FWD_LO_CM = -60.0, HOLSTER_FWD_HI_CM = 60.0;
constexpr double HOLSTER_REACH_LO_CM = 5.0, HOLSTER_REACH_HI_CM = 40.0;
constexpr double HOLSTER_LEAVE_GAP_CM = 2.0;   // the way out is at least this much wider than the way in

} // namespace sh2vr::settings
