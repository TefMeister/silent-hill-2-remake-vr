"""magpair.py : the finished eye picture at full size, once with the new magazine held up and once with the same hand empty; the part round the hand, side by side. [F-780]"""
import os, subprocess, sys, time, trial as t
from PIL import Image, ImageOps
OUT = "D:/claude video game stuff/sh2-mannequin-look/"; ASK, BMP = os.path.join(t.P, "sh2vr_eyeshot.txt"), os.path.join(t.P, "sh2vr_eyeshot.bmp")
HOLD = open("mag-hold.txt").read()
EMPTY = "\n".join(l for l in HOLD.splitlines() if not any(w in l for w in ("mag-out", "say=grab", "slide", "pull-back", "push-forward"))).replace(" lg", "")
def one(steps, name):
    p = os.path.join(os.environ["LOCALAPPDATA"], "Temp", name + ".txt"); open(p, "w").write(steps); t.raw_head(0.0); time.sleep(0.5); old = os.path.getmtime(BMP) if os.path.exists(BMP) else 0
    r = subprocess.Popen([sys.executable, "../../tools/sim/robot.py", p], stdout=subprocess.PIPE, text=True)
    for l in r.stdout:
        if "held-up" in l: break
    time.sleep(1.6); open(ASK, "w").write("out"); t0 = time.time()
    while time.time() - t0 < 8 and not (os.path.exists(BMP) and os.path.getmtime(BMP) > old): time.sleep(0.1)
    time.sleep(0.6); im = Image.open(BMP).convert("RGB"); im.load(); r.stdout.read(); r.wait(); print(name, im.size); return im
a, b = one(HOLD, "mag"), one(EMPTY, "empty"); w, h = a.size
box = (int(w * .30), int(h * .50), int(w * .62), int(h * .78)); c = [ImageOps.autocontrast(x.crop(box), cutoff=1) for x in (a, b)]
both = Image.new("RGB", (c[0].width * 2 + 10, c[0].height)); both.paste(c[0], (0, 0)); both.paste(c[1], (c[0].width + 10, 0)); both.resize((1300, int(1300 * both.height / both.width)), Image.LANCZOS).save(OUT + "mag-pair.jpg", quality=90)
