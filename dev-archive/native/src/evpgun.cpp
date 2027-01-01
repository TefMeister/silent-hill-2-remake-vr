// evpgun.cpp -- see evpgame.h: the gun in hand for Enhanced VR Presence's shared half (SH2-105, 2027-01-01).
// Nothing of the game is changed here but the app's own pull of a part (gun_pull), and that only while the app pulls.
#include "evpgame.h"

#include <cstring>
#include <map>

#include "ammo.h"
#include "gun.h"
#include "ikmath.h"
#include "newgun.h"
#include "rack.h"
#include "reload.h"
#include "rhbolt.h"
#include "settings.h"
#include "settings_evp.h"
#include "twohand.h"

namespace sh2vr::evpgame {

using namespace sh2vr::ikmath;
using ue::Quat;
using ue::Transform;
using ue::Vec3;

namespace {

constexpr int GUNS = (int)(sizeof(settings::EVP_GUNS) / sizeof(settings::EVP_GUNS[0]));
const char OURS[] = "np:";   // a row's part with this in front is a named part of a gun of ours

GunNow g_gun;
float g_gun_in = 0.0f, g_scale_in = 0.0f;
double g_scale = 1.0;
API::UObject* g_tabled = nullptr;             // the gun actor whose table is in the log
API::UObject* g_barrel_of = nullptr;          // the gun actor g_barrel was read from
Vec3 g_barrel{0, 1, 0};                       // its barrel in its mesh's own frame
struct PartNow { bool ok = false; evph::Pose pose; };
std::map<std::string, PartNow> g_parts;      // this tick's answers (a part is asked several times a tick)
std::map<std::string, bool> g_has;           // this gun's mesh has that socket (asked once per gun)
std::string g_pull;                          // the part the app pulls now
bool g_pull_on = false, g_open_by_us = false;
double g_pulled = 0.0;

unsigned number_of(API::UObject* w) {
    if (w == nullptr) return 0;
    const char* ours = newgun::in_hand() ? newgun::name_in_hand() : "";
    if (ours[0] != 0)
        for (int i = 0; i < GUNS; ++i) if (std::strcmp(settings::EVP_GUNS[i].ours, ours) == 0) return (unsigned)(i + 1);
    const std::string cls = ue::name_of((API::UObject*)w->get_class());
    for (int i = 0; i < GUNS; ++i) if (settings::EVP_GUNS[i].class_word[0] != 0 && cls.find(settings::EVP_GUNS[i].class_word) != std::string::npos) return (unsigned)(i + 1);
    return 0;
}

bool has_socket(const std::string& part) {
    auto it = g_has.find(part);
    if (it != g_has.end()) return it->second;
    bool has = false;
    ue::call_ret(g_gun.mesh, L"DoesSocketExist", {ue::name(std::wstring(part.begin(), part.end()))}, has);
    g_has[part] = has;
    return has;
}

// a part's place in the world now (cm), by the row's own word for it
bool part_world(const std::string& part, Vec3& out) {
    if (part.rfind(OURS, 0) == 0) return newgun::in_hand() && newgun::part_place(newgun::name_in_hand(), part.c_str() + sizeof(OURS) - 1, out);
    return has_socket(part) && gun::socket_loc(g_gun.mesh, std::wstring(part.begin(), part.end()), out);
}

// once per gun: where every socket worth a row is, in the gun's own axes, and each row's part. The numbers a row's first
// place is set from (settings_evp.h EVP_ROWS), and the proof of the axes: the muzzle must read "forward".
void table() {
    std::string line;
    char s[160];
    for (const wchar_t* w : settings::EVP_PROBE_SOCKETS) {
        const std::string name = narrow(w);
        Vec3 at;
        if (!part_world(name, at)) continue;
        const evph::Vec3 g = world_to_gun(at);
        std::snprintf(s, sizeof s, "%s%s %.1f left / %.1f up / %.1f forward", line.empty() ? "" : "; ", name.c_str(), g.x * 100, g.y * 100, g.z * 100);
        line += s;
    }
    LOGI("%s evp: gun %u (%s): its sockets in the gun's own axes, cm: %s", TAG, g_gun.number, g_gun.name, line.empty() ? "none of the known ones" : line.c_str());
    for (const auto& r : settings::EVP_ROWS) {
        if ((unsigned)r.gun != g_gun.number) continue;
        Vec3 at;
        const bool rides = r.part[0] != 0, found = rides && part_world(r.part, at);
        const evph::Vec3 g = found ? world_to_gun(at) : evph::Vec3{};
        LOGI("%s evp:   row %s (%s, the %s hand): %s%s; middle %.1f left / %.1f up / %.1f forward cm, size %.0f cm%s%s", TAG, r.row, r.spot, r.side == 0 ? "left" : "right",
             rides ? (found ? "rides " : "its part is NOT on this gun: ") : "on the gun itself", rides ? r.part : "", (g.x + r.x) * 100, (g.y + r.y) * 100, (g.z + r.z) * 100, r.r * 100,
             r.move[0] != 0 ? ", move " : "", r.move);
    }
}

} // namespace

const GunNow& gun() { return g_gun; }

void gun_row_turn(const std::string& row, double deg[3]) {
    deg[0] = deg[1] = deg[2] = 0;
    for (const auto& r : settings::EVP_ROWS)
        if ((unsigned)r.gun == g_gun.number && row == r.row) { deg[0] = r.tx; deg[1] = r.ty; deg[2] = r.tz; return; }
}

Vec3 gun_to_world(const evph::Vec3& v) {
    return add(g_gun.at, add(add(mul(g_gun.left, v.x * g_gun.cm), mul(g_gun.up, v.y * g_gun.cm)), mul(g_gun.fwd, v.z * g_gun.cm)));
}
evph::Vec3 world_to_gun(const Vec3& world) {
    const Vec3 d = sub(world, g_gun.at);
    return {dot(d, g_gun.left) / g_gun.cm, dot(d, g_gun.up) / g_gun.cm, dot(d, g_gun.fwd) / g_gun.cm};
}

const GunNow& gun_tick(float delta) {
    g_parts.clear();
    g_gun.placed = false;
    API::UObject* w = gun::equipped();
    g_gun_in -= delta;
    if (w != g_gun.weapon || g_gun_in <= 0.0f) {
        g_gun_in = settings::EVP_GUN_S;
        const unsigned n = number_of(w);
        if (w != g_gun.weapon || n != g_gun.number) g_has.clear();
        g_gun.weapon = w;
        g_gun.number = n;
        g_gun.name = n != 0 ? settings::EVP_GUNS[n - 1].name : "";
        g_gun.mesh = n != 0 ? gun::mesh(w) : nullptr;
    }
    g_scale_in -= delta;
    if (g_scale_in <= 0.0f) {
        g_scale_in = settings::EVP_SCALE_S;
        const float s = API::VR::get_mod_value<float>("VR_WorldScale");
        if (s > 0.001f && s < 1000.0f) g_scale = s;
    }
    g_gun.cm = 100.0 * g_scale;
    Transform t;
    if (g_gun.number != 0 && ue::alive(g_gun.mesh) && ue::call_ret(g_gun.mesh, L"K2_GetComponentToWorld", {}, t)) {
        if (g_gun.weapon != g_barrel_of) {   // once per gun: which of the mesh's own axes the barrel lies along
            g_barrel_of = g_gun.weapon;
            g_barrel = Vec3{settings::TWO_HAND_BARREL_AXIS[0], settings::TWO_HAND_BARREL_AXIS[1], settings::TWO_HAND_BARREL_AXIS[2]};
            Vec3 muzzle;
            if (newgun::in_hand()) g_barrel = newgun::barrel_axis();
            else if (gun::socket_loc(g_gun.mesh, settings::MUZZLE_SOCKET, muzzle)) {
                // the pistol's barrel is its mesh's +X, the long guns' +Y (read 2027-01-01): the axis the muzzle lies furthest along
                const Vec3 d = qrot(qconj(t.rot), sub(muzzle, t.pos));
                if (std::fabs(d.x) > 1.0 || std::fabs(d.y) > 1.0) g_barrel = std::fabs(d.x) >= std::fabs(d.y) ? Vec3{d.x > 0 ? 1.0 : -1.0, 0, 0} : Vec3{0, d.y > 0 ? 1.0 : -1.0, 0};
            }
            LOGI("%s evp: gun %u (%s): its barrel lies along its mesh's own %.0f / %.0f / %.0f", TAG, g_gun.number, g_gun.name, g_barrel.x, g_barrel.y, g_barrel.z);
        }
        const Vec3 barrel = g_barrel;
        g_gun.at = t.pos;
        g_gun.rot = t.rot;
        g_gun.up = safe_normalize(qrot(t.rot, Vec3{0, 0, 1}));
        g_gun.fwd = safe_normalize(qrot(t.rot, barrel));
        g_gun.left = safe_normalize(cross(g_gun.fwd, g_gun.up));   // the engine's hand: forward x up = LEFT
        g_gun.placed = true;
        if (g_gun.weapon != g_tabled) { g_tabled = g_gun.weapon; table(); }
    }
    if (g_gun.number == 0) g_tabled = nullptr;
    return g_gun;
}

void gun_rows(std::vector<evph::ZoneDef>* out) {
    for (const auto& r : settings::EVP_ROWS) {
        if ((unsigned)r.gun != g_gun.number) continue;
        evph::ZoneDef d;
        d.row = r.row; d.spot = r.spot; d.label = r.label; d.part = r.part;
        d.at = {r.x, r.y, r.z}; d.r = r.r;
        d.move = r.move; d.moveTitle = r.title; d.side = r.side;
        out->push_back(d);
    }
}

bool gun_part(const std::string& part, evph::Pose* in_gun, double* pulled) {
    if (!g_gun.placed || part.empty()) return false;
    const bool by_app = g_pull_on && part == g_pull;
    const bool slide = part == settings::EVP_PULL_WORD && gun::is_pistol(g_gun.weapon) && !newgun::in_hand();
    *pulled = by_app ? g_pulled : slide ? rack::travel() : 0.0;
    auto it = g_parts.find(part);
    if (it == g_parts.end()) {
        PartNow p;
        Vec3 at;
        if (part_world(part, at)) {
            p.ok = true;
            p.pose.ok = true;
            p.pose.p = world_to_gun(at);
            // the game draws the pistol's slide in two places only (home, locked back): the row rides the pull itself
            if (slide) p.pose.p.z -= *pulled * settings::SLIDE_TRAVEL_CM / g_gun.cm;
        }
        it = g_parts.emplace(part, p).first;
    }
    if (!it->second.ok) return false;
    *in_gun = it->second.pose;
    return true;
}

bool gun_docked(int side, std::string* row) {
    if (g_gun.number == 0) return false;
    if (side == evph::Right) {
        if (!rhbolt::active()) return false;
        *row = settings::EVP_ROW_BOLT;
        return true;
    }
    if (rack::active()) *row = settings::EVP_ROW_SLIDE;
    else if (reload::hand_on_mag()) *row = settings::EVP_ROW_MAG;
    else if (twohand::gun_two_handed()) *row = settings::EVP_ROW_FRONT;
    else return false;
    return true;
}

// Which step runs last: the app pulls a part only while its own hand is on the row (the app's Moves band), and rack.cpp
// shows the slide by its own count every tick it changes; so ours is written after rack::tick of the same tick, and
// when the pull ends the slide is put back to what the game's own rack needs.
void gun_pull(const std::string& part, bool on, double pulled) {
    g_pull = on ? part : "";
    g_pull_on = on;
    g_pulled = on ? pulled : 0.0;
    g_parts.erase(part);   // its place is asked again with the new pull
    if (part == settings::EVP_PULL_WORD && gun::is_pistol(g_gun.weapon) && !newgun::in_hand()) {
        const bool open = on && pulled > 0.5;
        if (open != g_open_by_us) {
            g_open_by_us = open;
            ammo::out_of_ammo_visual(g_gun.weapon, open || rack::needed());
        }
    } else if (part.rfind(OURS, 0) == 0 && newgun::in_hand()) {
        newgun::slide_part(newgun::name_in_hand(), part.c_str() + sizeof(OURS) - 1, g_pulled * settings::EVP_OURS_PULL_CM);
    }
}

} // namespace sh2vr::evpgame
