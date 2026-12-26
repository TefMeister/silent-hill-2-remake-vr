"""scout.py <name> <heading deg> <secs> [x y z]: James finds a way by himself, and the way is written down as waypoints.

He runs towards <heading> (pretend-head yaw: 0 = the game's +X, 90 = -Y, 180 = -X, -90 = +Y; measured 2026-12-26). When
he stops getting anywhere he tries the headings to both sides, takes the one that moves him most, keeps it a few
seconds, then turns back towards <heading>. His place every 0.5 s goes to scout-<name>.tsv; the places 3 m apart are
the waypoints follow.py runs later, so a first-visit test covers the same ground every time.
Stops at once when the mod's log shows James losing health. [ID SH2-064]
"""
import math, os, sys, time
import route as r
ue, vb_sim, vbwalk, m = r.ue, r.vb_sim, r.vbwalk, r.m

SIDE = (35, -35, 70, -70, 105, -105, 140, -140)
STUCK_CM = 60.0      # less than this in a second = not getting anywhere
KEEP_S = 3.0


def go(yaw, run=True):
    vb_sim.head(0.0, 1.7, 0.0, yaw, -5.0); time.sleep(0.35)
    vbwalk.send(left=dict(stick=(0, 1), stick_click=False)); time.sleep(0.2)
    if run:
        vbwalk.send(left=dict(stick=(0, 1), stick_click=True)); time.sleep(0.2)
        vbwalk.send(left=dict(stick=(0, 1), stick_click=False))


def dist(a, b): return math.hypot(a[0] - b[0], a[1] - b[1])


if __name__ == "__main__":
    name, heading, secs = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
    pawn = ue.pawn(); pos0 = os.path.getsize(m.LOG)
    if len(sys.argv) > 6: ue.setloc(pawn, float(sys.argv[4]), float(sys.argv[5]), float(sys.argv[6])); time.sleep(1.0)
    rows = []; yaw = heading; go(yaw); t_end = time.time() + secs; last = ue.loc(pawn); keep_until = 0.0
    try:
        while time.time() < t_end:
            time.sleep(1.0)
            now = ue.loc(pawn); rows.append((time.time(), yaw, now[0], now[1], now[2]))
            m.check(m.read_from(pos0))
            if dist(now, last) < STUCK_CM:
                best, best_d = None, STUCK_CM
                for off in SIDE:
                    a = ue.loc(pawn); go(heading + off); time.sleep(1.2); b = ue.loc(pawn)
                    rows.append((time.time(), heading + off, b[0], b[1], b[2]))
                    if dist(a, b) > best_d: best, best_d = heading + off, dist(a, b)
                    if best_d > 250: break
                if best is None: print("no way on from %.0f %.0f %.0f" % now, flush=True); break
                yaw = best; go(yaw); keep_until = time.time() + KEEP_S
                print("  turned to %.0f at %.0f %.0f" % (yaw, now[0], now[1]), flush=True)
            elif yaw != heading and time.time() > keep_until:
                yaw = heading; go(yaw)
            last = ue.loc(pawn)
    finally:
        vbwalk.release()
    out = os.path.join(r.H, "scout-%s.tsv" % name)
    with open(out, "w") as f:
        f.write("unix\tyaw\tx\ty\tz\n")
        for t, y, a, b, c in rows: f.write("%.2f\t%.0f\t%.0f\t%.0f\t%.0f\n" % (t, y, a, b, c))
    end = ue.loc(pawn)
    print("end %s at %.0f %.0f %.0f, %d places, %.0f m from the first" % (name, end[0], end[1], end[2], len(rows),
          dist(end, rows[0][2:4]) / 100.0 if rows else 0.0), flush=True)
