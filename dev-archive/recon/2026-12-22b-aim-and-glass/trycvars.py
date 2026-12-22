"""trycvars.py: one setting at a time at the flower shop glass, the beam number (glass.py) with it changed, then put back.
Lines of TESTS: name, test value, the value to put back. Two pictures each, 4 s after the change."""
import os, sys, time, warnings
warnings.simplefilter("ignore")
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import glass, eyeshot
from PIL import Image
BOX = (125, 30, 530, 330)
TESTS = [l.split() for l in open(sys.argv[1]).read().splitlines() if l.strip() and not l.startswith("#")]

def beam(tag):
    v = []
    for i in range(2):
        if not eyeshot.take(1.0): return None
        p = os.path.join(HERE, "t-%s-%d-eyes.png" % (tag, i)); Image.open(eyeshot.BMP).save(p)
        b, dx, ma, mb = glass.measure(p, "t-%s-%d" % (tag, i), BOX, write=(i == 0))
        v.append((b, ma, mb)); time.sleep(1.0)
    return v

b = beam("base")
print("as it is: beam %.2f / %.2f, glass left %.1f right %.1f" % (b[0][0], b[1][0], b[0][1], b[0][2]), flush=True)
for name, val, back in TESTS:
    eyeshot.cvar(name, val); time.sleep(4.0)
    tag = (name.replace("r.", "").replace(".", "_") + "_" + val)[-48:]
    r = beam(tag)
    eyeshot.cvar(name, back); time.sleep(2.5)
    print("%-62s %-5s beam %.2f / %.2f, glass left %.1f right %.1f" % (name, val, r[0][0], r[1][0], r[0][1], r[0][2]), flush=True)
b = beam("base-end")
print("as it is again: beam %.2f / %.2f" % (b[0][0], b[1][0]), flush=True)
