// places.h -- THINGS WE PLACE IN THE GAME, FROM A LIST (SH2-185's first piece; SH2-149 the mannequin, SH2-151 the gun).
// Tefa 2026-12-29: "an app that places enemies and items in the game: exact spot, a pose the game already has, facing, what
// wakes it". This is that app's seed: one text file, sh2vr_places.txt, one line per placed thing, `word=value` pairs, `#`
// starts a remark. Design: modding-notes/2026-12-29b; what the look in the running game found: modding-notes/2026-12-29c.
//
//   id=PL-001 what=enemy kind=mannequin where=-10055,30815,106 facing=-90 pose=stand wake=near:PL-002:150,look:2.5,hurt,close:100 keep=killed map=<level> job=SH2-149
//   id=PL-002 what=item  kind=handgun   where=-10050,30670,91  facing=0   pose=lying loaded=7 rounds=0 gone=owned:handgun map=<level> job=SH2-151
//   id=PL-003 what=move  kind=medbox    was=-10038,30717,93 where=-10048,30750,93 facing=-100 map=<level> job=SH2-198
//   id=PL-004 what=remove kind=medbox   was=-10038,30717,93 map=<level> job=SH2-198
//   id=PL-005 what=item  kind=drink     where=-9612,30981.5,70 in=-9612.5,30989,71.4 pose=lying gone=taken map=<level> job=SH2-198
//
// was: for what=move and what=remove, a thing the GAME put there: the place it stands at in the game (places_move.cpp, places_remove.cpp).
// in: the thing lies in the game's own drawer that stands THERE (places_drawer.cpp); where = its place while that drawer is OPEN.
// gone: owned:<item> = not there while James owns one (a gun) | taken = once taken it never lies there again, kept by the save (a drink).
// id: its own series, PL-001 upward, never used twice. A line without an id, with a badly made one, or with one already used
// is REFUSED BY NAME (a log line; tests/places_test.cpp), so nothing sits in the list unnamed (Tefa's rule of 2026-12-25).
// wake: near:<id or me>[:<cm>] (the player near another placed thing, or near this one) | look[:<seconds>[:<degrees>[:<cm>]]] (cm: only
// a look from this near counts; left out = from anywhere) | hurt |
// close[:<cm>] (its own ATTACK RADIUS, Tefa 2026-12-29: inside it the enemy attacks, outside it stays hidden). A number left out
// is the default of settings_places.h; the line's own number rules. The rule itself: wakerule.h.
// Only in The Twisted Nightmare (gameprofile). This header is pure: no game, no UEVR. The live part is places.cpp.
#pragma once

#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string>
#include <vector>

#include "settings_places.h"

namespace sh2vr::places {

bool keep_a_press(bool a_down);   // places_item.cpp, from the pad's poll (any thread): true = this A press takes a gun of ours, the game must not see it

struct Wake {
    enum Kind { NEARBY, LOOK, HURT, CLOSE } kind = HURT;
    std::string of;       // NEARBY (not NEAR: a word of windows.h): the id of the thing the player must come near, or "me"
    double value = 0.0;   // NEARBY / CLOSE: cm; LOOK: seconds
    double degrees = settings::PLACES_LOOK_DEG;   // LOOK: how far the middle of the view may be off its chest
    double within = 0.0;  // LOOK: only from this near, cm; 0 = from anywhere (Tefa, b226: it woke from 7 m, long before he was at the gun)
};

struct Place {
    std::string id, what, kind, pose, map, job, keep, gone;
    double where[3] = {0, 0, 0};
    double was[3] = {0, 0, 0};   // what=move, remove: where the game has it
    double in[3] = {0, 0, 0};    // the game's drawer it lies in
    bool in_drawer = false;
    double facing = 0.0;
    int rounds = 0;   // into the bag with it
    int loaded = 0;   // in the gun itself
    std::vector<Wake> wakes;
    int line = 0;   // its line in the file, for the log
};

struct List {
    std::vector<Place> places;
    std::vector<std::string> refused;   // one plain sentence per refused line, naming the line and the reason
    const Place* find(const std::string& id) const { for (auto& p : places) if (p.id == id) return &p; return nullptr; }
};

struct Command {
    enum Kind { NONE, HERE, HAND, STATUS, RESET, WAKE, HIT, UNKNOWN } kind = NONE;
    std::string id;     // WAKE, HIT: which one
    double value = 0;   // HIT: how many points
    std::string text;   // the line as written, for the log
};

namespace detail {
inline std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}
inline std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out; std::string cur;
    for (char c : s) { if (c == sep) { out.push_back(cur); cur.clear(); } else cur.push_back(c); }
    out.push_back(cur);
    return out;
}
inline bool number(const std::string& s, double& out) {
    const std::string t = trim(s);
    if (t.empty()) return false;
    char* end = nullptr;
    out = std::strtod(t.c_str(), &end);
    return end != nullptr && *end == '\0';
}
// PL- and one to six digits, nothing else
inline bool good_id(const std::string& id) {
    if (id.size() < 4 || id.size() > 9 || id.compare(0, 3, "PL-") != 0) return false;
    for (size_t i = 3; i < id.size(); ++i) if (id[i] < '0' || id[i] > '9') return false;
    return true;
}
inline bool one_of(const std::string& s, std::initializer_list<const char*> words) { for (auto* w : words) if (s == w) return true; return false; }
} // namespace detail

