"""route.py <label> <secs> [passes=2] [walk]: James runs (or walks) down the town-start street and back, steered by the pretend head.

From the save town-start-big-map. James is put on the start spot, the pretend head is turned to face down the street
(head yaw +90 degrees = the game's -Y there, measured 2026-12-26: 5.2 m in 4 s of walking), the left stick is held
forward for <secs>, then the head is turned round and he comes back the same way. His place every 0.5 s goes to
route-<label>.tsv (the same columns as vbhitch.py's files, so legs.py reads both). The stutter recorder
(sh2vr_hitchlog.txt in the profile) must be on. Only cheap calls while he moves: one place read every half second.
[ID SH2-064] [ID SH2-049]
"""
import os, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-03b-graded-bar", "2026-12-17-loading-hitch", "2026-12-10d-less-to-draw", "2026-12-09d-b065-load-screen",
          "2026-12-09f-first-person", "2026-12-03c-no-warp-72"):
    sys.path.insert(0, os.path.join(R, d))
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
import ue, vb_sim, vbwalk, measure as m

START = (3243.0, 47233.0, 107.2)
OUT_YAW, BACK_YAW = 90.0, -90.0
LOG = m.LOG


def leg(tag, yaw, secs, run, rows, pawn):
    vb_sim.head(0.0, 1.7, 0.0, yaw, -5.0); time.sleep(1.5)
    vbwalk.send(left=dict(stick=(0, 1), stick_click=False)); time.sleep(0.3)
    if run:   # the run is a click of the stick while walking (KNOWN.md 2026-12-25)
        vbwalk.send(left=dict(stick=(0, 1), stick_click=True)); time.sleep(0.25)
        vbwalk.send(left=dict(stick=(0, 1), stick_click=False))
    t_end = time.time() + secs
    while time.time() < t_end:
        try: x, y, z = ue.loc(pawn)
        except Exception: x = y = z = float("nan")
        rows.append((time.time(), tag, x, y, z)); time.sleep(0.5)
    vbwalk.release(); time.sleep(0.5)


if __name__ == "__main__":
    label, secs = sys.argv[1], float(sys.argv[2])
    passes = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[3].isdigit() else 2
    run = "walk" not in sys.argv[3:]
    pawn = ue.pawn(); rows = []; pos0 = os.path.getsize(LOG)
    ue.setloc(pawn, *START); time.sleep(1.0)
    print("start", label, time.strftime("%H:%M:%S"), flush=True)
    for k in range(passes):
        leg("p%d-out" % (k + 1), OUT_YAW, secs, run, rows, pawn)
        leg("p%d-back" % (k + 1), BACK_YAW, secs, run, rows, pawn)
        print("  pass %d ended %s at %s" % (k + 1, time.strftime("%H:%M:%S"), [round(v) for v in ue.loc(pawn)]), flush=True)
    out = os.path.join(H, "route-%s.tsv" % label)
    with open(out, "w") as f:
        f.write("unix\tclock\tleg\tx\ty\tz\n")
        for t, n, x, y, z in rows: f.write("%.2f\t%s\t%s\t%.0f\t%.0f\t%.0f\n" % (t, time.strftime("%H:%M:%S", time.localtime(t)), n, x, y, z))
    far = max(((r[2] - START[0]) ** 2 + (r[3] - START[1]) ** 2) ** 0.5 for r in rows if r[2] == r[2])
    turn = [r for r in rows if r[1] == "p1-out"][-1]
    print("end", label, time.strftime("%H:%M:%S"), "furthest %.0f cm, the turn at %.0f %.0f %.0f" % (far, turn[2], turn[3], turn[4]), flush=True)
    m.check(m.read_from(pos0))   # James hurt during it = exit with the loud line
    print(out)
