"""look.py <out name> [R=x,y,z[,yaw,pitch,roll]] [L=...] [buttons...] [hold=4] -- the robot's hands glide to the places
given (robot.py's words), hold there, and one picture of both eyes is taken in the middle of the hold
(<out name>.jpg beside this file). Silent Hill 2 on the pretend headset with VR Bench."""
import os, subprocess, sys, tempfile, time
HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.join(HERE, "..", "..", "tools")
name, words, hold = sys.argv[1], [], 4.0
for a in sys.argv[2:]:
    if a.startswith("hold="): hold = float(a[5:])
    else: words.append(a)
steps = os.path.join(tempfile.gettempdir(), "sh2-look-steps.txt")
with open(steps, "w") as f:
    f.write("1.0 %s\n%.1f %s\n" % (" ".join(words), hold, " ".join(w for w in words if "=" not in w)))
robot = subprocess.Popen([sys.executable, os.path.join(TOOLS, "sim", "robot.py"), steps], stdout=subprocess.DEVNULL)
time.sleep(1.0 + hold * 0.5)
r = subprocess.run([sys.executable, os.path.join(TOOLS, "eyeshot.py"), "--jpg", os.path.join(HERE, name + ".jpg")], capture_output=True, text=True)
print(name, (r.stdout or r.stderr).strip()[-160:])
robot.wait()
