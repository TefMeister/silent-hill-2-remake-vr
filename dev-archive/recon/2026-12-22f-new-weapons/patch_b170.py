"""patch_b170.py <native/src>: the revolver's own holster spot (the chest) and its pickup in the world at coordinates."""
import io, os, sys
src = sys.argv[1]


def edit(name, pairs):
    p = os.path.join(src, name)
    s = io.open(p, encoding="utf-8", newline="").read()
    crlf = "\r\n" in s
    s = s.replace("\r\n", "\n")
    for a, b in pairs:
        if a not in s:
            sys.exit("%s: not found: %r" % (name, a[:80]))
        s = s.replace(a, b, 1)
    if crlf:
        s = s.replace("\n", "\r\n")
    io.open(p, "w", encoding="utf-8", newline="").write(s)
    print("patched", name)


edit("settings.h", [(
    "constexpr int HOLSTER_SPOT_COUNT = 5;",
    "constexpr int HOLSTER_SPOT_COUNT = 5;\n"
    "// 2026-12-22 (SH2-107): the stand-in revolver's own spot, apart from the table (like the map's and the flashlight's):\n"
    "// the middle of the chest, for the right grip. A stand-in's place: Tefa decides the real one.\n"
    "constexpr HolsterSpot REVOLVER_SPOT = {L\"chest\", 0.0, -25.0, 15.0, L\"\"};",
)])

edit("newgun.h", [(
    "void open_cylinder(bool open);",
    "void open_cylinder(bool open);\n"
    "bool owned();            // the revolver was picked up (or given by the dev command `own 1`)\n"
    "void request_draw();     // the holster spot: into the hand (only when owned)\n"
    "void request_away();     // the holster spot: back, its rounds kept",
)])

