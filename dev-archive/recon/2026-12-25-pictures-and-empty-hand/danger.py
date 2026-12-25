"""danger.py on|never|normal|watch [seconds] -- the game's "in danger" state, which makes it draw the last used weapon by itself
(SH2-117 / SH2-118, 2026-12-25). It lives in EnemiesManagementSettings_DA: in danger InDangerOnDelaySeconds after an enemy
is in sight (within EnemyInSightClampRadius cm, in front) or heard (the loudness meter over RequiredLoudnessMeterRtpcValue),
over InDangerOffCooldownSeconds after the last of it. `on` = an enemy anywhere on the map counts; `never` = none does;
`normal` = the game's own numbers (1.0, 12.5, 800, 0.75, -45). watch = one line at every change of pose / mode / weapon.
In memory only, gone with the game. Do not run it with --help."""
import datetime, json, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"
NUMBERS = {"normal": (1.0, 12.5, 800.0, 0.75, -45.0), "on": (0.0, 12.5, 1e6, -1.0, -1000.0), "never": (1e9, 0.0, 0.0, 1.0, 1e6)}
FIELDS = ("InDangerOnDelaySeconds", "InDangerOffCooldownSeconds", "EnemyInSightClampRadius", "EnemyInSightMinDirectionDotProduct", "RequiredLoudnessMeterRtpcValue")
POSES = {0: "none", 1: "normal"}


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=5))


def post(p, d):
    r = urllib.request.Request(B + p, data=json.dumps(d).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=5))


def call(a, n):
    v = post("explorer/method", {"address": a, "methodName": n, "args": {}}).get("result")
    v = v.get("value", v) if isinstance(v, dict) else v
    return v.get("name", v) if isinstance(v, dict) else v


def one(cls, word): return [x["address"] for x in get("explorer/objects_by_class", className=cls)["results"] if "Default__" not in x["fullName"] and word in x["fullName"]][-1]


asset = one("/Script/SHProto.SHEnemiesManageCmbSubcompSettings", "EnemiesManagementSettings_DA")
word = sys.argv[1]
if word in NUMBERS:
    for f, v in zip(FIELDS, NUMBERS[word]): post("explorer/field", {"address": asset, "fieldName": f, "value": v})
    print(word + ":", [get("explorer/field", address=asset, fieldName=f).get("value") for f in FIELDS])
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 0
combat, manager = one("/Script/SHProto.SHCharacterPlayCombatComponent", "PersistentLevel"), one("/Script/SHProto.SHWeaponManageCmbSubcomp", "SHCharacterPlay")
last, end = None, time.time() + secs
while time.time() < end:
    p, m, w = call(combat, "GetCombatPose"), call(combat, "GetCombatInputMode"), call(manager, "GetEquippedWeaponName")
    if (p, m, w) != last: last = (p, m, w); print(datetime.datetime.now().strftime("%H:%M:%S.%f")[:12], "pose", p, POSES.get(p, ""), "| mode", m, "| in hand", w, flush=True)
    time.sleep(0.05)
