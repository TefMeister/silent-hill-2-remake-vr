"""modewatch.py <seconds> -- what the game thinks James is doing, read ten times a second through the connector (port 8899):
one line at the start and at every change, with the clock time (2026-12-23, the refused holster draws of SH2-103).
Four values: the combat component's GetCombatInputMode (0 = free, 12 = aiming, 14 = RELOADING, the names below), the
name of the animation playing on James's body, the weapon the game says is in his hand, and whether the pieces of our
own guns are switched on (one letter per gun actor and its number's last four digits: V = seen, h = switched off; the
sawn-off that turned invisible, 2026-12-23). Read-only. Run it beside play.py. Do not run it with --help."""
import datetime, json, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"
MODES = ["None", "AnyAllowOverride", "EquipWeapon", "UnequipWeapon", "ChangeWeapon", "ReceiveDamage", "6", "7", "8", "ReceiveStunDamage", "MeleeAttack",
         "MeleeAttackComboReady", "RangedAim", "RangedFire", "RangedReload", "Dodge", "SynchedAction", "Struggle", "FallToFloor", "UseItem", "QuickTurn"]


def get(path, **q):
    return json.load(urllib.request.urlopen(B + path + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=5))


def call(addr, name, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": addr, "methodName": name, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=5)).get("result")


def val(r):
    return r.get("value", r) if isinstance(r, dict) else r


combat = [x["address"] for x in get("explorer/objects_by_class", className="/Script/SHProto.SHCharacterPlayCombatComponent")["results"]
          if "Default__" not in x["fullName"] and "PersistentLevel" in x["fullName"]][-1]
pawn = get("player")["pawn"]["address"]
mesh = get("explorer/field", address=pawn, fieldName="Mesh")
mesh = mesh.get("value", mesh)
mesh = mesh.get("address", mesh) if isinstance(mesh, dict) else mesh
anim = val(call(mesh, "GetAnimInstance"))
anim = anim.get("address", anim) if isinstance(anim, dict) else anim
def objects(cls, word="PersistentLevel"):
    return [x for x in get("explorer/objects_by_class", className=cls)["results"] if "Default__" not in x["fullName"] and word in x["fullName"]]


try:
    manager = objects("/Script/SHProto.SHWeaponManageCmbSubcomp", "SHCharacterPlay")[-1]["address"]
except Exception:
    manager = None
pieces = {}
for c in objects("/Script/ProceduralMeshComponent.ProceduralMeshComponent"):
    owner = c["fullName"].rsplit(".", 1)[0].rsplit(".", 1)[-1]
    if owner.startswith("Weapon"):
        pieces.setdefault(owner.replace("Weapon", "").split("_")[0] + owner[-4:], c["address"])   # the first piece speaks for its gun


def seen():
    out = []
    for k, a in pieces.items():
        try: out.append(k + ("=V" if val(call(a, "IsVisible")) else "=h"))
        except Exception: out.append(k + "=gone")
    return " ".join(out)


last, end = None, time.time() + float(sys.argv[1])
while time.time() < end:
    try:
        m = val(call(combat, "GetCombatInputMode"))
        a = val(call(anim, "GetCurrentActiveMontage"))
        a = a.get("name") or a.get("fullName", "?").split(".")[-1] if isinstance(a, dict) else "-"
        w = val(call(manager, "GetEquippedWeaponName")) if manager else "?"
        w = w.get("name", w) if isinstance(w, dict) else w
        now = (m, a, w, seen())
        if now != last:
            print(datetime.datetime.now().strftime("%H:%M:%S.%f")[:12], "mode %s %s | body animation: %s | in hand: %s | %s" % (m, MODES[m] if isinstance(m, int) and m < len(MODES) else "", a, w, now[3]), flush=True)
            last = now
    except Exception as e:
        print("read failed:", e, flush=True); time.sleep(0.5)
    time.sleep(0.1)
