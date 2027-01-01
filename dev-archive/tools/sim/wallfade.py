"""wallfade.py [steps] : THE HEAD PAST A WALL on the pretend headset: is the picture dark there, and back after?
[ID SH2-235] 2027-01-01. The game runs on the pretend headset (startsim.sh), build b249 or later (wallfade.cpp).
From where James stands the pretend HEAD steps along +x of the room in 60 cm steps (our own roomscale walk takes James
along) until James no longer follows (a wall). Then the head goes on in 10 cm steps to 1 m past him and back, and at
every step a two-eye picture is asked from the mod (eyeshot.py): the mean brightness of the picture must fall as the
head goes through the wall and come back as it returns.
Prints one line a step: the head's distance from James (room metres), James's place, the picture's brightness, and the
mod's own wallfade lines from the injector's log at the end. Puts the head back at the start."""
import json, math, os, subprocess, sys, time, urllib.request

B = "http://127.0.0.1:8899/api/"
PROFILE = os.path.expandvars(r"%APPDATA%\UnrealVRMod\SHProto-Win64-Shipping")
LOG = os.path.join(PROFILE, "log.txt")
HEAD = os.path.expandvars(r"%LOCALAPPDATA%\OpenXR-Simulator\head_pose_command.json")
EYESHOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "eyeshot.py")


def get(p): return json.load(urllib.request.urlopen(B + p, timeout=8))
def post(p, d): return json.load(urllib.request.urlopen(urllib.request.Request(B + p, data=json.dumps(d).encode(), headers={"Content-Type": "application/json"}), timeout=10))
def head(x, z, yaw=0.0): json.dump({"x": x, "y": 1.7, "z": z, "yaw": yaw, "pitch": 0.0}, open(HEAD, "w"))
def james():
    r = post("explorer/method", {"address": get("player")["pawn"]["address"], "methodName": "K2_GetActorLocation", "args": {}})["result"]
    return r["x"], r["y"], r["z"]
def offset():
    v = get("vr/poses"); h, o = v["hmd"]["position"], v["standingOrigin"]
    return math.hypot(h["x"] - o["x"], h["z"] - o["z"])
def light():
    """the mean brightness of both eyes, of 255, from eyeshot.py's own line"""
    out = subprocess.run([sys.executable, EYESHOT], capture_output=True, text=True, timeout=60).stdout
    nums = []
    for part in out.replace(",", " ").replace("/", " ").split():
        try: nums.append(float(part))
        except ValueError: pass
    return out.strip().splitlines()[-1][:150] if out.strip() else "(no picture)"


def main():
    """wallfade.py [--at X Y Z] [--dir DX DY] [steps]: put James at a place first; walk along a world direction (default: the room's +x)"""
    a = sys.argv[1:]
    at = direction = None
    if "--at" in a: i = a.index("--at"); at = [float(v) for v in a[i + 1:i + 4]]; del a[i:i + 4]
    if "--dir" in a: i = a.index("--dir"); direction = [float(v) for v in a[i + 1:i + 3]]; del a[i:i + 3]
    most = int(a[0]) if a else 12
    size0 = os.path.getsize(LOG)
    head(0.0, 0.0); time.sleep(2.0)
    if at: post("player/position", {"x": at[0], "y": at[1], "z": at[2]}); time.sleep(3.0)
    hx = hz = 0.0
    ux, uz = 1.0, 0.0
    if direction:   # which way of the room is that way of the world? one 60 cm step each way of the room, James read after each
        p0 = james(); head(0.6, 0.0); time.sleep(1.5); p1 = james(); head(0.6, 0.6); time.sleep(1.5); p2 = james()
        A = (p1[0] - p0[0], p1[1] - p0[1]); Bv = (p2[0] - p1[0], p2[1] - p1[1])
        det = A[0] * Bv[1] - A[1] * Bv[0]
        if abs(det) < 100.0: print("could not read the room's directions (James went %.0f and %.0f cm)" % (math.hypot(*A), math.hypot(*Bv))); head(0.0, 0.0); return 1
        ux = (direction[0] * Bv[1] - direction[1] * Bv[0]) / det; uz = (A[0] * direction[1] - A[1] * direction[0]) / det
        n = math.hypot(ux, uz); ux /= n; uz /= n
        hx = hz = 0.6
        print("the room's way for world %.0f %.0f is x %.2f z %.2f" % (direction[0], direction[1], ux, uz))
    was = james()
    print("start: James %.0f %.0f  %s" % (was[0], was[1], light()))
    stopped_at = None
    for i in range(most):
        hx += 0.6 * ux; hz += 0.6 * uz; head(hx, hz); time.sleep(1.5)
        now = james(); went = math.hypot(now[0] - was[0], now[1] - was[1]); was = now
        print("head step %d: James went %.0f cm, now %.0f %.0f; the head %.2f m from him" % (i + 1, went, now[0], now[1], offset()))
        if went < 20.0: stopped_at = i; break
    if stopped_at is None: print("no wall met in %d steps" % most); head(0.0, 0.0); return 1
    off = offset(); bx, bz = hx - off * ux, hz - off * uz   # the head's place over James
    for past in (0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0, 1.2, 1.0, 0.8, 0.6, 0.4, 0.2, 0.0):
        head(bx + past * ux, bz + past * uz); time.sleep(1.2)
        now = james()
        print("head %3.0f cm past James (reads %.2f m; James %.0f %.0f): %s" % (past * 100, offset(), now[0], now[1], light()))
    with open(LOG, "rb") as f:
        f.seek(size0); new = f.read().decode("utf-8", "replace")
    for line in new.splitlines():
        if "wallfade" in line: print(line[-260:])
    stop = [l for l in new.splitlines() if "stopped by something" in l]
    for line in stop[-14:]: print(line[line.find("the line at head height"):][:120] if "the line at head height" in line else line[-120:])
    return 0


if __name__ == "__main__":
    sys.exit(main())
