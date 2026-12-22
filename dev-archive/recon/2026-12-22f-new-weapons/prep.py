"""prep.py [dilation=0.03]: for unattended tests on a save with enemies (first-encounter-autosave-a kills James in 40 s).
Waits for the connector and an enemy character, slows every enemy to a near stop (CustomTimeDilation; it still takes
hits and its body still follows a move), and gives James the pistol and 30 handgun rounds through the game's own
CollectItem (that save has no pistol; the revolver's draw goes through the pistol). Throwaway saves only."""
import json, sys, time, urllib.request, urllib.parse

B = "http://127.0.0.1:8899/api/explorer/"
slow = float(sys.argv[1]) if len(sys.argv) > 1 and sys.argv[1] != "nopistol" else 0.03   # the word nopistol anywhere: slow the enemies only


def get(p, **k):
    return json.load(urllib.request.urlopen(B + p + "?" + urllib.parse.urlencode(k), timeout=10))


def post(p, body):
    return json.load(urllib.request.urlopen(urllib.request.Request(B + p, data=json.dumps(body).encode(), headers={"Content-Type": "application/json"}), timeout=10))


for i in range(400):
    try:
        ch = [r for r in get("objects_by_class", className="/Script/Engine.Character", limit=80)["results"] if "Default__" not in r["fullName"]]
        en = [r for r in ch if "SHCharacterPlay" not in r["className"]]
        if en and len(ch) > len(en):
            for e in en:
                post("field", {"address": e["address"], "fieldName": "CustomTimeDilation", "value": slow})
                print("slowed", e["className"], e["address"], flush=True)
            items = [r for r in get("objects_by_class", className="/Script/SHProto.SHCharacterPlayItemsComponent")["results"] if "Default__" not in r["fullName"]][0]["address"]
            if "nopistol" in sys.argv:
                print("no pistol given (asked)", flush=True); break
            for row, n in (("Pistol", 1), ("HandgunAmmo", 30)):
                post("method", {"address": items, "methodName": "CollectItem", "args": {"ItemDataRowName": row, "ItemQuantity": n, "AddNewItemFlag": False}})
            print("given: Pistol, 30 HandgunAmmo", flush=True)
            break
    except Exception:
        pass
    time.sleep(0.5)
else:
    print("no enemy came in 200 s")
