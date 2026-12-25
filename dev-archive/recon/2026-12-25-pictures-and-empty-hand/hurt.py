"""hurt.py <points>|heal|health -- hurts or heals James with the game's own ReceiveDamage / ReceiveHeal (SH2-036, the red edge).
2026-12-25. A hit without a source (Object = none) is ignored by the game: James himself is named. Test runs only, a throwaway save. Do not run it with --help."""
import json, sys, urllib.request
B = "http://127.0.0.1:8899/api/"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=8))


def call(a, n, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=8)).get("result")


import urllib.parse
h = get("explorer/field", address=get("player")["pawn"]["address"], fieldName="Health")["value"]["address"]
w = sys.argv[1]
if w == "heal": call(h, "ReceiveHeal", {"InHealValue": 100.0, "Object": get("player")["pawn"]["address"]})
elif w != "health": call(h, "ReceiveDamage", {"DamageValue": float(w), "Object": get("player")["pawn"]["address"], "bRequireCriticalnjuryState": False})
print("health", call(h, "GetHealthValue"), "state", call(h, "GetHealthState"))
