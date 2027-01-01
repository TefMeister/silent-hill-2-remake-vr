"""edgeburst.py <label> [--from D] [--turn D] [--frames N] [--out DIR] [--set name=value ...] : THE FIRST SECOND AFTER A TURN, FRAME BY FRAME, in the FINISHED picture of
the left eye (eyeburst.cpp). [ID SH2-082]  2027-01-02

edgeline.py (tools/sim) takes a picture every quarter second; a flash that lasts a few frames falls between them. This asks the mod for N finished
frames in a row (default 48, the most the mod gives) and writes the dev turn at the same moment, so the turn lies inside the burst; eight seconds later a second short burst
of the same part is the settled picture. The part asked: the lower left of the eye's picture (a turn to the LEFT brings new ground in there).
Printed per frame after the turn: the new ground (the left 60 %) and the kept ground (the right 15 %), each minus its settled value, and the difference
(THE EDGE LINE), and the new ground's grain (mean difference of neighbouring points, against settled: fresh ground with no memory is grainier).
James and the arms are hidden meanwhile and shown again. Never in a person's own game."""
import json, os, struct, sys, time, urllib.request
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import numpy as np
import eyeshot
P = eyeshot.PROFILE; ASK, RAW, TURN = (os.path.join(P, f) for f in ("sh2vr_eyeburst.txt", "sh2vr_eyeburst.raw", "sh2vr_turn.txt"))
B = "http://127.0.0.1:8899/api/"
X, Y, W, H = 0, 1200, 1200, 800
GAIN = "2"


def get(p): return json.load(urllib.request.urlopen(B + p, timeout=30))
def post(p, d): return json.load(urllib.request.urlopen(urllib.request.Request(B + p, data=json.dumps(d).encode(), headers={"Content-Type": "application/json"}), timeout=30))


def burst(frames, before_write=None, timeout=20.0):
    before = os.path.getmtime(RAW) if os.path.exists(RAW) else 0
    if before_write: before_write()
    open(ASK, "w").write("%s %d %d %d %d %d\n" % (GAIN, frames, X, Y, W, H)); t = time.time()
    while time.time() - t < timeout:
        if os.path.exists(RAW) and os.path.getmtime(RAW) > before:
            time.sleep(0.05)
            try: b = open(RAW, "rb").read()
            except PermissionError: continue
            m, w, h, n = struct.unpack("4I", b[:16])
            if m == 0x31304245 and len(b) == 16 + w * h * n: return np.frombuffer(b, np.uint8, offset=16).reshape(n, h, w).astype(np.float32)
        time.sleep(0.05)
    raise SystemExit("no burst came")


def grain(a): return float(np.abs(np.diff(a, axis=1)).mean())


def main():
    a = sys.argv[1:]
    def opt(name, default):
        if name in a:
            i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return v
        return default
    start, by, frames, out = float(opt("--from", 215)), float(opt("--turn", -35)), int(opt("--frames", 48)), opt("--out", None)
    sets = []
    while "--set" in a:
        i = a.index("--set"); sets.append(a[i + 1].split("=", 1)); del a[i:i + 2]
    label = a[0] if a else "run"
    was = {}
    for name, value in sets:
        d = get("console/cvar?name=" + name); was[name] = d.get("float")
        if was[name] is None: sys.exit("%s cannot be read, so it could not be put back: stopped" % name)
    import threading
    holding = [True]
    def holder():   # the mod's own table (tuning.cpp) writes some of these back: hold ours for the whole run
        while holding[0]:
            for name, value in sets: eyeshot.cvar(name, value)
            time.sleep(0.25)
    if sets: threading.Thread(target=holder, daemon=True).start(); print("%s: held %s (was %s)" % (label, sets, was))
    if os.path.exists(TURN): sys.exit("sh2vr_turn.txt is already there: stopped")
    pawn = get("player")["pawn"]["address"]
    r = get("explorer/objects_by_class?className=/Script/Engine.PoseableMeshComponent&limit=50")
    arm = [x["address"] for x in r["results"] if "PersistentLevel" in x["fullName"]]
    def hide(h):
        post("explorer/method", {"address": pawn, "methodName": "SetActorHiddenInGame", "args": {"bNewHidden": h}})
        if arm: post("explorer/method", {"address": arm[0], "methodName": "SetHiddenInGame", "args": {"NewHidden": h, "bPropagateToChildren": True}})
    try:
        hide(True); open(TURN, "w").write("%g 0\n" % start); time.sleep(8.0)
        def turn():
            tmp = TURN + ".tmp"; open(tmp, "w").write("%g 0\n" % (start + by)); os.replace(tmp, TURN)
        f = burst(frames, turn)
        time.sleep(8.0)
        s = burst(8).mean(0)
    finally:
        holding[0] = False; time.sleep(0.4)
        if os.path.exists(TURN): os.remove(TURN)
        hide(False)
        for name in was: eyeshot.cvar(name, was[name])
    d = np.abs(f - s).mean(axis=(1, 2))
    turned = [i for i in range(len(f)) if d[i] < 0.5 * d[0]] if d[0] > 2 * d[-1] else []
    if not turned: print("%s: the turn is not inside the burst (difference from settled: first %.1f, last %.1f)" % (label, d[0], d[-1])); return
    t0 = turned[0]; third = int(W * 0.6); far = int(W * 0.15)   # 2027-01-02: the fresh part reaches to about 79 % of the asked part's width (seen in the difference picture), so NEW = the left 60 %, KEPT = the right 15 %
    new_s, kept_s, g_s = s[:, :third], s[:, -far:], grain(s[:, :third])
    print("%s: the turn came at frame %d of %d; settled new ground reads %.1f, kept ground %.1f of 255 (gain %s); settled grain %.2f" % (label, t0, len(f), new_s.mean(), kept_s.mean(), GAIN, g_s))
    for i in range(t0, len(f)):
        n, k = float((f[i][:, :third] - new_s).mean()), float((f[i][:, -far:] - kept_s).mean())
        if i - t0 in (0, 1, 2, 4, 8, 12, 18, 24, 30):
            print("   frame +%2d: new %+6.2f  kept %+6.2f  EDGE LINE %+6.2f   grain of the new ground %+5.2f against settled" % (i - t0, n, k, n - k, grain(f[i][:, :third]) - g_s))
    if out:
        from PIL import Image
        os.makedirs(out, exist_ok=True)
        for i in (t0, t0 + 1, t0 + 3, t0 + 8, len(f) - 1):
            if i < len(f): Image.fromarray(np.clip(f[i], 0, 255).astype(np.uint8)).save(os.path.join(out, "%s-f%02d.png" % (label, i - t0)))
        Image.fromarray(np.clip(s, 0, 255).astype(np.uint8)).save(os.path.join(out, "%s-settled.png" % label))
        Image.fromarray(np.clip(128 + 8 * (f[t0] - s), 0, 255).astype(np.uint8)).save(os.path.join(out, "%s-f00-minus-settled-x8.png" % label))
        Image.fromarray(np.clip(128 + 8 * (f[min(len(f) - 1, t0 + 6)] - s), 0, 255).astype(np.uint8)).save(os.path.join(out, "%s-f06-minus-settled-x8.png" % label))


if __name__ == "__main__":
    main()
