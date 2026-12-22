// evplink.cpp -- see evplink.h.
#include "evplink.h"

#include <windows.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>

extern "C" {
#include "gamebridge/bridge.h"
}

#include "common.h"
#include "gun.h"
#include "ik.h"
#include "keyfile.h"
#include "settings_evp.h"
#include "ue.h"

namespace sh2vr::evplink {

namespace {

constexpr size_t FILE_MAX = 64u * 1024u;

struct Pose { float p[3] = {0, 0, 0}; float q[4] = {0, 0, 0, 1}; bool ok = false; };
struct Snapshot { Pose head, left, right; int gun = 0; bool play = false, hands = false; };

std::mutex g_lock;                 // guards g_snap and g_tabs
Snapshot g_snap;
std::string g_tabs = "\"freeze\"";   // Hand Freeze is an OpenXR layer: it needs nothing from the game
std::atomic<bool> g_on{false}, g_app{false}, g_fly{false};
std::atomic<unsigned> g_states{0};         // state files written so far
// what the bridge shows (the pipe thread reads them in place)
int32_t g_var_on = 0, g_var_app = 0, g_var_fly = 0, g_var_gun = 0, g_var_states = 0;
char g_text[160] = "not started";

float g_sample_in = 0.0f, g_gun_in = 0.0f;
int g_gun = 0;
bool g_app_was = false, g_fly_was = false;
int g_gun_logged = -1;

std::wstring data_dir() {   // <the game program's folder>\evp\ , made when missing
    wchar_t exe[MAX_PATH];
    const DWORD n = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir(exe, n);
    dir = dir.substr(0, dir.find_last_of(L"\\/") + 1) + settings::EVP_FOLDER + L"\\";
    CreateDirectoryW(dir.c_str(), nullptr);   // already there is fine
    return dir;
}

void write_whole(const std::wstring& file, const std::string& text) {
    const std::wstring tmp = file + L".game.tmp";
    FILE* f = nullptr;
    if (_wfopen_s(&f, tmp.c_str(), L"wb") != 0 || f == nullptr) return;
    std::fwrite(text.data(), 1, text.size(), f);
    std::fclose(f);
    MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING);
}

// the file's age in ms (~0 when missing) and its text
unsigned long long read_said(const std::wstring& file, std::string& out) {
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (!GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &fa)) return ~0ull;
    FILETIME now_ft;
    GetSystemTimeAsFileTime(&now_ft);
    const unsigned long long now = ((unsigned long long)now_ft.dwHighDateTime << 32) | now_ft.dwLowDateTime;
    const unsigned long long wrote = ((unsigned long long)fa.ftLastWriteTime.dwHighDateTime << 32) | fa.ftLastWriteTime.dwLowDateTime;
    out.clear();
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h != INVALID_HANDLE_VALUE) {   // the app rewrites it in place: share everything, so neither side is ever refused
        char buf[4096];
        DWORD got = 0;
        while (ReadFile(h, buf, sizeof buf, &got, nullptr) && got > 0 && out.size() < FILE_MAX) out.append(buf, got);
        CloseHandle(h);
    }
    return now > wrote ? (now - wrote) / 10000ull : 0ull;
}

bool find_bool(const std::string& s, const char* key, bool& out) {   // "key": true / false in a flat JSON object
    const std::string want = std::string("\"") + key + "\"";
    const size_t at = s.find(want);
    if (at == std::string::npos) return false;
    size_t i = s.find(':', at + want.size());
    if (i == std::string::npos) return false;
    ++i;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i;
    if (s.compare(i, 4, "true") == 0) { out = true; return true; }
    if (s.compare(i, 5, "false") == 0) { out = false; return true; }
    return false;
}

std::string seven(const char* key, const Pose& p) {
    char s[200];
    std::snprintf(s, sizeof s, "\"%s\":[%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f],", key, p.p[0], p.p[1], p.p[2], p.q[0], p.q[1], p.q[2], p.q[3]);
    return s;
}

void write_state(const std::wstring& file, bool fly_now) {
    Snapshot s;
    std::string tabs;
    { std::lock_guard<std::mutex> g(g_lock); s = g_snap; tabs = g_tabs; }
    char head[500];
    std::snprintf(head, sizeof head,
                  "{\"game\":\"%s\",\"tabs\":[%s],\"gun\":%d,\"gunname\":\"%s\",\"play\":%s,"
                  "\"puppet\":false,\"fly\":%s,\"hands\":%s,\"lg\":false,\"step\":0,\"steps\":0,\"mag\":0,\"zone\":\"\",",
                  settings::EVP_GAME, tabs.c_str(), s.gun, settings::EVP_GUN_NAMES[s.gun], s.play ? "true" : "false", fly_now ? "true" : "false", s.hands ? "true" : "false");
    // THE PLACES, in the ROOM (UEVR's tracking space = the headset runtime's own: metres, +Y up): the app maps its
    // world to the room from cam_w against hmd_room; both the same head = the map is the room. The gun hangs on the
    // right hand, so the right controller is the weapon's place for now.
    std::string places;
    if (s.head.ok) places += seven("cam_w", s.head) + seven("hmd_room", s.head);
    if (s.right.ok) places += seven("gun_w", s.right) + seven("rhand_w", s.right);
    if (s.left.ok) places += seven("lhand_w", s.left);
    write_whole(file, std::string(head) + places + "\"zones\":[]}\n");
    g_states.fetch_add(1);
}

