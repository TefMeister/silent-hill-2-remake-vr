"""glide.py <label> <mode> [passes] : moves James along the town-start street by setting his place in small steps
at running speed, while the pretend headset's frame recorder (started beside this) has every frame. Writes
glide-<label>.tsv: wall clock, pass, leg, place. [ID SH2-064] [ID SH2-015]

Why a glide: 2026-12-17 James could not be walked at all this run (the connector's stick, the keyboard and the
game's own AddMovementInput all moved him 0 cm; the 2026-12-11 notes say 22 cm in ten minutes). The town streams in
by the player's place, so a glide still tests the loading stutter Tefa saw ("parts of the road where the whole game
just like stutters ... worse when i run").

mode:
  glide    out along -Y and back (STREET_CM each way), at SPEED_CMS, `passes` times. A stutter on the first pass
           and not the later ones = something loaded the first time (streaming); on every pass = not loading.
  control  the same number of place-setting calls, all to the start point (James does not move): what the calls
           themselves cost. Measured first, because 2026-12-17 showed the connector's own calls make stalls.
Only cheap calls during the glide (one set-place per step, no object scans, no box checks); the box and pause are
checked between passes only.
"""
import os, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-09f-first-person", "2026-12-10d-less-to-draw", "2026-12-10i-cores-test-2"):
    sys.path.insert(0, os.path.join(R, d))
import pressrun as p, unpause, measure as m
ue = p.ue

START = (3243.0, 47233.0, 107.0)   # the town start, at the big map (save town-start-big-map)
STREET_CM = 3400.0                 # a line trace at chest height found 37 m open along -Y (2026-12-17)
SPEED_CMS = 550.0                  # about James's run
STEP_S = 0.04


def between():
    if m.box_up():
        ue.post("/api/input/key", {"key": "enter", "eventType": "tap"}); time.sleep(1.5); print("  (pad box cleared)", flush=True)
    if unpause.paused():
        for a in unpause.menu(): ue.call(a, "ReturnToGame")
        time.sleep(1.0)
        if unpause.paused(): ue.call(unpause.gs, "SetGamePaused", {"WorldContextObject": ue.pawn(), "bPaused": False})
        print("  (pause cleared)", flush=True)


def face(yaw):
    pc = ue.get("/api/player")["controller"]["address"]; rot = {"Pitch": 0.0, "Yaw": yaw, "Roll": 0.0}
    ue.call(ue.pawn(), "K2_SetActorRotation", {"NewRotation": rot, "bTeleportPhysics": True})
    ue.call(pc, "SetControlRotation", {"NewRotation": rot})


def leg(pawn, y0, y1, rows, tag, move=True):
    n = max(1, int(abs(y1 - y0) / SPEED_CMS / STEP_S)); t_next = time.time()
    for i in range(n + 1):
        y = y0 + (y1 - y0) * i / n if move else START[1]
        ue.setloc(pawn, START[0], y, START[2]); rows.append((time.time(), tag, START[0], y))
        t_next += STEP_S; time.sleep(max(0.0, t_next - time.time()))


if __name__ == "__main__":
    label, mode = sys.argv[1], sys.argv[2]; passes = int(sys.argv[3]) if len(sys.argv) > 3 else 2
    pos0 = p.log_len(); between(); pawn = ue.pawn(); rows = []
    ue.setloc(pawn, *START); face(-90.0); time.sleep(2.0)
    print("start %s %s at %s" % (label, mode, time.strftime("%H:%M:%S")), flush=True)
    for k in range(passes):
        face(-90.0); leg(pawn, START[1], START[1] - STREET_CM, rows, "p%d-out" % (k + 1), mode == "glide")
        face(90.0); leg(pawn, START[1] - STREET_CM, START[1], rows, "p%d-back" % (k + 1), mode == "glide")
        print("  pass %d done %s, James at %s" % (k + 1, time.strftime("%H:%M:%S"), [round(v) for v in ue.loc(pawn)]), flush=True)
        between(); time.sleep(3.0)
    ue.setloc(pawn, *START)
    with open(os.path.join(H, "glide-%s.tsv" % label), "w") as f:
        f.write("unix\tclock\tleg\tx\ty\n")
        for t, tag, x, y in rows: f.write("%.3f\t%s\t%s\t%.0f\t%.0f\n" % (t, time.strftime("%H:%M:%S", time.localtime(t)), tag, x, y))
    m.check(p.log_from(pos0))
    stalls = [l[12:24] + " " + l.split("stall:")[1].strip() for l in p.log_from(pos0).splitlines() if "stall:" in l]
    print("end %s %s; %d steps; the plugin's stall lines: %s" % (label, time.strftime("%H:%M:%S"), len(rows), stalls or "none"), flush=True)
