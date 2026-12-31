// places.cpp -- the list of placed things, live: read at the start and again whenever the file changes, the dev commands, and
// the tick of what is placed (places_enemy.cpp, places_item.cpp) and of what wakes it (places_wake.cpp). See places.h. Only in The Twisted
// Nightmare: in Vanilla this file reads nothing, logs nothing and makes nothing.
//
// Which step runs last (PROTOCOL 11): the placing runs after the load screen is down; the wake checks only read.
// Nothing of ours writes to a figure after it woke: from then on it is the game's.
#include "places.h"

#include <windows.h>

#include <map>
#include <cmath>
#include <fstream>
#include <iterator>

#include "common.h"
#include "controllers.h"
#include "fileseen.h"
#include "gameprofile.h"
#include "gun.h"
#include "places_internal.h"
#include "settings.h"
#include "settings_places.h"
#include "ue.h"
#include "wakerule.h"

namespace sh2vr::places {

namespace {
List g_list;
std::wstring g_list_path;                 // the file the list was last read from ("" = none found)
unsigned long long g_list_time = 0;
bool g_list_looked = false;
FileSeen g_cmd_seen;
float g_since = 1e9f;                     // the first tick looks at once
int g_said = 0;

std::wstring folder() { return appdata_dir() + L"\\" + settings::PROFILE_DIR; }

bool written(const std::wstring& p, unsigned long long& when) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a) == 0) return false;
    when = ((unsigned long long)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime;
    return true;
}

std::string text_of(const std::wstring& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}

std::string narrow_path(const std::wstring& w) { std::string s; for (wchar_t c : w) s.push_back(c < 128 ? (char)c : '?'); return s; }

// the profile's own file wins (for trying things out); else the one shipped in the data folder
void read_list_if_changed() {
    const std::wstring own = folder() + L"\\" + settings::PLACES_LIST_FILE;
    const std::wstring shipped = folder() + L"\\" + settings::PARAMS_SUBDIR + L"\\" + settings::PLACES_LIST_FILE;
    unsigned long long when = 0;
    std::wstring path;
    if (written(own, when)) path = own;
    else if (written(shipped, when)) path = shipped;
    if (g_list_looked && path == g_list_path && when == g_list_time) return;
    const bool first = !g_list_looked;
    g_list_looked = true; g_list_path = path; g_list_time = when;
    if (path.empty()) {
        if (!g_list.places.empty() || first) LOGI("%s places: no %s in the profile or its data folder: nothing is placed", TAG, narrow_path(settings::PLACES_LIST_FILE).c_str());
        g_list = List{};
        enemy::list_changed(g_list);
        item::list_changed(g_list);
        move::list_changed(g_list);
        remove::list_changed(g_list);
        return;
    }
    g_list = parse(text_of(path));
    std::string ids;
    for (const auto& p : g_list.places) ids += (ids.empty() ? "" : ", ") + p.id + " " + p.what + " " + p.kind;
    LOGI("%s places: the list read %s (%s): %d line(s) taken%s%s, %d refused", TAG, first ? "at the start" : "AGAIN, the file changed", path == own ? "the profile's own file" : "the shipped one",
         (int)g_list.places.size(), ids.empty() ? "" : ": ", ids.c_str(), (int)g_list.refused.size());
    for (const auto& r : g_list.refused) LOGW("%s places: %s", TAG, r.c_str());   // every refusal, always: nothing is dropped in silence
    enemy::list_changed(g_list);
    item::list_changed(g_list);
    move::list_changed(g_list);
    remove::list_changed(g_list);
}

