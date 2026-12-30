"""eyediff.py <folder of eyeshot pictures (both eyes side by side)> [picture out.jpg]: how differently are the two eyes lit? [ID SH2-082, SH2-091]
The same spot of the world is found in both eyes (optical flow on the fine detail, brightness taken out first), only spots that match both ways are kept; then the SOFT light (blurred over 24 points,
the fine detail and each picture's own noise gone) is compared: right eye against left, in percent. Printed: how much of the matched picture differs by more than 5 / 10 / 20 %, the worst 1 %, and how
much each eye's own soft light wanders from picture to picture. The picture: left | right laid over left | red = right eye brighter, blue = right eye darker (full colour at 25 %)."""
import glob, sys
import numpy as np, cv2
SOFT = 24


def detail(g):
    g = g.astype(np.float32); m = cv2.GaussianBlur(g, (0, 0), 6); s = np.sqrt(cv2.GaussianBlur((g - m) ** 2, (0, 0), 6)) + 1.5; return np.clip(128 + 40 * (g - m) / s, 0, 255).astype(np.uint8)


def flow(a, b):
    f = cv2.DISOpticalFlow_create(cv2.DISOPTICAL_FLOW_PRESET_MEDIUM); f.setFinestScale(0); f.setPatchSize(12); return f.calc(detail(a), detail(b), None)


def over(img, f): h, w = f.shape[:2]; x, y = np.meshgrid(np.arange(w, dtype=np.float32), np.arange(h, dtype=np.float32)); return cv2.remap(img, x + f[..., 0], y + f[..., 1], cv2.INTER_LINEAR, borderValue=0)


def shift(l, r):
    """the headset's two pictures sit some 150 points apart: the rough step, by laying the middle of the left eye over the right one"""
    a, b = detail(l), detail(r); h, w = a.shape; x0, x1, y0, y1 = int(w * .35), int(w * .75), int(h * .2), int(h * .8); m = cv2.matchTemplate(b, a[y0:y1, x0:x1], cv2.TM_CCOEFF_NORMED); _, best, _, at = cv2.minMaxLoc(m); return at[0] - x0, at[1] - y0, best


def match(l, r):
    """where each spot of the left eye sits in the right one, and which spots are sure: (rough step, fine step, sure). Made once, it serves every pair of pictures of the same view"""
    dx, dy, _ = shift(l, r); h, w = l.shape; M = np.float32([[1, 0, -dx], [0, 1, -dy]]); near = cv2.warpAffine(r, M, (w, h)); real = cv2.warpAffine(np.ones_like(r, np.float32), M, (w, h))
    f, back = flow(l, near), flow(near, l); again = over(back, f) + f; seen = over(real, f) > 0.99
    return M, f, (np.hypot(again[..., 0], again[..., 1]) < 1.5) & seen & (np.abs(f[..., 1] - (np.median(f[..., 1][seen]) if seen.any() else 0)) < 6)


def compare(l, r, how=None):
    """l, r: grey float pictures. Returns the soft difference in percent of the left eye (nan where the spot is not in both eyes, too dark or blown out) and the right eye laid over the left"""
    M, f, sure = how or match(l, r); lay = over(cv2.warpAffine(r, M, (l.shape[1], l.shape[0])).astype(np.float32), f); good = sure & (l > 6) & (l < 235) & (lay > 6) & (lay < 235)
    w = good.astype(np.float32); n = cv2.GaussianBlur(w, (0, 0), SOFT / 2); soft = lambda p: cv2.GaussianBlur(p.astype(np.float32) * w, (0, 0), SOFT / 2) / np.maximum(n, 1e-3)
    d = 100 * (soft(lay) - soft(l)) / np.maximum(soft(l), 1); return np.where(good & (n > 0.5), d, np.nan), lay


def line(d): v = np.abs(d[np.isfinite(d)]); return "matched %2.0f %% | over 5 %%: %4.1f, over 10 %%: %4.1f, over 20 %%: %4.1f %% of it | worst %2.0f %% | right eye on the whole %+.1f %%" % (100 * np.isfinite(d).mean(), 100 * (v > 5).mean(), 100 * (v > 10).mean(), 100 * (v > 20).mean(), np.percentile(v, 99) if len(v) else 0, np.nanmedian(d))


if __name__ == "__main__":
    a = np.array([cv2.imread(x, 0) for x in sorted(glob.glob(sys.argv[1] + "/*.bmp"))]).astype(np.float32); w = a.shape[2] // 2; L, R = a[:, :, :w], a[:, :, w:]
    d, lay = compare(L.mean(0), R.mean(0)); print("rough step (x, y, fit):", shift(L.mean(0), R.mean(0))); print(line(d))
    for n, e in (("left", L), ("right", R)): s = np.array([cv2.GaussianBlur(p, (0, 0), SOFT / 2) for p in e]); t = 100 * (s.max(0) - s.min(0)) / np.maximum(s.mean(0), 6); print("%-5s own light, highest to lowest over %d pictures: over 2 %%: %.1f, over 5 %%: %.1f %% of the picture, worst %.0f %%" % (n, len(a), 100 * (t > 2).mean(), 100 * (t > 5).mean(), np.percentile(t, 99)))
    if len(sys.argv) > 2:
        l = L.mean(0); v = np.nan_to_num(d); k = np.clip(np.abs(v) / 25, 0, 1)[..., None]; g = lambda p: np.dstack([np.clip(p, 0, 255)] * 3); c = g(l * 0.6) * (1 - k) + k * np.where(v[..., None] > 0, (0, 40, 255), (255, 80, 0)); c[~np.isfinite(d)] *= 0.4
        cv2.imwrite(sys.argv[2], np.hstack([g(l * 1.3), g(lay * 1.3), c]).astype(np.uint8))
