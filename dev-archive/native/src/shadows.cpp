// shadows.cpp -- see shadows.h. [compile-verified 2026-11-06] as a plugin; every step was done by hand through the
// connector on the live game the same evening and read back, so the calls and their effects are known; the plugin
// doing them by itself is what has not run yet.
#include "shadows.h"

#include "cutscreen.h"

#include <windows.h>

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "common.h"
#include "gun.h"
#include "headhold.h"
#include "ik.h"
#include "loadscreen.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::shadows {

namespace {

struct Channels { bool c0 = false, c1 = false, c2 = false; };

API::UObject* g_pawn = nullptr;
API::UObject* g_body = nullptr;
API::UObject* g_copy = nullptr;             // the shadow-only body
API::UObject* g_weapon_mesh_done = nullptr; // the last weapon mesh given channel 0
std::vector<int32_t> g_head_slots;          // the body's head material slots, found by their material names once
bool g_head_slots_known = false;
std::vector<API::UObject*> g_head_mats;     // each head slot's own material, put back while a cutscene plays on the flat screen (2026-11-12)
bool g_head_shown = false;
bool g_held = false;                        // the body is being left alone right now (headhold.h)
int g_held_said = 0;
bool g_copy_holds_head = false;             // the shadow body carries the head slots' own (run-time) materials
bool g_cut_want = false;                    // the head shown: a cutscene has run for CUTSCENE_BODY_DELAY_S
float g_cut_for = 0.0f;                     // how long the current cutscene has run
float g_since = settings::SHADOWS_EVERY_S;  // so the first tick works at once
int g_body_fixes = 0;

bool channels_of(API::UObject* c, Channels& out) {
    auto* p = ue::prop<uint8_t>(c, L"LightingChannels");   // FLightingChannels: three bitfield bools in one byte
    if (p == nullptr) return false;
    out.c0 = (*p & 1) != 0; out.c1 = (*p & 2) != 0; out.c2 = (*p & 4) != 0;
    return true;
}

// b130 (2026-12-20, SH2-084): whether the shadow body is on channel 0 too. The game's window lights in the first-enemy
// room (AmbientSpotLight_0..3) cast shadows on channel 0 ONLY, so a copy on channel 1 alone left only the IK arms' shadow
// (Tefa: "only James hands appear on the shadow"). b040 took the copy off channel 0 for the torch's hair shadows; since
// b052 the torch's main light casts none. sh2vr_shadowcopy_ch1only.txt in the profile puts it back on channel 1 alone, live.
bool copy_on_channel0() {
    if (!settings::SHADOWS_COPY_ON_TORCH) return false;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_shadowcopy_ch1only.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return true;
    fclose(f);
    return false;
}

// a bitfield bool, set through the property's own mask (a plain byte write would take the neighbouring flags with it)
bool set_bool(API::UObject* o, const wchar_t* name, bool v) {
    if (!ue::alive(o)) return false;
    auto* p = o->get_class()->find_property(name);
    if (p == nullptr) return false;
    static_cast<API::FBoolProperty*>(p)->set_value_in_object(o, v);
    return static_cast<API::FBoolProperty*>(p)->get_value_from_object(o) == v;
}
bool get_bool(API::UObject* o, const wchar_t* name, bool& v) {
    if (!ue::alive(o)) return false;
    auto* p = o->get_class()->find_property(name);
    if (p == nullptr) return false;
    v = static_cast<API::FBoolProperty*>(p)->get_value_from_object(o);
    return true;
}

API::UObject* invisible_material() {
    // held by its NAME too (F-782): a load may throw the material away and put another thing at its address; `alive` alone said yes
    // to that thing, James's head was given it as a material, and the game died there (3 crashes in 14 loads, 2026-12-29)
    static ue::Held m;
    if (API::UObject* o = m.get()) return o;
    if (ue::alive(m.o)) { static int said = 0; if (said++ < 20) LOGI("%s shadows: the invisible material is gone from its address, %s stands there now: looked up anew", TAG, ue::name_of(m.o).c_str()); }
    m.set(API::get()->find_uobject<API::UObject>(settings::SHADOWS_INVISIBLE_MATERIAL));
    return m.get();
}

bool name_says_head(const std::string& material_name) {
    for (const char* k : settings::SHADOWS_HEAD_KEEP_WORDS) if (material_name.find(k) != std::string::npos) return false;
    for (const char* k : settings::SHADOWS_HEAD_MATERIAL_WORDS) if (material_name.find(k) != std::string::npos) return true;
    return false;
}

// 1. the weapon in hand: lit and shadowed by the torch (channel 0 added, channel 1 kept for the body's fill lights)
// b197 [ID SH2-094] (Tefa 2026-12-20, b132, the first-encounter room: James's shadow from the window "full body but no weapon"):
// until now only guns were asked for; in that room James holds the plank, and a melee weapon stayed on channel 1 alone, where a
// light on channel 0 (that window, SH2-084) casts no shadow of it. In all kept logs only pistol, rifle and shotgun were ever moved.
void weapon_channel() {
    API::UObject* w = gun::held();
    API::UObject* m = gun::mesh(w);
    if (m == nullptr || m == g_weapon_mesh_done) return;
    Channels ch;
    if (!channels_of(m, ch)) return;
    if (!ch.c0) {
        ue::call(m, L"SetLightingChannels", {true, true, ch.c2});   // 0 for the torch, 1 kept for the body's fill lights
        Channels after;
        channels_of(m, after);
        LOGI("%s shadows: the %s's mesh put on the torch's lighting channel (channels %d%d%d -> %d%d%d)", TAG, ue::name_of((API::UObject*)w->get_class()).c_str(),
             (int)ch.c0, (int)ch.c1, (int)ch.c2, (int)after.c0, (int)after.c1, (int)after.c2);
    }
    g_weapon_mesh_done = m;
}

// 2. the body: the neck bone shown, the head's slots invisible, its own shadow off
void body_fix() {
    if (!ue::alive(g_body)) return;
    API::UObject* inv = invisible_material();
    if (inv == nullptr) { static bool said = false; if (!said) { LOGW("%s shadows: the game's invisible material was not found: the head stays hidden by its bone, no head in the shadow", TAG); said = true; } return; }
    if (!g_head_slots_known) {
        int32_t n = 0;
        if (!ue::call_ret(g_body, L"GetNumMaterials", {}, n) || n <= 0) return;
        for (int32_t i = 0; i < n; ++i) {
            API::UObject* mat = nullptr;
            if (ue::call_ret(g_body, L"GetMaterial", {i}, mat) && mat != nullptr && name_says_head(ue::name_of(mat))) { g_head_slots.push_back(i); g_head_mats.push_back(mat); }
            if (mat != nullptr) LOGI("%s shadows: slot %d: %s (%s)", TAG, (int)i, ue::name_of(mat).c_str(), name_says_head(ue::name_of(mat)) ? "head, hidden in play" : "kept");
        }
        g_head_slots_known = !g_head_slots.empty();
        if (g_head_slots_known) {
            std::string s;
            for (int32_t i : g_head_slots) s += (s.empty() ? "" : " ") + std::to_string(i);
            LOGI("%s shadows: the body's head is %d of %d material slots (%s)", TAG, (int)g_head_slots.size(), (int)n, s.c_str());
        }
        return;
    }
    if (!ue::alive(g_copy)) return;   // the shadow body takes the head's own materials first (make_copy), then they are hidden
    int changed = 0;
    // 2026-11-12: a cutscene on the flat screen shows the character from outside: the head's own materials are back
    // for as long as it plays (cutscreen.cpp), invisible again after.
    g_head_shown = g_cut_want;
    for (size_t k = 0; k < g_head_slots.size(); ++k) {
        const int32_t i = g_head_slots[k];
        // 2026-11-12 (the DLSS-on crash at the opening cutscene's first frame): the head's own material is NOT put back
        // from a pointer kept since the slots were found (nothing held that material once ours replaced it, and handing
        // it back killed the game inside its own tick, 2 of 2 with DLSS on). b008 then took the override off (the mesh
        // asset's plain material): James had BLACK EYES (Tefa, headset, 2026-11-12), the game's own per-character
        // materials are made at run time. Now the shadow body holds the game's materials from the moment it is made
        // (make_copy), so they stay alive, and shown = the body takes them from there.
        API::UObject* mat = nullptr;
        if (!ue::call_ret(g_body, L"GetMaterial", {i}, mat)) continue;
        if (g_head_shown && mat == inv) {
            API::UObject* own = nullptr;
            if (ue::alive(g_copy) && g_copy != g_pawn && g_copy_holds_head) ue::call_ret(g_copy, L"GetMaterial", {i}, own);
            ue::call(g_body, L"SetMaterial", {i, own != nullptr && own != inv ? own : (API::UObject*)nullptr});
            ++changed;
        }
        else if (!g_head_shown && mat != inv) { ue::call(g_body, L"SetMaterial", {i, inv}); ++changed; }
    }
    // the neck FIRST: while it is hidden every bone under it answers "hidden" too, so the eyes were passed over, came out with
    // the neck and floated in view for a second after every load, until the next look (F-781; Tefa saw them 2026-12-29)
    bool hidden = false;
    const API::FName neck = ue::name(settings::SHADOWS_HEAD_BONE);
    if (ue::call_ret(g_body, L"IsBoneHiddenByName", {neck}, hidden) && hidden) { ue::call(g_body, L"UnHideBoneByName", {neck}); ++changed; }
    // the eyeballs: hidden by bone in play, shown in a cutscene (their material is never touched: the game builds its
    // animated eye material from it at a cutscene's start)
    for (const wchar_t* eb : settings::SHADOWS_EYE_BONES) {
        bool eye_hidden = false;
        const API::FName bn = ue::name(eb);
        if (!ue::call_ret(g_body, L"IsBoneHiddenByName", {bn}, eye_hidden)) continue;
        if (g_head_shown && eye_hidden) { ue::call(g_body, L"UnHideBoneByName", {bn}); ++changed; }
        else if (!g_head_shown && !eye_hidden) { ue::call(g_body, L"HideBoneByName", {bn, (int32_t)0}); ++changed; }
    }
    // 2026-11-12 23:4x: James's eyes were dark in cutscenes with this step on and right with it off (simulator stills,
    // DLSS on) even with his own materials back: the shadow trick itself (the body casting none, a hidden copy casting
    // it) darkens the eyes. In a cutscene the game's own setup comes back whole: the body casts, the copy does not.
    const bool want_cast = g_head_shown;
    bool cast = !want_cast;
    if (get_bool(g_body, L"CastShadow", cast) && cast != want_cast) { ue::call(g_body, L"SetCastShadow", {want_cast}); ++changed; }
    if (ue::alive(g_copy) && g_copy != g_pawn) {
        bool copy_cast = want_cast;
        if (get_bool(g_copy, L"CastShadow", copy_cast) && copy_cast == want_cast) { ue::call(g_copy, L"SetCastShadow", {!want_cast}); ++changed; }
        const bool want_c0 = copy_on_channel0();
        Channels cc;
        if (channels_of(g_copy, cc) && cc.c0 != want_c0) {
            ue::call(g_copy, L"SetLightingChannels", {want_c0, true, false});
            ++changed;
            LOGI("%s shadows: the shadow body now on channels %d10 (%s)", TAG, (int)want_c0,
                 want_c0 ? "channel 0 too: the window lights that shadow only channel 0 shadow the whole body" : "channel 1 alone: sh2vr_shadowcopy_ch1only.txt");
        }
    }
    if (changed > 0) {
        ++g_body_fixes;
        if (g_body_fixes <= 3 || g_body_fixes % 50 == 0)
            LOGI("%s shadows: body fix %d: %d thing(s) put right (head slots invisible, neck bone shown, its own shadow off)", TAG, g_body_fixes, changed);
    }
}

// 3. the shadow-only body
void make_copy() {
    if (ue::alive(g_copy) || !ue::alive(g_body) || !ue::alive(g_pawn)) return;
    auto* cls = ue::find_class(L"Class /Script/Engine.SkeletalMeshComponent");
    API::UObject* asset = nullptr;
    if (cls == nullptr) return;
    if (auto** a = ue::prop<API::UObject*>(g_body, L"SkeletalMesh")) asset = *a;
    if (!ue::alive(asset)) return;
    API::UObject* c = nullptr;
    ue::Transform identity;
    if (!ue::call_ret(g_pawn, L"AddComponentByClass", {(API::UObject*)cls, true, identity, false}, c) || c == nullptr) { LOGW("%s shadows: could not add the shadow body", TAG); g_copy = g_pawn; return; }   // g_pawn as a "tried" mark: no retry storm
    ue::call(c, L"SetSkeletalMeshAsset", {asset});
    bool attached = false;
    ue::call_ret(c, L"K2_AttachTo", {g_body, ue::name(L""), (int32_t)0, false}, attached);
    ue::call(c, L"SetLeaderPoseComponent", {g_body, true, false});
    // 2026-11-22 (b040): the copy is OFF the torch's channel (0). The pack's torch sits at the eyes, inside this hidden
    // head, so its hair threw long strand shadows on the walls (Tefa's video of b038, point 2). Channel 1 stays: the
    // lights that shadowed the game's own body still shadow the copy.
    ue::call(c, L"SetLightingChannels", {settings::SHADOWS_COPY_ON_TORCH, true, false});
    ue::call(c, L"SetHiddenInGame", {true, false});
    ue::call(c, L"SetCastShadow", {true});
    const bool hidden_shadow = set_bool(c, L"bCastHiddenShadow", true);
    // the head slots' own materials, read off the body now (made before body_fix first puts the invisible one there):
    // held by the shadow body, they stay alive for the cutscenes and the head's shadow is drawn with them
    int held = 0;
    API::UObject* inv = invisible_material();
    for (int32_t i : g_head_slots) {
        API::UObject* own = nullptr;
        if (ue::call_ret(g_body, L"GetMaterial", {i}, own) && own != nullptr && own != inv) { ue::call(c, L"SetMaterial", {i, own}); ++held; }
    }
    g_copy_holds_head = held == (int)g_head_slots.size();
    LOGI("%s shadows: the shadow body holds %d of %d head materials (the game's own, for the cutscenes)", TAG, held, (int)g_head_slots.size());
    g_copy = c;
    Channels ch; channels_of(c, ch);
    bool hid = false; get_bool(c, L"bHiddenInGame", hid);
    LOGI("%s shadows: the shadow body made on the pawn: follows the body %s, attached %s, hidden %d, casts hidden shadow %d, channels %d%d%d (%s)", TAG,
         ue::name_of(g_body).c_str(), attached ? "yes" : "NO", (int)hid, (int)hidden_shadow, (int)ch.c0, (int)ch.c1, (int)ch.c2, ue::name_of(c).c_str());
}

} // namespace

