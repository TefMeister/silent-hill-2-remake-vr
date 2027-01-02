"""clipflicker.py <clip.mp4> <out.png> <first frame> <last frame> : WHERE a near-still clip flickers, with the head's own drift taken out. [ID SH2-248] 2027-01-02
No game needed. Frames at half size; each is slid onto the middle frame (whole points, by phase correlation, up/down and sideways);
then at every point the quick change is measured: the frame minus the mean of the 7 frames round it, its spread over time.
Out: the middle frame on top, under it the flicker map (white = 6 of 255 or more), and the 12 strongest 64-point boxes printed
(x, y of the FULL-size frame, spread) after the boxes that are fine detail sliding (an edge) are marked: 'edge' = the place has
strong detail, so a little left-over drift reads as flicker there; 'flat' = it flickers with no detail to explain it."""
import sys, subprocess, json
import numpy as np
from PIL import Image
clip, out, f0, f1 = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
j = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=width,height", "-of", "json", clip]))["streams"][0]
W, H = j["width"], j["height"]
p = subprocess.Popen(["ffmpeg", "-v", "error", "-i", clip, "-f", "rawvideo", "-pix_fmt", "gray", "-"], stdout=subprocess.PIPE)
fr = []; n = 0
while True:
    b = p.stdout.read(W * H)
    if len(b) < W * H: break
    if f0 <= n <= f1: fr.append(np.frombuffer(b, np.uint8).reshape(H // 2, 2, W // 2, 2).mean((1, 3)).astype(np.float32))
    n += 1
    if n > f1: break
p.kill()
ref = fr[len(fr) // 2]; TOP = 400      # only the top 400 half rows steer the sliding: the frame-rate overlay lower down is fixed to the picture
def top(f): t = f[:TOP]; return t - t.mean()
R = np.conj(np.fft.rfft2(top(ref))); al = []; sh = []
for f in fr:
    F = np.fft.rfft2(top(f)) * R; c = np.fft.irfft2(F / (np.abs(F) + 1e-6), s=(TOP, ref.shape[1]))
    dy, dx = np.unravel_index(np.argmax(c), c.shape)
    if dy > TOP // 2: dy -= TOP
    if dx > ref.shape[1] // 2: dx -= ref.shape[1]
    al.append(np.roll(f, (-dy, -dx), (0, 1))); sh.append((dy, dx))
A = np.stack(al); k = 7
c = np.cumsum(np.concatenate([np.zeros_like(A[:1]), A]), 0); mean = (c[k:] - c[:-k]) / k
quick = A[k // 2: k // 2 + mean.shape[0]] - mean
fl = quick.std(0); m = 40; fl[:m] = 0; fl[-m:] = 0; fl[:, :m] = 0; fl[:, -m:] = 0
gy, gx = np.gradient(ref); det = np.hypot(gx, gy)
B = 32; hh, ww = fl.shape[0] // B, fl.shape[1] // B
fb = fl[:hh * B, :ww * B].reshape(hh, B, ww, B).mean((1, 3)); db = det[:hh * B, :ww * B].reshape(hh, B, ww, B).mean((1, 3))
print("frames %d..%d (%d), drift up to %d down / %d across half points; the picture's median flicker %.2f of 255" % (f0, f1, len(fr), max(abs(s[0]) for s in sh), max(abs(s[1]) for s in sh), float(np.median(fl[m:-m, m:-m]))))
for i in np.argsort(fb.ravel())[::-1][:12]:
    y, x = divmod(int(i), ww); print("  x %4d y %4d  flicker %.2f  detail %.1f  %s" % (x * B * 2 + B, y * B * 2 + B, fb[y, x], db[y, x], "edge" if db[y, x] > 4 else "flat"))
top = np.clip(ref, 0, 255).astype(np.uint8); bot = np.clip(fl * 255 / 6, 0, 255).astype(np.uint8)
Image.fromarray(np.vstack([top, bot])).save(out)
