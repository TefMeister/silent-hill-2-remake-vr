"""incidents.py [session folder]: the pretend headset's own flash incidents: per incident the reason, the time, and
the loud green / purple pixel count of every kept frame (left eye); the worst frame of each saved here as a PNG."""
import os, sys, glob, json, time
from PIL import Image
import numpy as np
H = os.path.dirname(os.path.abspath(__file__))
root = os.path.expandvars(r"%LOCALAPPDATA%/OpenXR-Simulator/flicker_incidents")
ses = sys.argv[1] if len(sys.argv) > 1 else max(glob.glob(os.path.join(root, "session_*")), key=os.path.getmtime)
def count(f):
    a = np.asarray(Image.open(f).convert("RGB")).astype(int); r, g, b = a[..., 0], a[..., 1], a[..., 2]
    return int(((g > 140) & (r < g * 0.55) & (b < g * 0.55)).sum()), int(((r > 140) & (b > 140) & (g < r * 0.55)).sum()), float(a.mean())
for d in sorted(glob.glob(os.path.join(ses, "incident_*")), key=lambda x: int(x.rsplit("_", 1)[1])):
    fs = sorted(glob.glob(os.path.join(d, "*_color_L.bmp"))); rows = [count(f) for f in fs]
    why = ""
    try: why = [l for l in open(os.path.join(d, "LLM_REVIEW.md"), encoding="utf-8", errors="replace").read().splitlines() if "eason" in l][:1]
    except OSError: pass
    print(os.path.basename(d), time.strftime("%H:%M:%S", time.localtime(os.path.getmtime(d))), why)
    print("   green:", [r[0] for r in rows]); print("   purple:", [r[1] for r in rows]); print("   mean:", ["%.0f" % r[2] for r in rows])
    if rows:
        i = max(range(len(rows)), key=lambda k: rows[k][0] + rows[k][1])
        if rows[i][0] + rows[i][1] > 0: Image.open(fs[i]).save(os.path.join(H, "incident-%s-worst-L.png" % os.path.basename(d).split("_")[1]))
