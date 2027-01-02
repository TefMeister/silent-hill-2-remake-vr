"""clipturn.py <clip.mp4> <out.txt> : how far the picture slides sideways from each frame to the next (points of the clip's width; + = the scene moves right = the head turns LEFT). [ID SH2-082] 2027-01-02
No game needed. The top 700 rows at a quarter of the size, each frame against the one before: the sideways shift (of -60..60 quarter
points) at which the two differ least. Also the width of a black side (left, right) in full points. One line a frame."""
import sys, subprocess, json
import numpy as np
clip, out = sys.argv[1], sys.argv[2]
j = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=width,height", "-of", "json", clip]))["streams"][0]
W, H = j["width"], j["height"]
p = subprocess.Popen(["ffmpeg", "-v", "error", "-i", clip, "-f", "rawvideo", "-pix_fmt", "gray", "-"], stdout=subprocess.PIPE)
prev = None; n = 0; o = open(out, "w")
while True:
    b = p.stdout.read(W * H)
    if len(b) < W * H: break
    f = np.frombuffer(b, np.uint8).reshape(H, W)
    colmax = f[100:1300].max(0); lit = np.nonzero(colmax > 12)[0]
    bl, br = (int(lit[0]), int(W - 1 - lit[-1])) if lit.size else (W, W)
    q = f[:700].reshape(175, 4, W // 4, 4).mean((1, 3)); q = q - q.mean()
    best = (1e9, 0)
    if prev is not None:
        for s in range(-60, 61):
            a = q[:, max(0, s) + 70: q.shape[1] - 70 + min(0, s)]; c = prev[:, max(0, -s) + 70: q.shape[1] - 70 + min(0, -s)]
            w = min(a.shape[1], c.shape[1]); d = float(np.abs(a[:, :w] - c[:, :w]).mean())
            if d < best[0]: best = (d, s)
    o.write("%04d shift %+4d black %4d %4d diff %.2f\n" % (n, best[1] * 4, bl, br, best[0] if prev is not None else 0)); prev = q; n += 1
o.close(); print(n, "frames ->", out)
