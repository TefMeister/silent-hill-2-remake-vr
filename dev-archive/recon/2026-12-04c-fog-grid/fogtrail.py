"""fogtrail.py <out.tsv> <test> [<test> ...]: how much the picture keeps CHANGING after the head has turned, for each
   fog setting, on the pretend headset. A test is `base` or name=value[,name=value...].

   One round: the head at yaw 0, 2.5 s to settle; the head turned to yaw TURN degrees; a picture 0.2 s and 0.5 s after
   the turn (Q1, Q1b) and one 2.5 s later still (Q2, settled). (The first version took Q1 "at once": the turn had not
   reached the picture yet, so it measured the difference between two views, 17 levels, and nothing about settling.) trail = mean |Q1 - Q2| over the picture (0..255 levels): what was still moving into place
   after the turn (the fog's history catching up, with everything else that settles: the same for every test).
   Then the head back and the same the other way. ROUNDS rounds a test; the mean and the spread are printed.
   Also `still`: mean |P - P'| of two settled pictures at yaw 0 (the picture's own noise, shimmer with the head still).

   A proxy, not a look: it says "settles slower / faster than the game's own setting", not "looks fine"."""
import os, sys, time
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03c-no-warp-72"))
sys.path.insert(0, os.path.join(os.path.expanduser("~"), "github-backups", "_lanes-next-wt", "plugins", "lanes", "tools", "vrbench"))
import sky
import vb_sim
TURN, ROUNDS, HEAD_Y = 12.0, 4, 1.7
TMP = os.path.join(os.environ.get("TEMP", HERE), "sh2_fogtrail")
os.makedirs(TMP, exist_ok=True)


def shot(tag):
    p = os.path.join(TMP, tag + ".png")
    vb_sim.screenshot(p)
    a = np.asarray(Image.open(p).convert("L"), dtype=np.float32)
    return a[:, : a.shape[1] // 2]   # the left eye


def head(yaw):
    vb_sim.head(0.0, HEAD_Y, 0.0, yaw, 0.0)


def measure():
    trails, trails_b, stills = [], [], []
    for r in range(ROUNDS):
        for a, b in ((0.0, TURN), (TURN, 0.0)):
            head(a); time.sleep(2.5)
            p0 = shot("p0"); time.sleep(0.4); p1 = shot("p1")
            stills.append(float(np.abs(p0 - p1).mean()))
            head(b)
            time.sleep(0.2); q1 = shot("q1"); time.sleep(0.3); q1b = shot("q1b"); time.sleep(2.5); q2 = shot("q2")
            trails.append(float(np.abs(q1 - q2).mean())); trails_b.append(float(np.abs(q1b - q2).mean()))
    head(0.0)
    return np.mean(trails), np.std(trails), np.mean(stills), np.mean(trails_b), np.std(trails_b)


out = open(sys.argv[1], "a", encoding="utf-8")
def say(s):
    print(s, flush=True); out.write(s + "\n"); out.flush()
for t in sys.argv[2:]:
    sets = [] if t == "base" else [x.split("=") for x in t.split(",")]
    old = {name: sky.cvar(name) for name, _ in sets}
    for name, v in sets: sky.cmd("%s %s" % (name, v))
    time.sleep(3.0)
    m, sd, still, mb, sdb = measure()
    for name, v in sets: sky.cmd("%s %g" % (name, old[name]))
    say("%s\ttrail 0.2 s after the turn %.2f (spread %.2f)\t0.5 s after %.2f (spread %.2f)\tn=%d\tstill %.2f" % (t, m, sd, mb, sdb, ROUNDS * 2, still))
