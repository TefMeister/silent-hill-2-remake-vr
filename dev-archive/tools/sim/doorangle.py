"""doorangle.py <door actor name> [watch seconds] -- Silent Hill 2 with the connector up: one door's angle, read from the
game (GetCurrentDoorAngle on the door's movement part; 0 closed, about 90 fully open), its leaf's place, and James's.
With a second number it prints the angle five times a second for that long (only when it changes).
Example: doorangle.py SingleDoor_Mist_BP_C_0 8       [ID SH2-233] 2027-01-01
Read this header; do not run it with --help."""
import json, sys, time, urllib.parse, urllib.request

B = "http://127.0.0.1:8899/api/"


def get(p): return json.load(urllib.request.urlopen(B + p, timeout=8))
def post(p, d): return json.load(urllib.request.urlopen(urllib.request.Request(B + p, data=json.dumps(d).encode(), headers={"Content-Type": "application/json"}), timeout=10))
def call(address, method, args=None): return post("explorer/method", {"address": address, "methodName": method, "args": args or {}}).get("result")


def parts(door):
    found = get("explorer/search?query=%s&limit=60" % urllib.parse.quote(door + "."))["results"]
    move = [r for r in found if "DoorMovement" in r["className"]]
    leaf = [r for r in found if r["className"] == "StaticMeshComponent" and not r["fullName"].endswith(".Frame")]
    return move, leaf


def main():
    if len(sys.argv) < 2: sys.exit(__doc__)
    door = sys.argv[1]
    secs = float(sys.argv[2]) if len(sys.argv) > 2 else 0.0
    move, leaf = parts(door)
    if not move: sys.exit("no door movement part found under %s" % door)
    for m in move:
        print("%s: angle %.1f" % (m["fullName"].rsplit(".", 1)[-1], float(call(m["address"], "GetCurrentDoorAngle"))))
    for l in leaf:
        p = call(l["address"], "K2_GetComponentLocation")
        print("leaf %s at %.0f %.0f %.0f" % (l["fullName"].rsplit(".", 1)[-1], p["x"], p["y"], p["z"]))
    j = call(get("player")["pawn"]["address"], "K2_GetActorLocation")
    print("James at %.0f %.0f %.0f" % (j["x"], j["y"], j["z"]))
    last, t0 = None, time.time()
    while time.time() - t0 < secs:
        a = round(float(call(move[0]["address"], "GetCurrentDoorAngle")), 1)
        if a != last: print("%5.1f s  angle %.1f" % (time.time() - t0, a), flush=True); last = a
        time.sleep(0.2)


if __name__ == "__main__":
    main()
