"""edgeline.py [seconds] [--turn D] [--from D] [--at x,y,z] [--rows a,b] [--set name=value ...] [--out DIR] [--label TEXT] [--keep-james] [--finished] : THE EDGE LINE, made on purpose and measured.
[ID SH2-082]  2027-01-02

Tefa, 2027-01-01, worn on b267: after a quick head turn on the wet street a straight line stays in the picture: on one side the ground
that was in view all along, on the other the ground the turn brought in from outside the picture, brighter, fading over seconds. It is
the uncover glow with the PICTURE'S EDGE as the cover (uncover.py does the same with James's arms as the cover).

What this does, the game on the REAL headset lying on the desk (or the pretend one), James standing still:
  - James is put at --at (if given) and hidden with the mod's arms, so nothing of him covers ground (unless --keep-james);
  - console variables given with --set are set first, held against the mod's own table (tuning.cpp) for the whole run, and put back;
  - the view is held turned by --from degrees (sh2vr_turn.txt, devturn.cpp: the mod's own dev turn, + = right) and left to settle;
  - three two-eye pictures (V), then the view is turned by --turn more degrees in one step (default 35, negative = left);
  - a two-eye picture as fast as the mod hands them over for `seconds` (default 8), six seconds later three more (S = settled);
  - then the turn file is taken away, James shown, every setting put back.
How it is read, each eye, on a 48 x 32 grid, only the rows --rows (parts of the picture's height, default 0.55,0.95: the ground):
  the turn's size in grid columns is FOUND (the shift that lays V over S best), so the columns that came in from outside the picture
  (NEW) and those that stayed in view (KEPT) are known. For every burst picture: NEW minus settled, KEPT minus settled, and
  the EDGE LINE = the first minus the second (the whole picture's drift of brightness falls out). A line that fades = the glow.
  Also printed for the first picture after the turn: every column's difference from settled, so the step can be seen where it stands.
Test on what is known: with the finer store off (sh2vr_finestore.txt holding 0) it must show several of 255 that fade."""
import json, os, sys, threading, time, urllib.request
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import eyeshot

COLS, ROWS = 48, 32
FINE = 4                    # the shift is looked for on a grid this many times finer
SETTLE_S = 6.0              # how long after the burst the settled pictures are taken
BEFORE_S = 8.0              # how long the first direction is held before the turn (the memory is 64 pictures long)
MARGIN = 2                  # grid columns left out each side of the found edge and at the picture's sides
TURN = os.path.join(eyeshot.PROFILE, "sh2vr_turn.txt")
B = "http://127.0.0.1:%d/api/" % eyeshot.PORT
ASK_TEXT = "1\n"            # --finished: "1 out" = the picture DLSS hands back (what the headset gets), not the game's own drawn picture


def get(p):
    return json.load(urllib.request.urlopen(B + p, timeout=30))


def post(p, d):
    r = urllib.request.Request(B + p, data=json.dumps(d).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=30))


def pawn():
    p = get("player")
    for k in ("pawn", "Pawn"):
        v = p.get(k)
        if isinstance(v, dict) and v.get("address"): return v["address"]
        if isinstance(v, str) and v.startswith("0x"): return v
    raise SystemExit("edgeline: the connector named no pawn: %s" % json.dumps(p)[:200])


def arms():
    r = get("explorer/objects_by_class?className=/Script/Engine.PoseableMeshComponent&limit=50")
    got = [x["address"] for x in r["results"] if "PersistentLevel" in x["fullName"]]
    return got[0] if got else None


def hide(p, a, hidden):
    post("explorer/method", {"address": p, "methodName": "SetActorHiddenInGame", "args": {"bNewHidden": bool(hidden)}})
    if a: post("explorer/method", {"address": a, "methodName": "SetHiddenInGame", "args": {"NewHidden": bool(hidden), "bPropagateToChildren": True}})


def turn(deg):
    tmp = TURN + ".tmp"
    with open(tmp, "w") as f: f.write("%g 0\n" % deg)
    os.replace(tmp, TURN)


def take(timeout=4.0):
    """one two-eye picture as the mod hands it over; quicker than eyeshot.take (which sleeps 0.4 s a picture)"""
    before = os.path.getmtime(eyeshot.BMP) if os.path.exists(eyeshot.BMP) else 0
    with open(eyeshot.ASK, "w") as f: f.write(ASK_TEXT)
    t = time.time()
    while time.time() - t < timeout:
        if os.path.exists(eyeshot.BMP) and os.path.getmtime(eyeshot.BMP) > before:
            time.sleep(0.06)
            return True
        time.sleep(0.02)
    return False


