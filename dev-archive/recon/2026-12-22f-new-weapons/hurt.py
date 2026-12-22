"""hurt.py [shots=3] [metres=2.0]: step 2 of SH2-107 on the pretend headset. With the revolver drawn (ng.sh draw), puts the
nearest enemy character on the gun's own line of fire (the weapon's GetStartTraceLoc + GetPerfectShootVector, read
through the UEVR connector), fires the revolver through the probe's `fire`, and prints the enemy's health-like numbers
before and after each shot. Moving the enemy is a test trick: the write-up says so."""
import json, os, sys, time, urllib.request, urllib.parse

B = "http://127.0.0.1:8899/api/explorer/"
PROFILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")


def get(path, **kw):
    with urllib.request.urlopen(B + path + "?" + urllib.parse.urlencode(kw), timeout=10) as r:
        return json.load(r)


def call(addr, name, args=None):
    body = {"address": addr, "methodName": name}
    if args is not None:
        body["args"] = args
    req = urllib.request.Request(B + "method", data=json.dumps(body).encode(), headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=10) as r:
        return json.load(r)


def field(addr, name):
    v = get("field", address=addr, fieldName=name)
    return v.get("value", v)


def vec(v):
    v = v.get("result", v)
    return [v.get("x", v.get("X")), v.get("y", v.get("Y")), v.get("z", v.get("Z"))]


def health(enemy):
    out = {}
    try:
        h = field(enemy, "healthComponent")["address"]
        out["health"] = field(h, "_Health")
        out["max"] = field(h, "_MaxHealth")
    except Exception as ex:
        out["health"] = "? (%s)" % ex
    try:
        lh = field(enemy, "LastHitBy")
        out["last hit by"] = lh.get("className") if isinstance(lh, dict) else lh
    except Exception:
        pass
    return out


shots = int(sys.argv[1]) if len(sys.argv) > 1 else 3
metres = float(sys.argv[2]) if len(sys.argv) > 2 else 2.0
DROP = float(sys.argv[3]) if len(sys.argv) > 3 else 0.0   # cm the enemy's middle is put below the line
chars = [r for r in get("objects_by_class", className="/Script/Engine.Character", limit=80)["results"] if "Default__" not in r["fullName"]]
pawn = next(r for r in chars if "SHCharacterPlay" in r["className"])
enemies = [r for r in chars if r is not pawn]
if not enemies:
    sys.exit("no enemy character alive")
wm = get("objects_by_class", className="/Script/SHProto.SHWeaponManageCmbSubcomp")["results"][0]["address"]
gun = field(wm, "EquippedWeapon")
if not isinstance(gun, dict) or not gun.get("address"):
    sys.exit("no weapon in hand: ng.sh draw first")
gun = gun["address"]
start, aim = vec(call(gun, "GetStartTraceLoc")), vec(call(gun, "GetPerfectShootVector"))
print("the gun's line: from %s along %s" % ([round(x) for x in start], [round(x, 2) for x in aim]))
e = enemies[0]
print("enemy:", e["className"], e["fullName"].split(".")[-1])
print("before:", health(e["address"]))
for n in range(shots):
    start, aim = vec(call(gun, "GetStartTraceLoc")), vec(call(gun, "GetPerfectShootVector"))
    at = [start[i] + aim[i] * metres * 100.0 for i in range(3)]
    at[2] -= DROP
    try:
        call(e["address"], "K2_SetActorLocation", {"NewLocation": {"X": at[0], "Y": at[1], "Z": at[2]}, "bSweep": False, "bTeleport": True})
    except Exception as ex:
        print("could not move the enemy:", ex)
    time.sleep(0.15)
    if len(sys.argv) > 4 and sys.argv[4] == "rt":   # the headset's trigger instead of the probe's fire: works for the game's own guns too
        import subprocess
        subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "sim", "press.py"), "rt", "0.3"], capture_output=True)
    else:
        open(os.path.join(PROFILE, "sh2vr_newgun.txt"), "w").write("fire %d\n" % n)
    time.sleep(1.2)
    print("after shot %d:" % (n + 1), health(e["address"]))
