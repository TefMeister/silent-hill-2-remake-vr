"""slot.py: the gun the game has in its slot now: name, address, the address of its rounds (+0xBB4, settings.h) and how many. Read-only."""
import json, urllib.request, urllib.parse
B = "http://127.0.0.1:8899/api/explorer/"
get = lambda p, **q: json.load(urllib.request.urlopen(B + p + "?" + urllib.parse.urlencode(q), timeout=10))
m = [x for x in get("objects_by_class", className="/Script/SHProto.SHWeaponManageCmbSubcomp")["results"] if "SHCharacterPlay" in x["fullName"] and "Default__" not in x["fullName"]][-1]["address"]
v = get("field", address=m, fieldName="EquippedWeapon")["value"]
if not isinstance(v, dict) or not v.get("address"): raise SystemExit("the slot is empty: %s" % v)
a = int(v["address"], 16)
print(v["fullName"].split(".")[-1], hex(a), "rounds at", hex(a + 0xBB4))
