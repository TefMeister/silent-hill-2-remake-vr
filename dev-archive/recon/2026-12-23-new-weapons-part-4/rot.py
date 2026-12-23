"""rot.py: James's turn (the pawn's rotation) through the connector: before and after a shot it must read the same."""
import json, urllib.request
B = "http://127.0.0.1:8899/api/"
d = json.load(urllib.request.urlopen(B + "player", timeout=5))
req = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": d["pawn"]["address"], "methodName": "K2_GetActorRotation", "args": {}}).encode(), headers={"Content-Type": "application/json"})
print("James:", json.dumps(json.load(urllib.request.urlopen(req, timeout=5)))[:110])
