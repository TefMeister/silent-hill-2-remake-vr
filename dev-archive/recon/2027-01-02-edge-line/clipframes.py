"""clipframes.py <clip.mp4> <out.png> <frame> [<frame> ...] [--rows R0 R1] [--cols C0 C1] [--gain G] [--plain] : chosen frames of a clip at FULL size, stacked. [ID SH2-082] 2027-01-02
No game needed. Each frame's rows R0..R1 (default 0 620: the mist) at the clip's own size; the slow brightness (a 161-point blur)
taken out and the rest multiplied by G (default 6), so a step of 1 of 255 in flat mist is 6 grey levels; --plain = the frame as it is.
The frame's number is written at the left."""
import sys, subprocess, json
import numpy as np
from PIL import Image, ImageFilter, ImageDraw
a = sys.argv[1:]; rows = (0, 620); cols = None; gain = 6.0; plain = "--plain" in a
if plain: a.remove("--plain")
if "--rows" in a: i = a.index("--rows"); rows = (int(a[i + 1]), int(a[i + 2])); del a[i:i + 3]
if "--cols" in a: i = a.index("--cols"); cols = (int(a[i + 1]), int(a[i + 2])); del a[i:i + 3]
if "--gain" in a: i = a.index("--gain"); gain = float(a[i + 1]); del a[i:i + 2]
clip, out = a[0], a[1]; want = sorted(int(x) for x in a[2:])
j = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=width,height", "-of", "json", clip]))["streams"][0]
W, H = j["width"], j["height"]
sel = "+".join("eq(n\\,%d)" % n for n in want)
raw = subprocess.check_output(["ffmpeg", "-v", "error", "-i", clip, "-vf", "select='%s'" % sel, "-fps_mode", "passthrough", "-f", "rawvideo", "-pix_fmt", "gray", "-"])
tiles = []
for k, n in enumerate(want):
    f = np.frombuffer(raw[k * W * H:(k + 1) * W * H], np.uint8).reshape(H, W)[rows[0]:rows[1]]
    if cols: f = f[:, cols[0]:cols[1]]
    if not plain:
        im = Image.fromarray(f); low = np.asarray(im.filter(ImageFilter.GaussianBlur(80)), np.float32)
        f = np.clip((f.astype(np.float32) - low) * gain + 128, 0, 255).astype(np.uint8)
    im = Image.fromarray(f); ImageDraw.Draw(im).text((6, 4), "frame %d" % n, fill=255)
    tiles.append(np.asarray(im)); tiles.append(np.zeros((3, f.shape[1]), np.uint8))
Image.fromarray(np.vstack(tiles)).save(out); print(out, len(want), "frames", tiles[0].shape)
