"""stillmist.py <out dir> <test> [<test> ...] : IS THE MIST CALM WHEN NOTHING MOVES? The other half of a stripe cure. [ID SH2-082] 2027-01-02
A test is `base` or name=value[,name=value...]. The real headset lies on the desk, the view is not turned, James stands.
Per test (the setting held, 4 s to settle, then 48 finished frames in a row of the left eye's mist band, twice):
  flicker  : how much a mist point changes from frame to frame (the mean over the mist of each point's spread over the 48 frames), of 255
  pumping  : how much the whole mist's brightness goes up and down together (the spread of the frames' mist means), of 255
  grain    : the mean point-to-point difference inside a frame (noise you would see as crawling grain), of 255
  bands    : the largest step between neighbouring ROWS' means in the mist, slow slope out (the fog's slices showing as level lines), of 255
  level    : the mist's mean brightness (a changed LOOK shows here)
A frame of each test is saved to <out dir> for the eye. Every setting is put back and read back."""
import os, sys, time, threading
import numpy as np
import edgeburst as B
import stripes as S
import eyeshot
B.X, B.Y, B.W, B.H = 0, 530, 1400, 360; B.GAIN = "2"
out = sys.argv[1]; tests = sys.argv[2:]; os.makedirs(out, exist_ok=True)
if os.path.exists(B.TURN): sys.exit("sh2vr_turn.txt is already there: stopped")
pawn = B.get("player")["pawn"]["address"]
def call(m, args): return B.post("explorer/method", {"address": pawn, "methodName": m, "args": args}).get("result")
arm = [x["address"] for x in B.get("explorer/objects_by_class?className=/Script/Engine.PoseableMeshComponent&limit=50")["results"] if "PersistentLevel" in x["fullName"]]
def hide(h):
    call("SetActorHiddenInGame", {"bNewHidden": h})
    if arm: B.post("explorer/method", {"address": arm[0], "methodName": "SetHiddenInGame", "args": {"NewHidden": h, "bPropagateToChildren": True}})
from PIL import Image
hide(True)
try:
    for t in tests:
        sets = [] if t == "base" else [x.split("=", 1) for x in t.split(",")]
        was = {n: B.get("console/cvar?name=" + n).get("float") for n, _ in sets}
        if any(v is None for v in was.values()): print(t, "cannot be read: skipped"); continue
        holding = [True]
        def holder():
            while holding[0]:
                for n, v in sets: eyeshot.cvar(n, v)
                time.sleep(0.25)
        if sets: threading.Thread(target=holder, daemon=True).start()
        time.sleep(4.0); rows = []
        for k in range(2):
            f = B.burst(48); m = S.mist_mask(f.mean(0))
            m &= np.roll(m, 1, 1) & np.roll(m, 1, 0)
            fl = float(f.std(0)[m].mean()); pump = float(np.std([x[m].mean() for x in f])); gr = float(np.mean([np.abs(np.diff(x, axis=1))[m[:, 1:]].mean() for x in f[::8]]))
            ok = m.sum(1) > 200; rp = np.array([f.mean(0)[r][m[r]].mean() if ok[r] else np.nan for r in range(f.shape[1])]); d = np.diff(rp); d = d[~np.isnan(d)]
            d = d - np.convolve(d, np.ones(41) / 41, "same") if len(d) > 60 else d
            rows.append((fl, pump, gr, float(np.abs(d).max()) if len(d) else 0.0, float(f.mean(0)[m].mean()), int(m.sum()))); time.sleep(0.5)
        Image.fromarray(np.clip(f[24], 0, 255).astype(np.uint8)).save(os.path.join(out, "still-%s.png" % (t.replace("r.", "").replace("=", "_").replace(",", "+")[:90])))
        holding[0] = False; time.sleep(0.4)
        for n in was: eyeshot.cvar(n, was[n])
        r = np.mean(rows, 0)
        print("STILL %-100s flicker %.3f  pumping %.3f  grain %.3f  bands %.2f  level %.2f  (mist points %d; the two: flicker %.3f %.3f)" % (t, r[0], r[1], r[2], r[3], r[4], r[5], rows[0][0], rows[1][0]), flush=True)
        time.sleep(1.0)
finally:
    hide(False)
