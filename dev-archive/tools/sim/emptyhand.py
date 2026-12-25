"""emptyhand.py <seconds> [again] -- does the game draw a weapon by itself? (2026-12-25, SH2-118 / SH2-117.) Puts away what
the game says is in the hand, through the connector (port 8899), then reads ten times a second what the game does: one line
at every change of the combat state, the weapon in the hand, the enemies in play and which program window is in front.
`again` puts a weapon that came by itself away again, to see how often and how soon it returns. No input is sent.
Read this header; do not run it with --help."""
import ctypes, datetime, json, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"


def get(path, **q):
    return json.load(urllib.request.urlopen(B + path + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=5))


def call(addr, name, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": addr, "methodName": name, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    v = json.load(urllib.request.urlopen(r, timeout=5)).get("result")
    v = v.get("value", v) if isinstance(v, dict) else v
    return v.get("name", v) if isinstance(v, dict) else v


def objects(cls, word):
    return [x["address"] for x in get("explorer/objects_by_class", className=cls)["results"] if "Default__" not in x["fullName"] and word in x["fullName"]]


def front():
    w = ctypes.create_unicode_buffer(80); u = ctypes.windll.user32
    u.GetWindowTextW(u.GetForegroundWindow(), w, 80)
    return "the game" if "SILENT" in w.value.upper() or "SHProto" in w.value else "another window"


def say(*a):
    print(datetime.datetime.now().strftime("%H:%M:%S.%f")[:12], *a, flush=True)


manager = objects("/Script/SHProto.SHWeaponManageCmbSubcomp", "SHCharacterPlay")[-1]
combat = objects("/Script/SHProto.SHCharacterPlayCombatComponent", "PersistentLevel")[-1]
secs, again = float(sys.argv[1]), "again" in sys.argv[2:]
had = call(manager, "GetEquippedWeaponName")
if had != "None":
    say("put away the", had, "->", call(manager, "RequestUnequipWeapon", {"Instant": True}))
last, gone, end, n = None, time.time(), time.time() + secs, 0
while time.time() < end:
    time.sleep(0.1)
    try:
        now = (call(combat, "GetCombatInputMode"), call(manager, "GetEquippedWeaponName"), front())
    except Exception as e:
        say("read failed:", e); time.sleep(0.5); continue
    if now != last:
        say("state %s | in hand: %s | in front: %s | %.1f s since the hand was emptied" % (*now, time.time() - gone)); last = now
    if again and now[1] != "None" and time.time() - gone > 1.0 and now[0] == 0:
        n += 1; say("it came by itself, number", n, "-> away again:", call(manager, "RequestUnequipWeapon", {"Instant": True})); gone = time.time()
say("came by itself %d time(s) in %.0f s" % (n, secs))
