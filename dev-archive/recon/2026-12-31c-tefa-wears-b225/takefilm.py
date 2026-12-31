"""takefilm.py <out.jpg> [plank] : takelook.py's take, with the game window's own picture as often as it can be had from 0.3 s before the press to 1.6 s after: is the gun ever gone from the hand, is the slide home. [SH2-206]"""
import os, subprocess, sys, threading, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "2026-12-29d-wakes-gun-saves")); sys.path.insert(0, os.path.expanduser("~/github-backups/_lanes-next-wt/plugins/lanes/tools/backstage"))
import backstage as b, mq, trial as t, aimmap as am
from PIL import Image, ImageOps, ImageDraw
os.chdir(os.path.join(HERE, "..", "2026-12-29d-wakes-gun-saves"))
pid = int(subprocess.run(["tasklist", "/fi", "imagename eq SHProto-Win64-Shipping.exe", "/fo", "csv", "/nh"], capture_output=True, text=True).stdout.split('","')[1]); h = b.main_window(pid)
LAST = {"yaw": 0.0, "pitch": 0.0}; _raw = t.raw_head
def raw(yaw, pitch=0.0):
    import math; LAST.update(yaw=math.radians(yaw), pitch=math.radians(pitch)); _raw(yaw, pitch)
t.raw_head = raw
j = mq.james(); bag = mq.field(j, "Items")["address"]; own = lambda: mq.call(bag, "GetItemCount", {"ItemDataRowName": "Pistol"})
if own(): mq.call(bag, "RemoveItem", {"ItemDataRowName": "Pistol", "ItemQuantity": 1, "RemoveNewItemFlag": False}); time.sleep(0.8)
wm = [x["address"] for x in mq.of("/Script/SHProto.SHWeaponManageCmbSubcomp") if "SHCharacterPlay_BP_C_" in x["fullName"]][0]
if "plank" in sys.argv: mq.call(wm, "RequestEquipWeapon", {"WeaponRowName": "WoodenPlank", "bInstant": True})
else: mq.call(wm, "RequestUnequipWeapon", {"bInstant": True})
t.lists(enemy=False); m0 = t.mark(); t.cmd("reset"); print((t.wait("PL-002 LIES", 12, m0) or "NOT LAID")[:80]); t.james(-10000.0, 30690.0); time.sleep(0.6); am.aim(-10045.0, 30692.0, 92.0); time.sleep(0.5)
print("in the hand before:", mq.call(wm, "GetEquippedWeaponName"), "owns", own(), {k: (mq.field(q[2], "State") or {}).get("value") for k, q in am.near().items()})
# the right hand held up in the middle of the view (the first film had it under the picture's edge and showed nothing), a little turned, so the slide is seen from the side
import json, math
L = LAST; y, q = L["yaw"], L["pitch"]
d = (-math.sin(y) * math.cos(q), math.sin(q), -math.cos(y) * math.cos(q)); rt = (math.cos(y), 0.0, -math.sin(y)); H = [d[0] * 0.42 + rt[0] * 0.04, 1.7 + d[1] * 0.42 - 0.02, d[2] * 0.42 + rt[2] * 0.04]
pose = "R=%.3f,%.3f,%.3f,%.1f,%.1f,0" % (*H, math.degrees(y) + 40.0, 0.0); STEPS = os.path.join(HERE, "takefilm-steps.txt")
open(STEPS, "w").write("0.8 %s\n0.3 %s a\n2.6 %s\n" % (pose, pose, pose)); print("hand:", pose)
film, m = [], t.mark(); th = threading.Thread(target=lambda: subprocess.run([sys.executable, "../../tools/sim/robot.py", STEPS], capture_output=True)); th.start(); t0 = time.time()
while time.time() - t0 < 4.6: film.append((time.time(), b.shot(h)))
th.join(); lines = [l for l in t.since(m, "sh2vr]") if any(w in l for w in ("pressed:", "PL-002", "heldover", "holsters: James", "holsters: the ", "rack: ", "ammo: the placed", "ammo: a never", "collected pickup"))]
for l in lines: print(l[:230])
hit = next((l for l in lines if "TAKEN" in l), None)
if hit:
    hh, mm, ss = hit[:12].split(":"); lt = time.localtime(); t1 = time.mktime((lt.tm_year, lt.tm_mon, lt.tm_mday, int(hh), int(mm), 0, 0, 0, -1)) + float(ss)
    k = [f for f in film if f[1] and -0.15 <= f[0] - t1 <= 1.0]; w = 480; ht = int(w * k[0][1].height / k[0][1].width); s = Image.new("RGB", (4 * w, ((len(k) + 3) // 4) * ht))
    for i, (a, im) in enumerate(k):
        p = ImageOps.autocontrast(im.convert("RGB"), cutoff=1).resize((w, ht)); ImageDraw.Draw(p).text((5, 5), "%+.2f s" % (a - t1), fill=(255, 255, 0)); s.paste(p, ((i % 4) * w, (i // 4) * ht))
    s.save(sys.argv[1], quality=90); print(len(k), "pictures, 0 = in the bag")
