"""stencilpics.py: is the picture the same with the decal mask step off? Two pictures of each, compared pixel by pixel
(the difference between two pictures of the SAME setting is the noise floor)."""
import os, sys, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-09d-b065-load-screen")); sys.path.insert(0, os.path.join(H, "..", "2026-12-10d-less-to-draw"))
import pressrun as p, measure as m
from PIL import Image, ImageChops, ImageStat
def shot(tag, v):
    m.sky.cmd("r.Decal.StencilSizeThreshold %s" % v); time.sleep(3.0)
    f = os.path.join(H, "armory-stencil-%s.png" % tag); p.vb_sim.screenshot(f); return Image.open(f).convert("RGB")
a1 = shot("on-1", "0.1"); b1 = shot("off-1", "-1"); a2 = shot("on-2", "0.1"); b2 = shot("off-2", "-1")
m.sky.cmd("r.Decal.StencilSizeThreshold 0.1")
def d(x, y):
    df = ImageChops.difference(x, y); st = ImageStat.Stat(df)
    return "mean %.3f, max %d" % (sum(st.mean) / 3, max(e[1] for e in df.getextrema()))
print("on vs on  (noise):", d(a1, a2)); print("off vs off (noise):", d(b1, b2)); print("on vs off         :", d(a1, b1)); print("on2 vs off2       :", d(a2, b2))
