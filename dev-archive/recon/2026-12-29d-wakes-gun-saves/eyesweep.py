"""eyesweep.py : in which direction of the head do James's eyeballs show, when they are shown on purpose? Each direction twice, hidden and shown; the biggest change wins. [F-781]"""
import ctypes, os, subprocess, sys, time
ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
import mq, trial as t
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/backstage"))
import backstage as b
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageOps
OUT = "D:/claude video game stuff/sh2-mannequin-look/"; E = ("eye_l", "eye_r", "eye_Lt", "eye_Rt")
pid = int(subprocess.run(["tasklist", "/fi", "imagename eq SHProto-Win64-Shipping.exe", "/fo", "csv", "/nh"], capture_output=True, text=True).stdout.split('","')[1]); h = b.main_window(pid)
me = mq.field(mq.james(), "Mesh")["address"]; jl = mq.call(me, "GetSocketLocation", {"InSocketName": "eye_l"}); print("eye_l at", jl, "James at", mq.loc(mq.james()), "body turned", mq.call(mq.james(), "K2_GetActorRotation"))
rows = []
for yaw in (0, 60, 120, 180, -120, -60):
    for pitch in (-35, 0):
        t.raw_head(float(yaw), float(pitch)); time.sleep(1.1); a = b.shot(h)
        for e in E: mq.call(me, "UnHideBoneByName", {"BoneName": e})
        time.sleep(0.12); c = b.shot(h); s = [mq.call(me, "IsBoneHiddenByName", {"BoneName": e}) for e in E]
        d = ImageChops.difference(a.convert("L").filter(ImageFilter.GaussianBlur(4)), c.convert("L").filter(ImageFilter.GaussianBlur(4))); n = sum(d.point(lambda v: 255 if v > 28 else 0).histogram()[255:])
        rows.append((n, yaw, pitch, c, s))
rows.sort(key=lambda r: -r[0])
for n, y, p, c, s in rows: print("yaw %4d pitch %3d: %6d pixels changed, hidden %s" % (y, p, n, s))
w, hh = 640, int(640 * rows[0][3].height / rows[0][3].width); S = Image.new("RGB", (w * 3, hh * 2))
for i, (n, y, p, c, s) in enumerate(rows[:6]):
    k = ImageOps.autocontrast(c, cutoff=1).resize((w, hh)); ImageDraw.Draw(k).text((6, 6), "yaw %d pitch %d: %d" % (y, p, n), fill=(255, 255, 0)); S.paste(k, ((i % 3) * w, (i // 3) * hh))
S.save(OUT + "eyesweep.jpg", quality=88); t.raw_head(0.0)
