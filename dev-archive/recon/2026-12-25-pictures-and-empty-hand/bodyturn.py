"""bodyturn.py [seconds] -- how far James's body (the line through our arms' shoulders) is turned away from where the controllers' tracking space
looks (the game's view), and how far each hand bone is from its controller; one line at every change (SH2-104, 2026-12-25)."""
import json, math, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"
def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=15))
def call(a, n, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    try: return json.load(urllib.request.urlopen(r, timeout=8)).get("result")
    except Exception: return None
def objs(c): return [x["address"] for x in get("explorer/objects_by_class", className=c)["results"] if "Default__" not in x["fullName"]]
def v(d): return (d["x"], d["y"], d["z"])
arms = [a for a in objs("/Script/Engine.PoseableMeshComponent") if call(a, "GetBoneLocationByName", {"BoneName": "upperarm_r_bn", "BoneSpace": 0})]
ctrl = objs("/Script/HeadMountedDisplay.MotionControllerComponent"); pawn = get("player")["pawn"]["address"]; pc = get("player")["controller"]["address"]
end, last = time.time() + (float(sys.argv[1]) if len(sys.argv) > 1 else 0.1), None
while True:
    r, l, hr, hl = (v(call(arms[-1], "GetBoneLocationByName", {"BoneName": b, "BoneSpace": 0})) for b in ("upperarm_r_bn", "upperarm_l_bn", "hand_r_bn", "hand_l_bn"))
    body = math.degrees(math.atan2(-(r[0] - l[0]), r[1] - l[1]))
    c = [v(call(a, "K2_GetComponentLocation")) for a in ctrl]
    now = (round(body), round((call(pawn, "K2_GetActorRotation") or {}).get("yaw", 0)), round((call(pc, "GetControlRotation") or {}).get("yaw", 0)),
           round(min(math.dist(hr, x) for x in c)), round(min(math.dist(hl, x) for x in c)))
    if now != last: last = now; print(time.strftime("%H:%M:%S"), "shoulders face %d, James %d, the view's yaw %d | right hand %d cm from its controller, left %d cm" % now, flush=True)
    if time.time() > end: break
    time.sleep(0.1)
