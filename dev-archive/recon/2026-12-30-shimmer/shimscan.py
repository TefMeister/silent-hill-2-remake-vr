"""shimscan.py <out folder> <name> <yaw> [yaw ...]: WHERE does it shimmer? James and the view stand still, 36 finished pictures of the left eye in a
row (about 0.7 s) per direction; every one lined up with the middle one (the headset on the desk trembles), then the spread over time of each point. [ID SH2-082]
FINE = detail of a few pixels, in shades of 255 (gain 4). SOFT = the light of an area of about 25 pixels, in % of the light there, slow drift included.
Prints per direction the means, and the three spots that change most of each kind; saves the picture and the two maps side by side (<name>-<yaw>.jpg).
SWAY="3 6" turns the view meanwhile; MOVES are then followed by the turn's own rule only."""
import os, sys, time
os.environ.setdefault("FRAMES", "36")
import shimburst as s
import cv2, numpy as np
from concurrent.futures import ThreadPoolExecutor
from PIL import Image


def spread(pics):
    ref = pics[len(pics) // 2]
    def one(p):
        m, _ = s.rule(ref, p); w = cv2.warpPerspective(cv2.GaussianBlur(p, (0, 0), 0.8), m, (ref.shape[1], ref.shape[0]), flags=cv2.INTER_LANCZOS4 | cv2.WARP_INVERSE_MAP, borderMode=cv2.BORDER_REPLICATE).astype(np.float32)
        return w - cv2.GaussianBlur(w, (0, 0), 3), cv2.resize(cv2.GaussianBlur(w, (0, 0), 12), None, fx=0.25, fy=0.25, interpolation=cv2.INTER_AREA)
    with ThreadPoolExecutor(4) as ex: got = list(ex.map(one, pics))
    fine = np.stack([g[0] for g in got]).std(0); so = np.stack([g[1] for g in got]); light = so.mean(0)
    return fine[96:-96, 96:-96], (100 * so.std(0) / np.maximum(light, 4))[24:-24, 24:-24], so.mean((1, 2))


def tops(m, r, k=3):
    m = m.copy(); out = []
    for _ in range(k):
        y, x = np.unravel_index(m.argmax(), m.shape); out.append((x, y, m[y, x])); m[max(0, y - r):y + r, max(0, x - r):x + r] = 0
    return out


if __name__ == "__main__":
    out, name, yaws = sys.argv[1], sys.argv[2], [float(v) for v in sys.argv[3:]]; os.makedirs(out, exist_ok=True); sway = os.environ.get("SWAY", "0 0")
    def work(yaw, pics):
        fine, soft, whole = spread(pics); f8 = cv2.blur(fine, (24, 24))
        print("%s %-14s %4.0f  FINE %.2f, worst 1%% %.2f | SOFT %.2f %%, worst 1%% %.2f %% | whole picture %.1f +- %.2f | fine spots %s | soft spots %s" % (time.strftime("%H:%M:%S"), name, yaw, fine.mean(), np.percentile(fine, 99), soft.mean(), np.percentile(soft, 99), whole.mean(), whole.std(),
              " ".join("(%d %d) %.1f" % (x + 96, y + 96, v) for x, y, v in tops(f8, 100)), " ".join("(%d %d) %.1f%%" % (4 * x + 96, 4 * y + 96, v) for x, y, v in tops(soft, 30))), flush=True)
        g = pics[len(pics) // 2][96:-96, 96:-96]; a = cv2.dilate(np.clip(fine * 12, 0, 255), np.ones((3, 3))); b = cv2.resize(np.clip(soft * 25, 0, 255), (g.shape[1], g.shape[0]))
        Image.fromarray(np.hstack([cv2.resize(v.astype(np.uint8), (752, 752), interpolation=cv2.INTER_AREA) for v in (g, a, b)])).save(os.path.join(out, "%s-%d.jpg" % (name, yaw)), quality=88)
    jobs, pool = [], ThreadPoolExecutor(1)
    try:
        for y in yaws:
            open(s.TURN, "w").write("%g 0 %s\n" % (y, sway)); time.sleep(2.0); jobs.append(pool.submit(work, y, s.burst().copy()))
    finally:
        for f in (s.ASK, s.TURN): os.path.exists(f) and os.remove(f)
    for j in jobs: j.result()
