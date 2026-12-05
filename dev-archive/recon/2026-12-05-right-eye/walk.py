"""walk.py [steps=4] [metres=6]: does the right eye fall behind when James moves? He is put `metres` further along
   +X each step (K2_SetActorLocation, the save's own height), then each eye's whole-picture brightness is read 1 s and
   5 s after the move and once more after a forced full refresh of the far-light store. If "5 s after" differs from
   "after a full refresh" in the RIGHT eye only, that eye's store is not being kept up by itself. He is put back at
   the end. The whole picture is not the same view in both eyes: compare each eye with ITSELF across the three reads."""
import os, sys, time
import numpy as np
from PIL import Image
import eyes
from eyes import sky, vb_sim
sys.path.insert(0, os.path.join(eyes.HERE, "..", "2026-12-03b-graded-bar"))
import ue


def both(tag):
    p = os.path.join(eyes.TMP, "walk-" + tag + ".png")
    vb_sim.screenshot(p)
    a = np.asarray(Image.open(p).convert("L"), dtype=np.float32)
    half = a.shape[1] // 2
    # the lower two thirds: the ground and what stands on it (the sky and far fog are not lit by the store)
    y0 = a.shape[0] // 3
    return float(a[y0:, :half].mean()), float(a[y0:, half:].mean())


steps = int(sys.argv[1]) if len(sys.argv) > 1 else 4
metres = float(sys.argv[2]) if len(sys.argv) > 2 else 6.0
dx = float(os.environ.get("WALK_DX", "1")); dy = float(os.environ.get("WALK_DY", "0"))
P = ue.pawn(); x0, y0, z0 = ue.loc(P)
print("start %.0f %.0f %.0f" % (x0, y0, z0), flush=True)
vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
try:
    for i in range(1, steps + 1):
        ue.setloc(P, x0 + dx * metres * 100 * i, y0 + dy * metres * 100 * i, z0 + 20)
        time.sleep(1.0); a = both("%d-a" % i)
        time.sleep(4.0); b = both("%d-b" % i)
        sky.cmd("r.Lumen.RadianceCache.ForceFullUpdate 1"); time.sleep(2.0); sky.cmd("r.Lumen.RadianceCache.ForceFullUpdate 0")
        time.sleep(1.5); c = both("%d-c" % i)
        print("step %d (%4.0f m)  L: 1 s %5.1f, 5 s %5.1f, refreshed %5.1f   R: 1 s %5.1f, 5 s %5.1f, refreshed %5.1f   R change by the refresh %+5.1f%%, L %+5.1f%%"
              % (i, metres * i, a[0], b[0], c[0], a[1], b[1], c[1], 100 * (c[1] / b[1] - 1), 100 * (c[0] / b[0] - 1)), flush=True)
finally:
    ue.setloc(P, x0, y0, z0 + 20)
    print("back at", ue.loc(P), "paused" if False else "", flush=True)