edit("newgun.cpp", [
    ("constexpr const wchar_t* PARTS_FILE = L\"sh2vr_newgun_parts.txt\";",
     "constexpr const wchar_t* PARTS_FILE = L\"sh2vr_newgun_parts.txt\";\n"
     "constexpr const wchar_t* PICKUP_FILE = L\"sh2vr_newgun_pickup.txt\";   // one line: x y z yaw (world, cm and degrees): the revolver lies there until taken\n"
     "constexpr const wchar_t* STATE_FILE = L\"sh2vr_newgun_state.txt\";     // owned 0/1, rounds N: kept between runs\n"
     "constexpr double PICKUP_REACH_CM = 30.0;   // the right hand this close + a fresh right grip takes it\n"
     "constexpr float PICKUP_CHECK_S = 1.0f;"),
    ("float g_draw_wait = -1.0f;            // > 0: a draw waits for the game's pistol to be in the slot",
     "float g_draw_wait = -1.0f;            // > 0: a draw waits for the game's pistol to be in the slot\n"
     "bool g_owned = false, g_state_read = false;\n"
     "API::UObject* g_pickup_root = nullptr;   // the pickup's own scene component (unattached: it stands where it is put)\n"
     "API::UObject* g_pickup_owner = nullptr;  // the pawn it was made on (a new pawn after a load: made again)\n"
     "std::vector<API::UObject*> g_pickup_parts;\n"
     "ue::Vec3 g_pickup_at{};\n"
     "float g_pickup_since = PICKUP_CHECK_S;\n"
     "bool g_rg_was = false;"),
    ("// ---- the look ----",
     "// ---- owned / rounds, kept between runs ----\n"
     "void save_state() {\n"
     "    std::ofstream f(file(STATE_FILE), std::ios::trunc);\n"
     "    f << \"owned \" << (g_owned ? 1 : 0) << \"\\nrounds \" << g_rounds << \"\\n\";\n"
     "}\n"
     "void read_state() {\n"
     "    g_state_read = true;\n"
     "    std::ifstream f(file(STATE_FILE));\n"
     "    std::string k; int v = 0;\n"
     "    while (f >> k >> v) { if (k == \"owned\") g_owned = v != 0; else if (k == \"rounds\" && v >= 0 && v <= CYLINDER_ROUNDS) g_rounds = v; }\n"
     "    LOGI(\"%s newgun: state: owned %d, %d round(s)\", TAG, g_owned ? 1 : 0, g_rounds);\n"
     "}\n\n"
     "// ---- the look ----"),
    ("// ---- the gun ----",
     "// one part of the parts file made on `owner`, hung on `parent`; nullptr when the line is not understood\n"
     "API::UObject* make_part(API::UObject* owner, API::UObject* parent, const std::string& line) {\n"
     "    std::istringstream in(line);\n"
     "    std::string shape, sock;\n"
     "    ue::Vec3 at{}, sc{}; ue::Rot r{};\n"
     "    if (!(in >> shape >> sock >> at.x >> at.y >> at.z >> r.pitch >> r.yaw >> r.roll >> sc.x >> sc.y >> sc.z)) return nullptr;\n"
     "    if (const size_t colon = shape.find(':'); colon != std::string::npos) shape.resize(colon);\n"
     "    auto* cls = ue::find_class(L\"Class /Script/Engine.StaticMeshComponent\");\n"
     "    const std::wstring path = shape == \"cube\" ? L\"StaticMesh /Engine/BasicShapes/Cube.Cube\" : shape == \"sphere\" ? L\"StaticMesh /Engine/BasicShapes/Sphere.Sphere\" : L\"StaticMesh /Engine/BasicShapes/Cylinder.Cylinder\";\n"
     "    auto* mesh = API::get()->find_uobject<API::UObject>(path);\n"
     "    ue::Transform t;\n"
     "    API::UObject* comp = nullptr;\n"
     "    if (cls == nullptr || mesh == nullptr || !ue::call_ret(owner, L\"AddComponentByClass\", {(API::UObject*)cls, true, t, false}, comp) || comp == nullptr) return nullptr;\n"
     "    ue::call(comp, L\"SetStaticMesh\", {mesh});\n"
     "    ue::call(comp, L\"SetCollisionEnabled\", {(int32_t)0});\n"
     "    ue::call(comp, L\"K2_AttachToComponent\", {parent, ue::name(L\"None\"), ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, ATTACH_KEEP_RELATIVE, false});\n"
     "    ue::call(comp, L\"K2_SetRelativeLocationAndRotation\", {at, r, false});\n"
     "    ue::call(comp, L\"SetRelativeScale3D\", {ue::Vec3{sc.x / 100.0, sc.y / 100.0, sc.z / 100.0}});\n"
     "    return comp;\n"
     "}\n\n"
     "// ---- the pickup: the same parts lying in the world at the file's place, until the right hand takes them ----\n"
     "void drop_pickup() {\n"
     "    for (auto* c : g_pickup_parts) if (ue::alive(c)) ue::call(c, L\"K2_DestroyComponent\", {c});\n"
     "    g_pickup_parts.clear();\n"
     "    if (ue::alive(g_pickup_root)) ue::call(g_pickup_root, L\"K2_DestroyComponent\", {g_pickup_root});\n"
     "    g_pickup_root = nullptr;\n"
     "}\n"
     "void make_pickup(API::UObject* pawn) {\n"
     "    drop_pickup();\n"
     "    std::ifstream pf(file(PICKUP_FILE));\n"
     "    double yaw = 0.0;\n"
     "    if (!pf || !(pf >> g_pickup_at.x >> g_pickup_at.y >> g_pickup_at.z)) return;\n"
     "    pf >> yaw;\n"
     "    auto* scene = ue::find_class(L\"Class /Script/Engine.SceneComponent\");\n"
     "    ue::Transform t;\n"
     "    if (scene == nullptr || !ue::call_ret(pawn, L\"AddComponentByClass\", {(API::UObject*)scene, true, t, false}, g_pickup_root) || g_pickup_root == nullptr) { LOGW(\"%s newgun: pickup: no root component\", TAG); return; }\n"
     "    ue::call(g_pickup_root, L\"K2_SetWorldLocationAndRotation\", {g_pickup_at, ue::Rot{0.0, yaw, 90.0}, false});   // rolled 90: it lies on its side\n"
     "    std::ifstream f(file(PARTS_FILE));\n"
     "    std::string line;\n"
     "    while (std::getline(f, line)) {\n"
     "        if (line.empty() || line[0] == '#') continue;\n"
     "        if (API::UObject* c = make_part(pawn, g_pickup_root, line)) g_pickup_parts.push_back(c);\n"
     "    }\n"
     "    g_pickup_owner = pawn;\n"
     "    LOGI(\"%s newgun: PICKUP lies at %.0f %.0f %.0f (yaw %.0f), %d part(s)\", TAG, g_pickup_at.x, g_pickup_at.y, g_pickup_at.z, yaw, (int)g_pickup_parts.size());\n"
     "}\n"
     "void draw();\n"
     "void pickup_tick(float delta) {\n"
     "    API::UObject* pawn = gun::pawn();\n"
     "    const bool rg = input::grip(true);\n"
     "    const bool pressed = rg && !g_rg_was;\n"
     "    g_rg_was = rg;\n"
     "    if (pawn == nullptr || g_owned) { if (g_pickup_root != nullptr) drop_pickup(); return; }\n"
     "    g_pickup_since += delta;\n"
     "    if (g_pickup_since >= PICKUP_CHECK_S) {\n"
     "        g_pickup_since = 0.0f;\n"
     "        if (!ue::alive(g_pickup_root) || g_pickup_owner != pawn) { g_pickup_root = nullptr; g_pickup_parts.clear(); make_pickup(pawn); }\n"
     "    }\n"
     "    if (!pressed || !ue::alive(g_pickup_root)) return;\n"
     "    ue::Vec3 hand{}; ue::Rot hr{};\n"
     "    if (!gun::controller(controllers::RIGHT, hand, hr)) return;\n"
     "    const double dx = hand.x - g_pickup_at.x, dy = hand.y - g_pickup_at.y, dz = hand.z - g_pickup_at.z;\n"
     "    const double d = std::sqrt(dx * dx + dy * dy + dz * dz);\n"
     "    if (d > PICKUP_REACH_CM) { LOGI(\"%s newgun: right grip %.0f cm from the pickup (needs %.0f): not taken\", TAG, d, PICKUP_REACH_CM); return; }\n"
     "    g_owned = true;\n"
     "    save_state();\n"
     "    drop_pickup();\n"
     "    gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);\n"
     "    LOGI(\"%s newgun: PICKED UP at %.0f cm: the revolver is owned now and goes into the hand\", TAG, d);\n"
     "    draw();\n"
     "}\n\n"
     "// ---- the gun ----"),
    ("    g_rounds = ammo::rounds(g_gun);\n    swap(false);", "    g_rounds = ammo::rounds(g_gun);\n    save_state();\n    swap(false);"),
    ("    else if (cmd == \"status\") status();",
     "    else if (cmd == \"status\") status();\n"
     "    else if (cmd == \"own\") { g_owned = n != 0; save_state(); LOGI(\"%s newgun: owned %d\", TAG, g_owned ? 1 : 0); }\n"
     "    else if (cmd == \"where\") { ue::Vec3 h{}; ue::Rot r{}; if (gun::controller(controllers::RIGHT, h, r)) LOGI(\"%s newgun: the right hand is at %.0f %.0f %.0f (world)\", TAG, h.x, h.y, h.z); }\n"
     "    else if (cmd == \"pickup\") { if (API::UObject* p = gun::pawn()) make_pickup(p); }"),
    ("bool in_hand() { auto** s = held_slot();",
     "bool owned() { return g_owned; }\n"
     "void request_draw() { if (g_owned) draw(); else LOGI(\"%s newgun: the chest spot is empty: the revolver has not been picked up\", TAG); }\n"
     "void request_away() { away(); }\n"
     "bool in_hand() { auto** s = held_slot();"),
    ("void tick(float delta) {\n    watch();", "void tick(float delta) {\n    if (!g_state_read) read_state();\n    watch();\n    pickup_tick(delta);"),
    ("#include \"ammo.h\"", "#include <cmath>\n\n#include \"ammo.h\"\n#include \"controllers.h\"\n#include \"input.h\""),
])

edit("holsters.cpp", [
    ("    if (pressed && in_spot >= 0 && is_heal_spot(*g_spots[in_spot].def)) {",
     "    // 2026-12-22 (SH2-107): the stand-in revolver's own spot (the chest): a press there draws it, a press there again puts it back\n"
     "    bool at_revolver = false;\n"
     "    if (pressed && in_spot < 0 && have_hand) { TV rp{}; at_revolver = spot_tracking(settings::REVOLVER_SPOT, rp) && dist_cm(hand, rp) < holsterfile::enter_cm(); }\n"
     "    if (at_revolver) {\n"
     "        if (newgun::in_hand()) { newgun::request_away(); g_holding = false; g_holding_spot = -1; say(\"right grip at the chest: the revolver put back\"); }\n"
     "        else if (newgun::owned()) { if (g_heal) g_heal = false; newgun::request_draw(); g_holding = true; g_holding_spot = -1; say(\"right grip at the chest: the revolver drawn\"); }\n"
     "        else say(\"right grip at the chest: no revolver yet\");\n"
     "    } else if (pressed && in_spot >= 0 && is_heal_spot(*g_spots[in_spot].def)) {"),
    ('#include "holsters.h"', '#include "holsters.h"\n#include "newgun.h"'),
])
