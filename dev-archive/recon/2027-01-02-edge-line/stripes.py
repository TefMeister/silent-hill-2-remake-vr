"""stripes.py <picture | folder | .mp4> ... [--rows R0 R1] [--burst N] [--quiet] : THE STRIPE MEASURE for the upright stripes in the mist. [ID SH2-082] 2027-01-02
No game needed. What a stripe is, learned from the saved frames: the mist's brightness is flat for about 115 to 170 points and then STEPS
by 0.3 to 3 of 255 within a few points, at the same column over the whole height of the mist; a cloud has no such step, and a thing seen
through the mist (a post, a wall's corner) has one that leans or does not reach the full height.

Per frame:
  1. MIST ONLY: a point is mist when the picture round it has no fine detail and no edge (mist_mask). Walls, fences, ground fall out.
  2. The mist rows (R0..R1) are cut into SLABS bands, one above the other. In each: the mean of every column over its mist points, and
     the STEP at every column (the mean of the ST points right of it minus the ST left of it), the mist's slow slope taken out
     (a running median over SLOW columns).
  3. A FULL-HEIGHT STEP: at least NEED of the bands have a step of TH or more, the same sign, within +-TOL columns.
     Printed: how many, where (column: size), and "size": the sum of their sizes (of 255).
Per burst (frames in a row; a clip of bursts with black gaps is cut at the gaps):
  4. "size a frame": the sum of the full-height steps' sizes, averaged over the burst's frames: THE number to compare settings with,
     under the same shake at the same place (the few real things seen through the mist count the same in every run; the run with the
     fog off is their floor). And "born": the mean size of the step at the FIRST boundary (columns BORN), see below.
What the clip of 2027-01-02 showed (324 frames): a step is BORN one frame's turn in from the picture's edge (column 167 +-5 at 150
degrees a second), when the view turns toward that edge, and then slides across with the scene, one frame's turn a frame (167, 313, 441,
555, 658, 754, 850, 936, 1016), fading by about 0.85 a frame. So it is the border between what this frame uncovered and what the
frame before had: each freshly uncovered strip of mist starts at its own level. A locked-columns number was tried and reads nought:
the stripes are NOT fixed to the picture.
stripe(frame), burst_summary(list of stripe results) are what the live tools import."""
import os, sys
import numpy as np
from numpy.lib.stride_tricks import sliding_window_view as sw

ROUGH, EDGE, BOX = 0.9, 6.0, 24          # mist_mask: the mean point-to-point change in a 24-box; the largest smoothed change near
ST, SLOW, SLABS, MINROWS = 8, 120, 4, 0.6
TH, NEED, TOL = 0.3, 3, 5
ROWS = (30, 390)                          # of a 640-high shake.py picture (the eye's rows 530..890); a 1400-high shakeclip picture: 230 590


