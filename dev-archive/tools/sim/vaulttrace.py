"""vaulttrace.py [old] [shift_cm] : ONE vault over the house window on the pretend headset, every frame's view recorded.
[ID SH2-231] 2027-01-01. The game runs on the pretend headset (startsim.sh), build b242 or later (viewtrace.cpp).
  - James is put outside the house window (EastCity_13, vault 0), walked to the sill by moving the pretend HEAD
    (our own roomscale walk, b241), the head turned to the window, interact pressed through the connector;
  - 0.5 s into the vault the head glides shift_cm (default 10) sideways over 0.6 s, as a real head does during a vault;
  - `old` = the injector's own walk for this vault (sh2vr_injectorwalk.txt), to compare.
Prints the frames where the view's step is out of line with its neighbours (a jerk), and the largest such step.
The frame lines stay in the injector's log.txt ("vt ...")."""
import json, math, os, sys, time, urllib.request
import quietkey

B = "http://127.0.0.1:8899/api/"
PROFILE = os.path.expandvars(r"%APPDATA%\UnrealVRMod\SHProto-Win64-Shipping")
LOG = os.path.join(PROFILE, "log.txt")
HEAD = os.path.expandvars(r"%LOCALAPPDATA%\OpenXR-Simulator\head_pose_command.json")
OUTSIDE = (-9806.0, 31080.0, 115.0)      # 1.45 m in front of the window, on the street side
FACE_WINDOW = -1.693                      # the pretend head's yaw (radians, + = left) that looks along the game's +Y from its start


def get(p): return json.load(urllib.request.urlopen(B + p, timeout=8))
def post(p, d): return json.load(urllib.request.urlopen(urllib.request.Request(B + p, data=json.dumps(d).encode(), headers={"Content-Type": "application/json"}), timeout=10))
def head(x, z, yaw): json.dump({"x": x, "y": 1.7, "z": z, "yaw": yaw, "pitch": 0.0}, open(HEAD, "w"))
def poses(): v = get("vr/poses"); return v["hmd"]["position"], v["standingOrigin"]
def james(): return post("explorer/method", {"address": get("player")["pawn"]["address"], "methodName": "K2_GetActorLocation", "args": {}})["result"]
def switch(name, on):
    p = os.path.join(PROFILE, name)
    if on: open(p, "w").write("1")
    elif os.path.exists(p): os.remove(p)


def main():
    old = "old" in sys.argv[1:]
    nums = [a for a in sys.argv[1:] if a.replace(".", "").replace("-", "").isdigit()]
    shift = float(nums[0]) / 100.0 if nums else 0.10
    switch("sh2vr_viewtrace.txt", False); switch("sh2vr_injectorwalk.txt", old)
    h, o = poses(); head(o["x"], o["z"], 0.0); time.sleep(1.5)
    post("player/position", {"x": OUTSIDE[0], "y": OUTSIDE[1], "z": OUTSIDE[2]}); time.sleep(3.0)
    h, o = poses(); x0, z0 = o["x"], o["z"]
    head(x0 + 0.6, z0, 0.0); time.sleep(2.0)                 # the head goes 60 cm: James walks to the sill
    h, o = poses(); x1, z1 = h["x"], h["z"]
    head(x1, z1, FACE_WINDOW); time.sleep(2.5)
    j0 = james()
    size0 = os.path.getsize(LOG)
    switch("sh2vr_viewtrace.txt", True); time.sleep(2.2)
    quietkey.tap("e"); time.sleep(0.5)                       # posted to the game's window: the connector's key did not start the vault (1 of 3)
    for i in range(1, 31): head(x1 + shift * i / 30.0, z1, FACE_WINDOW); time.sleep(0.02)   # the head glides over 0.6 s, as a real one does
    time.sleep(5.5)
    switch("sh2vr_viewtrace.txt", False); switch("sh2vr_injectorwalk.txt", False); time.sleep(1.2)
    j1 = james()
    with open(LOG, "rb") as f: f.seek(size0); text = f.read().decode("utf-8", "replace")
    rows = []
    for line in text.splitlines():
        if "] vt " not in line and " vt " not in line: continue
        p = line.split(" vt ", 1)[1].split()
        try: rows.append((line[12:24], int(p[0]), float(p[1]), [float(v) for v in p[3:6]], [float(v) for v in p[7:10]], [float(v) for v in p[11:14]], [float(v) for v in p[15:18]], [float(v) for v in p[19:21]]))
        except (ValueError, IndexError): pass
    marks = [l[12:24] + " " + l.split("[sh2vr] ", 1)[1][:150] for l in text.splitlines() if any(k in l for k in ("James began", "the move is over", "roomscale: o", "headwalk: ", "took the view", "the injector's recentre")) and "[sh2vr] " in l]
    print("%s walk, the head moved %.0f cm 0.5 s into the vault; James went from y %.0f to y %.0f (%s); %d frames recorded" % ("the INJECTOR's" if old else "OUR", shift * 100, j0["y"], j1["y"], "VAULTED" if abs(j1["y"] - j0["y"]) > 100 else "NO VAULT", len(rows)))
    for m in marks: print("   ", m)
    # a jerk: a frame whose step differs from the mean of the steps before and after it by more than 1.5 cm
    worst = 0.0; found = []
    for i in range(2, len(rows) - 2):
        s = rows[i][4]; a = rows[i - 1][4]; b = rows[i + 1][4]
        d = math.sqrt(sum((s[k] - (a[k] + b[k]) / 2) ** 2 for k in range(3)))
        if d > worst: worst = d
        if d > 1.5: found.append((rows[i][0], rows[i][1], d, s, a, b, rows[i][7]))
    print("the largest out-of-line step of one frame: %.1f cm; frames over 1.5 cm: %d" % (worst, len(found)))
    for t, n, d, s, a, b, r in found[:40]:
        print("   %s frame %d: out of line %.1f cm; step %.1f %.1f %.1f (before %.1f %.1f %.1f, after %.1f %.1f %.1f); room offset %.0f %.0f cm" % (t, n, d, s[0], s[1], s[2], a[0], a[1], a[2], b[0], b[1], b[2], r[0], r[1]))


if __name__ == "__main__":
    main()
