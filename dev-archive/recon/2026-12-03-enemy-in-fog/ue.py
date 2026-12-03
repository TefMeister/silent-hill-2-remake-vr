"""ue.py: small helpers for the UEVR connector (port 8899)"""
import json, sys, urllib.request, urllib.parse
B = "http://127.0.0.1:8899"
def get(u):
    return json.load(urllib.request.urlopen(B + u, timeout=15))
def post(u, b):
    r = urllib.request.Request(B + u, data=json.dumps(b).encode(), headers={"Content-Type": "application/json"})
    try: return json.load(urllib.request.urlopen(r, timeout=15))
    except urllib.error.HTTPError as e: return {"error": e.read().decode(errors="ignore")[:300]}
def call(addr, name, args=None):
    b = {"address": addr, "methodName": name}
    if args is not None: b["args"] = args
    return post("/api/explorer/method", b)
def field(addr, name):
    return get("/api/explorer/field?address=%s&fieldName=%s" % (addr, name))
def loc(addr):
    r = call(addr, "K2_GetActorLocation").get("result") or {}
    return (r.get("x"), r.get("y"), r.get("z"))
def setloc(addr, x, y, z):
    return call(addr, "K2_SetActorLocation", {"NewLocation": {"X": x, "Y": y, "Z": z}, "bSweep": False, "bTeleport": True}).get("result")
def pawn(): return get("/api/player")["pawn"]["address"]
if __name__ == "__main__":
    a = sys.argv[1:]
    if a[0] == "loc": print(loc(a[1]))
    elif a[0] == "setloc": print(setloc(a[1], float(a[2]), float(a[3]), float(a[4])))
    elif a[0] == "call": print(json.dumps(call(a[1], a[2], json.loads(a[3]) if len(a) > 3 else None))[:1500])
    elif a[0] == "field": print(json.dumps(field(a[1], a[2]))[:1500])
