"""patch_b172.py <native/src>: the hand edits of b172 outside the new files (kept as the record of what changed where).
- holsters.cpp: the chest spot out; a gun spot with two guns draws on the grip's release (short) or after a hold (long);
- settings.h: REVOLVER_SPOT out, the long press's numbers and table in;
- revolver.cpp: the reload takes the revolver's OWN ammo (newgun's count), never the pistol's;
- fire.cpp: the "shot line" log line out (its parameter read 0 0 0 for every shot)."""
import io, os, sys
src = sys.argv[1]
def edit(name, pairs):
    p = os.path.join(src, name); s = io.open(p, encoding="utf-8", newline="").read(); crlf = "\r\n" in s; s = s.replace("\r\n", "\n")
    for a, b in pairs:
        if a not in s: sys.exit("%s: not found: %r" % (name, a[:90]))
        if s.count(a) != 1: sys.exit("%s: found %d times: %r" % (name, s.count(a), a[:90]))
        s = s.replace(a, b, 1)
    io.open(p, "w", encoding="utf-8", newline="").write(s.replace("\n", "\r\n") if crlf else s); print("patched", name)
def cut(name, start, end, new):
    p = os.path.join(src, name); s = io.open(p, encoding="utf-8", newline="").read(); crlf = "\r\n" in s; s = s.replace("\r\n", "\n")
    if s.count(start) != 1: sys.exit("%s: start found %d times: %r" % (name, s.count(start), start[:90]))
    i = s.index(start); j = s.index(end, i)
    s = s[:i] + new + s[j:]
    io.open(p, "w", encoding="utf-8", newline="").write(s.replace("\n", "\r\n") if crlf else s); print("cut    ", name)

# ---- settings.h ----
cut("settings.h", "// 2026-12-22 (SH2-107): the stand-in revolver's own spot, apart from the table", "constexpr const wchar_t* MELEE_ROW",
"""// 2026-12-22 (SH2-107 part 3; Tefa the same day: "so extra gunsm long press RG in respective areas. short press for
// tommy gun, long for rifle. short pistol long revolver, short shotgun long lever action sawn off."): a gun spot holds
// TWO guns. The right grip let go before HOLSTER_LONG_PRESS_S = the short press's gun; kept held that long = the long
// press's gun, with a longer buzz the moment it trips. A spot whose second gun is not owned yet draws at the press as
// before (nothing to tell apart), and a press with that spot's own gun in hand still puts it back at once.
//   right hip: short = the pistol, long = the revolver;  right shoulder: short = the shotgun, long = the sawn-off;
//   left shoulder: short = the tommy gun, long = the rifle (until the tommy gun exists both are the rifle).
// The chest spot of b170 / b171 (REVOLVER_SPOT 0 / -15 / 18) is gone.
constexpr float HOLSTER_LONG_PRESS_S = 0.4f;
constexpr float HOLSTER_LONG_BUZZ_S = 0.18f;   // the buzz when the long press trips (the short draw's is BUZZ_S)
// the plugin's own gun on each spot's LONG press, by the spot's place in HOLSTER_SPOTS ("" = none yet).
// To come: "sawn-off" at the right shoulder; the left shoulder is the other way round (the NEW gun, the tommy gun,
// takes the short press and the game's rifle moves to the long one): that needs a short-press entry here too.
constexpr const char* HOLSTER_LONG_GUN[] = {"revolver", "", "", "", ""};
""")