// the words the code knows so far; a word not in these tables refuses the line (so a typing mistake cannot place nothing in silence)
inline bool known_what(const std::string& s) { return detail::one_of(s, {"enemy", "item", "move", "remove"}); }
inline bool known_kind(const std::string& what, const std::string& s) { return what == "enemy" ? detail::one_of(s, {"mannequin"}) : what == "move" || what == "remove" ? detail::one_of(s, {"medbox"}) : detail::one_of(s, {"handgun", "drink"}); }
inline bool known_pose(const std::string& s) { return detail::one_of(s, {"stand", "hide", "lying"}); }

inline bool parse_wake(const std::string& text, std::vector<Wake>& out, std::string& why) {
    for (const std::string& raw : detail::split(text, ',')) {
        const auto part = detail::split(detail::trim(raw), ':');
        Wake w;
        const auto num = [&part](size_t i, double fallback, double& v) { v = fallback; return part.size() <= i || (detail::number(part[i], v) && v > 0); };   // left out = the default
        if (part[0] == "hurt" && part.size() == 1) w.kind = Wake::HURT;
        else if (part[0] == "look" && part.size() <= 4 && num(1, settings::PLACES_LOOK_S, w.value) && num(2, settings::PLACES_LOOK_DEG, w.degrees) && num(3, 0.0, w.within)) w.kind = Wake::LOOK;
        else if (part[0] == "close" && part.size() <= 2 && num(1, settings::PLACES_CLOSE_CM, w.value)) w.kind = Wake::CLOSE;
        else if (part[0] == "near" && (part.size() == 2 || part.size() == 3) && (part[1] == "me" || detail::good_id(part[1])) && num(2, settings::PLACES_NEAR_CM, w.value)) { w.kind = Wake::NEARBY; w.of = part[1]; }
        else { why = "its wake word '" + detail::trim(raw) + "' is not one of near:<id or me>[:<cm>], look[:<seconds>[:<degrees>[:<cm>]]], hurt, close[:<cm>]"; return false; }
        out.push_back(w);
    }
    return true;
}

