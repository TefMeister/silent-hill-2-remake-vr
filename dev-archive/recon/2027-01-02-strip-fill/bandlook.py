"""bandlook.py <out dir> <label> <switch words or -> [X Y W H] : the column profile of a part of the finished picture with the strip fill's
switch file holding <words> ("-" = no file), standing still, 24 frames averaged. [ID SH2-082] 2027-01-02
Prints the part's size and the mean brightness of 16 equal slices from left to right, and saves the mean picture as PNG and the column
means as .npy, so two labels can be compared (bandcmp below: `bandlook.py <out dir> cmp <a> <b>`). Never in a person's own game."""
import os, sys, time
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "2027-01-02-edge-line"))
import edgeburst as B
from PIL import Image
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
if sys.argv[2] == "cmp":
    a, b = (np.load(os.path.join(out, n + ".npy")) for n in sys.argv[3:5]); d = b - a; n = len(d) // 16
    print("column means, %s minus %s, 16 slices left to right:" % (sys.argv[4], sys.argv[3]), " ".join("%+.1f" % d[i * n:(i + 1) * n].mean() for i in range(16)))
    print("roughness inside each slice (mean |column - next column|) %s:" % sys.argv[3], " ".join("%.2f" % np.abs(np.diff(a[i * n:(i + 1) * n])).mean() for i in range(16)))
    print("roughness inside each slice (mean |column - next column|) %s:" % sys.argv[4], " ".join("%.2f" % np.abs(np.diff(b[i * n:(i + 1) * n])).mean() for i in range(16)))
    sys.exit()
label, words = sys.argv[2], sys.argv[3]
if len(sys.argv) > 7: B.X, B.Y, B.W, B.H = (int(v) for v in sys.argv[4:8])
F = os.path.join(B.P, "sh2vr_stripfill.txt")
if words == "-":
    if os.path.exists(F): os.remove(F)
else: open(F, "w").write(words + "\n")
time.sleep(4.0)
f = B.burst(24); m = f.mean(0); c = m.mean(0); n = len(c) // 16
np.save(os.path.join(out, label + ".npy"), c); Image.fromarray(np.clip(m, 0, 255).astype(np.uint8)).save(os.path.join(out, label + ".png"))
print("%s [%s]: part %d x %d; slices:" % (label, words, m.shape[1], m.shape[0]), " ".join("%.1f" % c[i * n:(i + 1) * n].mean() for i in range(16)))
