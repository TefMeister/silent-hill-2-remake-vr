"""fogburst.py <label> [--from D] [--turn D] [--out DIR] : the fog band of the left eye's FINISHED picture, 48 frames in a row across a quick turn. [ID SH2-082] 2027-01-02
Per frame after the turn: the biggest step between neighbouring column groups against the burst's last frame (the fog hardly drifts in half a
second), and where. A line = a step of several that stands at one column. Saves the frames after the turn, and each minus the last (x8)."""
import os, sys, time
import numpy as np
import edgeburst as B
B.X, B.Y, B.W, B.H = 0, 600, 2000, 560
a = sys.argv[1:]
def opt(name, default):
    if name in a:
        i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return v
    return default
start, by, out = float(opt("--from", 0)), float(opt("--turn", -25)), opt("--out", None); label = a[0] if a else "run"
if os.path.exists(B.TURN): sys.exit("sh2vr_turn.txt is already there: stopped")
pawn = B.get("player")["pawn"]["address"]
arm = [x["address"] for x in B.get("explorer/objects_by_class?className=/Script/Engine.PoseableMeshComponent&limit=50")["results"] if "PersistentLevel" in x["fullName"]]
def hide(h):
    B.post("explorer/method", {"address": pawn, "methodName": "SetActorHiddenInGame", "args": {"bNewHidden": h}})
    if arm: B.post("explorer/method", {"address": arm[0], "methodName": "SetHiddenInGame", "args": {"NewHidden": h, "bPropagateToChildren": True}})
try:
    hide(True); open(B.TURN, "w").write("%g 0\n" % start); time.sleep(8.0)
    def turn():
        tmp = B.TURN + ".tmp"; open(tmp, "w").write("%g 0\n" % (start + by)); os.replace(tmp, B.TURN)
    f = B.burst(48, turn)
finally:
    if os.path.exists(B.TURN): os.remove(B.TURN)
    hide(False)
last = f[-1]; d = np.abs(f - last).mean(axis=(1, 2)); turned = [i for i in range(len(f)) if d[i] < 0.5 * d[0]] if d[0] > 2 * d[-2] + 0.5 else []
if not turned: sys.exit("%s: the turn is not inside the burst (first %.1f, before last %.1f)" % (label, d[0], d[-2]))
t0 = turned[0]; print("%s: the turn came at frame %d of %d" % (label, t0, len(f)))
G = 40   # column groups of 40 points
for i in range(t0, len(f) - 1):
    p = (f[i] - last).mean(0); g = p[:len(p) // G * G].reshape(-1, G).mean(1); st = np.diff(g); m = int(np.argmax(np.abs(st)))
    if i - t0 < 10 or (i - t0) % 5 == 0: print("   frame +%2d: biggest step %+5.2f of 255 at x %4d of %d; the band's unrest %.2f | groups: %s" % (i - t0, st[m], (m + 1) * G, B.W, g.std(), " ".join("%+.0f" % v for v in g[::2])))
if out:
    from PIL import Image
    os.makedirs(out, exist_ok=True)
    for i in (t0, t0 + 1, t0 + 2, t0 + 4, t0 + 8, t0 + 16):
        if i < len(f) - 1:
            Image.fromarray(np.clip(f[i], 0, 255).astype(np.uint8)).save(os.path.join(out, "%s-f%02d.png" % (label, i - t0)))
            Image.fromarray(np.clip(128 + 8 * (f[i] - last), 0, 255).astype(np.uint8)).save(os.path.join(out, "%s-f%02d-minus-last-x8.png" % (label, i - t0)))