// the whole file -> the list. Never throws; every line that is not taken is named in `refused`.
inline List parse(const std::string& text) {
    List list;
    int n = 0;
    for (std::string line : detail::split(text, '\n')) {
        ++n;
        if (n == 1 && line.size() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) line.erase(0, 3);
        if (const size_t hash = line.find('#'); hash != std::string::npos) line.erase(hash);
        line = detail::trim(line);
        if (line.empty()) continue;
        Place p; p.line = n;
        std::string why; bool has_where = false, has_was = false;
        std::string word;
        std::vector<std::string> words;
        for (char c : line) { if (c == ' ' || c == '\t') { if (!word.empty()) { words.push_back(word); word.clear(); } } else word.push_back(c); }
        if (!word.empty()) words.push_back(word);
        for (const std::string& w : words) {
            const size_t eq = w.find('=');
            if (eq == std::string::npos || eq == 0) { why = "'" + w + "' is not a word=value pair"; break; }
            const std::string key = w.substr(0, eq), value = w.substr(eq + 1);
            if (key == "id") p.id = value;
            else if (key == "what") p.what = value;
            else if (key == "kind") p.kind = value;
            else if (key == "pose") p.pose = value;
            else if (key == "map") p.map = value;
            else if (key == "job") p.job = value;
            else if (key == "keep") p.keep = value;
            else if (key == "gone") p.gone = value;
            else if (key == "facing") { if (!detail::number(value, p.facing)) { why = "its facing '" + value + "' is not a number"; break; } }
            else if (key == "rounds") { double r = 0; if (!detail::number(value, r) || r < 0 || r > 999) { why = "its rounds '" + value + "' is not a number from 0 to 999"; break; } p.rounds = (int)r; }
            else if (key == "loaded") { double r = 0; if (!detail::number(value, r) || r < 0 || r > 99) { why = "its loaded '" + value + "' is not a number from 0 to 99"; break; } p.loaded = (int)r; }
            else if (key == "was") {
                const auto xyz = detail::split(value, ',');
                if (xyz.size() != 3 || !detail::number(xyz[0], p.was[0]) || !detail::number(xyz[1], p.was[1]) || !detail::number(xyz[2], p.was[2])) { why = "its was '" + value + "' is not three numbers x,y,z"; break; }
                has_was = true;
            }
            else if (key == "in") {
                const auto xyz = detail::split(value, ',');
                if (xyz.size() != 3 || !detail::number(xyz[0], p.in[0]) || !detail::number(xyz[1], p.in[1]) || !detail::number(xyz[2], p.in[2])) { why = "its in '" + value + "' is not three numbers x,y,z"; break; }
                p.in_drawer = true;
            }
            else if (key == "where") {
                const auto xyz = detail::split(value, ',');
                if (xyz.size() != 3 || !detail::number(xyz[0], p.where[0]) || !detail::number(xyz[1], p.where[1]) || !detail::number(xyz[2], p.where[2])) { why = "its where '" + value + "' is not three numbers x,y,z"; break; }
                has_where = true;
            }
            else if (key == "wake") { if (!parse_wake(value, p.wakes, why)) break; }
            else { why = "the word '" + key + "' is not known"; break; }
        }
        const std::string name = p.id.empty() ? "line " + std::to_string(n) : p.id + " (line " + std::to_string(n) + ")";
        if (why.empty()) {
            if (p.id.empty()) why = "it has no id (every placed thing needs its own, PL-001 upward)";
            else if (!detail::good_id(p.id)) why = "its id '" + p.id + "' is not PL- and a number";
            else if (list.find(p.id) != nullptr) why = "the id " + p.id + " is already used by line " + std::to_string(list.find(p.id)->line);
            else if (!known_what(p.what)) why = "its what '" + p.what + "' is not enemy, item, move or remove";
            else if (!known_kind(p.what, p.kind)) why = "the kind '" + p.kind + "' is not known for " + p.what;
            else if (p.what == "remove" && has_where) why = "a remove has no where, only was=x,y,z";
            else if (p.what != "remove" && !has_where) why = "it has no where=x,y,z";
            else if ((p.what == "move" || p.what == "remove") != has_was) why = has_was ? "only a move or a remove has a was=x,y,z" : "a " + p.what + " needs was=x,y,z, where the game has it";
            else if (p.in_drawer && p.what != "item") why = "only an item lies in a drawer";
            else if (!p.pose.empty() && !known_pose(p.pose)) why = "its pose '" + p.pose + "' is not stand, hide or lying";
            else if (!p.keep.empty() && p.keep != "killed") why = "its keep '" + p.keep + "' is not killed";
            else if (!p.gone.empty() && p.gone != "taken" && p.gone.compare(0, 6, "owned:") != 0) why = "its gone '" + p.gone + "' is not taken or owned:<item>";
        }
        if (!why.empty()) { list.refused.push_back(name + " refused: " + why); continue; }
        if (p.what == "remove") for (int i = 0; i < 3; ++i) p.where[i] = p.was[i];   // for "how near is James"
        list.places.push_back(p);
    }
    // a wake that points at a thing the list does not have: that line is taken out too, by name (it could never wake)
    for (size_t i = 0; i < list.places.size();) {
        std::string missing;
        for (const Wake& w : list.places[i].wakes) if (w.kind == Wake::NEARBY && w.of != "me" && list.find(w.of) == nullptr) missing = w.of;
        if (missing.empty()) { ++i; continue; }
        list.refused.push_back(list.places[i].id + " (line " + std::to_string(list.places[i].line) + ") refused: its wake names " + missing + ", which is not in the list");
        list.places.erase(list.places.begin() + (long long)i);
        i = 0;   // another line may have pointed at this one
    }
    return list;
}

// one dev command, the first line of sh2vr_placecmd.txt: here | hand | status | reset | wake <id> | hit <id> <points>
inline Command parse_command(const std::string& text) {
    Command c;
    c.text = detail::trim(detail::split(text, '\n')[0]);
    if (c.text.empty()) return c;
    std::vector<std::string> w;
    for (const std::string& s : detail::split(c.text, ' ')) if (!detail::trim(s).empty()) w.push_back(detail::trim(s));
    c.kind = Command::UNKNOWN;
    if (w.size() == 1 && w[0] == "here") c.kind = Command::HERE;
    else if (w.size() == 1 && w[0] == "hand") c.kind = Command::HAND;
    else if (w.size() == 1 && w[0] == "status") c.kind = Command::STATUS;
    else if (w.size() == 1 && w[0] == "reset") c.kind = Command::RESET;
    else if (w.size() == 2 && w[0] == "wake" && detail::good_id(w[1])) { c.kind = Command::WAKE; c.id = w[1]; }
    else if (w.size() == 3 && w[0] == "hit" && detail::good_id(w[1]) && detail::number(w[2], c.value) && c.value > 0) { c.kind = Command::HIT; c.id = w[1]; }
    return c;
}

// one line of the list as text again (status, and the `here` command's ready pair)
inline std::string where_text(double x, double y, double z, double yaw) {
    char b[160];
    std::snprintf(b, sizeof b, "where=%.0f,%.0f,%.0f facing=%.0f", x, y, z, yaw);
    return b;
}

void tick(float delta);   // places.cpp: the list read (again when the file changes), the dev commands, the placing

} // namespace sh2vr::places