# ---- holsters.cpp ----
edit("holsters.cpp", [
 ("int g_holding_spot = -1;\n", "int g_holding_spot = -1;\nint g_press_spot = -1;             // SH2-107: a press at a spot with two guns waits here: let go = the short one, held = the long one\nfloat g_press_s = 0.0f;\n"),
 # the chest spot out
 ("""    // 2026-12-22 (SH2-107): the stand-in revolver's own spot (the chest): a press there draws it, a press there again puts it back
    bool at_revolver = false;
    if (pressed && in_spot < 0 && have_hand) { TV rp{}; at_revolver = spot_tracking(settings::REVOLVER_SPOT, rp) && dist_cm(hand, rp) < holsterfile::enter_cm(); }
    if (at_revolver) {
        if (newgun::in_hand()) { newgun::request_away(); g_holding = false; g_holding_spot = -1; say("right grip at the chest: the revolver put back"); }
        else if (newgun::owned()) { if (g_heal) g_heal = false; newgun::request_draw(); g_holding = true; g_holding_spot = -1; say("right grip at the chest: the revolver drawn"); }
        else say("right grip at the chest: no revolver yet");
    } else if (pressed && in_spot >= 0 && is_heal_spot(*g_spots[in_spot].def)) {
""", "    if (pressed && in_spot >= 0 && is_heal_spot(*g_spots[in_spot].def)) {\n"),
 # a weapon spot: its own gun back, two guns = wait for the let-go or the hold, else draw now
 ("""        if (own) {
            const bool ok = unequip();
            std::snprintf(line, sizeof line, "right grip at the %s: %s the %s", narrow(s.name).c_str(), ok ? "put back" : "could not put back", in_hand.c_str());
            if (ok) { g_holding = false; g_holding_spot = -1; gun::buzz(controllers::RIGHT, settings::BUZZ_DENY_AMP, settings::BUZZ_S); }
        } else {
            std::string what = narrow(s.row);
            const bool ok = equip(s, what);
            if (ok) { g_holding = true; g_holding_spot = in_spot; gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S); }
            std::snprintf(line, sizeof line, "right grip at the %s: %s %s (had: %s)", narrow(s.name).c_str(), ok ? "drew the" : "could not draw the", what.c_str(), in_hand.c_str());
            // 2026-10-31 evening: after the shotgun ran empty on 10-31 every draw was refused; say what state the game was in
            if (!ok && g_refusals_logged++ < 5) LOGI("%s holsters: the game refused the draw; its combat state: %s", TAG, fire::combat_state().c_str());
        }
        say(line);
""", """        g_press_spot = -1;
        if (long_gun_in_hand(in_spot)) {   // SH2-107: the spot's second gun (the plugin's own) goes back like the first
            newgun::request_away();
            g_holding = false; g_holding_spot = -1;
            gun::buzz(controllers::RIGHT, settings::BUZZ_DENY_AMP, settings::BUZZ_S);
            std::snprintf(line, sizeof line, "right grip at the %s: put back the %s", narrow(s.name).c_str(), settings::HOLSTER_LONG_GUN[in_spot]);
        } else if (own) {
            const bool ok = unequip();
            std::snprintf(line, sizeof line, "right grip at the %s: %s the %s", narrow(s.name).c_str(), ok ? "put back" : "could not put back", in_hand.c_str());
            if (ok) { g_holding = false; g_holding_spot = -1; gun::buzz(controllers::RIGHT, settings::BUZZ_DENY_AMP, settings::BUZZ_S); }
        } else if (long_gun_owned(in_spot)) {
            // two guns live here: the let-go (short) or the hold (long) decides, below
            g_press_spot = in_spot;
            g_press_s = 0.0f;
            std::snprintf(line, sizeof line, "right grip at the %s: let go = the %s, kept held %.1f s = the %s", narrow(s.name).c_str(), narrow(s.row).c_str(), settings::HOLSTER_LONG_PRESS_S, settings::HOLSTER_LONG_GUN[in_spot]);
        } else {
            draw_short(in_spot, line, sizeof line);
        }
        say(line);
"""),
 ("""    if (g_heal_search_s > 0.0f) g_heal_search_s -= delta;
    const bool rt = input::right_trigger();
""", """    // SH2-107: a spot with two guns: the grip let go = the short press's gun; held HOLSTER_LONG_PRESS_S = the long one
    // (wherever the hand is by then: the press was in the spot)
    if (g_press_spot >= 0) {
        const int sp = g_press_spot;
        if (!grip) { g_press_spot = -1; draw_short(sp, line, sizeof line); say(line); }
        else if ((g_press_s += delta) >= settings::HOLSTER_LONG_PRESS_S) { g_press_spot = -1; draw_long(sp, line, sizeof line); say(line); }
    }

    if (g_heal_search_s > 0.0f) g_heal_search_s -= delta;
    const bool rt = input::right_trigger();
"""),
 ("    if (pawn == nullptr) { g_started = false; g_pawn_seen = nullptr; g_holding = false;", "    if (pawn == nullptr) { g_started = false; g_pawn_seen = nullptr; g_press_spot = -1; g_holding = false;"),
 ("    if (pawn != g_pawn_seen) { g_pawn_seen = pawn; g_started = false; g_holding = false;", "    if (pawn != g_pawn_seen) { g_pawn_seen = pawn; g_started = false; g_press_spot = -1; g_holding = false;"),
 ("                      ammo::rounds(w), ammo::clip_size(w), ammo::carried(w));", "                      ammo::rounds(w), ammo::clip_size(w), newgun::in_hand() ? newgun::carried() : ammo::carried(w));   // the revolver's own ammo"),
 # the helpers, at the end of the file's private part
 ("""} // namespace

bool holding() { return g_holding; }
""", """
// ---- SH2-107: a spot's second gun (the plugin's own), and the two draws ----
bool long_gun_is(int spot, const char* name) { return spot >= 0 && spot < settings::HOLSTER_SPOT_COUNT && std::string_view(settings::HOLSTER_LONG_GUN[spot]) == name; }
bool long_gun_owned(int spot) { return long_gun_is(spot, "revolver") && newgun::owned(); }
bool long_gun_in_hand(int spot) { return long_gun_is(spot, "revolver") && newgun::in_hand(); }
// how many of an item James carries (-1 = could not be asked): a weapon he owns counts [hypothesis: weapons are given
// through the same component's CollectItem, modding-notes/2026-12-22f; not read back yet]
int item_count(const API::FName& row) {
    auto** items = ue::prop<API::UObject*>(gun::pawn(), L"Items");
    int32_t n = -1;
    if (items == nullptr || !ue::alive(*items) || !ue::call_ret(*items, L"GetItemCount", {row}, n)) return -1;
    return n;
}
void draw_long(int spot, char* line, size_t size) {
    newgun::request_draw();
    g_holding = true;
    g_holding_spot = spot;
    gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::HOLSTER_LONG_BUZZ_S);
    std::snprintf(line, size, "right grip HELD at the %s: the long press: the %s drawn", narrow(g_spots[spot].def->name).c_str(), settings::HOLSTER_LONG_GUN[spot]);
}
void draw_short(int spot, char* line, size_t size) {
    const auto& s = *g_spots[spot].def;
    const std::string had = equipped_name(weapon_manager());
    std::string what = narrow(s.row);
    const bool ok = equip(s, what);
    if (ok) { g_holding = true; g_holding_spot = spot; gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S); }
    else if (long_gun_owned(spot) && item_count(ue::name(s.row)) == 0) {
        // James has no gun of the game's for this spot yet, but he has ours: the short press draws that (as a long
        // press for a gun not owned does the short press's draw)
        draw_long(spot, line, size);
        LOGI("%s holsters: the game has no %s to draw: the spot's other gun instead", TAG, what.c_str());
        return;
    }
    std::snprintf(line, size, "right grip at the %s: %s %s (had: %s)", narrow(s.name).c_str(), ok ? "drew the" : "could not draw the", what.c_str(), had.c_str());
    // 2026-10-31 evening: after the shotgun ran empty on 10-31 every draw was refused; say what state the game was in
    if (!ok && g_refusals_logged++ < 5) LOGI("%s holsters: the game refused the draw; its combat state: %s", TAG, fire::combat_state().c_str());
}

} // namespace

bool holding() { return g_holding; }
"""),
])