def grids(cols=COLS, rows=ROWS):
    """both eyes as grids of mean brightness: [eye][row][col]; None when the file is just being written"""
    from PIL import Image
    for _ in range(5):
        try:
            im = Image.open(eyeshot.BMP).convert("L"); im.load(); break
        except Exception:
            time.sleep(0.05)
    else:
        return None
    w, h = im.size
    out = []
    for box in ((0, 0, w // 2, h), (w // 2, 0, w, h)):
        b = im.crop(box).resize((cols, rows), Image.BOX).tobytes()
        out.append([[float(b[r * cols + c]) for c in range(cols)] for r in range(rows)])
    return out


def mean_of(n, cols=COLS, rows=ROWS):
    got = []
    while len(got) < n:
        if not take(): sys.exit("edgeline: the mod gave no picture (is the game in play?)")
        g = grids(cols, rows)
        if g: got.append(g)
        time.sleep(0.25)
    return [[[sum(g[e][r][c] for g in got) / n for c in range(cols)] for r in range(rows)] for e in (0, 1)]


def found_shift(v, s, r0, r1):
    """by how many fine columns the picture moved: s[c] = v[c + k]. + = the picture's content moved left (a turn to the right)"""
    cols = len(v[0]); best = (1e9, 0)
    for k in range(-cols * 3 // 4, cols * 3 // 4 + 1):
        d, n = 0.0, 0
        for r in range(r0, r1):
            for c in range(max(0, -k), min(cols, cols - k)):
                d += abs(s[r][c] - v[r][c + k]); n += 1
        if n >= (r1 - r0) * cols // 4 and d / n < best[0]: best = (d / n, k)
    return best[1], best[0]


def main():
    a = sys.argv[1:]
    def opt(name, default=None):
        if name in a:
            i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return v
        return default
    by = float(opt("--turn", 35)); start = float(opt("--from", 0)); at = opt("--at"); out = opt("--out"); label = opt("--label", "")
    ra, rb = (float(x) for x in opt("--rows", "0.55,0.95").split(","))
    global ASK_TEXT
    if "--finished" in a: a.remove("--finished"); ASK_TEXT = "1 out\n"
    keep_james = "--keep-james" in a
    if keep_james: a.remove("--keep-james")
    sets = []
    while "--set" in a:
        i = a.index("--set"); sets.append(a[i + 1].split("=", 1)); del a[i:i + 2]
    seconds = float(a[0]) if a else 8.0
    if out: os.makedirs(out, exist_ok=True)
    if os.path.exists(TURN): sys.exit("edgeline: sh2vr_turn.txt is already in the profile (another test running?): stopped, nothing changed")
    was = {}
    for name, value in sets:
        try: d = get("console/cvar?name=" + name); was[name] = d.get("float", d.get("value"))
        except Exception: was[name] = None
        if was[name] is None: sys.exit("edgeline: %s cannot be read, so it could not be put back: not set, stopped" % name)
        print("set %s = %s (was %s): %s" % (name, value, was[name], eyeshot.cvar(name, value)[:50].strip()))
    holding = [True]
    def holder():
        while holding[0]:
            for name, value in sets: eyeshot.cvar(name, value)
            time.sleep(0.25)
    if sets: threading.Thread(target=holder, daemon=True).start()
    p = pawn(); arm = arms()
    r0, r1 = int(ROWS * ra), int(ROWS * rb)
    try:
        if at:
            x, y, z = (float(v) for v in at.split(","))
            post("explorer/method", {"address": p, "methodName": "K2_SetActorLocation", "args": {"NewLocation": {"X": x, "Y": y, "Z": z}, "bSweep": False, "bTeleport": True}})
        if not keep_james: hide(p, arm, True)
        turn(start); time.sleep(BEFORE_S + (4.0 if at else 0.0))
        V = mean_of(3); Vf = mean_of(1, COLS * FINE, ROWS)
        turn(start + by); t0 = time.time()
        burst = []
        while time.time() - t0 < seconds + 1.0:
            if not take(): print("no picture"); continue
            t = time.time() - t0; g = grids()
            if g is None: continue
            burst.append((t, g))
            if out:
                from PIL import Image
                Image.open(eyeshot.BMP).convert("RGB").resize((1200, 660)).save(os.path.join(out, "%st%05.2f.jpg" % (label + "-" if label else "", t)), quality=88)
        time.sleep(SETTLE_S)
        S = mean_of(3); Sf = mean_of(1, COLS * FINE, ROWS)
        if out:
            from PIL import Image
            Image.open(eyeshot.BMP).convert("RGB").resize((1200, 660)).save(os.path.join(out, "%ssettled.jpg" % (label + "-" if label else "")), quality=88)
    finally:
        holding[0] = False; time.sleep(0.4)
        if os.path.exists(TURN): os.remove(TURN)
        if not keep_james: hide(p, arm, False)
        for name, value in sets:
            if was.get(name) is not None: eyeshot.cvar(name, was[name])
    for e, eye in ((0, "left"), (1, "right")):
        k, err = found_shift(Vf[e], Sf[e], r0, r1); k = k / FINE
        n_new = int(abs(k))
        if n_new < 4:
            print("%s %s eye: the picture moved by only %.1f columns of %d: no turn seen (is the build's dev turn working? is the game paused?)" % (label, eye, k, COLS)); continue
        if n_new > COLS - 4 * MARGIN - 4:
            print("%s %s eye: the turn (%.1f columns of %d) leaves no ground that stayed in view: turn less" % (label, eye, k, COLS)); continue
        if k > 0: new = range(COLS - n_new + MARGIN, COLS - MARGIN); kept = range(MARGIN, COLS - n_new - n_new // 2 - MARGIN)
        else: new = range(MARGIN, n_new - MARGIN); kept = range(n_new + n_new // 2 + MARGIN, COLS - MARGIN)   # half as much again is left out: the fresh part reached further than the found shift (2027-01-02, real headset: 21 columns against 14.5)
        new, kept = list(new), list(kept)
        def part(g, cols): return sum(g[e][r][c] - S[e][r][c] for r in range(r0, r1) for c in cols) / ((r1 - r0) * len(cols))
        # the first burst picture that is already the turned view: it lies nearer to S than to V
        def dist(g, ref): return sum(abs(g[e][r][c] - ref[e][r][c]) for r in range(r0, r1) for c in range(COLS)) / ((r1 - r0) * COLS)
        rows = [(t, part(g, new), part(g, kept)) for t, g in burst if dist(g, S) < dist(g, V)]
        first = next(((t, g) for t, g in burst if dist(g, S) < dist(g, V)), None)
        if not rows: print("%s %s eye: no burst picture shows the turned view" % (label, eye)); continue
        print("%s %s eye: the turn moved the picture by %.1f columns of %d (fit %.1f); NEW ground = columns %d..%d, KEPT = %d..%d; rows %d..%d; settled ground reads %.1f (new) / %.1f (kept) of 255"
              % (label, eye, k, COLS, err, new[0], new[-1], kept[0], kept[-1], r0, r1 - 1,
                 sum(S[e][r][c] for r in range(r0, r1) for c in new) / ((r1 - r0) * len(new)), sum(S[e][r][c] for r in range(r0, r1) for c in kept) / ((r1 - r0) * len(kept))))
        t, g = first
        print("   every column at %.2f s, brighter than settled: %s" % (t, " ".join("%+.0f" % (sum(g[e][r][c] - S[e][r][c] for r in range(r0, r1)) / (r1 - r0)) for c in range(COLS))))
        for t, n, kp in rows:
            print("   %5.2f s: new %+6.2f  kept %+6.2f  EDGE LINE %+6.2f" % (t, n, kp, n - kp))
        line0 = rows[0][1] - rows[0][2]
        def under(frac):
            for t, n, kp in rows:
                if abs(n - kp) <= abs(line0) * frac: return "%.1f s" % t
            return "not within %.0f s" % seconds
        tail = [n - kp for t, n, kp in rows[-4:]]
        print("   %s eye: THE EDGE LINE starts at %+.2f of 255 (%.2f s after the turn), under half by %s, under a quarter by %s; the last readings %+.2f"
              % (eye, line0, rows[0][0], under(0.5), under(0.25), sum(tail) / len(tail)))


if __name__ == "__main__":
    main()
