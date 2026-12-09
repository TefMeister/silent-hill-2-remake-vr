// grabsoff.cpp -- see grabsoff.h. The recipe was proven by hand through the connector on 2026-12-09; this file is
// [compile-verified 2026-12-09] until it has run.
#include "grabsoff.h"

#include <windows.h>

#include <cmath>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "common.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::grabsoff {

namespace {
// FFloatRange as the engine lays it out: two bounds of {type byte, padding, value}
struct Bound { uint8_t type; uint8_t pad[3]; float value; };
struct Range { Bound lower, upper; };
static_assert(sizeof(Range) == 16);
// FGameplayTagContainer's first member: TArray<FGameplayTag>, a tag being one name
struct TagArray { API::FName* data; int32_t num; int32_t max; };
static_assert(sizeof(API::FName) == 8 && sizeof(TagArray) == 16);

struct Saved { float lo, hi; };

float g_since = 0.0f;
bool g_file_on = false;       // sh2vr_grabs.txt: the game's own grabs are wanted (A/B)
bool g_applied = false;       // something of ours is in the game right now
int g_said = 0;
std::map<API::UObject*, Saved> g_saved;          // a grab attack -> the range it had
std::map<API::UClass*, int> g_attack_kind;       // an attack class -> 1 a grab on James, 0 not
std::map<API::UClass*, int> g_enemy_kind;        // an enemy class -> 1 in the list, 0 not
int g_ranges = 0, g_tags = 0, g_forced = 0;
bool g_said_waiting = false;

bool say() { return g_said < settings::GRABS_OFF_LOG_MAX && ++g_said > 0; }

bool file_on() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_grabs.txt";
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// a grab on James: the class or one of its parents is the game's synchro attack, and no class on the way is Maria's
bool is_grab(API::UObject* attack) {
    auto* cls = attack->get_class();
    if (cls == nullptr) return false;
    const auto it = g_attack_kind.find(cls);
    if (it != g_attack_kind.end()) return it->second == 1;
    bool synchro = false, maria = false;
    int depth = 0;
    for (API::UStruct* c = cls; c != nullptr && depth < 24; c = c->get_super(), ++depth) {
        const std::wstring n = c->get_fname()->to_string();
        if (n.find(settings::GRABS_OFF_ATTACK_CLASS) != std::wstring::npos) synchro = true;
        if (n.find(settings::GRABS_OFF_SKIP_CLASS) != std::wstring::npos) maria = true;
    }
    const int kind = synchro && !maria ? 1 : 0;
    g_attack_kind[cls] = kind;
    if (kind == 1 && say()) LOGI("%s grabsoff: the attack class %s is a grab on James", TAG, ue::name_of((API::UObject*)cls).c_str());
    return kind == 1;
}

// the enemy an attack part belongs to, when its kind is in the list
API::UObject* listed_enemy(API::UObject* attacker) {
    API::UObject* owner = nullptr;
    if (!ue::call_ret(attacker, L"GetOwner", {}, owner) || owner == nullptr) return nullptr;
    auto* cls = owner->get_class();
    if (cls == nullptr) return nullptr;
    auto it = g_enemy_kind.find(cls);
    if (it == g_enemy_kind.end()) {
        const std::wstring n = cls->get_fname()->to_string();
        int kind = 0;
        for (const wchar_t* e : settings::GRABS_OFF_ENEMIES) if (n.find(e) != std::wstring::npos) kind = 1;
        it = g_enemy_kind.emplace(cls, kind).first;
        if (say()) LOGI("%s grabsoff: the enemy kind %ls: %s", TAG, n.c_str(), kind == 1 ? "its grabs go off" : "NOT in the list, left alone");
    }
    return it->second == 1 ? owner : nullptr;
}

// 1. the grab attack's range becomes "nothing"; read back as the proof
void empty_range(API::UObject* attack) {
    auto* r = ue::prop<Range>(attack, L"_AttackRange");
    if (r == nullptr || r->upper.value < 0.0f) return;     // no such property, or already ours
    const Saved old{r->lower.value, r->upper.value};
    if (!ue::call(attack, L"SetAttackRange", {ue::Arg(settings::GRABS_OFF_RANGE_MIN), ue::Arg(settings::GRABS_OFF_RANGE_MAX)})) return;
    const bool held = r->upper.value < 0.0f;
    if (held) { g_saved[attack] = old; ++g_ranges; g_applied = true; }
    if (say()) LOGI("%s grabsoff: %s: range %.0f..%.0f -> %s (%d so far)", TAG, ue::name_of(attack).c_str(), old.lo, old.hi, held ? "nothing: never picked" : "the write did NOT hold", g_ranges);
}

// 2. the scripted first encounter's tag off the enemy (the last tag moves into its place)
void first_encounter_tag_off(API::UObject* enemy) {
    auto* t = ue::prop<TagArray>(enemy, L"_TagContainer");
    if (t == nullptr || t->data == nullptr || t->num <= 0 || t->num > settings::GRABS_OFF_TAGS_MAX) return;
    for (int i = 0; i < t->num; ++i) {
        if (t->data[i].to_string() != settings::GRABS_OFF_FIRST_ENCOUNTER_TAG) continue;
        t->data[i] = t->data[t->num - 1];
        --t->num;
        ++g_tags;
        g_applied = true;
        if (say()) LOGI("%s grabsoff: %s: the first-encounter tag taken off (%d tag(s) left; %d so far)", TAG, ue::name_of(enemy).c_str(), t->num, g_tags);
        return;
    }
}

// 3. a grab already picked as the next attack (the scripted first encounter picks it while the level loads, before
// the tag is off): one of the enemy's own ordinary attacks is forced instead. The attack part's FindBestAttack is no
// help: it answers with the grab it already holds [verified-live 2026-12-09]. So: the first attack of this enemy that
// is not a grab, is not one of the special-moment attacks (settings: vault, kneeling, counter ...), and whose range
// holds the distance to James right now. None in reach: asked again at the next look.
void free_stuck(API::UObject* attacker, API::UObject* enemy, const std::vector<API::UObject*>& attacks) {
    auto** next = ue::prop<API::UObject*>(attacker, L"_NextAttack");
    if (next == nullptr || *next == nullptr || !ue::alive(*next) || !is_grab(*next)) return;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    ue::Vec3 a, b;
    if (pawn == nullptr || !ue::call_ret(enemy, L"K2_GetActorLocation", {}, a) || !ue::call_ret(pawn, L"K2_GetActorLocation", {}, b)) return;
    const double dx = a.x - b.x, dy = a.y - b.y;
    const float dist = (float)std::sqrt(dx * dx + dy * dy);
    API::UObject* pick = nullptr;
    for (auto* x : attacks) {
        if (x->get_outer() != attacker || is_grab(x)) continue;
        const std::wstring n = x->get_fname()->to_string();
        bool special = false;
        for (const wchar_t* w : settings::GRABS_OFF_NOT_AS_SUBSTITUTE) if (n.find(w) != std::wstring::npos) special = true;
        if (special) continue;
        auto* r = ue::prop<Range>(x, L"_AttackRange");
        if (r == nullptr || dist < r->lower.value || dist >= r->upper.value) continue;
        pick = x;
        break;
    }
    if (pick == nullptr) {
        if (!g_said_waiting && say()) { g_said_waiting = true; LOGI("%s grabsoff: %s has a grab picked as its next attack and no ordinary attack reaches James from %.0f cm: waiting", TAG, ue::name_of(attacker).c_str(), dist); }
        return;
    }
    g_said_waiting = false;
    const bool ok = ue::call(attacker, L"ForceNextAttack", {ue::Arg(*pick->get_fname())});
    if (ok) ++g_forced;
    if (say()) LOGI("%s grabsoff: %s had a grab picked as its next attack: %s %s at %.0f cm (%d so far)", TAG, ue::name_of(attacker).c_str(), ue::name_of(pick).c_str(), ok ? "forced instead" : "could NOT be forced", dist, g_forced);
}

void apply() {
    auto* attack_cls = ue::find_class(L"Class /Script/Mai.MaiAttack");
    auto* attacker_cls = ue::find_class(L"Class /Script/Mai.MaiAttackerComponent");
    if (attack_cls == nullptr || attacker_cls == nullptr) return;
    std::vector<API::UObject*> attacks;
    for (auto* a : attack_cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(a)) continue;
        attacks.push_back(a);
        if (!is_grab(a)) continue;
        auto* r = ue::prop<Range>(a, L"_AttackRange");
        if (r == nullptr || r->upper.value < 0.0f) continue;
        API::UObject* attacker = a->get_outer();
        if (attacker == nullptr || !attacker->is_a(attacker_cls) || listed_enemy(attacker) == nullptr) continue;
        empty_range(a);
    }
    for (auto* att : attacker_cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(att)) continue;
        API::UObject* enemy = listed_enemy(att);
        if (enemy == nullptr) continue;
        first_encounter_tag_off(enemy);
        free_stuck(att, enemy, attacks);
    }
}

