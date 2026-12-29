"""bodypic.py <name> [James x y] [z looked at] : a brightened right-eye picture of PL-001's figure from James's place, plus its height over the floor from the bones' own bounds. [SH2-149 step 7]"""
import subprocess, sys, time, mq, trial as t, killawake as k
from PIL import Image, ImageOps
OUT = "D:/claude video game stuff/sh2-mannequin-look/"; sp, f = k.figure()
if not f: sys.exit("no figure")
p = mq.loc(f); jx, jy = (float(sys.argv[2]), float(sys.argv[3])) if len(sys.argv) > 3 else (-9985.0, 30600.0); z = float(sys.argv[4]) if len(sys.argv) > 4 else 50.0
me = mq.field(f, "Mesh")["address"]; hs = {}
for i in range(mq.call(me, "GetNumBones") or 0):
    n = mq.call(me, "GetBoneName", {"BoneIndex": i})
    if i % 6 == 0:
        q = mq.call(me, "GetSocketLocation", {"InSocketName": n}); hs[n] = round(q["z"]) if isinstance(q, dict) else None
v = [h for h in hs.values() if h is not None]; print("figure at", {a: round(b) for a, b in p.items()}, "dead", mq.call(f, "IsDead"), "| bones from z", min(v), "to", max(v), "(floor 14)")
t.james(jx, jy); time.sleep(0.5); t.look_at(p["x"], p["y"], z); time.sleep(1.6)
subprocess.run([sys.executable, "../../tools/eyeshot.py", "--jpg", OUT + "_b.jpg", "--gain", "4"], capture_output=True)
im = Image.open(OUT + "_b.jpg"); w, h = im.size; im = im.crop((w // 2, 0, w, h)); ImageOps.autocontrast(im, cutoff=1).resize((800, int(800 * im.height / im.width))).save(OUT + sys.argv[1] + ".jpg", quality=85); t.head(-90.0); t.james(-9965.0, 30240.0)
