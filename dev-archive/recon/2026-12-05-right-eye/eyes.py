"""eyes.py <test> [<test> ...]: do the two eyes agree? On the pretend headset at the town start's map board.
   A test is `base` or name=value[,name=value...] (console settings, put back after the look).
   Prints, for each test, the mean brightness (0..255) of the SAME things in each eye: the map board (lit by the
   bounce light only: it stands in shade) and the fog beside it. Keeps the picture as <test>.png beside this file's
   output folder (TEMP/sh2_eyes), so a number can be checked by eye.
   The regions are fractions of one eye's picture, found by eye for the head at yaw 0 at the save's own spot."""
import os, sys, time
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03c-no-warp-72"))
sys.path.insert(0, os.path.join(os.path.expanduser("~"), "github-backups", "_lanes-next-wt", "plugins", "lanes", "tools", "vrbench"))
import sky
import vb_sim
TMP = os.path.join(os.environ.get("TEMP", HERE), "sh2_eyes")
os.makedirs(TMP, exist_ok=True)
SETTLE = float(os.environ.get("EYES_SETTLE", "4"))
# (x0, x1, y0, y1) as fractions of ONE eye's picture
MAP = {"L": (0.14, 0.76, 0.36, 0.70), "R": (0.05, 0.52, 0.36, 0.70)}
# the fog over the road, the head turned 50 degrees to the right: the same far direction in both eyes (one eye's
# picture is shifted 0.2425 of its width against the other's: the utility pole stands at 0.853 and 0.609)
FOG = {"L": (0.58, 0.82, 0.33, 0.47), "R": (0.3375, 0.5775, 0.33, 0.47)}
FOG_YAW = -50.0


def pair(tag, reg):
    p = os.path.join(TMP, tag.replace("=", "_").replace(",", "+").replace(".", "_") + ".png")
    vb_sim.screenshot(p)
    a = np.asarray(Image.open(p).convert("L"), dtype=np.float32)
    h, w = a.shape; half = w // 2
    eye = {"L": a[:, :half], "R": a[:, half:]}
    def m(e):
        x0, x1, y0, y1 = reg[e]
        return float(eye[e][int(y0 * h):int(y1 * h), int(x0 * half):int(x1 * half)].mean())
    return m("L"), m("R")


def look(tag):
    ml, mr = pair(tag + "-map", MAP)
    vb_sim.head(0.0, 1.7, 0.0, FOG_YAW, 0.0); time.sleep(2.5)
    fl, fr = pair(tag + "-fog", FOG)
    vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
    return ml, mr, fl, fr


if __name__ == "__main__":
    for t in sys.argv[1:]:
        sets = [] if t == "base" else [x.split("=") for x in t.split(",")]
        old = {name: sky.cvar(name) for name, _ in sets}
        vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
        for name, v in sets: sky.cmd("%s %s" % (name, v))
        time.sleep(SETTLE)
        ml, mr, fl, fr = look(t)
        for name, v in sets: sky.cmd("%s %g" % (name, old[name]))
        print("%-58s map L %5.1f R %5.1f (R/L %.2f)   fog L %5.1f R %5.1f (R/L %.2f)" % (t, ml, mr, mr / max(ml, 0.1), fl, fr, fr / max(fl, 0.1)), flush=True)
    time.sleep(1.0)
