"""levels.py <view turn> <set> [<set> ...] : the settled brightness of the ground under each finer-store set, in turn, twice round. [ID SH2-082] 2027-01-02
A set is what goes into sh2vr_finestore.txt with _ for a space: 0, 0_16, 0_16_0 (the backface picture alone), 0_0_16 (the rough shine alone).
Each eye's lower half (the ground) and its lowest quarter, mean of 255, 5 pictures each, 12 s after the switch. Saves <set>.jpg of the last round. The file is left as it was."""
import os, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools"))
import eyeshot
from PIL import Image, ImageStat
F = os.path.join(eyeshot.PROFILE, "sh2vr_finestore.txt"); T = os.path.join(eyeshot.PROFILE, "sh2vr_turn.txt")
OUT = "D:/SH2 builds/sh2-082-edgeline/levels"; os.makedirs(OUT, exist_ok=True)
was = open(F).read() if os.path.exists(F) else None
def level(tag=None):
    v = []
    for i in range(5):
        eyeshot.take(1.0); im = Image.open(eyeshot.BMP).convert("L"); w, h = im.size
        v.append([ImageStat.Stat(im.crop(b)).mean[0] for b in ((0, h // 2, w // 2, h), (w // 2, h // 2, w, h), (0, h * 3 // 4, w // 2, h), (w // 2, h * 3 // 4, w, h))]); time.sleep(0.3)
    if tag: Image.open(eyeshot.BMP).convert("RGB").save(os.path.join(OUT, tag + ".jpg"), quality=92)
    return [sum(x[k] for x in v) / len(v) for k in range(4)]
try:
    open(T, "w").write("%s 0\n" % sys.argv[1]); res = {}
    for rd in (1, 2):
        for s in sys.argv[2:]:
            open(F, "w").write(s.replace("_", " ")); time.sleep(12); res.setdefault(s, []).append(level(sys.argv[1] + "-" + s if rd == 2 else None))
    base = res[sys.argv[2]]
    for s, r in res.items():
        m = [(r[0][k] + r[1][k]) / 2 for k in range(4)]; b = [(base[0][k] + base[1][k]) / 2 for k in range(4)]
        print("%-8s lower half L/R %.2f / %.2f  (rounds %.2f, %.2f | %.2f, %.2f)   lowest quarter %.2f / %.2f   against the first set: %+.2f / %+.2f, lowest quarter %+.2f / %+.2f"
              % (s, m[0], m[1], r[0][0], r[1][0], r[0][1], r[1][1], m[2], m[3], m[0] - b[0], m[1] - b[1], m[2] - b[2], m[3] - b[3]))
finally:
    os.remove(T)
    if was is not None: open(F, "w").write(was)
