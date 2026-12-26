"""follow.py <label> <scout tsv> [passes=1] [walk]: James runs the way scout.py found, there and back, the same ground every time.

The scout's places are thinned to waypoints 3 m apart (places where he stood still trying sides are dropped). James is
put on the first one and steered at each next one by the pretend head (yaw = atan2(-dy, dx): 0 = the game's +X,
90 = -Y), the stick held forward; the heading is set again every half second. A waypoint counts as reached within
1.5 m; one not reached in 8 s is skipped and said. Writes route-<label>.tsv (legs p1-out, p1-back, ...) for legs.py.
First visit = the first `out` leg after a fresh start of the game; every later leg is known ground.
[ID SH2-064] [ID SH2-049]
"""
import math, os, sys, time
import route as r
ue, vb_sim, vbwalk, m = r.ue, r.vb_sim, r.vbwalk, r.m

GAP_CM, NEAR_CM, GIVE_UP_S = 300.0, 150.0, 8.0


def waypoints(tsv):
    pts = []
    with open(tsv) as f:
        next(f)
        for row in f:
            c = row.split("\t"); p = (float(c[2]), float(c[3]), float(c[4]))
            if not pts or math.hypot(p[0] - pts[-1][0], p[1] - pts[-1][1]) >= GAP_CM: pts.append(p)
    return pts


def steer(a, b): return math.degrees(math.atan2(-(b[1] - a[1]), b[0] - a[0]))


def leg(tag, pts, run, rows, pawn):
    skipped = 0; moving = False; mark = None; mark_t = 0.0
    for wp in pts:
        t0 = time.time()
        while True:
            now = ue.loc(pawn); rows.append((time.time(), tag, now[0], now[1], now[2]))
            if math.hypot(wp[0] - now[0], wp[1] - now[1]) < NEAR_CM: break
            if time.time() - t0 > GIVE_UP_S: skipped += 1; break
            vb_sim.head(0.0, 1.7, 0.0, steer(now, wp), -5.0)
            if not moving:
                time.sleep(0.4); vbwalk.send(left=dict(stick=(0, 1), stick_click=False)); time.sleep(0.25)
                if run:
                    vbwalk.send(left=dict(stick=(0, 1), stick_click=True)); time.sleep(0.2)
                    vbwalk.send(left=dict(stick=(0, 1), stick_click=False))
                moving = True
            if run and (mark is None or time.time() - mark_t > 2.0):   # still walking after 2 s (under 2.5 m/s): the run did not take, click again
                if mark is not None and math.hypot(now[0] - mark[0], now[1] - mark[1]) < 250.0 * (time.time() - mark_t):
                    vbwalk.send(left=dict(stick=(0, 1), stick_click=True)); time.sleep(0.2)
                    vbwalk.send(left=dict(stick=(0, 1), stick_click=False))
                mark, mark_t = now, time.time()
            time.sleep(0.5)
    vbwalk.release(); time.sleep(0.6)
    return skipped


if __name__ == "__main__":
    label, tsv = sys.argv[1], sys.argv[2]
    passes = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[3].isdigit() else 1
    run = "walk" not in sys.argv[3:]
    pts = waypoints(tsv); pawn = ue.pawn(); rows = []; pos0 = os.path.getsize(m.LOG)
    ue.setloc(pawn, pts[0][0], pts[0][1], pts[0][2] + 5.0); time.sleep(1.0)
    print("start", label, time.strftime("%H:%M:%S"), "%d waypoints" % len(pts), flush=True)
    for k in range(passes):
        s1 = leg("p%d-out" % (k + 1), pts[1:], run, rows, pawn)
        s2 = leg("p%d-back" % (k + 1), pts[-2::-1], run, rows, pawn)
        print("  pass %d ended %s at %s, waypoints skipped: %d out, %d back" % (k + 1, time.strftime("%H:%M:%S"),
              [round(v) for v in ue.loc(pawn)], s1, s2), flush=True)
    out = os.path.join(r.H, "route-%s.tsv" % label)
    with open(out, "w") as f:
        f.write("unix\tclock\tleg\tx\ty\tz\n")
        for t, n, x, y, z in rows: f.write("%.2f\t%s\t%s\t%.0f\t%.0f\t%.0f\n" % (t, time.strftime("%H:%M:%S", time.localtime(t)), n, x, y, z))
    m.check(m.read_from(pos0))
    print(out)
