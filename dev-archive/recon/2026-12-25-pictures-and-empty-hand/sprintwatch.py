"""sprintwatch.py <seconds> -- the game's own words on running: IsSprinting, IsSprintBlocked, GetMaxSpeed and James's speed, one line at every
change (SH2-037, 2026-12-25)."""
import json, math, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"
def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=15))
def call(a, n, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    try: return json.load(urllib.request.urlopen(r, timeout=8)).get("result")
    except Exception: return "ERR"
pawn = get("player")["pawn"]["address"]
mv = [x["address"] for x in get("explorer/objects_by_class", className="/Script/SHProto.SHCharacterPlayMovementComponent")["results"] if "Default__" not in x["fullName"]][-1]
end, last = time.time() + float(sys.argv[1]), None
while time.time() < end:
    v = call(pawn, "GetVelocity") or {}
    sp = math.hypot(v.get("x", 0), v.get("y", 0)) if isinstance(v, dict) else -1
    now = (call(mv, "IsSprinting"), call(mv, "IsSprintBlocked"), round(call(mv, "GetMaxSpeed") or 0), int(sp / 20) * 20)
    if now != last: last = now; print(time.strftime("%H:%M:%S"), "sprinting %s, blocked %s, top speed %d, going about %d cm/s" % now, flush=True)
    time.sleep(0.05)
