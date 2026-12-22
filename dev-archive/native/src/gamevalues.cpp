// gamevalues.cpp -- see gamevalues.h.
#include "gamevalues.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <string>

extern "C" {
#include "gamebridge/bridge.h"
}

#include "common.h"
#include "evplink.h"
#include "holsterfile.h"
#include "keyfile.h"
#include "settings.h"
#include "settings_evp.h"

namespace sh2vr::gamevalues {

namespace {

constexpr int LINE_MAX_NUMBERS = 3;   // no key has more numbers on its line
constexpr double CM = 0.01;           // a file number in cm, handed out in metres
constexpr double PLAIN = 1.0;
constexpr int SWITCH = -1;            // Value::index of a key's on / off switch

// One registered value: number `index` of `count` on the line `key` of `file`, times `scale`, kept inside lo..hi
// (the file's own units, the same ends its owner accepts: a number outside them would make the owner drop the line).
// index SWITCH = the line's on / off (`key ...` against `#key ...`). `starts_off`: a key the file does not have yet is
// written OFF when one of its numbers is set (the head anchor: moving a slider must not switch it on).
struct Value {
    const char* name; const wchar_t* file; const char* key; int index, count; double scale, lo, hi;
    double fallback[LINE_MAX_NUMBERS]; bool starts_off; const char* help;
};

constexpr const wchar_t* ARMS = settings::ARMS_FILE;
#define HEADANCHOR "headanchor",
Value VALUES[] = {
    // the head anchor's numbers when the file has none are the ones proven on the robot (modding-notes 2026-12-22c section 3)
    {"arms.headanchor_on", ARMS, "headanchor", SWITCH, 3, PLAIN, 0, 1, {22, 8, 0.2}, true,
     "the shoulders under the headset: 1 = the arms hang from under the headset, 0 = from James's body as before [switch] [kept]"},
    {"arms.headanchor_down", ARMS, "headanchor", 0, 3, CM, 0, 60, {22, 8, 0.2}, true,
     "shoulders below the headset: how far under the headset the shoulders hang [m 0..0.6] [kept]"},
    {"arms.headanchor_back", ARMS, "headanchor", 1, 3, CM, -20, 30, {22, 8, 0.2}, true,
     "shoulders behind the headset: how far behind the headset the shoulders hang (negative = in front) [m -0.2..0.3] [kept]"},
    {"arms.headanchor_follow", ARMS, "headanchor", 2, 3, PLAIN, 0.01, 1, {22, 8, 0.2}, true,
     "shoulders follow the head's turn: the share of the head's left / right turn the body takes each tick, 0.01 slow .. 1 at once [kept]"},
    {"arms.stretch", ARMS, "stretch", 0, 1, CM, 0, settings::ARMS_STRETCH_CEILING_CM, {0}, false,
     "the arm's stretch: the arm lengthens by up to this much when the controller is out of reach, 0 = off [m 0..0.6] [kept]"},
    {"arms.probe", ARMS, "probe", 0, 1, PLAIN, 0, 600, {0}, false,
     "the measuring lines: seconds between the log's `arms:` lines (where the shoulders sit, how far each hand is off), 0 = off [kept]"},
    {"arms.jacket_bend", ARMS, "jacket", 0, 3, PLAIN, 0, 1, {0, 0, 0}, false,
     "the cuff's share of the bend: how much of the hand's bend the jacket's cuff takes, 0..1 [kept]"},
    {"arms.jacket_roll", ARMS, "jacket", 1, 3, PLAIN, 0, 1, {0, 0, 0}, false,
     "the cuff's share of the roll: how much of the hand's roll the jacket's cuff takes, 0..1 [kept]"},
    {"arms.jacket_back", ARMS, "jacket", 2, 3, CM, 0, settings::ARMS_JACKET_BACK_MAX_CM, {0, 0, 0}, false,
     "the cuff slips back: how far the cuff slides up the forearm as the wrist bends [m 0..0.08] [kept]"},
    {"arms.elbow", ARMS, "elbow", 0, 1, PLAIN, -1, 1, {-1}, false,
     "the elbow's steer: how much the controller's own turn steers the elbow, 0..1; -1 = the profile's own number [kept]"},
};

// ---- the body spots (sh2vr_holsters.txt, holsterfile.h): built from settings.h's table, three places a spot ----
// Enhanced VR Presence's Holsters tab makes a row per holster.<spot>_right it finds, with its _up and _fwd, and uses
// holster.enter as the one reach of every spot; a spot's plain name is its sentence up to the colon.
constexpr int SPOTS = settings::HOLSTER_SPOT_COUNT;
constexpr const char* SPOT_HOLDS[SPOTS] = {"the pistol", "the shotgun", "the rifle", "the healing item", "the melee weapon"};   // HOLSTER_SPOTS' order
struct SpotText { char name[3][48]; char help[3][200]; char dist_name[48]; char dist_help[160]; };
SpotText g_spot_text[SPOTS];
Value g_spot_values[SPOTS * 3];
Value g_reach_values[2] = {
    {"holster.enter", settings::HOLSTERS_FILE, settings::HOLSTER_REACH_KEY, 0, 2, CM, settings::HOLSTER_REACH_LO_CM, settings::HOLSTER_REACH_HI_CM,
     {settings::HOLSTER_ENTER_CM, settings::HOLSTER_LEAVE_CM}, false,
     "the reach in: the hand counts as in a body spot within this distance of it [m 0.05..0.4] [kept]"},
    {"holster.leave", settings::HOLSTERS_FILE, settings::HOLSTER_REACH_KEY, 1, 2, CM, settings::HOLSTER_REACH_LO_CM + settings::HOLSTER_LEAVE_GAP_CM, settings::HOLSTER_REACH_HI_CM + settings::HOLSTER_LEAVE_GAP_CM,
     {settings::HOLSTER_ENTER_CM, settings::HOLSTER_LEAVE_CM}, false,
     "the reach out: a hand in a body spot counts as out of it past this distance (kept at least 2 cm wider than the reach in) [m 0.07..0.42] [kept]"},
};

void get_dist(char* out, size_t room, void* ctx) {   // the right hand's distance to a spot, metres; -1 = not measured
    const double cm = holsterfile::dist_cm((int)(intptr_t)ctx);
    std::snprintf(out, room, "%g", cm < 0 ? -1.0 : std::round(cm * 10.0) / 1000.0);
}

void make_spot_values() {
    static const char* AXIS[3] = {"right", "up", "fwd"};
    static const char* SAYS[3] = {"metres to the right of the head (left is negative), turned with the head's left / right only",
                                  "metres above the head (negative = below it)", "metres in front of the head (negative = behind it)"};
    static const double LO[3] = {settings::HOLSTER_RIGHT_LO_CM, settings::HOLSTER_UP_LO_CM, settings::HOLSTER_FWD_LO_CM};
    static const double HI[3] = {settings::HOLSTER_RIGHT_HI_CM, settings::HOLSTER_UP_HI_CM, settings::HOLSTER_FWD_HI_CM};
    for (int i = 0; i < SPOTS; ++i) {
        const settings::HolsterSpot& t = settings::HOLSTER_SPOTS[i];
        const std::string plain = narrow(t.name);
        SpotText& x = g_spot_text[i];
        for (int a = 0; a < 3; ++a) {
            std::snprintf(x.name[a], sizeof x.name[a], "holster.%s_%s", settings::HOLSTER_KEYS[i], AXIS[a]);
            std::snprintf(x.help[a], sizeof x.help[a], "the %s (%s): %s [m %g..%g] [kept]", plain.c_str(), SPOT_HOLDS[i], SAYS[a], LO[a] * CM, HI[a] * CM);
            g_spot_values[i * 3 + a] = Value{x.name[a], settings::HOLSTERS_FILE, settings::HOLSTER_KEYS[i], a, 3, CM, LO[a], HI[a], {t.right_cm, t.up_cm, t.forward_cm}, false, x.help[a]};
        }
        std::snprintf(x.dist_name, sizeof x.dist_name, "holster.%s_dist", settings::HOLSTER_KEYS[i]);
        std::snprintf(x.dist_help, sizeof x.dist_help, "the %s: how far the right hand is from this spot now, metres (-1 = not measured yet)", plain.c_str());
    }
}

// the key's line as the file has it, missing numbers from the value's fallback
keyfile_text::Found line_of(const Value& v, double n[LINE_MAX_NUMBERS]) {
    for (int i = 0; i < LINE_MAX_NUMBERS; ++i) n[i] = v.fallback[i];
    return keyfile::read(v.file, v.key, n, v.count);
}

// Is the key ON as its owner reads it? The owner drops a line that is short or has a number outside its ends
// (arms.cpp), so such a line is "off" here too, whatever it looks like.
bool line_is_on(const Value& v, const keyfile_text::Found& f, const double n[LINE_MAX_NUMBERS]) {
    if (!f.there || f.off || f.count < v.count) return false;
    for (const Value& o : VALUES)
        if (o.file == v.file && o.key == v.key && o.index != SWITCH && (n[o.index] < o.lo || n[o.index] > o.hi)) return false;
    return true;
}

void get_value(char* out, size_t room, void* ctx) {
    const Value& v = *static_cast<const Value*>(ctx);
    double n[LINE_MAX_NUMBERS];
    const keyfile_text::Found f = line_of(v, n);
    if (v.index == SWITCH) { std::snprintf(out, room, "%d", line_is_on(v, f, n) ? 1 : 0); return; }
    std::snprintf(out, room, "%g", std::clamp(n[v.index], v.lo, v.hi) * v.scale);
}

int set_value(const char* text, void* ctx) {
    const Value& v = *static_cast<const Value*>(ctx);
    char* end = nullptr;
    const double x = std::strtod(text, &end);
    if (end == text || !std::isfinite(x)) return -1;
    double n[LINE_MAX_NUMBERS];
    const keyfile_text::Found f = line_of(v, n);
    bool off = v.starts_off && !line_is_on(v, f, n);   // only a key with a switch of its own can be off
    if (v.index == SWITCH) off = x < 0.5;
    else n[v.index] = std::clamp(x / v.scale, v.lo, v.hi);
    for (const Value& o : VALUES)   // every number of the line inside its owner's ends, so the owner never drops the line
        if (o.file == v.file && o.key == v.key && o.index != SWITCH) n[o.index] = std::clamp(n[o.index], o.lo, o.hi);
    if (v.key == settings::HOLSTER_REACH_KEY) n[1] = std::max(n[1], n[0] + settings::HOLSTER_LEAVE_GAP_CM);   // the way out stays wider than the way in, in the file as in the game
    return keyfile::write(v.file, v.key, n, v.count, off) ? 0 : -1;
}

char g_series[32] = "";

} // namespace

void start() {
    static bool done = false;
    if (done || !evplink::on()) return;   // the same off switch as the link (sh2vr_noevp.txt)
    done = true;
    for (Value& v : VALUES) bridge_var_fn(v.name, get_value, set_value, &v, v.help);
    make_spot_values();
    for (Value& v : g_spot_values) bridge_var_fn(v.name, get_value, set_value, &v, v.help);
    for (Value& v : g_reach_values) bridge_var_fn(v.name, get_value, set_value, &v, v.help);
    for (int i = 0; i < SPOTS; ++i) bridge_var_fn(g_spot_text[i].dist_name, get_dist, nullptr, (void*)(intptr_t)i, g_spot_text[i].dist_help);
    std::snprintf(g_series, sizeof g_series, "%s", settings::BRIDGE_SERIES);
    bridge_var_str("mod.series", g_series, sizeof g_series, 0, "which sh2vr this is");
    const bool up = bridge_start(settings::BRIDGE_HOST, settings::BRIDGE_SERIES) != 0;
    if (up) { evplink::add_tab("game"); evplink::add_tab("holsters"); }
    LOGI("%s gamevalues: the MCP Game Bridge %s, %d values (each a number in a switch file of the profile)", TAG,
         up ? "answers on its pipe" : "did NOT start", (int)(sizeof VALUES / sizeof VALUES[0]) + SPOTS * 4 + 2);
}

} // namespace sh2vr::gamevalues
