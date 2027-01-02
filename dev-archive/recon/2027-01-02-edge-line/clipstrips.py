"""clipstrips.py <clip.mp4> <out folder> <label> [--rows R0 R1] [--gain G] : EVERY frame of a headset clip as one thin line of a picture. [ID SH2-082] 2027-01-02
No game needed. An upright stripe in the mist is the same over the whole height, so the height can be folded away without losing it:
each frame's mist rows are cut into 3 bands, each band becomes ONE row (the mean of every column), the slow slope is taken out
(a running median over 240 columns), the rest is multiplied by the gain and laid down 4 points high. A frame is 12 points of height
plus a dark line; 150 frames a sheet, half the clip's width. A stripe that slides with the scene is a slanted line through the sheet;
a thing fixed in the world (a post) is one too but in all turns alike and much stronger; a thing fixed to the picture is upright.
Beside it, per frame, stripes.py's measure on the half-size frame (a text file), so eye and number can be held against each other.
Rows are of the full-size frame (default 40 560: the upper third, where the mist is when the head is level)."""
import os, sys, subprocess, json
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stripes

a = sys.argv[1:]; rows = (40, 560); gain = 10.0
if "--rows" in a: i = a.index("--rows"); rows = (int(a[i + 1]), int(a[i + 2])); del a[i:i + 3]
if "--gain" in a: i = a.index("--gain"); gain = float(a[i + 1]); del a[i:i + 2]
clip, out, label = a[0], a[1], a[2]
os.makedirs(out, exist_ok=True)
j = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=width,height", "-of", "json", clip]))["streams"][0]
W, H = j["width"], j["height"]
p = subprocess.Popen(["ffmpeg", "-v", "error", "-i", clip, "-f", "rawvideo", "-pix_fmt", "gray", "-"], stdout=subprocess.PIPE)
PER, BANDS, TALL, SLOW = 150, 3, 4, 240
sheet = []; n = 0; ns = 0; prev = None
txt = open(os.path.join(out, label + "-measure.txt"), "w")


def running_median(v, k):
    pad = np.pad(v, (k // 2, k - 1 - k // 2), mode="edge")
    return np.median(np.lib.stride_tricks.sliding_window_view(pad, k)[::4], axis=1).repeat(4)[:v.size]


def flush():
    global sheet, ns
    if not sheet: return
    ns += 1; Image.fromarray(np.vstack(sheet)).save(os.path.join(out, "%s-strips-%02d.png" % (label, ns))); sheet = []


while True:
    b = p.stdout.read(W * H)
    if len(b) < W * H: break
    f = np.frombuffer(b, np.uint8).reshape(H, W)
    half = f.reshape(H // 2, 2, W // 2, 2).mean((1, 3))
    same = prev is not None and float(np.abs(half - prev).mean()) < 0.05
    prev = half
    r = stripes.stripe(half, (rows[0] // 2, rows[1] // 2))
    txt.write("%04d %s steps %d size %4.1f mist %4d %s\n" % (n, "same" if same else "new ", r["steps"], r["size"], r["mist_cols"], " ".join("%d:%+.1f" % (2 * c, s) for c, s in r["where"])))
    line = []
    bh = (rows[1] - rows[0]) // BANDS
    for k in range(BANDS):
        m = f[rows[0] + k * bh: rows[0] + (k + 1) * bh].astype(np.float32).mean(0)
        d = (m - running_median(m, SLOW)) * gain + 128
        d = d.reshape(W // 2, 2).mean(1)
        line.append(np.repeat(np.clip(d, 0, 255).astype(np.uint8)[None, :], TALL, 0))
    sep = np.zeros((1, W // 2), np.uint8)
    if n % 10 == 0: sep[:, :24] = 255       # a white tick at the left every 10 frames
    sheet.append(np.vstack(line + [sep])); n += 1
    if n % PER == 0: flush()
flush(); txt.close()
print("%s: %d frames, %d sheets of %d, rows %d..%d, gain %g -> %s" % (label, n, ns, PER, rows[0], rows[1], gain, out))
