"""inhand.py <seconds> -- what the weapon manager holds, one line at every change: the actor, its name, whether the engine still counts it
as living (KismetSystemLibrary.IsValid) (SH2-114, 2026-12-25). Do not run it with --help."""
import json, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=8))


def call(a, n, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    try: return json.load(urllib.request.urlopen(r, timeout=8)).get("result")
    except Exception: return "ERR"


wm = [x for x in get("explorer/objects_by_class", className="/Script/SHProto.SHWeaponManageCmbSubcomp")["results"] if "Default__" not in x["fullName"]][-1]["address"]
k = get("explorer/search", query="Default__KismetSystemLibrary", limit=2)["results"][0]["address"]
end, last = time.time() + float(sys.argv[1]), None
while time.time() < end:
    v = get("explorer/field", address=wm, fieldName="EquippedWeapon")["value"]
    now = (v["fullName"].split(".")[-1], call(wm, "GetEquippedWeaponName"), "living" if call(k, "IsValid", {"Object": v["address"]}) else "DEAD", "asked itself: destroyed=%s" % call(v["address"], "IsActorBeingDestroyed")) if v else "empty"
    if now != last: last = now; print(time.strftime("%H:%M:%S"), now, flush=True)
    time.sleep(0.1)