void file_thread() {
    const std::wstring dir = data_dir(), said = dir + settings::EVP_SAID_FILE, state = dir + settings::EVP_STATE_FILE;
    std::string text;
    for (unsigned long long look = 0;; ++look) {
        std::this_thread::sleep_for(std::chrono::milliseconds(settings::EVP_POLL_MS));
        const unsigned long long age = read_said(said, text);
        const bool app = age <= settings::EVP_STALE_MS;
        // the app rewrites the file in place: a look that catches it empty must not read as "fly off" for 50 ms
        bool f = g_fly.load();
        if (app) find_bool(text, "fly", f);
        const bool fly_now = app && f;
        g_app = app; g_fly = fly_now;
        if (app && look % settings::EVP_STATE_EVERY == 0) write_state(state, fly_now);
        std::snprintf(g_text, sizeof g_text, "evp.json %s, fly %s, %u state files written",
                      age == ~0ull ? "not there" : app ? "fresh (the app is there)" : "old (the app is gone)", fly_now ? "on" : "off", g_states.load());
    }
}

Pose pose_of(bool grip, UEVR_TrackedDeviceIndex index) {
    Pose out;
    const auto* vr = API::get()->param()->vr;
    if (vr == nullptr) return out;
    UEVR_Vector3f p{};
    UEVR_Quaternionf q{0, 0, 0, 1};
    if (grip) vr->get_grip_pose(index, &p, &q); else vr->get_pose(index, &p, &q);
    out.p[0] = p.x; out.p[1] = p.y; out.p[2] = p.z;
    out.q[0] = q.x; out.q[1] = q.y; out.q[2] = q.z; out.q[3] = q.w;
    out.ok = true;
    for (float v : out.p) if (!std::isfinite(v)) out.ok = false;   // a pose that is not a number would make the state file unreadable
    for (float v : out.q) if (!std::isfinite(v)) out.ok = false;
    return out;
}

int gun_number() {   // 0 none (or a melee weapon), 1 pistol, 2 shotgun, 3 rifle: by the weapon's class name
    API::UObject* w = gun::equipped();
    if (w == nullptr) return 0;
    const std::string cls = ue::name_of((API::UObject*)w->get_class());
    for (int i = 0; i < 3; ++i) if (cls.find(settings::EVP_GUN_WORDS[i]) != std::string::npos) return i + 1;
    return 0;
}

} // namespace

bool on() { return g_on.load(); }
bool app_there() { return g_app.load(); }
bool fly() { return g_fly.load(); }
void add_tab(const char* key) {
    std::lock_guard<std::mutex> g(g_lock);
    g_tabs += std::string(",\"") + key + "\"";
}

void start() {
    static bool done = false;
    if (done) return;
    done = true;
    if (keyfile::exists(settings::EVP_OFF_FILE)) { LOGI("%s evp: switched off by sh2vr_noevp.txt in the profile: no link, no bridge", TAG); return; }
    g_on = true; g_var_on = 1;
    bridge_var("evp.on", BRIDGE_I32, &g_var_on, 0, "1 = the link to Enhanced VR Presence runs (evp\\evp.json in, evp_state.json out)");
    bridge_var("evp.app", BRIDGE_I32, &g_var_app, 0, "1 = the app is there (its evp.json is fresh)");
    bridge_var("evp.fly", BRIDGE_I32, &g_var_fly, 0, "1 = the app says the camera flies");
    bridge_var("evp.gun", BRIDGE_I32, &g_var_gun, 0, "the gun in hand as the app is told: 0 none, 1 pistol, 2 shotgun, 3 rifle");
    bridge_var("evp.states", BRIDGE_I32, &g_var_states, 0, "state files written since the game started (none while the app is closed)");
    bridge_var_str("evp.text", g_text, sizeof g_text, 0, "the link as last seen");
    std::thread(file_thread).detach();
    LOGI("%s evp: the link is started: the folder `evp` beside the game's program, evp.json read every %d ms, evp_state.json written only while the app is there", TAG, settings::EVP_POLL_MS);
}

void tick(float delta) {
    if (!g_on.load()) return;
    const bool app = g_app.load(), fly_now = g_fly.load();
    g_var_app = app ? 1 : 0; g_var_fly = fly_now ? 1 : 0; g_var_states = (int32_t)g_states.load();
    if (app != g_app_was) { g_app_was = app; LOGI("%s evp: Enhanced VR Presence %s", TAG, app ? "is THERE (its evp.json is fresh): the state file is written" : "is gone: nothing is written"); }
    if (fly_now != g_fly_was) { g_fly_was = fly_now; LOGI("%s evp: the app says fly %s (not acted on in this build)", TAG, fly_now ? "ON" : "off"); }
    if (!app) return;   // nobody reads it: ask the game nothing

    g_gun_in -= delta;
    if (g_gun_in <= 0.0f) {
        g_gun_in = settings::EVP_GUN_S;
        g_gun = gun_number();
        g_var_gun = g_gun;
        if (g_gun != g_gun_logged) { g_gun_logged = g_gun; LOGI("%s evp: the gun in hand for the app: %d (%s)", TAG, g_gun, g_gun == 0 ? "none" : settings::EVP_GUN_NAMES[g_gun]); }
    }
    g_sample_in -= delta;
    if (g_sample_in > 0.0f) return;
    g_sample_in = settings::EVP_SAMPLE_S;
    Snapshot s;
    s.gun = g_gun;
    s.play = gun::pawn() != nullptr;
    s.hands = ik::exists();
    if (gun::hmd_active()) {
        s.head = pose_of(false, API::VR::get_hmd_index());
        s.left = pose_of(true, API::VR::get_left_controller_index());
        s.right = pose_of(true, API::VR::get_right_controller_index());
    }
    std::lock_guard<std::mutex> g(g_lock);
    g_snap = s;
}

} // namespace sh2vr::evplink
