"""roadwalk.py <a log of a real walk> <places-static.txt> [from HH:MM:SS] [to HH:MM:SS] [stops]
James taken along a walk that was really made: the `place:` lines of an old log, one after the other, so the game loads its
streets on the way as it did then. (SH2-065: only cables that load WHILE he walks had the fault; a loaded save does not show it.)
At `stops` places on the way (default 10) he stands still until the mod has counted again, and its count is put beside what
the level files say (expect.py), counted only over the levels the game has loaded at that moment (asked through the connector;
the number for all levels stands behind it: in the town far streets are not loaded until he is nearer). Needs the game in play and the connector (port 8899). Moves him only; writes nothing in the game."""
import math, os, re, sys, time, urllib.parse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar"))
import ue

log, places = sys.argv[1], sys.argv[2]
t0 = sys.argv[3] if len(sys.argv) > 3 else "17:06:21"
t1 = sys.argv[4] if len(sys.argv) > 4 else "17:25:30"
stops = int(sys.argv[5]) if len(sys.argv) > 5 else 10
STEP_CM, STEP_S, STAND_S = 400.0, float(os.environ.get("STEP_S", "0.12")), 9.0      # 4 m at a time; the town needs STEP_S=0.6 (it loads behind him otherwise); a scan every 3 s and a count every 0.5 s: 9 s is enough for both
OUT = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping", "log.txt")

trail = []
for l in open(log, encoding="utf-8", errors="replace"):
    m = re.search(r"place: James at (-?\d+) (-?\d+) (-?\d+);", l)
    if not m or not (t0 <= l[12:20] <= t1): continue
    p = tuple(map(int, m.groups()))
    if p != (0, 0, 0) and (not trail or math.dist(trail[-1], p) >= STEP_CM): trail.append(p)
keep, sys.argv = sys.argv, ["expect.py", log, places]
import expect
sys.argv = keep


def loaded_levels():
    got = ue.get("/api/explorer/objects_by_class?limit=600&className=" + urllib.parse.quote("Class /Script/Engine.Level"))
    return {o["fullName"].split(".")[-2] for o in got["results"]}


every = max(1, len(trail) // stops)
print(len(trail), "steps,", stops, "stops, about", round(len(trail) * (STEP_S + 0.05) + stops * STAND_S), "s", flush=True)

pawn = ue.pawn()
bad = 0
for i, (x, y, z) in enumerate(trail):
    if not ue.setloc(pawn, x, y, z + 15):
        pawn = ue.pawn(); ue.setloc(pawn, x, y, z + 15)
    time.sleep(STEP_S)
    if i % every != every - 1: continue
    for _ in range(int(STAND_S / 0.5)):          # held there: the ground may not be loaded yet
        ue.setloc(pawn, x, y, z + 5); time.sleep(0.5)
    new = open(OUT, "rb").read().decode("utf-8", "replace")          # the whole log: the mod writes a line only when its count changes
    got = re.findall(r"wirepaint: (\d+) spans handed to the pass \((\d+) within.*?, (\d+) cables", new)
    near, there = expect.near((x, y, z)), loaded_levels()
    want, everywhere = sum(n for lev, n in near.items() if lev in there), sum(near.values())
    have = int(got[-1][1]) if got else None
    ok = have is not None and abs(have - want) <= max(4, 0.05 * want)
    bad += not ok
    print("%s  %6d %6d %5d  counted %s, the loaded levels hold %d  %s   (all levels: %d; not loaded: %s)" % (time.strftime("%H:%M:%S"), x, y, z, have, want, "ok" if ok else "<-- NOT THE SAME", everywhere,
          ", ".join(sorted(l.replace("Lv_", "").replace("_Static", "") for l in near if l not in there)) or "none"), flush=True)
print("DONE:", "every stop the same" if bad == 0 else "%d stop(s) not the same" % bad)
