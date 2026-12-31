"""takelook.py [times=1] : on the pretend headset, no mannequin: James at the desk, looks at the placed gun, A; every heldover / holsters / ammo / rack line until 4 s after it is in the bag. [SH2-206]
Run from ../2026-12-29d-wakes-gun-saves (its helpers). `reset` lays a new gun only when James owns none: load the save again for a second go (`dies.py`, or CONTINUE)."""
import os, subprocess, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-29d-wakes-gun-saves"))
import mq, trial as t, aimmap as am
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-29d-wakes-gun-saves"))
GUN = (-10045.0, 30692.0, 92.0)
j = mq.james(); bag = mq.field(j, "Items")["address"]
own = lambda: mq.call(bag, "GetItemCount", {"ItemDataRowName": "Pistol"})
if "again" in sys.argv: print("the pistol out of the bag:", mq.call(bag, "RemoveItem", {"ItemDataRowName": "Pistol", "ItemQuantity": 1, "RemoveNewItemFlag": False}), own())
if "empty" in sys.argv or "plank" in sys.argv:
    cb = mq.field(j, "Combat")["address"]; wm = [x["address"] for x in mq.of("/Script/SHProto.SHWeaponManageCmbSubcomp") if "SHCharacterPlay_BP_C_" in x["fullName"]]
    for a in wm:
        if "empty" in sys.argv: print("hand emptied:", mq.call(a, "RequestUnequipWeapon", {"bInstant": True}))
        else: print("plank drawn:", mq.call(a, "RequestEquipWeapon", {"WeaponRowName": "WoodenPlank", "bInstant": True}))
    time.sleep(1.2); print("in the hand now:", [mq.call(a, "GetEquippedWeaponName") for a in wm])
print("own list without the mannequin:", bool(t.lists(enemy=False))); m0 = t.mark(); t.cmd("reset"); print((t.wait("PL-002 LIES", 12, m0) or "NOT LAID")[:200])
t.james(-10000.0, 30690.0); time.sleep(0.6); am.aim(*GUN); time.sleep(0.4)
print("owns", own(), "| looked at:", {k: (mq.field(q[2], "State") or {}).get("value") for k, q in am.near().items()})
import json, urllib.request
def key(k): urllib.request.urlopen(urllib.request.Request("http://127.0.0.1:8899/api/input/key", data=json.dumps({"key": k, "eventType": "tap"}).encode(), headers={"Content-Type": "application/json"}), timeout=5).read()
m = t.mark()
if "key" in sys.argv: key("e")   # the game's own take (a keyboard): with VR Bench off the simulator's A does nothing in play
else: subprocess.run([sys.executable, "../../tools/sim/press.py", "a", "0.3"], capture_output=True)   # as Tefa does it: needs `vrbench.py start` before the launch
for _ in range(50):
    if own(): break
    time.sleep(0.1)
time.sleep(4.0)
W = ("pressed:", "PL-002: A at it", "collected pickup", "heldover", "holsters: James", "holsters: the", "ammo: ", "rack: ", "PL-002", "fingers: right")
L = [l for l in t.since(m, "sh2vr]") if any(w in l for w in W)]
last = None
for l in L:
    if "heldover: look" in l:
        k = l.split("look:")[1]
        if k == last: continue
        last = k
    print(l[:260])
print("owns", own(), "(the profile's own list, without the mannequin, stays: trial.lists() takes it away)")
