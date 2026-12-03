"""handat.py x y z [yaw] [hand=1]: put one of the simulator's hands at a place in the simulator's own numbers, once."""
import json, os, sys, time
CMD = os.path.join(os.environ["LOCALAPPDATA"], "OpenXR-Simulator", "controller_pose_command.json")
x, y, z = [float(v) for v in sys.argv[1:4]]; yaw = float(sys.argv[4]) if len(sys.argv) > 4 else 0.0; hand = int(sys.argv[5]) if len(sys.argv) > 5 else 1
with open(CMD + ".tmp", "w") as f: json.dump({"hand": hand, "posX": x, "posY": y, "posZ": z, "yaw": yaw, "pitch": 0.0, "trigger": 0.0, "buttonA": False}, f)
os.replace(CMD + ".tmp", CMD); time.sleep(0.4)
