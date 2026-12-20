"""shadowab.py OUTDIR YAW_RAD PITCH: SH2-084 A/B/A. The pretend head turned (yaw radians, + = left; pitch as the
simulator takes it), then simulator pictures with the shadow body on channels 0+1 (A, b130), on channel 1 alone
(B, sh2vr_shadowcopy_ch1only.txt), and 0+1 again (A). The mod re-checks the channels once a second."""
import os, sys, time, json
sys.path.insert(0, os.path.expanduser("~/github-backups/silent-hill-2-remake-vr/dev-archive/recon/2026-12-19l-b122-lastframe"))
import simshot
PROF = os.path.expandvars(r"%APPDATA%/UnrealVRMod/SHProto-Win64-Shipping")
SW = os.path.join(PROF, "sh2vr_shadowcopy_ch1only.txt")
HEAD = os.path.join(os.environ.get("LOCALAPPDATA", ""), "OpenXR-Simulator", "head_pose_command.json")
out, yaw, pitch = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
os.makedirs(out, exist_ok=True)
with open(HEAD, "w") as f: json.dump(dict(x=0.0, y=1.7, z=0.0, yaw=yaw, pitch=pitch, roll=0.0), f)
time.sleep(2.0)
for tag, ch1only in (("A1-ch01", False), ("B-ch1", True), ("A2-ch01", False)):
    if ch1only: open(SW, "w").write("1")
    elif os.path.exists(SW): os.remove(SW)
    time.sleep(2.5)
    p = os.path.join(out, tag + ".png"); print(tag, simshot.shoot(p), flush=True)
with open(HEAD, "w") as f: json.dump(dict(x=0.0, y=1.7, z=0.0, yaw=0.0, pitch=0.0, roll=0.0), f)