bool head_shown() {
    if (!settings::SHADOWS_ON || !settings::SHADOWS_HEAD_IN_SHADOW || !g_head_slots_known) return true;
    return g_head_shown;
}

void tick(float delta) {
    if (!settings::SHADOWS_ON) return;
    g_since += delta;
    // 2026-11-12: a change to the body on the cutscene's first frames (a material, its shadow) killed the game inside its
    // own tick with DLSS on (3 crashes, same place; the game sets the character up for the cutscene then), so the
    // cutscene's head and shadow wait CUTSCENE_BODY_DELAY_S; the end of a cutscene is acted on at once.
    g_cut_for = cutscreen::active() ? g_cut_for + delta : 0.0f;
    g_cut_want = cutscreen::active() && g_cut_for >= settings::CUTSCENE_BODY_DELAY_S;
    if (g_since < settings::SHADOWS_EVERY_S && g_cut_want == g_head_shown) return;
    g_since = 0.0f;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn != g_pawn) {   // a new pawn (a level, a death): start over; the old copy died with its pawn
        g_pawn = pawn; g_body = nullptr; g_copy = nullptr; g_weapon_mesh_done = nullptr; g_head_slots.clear(); g_head_mats.clear(); g_head_slots_known = false; g_copy_holds_head = false; g_body_fixes = 0;
    }
    if (pawn == nullptr) return;
    if (!ue::alive(g_body)) { if (auto** b = ue::prop<API::UObject*>(pawn, L"Mesh")) g_body = ue::alive(*b) ? *b : nullptr; }
    if (!ue::alive(g_body)) return;
    if (settings::SHADOWS_WEAPON_ON_TORCH) weapon_channel();
    if (!settings::SHADOWS_HEAD_IN_SHADOW) return;
    // b209 (SH2-142, F-665): not behind the load screen and not on a cutscene's first frames: New Game crashed there
    static const bool no_hold = GetFileAttributesW((appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::BODYHOLD_OFF_FILE).c_str()) != INVALID_FILE_ATTRIBUTES;
    if (no_hold && !g_held_said) { g_held_said = 1; LOGW("%s shadows: TEST: the body is not left alone behind the load screen (%ls)", TAG, settings::BODYHOLD_OFF_FILE); }
    if (!no_hold && headhold::hold(loadscreen::up(), cutscreen::active(), g_cut_for, settings::CUTSCENE_BODY_DELAY_S)) {
        if (!g_held) { g_held = true; if (++g_held_said <= 20) LOGI("%s shadows: James's body is left alone (%s)", TAG, cutscreen::active() ? "a cutscene has just begun" : "the load screen is up"); }
        g_since = settings::SHADOWS_EVERY_S - headhold::LOOK_AGAIN_S;
        return;
    }
    if (g_held) { g_held = false; if (g_held_said <= 20) LOGI("%s shadows: James's body may be touched again (%s)", TAG, cutscreen::active() ? "in a cutscene" : "in play"); }
    body_fix();
    if (g_head_slots_known) make_copy();
}

} // namespace sh2vr::shadows