def _box(a, n, axis):
    c = np.cumsum(np.insert(a, 0, 0, axis=axis), axis=axis)
    s = [slice(None)] * a.ndim; e = [slice(None)] * a.ndim
    s[axis] = slice(n, None); e[axis] = slice(None, -n)
    out = (c[tuple(s)] - c[tuple(e)]) / n
    pad = [(0, 0)] * a.ndim; pad[axis] = (n // 2, a.shape[axis] - out.shape[axis] - n // 2)
    return np.pad(out, pad, mode="edge")


def _maxbox(a, n):
    p = np.pad(a, ((n // 2, n - 1 - n // 2), (0, 0)), mode="edge"); a = sw(p, n, axis=0).max(-1)
    p = np.pad(a, ((0, 0), (n // 2, n - 1 - n // 2)), mode="edge"); return sw(p, n, axis=1).max(-1)


def mist_mask(f):
    f = f.astype(np.float32)
    g = np.abs(np.diff(f, axis=1, append=f[:, -1:])) + np.abs(np.diff(f, axis=0, append=f[-1:, :]))
    rough = _box(_box(g, BOX, 0), BOX, 1)
    s = _box(_box(f, 4, 0), 4, 1)
    e = np.pad(np.abs(s[:, 8:] - s[:, :-8]), ((0, 0), (4, 4)), mode="edge"); ev = np.pad(np.abs(s[8:, :] - s[:-8, :]), ((4, 4), (0, 0)), mode="edge")
    edge = _maxbox(np.maximum(e, ev)[::2, ::2], BOX // 2 + 1).repeat(2, 0).repeat(2, 1)[:f.shape[0], :f.shape[1]]
    if edge.shape != f.shape: edge = np.pad(edge, ((0, f.shape[0] - edge.shape[0]), (0, f.shape[1] - edge.shape[1])), mode="edge")
    return (rough < ROUGH) & (edge < EDGE)


def steps(f, rows=None):
    """-> D (SLABS x W): the step at every column of every band, NaN where that band has no mist there."""
    f = np.asarray(f, np.float32)
    if f.ndim == 3: f = f[..., :3].mean(-1)
    r0, r1 = rows or ROWS; f = f[r0:r1]; m = mist_mask(f); hs = f.shape[0] // SLABS; W = f.shape[1]; D = np.full((SLABS, W), np.nan, np.float32)
    x = np.arange(ST, W - ST)
    for k in range(SLABS):
        a, mm = f[k * hs:(k + 1) * hs], m[k * hs:(k + 1) * hs]; n = mm.sum(0); ok = n >= MINROWS * hs
        p = np.where(n > 0, (a * mm).sum(0) / np.maximum(n, 1), 0.0); c = np.cumsum(np.insert(p, 0, 0)); ko = np.cumsum(np.insert(ok.astype(int), 0, 0))
        good = (ko[x + ST] - ko[x - ST]) == 2 * ST
        if good.sum() < SLOW: continue
        d = (((c[x + ST] - c[x]) - (c[x] - c[x - ST])) / ST)[good]
        d = d - np.median(sw(np.pad(d, (SLOW // 2, SLOW // 2), mode="edge"), SLOW + 1), axis=-1)
        D[k, x[good]] = d
    return D


def full_height(D):
    """-> [(column, size)] : the steps at least NEED bands agree on."""
    W = D.shape[1]; peaks = []
    for k in range(SLABS):
        a = np.nan_to_num(np.abs(D[k]))
        for i in np.where(a >= TH)[0]:
            lo, hi = max(0, i - 20), min(W, i + 21)
            if a[i] == a[lo:hi].max(): peaks.append((int(i), k, float(D[k, i])))
    peaks.sort(); out = []; used = set()
    for n, (i, k, v) in enumerate(peaks):
        if n in used: continue
        grp = [(j, kk, vv, q) for q, (j, kk, vv) in enumerate(peaks) if abs(j - i) <= TOL * 2 and (vv > 0) == (v > 0) and q not in used]
        med = float(np.median([g[0] for g in grp])); grp = [g for g in grp if abs(g[0] - med) <= TOL]
        if len({g[1] for g in grp}) >= NEED:
            out.append((int(round(med)), float(np.mean([g[2] for g in grp])))); used.update(g[3] for g in grp)
    return out


def stripe(f, rows=None):
    D = steps(f, rows); fh = full_height(D)
    return {"steps": len(fh), "size": float(sum(abs(s) for _, s in fh)), "where": fh, "mist_cols": int((~np.isnan(D)).any(0).sum()), "D": D}


BORN = (150, 185)


def burst_summary(rs):
    """rs: stripe() results of frames in a row -> (size a frame, frames with a step, steps a frame, born: mean size at the first boundary over the frames that have one, how many)"""
    size = float(np.mean([r["size"] for r in rs])); born = [abs(s) for r in rs for c, s in r["where"] if BORN[0] <= c <= BORN[1]]
    return size, sum(1 for r in rs if r["steps"]), float(np.mean([r["steps"] for r in rs])), (float(np.mean(born)) if born else 0.0), len(born)


def frames_of(path):
    if path.lower().endswith(".mp4"):
        import subprocess, json
        j = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=width,height", "-of", "json", path]))["streams"][0]
        w, h = j["width"], j["height"]
        p = subprocess.Popen(["ffmpeg", "-v", "error", "-i", path, "-f", "rawvideo", "-pix_fmt", "gray", "-"], stdout=subprocess.PIPE); i = 0
        while True:
            b = p.stdout.read(w * h)
            if len(b) < w * h: break
            yield "frame %04d" % i, np.frombuffer(b, np.uint8).reshape(h, w); i += 1
    elif os.path.isdir(path):
        for n in sorted(os.listdir(path)):
            if n.lower().endswith(".png"): yield from frames_of(os.path.join(path, n))
    else:
        from PIL import Image
        yield os.path.basename(path), np.asarray(Image.open(path).convert("L"))


if __name__ == "__main__":
    a = sys.argv[1:]; rows = None; quiet = "--quiet" in a
    if quiet: a.remove("--quiet")
    if "--rows" in a: i = a.index("--rows"); rows = (int(a[i + 1]), int(a[i + 2])); del a[i:i + 3]
    for path in a:
        clip = path.lower().endswith(".mp4"); cur = []; nb = 0
        def close():
            global cur, nb
            if clip and len(cur) > 2:
                nb += 1; z, nf, ns, bo, nbo = burst_summary([c[1] for c in cur])
                print("BURST %d (%s to %s): SIZE A FRAME %.2f of 255; frames with a full-height step %d of %d; steps a frame %.2f; born %.2f (n=%d)" % (nb, cur[0][0], cur[-1][0], z, nf, len(cur), ns, bo, nbo))
            cur = []
        for name, f in frames_of(path):
            if f.max() < 8: close(); continue     # a black gap between bursts
            r = stripe(f, rows); cur.append((name, r))
            if not quiet: print("%-26s full-height steps %d  size %4.1f  mist columns %4d  %s" % (name, r["steps"], r["size"], r["mist_cols"], " ".join("%d:%+.1f" % w for w in r["where"])))
        close()
