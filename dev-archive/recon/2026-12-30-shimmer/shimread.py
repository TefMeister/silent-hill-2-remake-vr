"""shimread.py <set folder> [more folders]: HOW does the light change in the pictures of shimnow.py / shimwatch.py? [ID SH2-082]
Every frame is laid on the middle one by optical flow (a person's head moves), then per patch of 24 points: the patch's mean light over the 36 frames, split in
QUICK (this frame against the mean of its two neighbours: a flicker) and SLOW (the drift left when that is taken out). Percent of the light there. A
patch counts only if it is brighter than 12 and has no strong edge by the flow's own doubt (forward and back disagree by more than 0.5 point).
Writes <folder>/<k>-time.png: for the 6 quickest patches a strip, one column a frame, 8 wide, gain 2."""
import os, sys
import numpy as np, cv2
from PIL import Image
B = 24


def lay(p):
    """the frames laid on the middle one; True where the flow can be trusted in every frame"""
    n, h, w = p.shape; mid = p[n // 2]; dis = cv2.DISOpticalFlow_create(cv2.DISOPTICAL_FLOW_PRESET_FAST); gx, gy = np.meshgrid(np.arange(w, dtype=np.float32), np.arange(h, dtype=np.float32))
    out, ok, moved = np.empty(p.shape, np.float32), np.ones((h, w), bool), []
    for k in range(n):
        f = dis.calc(mid, p[k], None); b = dis.calc(p[k], mid, None); mx, my = gx + f[..., 0], gy + f[..., 1]
        back = cv2.remap(b, mx, my, cv2.INTER_LINEAR, borderValue=99); ok &= np.hypot(f[..., 0] + back[..., 0], f[..., 1] + back[..., 1]) < 0.5
        out[k] = cv2.remap(p[k].astype(np.float32), mx, my, cv2.INTER_LINEAR); moved.append(float(np.median(np.hypot(f[..., 0], f[..., 1]))))
    return out, ok, moved


def patches(a): h, w = a.shape[-2] // B * B, a.shape[-1] // B * B; return a[..., :h, :w].reshape(a.shape[:-2] + (h // B, B, w // B, B)).mean((-3, -1))


def split(m):
    """quick and slow part of each patch's light over time, percent of its mean"""
    q = m[1:-1] - 0.5 * (m[:-2] + m[2:]); s = (m[:-2] + m[1:-1] + m[2:]) / 3; mean = np.maximum(m.mean(0), 1); return 100 * q.std(0) / 1.2247 / mean, 100 * s.std(0) / mean


if __name__ == "__main__":
    for folder in sys.argv[1:]:
        for k in range(3):
            p = np.load(os.path.join(folder, "%d.npy" % k)); a, ok, moved = lay(p); m = patches(a); good = (patches(ok.astype(np.float32)) > 0.9) & (m.mean(0) > 12); good[:4] = good[-4:] = False; good[:, :4] = good[:, -4:] = False
            q, s = split(m); q, s = np.where(good, q, 0), np.where(good, s, 0); order = np.argsort(q.ravel())[::-1][:6]; ys, xs = np.unravel_index(order, q.shape)
            print("%s %d  moved up to %.1f points, %2.0f %% usable | QUICK mean %.2f %%, worst 1%% %.2f %% | SLOW mean %.2f %%, worst 1%% %.2f %% | %s" % (os.path.basename(folder), k + 1, max(moved), 100 * good.mean(), q[good].mean(), np.percentile(q[good], 99), s[good].mean(), np.percentile(s[good], 99),
                  " ".join("(%d %d) light %.0f quick %.1f slow %.1f" % (x * B + 12, y * B + 12, m[:, y, x].mean(), q[y, x], s[y, x]) for x, y in zip(xs, ys))), flush=True)
            strip = [np.repeat(np.repeat(np.clip(2 * m[:, y, x], 0, 255)[None], 40, 0), 16, 1) for x, y in zip(xs, ys)]
            Image.fromarray(np.vstack([np.vstack([t, np.zeros((6, t.shape[1]))]) for t in strip]).astype(np.uint8)).save(os.path.join(folder, "%d-time.png" % (k + 1)))
