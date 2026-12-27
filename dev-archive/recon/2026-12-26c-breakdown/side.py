"""side.py <out.png> <x:y:w:h> <zoom> <name> [<name> ...]     [ID SH2-170]  2026-12-27
The same crop of several outshot.py pictures side by side, enlarged without smoothing (each picture dot stays a square),
with the name under each. Also prints, per picture, the crop's "grain": the mean difference between a dot and the
average of its four neighbours, as a share of the crop's mean brightness (dots and speckle raise it; a clean soft
shadow reads low)."""
import os, sys
import numpy as np
from PIL import Image, ImageDraw

OUT = "D:/SH2 builds/sh2-170-pictures"
out, area, zoom, names = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4:]
x, y, w, h = (int(v) for v in area.split(":"))
tiles = []
for n in names:
    im = Image.open(os.path.join(OUT, n + ".png")).convert("RGB").crop((x, y, x + w, y + h))
    g = np.asarray(im.convert("F"))
    nb = (g[:-2, 1:-1] + g[2:, 1:-1] + g[1:-1, :-2] + g[1:-1, 2:]) / 4
    grain = np.abs(g[1:-1, 1:-1] - nb).mean() / max(g.mean(), 1e-3) * 100
    print("%-28s mean %5.1f  grain %.2f %%" % (n, g.mean(), grain))
    t = Image.new("RGB", (w * zoom, h * zoom + 18), (0, 0, 0))
    t.paste(im.resize((w * zoom, h * zoom), Image.NEAREST), (0, 0))
    ImageDraw.Draw(t).text((4, h * zoom + 3), "%s  grain %.2f%%" % (n, grain), fill=(255, 255, 0))
    tiles.append(t)
sheet = Image.new("RGB", (sum(t.width for t in tiles) + 4 * (len(tiles) - 1), tiles[0].height), (60, 0, 0))
px = 0
for t in tiles: sheet.paste(t, (px, 0)); px += t.width + 4
sheet.save(os.path.join(OUT, out))
print("wrote", os.path.join(OUT, out), sheet.size)
