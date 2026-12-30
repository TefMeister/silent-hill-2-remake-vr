"""shimburst.py <out folder> <rounds> <name:setting=value,...> ... : the shimmer between one frame and the next, in the FINISHED picture of the left
eye (eyeburst.cpp: 12 frames in a row, lossless), James standing, the view turning steadily to and fro (sh2vr_turn.txt). [ID SH2-082]

Every frame is lined up with the one before and the one after (a turn of the head moves the whole picture by one rule, near and far alike; what
still moves a little, swaying leaves, is followed by optical flow). What a point then shows that NEITHER neighbour shows is flicker:
    f(t) = the smaller of |p(t) - p(t-1)| and |p(t) - p(t+1)|, where both point the same way, else 0
FINE = that in detail of a few pixels, SOFT = in soft areas (changing light). Mean and worst 1 % of the picture, shades of 255 at GAIN 4.
The sets are run <rounds> times in turn (base, a, b, base, a, b ...), so a drift of the place shows as a spread of the same set.
Environment: TURN="yaw sway speed" (45 3 6), FRAMES=12, SETTLE=3, BOXES="name:x0,y0,x1,y1;..." (pixels of the finished picture).
sh2vr_notune.txt keeps tuning.cpp from putting its values back; the values go in through sh2vr_devcvars.txt (the last line of a name counts)."""
import os, re, struct, sys, time
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import cv2
import numpy as np
from PIL import Image
import eyeshot
from shimtest import now_is, CV, OFF, LOG
cv2.setNumThreads(2)
P = eyeshot.PROFILE; ASK, RAW, TURN = (os.path.join(P, f) for f in ("sh2vr_eyeburst.txt", "sh2vr_eyeburst.raw", "sh2vr_turn.txt"))
FRAMES, SETTLE = int(os.environ.get("FRAMES", 12)), float(os.environ.get("SETTLE", 3))
YAW, SWAY, SPEED = (float(v) for v in os.environ.get("TURN", "45 3 6").split())
BOX = {b.split(":")[0]: tuple(int(v) for v in b.split(":")[1].split(",")) for b in os.environ.get("BOXES", "").split(";") if b}
X, Y, W, H = 256, 300, 1600, 1600   # the asked part of the 2112 x 2304 picture: its middle, where one looks


def burst(timeout=12.0):
    before = os.path.getmtime(RAW) if os.path.exists(RAW) else 0
    open(ASK, "w").write("%s %d %d %d %d %d\n" % (os.environ.get("GAIN", "4"), FRAMES, X, Y, W, H)); t = time.time()
    while time.time() - t < timeout:
        if os.path.exists(RAW) and os.path.getmtime(RAW) > before:
            time.sleep(0.05)
            try: b = open(RAW, "rb").read()
            except PermissionError: continue   # just being put in place
            m, w, h, n = struct.unpack("4I", b[:16])
            if m == 0x31304245 and len(b) == 16 + w * h * n: return np.frombuffer(b, np.uint8, offset=16).reshape(n, h, w)
        time.sleep(0.05)
    raise SystemExit("no burst came: is the game in play, and b218 or newer in?")


def rule(a, b):
    """the 3 x 3 rule that takes a point of a to its place in b"""
    p = cv2.goodFeaturesToTrack(a, 1500, 0.01, 12)
    q, ok, _ = cv2.calcOpticalFlowPyrLK(a, b, p, None, winSize=(31, 31), maxLevel=4)
    ok = ok.ravel() == 1
    m, used = cv2.findHomography(p[ok], q[ok], cv2.RANSAC, 0.7)
    return m, float(used.mean())


def onto(a, b, grid):
    """frame b as seen from frame a's place"""
    m, used = rule(a, b); w = cv2.warpPerspective(b, m, (a.shape[1], a.shape[0]), flags=cv2.INTER_LANCZOS4 | cv2.WARP_INVERSE_MAP, borderMode=cv2.BORDER_REPLICATE)
    dis = cv2.DISOpticalFlow_create(cv2.DISOPTICAL_FLOW_PRESET_FAST); f = dis.calc(a, w, None); f = cv2.GaussianBlur(f, (0, 0), 4)   # smooth: it may follow a branch, not a sparkle
    pts = cv2.perspectiveTransform((grid + f).reshape(-1, 1, 2), m).reshape(grid.shape)
    c = m @ np.array([a.shape[1] / 2, a.shape[0] / 2, 1.0]); c = c[:2] / c[2]
    return cv2.remap(b, pts, None, cv2.INTER_LANCZOS4, borderMode=cv2.BORDER_REPLICATE).astype(np.float32), float(c[0] - a.shape[1] / 2), used


