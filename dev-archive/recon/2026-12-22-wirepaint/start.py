"""start.py [sim]: start the game (launch.py of the 2026-12-09f recon), Continue the newest save, wait until James is in
play, then print the mod's wirepaint / gpustate / reflwipe lines of the log so far.
With `sim` the pretend headset, without it the real one (launch.py's own rule)."""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.join(HERE, "..")
sys.path.insert(0, os.path.join(RECON, "2026-12-09d-b065-load-screen"))
import pressrun as p

first = os.path.join(RECON, "2026-12-09f-first-person")
r = subprocess.run([sys.executable, os.path.join(first, "launch.py")] + sys.argv[1:], cwd=first)
if r.returncode != 0:
    print("START FAILED: launch.py said", r.returncode, flush=True); sys.exit(r.returncode)
p.until(lambda: "r.ScreenPercentage 58" in p.log_from(0) or "put r.ScreenPercentage back" in p.log_from(0), 200, 1.0)   # b217 on puts its own size back at once, so 58 may never show
time.sleep(5); p.key("enter", 0.5)
r = subprocess.run([sys.executable, os.path.join(first, "inplay.py")], cwd=first)
print("IN PLAY" if r.returncode == 0 else "NOT IN PLAY (inplay.py said %d)" % r.returncode, flush=True)
for line in p.log_from(0).splitlines():
    if "wirepaint" in line or "gpustate" in line or "reflwipe" in line:
        print(line[-230:], flush=True)
