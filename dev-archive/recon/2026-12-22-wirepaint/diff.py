"""diff.py ON.jpg OFF.jpg OUT.png [x0 y0 x1 y1] [gain]: where two pictures of the same view differ, darker-in-ON shown
white, the part asked for enlarged 3x (the pretend headset's pictures are small)."""
import sys
from PIL import Image, ImageChops
a = Image.open(sys.argv[1]).convert("L"); b = Image.open(sys.argv[2]).convert("L")
box = tuple(int(v) for v in sys.argv[4:8]) if len(sys.argv) >= 8 else (0, 0) + a.size
gain = float(sys.argv[8]) if len(sys.argv) > 8 else 8.0
d = ImageChops.subtract(b, a).crop(box).point(lambda v: min(255, int(v * gain)))
side = Image.new("L", (d.width * 2, d.height))
side.paste(a.crop(box), (0, 0)); side.paste(d, (d.width, 0))
side = side.resize((side.width * 3, side.height * 3), Image.LANCZOS)
side.save(sys.argv[3])
st = list(d.getdata()); print("mean darker-in-ON x gain: %.1f of 255; pixels over 60: %d of %d" % (sum(st) / len(st), sum(1 for v in st if v > 60), len(st)))
