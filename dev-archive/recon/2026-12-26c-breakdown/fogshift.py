"""fogshift.py <x:y:w:h> <name> [<name> ...]     [ID SH2-170]  2026-12-27
How much a foggy part of the picture SHIFTS from one picture to the next with the head still (Tefa, 2026-12-27, of the
coarser fog grid: "looks ok but it shift around weirdly"). For each name the pictures <name>-1.png ... (outshot.py --n K)
are read, the area is averaged in blocks of 16 x 16 dots (so single-dot noise and DLSS's shimmer drop out and only
patches the size of a fog cell remain), and the mean change of a block between two pictures is printed as a share of
the area's brightness. Swaying trees are in every row alike: compare rows, do not read one alone."""
import glob, os, sys
import numpy as np
from PIL import Image

OUT = "D:/SH2 builds/sh2-170-pictures"
BLOCK = 16
x, y, w, h = (int(v) for v in sys.argv[1].split(":"))
for name in sys.argv[2:]:
    files = sorted(glob.glob(os.path.join(OUT, name + "-*.png")), key=lambda p: int(p.rsplit("-", 1)[1][:-4]))
    fr = []
    for p in files:
        g = np.asarray(Image.open(p).convert("F").crop((x, y, x + w, y + h)))
        g = g[: h // BLOCK * BLOCK, : w // BLOCK * BLOCK].reshape(h // BLOCK, BLOCK, w // BLOCK, BLOCK).mean((1, 3))
        fr.append(g)
    fr = np.array(fr)
    step = np.abs(np.diff(fr, axis=0)).mean() / fr.mean() * 100
    worst = np.abs(np.diff(fr, axis=0)).max() / fr.mean() * 100
    print("%-22s %d pictures, mean %5.1f, a block changes %.2f %% between pictures (the worst block %.1f %%)" % (name, len(fr), fr.mean(), step, worst))
