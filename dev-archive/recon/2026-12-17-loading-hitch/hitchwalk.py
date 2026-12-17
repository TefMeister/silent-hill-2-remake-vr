"""hitchwalk.py <label> <seconds out> [run] : James goes out along the street and comes back (the stick, forward then
back, `run` holds the sprint button), and every 0.5 s a line: wall clock, his place, paused / the pad box.

Made 2026-12-17 for [ID SH2-064]: Tefa, worn: "parts of the road where the whole game just like stutters for just a
little tiny bit and a reflective part on a road changes ... worse when i run". The frame times come from the pretend
headset's own frame recorder, started beside this (it has every frame; the plugin's alive line is a 5 s average).
This file only says WHERE James was WHEN, so a slow frame can be put on the map, and it keeps the pad box away.
A reading with a pause or the box in it is marked, never hidden. It stops when James is hurt (measure.check).
"""
import os, sys, time, json
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-09f-first-person", "2026-12-10d-less-to-draw", "2026-12-10i-cores-test-2"):
    sys.path.insert(0, os.path.join(R, d))
import pressrun as p, unpause, measure as m
ue = p.ue
STEP_S = 5.0          # one stick command lasts this long (the pad box came about once per command on 2026-12-11)
SAMPLE_S = 0.5


def clean():
    """Box away, pause away; True when something had to be cleared."""
    did = False
    if m.box_up():
        ue.post("/api/input/key", {"key": "enter", "eventType": "tap"}); time.sleep(1.5); did = True
    if unpause.paused():
        for a in unpause.menu(): ue.call(a, "ReturnToGame")
        time.sleep(1.0); did = True
        if unpause.paused():
            ue.call(unpause.gs, "SetGamePaused", {"WorldContextObject": ue.pawn(), "bPaused": False}); time.sleep(0.5)
    return did


def leg(name, y, seconds, run, out):
    t_end = time.time() + seconds
    while time.time() < t_end:
        body = {"leftStick": {"x": 0, "y": y}, "duration": STEP_S}
        if run: body["buttons"] = {"leftShoulder": True}
        ue.post("/api/input/gamepad", body)
        t_step = time.time() + STEP_S
        while time.time() < t_step:
            try: x, yy, z = ue.loc(ue.pawn())
            except Exception: x = yy = z = float("nan")
            out.append((time.time(), name, x, yy, z))
            time.sleep(SAMPLE_S)
        if clean():
            out.append((time.time(), name + " BOX-OR-PAUSE-CLEARED", 0, 0, 0)); print("  (box or pause cleared in %s)" % name, flush=True)


if __name__ == "__main__":
    label, secs = sys.argv[1], float(sys.argv[2]); run = "run" in sys.argv[3:]
    pos0 = p.log_len(); clean(); rows = []
    print("start %s at %.2f, James at %s, %s" % (label, time.time(), [round(v) for v in ue.loc(ue.pawn())], "running" if run else "walking"), flush=True)
    leg("out", 1, secs, run, rows); leg("back", -1, secs, run, rows)
    m.check(p.log_from(pos0))
    with open(os.path.join(H, "walk-%s.tsv" % label), "w") as f:
        f.write("unix\tclock\tleg\tx\ty\tz\n")
        for t, n, x, y, z in rows: f.write("%.2f\t%s\t%s\t%.0f\t%.0f\t%.0f\n" % (t, time.strftime("%H:%M:%S", time.localtime(t)), n, x, y, z))
    a, b = rows[0], max(rows, key=lambda r: (r[2] - rows[0][2]) ** 2 + (r[3] - rows[0][3]) ** 2 if r[2] == r[2] else 0)
    print("end %s at %.2f: furthest %.0f cm from the start, back at %s; %d samples; cleared %d time(s)" % (
        label, time.time(), ((b[2] - a[2]) ** 2 + (b[3] - a[3]) ** 2) ** 0.5, [round(v) for v in ue.loc(ue.pawn())], len(rows),
        sum(1 for r in rows if "CLEARED" in r[1])), flush=True)
