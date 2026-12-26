"""follow_real.py <label> <scout tsv> [passes=1] [walk]: follow.py for the REAL headset lying on the desk (no VR Bench, no pretend head).

The view cannot be turned there, so James is steered by the DIRECTION OF THE STICK of VR Bench's robot controller (vrbench.py start <exe> BEFORE the game): the stick's
angle is the wanted world heading minus the heading a straight push gives (FWD, learned again at every half second from
how he really moved; it starts at the view's -15 degrees). Run = a click of the stick, again while he is
slower than 2.5 m/s. Same waypoints, same files and the same legs as follow.py, so legs.py reads both.
[ID SH2-064] [ID SH2-049]   2026-12-26
"""
import math, os, sys, time
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-03b-graded-bar", "2026-12-17-loading-hitch", "2026-12-10d-less-to-draw", "2026-12-09d-b065-load-screen",
          "2026-12-09f-first-person", "2026-12-03c-no-warp-72"):
    sys.path.insert(0, os.path.join(R, d))
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
import ue, vbwalk, measure as m

GAP_CM, NEAR_CM, GIVE_UP_S = 300.0, 150.0, 8.0
FWD = [-131.0]          # the world heading (atan2(dy, dx), degrees) of a straight push of the stick
run_i = [0]; stuck = [0]


def waypoints(tsv):
    pts = []
    with open(tsv) as f:
        next(f)
        for row in f:
            c = row.split("\t"); p = (float(c[2]), float(c[3]), float(c[4]))
            if not pts or math.hypot(p[0] - pts[-1][0], p[1] - pts[-1][1]) >= GAP_CM: pts.append(p)
    return pts


def push(angle, click=False):
    """angle = degrees to the right of straight ahead. The stick is VR Bench's robot controller (the connector's pad only reaches
    the game while its window is in front, measured 2026-12-26: 10 minutes of pushes, James never moved)."""
    a = math.radians(angle); st = (round(math.sin(a), 3), round(math.cos(a), 3))
    if click:
        vbwalk.send(left=dict(stick=st, stick_click=True)); time.sleep(0.2)
    vbwalk.send(left=dict(stick=st, stick_click=False))


def leg(tag, pts, run, rows, pawn):
    skipped = 0; last = None; last_t = 0.0; last_angle = None; slow = 0
    for wp in pts:
        t0 = time.time()
        while True:
            now = ue.loc(pawn); t = time.time(); rows.append((t, tag, now[0], now[1], now[2]))
            if last is not None and last_angle is not None:
                d = math.hypot(now[0] - last[0], now[1] - last[1])
                if d > 60.0:   # he moved: learn what a straight push means
                    seen = math.degrees(math.atan2(now[1] - last[1], now[0] - last[0])) - last_angle
                    diff = (seen - FWD[0] + 180.0) % 360.0 - 180.0
                    FWD[0] += 0.5 * diff
                slow = slow + 1 if d < 250.0 * (t - last_t) else 0
            if math.hypot(wp[0] - now[0], wp[1] - now[1]) < NEAR_CM: break
            if t - t0 > GIVE_UP_S: skipped += 1; break
            want = math.degrees(math.atan2(wp[1] - now[1], wp[0] - now[0]))
            angle = (want - FWD[0] + 180.0) % 360.0 - 180.0
            if last is not None and math.hypot(now[0] - last[0], now[1] - last[1]) < 15.0:   # blocked: a step to one side, then the other
                stuck[0] += 1; angle += 70.0 if (stuck[0] // 2) % 2 == 0 else -70.0
            press = bool(run and last is not None and slow >= 3)   # walking first, then the click that makes it a run
            if press: run_i[0] += 1; slow = 0
            push(angle, press)
            last, last_t, last_angle = now, t, angle
            time.sleep(0.5)
    vbwalk.release(); time.sleep(0.8)
    return skipped


if __name__ == "__main__":
    label, tsv = sys.argv[1], sys.argv[2]
    passes = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[3].isdigit() else 1
    run = "walk" not in sys.argv[3:]
    pts = waypoints(tsv); pawn = ue.pawn(); rows = []; pos0 = os.path.getsize(m.LOG)
    ue.setloc(pawn, pts[0][0], pts[0][1], pts[0][2] + 5.0); time.sleep(1.0)
    a = ue.loc(pawn); t = time.time()   # which way is a straight push? (the view lies wherever the headset lies: -131 degrees on 2026-12-26)
    while time.time() - t < 1.2: push(0.0); time.sleep(0.3)
    vbwalk.release(); time.sleep(0.4); b = ue.loc(pawn)
    if math.hypot(b[0] - a[0], b[1] - a[1]) > 60.0: FWD[0] = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
    else: print("  the calibration push moved him only %.0f cm: starting from %.0f degrees" % (math.hypot(b[0] - a[0], b[1] - a[1]), FWD[0]), flush=True)
    ue.setloc(pawn, pts[0][0], pts[0][1], pts[0][2] + 5.0); time.sleep(1.0)
    print("start", label, time.strftime("%H:%M:%S"), "%d waypoints" % len(pts), flush=True)
    for k in range(passes):
        s1 = leg("p%d-out" % (k + 1), pts[1:], run, rows, pawn)
        s2 = leg("p%d-back" % (k + 1), pts[-2::-1], run, rows, pawn)
        print("  pass %d ended %s at %s, waypoints skipped: %d out, %d back; a straight push goes %.0f degrees; run clicks %d; blocked ticks %d; pad box up: %s" % (
              k + 1, time.strftime("%H:%M:%S"), [round(v) for v in ue.loc(pawn)], s1, s2, FWD[0], run_i[0], stuck[0], m.box_up()), flush=True)
    out = os.path.join(H, "route-%s.tsv" % label)
    with open(out, "w") as f:
        f.write("unix\tclock\tleg\tx\ty\tz\n")
        for t, n, x, y, z in rows: f.write("%.2f\t%s\t%s\t%.0f\t%.0f\t%.0f\n" % (t, time.strftime("%H:%M:%S", time.localtime(t)), n, x, y, z))
    m.check(m.read_from(pos0))
    print(out)
