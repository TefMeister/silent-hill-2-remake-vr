"""shimmer.py TAG [N]: N simulator pictures with the head still, then how much each pixel flickers between them.
Prints the mean flicker (per-pixel spread of brightness over the N pictures, 0-255 scale) and the share of pixels that
flicker more than 6 levels, for the whole picture and each eye; saves TAG-map.png (bright = flickers) and TAG-0.png.
A still scene should give near 0; Lumen noise / undersampled shimmer shows as speckle on walls and edges."""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import simshot
tag = sys.argv[1]; n = int(sys.argv[2]) if len(sys.argv) > 2 else 12
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "shimmer"); os.makedirs(out, exist_ok=True)
frames = []
for i in range(n):
    p = os.path.join(out, "%s-%d.png" % (tag, i))
    if simshot.shoot(p) is None: print("picture %d NOT saved" % i); continue
    frames.append(np.asarray(Image.open(p).convert("L"), dtype=np.float32))
    if i > 0: os.remove(p)
a = np.stack(frames)
sd = a.std(axis=0)
w = sd.shape[1] // 2
def say(name, s): print("%-6s mean flicker %.2f   pixels over 6: %.1f %%" % (name, s.mean(), (s > 6).mean() * 100))
say("both", sd); say("left", sd[:, :w]); say("right", sd[:, w:])
Image.fromarray(np.clip(sd * 12, 0, 255).astype(np.uint8)).save(os.path.join(out, tag + "-map.png"))
print("%d pictures, mean brightness %.1f" % (len(frames), a.mean()))
