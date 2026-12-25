"""tosavespot.py -- James put on the spot of the prison gun room's save point, facing it: there A opens the save menu (2026-12-25).
The place is the one he stands on after a fresh load of `prison-armory-all-weapons`; an automatic save made later loads him elsewhere."""
import json, sys, urllib.request
B = "http://127.0.0.1:8899/api/"
def get(p): return json.load(urllib.request.urlopen(B + p, timeout=10))
def call(a, n, args):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args}).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=10))
yaw = float(sys.argv[1]) if len(sys.argv) > 1 else 0.0
p = get("player"); pawn, pc = p["pawn"]["address"], p["controller"]["address"]
print(call(pawn, "K2_SetActorLocation", {"NewLocation": {"X": -54356.0, "Y": 40897.0, "Z": -18145.0}, "bSweep": False, "bTeleport": True}))
print(call(pc, "SetControlRotation", {"NewRotation": {"Pitch": 0.0, "Yaw": yaw, "Roll": 0.0}})); print(call(pawn, "K2_SetActorRotation", {"NewRotation": {"Pitch": 0.0, "Yaw": yaw, "Roll": 0.0}, "bTeleportPhysics": True}))
