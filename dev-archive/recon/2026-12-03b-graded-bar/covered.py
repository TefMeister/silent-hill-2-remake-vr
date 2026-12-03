"""covered.py <clip-name prefix> [...]: per prefix, the made-up pictures in which most of the hand is gone (its skin-coloured
   area under 60% of the mean of the two real pictures around it; only runs where both real pictures hold a hand)."""
import sys, glob, os, numpy as np
def skin(a):
    r, g, b = [a[..., i].astype(np.float32) for i in range(3)]; return (r > 60) & (r > b * 1.25) & (r > g * 1.05)
for tag in sys.argv[1:]:
    v = []
    for f in sorted(glob.glob("clips/%s*.npz" % tag)):
        d = np.load(f); F = d["frames"]; made = d["made"]
        for i in range(1, len(F) - 1):
            if not (made[i] and not made[i - 1] and not made[i + 1]): continue
            s = [skin(x) for x in (F[i - 1], F[i], F[i + 1])]
            for q in s: q[:24, :48] = False
            n = [int(q.sum()) for q in s]
            if min(n[0], n[2]) < 1500: continue
            v.append(n[1] / (0.5 * (n[0] + n[2])))
    v = np.array(v)
    print("%-10s runs %4d | hand under 60%%: %2d (%.1f%%) | under 85%%: %3d (%.0f%%)" % (tag, len(v), (v < 0.6).sum(), 100 * (v < 0.6).mean(), (v < 0.85).sum(), 100 * (v < 0.85).mean()))