def flicker(pics):
    pics = np.stack([cv2.GaussianBlur(p, (0, 0), 0.8) for p in pics])   # the finest grain off: moving a picture by part of a pixel makes errors there (checked on made pictures)
    grid = np.dstack(np.meshgrid(np.arange(pics.shape[2], dtype=np.float32), np.arange(pics.shape[1], dtype=np.float32)))
    def one(t):
        a = pics[t].astype(np.float32); (p, dx, u1), (q, _, u2) = onto(pics[t], pics[t - 1], grid), onto(pics[t], pics[t + 1], grid); r = []
        for s in (0, 1):
            x, y, z = ((v - cv2.GaussianBlur(v, (0, 0), 3)) if s == 0 else cv2.GaussianBlur(v, (0, 0), 8) for v in (a, p, q))
            d, e = x - y, x - z; r.append(np.where(d * e > 0, np.minimum(np.abs(d), np.abs(e)), 0)[64:-64, 160:-160])
        return r + [abs(dx), min(u1, u2)]
    with ThreadPoolExecutor(4) as ex: got = list(ex.map(one, range(1, len(pics) - 1)))
    return np.mean([g[0] for g in got], 0), np.mean([g[1] for g in got], 0), float(np.median([g[2] for g in got])), float(np.min([g[3] for g in got]))


if __name__ == "__main__":
    out, rounds = sys.argv[1], int(sys.argv[2]); os.makedirs(out, exist_ok=True)
    sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":", 1)[1].split(",") if kv)) for a in sys.argv[3:]]
    keep = open(CV, "rb").read(); touched = sorted({k for _, d in sets for k in d}); base = {k: now_is(k) for k in touched}
    print("before:", base); assert all(v is not None for v in base.values()) and not os.path.exists(OFF)
    def put(d): open(CV, "wb").write(keep.rstrip() + b"\n" + "".join("%s %s\n" % (k, d.get(k, "%g" % base[k])) for k in touched).encode())
    tab, maps = {}, {}
    pool = ThreadPoolExecutor(1); jobs = []   # the sums run beside the next set's settling
    def work(tag, name, pics, got):
        fine, softp, moved, used = flicker(pics); tab.setdefault(name, []).append((fine.mean(), np.percentile(fine, 99), softp.mean(), np.percentile(softp, 99))); maps.setdefault(name, []).append(fine)
        print(time.strftime("%H:%M:%S"), "%-10s FINE %.3f, worst 1%% %.2f | SOFT %.3f, worst 1%% %.2f | light %.0f, the view moved %.1f px a frame, %.0f %% of the points on the rule | " % (tag, *tab[name][-1], pics.mean(), moved, 100 * used),
              "; ".join("%s %.2f" % (b, fine[max(y0 - Y - 64, 0):y1 - Y - 64, max(x0 - X - 160, 0):x1 - X - 160].mean()) for b, (x0, y0, x1, y1) in BOX.items()), got, flush=True)
    try:
        open(OFF, "w").write("shimburst\n"); open(TURN, "w").write("%g 0 %g %g\n" % (YAW, SWAY, SPEED)); time.sleep(1.0)
        for r in range(rounds):
            for name, d in sets:
                put(d); time.sleep(SETTLE); got = {k.split(".")[-1]: now_is(k) for k in touched}; pics = burst()
                if r == 0: Image.fromarray(pics[len(pics) // 2]).save(os.path.join(out, name + ".png")); np.save(os.path.join(out, name + "-cut.npy"), pics[:, 500:1012, 500:1012])
                jobs.append(pool.submit(work, "%s %d" % (name, r + 1), name, pics.copy(), got))
    finally:
        put({}); os.path.exists(ASK) and os.remove(ASK); os.path.exists(TURN) and os.remove(TURN); time.sleep(2.0); print("after:", {k: now_is(k) for k in touched})
        open(CV, "wb").write(keep); os.path.exists(OFF) and os.remove(OFF)
    for j in jobs: j.result()
    print("\nset         FINE mean (each round)            worst 1 %             SOFT mean")
    for name, v in tab.items():
        v = np.array(v); print("%-10s  %.3f (%s)   %.2f (%s)   %.3f" % (name, v[:, 0].mean(), " ".join("%.3f" % x for x in v[:, 0]), v[:, 1].mean(), " ".join("%.2f" % x for x in v[:, 1]), v[:, 2].mean()))
        m = np.mean(maps[name], 0); m = m[:m.shape[0] // 4 * 4, :m.shape[1] // 4 * 4].reshape(m.shape[0] // 4, 4, -1, 4).max((1, 3)); Image.fromarray(np.clip(m * 10, 0, 255).astype(np.uint8)).save(os.path.join(out, name + "-flicker.png"))
