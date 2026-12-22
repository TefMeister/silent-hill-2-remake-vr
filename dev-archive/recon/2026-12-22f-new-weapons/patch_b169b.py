"""patch_b169b.py <native/src>: every real shot logs where it ended; a draw with no pistol owned still tries ours alone."""
import io, os, sys
src = sys.argv[1]
def edit(name, pairs):
    p = os.path.join(src, name); s = io.open(p, encoding="utf-8", newline="").read()
    for a, b in pairs:
        if a not in s: sys.exit("%s: not found: %r" % (name, a[:70]))
        s = s.replace(a, b, 1)
    io.open(p, "w", encoding="utf-8", newline="").write(s); print("patched", name)
edit("fire.cpp", [
 ("bool on_fire_performed_pre(API::UFunction*, API::UObject* weapon, void*, void*) {\n    ++g_shots_performed;".replace("\n", "\r\n") if "\r\n" in io.open(os.path.join(src,"fire.cpp"),encoding="utf-8",newline="").read() else "bool on_fire_performed_pre(API::UFunction*, API::UObject* weapon, void*, void*) {\n    ++g_shots_performed;",
  "bool on_fire_performed_pre(API::UFunction*, API::UObject* weapon, void* params, void*) {\n    ++g_shots_performed;\n    if (params != nullptr) {   // 2026-12-22 (SH2-107): where the shot ended (ShootEndWorldLoc), and where the weapon says its line starts\n        ue::Vec3 end{}, start{};\n        std::memcpy(&end, params, sizeof end);\n        ue::call_ret(weapon, L\"GetStartTraceLoc\", {}, start);\n        const double dx = end.x - start.x, dy = end.y - start.y, dz = end.z - start.z;\n        LOGI(\"%s fire: shot line: from %.0f %.0f %.0f to %.0f %.0f %.0f (%.0f cm)\", TAG, start.x, start.y, start.z, end.x, end.y, end.z, std::sqrt(dx * dx + dy * dy + dz * dz));\n    }"),
 ("#include <atomic>", "#include <atomic>\n#include <cmath>\n#include <cstring>"),
])
edit("newgun.cpp", [
 ("        else if (g_draw_wait <= 0.0f) LOGW(\"%s newgun: draw: the game's pistol never came into the slot: given up\", TAG);",
  "        else if (g_draw_wait <= 0.0f) { LOGW(\"%s newgun: draw: the game's pistol never came into the slot (not owned?): ours alone, if its class is loaded\", TAG); finish_draw(); }"),
])
