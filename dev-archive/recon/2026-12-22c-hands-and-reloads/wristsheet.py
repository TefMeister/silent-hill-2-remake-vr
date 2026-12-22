"""wristsheet.py <out name> [hand=L] -- one sheet of the right eye's picture with one hand held up and its wrist bent or
rolled eight ways (look.py for each), for judging the cuff (SH2-102). hand=L or R; the other hand rests low."""
import os, subprocess, sys
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
out = sys.argv[1]
hand = "L"
for a in sys.argv[2:]:
    if a.startswith("hand="): hand = a[5:].upper()
x = -0.04 if hand == "L" else 0.04
other = "R=0.30,1.10,-0.20" if hand == "L" else "L=-0.30,1.10,-0.20"
POSES = [("flat", 0, 0, 0), ("up 45", 0, 45, 0), ("up 80", 0, 80, 0), ("down 60", 0, -60, 0),
         ("in 60", 60 if hand == "R" else -60, 0, 0), ("out 60", -60 if hand == "R" else 60, 0, 0), ("roll +90", 0, 0, 90), ("roll -90", 0, 0, -90)]
tiles = []
for i, (label, yaw, pitch, roll) in enumerate(POSES):
    name = "_%s-%d" % (out, i)
    subprocess.run([sys.executable, os.path.join(HERE, "look.py"), name, "%s=%.2f,1.70,-0.36,%d,%d,%d" % (hand, x, yaw, pitch, roll), other, "hold=3"], stdout=subprocess.DEVNULL)
    im = Image.open(os.path.join(HERE, name + ".jpg"))
    w, h = im.size
    tiles.append(im.crop((w // 2, h // 3, w, h)).resize((w, h * 4 // 3), Image.LANCZOS))
    os.remove(os.path.join(HERE, name + ".jpg"))
tw, th = tiles[0].size
sheet = Image.new("RGB", (tw * 4, th * 2))
for i, t in enumerate(tiles):
    sheet.paste(t, ((i % 4) * tw, (i // 4) * th))
sheet.save(os.path.join(HERE, out + ".jpg"), quality=85)
print("sheet:", out, sheet.size, "order:", ", ".join(p[0] for p in POSES))
