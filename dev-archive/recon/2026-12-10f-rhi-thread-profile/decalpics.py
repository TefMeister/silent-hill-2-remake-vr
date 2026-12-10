import os, sys, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "2026-12-09d-b065-load-screen")); sys.path.insert(0, os.path.join(H, "..", "2026-12-10d-less-to-draw"))
import pressrun as p, measure as m
for v in sys.argv[1:]:
    m.sky.cmd("r.Decal.FadeScreenSizeMult %s" % v); time.sleep(3.0)
    p.vb_sim.screenshot(os.path.join(H, "armory-decals-%s.png" % v)); print("picture", v, flush=True)
m.sky.cmd("r.Decal.FadeScreenSizeMult 1")
