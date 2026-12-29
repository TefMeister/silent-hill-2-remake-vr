"""take.py [key=e | pad] : James at the desk looks at the gun and presses the game's own take key; what he owns before and after, step by step. [SH2-149 step 6]"""
import os, sys, time, mq, trial as t
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-09d-b065-load-screen"))
import pressrun as p
j = mq.james(); bag = mq.field(j, "Items")["address"]
def own(): return {r: mq.call(bag, "GetItemCount", {"ItemDataRowName": r}) for r in ("Pistol", "HandgunAmmo", "Syringe")}
m = t.mark(); print("before", own()); key = sys.argv[1] if len(sys.argv) > 1 else "e"
if key == "pad":      # the pad's A through the connector: the button a VR player's right A becomes
    import json, urllib.request
    urllib.request.urlopen(urllib.request.Request(mq.B + "input/gamepad", data=json.dumps({"buttons": {"a": True}, "duration": 0.3}).encode(), headers={"Content-Type": "application/json"}), timeout=8)
else: p.key(key, 0.2)
last = None
for i in range(40):
    now = own()
    if now != last: print("%4.1f s" % (i * 0.25), now); last = now
    if now["Pistol"] and i > 4: break
    time.sleep(0.25)
time.sleep(1.0)
for l in t.since(m): print(l[:300])
