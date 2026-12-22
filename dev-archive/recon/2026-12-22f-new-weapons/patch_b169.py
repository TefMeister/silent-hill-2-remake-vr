"""patch_b169.py <native/src folder>: the b169 edits (the revolver's reload wired in; newgun's parts get names)."""
import io, os, sys
src = sys.argv[1]


def edit(name, pairs):
    p = os.path.join(src, name)
    s = io.open(p, encoding="utf-8", newline="").read()
    for a, b in pairs:
        if a not in s:
            sys.exit("%s: not found: %r" % (name, a[:70]))
        s = s.replace(a, b, 1)
    io.open(p, "w", encoding="utf-8", newline="").write(s)
    print("patched", name)


NL = "\r\n" if "\r\n" in io.open(os.path.join(src, "newgun.cpp"), encoding="utf-8", newline="").read() else "\n"

edit("newgun.h", [(
    "bool in_hand();          // our gun is what the game's weapon manager holds",
    "bool in_hand();          // our gun is what the game's weapon manager holds" + NL +
    "bool part_place(const char* name, ue::Vec3& out);   // a named part's place in the world (a parts line \"cylinder:drum ...\")" + NL +
    "void open_cylinder(bool open);                      // the part named drum swung out to the left, or back"),
    ('#include "common.h"', '#include "common.h"' + NL + '#include "ue.h"'),
])

edit("newgun.cpp", [
    ("std::vector<API::UObject*> g_parts;   // the look's components (they die with the actor)",
     "struct Part { API::UObject* comp; std::string name; ue::Vec3 at; ue::Rot rot; };" + NL +
     "std::vector<Part> g_parts;            // the look's components (they die with the actor)" + NL +
     "constexpr double DRUM_SWING_CM = 3.2; // how far the drum stands out to the left while the cylinder is open"),
    ("    for (auto* c : g_parts) if (ue::alive(c)) ue::call(c, L\"K2_DestroyComponent\", {c});",
     "    for (auto& p : g_parts) if (ue::alive(p.comp)) ue::call(p.comp, L\"K2_DestroyComponent\", {p.comp});"),
    ("        if (!(in >> shape >> sock >> at.x",
     "        std::string part_name;" + NL +
     "        in >> shape;" + NL +
     "        if (const size_t colon = shape.find(':'); colon != std::string::npos) { part_name = shape.substr(colon + 1); shape.resize(colon); }" + NL +
     "        if (!(in >> sock >> at.x"),
    ("        g_parts.push_back(comp);", "        g_parts.push_back({comp, part_name, at, r});"),
    ("API::UObject* actor() { return ue::alive(g_gun) ? g_gun : nullptr; }",
     "API::UObject* actor() { return ue::alive(g_gun) ? g_gun : nullptr; }" + NL +
     "bool part_place(const char* name, ue::Vec3& out) {" + NL +
     "    for (auto& p : g_parts) if (p.name == name && ue::alive(p.comp)) return ue::call_ret(p.comp, L\"K2_GetComponentLocation\", {}, out);" + NL +
     "    return false;" + NL +
     "}" + NL +
     "void open_cylinder(bool open) {" + NL +
     "    for (auto& p : g_parts) if (p.name == \"drum\" && ue::alive(p.comp))" + NL +
     "        ue::call(p.comp, L\"K2_SetRelativeLocationAndRotation\", {ue::Vec3{p.at.x, p.at.y - (open ? DRUM_SWING_CM : 0.0), p.at.z - (open ? 1.0 : 0.0)}, p.rot, false});" + NL +
     "}"),
])

edit("plugin.cpp", [
    ('#include "reload.h"', '#include "reload.h"' + NL + '#include "revolver.h"'),
    ("{ selfprof::Scope sp_(selfprof::RELOAD); reload::tick(delta); }", "{ selfprof::Scope sp_(selfprof::RELOAD); reload::tick(delta); revolver::tick(delta); }   // 2026-12-22 (SH2-107): the stand-in revolver's rounds by hand"),
])

edit("reload.cpp", [
    ("    if (!gun::is_pistol(w) || !gun::hmd_active()) {", "    if (w != nullptr && w == newgun::actor()) w = nullptr;   // 2026-12-22 (SH2-107): the revolver has no magazine (revolver.cpp)" + NL + "    if (!gun::is_pistol(w) || !gun::hmd_active()) {"),
    ('#include "reload.h"', '#include "reload.h"' + NL + '#include "newgun.h"'),
])
edit("rack.cpp", [
    ("    if (!gun::is_pistol(w)) { if (g_weapon != nullptr) reset(\"no pistol in hand\"); return; }", "    if (w != nullptr && w == newgun::actor()) w = nullptr;   // 2026-12-22 (SH2-107): the revolver has no slide" + NL + "    if (!gun::is_pistol(w)) { if (g_weapon != nullptr) reset(\"no pistol in hand\"); return; }"),
    ('#include "rack.h"', '#include "rack.h"' + NL + '#include "newgun.h"'),
])
edit("fire.cpp", [
    ("    if (reload::managed()) state.Gamepad.wButtons", "    if (reload::managed() || revolver::managed()) state.Gamepad.wButtons"),
    ("if (rt && (rack::needed() || reload::blocks_fire()))", "if (rt && (rack::needed() || reload::blocks_fire() || revolver::blocks_fire()))"),
    ('#include "reload.h"', '#include "reload.h"' + NL + '#include "revolver.h"'),
])
