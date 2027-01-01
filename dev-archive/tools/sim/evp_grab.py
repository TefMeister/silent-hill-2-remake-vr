"""evp_grab.py <row> -- Silent Hill 2 on the OpenXR Simulator with VR Bench: the robot's LEFT hand comes onto one grip
zone row of the gun in hand, grips it (LG), is pulled away with the grip held, and lets go. Checks what Enhanced VR
Presence's shared half says at each step (SH2-105, 2027-01-01):
    coming in: the spot "ready at <spot>" and a depth that rises from the zone's edge to its middle;
    LG in the zone: the hand is ON the row (the spot's own word) and the arm's hand ends on the hold;
    the controller pulled 15 cm away, LG still held: the hand STAYS on the row;
    LG let go: the hand is its controller's again.
The gun must be in the right hand already (tools/sim/draw.py). The test speaks the app's evp.json itself (nothing held by
the app), so the game writes its state; Enhanced VR Presence must be closed. Rows: see the game's log line "row ...".
One writer at a time for VR Bench's input. Read the header, do not run it with --help."""
import json, os, sys, threading, time, math
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
import vb_input as I, vb_settings as S

DATA = r"C:\Steam\steamapps\common\SILENT HILL 2\SHProto\Binaries\Win64\evp"
REST_R, REST_L = [0.15, 1.30, -0.20], [-0.20, 1.20, -0.25]
HELD_OFF_MAX_CM, PULL_AWAY_M = 2.0, 0.15
results = []


def check(ok, what, detail=""):
    results.append(bool(ok))
    print(("%s  %s%s" % ("PASS" if ok else "FAIL", what, ("   [" + str(detail) + "]") if detail and not ok else "")).encode("ascii", "replace").decode(), flush=True)


class Words(threading.Thread):
    def __init__(self):
        super().__init__(daemon=True)
        self.on = True

    def run(self):
        while self.on:
            try:
                with open(os.path.join(DATA, "evp.json"), "w", encoding="utf-8") as f:
                    json.dump({"fly": False, "puppet": False, "lg": False, "move": "", "zone": "", "step": 0}, f)
            except OSError:
                pass
            time.sleep(0.3)


def state():
    for _ in range(40):
        try:
            with open(os.path.join(DATA, "evp_state.json"), encoding="utf-8") as f:
                return json.load(f)
        except (OSError, ValueError):
            time.sleep(0.05)
    return {}


def write(l, lg, t):
    w = 0.002 * math.sin(t * 40.0)
    inp = I.Input().mode(poses="set", buttons="set")
    p = I.pose_from_ypr([REST_R[0] + w, REST_R[1], REST_R[2]], 0, 0)
    inp.hand(S.HAND_RIGHT, grip=p, aim=p, squeeze=0.0, trigger=0.0)
    p = I.pose_from_ypr([l[0] + w, l[1], l[2]], 0, 0)
    inp.hand(S.HAND_LEFT, grip=p, aim=p, squeeze=1.0 if lg else 0.0, trigger=0.0)
    I.write(inp)


T0 = time.time()
cur = list(REST_L)


def glide(to, secs, lg=False, watch=None):
    """the left controller from where it is to `to`; watch(state) is called ten times a second on the way"""
    global cur
    start, s0, last = list(cur), time.time(), 0.0
    while True:
        f = min(1.0, (time.time() - s0) / secs) if secs > 0 else 1.0
        cur = [start[i] + (to[i] - start[i]) * f for i in range(3)]
        write(cur, lg, time.time() - T0)
        if watch and time.time() - last > 0.1:
            last = time.time()
            watch(state())
        if f >= 1.0:
            break
        time.sleep(0.01)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    row = sys.argv[1]
    w = Words(); w.start()
    try:
        glide(REST_L, 1.0)
        time.sleep(0.8)
        s = state()
        z = next((z for z in s.get("zones", []) if z["id"] == row), None)
        if z is None or "lhand_w" not in s:
            sys.exit("no row %r on the gun in hand (rows: %s), or no left hand in the state" % (row, ", ".join(x["id"] for x in s.get("zones", []))))
        off = [s["lhand_w"][i] - REST_L[i] for i in range(3)]          # the drawn hand against the controller
        goal = [z["w"][i] - off[i] for i in range(3)]
        print("the row %s (%s): its middle in the room %.3f %.3f %.3f, size %.0f cm; the hand sits %.1f / %.1f / %.1f cm from its controller" % (row, z["label"], z["w"][0], z["w"][1], z["w"][2], z["r"] * 100, off[0] * 100, off[1] * 100, off[2] * 100))
        # to just outside the zone on the straight line from rest, then slowly across its last stretch (the state is
        # written four times a second: a quick pass would be seen once)
        way = [goal[i] - REST_L[i] for i in range(3)]
        length = math.sqrt(sum(v * v for v in way)) or 1.0
        out = [goal[i] - way[i] / length * (z["r"] * 1.3) for i in range(3)]
        glide(out, 1.5)
        seen = []
        def look(t):
            n = t.get("near") or {}
            seen.append((t.get("lspot"), n.get("depth", -1) if n.get("row") == row else -1))
        glide(goal, 5.0, watch=look)
        time.sleep(0.6)
        t = state()
        look(t)
        depths = [d for sp, d in seen if d >= 0]
        print("      (on the way in: spots %s; depth %s)" % (sorted(set(sp for sp, d in seen if sp)), " ".join("%.2f" % d for d in depths[::4])))
        check(depths and depths[0] < 0.5 and depths[-1] > 0.8 and all(b >= a - 0.05 for a, b in zip(depths, depths[1:])), "coming in: the depth rises from the zone's edge (%.2f) to its middle (%.2f)" % (depths[0] if depths else -1, depths[-1] if depths else -1), depths)
        check((t.get("lspot") or "").startswith("ready at "), "at the middle, not gripping: the spot is '%s'" % t.get("lspot"), t.get("lspot"))
        glide(goal, 1.0, lg=True)
        t = state()
        spot = t.get("lspot")
        check(spot and not spot.startswith("ready at") and spot not in ("free", "empty hand"), "LG in the zone: the hand is ON the row (spot '%s')" % spot, spot)
        held = t.get("held_off_cm", [-1, -1])[0]
        print("      (held off %.1f cm; -1 = the game's own hand code has the hand)" % held)
        away = [goal[0] - PULL_AWAY_M, goal[1], goal[2]]
        glide(away, 1.0, lg=True)
        time.sleep(0.3)
        t = state()
        held = t.get("held_off_cm", [-1, -1])[0]
        check(t.get("lspot") == spot, "the controller pulled %.0f cm away, LG held: the hand is still on the row" % (PULL_AWAY_M * 100), t.get("lspot"))
        if held >= 0:
            check(held <= HELD_OFF_MAX_CM, "and the arm's hand is still on the hold: %.1f cm from it" % held, held)
        glide(away, 0.8, lg=False)
        t = state()
        check(t.get("lspot") in ("free",) or (t.get("lspot") or "").startswith("ready at"), "LG let go: the hand is its controller's again (spot '%s')" % t.get("lspot"), t.get("lspot"))
        glide(REST_L, 1.0)
    finally:
        w.on = False
    print("%d PASS, %d FAIL" % (sum(results), len(results) - sum(results)))
    sys.exit(0 if all(results) else 1)


if __name__ == "__main__":
    main()
