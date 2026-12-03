"""handbright.py <clip> [...]: THE DARK HAND. For every real / made-up / real run of a hand-swing clip: the mean brightness
   of the HAND in each of the three pictures. The hand = the skin-coloured pixels (red well above blue, bright enough)
   in the band the mover is in; counted only when each picture holds enough of them. A made-up picture whose hand is
   darker than BOTH real ones around it by more than DARK (share) is a "dark picture".
   Prints per clip: runs, the made-up hand's brightness against its neighbours' mean (median and the lowest), how many
   dark pictures, and where in the swing they sit (the hand's speed, as real motion, at that run against the clip's median).
   Also the size of the made-up hand against the real ones (a hand that loses pixels to dots or holes shrinks)."""
import sys, numpy as np
DARK = 0.06


def skin(a):
    r, g, b = a[..., 0].astype(np.float32), a[..., 1].astype(np.float32), a[..., 2].astype(np.float32)
    return (r > 60) & (r > b * 1.25) & (r > g * 1.05)


def luma(a): return a.astype(np.float32) @ np.array([0.3, 0.6, 0.1], np.float32)


tot = []
for name in sys.argv[1:]:
    d = np.load("clips/%s.npz" % name); F = d["frames"]; made = d["made"]
    rows = []
    for i in range(1, len(F) - 1):
        if not (made[i] and not made[i - 1] and not made[i + 1]): continue
        m3 = []
        for f in (F[i - 1], F[i], F[i + 1]):
            s = skin(f); s[:24, :48] = False
            m3.append((float(luma(f)[s].mean()) if s.sum() > 400 else np.nan, int(s.sum())))
        if any(np.isnan(v[0]) for v in m3): continue
        nb = 0.5 * (m3[0][0] + m3[2][0]); lo = min(m3[0][0], m3[2][0])
        mot = float(abs(luma(F[i - 1]) - luma(F[i + 1])).mean())
        rows.append((i, m3[1][0] / nb, m3[1][0] / lo, m3[1][1] / (0.5 * (m3[0][1] + m3[2][1])), mot))
    if not rows: print("%s: no usable run" % name); continue
    r = np.array(rows); dark = r[r[:, 2] < 1 - DARK]
    print("%-18s %2d runs | made-up hand / real: median %.3f, lowest %.3f | dark pictures (under both by %d%%): %d%s | hand size made-up / real: median %.2f, lowest %.2f" %
          (name, len(r), np.median(r[:, 1]), r[:, 1].min(), DARK * 100, len(dark),
           (" at motion %s (clip median %.1f)" % (", ".join("%.1f" % v for v in dark[:, 4]), np.median(r[:, 4]))) if len(dark) else "", np.median(r[:, 3]), r[:, 3].min()))
    tot.append((name, len(r), len(dark), float(np.median(r[:, 1])), float(r[:, 1].min())))
