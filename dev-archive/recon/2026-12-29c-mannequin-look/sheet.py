"""sheet.py <out.jpg> <pictures...> : the pictures side by side on one sheet, two a row, each named. [SH2-149]"""
import sys, os
from PIL import Image, ImageDraw
ims = [(os.path.basename(p), Image.open(p)) for p in sys.argv[2:]]
w = 800; h = int(w * ims[0][1].height / ims[0][1].width); rows = (len(ims) + 1) // 2
s = Image.new("RGB", (w * 2, h * rows))
for i, (n, im) in enumerate(ims):
    s.paste(im.resize((w, h)), ((i % 2) * w, (i // 2) * h)); ImageDraw.Draw(s).text(((i % 2) * w + 8, (i // 2) * h + 6), n, fill=(255, 255, 0))
s.save(sys.argv[1], quality=82)
