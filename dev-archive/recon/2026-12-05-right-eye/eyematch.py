"""eyematch.py: one number for "do the two eyes agree", usable anywhere (no hand-picked regions).
   The eyes look in the same direction, so far things sit 0.2425 of the picture's width further left in the right
   eye's picture than in the left's (the pretend headset's field of view). The part both see is compared: the left
   eye's picture from 0.2425 to 1 against the right eye's from 0 to 0.7575, the lower two thirds (the sky is not lit by
   the bounce light), block by block (24 x 8 blocks, the median of the blocks' right/left ratios, so one near thing
   with parallax does not swing it). ~1.0 = agree; each picture's own dark corners pull it a little off 1, the same
   amount at every place, so compare a place with ITSELF before and after, or with the bounce light off.

   As a program:  eyematch.py                 prints the number once
                  eyematch.py walk N METRES   moves James N steps of METRES along +X; at each: the number 1 s and 5 s
                                              after the move, and again after a refresh of the right things (KICK)."""
import os, sys, time
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03c-no-warp-72"))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-03b-graded-bar"))
sys.path.insert(0, os.path.join(os.path.expanduser("~"), "github-backups", "_lanes-next-wt", "plugins", "lanes", "tools", "vrbench"))
import sky, ue, vb_sim
TMP = os.path.join(os.environ.get("TEMP", HERE), "sh2_eyes"); os.makedirs(TMP, exist_ok=True)
SHIFT = 0.2425
KICK = ("r.AOGlobalDistanceFieldForceFullUpdate", "r.Lumen.RadianceCache.ForceFullUpdate")


def match(tag="match"):
    p = os.path.join(TMP, tag + ".png")
    vb_sim.screenshot(p)
    a = np.asarray(Image.open(p).convert("L"), dtype=np.float32)
    h, w = a.shape; half = w // 2; s = int(round(SHIFT * half))
    L = a[h // 3:, s:half]; R = a[h // 3:, half:half + (half - s)]
    n = min(L.shape[1], R.shape[1]); L, R = L[:, :n], R[:, :n]
    ratios = []
    for by in np.array_split(np.arange(L.shape[0]), 8):
        for bx in np.array_split(np.arange(n), 24):
            l = L[np.ix_(by, bx)].mean(); r = R[np.ix_(by, bx)].mean()
            if l > 4: ratios.append(r / l)
    return float(np.median(ratios)), float(L.mean()), float(R.mean())


def kick(seconds=1.0):
    for c in KICK: sky.cmd(c + " 1")
    time.sleep(seconds)
    for c in KICK: sky.cmd(c + " 0")


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "walk":
        steps, metres = int(sys.argv[2]), float(sys.argv[3])
        P = ue.pawn(); x0, y0, z0 = ue.loc(P)
        vb_sim.head(0.0, 1.7, 0.0, 0.0, 0.0)
        try:
            for i in range(1, steps + 1):
                ue.setloc(P, x0 + metres * 100 * i, y0, z0 + 20)
                time.sleep(1.0); a = match("walk%d-a" % i)
                time.sleep(4.0); b = match("walk%d-b" % i)
                kick(); time.sleep(2.5); c = match("walk%d-c" % i)
                print("step %d (%3.0f m): 1 s %.2f   5 s %.2f   after a refresh %.2f     (left %5.1f -> %5.1f, right %5.1f -> %5.1f)"
                      % (i, metres * i, a[0], b[0], c[0], b[1], c[1], b[2], c[2]), flush=True)
        finally:
            ue.setloc(P, x0, y0, z0 + 20); time.sleep(1.0); print("back at %.0f %.0f %.0f" % ue.loc(P))
    else:
        m = match(); print("right/left %.2f   (left %.1f, right %.1f)" % m)
