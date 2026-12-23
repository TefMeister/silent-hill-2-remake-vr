"""diffshot.py A.png B.png [OUT.jpg]: where two eye pictures differ (the left eye only): the box round every pixel that
changed by more than 40 of 255 in any colour, how many such pixels, and OUT = that box cut out of both, side by side,
enlarged. For "is the gun drawn / gone" on the real headset on the desk, where the eye cannot be moved to the hand."""
import sys
from PIL import Image, ImageChops

a, b = Image.open(sys.argv[1]).convert("RGB"), Image.open(sys.argv[2]).convert("RGB")
w, h = a.size
a, b = a.crop((0, 0, w // 2, h)), b.crop((0, 0, w // 2, h))
d = ImageChops.difference(a, b).convert("L").point(lambda v: 255 if v > 40 else 0)
box = d.getbbox()
n = sum(1 for v in d.getdata() if v)
print("changed pixels: %d of %d; box: %s" % (n, d.size[0] * d.size[1], box))
if box and len(sys.argv) > 3:
    x0, y0, x1, y1 = box
    pad = 30
    box = (max(0, x0 - pad), max(0, y0 - pad), min(a.size[0], x1 + pad), min(a.size[1], y1 + pad))
    ca, cb = a.crop(box), b.crop(box)
    k = max(1, min(6, 500 // max(1, ca.size[0])))
    ca, cb = ca.resize((ca.size[0] * k, ca.size[1] * k), Image.LANCZOS), cb.resize((cb.size[0] * k, cb.size[1] * k), Image.LANCZOS)
    out = Image.new("RGB", (ca.size[0] * 2 + 10, ca.size[1]), (255, 255, 255))
    out.paste(ca, (0, 0)); out.paste(cb, (ca.size[0] + 10, 0))
    out.save(sys.argv[3], quality=90)
