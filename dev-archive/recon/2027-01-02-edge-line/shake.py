"""shake.py <label> [--sway D] [--speed D] [--walk CM_PER_S] [--out DIR] : Tefa's recipe for the lines in the mist, 2027-01-02: "moving and shaking head left and
right in about a 50 degree gap will produce it". [ID SH2-082]
The view sways D degrees to each side (default 25) at --speed degrees a second (default 150) by the mod's dev turn (sh2vr_turn.txt "<middle> 0 <sway>
<speed>"), James is moved forward along the view's middle in small steps with collision (--walk, default 0 = standing), and 48 FINISHED frames in a row
of the left eye's mist band are taken three times. Per burst: every frame's strongest upright step (neighbouring groups of 40 points, within the frame
itself, no reference needed: a box in the mist has straight sides) in the smooth part of the band, and the frames are saved. The same with --speed 4
is the calm comparison. James is put back where he stood."""
import math, os, sys, threading, time
import numpy as np
import edgeburst as B
B.X, B.Y, B.W, B.H = 0, 500, 1000, 640   # the left of the band: in the alley of 2027-01-02 that is the mist, the right is a wall
a = sys.argv[1:]
def opt(name, default):
    if name in a:
        i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return v
    return default
sway, speed, walk, out, yaw0 = float(opt("--sway", 25)), float(opt("--speed", 150)), float(opt("--walk", 0)), opt("--out", None), float(opt("--yaw", 120)); sets = []
while "--set" in a:
    i = a.index("--set"); sets.append(a[i + 1].split("=", 1)); del a[i:i + 2]
label = a[0] if a else "run"
import eyeshot
was = {}
for n_, v_ in sets:
    was[n_] = B.get("console/cvar?name=" + n_).get("float")
    if was[n_] is None: sys.exit("%s cannot be read: stopped" % n_)
holding = [True]
def holder():
    while holding[0]:
        for n_, v_ in sets: eyeshot.cvar(n_, v_)
        time.sleep(0.25)
if sets: threading.Thread(target=holder, daemon=True).start()
if os.path.exists(B.TURN): sys.exit("sh2vr_turn.txt is already there: stopped")
pawn = B.get("player")["pawn"]["address"]
def call(m, args): return B.post("explorer/method", {"address": pawn, "methodName": m, "args": args}).get("result")
home = call("K2_GetActorLocation", {})
arm = [x["address"] for x in B.get("explorer/objects_by_class?className=/Script/Engine.PoseableMeshComponent&limit=50")["results"] if "PersistentLevel" in x["fullName"]]
def hide(h):
    call("SetActorHiddenInGame", {"bNewHidden": h})
    if arm: B.post("explorer/method", {"address": arm[0], "methodName": "SetHiddenInGame", "args": {"NewHidden": h, "bPropagateToChildren": True}})
going = [True]
def walker():
    x, y, z = home["x"], home["y"], home["z"]; dx, dy = math.cos(math.radians(yaw0)), math.sin(math.radians(yaw0)); t = time.time()
    while going[0]:
        time.sleep(0.03); now = time.time(); d = walk * (now - t); t = now; x += dx * d; y += dy * d
        try: call("K2_SetActorLocation", {"NewLocation": {"X": x, "Y": y, "Z": z}, "bSweep": True, "bTeleport": False})
        except Exception: pass
try:
    hide(True); open(B.TURN, "w").write("0 0 %g %g\n" % (sway, speed)); time.sleep(3.0)
    if walk: threading.Thread(target=walker, daemon=True).start()
    allbest = []
    for k in range(4):
        f = B.burst(48); time.sleep(0.3)
        G = 40; best = []
        for i in range(len(f)):
            p = f[i].mean(0); g = p[:len(p) // G * G].reshape(-1, G).mean(1); rough = np.abs(np.diff(f[i], axis=1, append=f[i][:, -1:]))[:, :len(p) // G * G].reshape(f[i].shape[0], -1, G).mean((0, 2))
            st = np.abs(np.diff(g)); st[(rough[1:] > 1.2) | (rough[:-1] > 1.2)] = 0     # only where the picture is smooth (mist), not at a wall's edge
            best.append(float(st.max()))
        mv = np.abs(f[1:] - f[:-1]).mean((1, 2))
        allbest.append(np.mean(best)); print("%s burst %d: strongest upright step in the smooth mist, per frame: mean %.2f, highest %.2f (frame %d) of 255; frame-to-frame change %.1f" % (label, k + 1, np.mean(best), np.max(best), int(np.argmax(best)), mv.mean()))
        if out:
            from PIL import Image
            os.makedirs(out, exist_ok=True); top = np.argsort(best)[-3:]
            for i in list(top) + [0, 24]: Image.fromarray(np.clip(f[i] * 1.0, 0, 255).astype(np.uint8)).save(os.path.join(out, "%s-b%d-f%02d.png" % (label, k + 1, i)))
finally:
    print('%s %s: MEAN of the bursts %.2f' % (label, sets, float(np.mean(allbest)) if allbest else -1))
    going[0] = False; holding[0] = False; time.sleep(0.4)
    for n_ in was: eyeshot.cvar(n_, was[n_])
    if os.path.exists(B.TURN): os.remove(B.TURN)
    if walk: call("K2_SetActorLocation", {"NewLocation": {"X": home["x"], "Y": home["y"], "Z": home["z"]}, "bSweep": False, "bTeleport": True})
    hide(False)