void run(const Command& c) {
    API::UObject* pawn = gun::pawn();
    switch (c.kind) {
    case Command::NONE: return;
    case Command::UNKNOWN:
        LOGW("%s places: the command '%s' is not one of here | hand | status | reset | wake <id> | hit <id> <points>", TAG, c.text.c_str());
        return;
    case Command::HERE: {
        ue::Vec3 at{}; ue::Rot r{};
        if (pawn == nullptr || !ue::call_ret(pawn, L"K2_GetActorLocation", {}, at) || !ue::call_ret(pawn, L"K2_GetActorRotation", {}, r)) { LOGW("%s places: here: James is not there", TAG); return; }
        LOGI("%s places: here: %s   (James; his feet are about 90 below)", TAG, where_text(at.x, at.y, at.z, r.yaw).c_str());
        return;
    }
    case Command::HAND: {
        ue::Vec3 at{}; ue::Rot r{};
        if (!gun::controller(controllers::RIGHT, at, r)) { LOGW("%s places: hand: the right hand is not there", TAG); return; }
        LOGI("%s places: hand: %s   (the right hand)", TAG, where_text(at.x, at.y, at.z, r.yaw).c_str());
        return;
    }
    case Command::STATUS:
        LOGI("%s places: status: %d line(s) in the list, %d refused, James %s", TAG, (int)g_list.places.size(), (int)g_list.refused.size(), pawn != nullptr ? "in play" : "not there");
        for (const auto& p : g_list.places) {
            const std::string s = p.what == "enemy" ? enemy::status(p) : p.what == "move" ? move::status(p) : p.what == "remove" ? remove::status(p) : item::status(p);
            LOGI("%s places: status: %s %s %s at %.0f %.0f %.0f facing %.0f: %s", TAG, p.id.c_str(), p.what.c_str(), p.kind.c_str(), p.where[0], p.where[1], p.where[2], p.facing, s.c_str());
        }
        return;
    case Command::RESET:
        LOGI("%s places: reset: everything of ours goes and is placed again from the list", TAG);
        enemy::reset();
        item::reset();
        return;
    case Command::WAKE:
    case Command::HIT: {
        const Place* p = g_list.find(c.id);
        if (p == nullptr) { LOGW("%s places: %s: %s is not in the list", TAG, c.text.c_str(), c.id.c_str()); return; }
        if (p->what != "enemy") { LOGW("%s places: %s: %s is no enemy", TAG, c.text.c_str(), c.id.c_str()); return; }
        if (c.kind == Command::HIT) { enemy::hit(*p, (float)c.value); return; }
        enemy::wake(*p, "the dev command");
        return;
    }
    }
}
} // namespace

bool say() { return g_said < settings::PLACES_LOG_MAX && ++g_said; }

// Asked every half second for every line of the list while James is near its place. Until b232 by a search through every object of the
// game by name: 45 ms for each line whenever the answer was no: 180 ms, twice a second, outside the house (Tefa 2026-12-31, "a tick of stopping").
bool level_loaded(const std::string& map) {
    if (map.empty()) return true;
    static std::map<std::string, API::FName> names;   // a name of the game's is made once
    auto it = names.find(map);
    if (it == names.end()) it = names.emplace(map, ue::name(std::wstring(map.begin(), map.end()))).first;
    return ue::level_in_world(it->second);
}

double cm_from(const ue::Vec3& at, const Place& p) { return std::sqrt((at.x - p.where[0]) * (at.x - p.where[0]) + (at.y - p.where[1]) * (at.y - p.where[1]) + (at.z - p.where[2]) * (at.z - p.where[2])); }

void tick(float delta) {
    if (gameprofile::vanilla()) return;   // SH2-146: Vanilla has nothing of ours in the game's content
    g_since += delta;
    if (g_since >= settings::PLACES_FILE_CHECK_S) {
        g_since = 0.0f;
        read_list_if_changed();
        const std::wstring cmd = folder() + L"\\" + settings::PLACES_CMD_FILE;
        unsigned long long when = 0;
        const bool there = written(cmd, when);
        if (g_cmd_seen.changed(there, when)) run(parse_command(text_of(cmd)));   // a command left from an earlier run is not run (F-606)
    }
    enemy::tick(delta, g_list);
    item::tick(delta, g_list);
    move::tick(delta, g_list);
    remove::tick(delta, g_list);
    wake::tick(delta, g_list);   // last: it reads what the two above left, and only wakes
}

} // namespace sh2vr::places
