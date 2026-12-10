"""flashes.py [pictures per stretch]: Tefa saw green speckles and purple flashes (2026-12-10 23:3x, a picture of the
flat window). A fast series of pictures with the game's own way, the worker way, the game's own way again: the
count of loud green and loud purple pixels in each, the worst picture of each stretch kept. Ends on the game's own bytes."""
import os, sys, time
import ab
from PIL import Image
import numpy as np
H = os.path.dirname(os.path.abspath(__file__)); p, g = ab.p, ab.g
N = int(sys.argv[1]) if len(sys.argv) > 1 else 40
def count(f):
    a = np.asarray(Image.open(f).convert("RGB")).astype(int); r, gr, b = a[..., 0], a[..., 1], a[..., 2]
    return int(((gr > 140) & (r < gr * 0.55) & (b < gr * 0.55)).sum()), int(((r > 140) & (b > 140) & (gr < r * 0.55)).sum())
def stretch(tag):
    worst, rows = (-1, None), []
    t = time.time()
    for i in range(N):
        f = os.path.join(H, "fl-tmp.png"); p.vb_sim.screenshot(f); gn, pu = count(f); rows.append((gn, pu))
        if gn + pu > worst[0]: worst = (gn + pu, i); os.replace(f, os.path.join(H, "flash-%s-worst.png" % tag))
    gs = [x[0] for x in rows]; ps = [x[1] for x in rows]
    print("%-9s %d pictures in %.0f s: green pixels median %d, max %d, pictures with > 20: %d | purple median %d, max %d, pictures with > 20: %d | paused %s" % (
        tag, N, time.time() - t, sorted(gs)[N // 2], max(gs), sum(x > 20 for x in gs), sorted(ps)[N // 2], max(ps), sum(x > 20 for x in ps), ab.unpause.paused()), flush=True)
try:
    ab.clean(); stretch("inline-1"); g.poke(ab.RVA, ab.NEW); time.sleep(1); stretch("worker"); g.poke(ab.RVA, ab.OLD); time.sleep(1); stretch("inline-2")
finally:
    g.poke(ab.RVA, ab.OLD)
