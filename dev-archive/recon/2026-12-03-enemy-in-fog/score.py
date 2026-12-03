"""score.py <name> [sheet]: for every real / made-up / real run of three frames, how much of the made-up picture is unlike BOTH
   real ones beyond their own difference ("odd" pixels). Reported for the band the enemy moves in and for a quiet box; a sheet of the worst."""
import sys, numpy as np
from PIL import Image
FLOOR = 1.0
name = sys.argv[1]; d = np.load("clips/%s.npz" % name); F = d["frames"]; made = d["made"]
def luma(a): return a.astype(np.float32) @ np.array([0.3, 0.6, 0.1], np.float32)
res = []
for i in range(1, len(F) - 1):
    if made[i] and not made[i - 1] and not made[i + 1]:
        a, m, b = luma(F[i - 1]), luma(F[i]), luma(F[i + 1])
        odd = np.maximum(0, np.minimum(abs(m - a), abs(m - b)) - abs(a - b) - FLOOR)
        odd[:24, :48] = 0
        mov = abs(a - b); mov[:24, :48] = 0
        col = mov[30:, :].sum(0); cx = int(np.convolve(col, np.ones(100), "same").argmax())      # where the enemy is
        x0, x1 = max(0, cx - 110), min(F.shape[2], cx + 110)
        res.append((i, cx, float(odd[30:250, x0:x1].mean()), float((odd[30:250, x0:x1] > 6).mean() * 1000), float(odd[30:250, np.r_[0:max(1,x0-60), min(899,x1+60):900]].mean()), float(mov[30:250, x0:x1].mean())))
if not res: sys.exit("%s: no real/made-up/real run found (%d frames, %d made-up)" % (name, len(F), int(made.sum())))
r = np.array(res)
print("%s: %d runs | enemy box: odd %.3f (median %.3f), odd pixels %.1f per 1000 | quiet strip: odd %.3f | real motion %.2f" %
      (name, len(r), r[:, 2].mean(), np.median(r[:, 2]), r[:, 3].mean(), r[:, 4].mean(), r[:, 5].mean()))
if len(sys.argv) > 2:
    worst = r[r[:, 2].argsort()[::-1][:4]]
    rows = []
    for w in worst:
        i, cx = int(w[0]), int(w[1]); x0 = max(0, min(F.shape[2] - 240, cx - 120))
        a, m, b = F[i - 1][30:270, x0:x0 + 240], F[i][30:270, x0:x0 + 240], F[i + 1][30:270, x0:x0 + 240]
        la, lm, lb = luma(a), luma(m), luma(b)
        odd = np.clip(np.maximum(0, np.minimum(abs(lm - la), abs(lm - lb)) - abs(la - lb) - FLOOR) * 12, 0, 255).astype(np.uint8)
        rows.append(np.concatenate([a, m, b, np.stack([odd] * 3, -1)], 1))
    im = Image.fromarray(np.concatenate(rows, 0)); im = im.resize((im.width * 2, im.height * 2), Image.NEAREST)
    im.save("sheet_%s.jpg" % name, quality=88); print("sheet_%s.jpg" % name, im.size)
