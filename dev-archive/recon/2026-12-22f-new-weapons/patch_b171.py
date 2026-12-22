"""patch_b171.py <native/src>: the chest spot higher (clear of the right hip's leave ring); a grip on the pickup is the pickup's alone."""
import io, os, sys
src = sys.argv[1]
def edit(name, pairs):
    p = os.path.join(src, name); s = io.open(p, encoding="utf-8", newline="").read(); crlf = "\r\n" in s; s = s.replace("\r\n", "\n")
    for a, b in pairs:
        if a not in s: sys.exit("%s: not found: %r" % (name, a[:80]))
        s = s.replace(a, b, 1)
    io.open(p, "w", encoding="utf-8", newline="").write(s.replace("\n", "\r\n") if crlf else s); print("patched", name)
edit("settings.h", [("constexpr HolsterSpot REVOLVER_SPOT = {L\"chest\", 0.0, -25.0, 15.0, L\"\"};",
  "// b171: 0 / -25 / 15 lay 22 cm from the right hip, inside its 26 cm leave ring (the hip took the press): 0 / -15 / 18 is 29 cm\n// from both hips and 32 cm from both shoulders.\nconstexpr HolsterSpot REVOLVER_SPOT = {L\"chest\", 0.0, -15.0, 18.0, L\"\"};")])
edit("newgun.h", [("bool owned();", "bool pickup_in_reach();  // the right hand is within reach of the lying revolver: a right grip is the pickup's, not a holster's\nbool owned();")])
edit("newgun.cpp", [("bool owned() { return g_owned; }",
  "bool pickup_in_reach() {\n    if (g_owned || !ue::alive(g_pickup_root)) return false;\n    ue::Vec3 hand{}; ue::Rot hr{};\n    if (!gun::controller(controllers::RIGHT, hand, hr)) return false;\n    const double dx = hand.x - g_pickup_at.x, dy = hand.y - g_pickup_at.y, dz = hand.z - g_pickup_at.z;\n    return std::sqrt(dx * dx + dy * dy + dz * dz) <= PICKUP_REACH_CM;\n}\nbool owned() { return g_owned; }")])
edit("holsters.cpp", [("    const bool pressed = grip && !g_grip_was && !rhbolt::claims_rg();",
  "    const bool pressed = grip && !g_grip_was && !rhbolt::claims_rg() && !newgun::pickup_in_reach();   // 2026-12-22 (SH2-107): a grip on the lying revolver takes it, nothing else")])
