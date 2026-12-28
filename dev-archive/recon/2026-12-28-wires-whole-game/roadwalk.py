"""roadwalk.py <a log of a real walk> <places-static.txt> [from HH:MM:SS] [to HH:MM:SS] [stops]
James taken along a walk that was really made: the `place:` lines of an old log, one after the other, so the game loads its
streets on the way as it did then. (SH2-065: only cables that load WHILE he walks had the fault; a loaded save does not show it.)
At `stops` places on the way (default 10) he stands still until the mod has counted again, and its count is put beside what
the level files say (expect.py). Needs the game in play and the connector (port 8899). Moves him only; writes nothing in the game."""
import math, os, re, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar"))
import ue

log, places = sys.argv[1], sys.argv[2]
t0 = sys.argv[3] if len(sys.argv) > 3 else "17:06:21"
t1 = sys.argv[4] if len(sys.argv) > 4 else "17:25:30"
stops = int(sys.argv[5]) if len(sys.argv) > 5 else 10
STEP_CM, STEP_S, STAND_S = 400.0, 0.12, 9.0      # 4 m at a time; a scan every 3 s and a count every 0.5 s: 9 s is enough for both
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
every = max(1, len(trail) // stops)
print(len(trail), "steps,", stops, "stops, about", round(len(trail) * (STEP_S + 0.05) + stops * STAND_S), "s", flush=True)

pawn = ue.pawn()
bad = 0
for i, (x, y, z) in enumerate(trail):
    if not ue.setloc(pawn, x, y, z + 15):
        pawn = ue.pawn(); ue.setloc(pawn, x, y, z + 15)
    time.sleep(STEP_S)
    if i % every != every - 1: continue
    at = os.path.getsize(OUT)
    for _ in range(int(STAND_S / 0.5)):          # held there: the ground may not be loaded yet
        ue.setloc(pawn, x, y, z + 5); time.sleep(0.5)
    new = open(OUT, "rb").read()[at:].decode("utf-8", "replace")
    got = re.findall(r"wirepaint: (\d+) spans handed to the pass \((\d+) within.*?, (\d+) cables", new)
    want = sum(expect.near((x, y, z)).values())
    have = int(got[-1][1]) if got else None
    ok = have is not None and abs(have - want) <= max(4, 0.05 * want)
    bad += not ok
    print("%s  %6d %6d %5d  counted %s, the level files say %d  %s" % (time.strftime("%H:%M:%S"), x, y, z, have, want, "ok" if ok else "<-- NOT THE SAME"), flush=True)
print("DONE:", "every stop the same" if bad == 0 else "%d stop(s) not the same" % bad)
