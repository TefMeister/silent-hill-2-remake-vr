import os, re, sys, time
import numpy as np
from PIL import Image
import sky
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
def ms(take=11.0):
    pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg, headset on, pawn yes", t)]
    return sum(v) / len(v) if v else float("nan")
def pic(tag):
    sky.look(tag, 0.5)
    return np.asarray(Image.open(os.path.join(sky.S, "sky_" + tag + ".png")).convert("RGB"), dtype=np.float32)
def measure(tag):
    time.sleep(7); m = ms(); return m, pic(tag)
sky.cmd("r.ScreenPercentage %s" % sys.argv[1])
m0, A = measure("base"); m0b, A2 = measure("base2")
noise = float(np.abs(A - A2).mean())
print("BASE %.1f / %.1f ms, picture noise %.2f, mean brightness %.1f" % (m0, m0b, noise, A.mean()), flush=True)
for t in sys.argv[2:]:
    sets = [x.split("=") for x in t.split(",")]
    old = {}
    try:
        for n, v in sets: old[n] = sky.cvar(n)
    except Exception: print(t, "NOT FOUND"); continue
    if any(v is None for v in old.values()): print(t, "NOT FOUND"); continue
    for n, v in sets: sky.cmd("%s %s" % (n, v))
    m, B = measure("t_" + re.sub(r"[^A-Za-z0-9]+", "_", t)[-60:])
    for n, v in sets: sky.cmd("%s %g" % (n, old[n]))
    print("%-70s %5.1f ms (%+.1f)  picture differs %.1f x noise, brightness %.1f" % (t + " (was %s)" % ",".join("%g" % old[n] for n, _ in sets), m, m - (m0 + m0b) / 2, np.abs(A - B).mean() / noise, B.mean()), flush=True)
m1, A3 = measure("base3")
print("BASE again %.1f ms, picture differs %.1f x noise" % (m1, np.abs(A - A3).mean() / noise))
