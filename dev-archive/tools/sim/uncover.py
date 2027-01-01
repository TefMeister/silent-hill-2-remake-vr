"""uncover.py [seconds] [--pitch D] [--set name=value ...] [--out DIR] [--label TEXT] [--arms] : THE UNCOVER GLOW, made on purpose and measured.
[ID SH2-082]  2027-01-01

Tefa, 2027-01-01, worn on b264: James's sleeve vanished and "left the same eye difference slowly fading mark on the screen in the
shape of his hand, slightly brighter than the picture behind it and then slowly it blended into the rest of the picture over a few
seconds". Found on that run's recording frame by frame (note 2027-01-01i section 9): ground that was covered a frame ago comes up
brighter and grainy in the cover's outline, then fades over seconds. The name: THE UNCOVER GLOW.

What this does, the game on the pretend headset, James standing still:
  - the pretend head looks down (--pitch, degrees, default -50) so James's own body covers part of the ground;
  - console variables given with --set are set first (and put back at the end);
  - three two-eye pictures with James there (V), then James is hidden in one frame (SetActorHiddenInGame on the pawn; the mod's
    own arms are hidden with him or not, the first line says how much of the picture changed);
  - a two-eye picture as fast as the mod hands them over, for `seconds` (default 8);
  - six seconds later three more (S = settled, James still hidden); then James is shown again.
For every picture of the burst and each eye: in the tiles James had covered (where V and S differ by more than 6 of 255), how much
BRIGHTER than settled the picture still is (mean, and the strongest tile), on a 48 x 32 grid. The glow = a number that starts high
and comes down. The last lines: the first reading, when it fell under half and under a quarter of it, and the same for the
right eye; "eyes" = how far the two eyes' glow differ at each moment.
Pictures go to --out as small JPGs (each eye's covered area is what to look at)."""
import json, math, os, sys, time, urllib.request
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import eyeshot

COLS, ROWS = 48, 32
COVERED_OVER = 6.0          # a tile counts as "James covered it" when with-James and settled-without differ by more than this (of 255)
SETTLE_S = 6.0              # how long after the burst the settled pictures are taken
HEAD = os.path.join(os.environ.get("LOCALAPPDATA", ""), "OpenXR-Simulator", "head_pose_command.json")
B = "http://127.0.0.1:%d/api/" % eyeshot.PORT


def get(p):
    return json.load(urllib.request.urlopen(B + p, timeout=30))


def post(p, d):
    r = urllib.request.Request(B + p, data=json.dumps(d).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=30))


def head(pitch_deg):
    tmp = HEAD + ".tmp"
    with open(tmp, "w") as f:
        json.dump(dict(x=0.0, y=1.7, z=0.0, yaw=0.0, pitch=math.radians(pitch_deg), roll=0.0), f)
    os.replace(tmp, HEAD)


def pawn():
    p = get("player")
    for k in ("pawn", "Pawn"):
        v = p.get(k)
        if isinstance(v, dict) and v.get("address"): return v["address"]
        if isinstance(v, str) and v.startswith("0x"): return v
    raise SystemExit("uncover: the connector named no pawn: %s" % json.dumps(p)[:200])


BOTH = False   # --both: James AND the mod's arms
ARMS = False   # --arms: hide the mod's own arms (its one PoseableMeshComponent) instead of James


def arms():
    r = get("explorer/objects_by_class?className=/Script/Engine.PoseableMeshComponent&limit=50")
    got = [x["address"] for x in r["results"] if "PersistentLevel" in x["fullName"]]
    if not got: raise SystemExit("uncover: the mod's arms were not found")
    return got[0]


def hide(addr, hidden):
    if ARMS:
        return post("explorer/method", {"address": addr, "methodName": "SetHiddenInGame", "args": {"NewHidden": bool(hidden), "bPropagateToChildren": True}})
    return post("explorer/method", {"address": addr, "methodName": "SetActorHiddenInGame", "args": {"bNewHidden": bool(hidden)}})


