"""realenemy.py put [metres] | watch <secs> | override <on|off|free> | god -- a REAL enemy near James, and what it does to an empty hand
(SH2-117, 2026-12-25). put = the nearest mannequin spawner's figure, woken, that many metres (3) ahead of him; watch = one line
at every change of danger / aggro / pose / mode / weapon; override = the game's own EnableInDangerModeOverride (off = never in
danger, on = always, free = the game decides); god = James's own god mode, a toggle. Throwaway save only. No --help."""
import datetime, json, math, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=8))


def call(a, n, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    try: v = json.load(urllib.request.urlopen(r, timeout=6)).get("result")
    except Exception as e: return "ERR " + str(e)
    v = v.get("value", v) if isinstance(v, dict) and "value" in v else v
    return v


def of(cls, word, limit=200): return [x for x in get("explorer/objects_by_class", className=cls, limit=limit)["results"] if "Default__" not in x["fullName"] and word in x["fullName"]]


james = get("player")["pawn"]["address"]
enemies, combat, manager = (of("/Script/SHProto." + c, "SHCharacterPlay")[-1]["address"] for c in ("SHEnemiesManageCmbSubcomp", "SHCharacterPlayCombatComponent", "SHWeaponManageCmbSubcomp"))
word = sys.argv[1]
if word == "god":
    h = get("explorer/field", address=james, fieldName="Health")["value"]["address"]
    print("god mode toggled:", call(h, "SHDebug_Character_Health_GodMode"))
elif word == "override":
    on, value = {"on": (True, True), "off": (True, False), "free": (False, False)}[sys.argv[2]]
    print("override", sys.argv[2], call(enemies, "EnableInDangerModeOverride", {"Override": on, "Value": value}), "| in danger now:", call(enemies, "IsInDanger"))
elif word == "put":
    far = float(sys.argv[2]) * 100 if len(sys.argv) > 2 else 300.0
    at, turn = call(james, "K2_GetActorLocation"), call(james, "K2_GetActorRotation")
    yaw = math.radians(turn.get("yaw", turn.get("y", 0.0)))
    near = sorted((x for x in of("/Script/Mai.MaiSpawner", "Mannequin_SP_FW")), key=lambda x: sum((call(x["address"], "K2_GetActorLocation")[k] - at[k]) ** 2 for k in "xyz"))[0]["address"]
    e = call(near, "GetSpawnedActor")
    if not isinstance(e, dict) or not e.get("address"): call(near, "Spawn"); time.sleep(0.5); e = call(near, "GetSpawnedActor")
    print("figure:", e.get("className"), e.get("address")); e = e["address"]
    c = call(e, "GetController")
    call(e, "SetActorHiddenInGame", {"bNewHidden": False}); call(e, "SetActorTickEnabled", {"bEnabled": True}); call(e, "SetActorEnableCollision", {"bNewActorEnableCollision": True})
    to = {"x": at["x"] + far * math.cos(yaw), "y": at["y"] + far * math.sin(yaw), "z": at["z"] + 10}
    print("moved:", call(e, "K2_SetActorLocation", {"NewLocation": to, "bSweep": False, "bTeleport": True}), to)
    call(e, "EnableActor", {}); print("mind on:", call(c["address"], "EnableBehaviorTree") if isinstance(c, dict) else c)
elif word == "watch":
    last, end = None, time.time() + float(sys.argv[2])
    while time.time() < end:
        now = tuple(call(o, n) for o, n in ((enemies, "IsInDanger"), (enemies, "HasAnyEnemyAggro"), (combat, "GetCombatPose"), (combat, "GetCombatInputMode"), (manager, "GetEquippedWeaponName")))
        now = tuple(v.get("name", v) if isinstance(v, dict) else v for v in now)
        if now != last: last = now; print(datetime.datetime.now().strftime("%H:%M:%S.%f")[:12], "danger %s | after him %s | pose %s | mode %s | in hand %s" % now, flush=True)
        time.sleep(0.05)
