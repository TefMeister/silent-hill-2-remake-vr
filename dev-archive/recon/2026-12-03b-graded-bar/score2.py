"""score2.py <name> [sheet]: for every real / made-up / real run of three frames, how much of the made-up picture is unlike BOTH
   real ones beyond their own difference ("odd" pixels). Reported for the band the mover is in and for the rest of the strip.
   2026-12-03b: also "carried": of the pixels the mover really changed between the two real pictures, how far the made-up
   picture has gone from the first to the second (0 = it shows the old picture again, the mover stands still for a tick;
   about 0.5 = it shows the moment in between, as it should). A measure blind to "one tick old" would call a frozen
   mover perfect; this is the other half.
   As a module: score(name) -> dict or None."""
import sys, numpy as np
FLOOR = 1.0
MOVED = 8.0     # a pixel "really changed" when the two real pictures differ by more than this (levels)


def luma(a): return a.astype(np.float32) @ np.array([0.3, 0.6, 0.1], np.float32)


def runs(F, made):
    for i in range(1, len(F) - 1):
        if made[i] and not made[i - 1] and not made[i + 1]: yield i


def score(name, folder="clips"):
    d = np.load("%s/%s.npz" % (folder, name)); F = d["frames"]; made = d["made"]
    res = []
    for i in runs(F, made):
        a, m, b = luma(F[i - 1]), luma(F[i]), luma(F[i + 1])
        odd = np.maximum(0, np.minimum(abs(m - a), abs(m - b)) - abs(a - b) - FLOOR)
        odd[:24, :48] = 0
        mov = abs(a - b); mov[:24, :48] = 0
        col = mov[30:, :].sum(0); cx = int(np.convolve(col, np.ones(100), "same").argmax())      # where the mover is
        x0, x1 = max(0, cx - 110), min(F.shape[2], cx + 110)
        box = (slice(30, 250), slice(x0, x1))
        ch = mov[box] > MOVED
        carried = float(np.clip(abs(m - a)[box][ch] / mov[box][ch], 0, 1).mean()) if ch.sum() > 50 else np.nan
        rest = np.r_[0:max(1, x0 - 60), min(F.shape[2] - 1, x1 + 60):F.shape[2]]
        res.append((i, cx, float(odd[box].mean()), float((odd[box] > 6).mean() * 1000), float(odd[30:250, rest].mean()), float(mov[box].mean()), carried, float(ch.mean() * 1000)))
    if not res: return None
    r = np.array(res)
    return {"runs": len(r), "frames": len(F), "made": int(made.sum()), "odd": float(r[:, 2].mean()), "odd_median": float(np.median(r[:, 2])), "odd_px": float(r[:, 3].mean()),
            "rest": float(r[:, 4].mean()), "motion": float(r[:, 5].mean()), "carried": float(np.nanmean(r[:, 6])) if np.isfinite(r[:, 6]).any() else float("nan"),
            "changed_px": float(r[:, 7].mean()), "rows": r, "F": F}


def sheet(name, s, out=None):
    from PIL import Image
    r, F = s["rows"], s["F"]
    worst = r[r[:, 2].argsort()[::-1][:4]]
    rows = []
    for w in worst:
        i, cx = int(w[0]), int(w[1]); x0 = max(0, min(F.shape[2] - 240, cx - 120))
        a, m, b = F[i - 1][30:270, x0:x0 + 240], F[i][30:270, x0:x0 + 240], F[i + 1][30:270, x0:x0 + 240]
        la, lm, lb = luma(a), luma(m), luma(b)
        odd = np.clip(np.maximum(0, np.minimum(abs(lm - la), abs(lm - lb)) - abs(la - lb) - FLOOR) * 12, 0, 255).astype(np.uint8)
        rows.append(np.concatenate([a, m, b, np.stack([odd] * 3, -1)], 1))
    im = Image.fromarray(np.concatenate(rows, 0)); im = im.resize((im.width * 2, im.height * 2), Image.NEAREST)
    out = out or "sheet_%s.jpg" % name
    im.save(out, quality=88); return out


if __name__ == "__main__":
    name = sys.argv[1]; s = score(name)
    if s is None: sys.exit("%s: no real/made-up/real run found" % name)
    print("%s: %d runs | enemy box: odd %.3f (median %.3f), odd pixels %.1f per 1000, carried %.2f | quiet strip: odd %.3f | real motion %.2f" %
          (name, s["runs"], s["odd"], s["odd_median"], s["odd_px"], s["carried"], s["rest"], s["motion"]))
    if len(sys.argv) > 2: print(sheet(name, s))
