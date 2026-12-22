"""count.py [row=HandgunAmmo]: how many of an item James carries, asked of the game's Items component through the connector."""
import json, sys, urllib.request, urllib.parse
B = "http://127.0.0.1:8899/api/explorer/"
row = sys.argv[1] if len(sys.argv) > 1 else "HandgunAmmo"
r = json.load(urllib.request.urlopen(B + "objects_by_class?" + urllib.parse.urlencode({"className": "/Script/SHProto.SHCharacterPlayItemsComponent"}), timeout=10))
items = [x for x in r["results"] if "Default__" not in x["fullName"]][0]["address"]
req = urllib.request.Request(B + "method", data=json.dumps({"address": items, "methodName": "GetItemCount", "args": {"ItemDataRowName": row}}).encode(), headers={"Content-Type": "application/json"})
print(row, json.load(urllib.request.urlopen(req, timeout=10)))
