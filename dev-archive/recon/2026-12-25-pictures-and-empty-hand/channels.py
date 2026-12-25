"""channels.py -- test pictures for what each channel of the pistol material's two pictures does (SH2-107, 2026-12-25).
Writes into test-gun/: studs-b55 (third channel 0.55), studs-a10 / studs-a90 (fourth channel 0.10 / 0.90), grey-a00 (the colour picture, fourth 0)."""
import os, sys
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import gunpicture as g
n = g.studs(); T = os.path.join(HERE, "test-gun")


def write(name, blue=None, alpha=None):
    a = g.to_srgb(n.copy())
    if blue is not None: a[..., 2] = g.to_srgb(np.full(a.shape[:2], blue))
    im = np.clip(np.rint(a * 255), 0, 255).astype(np.uint8)
    if alpha is not None: im = np.dstack([im, np.full(im.shape[:2], round(alpha * 255), np.uint8)])   # alpha is never bent
    Image.fromarray(im).save(os.path.join(T, name + ".png"))


write("studs-b55", blue=0.55); write("studs-a10", alpha=0.10); write("studs-a90", alpha=0.90)
Image.new("RGBA", (64, 64), (120, 120, 120, 0)).save(os.path.join(T, "grey-a00.png"))
