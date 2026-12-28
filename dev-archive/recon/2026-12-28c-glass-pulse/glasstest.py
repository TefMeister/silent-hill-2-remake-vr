"""glasstest.py <out folder> <pictures> <name:setting=value,setting=value> ... : how much do the kitchen cupboard's panes jump
from picture to picture under each set of values? [ID SH2-159, F-701]. James and the headset stand still (-8122 29859, yaw -81).
sh2vr_notune.txt keeps tuning.cpp from putting its own values back meanwhile; the values go in through sh2vr_devcvars.txt.
"base" = nothing changed (our tuned values written out). At the end the tuned values are written back, then both files as they were."""
import os, re, sys, time, urllib.request, json, warnings
warnings.simplefilter("ignore")
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import eyeshot
import numpy as np
from PIL import Image
out, n = sys.argv[1], int(sys.argv[2]); os.makedirs(out, exist_ok=True)
sets = [(a.split(":")[0], dict(kv.split("=") for kv in a.split(":")[1].split(",") if kv)) for a in sys.argv[3:]]
CV, OFF, LOG = (os.path.join(eyeshot.PROFILE, f) for f in ("sh2vr_devcvars.txt", "sh2vr_notune.txt", "log.txt"))
W0, H0 = 1228, 670   # the boxes were read off a picture of this size (inner size 58); at another size they are scaled with it
BOX = {"pane1 L": (456, 210, 498, 280), "pane2 L": (530, 215, 570, 285), "pane1 R": (950, 210, 992, 280), "pane2 R": (1025, 215, 1063, 285), "wall": (270, 200, 340, 300), "window": (80, 220, 180, 270)}
if os.environ.get("BOXES"): BOX = {b.split(":")[0]: tuple(int(v) for v in b.split(":")[1].split(",")) for b in os.environ["BOXES"].split(";")}   # BOXES="name:x0,y0,x1,y1;..." : other spots
def now_is(name):
    try: return json.load(urllib.request.urlopen("http://127.0.0.1:8899/api/console/cvar?name=" + name, timeout=5)).get("float")
    except Exception: return None
keep = open(CV, "rb").read(); touched = sorted({k for _, d in sets for k in d if k[0] != "@"}); files = sorted({k for _, d in sets for k in d if k[0] == "@"})   # @lightshare=0 : the switch file sh2vr_lightshare.txt with a 0 in it, taken away again
sw = lambda k: os.path.join(eyeshot.PROFILE, "sh2vr_" + k[1:] + ".txt"); assert not any(os.path.exists(sw(k)) for k in files), "a switch file is there already"
base = {k: now_is(k) for k in touched}
print("before:", base); assert all(v is not None for v in base.values()) and not os.path.exists(OFF)
def put(d):
    for k in files:
        if k in d: open(sw(k), "w").write(d[k] + "\n")
        elif os.path.exists(sw(k)): os.remove(sw(k))
    open(CV, "wb").write(keep.rstrip() + b"\n" + "".join(f"{k} {d.get(k, base[k]):g}\n" if not isinstance(d.get(k, base[k]), str) else f"{k} {d[k]}\n" for k in touched).encode())
def place(): return re.findall(r"camera at ([-\d]+ [-\d]+ [-\d]+), yaw ([-\d]+) pitch ([-\d]+)", open(LOG, "rb").read()[-60000:].decode("utf-8", "replace"))[-1]
try:
    open(OFF, "w").write("glasstest\n"); time.sleep(0.5); at = place()
    for name, d in sets:
        put(d); time.sleep(3.0); got = {k.split(".")[-1]: now_is(k) if k[0] != "@" else d[k] for k in d}; fr = []
        while len(fr) < n:
            if eyeshot.take(1.0): im = Image.open(eyeshot.BMP).convert("RGB"); im.load(); fr.append(np.asarray(im).astype(float).mean(2)); last = im
        last.save(os.path.join(out, name + ".png")); a = np.stack(fr); np.save(os.path.join(out, name + ".npy"), a.astype("float16")); s = []
        for b, (x0, y0, x1, y1) in BOX.items():
            fx, fy = a.shape[2] / W0, a.shape[1] / H0; v = a[:, int(y0 * fy):int(y1 * fy), int(x0 * fx):int(x1 * fx)].mean((1, 2)); s.append(f"{b} {v.mean():.0f} jump {100 * np.abs(np.diff(v)).mean() / v.mean():.1f}% range {100 * np.ptp(v) / v.mean():.0f}%")
        print(time.strftime("%H:%M:%S"), f"{name:10s}", "; ".join(s), got, "" if place() == at else "THE VIEW MOVED", flush=True)
finally:
    put({}); time.sleep(2.5); print("after:", {k: now_is(k) for k in touched})
    open(CV, "wb").write(keep); os.remove(OFF)
