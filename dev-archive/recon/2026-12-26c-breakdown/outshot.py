"""outshot.py <name> [cvar=value ...] [--keep] [--n K]     [ID SH2-170]  2026-12-27

The FINISHED eye picture (what DLSS hands back: the left eye, full size, before the tone curve) saved as
<pictures>/<name>.png, through the mod's own picture tool (eyeshot.cpp, the word "out" in sh2vr_eyeshot.txt, b202 on).
Console variables given are set first through the connector (port 8899) and put back to what they were afterwards
(--keep leaves them). --n K takes K pictures a second apart (<name>-1.png ...), for noise that changes frame by frame.
The pretend headset's own capture only photographs its small preview window: single dots cannot be judged there.

--pitch D looks D degrees up (- = down) for the pictures; --move swings the pretend head left and right (6 degrees each
way, a swing every 3 s, about 12 degrees a second through the middle) and takes each picture as the head passes the
middle, so pictures of a MOVING head still show the same view. The head is put back level and still afterwards.

side.py makes the side-by-side crops to look at."""
import json, math, os, sys, threading, time, urllib.request
from PIL import Image

PROFILE = os.path.join(os.environ["APPDATA"], "UnrealVRMod", "SHProto-Win64-Shipping")
ASK, BMP = os.path.join(PROFILE, "sh2vr_eyeshot.txt"), os.path.join(PROFILE, "sh2vr_eyeshot.bmp")
OUT = "D:/SH2 builds/sh2-170-pictures"
PORT = 8899
HEAD = os.path.join(os.environ.get("LOCALAPPDATA", ""), "OpenXR-Simulator", "head_pose_command.json")
SWING_RAD, SWING_S = 0.105, 3.0
SETTLE_S = 4.0     # after a setting changes: DLSS's history and the bounce light's need a moment


def call(path, payload=None):
    req = urllib.request.Request("http://127.0.0.1:%d%s" % (PORT, path), method="POST" if payload is not None else "GET",
                                 data=json.dumps(payload).encode() if payload is not None else None,
                                 headers={"Content-Type": "application/json"})
    return urllib.request.urlopen(req, timeout=5).read().decode()


def get(name):
    try:
        d = json.loads(call("/api/console/cvar?name=" + name)); return d.get("float", d.get("value"))
    except Exception:
        return None


def setv(name, value):
    return call("/api/console/cvar", {"name": name, "value": str(value)})[:80]


def shot(path, gain=1.0):
    before = os.path.getmtime(BMP) if os.path.exists(BMP) else 0
    with open(ASK, "w") as f: f.write("%.2f out\n" % gain)
    t0 = time.time()
    while time.time() - t0 < 6:
        if os.path.exists(BMP) and os.path.getmtime(BMP) > before:
            time.sleep(0.1)
            Image.open(BMP).convert("RGB").save(path); return True
        time.sleep(0.05)
    return False


def head(yaw, pitch):
    tmp = HEAD + ".tmp"
    with open(tmp, "w") as f: json.dump(dict(x=0.0, y=1.7, z=0.0, yaw=yaw, pitch=pitch, roll=0.0), f)
    try: os.replace(tmp, HEAD)
    except PermissionError: pass


class Swing(threading.Thread):
    def __init__(self, pitch):
        super().__init__(daemon=True); self.pitch, self.on, self.t0 = pitch, True, time.time()
    def run(self):
        while self.on:
            head(SWING_RAD * math.sin(2 * math.pi * (time.time() - self.t0) / SWING_S), self.pitch); time.sleep(0.012)
    def wait_middle(self):
        ph = (time.time() - self.t0) % SWING_S
        time.sleep(SWING_S - ph)


def main():
    a = sys.argv[1:]
    keep = "--keep" in a; a = [x for x in a if x != "--keep"]
    n = 1
    if "--n" in a: i = a.index("--n"); n = int(a[i + 1]); del a[i:i + 2]
    move = "--move" in a; a = [x for x in a if x != "--move"]
    pitch = 0.0
    if "--pitch" in a: i = a.index("--pitch"); pitch = math.radians(float(a[i + 1])); del a[i:i + 2]
    name, sets = a[0], dict(x.split("=", 1) for x in a[1:])
    head(0.0, pitch)
    sw = Swing(pitch) if move else None
    if sw: sw.start()
    os.makedirs(OUT, exist_ok=True)
    was = {k: get(k) for k in sets}
    for k, v in sets.items(): print("  %s %s -> %s  %s" % (k, was[k], v, setv(k, v)))
    time.sleep(SETTLE_S if sets or sw else 1.0)
    try:
        for i in range(n):
            if sw: sw.wait_middle()
            p = os.path.join(OUT, name + ("-%d" % (i + 1) if n > 1 else "") + ".png")
            print("saved" if shot(p) else "NO PICTURE", p, flush=True)
            if i + 1 < n: time.sleep(1.0)
    finally:
        if sw: sw.on = False; sw.join(); 
        head(0.0, 0.0)
        if not keep:
            for k, v in was.items():
                if v is not None: setv(k, v)
        if os.path.exists(ASK): os.remove(ASK)   # no ask file = the tool does nothing


if __name__ == "__main__":
    main()
