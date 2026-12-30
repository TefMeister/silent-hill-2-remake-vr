"""walkburst.py <out folder> <name> <yaw> <dx> <dy> [name:setting=value,...]...: the shimmer while James is carried along at walking speed. [ID SH2-082]
James is set a step further about 60 times a second through the connector (dx, dy = cm a second; three seconds, then back), a burst of 12 frames is
taken on the way and read as in shimburst.py: every frame lined up with both its neighbours by optical flow, what neither shows is flicker.
The steps are not in time with the pictures, so near things move unevenly: compare sets with each other, not with the standing numbers."""
import os, sys, threading, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar"))
import shimburst as s
import numpy as np
import ue
from PIL import Image
out, name, yaw, dx, dy = sys.argv[1], sys.argv[2], sys.argv[3], float(sys.argv[4]), float(sys.argv[5]); os.makedirs(out, exist_ok=True)
sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":", 1)[1].split(",") if kv)) for a in sys.argv[6:]] or [("base", {})]
keep = open(s.CV, "rb").read(); touched = sorted({k for _, d in sets for k in d}); base = {k: s.now_is(k) for k in touched}; p = ue.pawn(); x0, y0, z0 = ue.loc(p)


def carry(stop, n):
    t0 = time.time()
    while not stop.is_set() and time.time() - t0 < 3.0:
        t = time.time() - t0; ue.setloc(p, x0 + dx * t, y0 + dy * t, z0); n[0] += 1


try:
    open(s.OFF, "w").write("walkburst\n"); open(s.TURN, "w").write("%s 0\n" % yaw)
    for r in range(2):
        for tag, d in sets:
            open(s.CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %s\n" % (k, d.get(k, "%g" % base[k])) for k in touched).encode()); time.sleep(3.0)
            stop, n = threading.Event(), [0]; th = threading.Thread(target=carry, args=(stop, n)); th.start(); time.sleep(0.6); t = time.time(); pics = s.burst().copy(); t = time.time() - t; stop.set(); th.join(); ue.setloc(p, x0, y0, z0)
            fine, soft, moved, used = s.flicker(pics)
            print("%s %-8s %-8s FINE %.3f, worst 1%% %.2f | SOFT %.3f, worst 1%% %.2f | light %.0f, %.0f %% of the points on the rule, %d steps" % (time.strftime("%H:%M:%S"), name, tag, fine.mean(), np.percentile(fine, 99), soft.mean(), np.percentile(soft, 99), pics.mean(), 100 * used, n[0]), flush=True)
            if r == 0:
                m = fine[:fine.shape[0] // 2 * 2, :fine.shape[1] // 2 * 2].reshape(fine.shape[0] // 2, 2, -1, 2).max((1, 3)); g = pics[6][64:-64, 160:-160][::2, ::2]
                Image.fromarray(np.hstack([g[:m.shape[0], :m.shape[1]], np.clip(m * 12, 0, 255).astype(np.uint8)])).save(os.path.join(out, "%s-%s.jpg" % (name, tag)), quality=88); np.save(os.path.join(out, "%s-%s.npy" % (name, tag)), pics)
finally:
    open(s.CV, "wb").write(keep); [os.remove(f) for f in (s.ASK, s.TURN, s.OFF) if os.path.exists(f)]; ue.setloc(p, x0, y0, z0)
