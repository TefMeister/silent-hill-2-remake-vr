"""handpose.py x y z yaw_deg pitch_deg [hand=1]: put one of the simulator's hands at a place with a turn (yaw, pitch; the simulator has no roll), once."""
import json, math, os, sys, time
CMD = os.path.join(os.environ["LOCALAPPDATA"], "OpenXR-Simulator", "controller_pose_command.json")
x, y, z, yaw, pitch = [float(v) for v in sys.argv[1:6]]; hand = int(sys.argv[6]) if len(sys.argv) > 6 else 1
with open(CMD + ".tmp", "w") as f: json.dump({"hand": hand, "posX": x, "posY": y, "posZ": z, "yaw": math.radians(yaw), "pitch": math.radians(pitch), "trigger": 0.0, "buttonA": False}, f)
os.replace(CMD + ".tmp", CMD); time.sleep(0.4)
