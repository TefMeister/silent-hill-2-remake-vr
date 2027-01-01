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
// 2027-01-01: the pace, the freshness rule and the state file are the SHARED half's now (evphalf/evp_half.h's own table).
constexpr const char* EVP_GAME_NAME = "Silent Hill 2";                  // as the app's GAME list shows it
constexpr const char* EVP_GAME_PROGRAM = "SHProto-Win64-Shipping";      // the game's program, without .exe
constexpr float EVP_GUN_S = 0.25f;             // which gun is in hand is asked of the game this often (its place: every tick)
constexpr float EVP_SCALE_S = 1.0f;            // UEVR's world scale is asked this often
constexpr double EVP_MAP_MIN_APART_M = 0.08;   // the map's turn is taken from the two controllers only while they are this far apart on the floor
// The guns, in the order of their numbers from 1 (zones.json and tracks.json are keyed by that number; the pose files by
// the name). A game gun is known by a word of its class name; a gun of ours (newgun.cpp) by its name there, asked first.
struct EvpGun { const char* class_word; const char* ours; const char* name; };
constexpr EvpGun EVP_GUNS[] = {
    {"Pistol", "", "Handgun"}, {"Shotgun", "", "Shotgun"}, {"Rifle", "", "Hunting Rifle"},
    {"", "revolver", "Revolver"}, {"", "sawnoff", "Sawn-off"}, {"", "tommy", "Tommy Gun"},
};
// The rows of each gun (the app's Grip zones tab): the row's key, the hand's spot word there (the pose files' names),
// its name in the window, the part it RIDES ("" = the gun itself; a socket or bone of the game's gun mesh; "np:<name>" = a
// named part of a gun of ours), its middle from there in the gun's own axes (metres: +x the gun's left, y up, z forward),
// its size, its move and the move's title, the hand (0 left, 1 right), and the HELD hand's own turn on it (degrees about the
// gun's x y z over "the hand's forward along the barrel, its up the gun's up"; the app's zones.json tx ty tz are added). First numbers: the app's zones.json lays
// Tefa's over them. A part the gun does not have = the row sits at the gun's own origin (said once in the log).
struct EvpRow { int gun; const char* row; const char* spot; const char* label; const char* part; double x, y, z, r; const char* move; const char* title; int side; double tx = 0, ty = 0, tz = 0; };
// The held hand's turn per row (b262, measured on the pretend headset with tools/live_turn.py of Enhanced VR Presence: with 0 0 0
// the fingers point forward and 36 degrees to the gun's right, the palm faces the gun's right and a little back, as a
// support hand cupping the gun from the left). Four first kinds, for Tefa's sliders to start from:
//   over the top, fingers across, palm down (a slide, a bolt, a top port, a lever)      -90, 0, 55
//   under, palm up, fingers to the right and forward (a pump, a fore-end, a bottom port)  40, 25, -65
//   under, palm up, fingers to the right (the pistol's magazine)                          70, 10, -55
//   a fist from the left, fingers forward, palm to the right (an upright grip or magazine) -10, 35, 0
constexpr EvpRow EVP_ROWS[] = {
    {1, "grip", "support grip", "Support grip", "Holder_L", 0.0, 0.0, 0.0, 0.08, "", "", 0},   // Holder_L: the game's own left-hand spot on the pistol (9.8 cm left, 8.9 under, read 2027-01-01)
    {1, "slide", "slide", "Slide", "slide_joint", 0.0, 0.0, 0.0, 0.06, "slide-rack", "Slide rack", 0, -90, 0, 55},
    {1, "mag", "magazine", "Magazine", "magazine_joint", 0.0, 0.0, 0.0, 0.06, "mag-pull", "Magazine pull", 0, 70, 10, -55},
    {2, "front", "pump", "Pump", "Holder_L", 0.0, 0.0, 0.0, 0.09, "pump-rack", "Pump rack", 0, 40, 25, -65},
    {2, "port", "loading port", "Loading port", "FX_Chamber", 0.0, 0.0, 0.0, 0.07, "", "", 0, 40, 25, -65},
    {3, "front", "front grip", "Front grip", "Holder_L", 0.0, 0.0, 0.0, 0.09, "", "", 0, 40, 25, -65},
    {3, "bolt", "bolt", "Bolt", "bone_lock", 0.0, 0.0, 0.0, 0.06, "bolt-rack", "Bolt rack", 1},
    {3, "port", "loading port", "Loading port", "FX_Chamber", 0.0, 0.0, 0.0, 0.07, "", "", 0, -90, 0, 55},
    {4, "grip", "support grip", "Support grip", "Holder_L", 0.0, 0.0, 0.0, 0.08, "", "", 0},
    {4, "drum", "cylinder", "Cylinder", "np:drum", 0.0, 0.0, 0.0, 0.06, "drum-swing", "Cylinder swing", 0},
    {5, "front", "fore-end", "Fore-end", "np:foreend", 0.0, 0.0, 0.0, 0.09, "", "", 0, 40, 25, -65},
    {5, "lever", "lever", "Lever", "np:lever", 0.0, 0.0, 0.0, 0.07, "lever-rack", "Lever", 0, -90, 0, 55},
    {5, "port", "loading gate", "Loading gate", "np:gate", 0.0, 0.0, 0.0, 0.06, "", "", 0, -10, 35, 0},
    {6, "front", "foregrip", "Foregrip", "np:foregrip", 0.0, 0.0, 0.0, 0.08, "", "", 0, -10, 35, 0},
    {6, "bolt", "bolt", "Bolt", "np:bolt", 0.0, 0.0, 0.0, 0.06, "bolt-rack", "Bolt rack", 0, -90, 0, 55},
    {6, "mag", "magazine", "Magazine", "np:mag", 0.0, 0.0, 0.0, 0.07, "mag-pull", "Magazine pull", 0, -10, 35, 0},
};
// the rows the game's OWN hand code docks a hand on (rack.cpp, reload.cpp, twohand.cpp + frontgrip.cpp, rhbolt.cpp)
constexpr const char* EVP_ROW_SLIDE = "slide";
constexpr const char* EVP_ROW_MAG = "mag";
constexpr const char* EVP_ROW_FRONT = "front";
constexpr const char* EVP_ROW_BOLT = "bolt";
constexpr const wchar_t* EVP_PROBE_SOCKETS[] = {L"slide_joint", L"magazine_joint", L"FX_muzzle", L"Holder_L", L"bone_forearm", L"bone_lock", L"bone_bolt", L"FX_shell",
                                                L"bone_shell", L"FX_Chamber", L"FX_chamber", L"bone_trigger", L"bone_hammer", L"bone_stock", L"bone_barrel", L"bone_root"};   // written to the log once per gun: where each is, in the gun's axes
// the finger joints, in the app's order (Index 1-3, Middle, Ring, Pinky, Thumb); the bone is <finger>_0<n>_<l|r>_bn
constexpr const char* EVP_FINGERS[] = {"index", "middle", "ring", "pinky", "thumb"};
constexpr int EVP_FINGERS_AGAIN_FRAMES = 72;          // a pose file's joints are written again at least this often (frames), whatever else
constexpr double EVP_OURS_PULL_CM = 4.0;             // a part of a gun of ours pulled by the app goes back this far at the end of its move
constexpr const char* EVP_PULL_WORD = "slide_joint";   // the one game part the app's pull can show: the pistol's slide, open past half (the game draws it in two places only)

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
