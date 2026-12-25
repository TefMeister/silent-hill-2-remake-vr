"""countercolour.py -- every ammo read-out alive (the HUD's own, our copy on the gun): its two numbers and their colour (SH2-041, 2026-12-25)."""
import json, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"
def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=15))
def call(a, n, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    try: return json.load(urllib.request.urlopen(r, timeout=8)).get("result")
    except Exception: return "ERR"
def field(a, n):
    try: return get("explorer/field", address=a, fieldName=n).get("value")
    except Exception: return "ERR"
for w in get("explorer/objects_by_class", className="/Script/SHProto.SHGameplayRangedWeaponDetailsWidget")["results"]:
    if "/Engine/Transient" not in w["fullName"]: continue
    print("HUD's own" if "WidgetTree" in w["fullName"] else "on the gun", end=": ")
    for n in ("NotificationText_CurrentAmmo", "NotificationText_InventoryAmmo"):
        t = field(w["address"], n)
        if isinstance(t, dict) and t.get("address"): print(n[17:], repr(call(t["address"], "GetText")), "colour", json.dumps(field(t["address"], "ColorAndOpacity"))[:170], end=" | ")
    print()
