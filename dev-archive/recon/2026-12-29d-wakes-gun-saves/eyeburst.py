"""eyeburst.py : do James's eyeballs float in view after a load? The game window's own picture ten times a second.
First what the fault looks like (the four eye bones shown on purpose; the mod hides them again within its second), then a real save and load. [F-781]"""
import os, sys, time, mq, trial as t
sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/backstage"))
import backstage as b, subprocess
from PIL import Image, ImageOps, ImageDraw
OUT = "D:/claude video game stuff/sh2-mannequin-look/"
pid = int(subprocess.run(["tasklist", "/fi", "imagename eq SHProto-Win64-Shipping.exe", "/fo", "csv", "/nh"], capture_output=True, text=True).stdout.split('","')[1]); h = b.main_window(pid)
def burst(secs, until=None):
    out = []; t0 = time.time()
    while time.time() - t0 < secs:
        a = time.time(); im = b.shot(h)
        if im: out.append((a, im.resize((640, int(640 * im.height / im.width)))))
        if until and until(): secs = min(secs, time.time() - t0 + 2.5); until = None
        time.sleep(max(0, 0.09 - (time.time() - a)))
    return out
def sheet(frames, name, t0):
    c = 5; w, hh = 380, int(380 * frames[0][1].height / 640); s = Image.new("RGB", (c * w, ((len(frames) + c - 1) // c) * hh))
    for i, (a, im) in enumerate(frames):
        k = ImageOps.autocontrast(im, cutoff=1).resize((w, hh)); ImageDraw.Draw(k).text((5, 5), "%+.2f s" % (a - t0), fill=(255, 255, 0)); s.paste(k, ((i % c) * w, (i // c) * hh))
    s.save(OUT + name + ".jpg", quality=88); print(name, len(frames), "pictures")
def body(): return mq.field(mq.james(), "Mesh")["address"]
def eyes(): return [mq.call(body(), "IsBoneHiddenByName", {"BoneName": e}) for e in ("eye_l", "eye_r", "eye_Lt", "eye_Rt")]
t.raw_head(0.0); time.sleep(0.5); print("eyes hidden now:", eyes())
for e in ("eye_l", "eye_r", "eye_Lt", "eye_Rt"): mq.call(body(), "UnHideBoneByName", {"BoneName": e})
t0 = time.time(); print("shown on purpose:", eyes()); sheet(burst(1.4)[:15], "eyes-on-purpose", t0)
import threading
import loads; m = t.mark(); th = threading.Thread(target=loads.one, daemon=True); th.start()
fr = burst(22.0, lambda: any("shadows: body fix 1:" in l for l in t.since(m, "sh2vr]"))); th.join(8)
fix = [l for l in t.since(m, "sh2vr]") if "shadows: body fix" in l]
for l in fix: print("  ", l[12:24], l[l.find("sh2vr]") + 7:][:70])
import re; hh, mm, ss = re.search(r"(\d\d):(\d\d):(\d\d\.\d+)", fix[0]).groups(); lt = time.localtime(); t1 = time.mktime((lt.tm_year, lt.tm_mon, lt.tm_mday, int(hh), int(mm), 0, 0, 0, -1)) + float(ss)
sheet([f for f in fr if -0.5 <= f[0] - t1 <= 2.0][:25], "eyes-after-load", t1); print("eyes hidden now:", eyes())