def tiles():
    from PIL import Image
    im = Image.open(eyeshot.BMP).convert("L")
    w, h = im.size
    out = []
    for box in ((0, 0, w // 2, h), (w // 2, 0, w, h)):
        out.append([float(v) for v in im.crop(box).resize((COLS, ROWS), Image.BOX).tobytes()])
    return out


def mean3(take):
    got = []
    for i in range(3):
        if not eyeshot.take(1.0): sys.exit("uncover: the mod gave no picture")
        got.append(tiles()); time.sleep(0.25)
    n = COLS * ROWS
    return [[sum(g[e][k] for g in got) / 3 for k in range(n)] for e in (0, 1)]


def main():
    a = sys.argv[1:]
    def opt(name, default=None):
        if name in a:
            i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return v
        return default
    pitch = float(opt("--pitch", -50)); out = opt("--out"); label = opt("--label", "")
    sets = []
    while "--set" in a:
        i = a.index("--set"); sets.append(a[i + 1].split("=", 1)); del a[i:i + 2]
    global ARMS, BOTH
    if "--both" in a: BOTH = True; a.remove("--both")
    if "--arms" in a: ARMS = True; a.remove("--arms")
    seconds = float(a[0]) if a else 8.0
    if out: os.makedirs(out, exist_ok=True)
    was = {}
    for name, value in sets:
        try: d = get("console/cvar?name=" + name); was[name] = d.get("float", d.get("value"))
        except Exception: was[name] = None
        if was[name] is None: sys.exit("uncover: %s cannot be read, so it could not be put back: not set, stopped" % name)
        print("set %s = %s (was %s): %s" % (name, value, was[name], eyeshot.cvar(name, value)[:50].strip()))
    # the mod's own table (tuning.cpp) writes some of these back every few seconds: hold ours for the whole run
    import threading
    holding = [True]
    def holder():
        while holding[0]:
            for name, value in sets: eyeshot.cvar(name, value)
            time.sleep(0.25)
    if sets: threading.Thread(target=holder, daemon=True).start()
    head(pitch); time.sleep(6.0 if sets else 2.5)
    me = arms() if ARMS else pawn()
    try:
        V = mean3(True)
        hide(me, True); t0 = time.time()
        if BOTH: ARMS_SAVE = ARMS; globals()['ARMS'] = True; hide(arms(), True); globals()['ARMS'] = ARMS_SAVE
        print('hidden at clock %.3f (ms %d)' % (t0, t0 * 1000))
        burst = []
        while time.time() - t0 < seconds:
            if not eyeshot.take(1.0, timeout=4.0): print("no picture"); continue
            t = time.time() - t0; burst.append((t, tiles()))
            if out:
                from PIL import Image
                Image.open(eyeshot.BMP).convert("RGB").resize((1200, 660)).save(os.path.join(out, "%st%05.2f.jpg" % (label + "-" if label else "", t)), quality=85)
        time.sleep(SETTLE_S)
        S = mean3(True)
    finally:
        holding[0] = False; time.sleep(0.4)
        hide(me, False); head(0.0)
        if BOTH: globals()['ARMS'] = True; hide(arms(), False); globals()['ARMS'] = False
        for name, value in sets:
            if was.get(name) is not None: eyeshot.cvar(name, was[name])
    n = COLS * ROWS
    cov = [[k for k in range(n) if abs(V[e][k] - S[e][k]) > COVERED_OVER] for e in (0, 1)]
    print("%s James covered %d tiles of the left eye and %d of the right (of %d each); settled ground there reads %.1f / %.1f of 255"
          % (label or "run:", len(cov[0]), len(cov[1]), n, sum(S[0][k] for k in cov[0]) / max(1, len(cov[0])), sum(S[1][k] for k in cov[1]) / max(1, len(cov[1]))))
    if min(len(cov[0]), len(cov[1])) < 12:
        print("  too little of the picture changed when James was hidden: nothing to measure (was he in view? was he hidden?)"); return
    rows = []
    for t, (l, r) in burst:
        g = []
        for e, pic in ((0, l), (1, r)):
            d = [pic[k] - S[e][k] for k in cov[e]]
            g.append((sum(d) / len(d), max(d)))
        rows.append((t, g))
        print("%5.2f s: left eye %+5.2f brighter than settled (strongest tile %+5.1f); right eye %+5.2f (%+5.1f); eyes apart %.2f"
              % (t, g[0][0], g[0][1], g[1][0], g[1][1], abs(g[0][0] - g[1][0])))
    for e, name in ((0, "left"), (1, "right")):
        first = rows[0][1][e][0]
        def under(frac):
            for t, g in rows:
                if g[e][0] <= first * frac: return "%.1f s" % t
            return "not within %.0f s" % seconds
        print("  %s eye: the glow starts at %+.2f of 255 (%.2f s after the hide), under half by %s, under a quarter by %s"
              % (name, first, rows[0][0], under(0.5), under(0.25)))


if __name__ == "__main__":
    main()
