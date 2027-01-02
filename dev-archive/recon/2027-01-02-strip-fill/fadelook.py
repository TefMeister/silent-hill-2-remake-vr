"""fadelook.py <switch words> : does the strip fill's test band FADE over frames (it is in the fog's memory) or go in one? [ID SH2-082] 2027-01-02
48 frames in a row of the right part of the left eye's mist; per frame the mean of the band's part (the right sixth of the eye)
minus the mean of a part the band does not reach, printed as one row. Standing still. Never in a person's own game."""
import os, sys, time
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "2027-01-02-edge-line"))
import edgeburst as B
B.X, B.Y, B.W, B.H = 920, 600, 1200, 200
F = os.path.join(B.P, "sh2vr_stripfill.txt"); w = sys.argv[1]
if w == "-":
    if os.path.exists(F): os.remove(F)
else: open(F, "w").write(w + "\n")
time.sleep(4.0)
for k in range(3):
    f = B.burst(48); d = f[:, :, 1050:1190].mean((1, 2)) - f[:, :, 700:1000].mean((1, 2))
    print("band minus its neighbour, %d frames:" % len(d), " ".join("%.1f" % v for v in d), flush=True); time.sleep(0.5)
