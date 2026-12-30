"""shimnow.py <name> [later | sums]: a PERSON in the headset looks at something that shimmers and says "now": what does the game's own finished picture do there at
that moment? [ID SH2-082] Three times 36 pictures in a row of the left eye, nothing else touched (no setting, no turn, no jump), read as in
shimscan.py; the pictures, the maps and the place go to D:/SH2 builds/sh2-082-now/<name>/. "later" = only the pictures, no sums beside a person's game; "sums" = the sums of such a
set afterwards. Shimmer in the numbers = it is made in the game, and this is
the place to test at. Nothing in the numbers = it is made after the game (the way to the headset, OFXR-Bridge)."""
import os, re, sys, time
os.environ.setdefault("FRAMES", "36")
import shimscan, shimburst as s
import numpy as np, cv2
from PIL import Image
name = sys.argv[1]; out = os.path.join("D:/SH2 builds/sh2-082-now", name); os.makedirs(out, exist_ok=True)
how = sys.argv[2] if len(sys.argv) > 2 else ""
place = [] if how == "sums" else [l for l in open(s.LOG, "rb").read()[-80000:].decode("utf-8", "replace").splitlines() if "place: James" in l][-1:]
if how != "sums": print(time.strftime("%H:%M:%S"), place[0][60:200] if place else "no place line"); print("size", s.now_is("r.ScreenPercentage"), "model", s.now_is("r.NGX.DLSS.Preset"), "light grid", s.now_is("r.Lumen.ScreenProbeGather.DownsampleFactor"), "sharpen", s.now_is("r.Tonemapper.Sharpen"))
try: got = [np.load(os.path.join(out, "%d.npy" % k)) for k in range(3)] if how == "sums" else [s.burst().copy() for _ in range(3)]      # first all the pictures (the person is standing there), then the sums
finally: os.path.exists(s.ASK) and os.remove(s.ASK)
if how != "sums":
    print("TAKEN: the person can move again", flush=True)
    for k, p in enumerate(got): np.save(os.path.join(out, "%d.npy" % k), p)
if how == "later": sys.exit(0)
for k, p in enumerate(got):
    fine, soft, whole = shimscan.spread(p); f8 = cv2.blur(fine, (24, 24))
    print("%d  FINE %.2f, worst 1%% %.2f | SOFT %.2f %%, worst 1%% %.2f %% | whole picture %.1f +- %.2f | fine spots %s | soft spots %s" % (k + 1, fine.mean(), np.percentile(fine, 99), soft.mean(), np.percentile(soft, 99), whole.mean(), whole.std(),
          " ".join("(%d %d) %.1f" % (x + 96, y + 96, v) for x, y, v in shimscan.tops(f8, 100)), " ".join("(%d %d) %.1f%%" % (4 * x + 96, 4 * y + 96, v) for x, y, v in shimscan.tops(soft, 30))), flush=True)
    g = p[18][96:-96, 96:-96]; a = cv2.dilate(np.clip(fine * 12, 0, 255), np.ones((3, 3))); b = cv2.resize(np.clip(soft * 25, 0, 255), (g.shape[1], g.shape[0]))
    Image.fromarray(np.hstack([cv2.resize(v.astype(np.uint8), (704, 704), interpolation=cv2.INTER_AREA) for v in (g, a, b)])).save(os.path.join(out, "%d.jpg" % k), quality=88)
