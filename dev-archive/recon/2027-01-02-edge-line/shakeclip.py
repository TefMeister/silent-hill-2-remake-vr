"""shakeclip.py <out.mp4> [--bursts N] [--walk CM_PER_S] [--sway D] [--speed D] : a clip of the game's own finished picture (left eye) during Tefa's recipe
(shake left and right while walking forward), as N bursts of 48 frames in a row (the mod gives no more at once), one after the other, with a short
black gap between bursts. Also <out>-slow.mp4 at a quarter of the speed. [ID SH2-082] 2027-01-02"""
import math, os, subprocess, sys, threading, time
import numpy as np
import edgeburst as B
B.X, B.Y, B.W, B.H = 0, 300, 2112, 1400; B.GAIN = "1.6"
a = sys.argv[1:]
def opt(name, default):
    if name in a:
        i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return v
    return default
n, walk, sway, speed, yaw0 = int(opt("--bursts", 6)), float(opt("--walk", 150)), float(opt("--sway", 25)), float(opt("--speed", 150)), float(opt("--yaw", 120)); out = a[0]
if os.path.exists(B.TURN): sys.exit("sh2vr_turn.txt is already there: stopped")
pawn = B.get("player")["pawn"]["address"]
def call(m, args): return B.post("explorer/method", {"address": pawn, "methodName": m, "args": args}).get("result")
home = call("K2_GetActorLocation", {})
arm = [x["address"] for x in B.get("explorer/objects_by_class?className=/Script/Engine.PoseableMeshComponent&limit=50")["results"] if "PersistentLevel" in x["fullName"]]
def hide(h):
    call("SetActorHiddenInGame", {"bNewHidden": h})
    if arm: B.post("explorer/method", {"address": arm[0], "methodName": "SetHiddenInGame", "args": {"NewHidden": h, "bPropagateToChildren": True}})
going = [True]
def walker():
    x, y, z = home["x"], home["y"], home["z"]; dx, dy = math.cos(math.radians(yaw0)), math.sin(math.radians(yaw0)); t = time.time()
    while going[0]:
        time.sleep(0.03); now = time.time(); d = walk * (now - t); t = now; x += dx * d; y += dy * d
        try: call("K2_SetActorLocation", {"NewLocation": {"X": x, "Y": y, "Z": z}, "bSweep": True, "bTeleport": False})
        except Exception: pass
frames = []
try:
    hide(True); open(B.TURN, "w").write("0 0 %g %g\n" % (sway, speed)); time.sleep(2.0)
    if walk: threading.Thread(target=walker, daemon=True).start()
    for k in range(n):
        f = B.burst(48).astype(np.uint8); frames.append(f); frames.append(np.zeros((6,) + f.shape[1:], np.uint8))
finally:
    going[0] = False; time.sleep(0.2)
    if os.path.exists(B.TURN): os.remove(B.TURN)
    if walk: call("K2_SetActorLocation", {"NewLocation": {"X": home["x"], "Y": home["y"], "Z": home["z"]}, "bSweep": False, "bTeleport": True})
    hide(False)
v = np.concatenate(frames); os.makedirs(os.path.dirname(out), exist_ok=True)
for path, fps in ((out, 36), (out[:-4] + "-slow.mp4", 9)):
    p = subprocess.Popen(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "gray", "-s", "%dx%d" % (v.shape[2], v.shape[1]), "-r", str(fps), "-i", "-", "-c:v", "libx264", "-crf", "14", "-pix_fmt", "yuv420p", path], stdin=subprocess.PIPE)
    p.stdin.write(v.tobytes()); p.stdin.close(); p.wait(); print("written:", path, "%d frames" % len(v))
