// wakerule.h -- WHAT WAKES A PLACED ENEMY, the rule alone (SH2-149 steps 4 and 5; design modding-notes/2026-12-29b part 2).
// Pure: no game, no UEVR; tests/wakerule_test.cpp. The live part, which reads the game and asks this, is places_wake.cpp.
//
// The words of the list line (places.h), the first to happen wakes it, once:
//   near:<id>:<cm>      James's head or either hand within that many cm of the other thing's PLACE, straight through the air
//   close:<cm>          the same round the enemy itself: its own attack radius (Tefa 2026-12-29: inside it attacks, outside it
//                       stays hidden). Measured flat, over the floor, so the number means what it says to somebody standing there;
//                       a floor above or below does not count (PLACES_CLOSE_HEIGHT_CM)
//   look:<s>[:<deg>[:<cm>]]  the middle of the view within <deg> of its chest with nothing in between, seconds added up; looking away
//                       only stops the count. With <cm>: only while the head is that near it
//   hurt                its health is below the highest it had while asleep
#pragma once

#include <cmath>
#include <cstdio>
#include <string>

#include "places.h"
#include "settings_places.h"

namespace sh2vr::places::wake {

struct Seen {                       // what one look at the game found
    double head[3] = {0, 0, 0};     // the headset in the world
    double fwd[3] = {1, 0, 0};      // the middle of the view, length 1
    double hand[2][3] = {{0, 0, 0}, {0, 0, 0}};
    bool hand_ok[2] = {false, false};
    double me[3] = {0, 0, 0};       // the enemy's middle
    bool clear = false;             // nothing between the head and its chest (only asked while the angle is right)
    double health = -1.0;           // its health, -1 = could not be read
};
struct Count {                      // what is remembered between looks, per sleeping figure
    double look_s = 0.0;
    double health = -1.0;           // the highest health seen while asleep
};

inline double air_cm(const double a[3], const double b[3]) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
inline double flat_cm(const double a[3], const double b[3]) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1])); }
inline void chest_of(const Seen& s, double out[3]) { out[0] = s.me[0]; out[1] = s.me[1]; out[2] = s.me[2] + settings::PLACES_CHEST_UP_CM; }

// degrees between the middle of the view and the enemy's chest
inline double look_deg(const Seen& s) {
    double c[3];
    chest_of(s, c);
    const double d = air_cm(s.head, c);
    if (d < 1.0) return 0.0;
    double dot = 0.0;
    for (int i = 0; i < 3; ++i) dot += s.fwd[i] * (c[i] - s.head[i]) / d;
    return std::acos(dot > 1.0 ? 1.0 : dot < -1.0 ? -1.0 : dot) * 180.0 / 3.14159265358979323846;
}
inline bool near_enough(const Wake& w, const Seen& s) { return w.within <= 0.0 || air_cm(s.head, s.me) <= w.within; }
// is the line to its chest worth asking the game for? (a look word on the line, and the angle right)
inline bool wants_line(const Place& p, const Seen& s) {
    for (const Wake& w : p.wakes) if (w.kind == Wake::LOOK && look_deg(s) <= w.degrees && near_enough(w, s)) return true;
    return false;
}

// one look, dt seconds after the last one. "" = it sleeps on; else what woke it, in plain words, for the log
inline std::string check(const Place& p, const List& list, const Seen& s, double dt, Count& c) {
    char b[200];
    std::string why;
    if (s.health >= 0.0 && s.health > c.health) c.health = s.health;
    bool counted = false;
    static const char* const WHO[3] = {"the head", "the left hand", "the right hand"};
    for (const Wake& w : p.wakes) {
        if (w.kind == Wake::NEARBY || w.kind == Wake::CLOSE) {
            const Place* other = w.kind == Wake::NEARBY && w.of != "me" ? list.find(w.of) : nullptr;
            if (w.kind == Wake::NEARBY && w.of != "me" && other == nullptr) continue;
            const double* at = other != nullptr ? other->where : s.me;
            for (int i = 0; i < 3; ++i) {
                if (i > 0 && !s.hand_ok[i - 1]) continue;
                const double* who = i == 0 ? s.head : s.hand[i - 1];
                if (w.kind == Wake::CLOSE && std::fabs(who[2] - at[2]) > settings::PLACES_CLOSE_HEIGHT_CM) continue;
                const double cm = w.kind == Wake::CLOSE ? flat_cm(who, at) : air_cm(who, at);
                if (cm > w.value || !why.empty()) continue;
                if (w.kind == Wake::CLOSE) std::snprintf(b, sizeof b, "CLOSE: %s %.0f cm from it over the floor (its attack radius %.0f)", WHO[i], cm, w.value);
                else std::snprintf(b, sizeof b, "NEAR %s: %s %.0f cm from it (limit %.0f)", w.of == "me" ? "itself" : w.of.c_str(), WHO[i], cm, w.value);
                why = b;
            }
        } else if (w.kind == Wake::LOOK) {
            if (!s.clear || look_deg(s) > w.degrees || !near_enough(w, s)) continue;
            if (!counted) { c.look_s += dt; counted = true; }
            if (c.look_s < w.value || !why.empty()) continue;
            std::snprintf(b, sizeof b, "LOOKED AT for %.1f s in all (limit %.1f, within %.0f degrees; now %.1f)", c.look_s, w.value, w.degrees, look_deg(s));
            why = b;
        } else if (w.kind == Wake::HURT) {
            if (s.health < 0.0 || c.health < 0.0 || s.health >= c.health - settings::PLACES_HURT_MIN || !why.empty()) continue;
            std::snprintf(b, sizeof b, "HURT: its health %.0f, it had %.0f", s.health, c.health);
            why = b;
        }
    }
    return why;
}

void tick(float delta, const List& list);   // places_wake.cpp

} // namespace sh2vr::places::wake
