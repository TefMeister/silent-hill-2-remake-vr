"""shots.py <out name> "<hand words>" ["<hand words>" ...]: one picture per hand pose (look.py), the RIGHT eye of each cut
out, enlarged and put side by side as <out name>.jpg beside this file (the picture tool's left eye is broken: SH2-106)."""
import os, subprocess, sys
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
LOOK = os.path.join(HERE, "..", "2026-12-22c-hands-and-reloads")
ims = []
for i, words in enumerate(sys.argv[2:]):
    n = "_shot%d" % i
    subprocess.run([sys.executable, os.path.join(LOOK, "look.py"), n] + words.split(), capture_output=True)
    p = os.path.join(LOOK, n + ".jpg")
    im = Image.open(p); w, h = im.size
    ims.append(im.crop((w // 2, 0, w, h)).resize((w, h * 2), Image.LANCZOS)); im.close(); os.remove(p)
sheet = Image.new("RGB", (sum(i.size[0] for i in ims), ims[0].size[1]))
x = 0
for im in ims: sheet.paste(im, (x, 0)); x += im.size[0]
sheet.save(os.path.join(HERE, sys.argv[1] + ".jpg"), quality=90); print("saved", sys.argv[1])
