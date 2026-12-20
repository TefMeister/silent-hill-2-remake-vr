"""padrun.py MINUTES: the pad box run [SH2-062]. James back on the open street; a 3 s connector stick command every
60 s (the case that raised the box ~once per command on 2026-12-11), the game's pause state and the box's visibility
checked between, and every padhold/padbox line of the mod collected. Prints a summary at the end."""
import os, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-03b-graded-bar"))
import ue
LOG = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping/log.txt")
mins = float(sys.argv[1]); t0 = time.time(); pos = os.path.getsize(LOG)
gs = ue.get("/api/explorer/search?query=Default__GameplayStatics&limit=1")["results"][0]["address"]
def paused():
    try: return bool(ue.call(gs, "IsGamePaused", {"WorldContextObject": ue.pawn()}).get("result"))
    except Exception: return None
def box():
    try:
        for o in ue.get("/api/explorer/objects_by_class?className=/Script/GameBase.LostPadWidget&limit=10")["results"]:
            if "Default__" not in o["fullName"] and ue.call(o["address"], "IsVisible").get("result"): return True
    except Exception: return None
    return False
ue.setloc(ue.pawn(), 3243, 47233, 107)
k = 0; seen_paused = 0; seen_box = 0
while time.time() - t0 < mins * 60:
    k += 1
    ue.post("/api/input/gamepad", {"leftStick": {"x": 0, "y": 0.4 if k % 2 else -0.4}, "duration": 3.0})
    for _ in range(6):
        time.sleep(10)
        p, b = paused(), box()
        if p: seen_paused += 1
        if b: seen_box += 1
        if p or b: print("%5.0f s  paused %s  box %s" % (time.time() - t0, p, b), flush=True)
with open(LOG, "rb") as f: f.seek(pos); tail = f.read().decode(errors="ignore")
lines = [l[l.find("[sh2vr]"):] for l in tail.splitlines() if "padhold:" in l or "padbox:" in l]
for l in lines[-40:]: print(l)
print("SUMMARY: %d stick commands in %.0f min; checks paused %d, box up %d; mod lines: hold %d, box up %d" % (
    k, (time.time() - t0) / 60, seen_paused, seen_box, sum("held as connected" in l for l in lines), sum("is UP" in l for l in lines)), flush=True)
