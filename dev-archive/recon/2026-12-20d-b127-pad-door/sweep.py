"""sweep.py x0 x1 secs [z=-0.3] [y=1.3]: the robot's right hand moves sideways (tracking x, metres) from x0 to x1 in secs,
holds 1 s, comes back slowly; prints the flower shop leaves' angles before and after and the mod's doorpush lines."""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hand as H
ue = H.ue
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
def moves():
    out = {}
    for o in ue.get("/api/explorer/objects_by_class?className=/Script/SHProto.SHDoorMovementBaseComponent&limit=50")["results"]:
        if "FlowerShop" in o["fullName"]:
            out[o["fullName"].split(".")[-1]] = (ue.call(o["address"], "GetCurrentDoorAngle").get("result"), ue.call(o["address"], "IsDoorFrozen").get("result"))
    return out
x0, x1, secs = float(sys.argv[1]), float(sys.argv[2]), float(sys.argv[3])
z = float(sys.argv[4]) if len(sys.argv) > 4 else -0.3
y = float(sys.argv[5]) if len(sys.argv) > 5 else 1.3
pos = os.path.getsize(LOG)
print("before (angle, frozen):", moves())
H.hold([x0, y, z], H.REST_L, 1.0)
n = max(2, int(secs / 0.02))
for i in range(n + 1):
    x = x0 + (x1 - x0) * i / n
    H.hold([x, y, z], H.REST_L, secs / n)
H.hold([x1, y, z], H.REST_L, 1.0)
print("at the far end:", moves())
for i in range(101):
    H.hold([x1 + (x0 - x1) * i / 100, y, z], H.REST_L, 0.03)
time.sleep(1.5)
print("after:", moves())
with open(LOG, "rb") as f: f.seek(pos); tail = f.read().decode(errors="ignore")
for l in tail.splitlines():
    if "doorpush" in l or "padbox" in l or "padhold" in l: print(l[l.find("[sh2vr]"):])
