"""sweep2.py <out.tsv> <test> [<test> ...]: A/B/A on the running game. A test is name=value[,name=value...].
   For each: frame time and a picture as it is (A), with the values (B), put back (A2).
   cost = B - mean(A, A2); picture = |B - A| against the noise |A2 - A|. One line a test, also appended to the tsv."""
import os, re, sys, time
import numpy as np
from PIL import Image
import sky
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
def ms(settle=5.0, take=11.0):
    time.sleep(settle); pos = os.path.getsize(LOG); time.sleep(take)
    with open(LOG, "r", errors="replace") as f:
        f.seek(pos); t = f.read()
    v = [float(x) for x in re.findall(r"alive: frame \d+, ([\d.]+) ms avg, headset on, pawn yes", t)]
    return sum(v) / len(v) if v else float("nan")
def pic(tag):
    sky.look(tag, 0.3)
    return np.asarray(Image.open(os.path.join(sky.S, "sky_" + tag + ".png")).convert("RGB"), dtype=np.float32)
out = open(sys.argv[1], "a", encoding="utf-8")
def say(s):
    print(s, flush=True); out.write(s + "\n"); out.flush()
a_ms = ms(); A = pic("swA")
for n, t in enumerate(sys.argv[2:]):
    sets = [x.split("=") for x in t.split(",")]
    old = {}
    try:
        for name, v in sets: old[name] = sky.cvar(name)
    except Exception:
        say("%s\tNOT FOUND" % t); continue
    if any(v is None for v in old.values()): say("%s\tNOT FOUND" % t); continue
    if all(abs(old[name] - float(v)) < 1e-6 for name, v in sets): say("%s\talready" % t); continue
    for name, v in sets: sky.cmd("%s %s" % (name, v))
    b_ms = ms(); B = pic("sw%02d" % n)
    for name, v in sets: sky.cmd("%s %g" % (name, old[name]))
    a2_ms = ms(); A2 = pic("swA")
    noise = max(float(np.abs(A2 - A).mean()), 0.05)
    say("%s\twas %s\tA %.2f\tB %.2f\tA2 %.2f\tcost %+.2f ms\tpicture %.1f x noise (noise %.2f)" % (
        t, ",".join("%g" % old[name] for name, _ in sets), a_ms, b_ms, a2_ms, b_ms - (a_ms + a2_ms) / 2, float(np.abs(B - A).mean()) / noise, noise))
    a_ms, A = a2_ms, A2