# ---- revolver.cpp: its own ammo ----
edit("revolver.cpp", [
 ("            const int have = ammo::carried(w);", "            const int have = newgun::carried();   // 2026-12-22 (part 3): its OWN ammo, the plugin's count, never the pistol's"),
 ("            const int before = ammo::rounds(w), carried_before = ammo::carried(w);\n            const int taken = ammo::take_carried(w, 1);\n            if (taken == 1 || carried_before < 0) {",
  "            const int before = ammo::rounds(w), carried_before = newgun::carried();\n            const int taken = newgun::take_carried(1);\n            if (taken == 1) {"),
 ("ammo::rounds(w), ammo::clip_size(w), carried_before, ammo::carried(w));", "ammo::rounds(w), ammo::clip_size(w), carried_before, newgun::carried());"),
 ("            } else LOGI(\"%s revolver: the game gave no round (carried %d)\", TAG, carried_before);", "            } else LOGI(\"%s revolver: no round of its own left (carried %d)\", TAG, carried_before);"),
 ("            else if (have == 0) LOGI(\"%s revolver: no rounds carried: nothing to take\", TAG);", "            else if (have <= 0) LOGI(\"%s revolver: none of its own rounds carried: nothing to take\", TAG);"),
])

# ---- fire.cpp: the shot line out ----
cut("fire.cpp", "    if (params != nullptr) {   // 2026-12-22 (SH2-107): where the shot ended", "    {   // SH2-103: a long gun's shot is told to the pack", "")
