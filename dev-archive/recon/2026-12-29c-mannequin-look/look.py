"""look.py <tag> <yaw> [pitch] ... : the pretend head turned to each yaw (degrees; 0 = the game's +X, 90 = -Y, -90 = +Y) and a picture saved. [SH2-149] 2026-12-29"""
import json, math, sys, time, os, mq
OUT = "D:/claude video game stuff/sh2-mannequin-look"
POSE = os.path.expandvars(r"%LOCALAPPDATA%\OpenXR-Simulator\head_pose_command.json")
def head(yaw, pitch=0.0):
    for p in (POSE,):
        json.dump({"x": 0.0, "y": 1.7, "z": 0.0, "yaw": math.radians(yaw), "pitch": math.radians(pitch)}, open(p, "w"))
tag = sys.argv[1]; pitch = 0.0
for a in sys.argv[2:]:
    if a.startswith("p"): pitch = float(a[1:]); continue
    head(float(a), pitch); time.sleep(1.2)
    print(mq.shot("%s/%s_y%s_p%d.jpg" % (OUT, tag, a, pitch)), mq.get("camera").get("rotation"))
