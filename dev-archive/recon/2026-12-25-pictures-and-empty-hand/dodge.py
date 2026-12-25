"""dodge.py [n] -- does James still dodge with an empty hand while the mod keeps him "not in danger" (SH2-117, 2026-12-25)?
Presses the game's B with the stick pushed, n (3) times under each of two states: the mod's switch as it is, and the game left to
decide with danger forced on by danger.py. Prints the input mode (15 = Dodge), the pose and how far James went. No --help."""
import math, runpy, sys, time, json, urllib.request
sys_argv, sys.argv = sys.argv, ["realenemy.py", "none"]
import os
m = runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), "realenemy.py")); sys.argv = sys_argv
call, en, co, ja, wm = m["call"], m["enemies"], m["combat"], m["james"], m["manager"]


def pad(body):
    r = urllib.request.Request("http://127.0.0.1:8899/api/input/gamepad", data=json.dumps(body).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=5))


def once(name, before=None):
    if before: before()
    a = call(ja, "K2_GetActorLocation"); t = time.time(); seen = set(); pad({"buttons": {"b": True}, "leftStick": {"x": 0, "y": -1.0}, "duration": 0.2}); print(name, end=" ")
    while time.time() - t < 1.6: seen.add((call(co, "GetCombatInputMode"), call(co, "GetCombatPose")))
    b = call(ja, "K2_GetActorLocation"); print("| modes, poses:", sorted(seen, key=str), "| moved %.0f cm" % math.hypot(a["x"] - b["x"], a["y"] - b["y"]), "| in hand", call(wm, "GetEquippedWeaponName"), flush=True)
    time.sleep(1.5)


for i in range(int(sys.argv[1]) if len(sys.argv) > 1 else 3):
    once("mod's switch      ")
    once("the game decides  ", lambda: (call(en, "EnableInDangerModeOverride", {"Override": True, "Value": True})))
    call(en, "EnableInDangerModeOverride", {"Override": True, "Value": False})
