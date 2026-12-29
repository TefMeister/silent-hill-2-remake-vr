"""magdraw.py <picture name> : is the magazine SEEN in the left hand? One reload by hand with the magazine held up, a picture meanwhile, and what the mod said of its models. [F-780]"""
import subprocess, sys, time, mq, trial as t
from PIL import Image, ImageOps
OUT = "D:/claude video game stuff/sh2-mannequin-look/"; m = t.mark(); t.raw_head(0.0); time.sleep(0.6)
box = [x["fullName"] for x in mq.get("explorer/objects_by_class", className="/Script/Engine.StaticMesh", limit=5000)["results"] if "HandgunAmmoClosed" in x["fullName"]]
print("the ammo box's model in memory before:", box or "NO")
p = subprocess.Popen([sys.executable, "../../tools/sim/robot.py", "mag-hold.txt"], stdout=subprocess.DEVNULL); time.sleep(5.6)
r = subprocess.run([sys.executable, "../../tools/eyeshot.py", "--jpg", OUT + "_m.jpg", "--gain", "3"], capture_output=True, text=True).stdout.strip()[-120:]
p.wait(); t.head(-90.0)
im = Image.open(OUT + "_m.jpg"); w, h = im.size; im = im.crop((0, 0, w // 2, h)); ImageOps.autocontrast(im, cutoff=1).resize((760, int(760 * im.height / im.width))).save(OUT + sys.argv[1] + ".jpg", quality=85)
for l in t.since(m, "sh2vr]"):
    if any(k in l for k in ("reload:", "ammo:")): print("  ", l[12:24], l[l.find("sh2vr]") + 7:][:150])
