"""stripeshake.py <label> [--sway D] [--speed D] [--walk CM_PER_S] [--bursts N] [--out DIR] [--place X Y Z] [--look YAW] [--set name=value ...]
Tefa's recipe (the view shaken left and right while James walks) read with THE STRIPE MEASURE (stripes.py). [ID SH2-082] 2027-01-02
shake.py's recipe, but: the part of the left eye's finished picture asked is the mist band only (rows 530..890, the left 1400 columns),
every frame gets its full-height steps, and the burst numbers are stripes.burst_summary's: SIZE A FRAME (the one to compare settings
with), frames with a step, born (the step at the first boundary). --place puts James there first (and leaves him there: the next run
starts from the same spot; without --place he is put back where he stood). --look YAW: the world direction the shake's middle looks
along (the camera's own yaw is read from the mod's place line in the log; default: the camera's own direction).
--set holds a setting for the run and puts it back. --out keeps the three most striped frames of each burst and frames 0 and 24.
Never in a person's own game."""
import math, os, re, sys, threading, time
import numpy as np
import edgeburst as B
import stripes as S
B.X, B.Y, B.W, B.H = 0, 530, 1400, 360; B.GAIN = "2"
ROWS = (0, 360)
LOG = os.path.join(B.P, "log.txt")
a = sys.argv[1:]
def opt(name, default, n=1):
    if name in a:
        i = a.index(name); v = a[i + 1:i + 1 + n]; del a[i:i + 1 + n]; return v[0] if n == 1 else v
    return default
sway, speed, walk, nb, out = float(opt("--sway", 25)), float(opt("--speed", 150)), float(opt("--walk", 0)), int(opt("--bursts", 4)), opt("--out", None)
place, look = opt("--place", None, 3), opt("--look", None); sets = []
while "--set" in a:
    i = a.index("--set"); sets.append(a[i + 1].split("=", 1)); del a[i:i + 2]
label = a[0] if a else "run"
import eyeshot
was = {}
for n_, v_ in sets:
    was[n_] = B.get("console/cvar?name=" + n_).get("float")
    if was[n_] is None: sys.exit("%s cannot be read: stopped" % n_)
if os.path.exists(B.TURN): sys.exit("sh2vr_turn.txt is already there: stopped")
pawn = B.get("player")["pawn"]["address"]
def call(m, args): return B.post("explorer/method", {"address": pawn, "methodName": m, "args": args}).get("result")
if place:
    call("K2_SetActorLocation", {"NewLocation": {"X": float(place[0]), "Y": float(place[1]), "Z": float(place[2])}, "bSweep": False, "bTeleport": True}); time.sleep(4.0)
home = call("K2_GetActorLocation", {})
def cam_yaw():
    with open(LOG, "rb") as f:
        f.seek(0, 2); f.seek(max(0, f.tell() - 200000)); t = f.read().decode("utf-8", "replace")
    m = re.findall(r"place: James at [-\d. ]+; camera at [-\d. ]+, yaw (-?\d+)", t)
    return float(m[-1]) if m else None
cy = cam_yaw(); middle = 0.0
if look is not None:
    if cy is None: sys.exit("no place line in the log (sh2vr_placelog.txt on?): the camera's yaw is not known, --look cannot be done")
    middle = (float(look) - cy + 180) % 360 - 180
yaw0 = (cy if cy is not None else 0.0) + middle      # the world direction James walks along: the shake's middle
holding = [True]
def holder():
    while holding[0]:
        for n_, v_ in sets: eyeshot.cvar(n_, v_)
        time.sleep(0.25)
if sets: threading.Thread(target=holder, daemon=True).start()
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
sizes, borns, nborn, withstep, nfr, cols = [], [], 0, 0, 0, []
try:
    hide(True); open(B.TURN, "w").write("%g 0 %g %g\n" % (middle, sway, speed)); time.sleep(3.0)
    if walk: threading.Thread(target=walker, daemon=True).start()
    for k in range(nb):
        f = B.burst(48); time.sleep(0.3)
        rs = [S.stripe(x, ROWS) for x in f]; z, nf, ns, bo, nbo = S.burst_summary(rs); mv = float(np.abs(f[1:] - f[:-1]).mean())
        sizes.append(z); withstep += nf; nfr += len(rs); cols.append(np.mean([r["mist_cols"] for r in rs]))
        if nbo: borns.append(bo * nbo); nborn += nbo
        print("%s burst %d: SIZE A FRAME %.2f; frames with a full-height step %d of %d; born %.2f (n=%d); mist columns %.0f; frame-to-frame change %.1f" % (label, k + 1, z, nf, len(rs), bo, nbo, cols[-1], mv), flush=True)
        if out:
            from PIL import Image
            os.makedirs(out, exist_ok=True); top = np.argsort([r["size"] for r in rs])[-3:]
            for i in sorted(set(list(top) + [0, 24])): Image.fromarray(np.clip(f[i], 0, 255).astype(np.uint8)).save(os.path.join(out, "%s-b%d-f%02d.png" % (label, k + 1, i)))
finally:
    going[0] = False; holding[0] = False; time.sleep(0.4)
    for n_ in was: eyeshot.cvar(n_, was[n_])
    if os.path.exists(B.TURN): os.remove(B.TURN)
    if walk: call("K2_SetActorLocation", {"NewLocation": {"X": home["x"], "Y": home["y"], "Z": home["z"]}, "bSweep": False, "bTeleport": True})
    hide(False)
    back = {n_: B.get("console/cvar?name=" + n_).get("float") for n_ in was}
    print("RESULT %-22s %-44s SIZE A FRAME %.2f (bursts %s); frames with a step %d of %d; born %.2f (n=%d); mist columns %.0f; camera yaw %s, middle %+.0f%s" % (
        label, " ".join("%s=%s" % (n_, v_) for n_, v_ in sets) or "(base)", float(np.mean(sizes)) if sizes else -1, " ".join("%.2f" % s for s in sizes), withstep, nfr,
        (sum(borns) / nborn) if nborn else 0.0, nborn, float(np.mean(cols)) if cols else 0, cy, middle, ("; put back: %s" % back) if back else ""), flush=True)
