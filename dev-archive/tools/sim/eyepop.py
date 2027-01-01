"""eyepop.py [seconds] [--no-refresh] [--gain G] [--out DIR] : does a refresh of the far-light store make the two eyes differ, and for how long?
[ID SH2-082] 2027-01-01. The game runs on the pretend headset, James standing still (nothing else may change the picture).
  - three two-eye pictures first (the base: how much the eyes differ by themselves, the parallax included);
  - then the far-light store is refreshed whole for a few frames, as lightfresh.cpp does when a part of the world loads
    (r.Lumen.RadianceCache.ForceFullUpdate 1, then 0), unless --no-refresh (the control: the same pictures, nothing done);
  - then a two-eye picture as fast as the mod hands them over, for `seconds` (default 8).
For every picture: how much the LEFT and the RIGHT eye differ, tile by tile (12 x 8 tiles of each eye, mean brightness
of 255), less the base's own difference in that tile: the mean over the tiles, the worst tile, and how much EACH eye
changed against its own base picture. A pop that fades = a worst tile that jumps and then comes down.
Pictures go to --out as small JPGs when given."""
import json, os, sys, time, urllib.request
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import eyeshot

COLS, ROWS = 12, 8


def tiles(path=eyeshot.BMP):
    from PIL import Image
    im = Image.open(path).convert("L")
    w, h = im.size
    out = []
    for box in ((0, 0, w // 2, h), (w // 2, 0, w, h)):
        e = im.crop(box).resize((COLS, ROWS), Image.BOX)
        out.append([float(v) for v in e.tobytes()])
    return out


def main():
    a = sys.argv[1:]
    out = a[a.index("--out") + 1] if "--out" in a else None
    gain = float(a[a.index("--gain") + 1]) if "--gain" in a else 1.0   # a dark room: the picture times this, so a small change is not lost in whole numbers
    if "--gain" in a: del a[a.index("--gain"):a.index("--gain") + 2]
    seconds = float(next((x for x in a if x.replace(".", "").isdigit()), 8))
    if out: os.makedirs(out, exist_ok=True)
    base = []
    for i in range(3):
        if not eyeshot.take(gain): sys.exit("eyepop: the mod gave no picture")
        base.append(tiles()); time.sleep(0.3)
    n = COLS * ROWS
    bl = [sum(b[0][k] for b in base) / 3 for k in range(n)]; br = [sum(b[1][k] for b in base) / 3 for k in range(n)]
    gap0 = [bl[k] - br[k] for k in range(n)]
    noise = max(max(abs(b[0][k] - bl[k]), abs(b[1][k] - br[k])) for b in base for k in range(n))
    print("base: the eyes differ by %.2f of 255 a tile by themselves (worst tile %.1f); picture to picture a tile moves at most %.2f"
          % (sum(abs(g) for g in gap0) / n, max(abs(g) for g in gap0), noise))
    if "--no-refresh" not in a:
        print("refresh:", eyeshot.cvar("r.Lumen.RadianceCache.ForceFullUpdate", 1)[:60].strip())
        time.sleep(0.15)
        eyeshot.cvar("r.Lumen.RadianceCache.ForceFullUpdate", 0)
    else:
        print("control: nothing refreshed")
    t0 = time.time(); i = 0
    while time.time() - t0 < seconds:
        if not eyeshot.take(gain, timeout=4.0): print("no picture"); continue
        t = time.time() - t0; l, r = tiles(); i += 1
        gap = [abs((l[k] - r[k]) - gap0[k]) for k in range(n)]
        dl = [abs(l[k] - bl[k]) for k in range(n)]; dr = [abs(r[k] - br[k]) for k in range(n)]
        w = max(range(n), key=lambda k: gap[k])
        print("%5.2f s: eyes apart %.2f mean, worst tile %.1f (col %d row %d); left eye changed %.2f mean / %.1f worst, right eye %.2f / %.1f"
              % (t, sum(gap) / n, gap[w], w % COLS, w // COLS, sum(dl) / n, max(dl), sum(dr) / n, max(dr)))
        if out:
            from PIL import Image
            Image.open(eyeshot.BMP).convert("RGB").resize((968, 532)).save(os.path.join(out, "t%05.2f.jpg" % t), quality=80)


if __name__ == "__main__":
    main()
