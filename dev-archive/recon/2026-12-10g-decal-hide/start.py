"""start.py [save name]: the whole way in on the pretend headset: named save over every slot, launch, Continue, into play."""
import os, subprocess, sys, time
H = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(H)
sys.path.insert(0, os.path.join(R, "2026-12-09d-b065-load-screen"))
import pressrun as p
name = sys.argv[1] if len(sys.argv) > 1 else "prison-armory-all-weapons"
if p.running(p.EXE): sys.exit("the game is already running")
print(subprocess.run([sys.executable, os.path.join(R, "..", "tools", "saveswap.py"), "start", name], capture_output=True, text=True).stdout.strip()[-300:], flush=True)
open(os.path.join(os.path.dirname(p.LOG), "sh2vr_cmdcount.txt"), "w").write("1\n")
r = subprocess.run([sys.executable, os.path.join(R, "2026-12-09f-first-person", "launch.py"), "sim"], capture_output=True, text=True)
print(r.stdout.strip()[-300:], flush=True)
if "main menu: True" not in r.stdout: sys.exit("no main menu")
time.sleep(10.0)
p.key("enter", 2.0)   # CONTINUE
r = subprocess.run([sys.executable, os.path.join(R, "2026-12-09f-first-person", "inplay.py")], capture_output=True, text=True)
print(r.stdout.strip()[-300:], r.stderr.strip()[-300:], flush=True)
