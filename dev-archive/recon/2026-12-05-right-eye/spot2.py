"""spot2.py <test> [<test> ...]: the two eyes compared 18 m down the road from the town start's map board (a tree,
   a fence, bushes, fog between them: the right eye is plainly brighter there). A test is `base` or
   name=value[,name=value...]; settings are put back after the look. James is moved there at the start (once) and
   left there: `python spot2.py home` puts him back at the board.
   Prints the brightness (0..255) of the same three things in each eye: the fence, the right hand, the tree trunk.
   The regions were found by eye in walk-3-c.png (fractions of one eye's picture; near things, so only roughly the
   same patch: read R/L against the `r.VolumetricFog=0` and `r.Lumen.DiffuseIndirect.Allow=0` rows, not against 1)."""
import os, sys, time
import eyes
from eyes import sky, vb_sim
sys.path.insert(0, os.path.join(eyes.HERE, "..", "2026-12-03b-graded-bar"))
import ue
HOME = (3223.7, 47306.3, 109.7)
SPOT = (HOME[0] + 1800.0, HOME[1], HOME[2] + 20.0)
REG = {
    "fence": {"L": (0.80, 0.95, 0.42, 0.60), "R": (0.55, 0.72, 0.42, 0.60)},
    "hand":  {"L": (0.83, 0.91, 0.67, 0.75), "R": (0.52, 0.60, 0.67, 0.75)},
    "trunk": {"L": (0.345, 0.395, 0.25, 0.50), "R": (0.095, 0.145, 0.25, 0.50)},
}
SETTLE = float(os.environ.get("EYES_SETTLE", "4"))


def at_spot():
    x, y, z = ue.loc(ue.pawn())
    return abs(x - SPOT[0]) < 60 and abs(y - SPOT[1]) < 60


def look(tag):
    out = []
    import numpy as np
    from PIL import Image
    p = os.path.join(eyes.TMP, "spot2-" + tag.replace("=", "_").replace(",", "+").replace(".", "_") + ".png")
    vb_sim.screenshot(p)
    a = np.asarray(Image.open(p).convert("L"), dtype=np.float32)
    h, w = a.shape; half = w // 2
    eye = {"L": a[:, :half], "R": a[:, half:]}
    for name in ("fence", "hand", "trunk"):
        v = {}
        for e in "LR":
            x0, x1, y0, y1 = REG[name][e]
            v[e] = float(eye[e][int(y0 * h):int(y1 * h), int(x0 * half):int(x1 * half)].mean())
        out.append((name, v["L"], v["R"]))
    return out


if __name__ == "__main__":
    P = ue.pawn()
    if sys.argv[1:] == ["home"]:
        ue.setloc(P, *HOME); print("back at the board", ue.loc(P)); sys.exit(0)
    if not at_spot():
        ue.setloc(P, *SPOT); time.sleep(6.0)
    vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
    for t in sys.argv[1:]:
        sets = [] if t == "base" else [x.split("=") for x in t.split(",")]
        old = {name: sky.cvar(name) for name, _ in sets}
        for name, v in sets: sky.cmd("%s %s" % (name, v))
        time.sleep(SETTLE)
        r = look(t)
        for name, v in sets: sky.cmd("%s %g" % (name, old[name]))
        print("%-52s " % t + "   ".join("%s L %5.1f R %5.1f (%.2f)" % (n, l, rr, rr / max(l, 0.1)) for n, l, rr in r), flush=True)
    time.sleep(1.0)
