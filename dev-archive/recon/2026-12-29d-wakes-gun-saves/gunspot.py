"""gunspot.py <x,y,z> <facing> <out.jpg> [James x y] : PL-002 tried on another place (the profile's own list, the mannequin off its wake words), seen from James leaning over the desk; the right eye, brightened. [SH2-151]"""
import os, re, subprocess, sys, time, mq, trial as t
from PIL import Image
OUT = "D:/claude video game stuff/sh2-mannequin-look/"
where, facing, name = sys.argv[1:4]; jx, jy = (float(sys.argv[4]), float(sys.argv[5])) if len(sys.argv) > 5 else (-10005.0, 30680.0)
t.lists(""); own = os.path.join(t.P, "sh2vr_places.txt"); s = open(own, encoding="utf-8").read()
s = re.sub(r"(id=PL-002 .*?where=)\S+(\s+facing=)\S+", r"\g<1>%s\g<2>%s" % (where, facing), s); time.sleep(1.1); m = t.mark(); open(own, "w", encoding="utf-8").write(s)
print(t.wait("PL-002", 4, m)); x, y, z = map(float, where.split(",")); t.james(jx, jy); time.sleep(0.4); t.look_at(x, y, z - 10); time.sleep(1.8)
subprocess.run([sys.executable, "../../tools/eyeshot.py", "--jpg", OUT + "_b.jpg", "--gain", "3"], capture_output=True)
im = Image.open(OUT + "_b.jpg"); w, h = im.size; im = im.crop((w // 2, 0, w, h)); w, h = im.size; im = im.crop((w // 5, h // 5, w - w // 5, h - h // 5)); im.resize((900, int(900 * im.height / im.width))).save(OUT + name, quality=85); print(OUT + name, (w, h))
for i in mq.of("/Script/SHProto.SHItemBase", "Main.main"):
    c = mq.field(i["address"], "Mesh")["address"]; print("item at", mq.loc(i["address"]), "mesh hidden", mq.field(c, "bHiddenInGame"), "visible", mq.field(c, "bVisible"), "rot", mq.call(c, "K2_GetComponentRotation"), "scale", mq.call(c, "K2_GetComponentScale"))
