"""hide-pieces.py: F-555's cure tried directly: every piece of the sawn-off is switched off from outside; the mod must find that within
about a second and switch them on again (log: "were switched off by somebody else"). Changes nothing that stays."""
import json, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/explorer/"
def get(p, **q): return json.load(urllib.request.urlopen(B + p + "?" + urllib.parse.urlencode(q), timeout=5))
def call(a, n, args=None):
    r = urllib.request.Request(B + "method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    v = json.load(urllib.request.urlopen(r, timeout=5)).get("result"); return v.get("value", v) if isinstance(v, dict) else v
ps = [x["address"] for x in get("objects_by_class", className="/Script/ProceduralMeshComponent.ProceduralMeshComponent")["results"] if "WeaponShotgun" in x["fullName"] and "Default__" not in x["fullName"]]
on = lambda: sum(1 for a in ps if call(a, "IsVisible"))
print("pieces", len(ps), "on:", on())
for a in ps: call(a, "SetVisibility", {"bNewVisibility": False, "bPropagateToChildren": False})
t = time.time(); print("switched off by hand, on now:", on())
while time.time() - t < 4 and on() < len(ps): time.sleep(0.05)
print("on again after %.1f s: %d of %d" % (time.time() - t, on(), len(ps)))