// the A/B file: the old ranges back on every grab attack still alive (the tag is not put back: said in the log)
void restore() {
    int n = 0;
    for (auto& [attack, old] : g_saved) {
        if (!ue::alive(attack)) continue;
        if (ue::call(attack, L"SetAttackRange", {ue::Arg(old.lo), ue::Arg(old.hi)})) ++n;
    }
    g_saved.clear();
    g_applied = false;
    LOGI("%s grabsoff: sh2vr_grabs.txt found: the game's own grabs are back on %d attack(s) (a first-encounter tag taken off stays off)", TAG, n);
}
} // namespace

void tick(float delta) {
    if (!settings::GRABS_OFF) return;
    g_since += delta;
    if (g_since < settings::GRABS_OFF_CHECK_S) return;
    g_since = 0.0f;
    if (API::get()->get_local_pawn(0) == nullptr) return;
    const bool file = file_on();
    if (file != g_file_on) {
        g_file_on = file;
        if (file) restore();
        else LOGI("%s grabsoff: sh2vr_grabs.txt gone: enemy grabs go off again", TAG);
    }
    if (g_file_on) return;
    // dead attacks drop out of the kept ranges, so a new object at an old address is never mistaken for one of ours
    if (g_saved.size() > (size_t)settings::GRABS_OFF_SAVED_MAX) {
        for (auto it = g_saved.begin(); it != g_saved.end();) it = ue::alive(it->first) ? std::next(it) : g_saved.erase(it);
    }
    apply();
}

} // namespace sh2vr::grabsoff
