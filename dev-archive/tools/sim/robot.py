"""robot.py <steps file> [loops=1] -- Silent Hill 2 on the OpenXR Simulator with VR Bench: the robot's two hands played
from a small steps file, for hand, sleeve and reload work (2026-12-22, rows SH2-080 / SH2-102 / SH2-103 / SH2-104).

Each line of the file is one step:
    <seconds>  [R=x,y,z[,yaw,pitch,roll]]  [L=x,y,z[,yaw,pitch,roll]]  [rt lt rg lg a b x y menu lsc rsc]  [ls=x,y] [rs=x,y]  [shake=<deg>]  [say=<word>]
Both hands GLIDE from where the last step left them to this step's places over <seconds> (a step with 0 seconds jumps);
a hand not named stays where it is. The buttons named are held for the whole step and let go at its end unless the
next step names them again. `say=` prints the word and the clock time when the step starts (to line up with the log).
`ls=` / `rs=` hold a thumbstick for this step (x right, y forward, -1 to 1), `lsc` / `rsc` press it in (2026-12-25).
`shake=0.3` turns the right hand to and fro by that many degrees for this step, 9 times a second (a live hand's
tremble: without it the mod's hand steadying has nothing to steady and its log reads 0.000).
Places are in ROOM space, metres: x to the right, y up, z BACK (forward is minus z); the simulator's head rests at
(0, 1.7, 0). Angles in degrees. Lines starting with # and empty lines are skipped.
On the REAL headset lying on the desk (2026-12-24) the room's zero is at the headset itself, not on a floor 1.7 m under
it: with SH2_ROBOT_HEAD=real in the environment every place is moved by (where the real headset is) - (0, 1.7, 0), asked
once from the game's connector at the start, so the same step files work on both headsets (head level, looking ahead).
A 2 mm wobble is added (a controller held perfectly still goes to sleep). One writer at a time for VR Bench's input.
Read this header; do not run it with --help."""
import json, math, os, sys, time, urllib.request
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/vrbench"))
import vb_input as I, vb_settings as S

BUTTONS = ("rt", "lt", "rg", "lg", "a", "b", "x", "y", "menu", "lsc", "rsc")
WOBBLE_M, WOBBLE_RATE, STEP_S = 0.002, 40.0, 0.01
SHAKE_RATE = 2.0 * math.pi * 9.0
REST = {"R": [0.15, 1.30, -0.20, 0.0, 0.0, 0.0], "L": [-0.20, 1.20, -0.25, 0.0, 0.0, 0.0]}


def parse(path):
    steps = []
    for n, raw in enumerate(open(path, encoding="utf-8"), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        step = {"secs": float(parts[0]), "R": None, "L": None, "held": set(), "say": None, "shake": 0.0, "ls": (0.0, 0.0), "rs": (0.0, 0.0)}
        for p in parts[1:]:
            if p[:2] in ("R=", "L="):
                v = [float(x) for x in p[2:].split(",")]
                if len(v) not in (3, 6):
                    sys.exit("line %d: a hand needs 3 or 6 numbers" % n)
                step[p[0]] = v + [0.0] * (6 - len(v))
            elif p.startswith("say="):
                step["say"] = p[4:]
            elif p[:3] in ("ls=", "rs="):
                step[p[:2]] = tuple(float(x) for x in p[3:].split(","))
            elif p.startswith("shake="):
                step["shake"] = float(p[6:])
            elif p in BUTTONS:
                step["held"].add(p)
            else:
                sys.exit("line %d: not understood: %s" % (n, p))
        steps.append(step)
    return steps


SIM_HEAD = (0.0, 1.7, 0.0)
MAX_HEAD_TURN_DEG = 10.0   # a headset lying more askew than this: the shift alone would put the hands wrong


def head_shift():
    """(x, y, z) to add to every place: zero on the simulator, the real headset's place minus the simulator's else"""
    if os.environ.get("SH2_ROBOT_HEAD", "") != "real":
        return (0.0, 0.0, 0.0)
    h = json.load(urllib.request.urlopen("http://127.0.0.1:8899/api/vr/poses", timeout=10))["hmd"]
    q, p = h["rotation"], h["position"]
    turn = math.degrees(2.0 * math.acos(min(1.0, abs(q["w"]))))
    print("robot: the real headset is at %.3f %.3f %.3f, turned %.1f degrees" % (p["x"], p["y"], p["z"], turn), flush=True)
    if turn > MAX_HEAD_TURN_DEG:
        sys.exit("robot: the headset lies %.0f degrees askew: set it level first" % turn)
    return tuple(p[k] - SIM_HEAD[i] for i, k in enumerate("xyz"))


SHIFT = head_shift()


def write(r, l, held, t, shake=0.0, ls=(0.0, 0.0), rs=(0.0, 0.0)):
    r, l = ([v[i] + SHIFT[i] if i < 3 else v[i] for i in range(6)] for v in (r, l))
    w = WOBBLE_M * math.sin(t * WOBBLE_RATE)
    inp = I.Input().mode(poses="set", buttons="set")
    s = shake * math.sin(t * SHAKE_RATE)
    p = I.pose_from_ypr([r[0] + w, r[1], r[2]], r[3] + s, r[4] + 0.7 * s, r[5])
    inp.hand(S.HAND_RIGHT, grip=p, aim=p, squeeze=1.0 if "rg" in held else 0.0, trigger=1.0 if "rt" in held else 0.0, a="a" in held, b="b" in held, stick=rs, stick_click="rsc" in held)
    p = I.pose_from_ypr([l[0] + w, l[1], l[2]], l[3], l[4], l[5])
    inp.hand(S.HAND_LEFT, grip=p, aim=p, squeeze=1.0 if "lg" in held else 0.0, trigger=1.0 if "lt" in held else 0.0, x="x" in held, y="y" in held, a="x" in held, b="y" in held, menu="menu" in held, stick=ls, stick_click="lsc" in held)   # a / b too: with the real controllers asleep the bench takes the last controller kind it knows, whose left buttons are called A and B
    I.write(inp)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    steps = parse(sys.argv[1])
    loops = 1
    for a in sys.argv[2:]:
        if a.startswith("loops="):
            loops = int(a[6:])
    cur = {"R": list(REST["R"]), "L": list(REST["L"])}
    t0 = time.time()
    for _ in range(loops):
        for step in steps:
            if step["say"]:
                print("%s  %s" % (time.strftime("%H:%M:%S"), step["say"]), flush=True)
            start = {k: list(v) for k, v in cur.items()}
            goal = {k: (step[k] if step[k] is not None else start[k]) for k in ("R", "L")}
            s0 = time.time()
            while True:
                f = 1.0 if step["secs"] <= 0 else min(1.0, (time.time() - s0) / step["secs"])
                f = f * f * (3.0 - 2.0 * f)   # ease in and out: no jerk at the ends
                for k in ("R", "L"):
                    cur[k] = [start[k][i] + (goal[k][i] - start[k][i]) * f for i in range(6)]
                write(cur["R"], cur["L"], step["held"], time.time() - t0, step["shake"], step["ls"], step["rs"])
                if time.time() - s0 >= step["secs"]:
                    break
                time.sleep(STEP_S)
            cur = goal
    t1 = time.time()
    while time.time() - t1 < 0.5:   # buttons let go, hands where they ended
        write(cur["R"], cur["L"], set(), time.time() - t0)
        time.sleep(STEP_S)
    print("robot: %d steps x %d done in %.1f s" % (len(steps), loops, time.time() - t0))


main()
